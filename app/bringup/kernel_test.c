// On-hardware test suite for the kernel itself: scheduler, semaphores,
// mutexes (including priority inheritance), queues, the SPSC lock-free
// queue, the mempool, task-slot accounting, tick/clock behavior, and
// core-register preservation across context switches. Every check runs
// on the real scheduler on real silicon -- the kernel primitives have
// been load-bearing for the flight soaks without ever being tested
// directly; this is that missing suite.
//
// Portable across boards by construction: only kernel APIs, debug_print
// (board-switched USB CDC / RTT), and a software-pended NVIC interrupt
// (EXTI2_IRQn == 8 on every supported part, no EXTI peripheral config,
// no BSP calls). Build:
//   make build BOARD=stm32f411 APP_SRC=app/bringup/kernel_test.c
//   make build BOARD=stm32f405 APP_SRC=app/bringup/kernel_test.c
//
// Results: per-section PASS/FAIL over the debug channel, totals in
// g_kt_pass/g_kt_fail, and a RAM-readable results block (g_kt_results,
// magic 0x4B544553 "KTES") for reading over the debug link when the
// print bridge is down -- same readout pattern as the rate-loop soaks.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../../include/os/clock_us.h"
#include "../../include/os/semaphore.h"
#include "../../include/os/mutex.h"
#include "../../include/os/queue.h"
#include "../../include/os/lfqueue.h"
#include "../../kernel/mempool.h"
#include "../../kernel/kalloc.h" // OS_TASK_STACK_WORDS/COUNT for capacity math
#include "../debug_print.h"
#ifdef STM32F405xx
#include "usb_cdc.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// ---- software-pended test interrupt (no peripheral, pure NVIC) ----
#define NVIC_ISER0     (*(volatile uint32_t *)0xE000E100u)
#define NVIC_ISPR0     (*(volatile uint32_t *)0xE000E200u)
#define TEST_IRQ_BIT   (1u << 8) // EXTI2_IRQn == 8 -> ISER0/ISPR0 bit 8

// ---- RAM-readable results block ----
#define KT_MAGIC    0x4B544553u // "KTES"
#define KT_SECTIONS 16u
volatile uint32_t g_kt_magic = KT_MAGIC;
volatile uint32_t g_kt_pass, g_kt_fail, g_kt_done;
volatile uint32_t g_kt_results[KT_SECTIONS]; // per-section fail count, 0xFFFFFFFF = not run

static uint32_t s_section;

static void section(uint32_t idx, const char *name)
{
    s_section = idx;
    g_kt_results[idx] = 0u;
    dbg_puts("--- ");
    dbg_puts(name);
    dbg_puts("\r\n");
}

static void check(bool ok, const char *what)
{
    if (ok) {
        g_kt_pass++;
        return;
    }
    g_kt_fail++;
    g_kt_results[s_section]++;
    dbg_puts("FAIL ");
    dbg_puts(what);
    dbg_puts("\r\n");
}

// The freestanding libc shim has no strcmp (only memcpy/memset/memmove/
// strlen) -- local equality helper instead.
static bool str_eq(const char *a, const char *b)
{
    if (a == NULL || b == NULL) {
        return false;
    }
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

// Spin (no yield -- deliberately hogs this priority level) until *flag is
// nonzero or timeout. Several tests depend on the runner NOT yielding
// while it waits, to prove lower-priority progress happens only via
// preemption/inheritance.
static bool spin_until(volatile uint32_t *flag, uint32_t timeout_us)
{
    uint64_t t0 = os_clock_us_now();

    while (*flag == 0u) {
        if (os_clock_us_now() - t0 > timeout_us) {
            return false;
        }
    }
    return true;
}

// ---- worker command protocol ----
// Two persistent workers (HIGH and LOW) execute one command per go-signal
// so sections can orchestrate cross-priority behavior without burning the
// fixed task slots on throwaway tasks (there is no task delete).
typedef enum {
    CMD_NONE = 0,
    CMD_SEM_TAKE_A,          // take g_sem_a, stamp wake time, set flag
    CMD_MUTEX_UNLOCK_ONLY,   // try unlocking g_mtx (not owner) -> expect -1
    CMD_MUTEX_LOCK_FLAG_UNLOCK, // lock g_mtx, set flag, unlock
    CMD_LOW_PI,              // lock g_mtx, signal, spin until released, unlock
    CMD_Q_RECV_DELAYED,      // delay 3 ticks, then recv one message
    CMD_Q_RECV_BLOCK,        // recv (blocks on empty queue), store + flag
} kt_cmd_t;

static os_sem_t g_go_high, g_done_high, g_go_low, g_done_low;
static os_sem_t g_sem_a, g_low_locked, g_rr_go, g_rr_done;
static os_mutex_t g_mtx;
static os_queue_t g_q;
static uint32_t g_q_storage[4];

static volatile kt_cmd_t g_cmd_high, g_cmd_low;
static volatile uint32_t g_flag, g_worker_ret, g_q_val;
static volatile uint64_t g_wake_t;
static volatile uint32_t g_low_release, g_low_spins;

static void worker_high(void *arg)
{
    (void)arg;
    for (;;) {
        os_sem_take(&g_go_high);
        switch (g_cmd_high) {
        case CMD_SEM_TAKE_A:
            os_sem_take(&g_sem_a);
            g_wake_t = os_clock_us_now();
            g_flag = 1u;
            break;
        case CMD_MUTEX_UNLOCK_ONLY:
            g_worker_ret = (uint32_t)os_mutex_unlock(&g_mtx);
            break;
        case CMD_MUTEX_LOCK_FLAG_UNLOCK:
            os_mutex_lock(&g_mtx);
            g_flag = 1u;
            os_mutex_unlock(&g_mtx);
            break;
        case CMD_Q_RECV_DELAYED: {
            uint32_t v;
            os_delay_ticks(3);
            os_queue_recv(&g_q, &v);
            g_q_val = v;
            break;
        }
        case CMD_Q_RECV_BLOCK: {
            uint32_t v;
            os_queue_recv(&g_q, &v);
            g_q_val = v;
            g_flag = 1u;
            break;
        }
        default:
            break;
        }
        os_sem_give(&g_done_high);
    }
}

static void worker_low(void *arg)
{
    (void)arg;
    for (;;) {
        os_sem_take(&g_go_low);
        switch (g_cmd_low) {
        case CMD_LOW_PI:
            os_mutex_lock(&g_mtx);
            os_sem_give(&g_low_locked);
            while (g_low_release == 0u) {
                g_low_spins++;
            }
            os_mutex_unlock(&g_mtx);
            break;
        default:
            break;
        }
        os_sem_give(&g_done_low);
    }
}

// ---- ISR side: software-pended EXTI2 ----
typedef enum { ISR_MODE_NONE = 0, ISR_MODE_SEM, ISR_MODE_LF } isr_mode_t;
static volatile isr_mode_t g_isr_mode;
static volatile uint32_t g_isr_count, g_lf_seq, g_lf_overflow;
static volatile uint64_t g_isr_t;
static os_spsc_queue_t g_lf;
static uint32_t g_lf_storage[8];

void EXTI2_IRQHandler(void)
{
    // Software-pended via NVIC_ISPR, so entry alone clears the pending
    // bit -- nothing to acknowledge (no EXTI peripheral involved).
    g_isr_count++;
    switch (g_isr_mode) {
    case ISR_MODE_SEM:
        g_isr_t = os_clock_us_now();
        os_sem_give(&g_sem_a);
        break;
    case ISR_MODE_LF: {
        uint32_t *slot = (uint32_t *)get_write_location(&g_lf);
        if (slot == NULL) {
            g_lf_overflow++;
        } else {
            *slot = g_lf_seq++;
            update_write_index(&g_lf);
        }
        break;
    }
    default:
        break;
    }
}

static void trigger_test_irq(void)
{
    NVIC_ISPR0 = TEST_IRQ_BIT;
    __asm volatile("dsb \n isb \n"); // pend + let it preempt before the caller's next line
}

// ---- round-robin workers with core-register integrity check ----
// Fills r4-r10 with seed..seed+6 and parks the output buffer in r11, calls
// os_yield() (a real context switch when a same-priority peer is ready),
// then stores r4-r11 back out. The context switch path (PendSV) must
// preserve all of them per AAPCS -- this probes the actual hardware
// registers, same technique as math_lib_test's FPU bank check but for the
// core registers, and portable to every Cortex-M board (no FPU needed).
__attribute__((naked)) static void yield_with_reg_pattern(uint32_t seed, uint32_t *out8)
{
    __asm volatile(
        "push {r4-r11, lr}      \n"
        "mov  r4, r0            \n"
        "add  r5, r0, #1        \n"
        "add  r6, r0, #2        \n"
        "add  r7, r0, #3        \n"
        "add  r8, r0, #4        \n"
        "add  r9, r0, #5        \n"
        "add  r10, r0, #6       \n"
        "mov  r11, r1           \n"
        "bl   os_yield          \n"
        "mov  r0, r11           \n"
        "stmia r0!, {r4-r11}    \n"
        "pop  {r4-r11, pc}      \n");
}

static volatile uint32_t g_rr_run;
static volatile uint32_t g_rr_count[2], g_rr_reg_fail[2];

static void rr_worker(void *arg)
{
    uint32_t id = (uint32_t)(uintptr_t)arg;
    uint32_t seed = 0x40000000u + id * 0x01010101u;
    uint32_t out[8];

    for (;;) {
        os_sem_take(&g_rr_go);
        while (g_rr_run) {
            yield_with_reg_pattern(seed, out);
            for (uint32_t i = 0u; i < 7u; i++) {
                if (out[i] != seed + i) {
                    g_rr_reg_fail[id]++;
                }
            }
            if (out[7] != (uint32_t)(uintptr_t)out) {
                g_rr_reg_fail[id]++; // r11 (the buffer pointer) not preserved
            }
            g_rr_count[id]++;
        }
        os_sem_give(&g_rr_done);
    }
}

static void sleeper(void *arg)
{
    (void)arg;
    for (;;) {
        os_delay_ticks(os_ticks_from_ms(1000));
    }
}

#ifdef STM32F405xx
// Same reasoning as app.c/math_lib_test.c: this board's debug channel is
// USB CDC and needs its device stack polled.
static void usb_cdc_poll_task(void *arg)
{
    (void)arg;
    usb_cdc_init();
    for (;;) {
        usb_cdc_task();
        os_delay_ticks(1);
    }
}
#endif

// ---------------------------------------------------------------------

static void test_tick_and_clock(void)
{
    section(0, "tick/clock");

    uint32_t tick0 = os_tick_get();
    uint64_t t0 = os_clock_us_now();
    os_delay_ticks(10);
    uint64_t dt = os_clock_us_now() - t0;
    uint32_t dticks = os_tick_get() - tick0;

    // A delay of N ticks wakes on a tick boundary: [N-1, N] ms of real
    // time plus scheduling slack.
    check(dt >= 9000u && dt <= 13000u, "delay_ticks(10) wall time");
    check(dticks >= 10u && dticks <= 11u, "delay_ticks(10) tick count");
    check(os_ticks_from_ms(50) == 50u * OS_TICK_HZ / 1000u, "ticks_from_ms");

    uint64_t prev = os_clock_us_now();
    bool mono = true;
    for (uint32_t i = 0u; i < 20000u; i++) {
        uint64_t now = os_clock_us_now();
        if (now < prev) {
            mono = false;
        }
        prev = now;
    }
    check(mono, "clock_us monotonic");

    t0 = os_clock_us_now();
    os_delay_ticks(50);
    dt = os_clock_us_now() - t0;
    check(dt >= 49000u && dt <= 54000u, "tick vs clock_us agreement");
}

static void test_semaphores(void)
{
    section(1, "semaphores");

    os_sem_t s;
    check(os_sem_init(&s, 3) == 0, "sem_init");
    uint64_t t0 = os_clock_us_now();
    check(os_sem_take(&s) == 0 && os_sem_take(&s) == 0 && os_sem_take(&s) == 0,
          "counting take x3");
    check(os_clock_us_now() - t0 < 1000u, "counting takes did not block");
    check(os_sem_give(&s) == 0 && os_sem_give(&s) == 0, "give x2");
    check(os_sem_take(&s) == 0 && os_sem_take(&s) == 0, "take the 2 back");

    // Blocking take + wake ordering: HIGH worker blocks on an empty
    // semaphore; our give must wake it AND let it preempt us (HIGH > the
    // runner's MEDIUM) before os_sem_give returns to this task.
    g_flag = 0u;
    g_cmd_high = CMD_SEM_TAKE_A;
    os_sem_give(&g_go_high);
    os_delay_ticks(2); // let the worker reach the blocking take
    check(g_flag == 0u, "worker actually blocked");
    uint64_t t_give = os_clock_us_now();
    os_sem_give(&g_sem_a);
    check(g_flag == 1u, "give woke HIGH waiter preemptively");
    check(g_wake_t >= t_give && g_wake_t - t_give < 500u, "task-give wake latency");
    os_sem_take(&g_done_high);
}

static void test_isr_semaphore(void)
{
    section(2, "ISR semaphore give");

    g_isr_mode = ISR_MODE_SEM;
    g_flag = 0u;
    g_isr_count = 0u;
    g_cmd_high = CMD_SEM_TAKE_A;
    os_sem_give(&g_go_high);
    os_delay_ticks(2);
    check(g_flag == 0u, "worker blocked pre-IRQ");

    trigger_test_irq();
    // The ISR gives the semaphore; the woken HIGH task must have run to
    // completion before we (MEDIUM) execute this line.
    check(g_isr_count == 1u, "test IRQ fired once");
    check(g_flag == 1u, "ISR give woke HIGH waiter preemptively");
    check(g_wake_t >= g_isr_t && g_wake_t - g_isr_t < 500u, "ISR-to-task wake latency");
    os_sem_take(&g_done_high);
    g_isr_mode = ISR_MODE_NONE;
}

static void test_mutex_basics(void)
{
    section(3, "mutex basics");

    check(os_mutex_init(&g_mtx) == 0, "mutex_init");
    check(os_mutex_lock(&g_mtx) == 0, "lock");
    check(os_mutex_lock(&g_mtx) == -1, "recursive lock rejected");

    // Unlock by a non-owner must be rejected (worker tries while we hold it).
    g_worker_ret = 0u;
    g_cmd_high = CMD_MUTEX_UNLOCK_ONLY;
    os_sem_give(&g_go_high);
    os_sem_take(&g_done_high);
    check(g_worker_ret == (uint32_t)-1, "non-owner unlock rejected");

    check(os_mutex_unlock(&g_mtx) == 0, "unlock");
    check(os_mutex_unlock(&g_mtx) == -1, "unlock when free rejected");
}

static void test_mutex_handoff(void)
{
    section(4, "mutex contention handoff");

    os_mutex_lock(&g_mtx);
    g_flag = 0u;
    g_cmd_high = CMD_MUTEX_LOCK_FLAG_UNLOCK;
    os_sem_give(&g_go_high);
    os_delay_ticks(1); // worker (HIGH) is now blocked on the mutex
    check(g_flag == 0u, "HIGH blocked on held mutex");
    os_mutex_unlock(&g_mtx);
    // Ownership transfers inside unlock and the HIGH waiter preempts us.
    check(g_flag == 1u, "unlock handed off and preempted");
    os_sem_take(&g_done_high);
}

static void test_priority_inheritance(void)
{
    section(5, "priority inheritance");

    // LOW takes the mutex and spins inside its critical section. HIGH
    // then blocks on the mutex, which must boost LOW above this MEDIUM
    // runner. We then busy-spin WITHOUT yielding: the only way HIGH's
    // flag can ever be set is if boosted-LOW preempts a spinning MEDIUM
    // to finish its critical section. Without inheritance this times out.
    g_low_release = 0u;
    g_low_spins = 0u;
    g_flag = 0u;

    g_cmd_low = CMD_LOW_PI;
    os_sem_give(&g_go_low);
    os_sem_take(&g_low_locked); // blocks us, letting LOW run and lock

    g_low_release = 1u; // set BEFORE high blocks, so boosted-LOW finishes unaided
    g_cmd_high = CMD_MUTEX_LOCK_FLAG_UNLOCK;
    os_sem_give(&g_go_high); // HIGH preempts, blocks on mutex, boosts LOW

    bool ok = spin_until(&g_flag, 20000u); // MEDIUM spin, no yield
    check(ok, "boosted LOW ran under spinning MEDIUM");
    if (!ok) {
        // No inheritance: let LOW drain at its own priority so the suite
        // can continue.
        os_delay_ticks(5);
    }
    os_sem_take(&g_done_high);
    os_sem_take(&g_done_low);
}

static void test_round_robin_and_registers(void)
{
    section(6, "round robin + register preservation");

    g_rr_count[0] = g_rr_count[1] = 0u;
    g_rr_reg_fail[0] = g_rr_reg_fail[1] = 0u;
    g_rr_run = 1u;
    os_sem_give(&g_rr_go);
    os_sem_give(&g_rr_go);

    // Three MEDIUM tasks (us + two workers) yielding in a ring. Timebox
    // it; counters prove the ring actually rotated.
    for (uint32_t i = 0u; i < 3000u; i++) {
        os_yield();
    }
    g_rr_run = 0u;
    os_sem_take(&g_rr_done);
    os_sem_take(&g_rr_done);

    check(g_rr_count[0] > 500u, "rr worker A got CPU share");
    check(g_rr_count[1] > 500u, "rr worker B got CPU share");
    check(g_rr_reg_fail[0] == 0u, "worker A r4-r11 preserved across switches");
    check(g_rr_reg_fail[1] == 0u, "worker B r4-r11 preserved across switches");
}

static void test_queue(void)
{
    section(7, "queue");

    check(os_queue_init(&g_q, g_q_storage, sizeof(uint32_t), 4u) == 0, "queue_init");

    // FIFO order through a full fill/drain.
    for (uint32_t i = 1u; i <= 4u; i++) {
        check(os_queue_send(&g_q, &i) == 0, "send into space");
    }
    bool fifo = true;
    for (uint32_t i = 1u; i <= 4u; i++) {
        uint32_t v = 0u;
        os_queue_recv(&g_q, &v);
        if (v != i) {
            fifo = false;
        }
    }
    check(fifo, "FIFO order");

    // Blocking recv: worker blocks on empty queue, our send must wake it.
    g_flag = 0u;
    g_q_val = 0u;
    g_cmd_high = CMD_Q_RECV_BLOCK;
    os_sem_give(&g_go_high);
    os_delay_ticks(2);
    check(g_flag == 0u, "recv blocked on empty");
    uint32_t msg = 0xAB5417DEu;
    os_queue_send(&g_q, &msg);
    check(g_flag == 1u && g_q_val == msg, "send woke blocked recv with the message");
    os_sem_take(&g_done_high);

    // Blocking send: fill the queue, then send one more -- it must block
    // until the delayed worker drains a slot (~3 ticks later).
    for (uint32_t i = 10u; i < 14u; i++) {
        os_queue_send(&g_q, &i);
    }
    g_cmd_high = CMD_Q_RECV_DELAYED;
    os_sem_give(&g_go_high);
    uint64_t t0 = os_clock_us_now();
    uint32_t extra = 14u;
    os_queue_send(&g_q, &extra); // full: blocks until the worker's recv
    uint64_t blocked_us = os_clock_us_now() - t0;
    os_sem_take(&g_done_high);
    check(blocked_us >= 2000u, "send blocked on full queue");
    check(g_q_val == 10u, "worker drained the oldest message");
    bool order = true;
    for (uint32_t i = 11u; i <= 14u; i++) {
        uint32_t v = 0u;
        os_queue_recv(&g_q, &v);
        if (v != i) {
            order = false;
        }
    }
    check(order, "order preserved across blocking send");
}

static void test_lfqueue(void)
{
    section(8, "lock-free SPSC queue");

    // Task-side semantics on a private instance: capacity N holds N-1.
    os_spsc_queue_t q;
    uint32_t st[4];
    check(lfqueue_init(&q, st, sizeof(uint32_t), 4u) == 0, "lfqueue_init");
    check(get_read_location(&q) == NULL, "empty reads NULL");
    for (uint32_t i = 0u; i < 3u; i++) {
        uint32_t *w = (uint32_t *)get_write_location(&q);
        check(w != NULL, "write slot available");
        if (w) {
            *w = 100u + i;
            update_write_index(&q);
        }
    }
    check(get_write_location(&q) == NULL, "full (capacity-1) writes NULL");
    bool order = true;
    for (uint32_t i = 0u; i < 3u; i++) {
        uint32_t *r = (uint32_t *)get_read_location(&q);
        if (!r || *r != 100u + i) {
            order = false;
        }
        if (r) {
            update_read_index(&q);
        }
    }
    check(order, "SPSC order");

    // ISR producer -> task consumer: 2000 software-pended interrupts
    // writing a sequence, drained as we go, must arrive intact and in
    // order with zero overflows.
    check(lfqueue_init(&g_lf, g_lf_storage, sizeof(uint32_t), 8u) == 0, "isr lfqueue_init");
    g_lf_seq = 0u;
    g_lf_overflow = 0u;
    g_isr_mode = ISR_MODE_LF;
    uint32_t expected = 0u;
    bool intact = true;
    for (uint32_t i = 0u; i < 2000u; i++) {
        trigger_test_irq();
        if ((i & 3u) == 3u) { // drain in bursts to exercise partial fills
            uint32_t *r;
            while ((r = (uint32_t *)get_read_location(&g_lf)) != NULL) {
                if (*r != expected++) {
                    intact = false;
                }
                update_read_index(&g_lf);
            }
        }
    }
    {
        uint32_t *r;
        while ((r = (uint32_t *)get_read_location(&g_lf)) != NULL) {
            if (*r != expected++) {
                intact = false;
            }
            update_read_index(&g_lf);
        }
    }
    g_isr_mode = ISR_MODE_NONE;
    check(g_isr_count >= 2000u, "all test IRQs fired");
    check(g_lf_overflow == 0u, "no overflow while drained");
    check(intact && expected == 2000u, "ISR->task sequence intact");
}

static void test_mempool(void)
{
    section(9, "mempool");

    static uint8_t buf[4u * 32u] __attribute__((aligned(8)));
    os_mempool_t pool;
    void *blocks[4];

    os_mempool_init(&pool, buf, 32u, 4u);
    check(pool.free_count == 4u, "init free_count");

    bool uniq = true;
    for (uint32_t i = 0u; i < 4u; i++) {
        blocks[i] = os_mempool_alloc(&pool);
        check(blocks[i] != NULL, "alloc");
        for (uint32_t j = 0u; j < i; j++) {
            if (blocks[i] == blocks[j]) {
                uniq = false;
            }
        }
        if (blocks[i]) {
            memset(blocks[i], (int)(0xA0u + i), 32u);
        }
    }
    check(uniq, "blocks distinct");
    check(os_mempool_alloc(&pool) == NULL, "exhausted returns NULL");

    bool pattern = true;
    for (uint32_t i = 0u; i < 4u; i++) {
        uint8_t *p = (uint8_t *)blocks[i];
        for (uint32_t j = 0u; j < 32u; j++) {
            if (p[j] != (uint8_t)(0xA0u + i)) {
                pattern = false;
            }
        }
    }
    check(pattern, "no block overlap (patterns intact)");

    check(os_mempool_free(&pool, buf + 1) == -1, "misaligned free rejected");
    check(os_mempool_free(&pool, buf + sizeof(buf)) == -1, "out-of-range free rejected");
    for (uint32_t i = 0u; i < 4u; i++) {
        check(os_mempool_free(&pool, blocks[i]) == 0, "free");
    }
    check(pool.free_count == 4u, "free_count restored");
    check(os_mempool_alloc(&pool) != NULL, "alloc after refill");
}

static void test_task_accounting_and_capacity(void)
{
    section(10, "task accounting + capacity");

    check(os_task_create(OS_TASK_HIGH, NULL, NULL, 128, "bad") == -1, "NULL entry rejected");
    check(os_task_create((os_task_priority_t)99, sleeper, NULL, 128, "bad") == -1,
          "invalid priority rejected");
    check(os_task_create(OS_TASK_LOW, sleeper, NULL, OS_TASK_STACK_WORDS + 1u, "bad") == -1,
          "oversized stack rejected");

    // Walk the task list: every task we know about must be registered,
    // and the runner must have accumulated run cycles.
    uint32_t count = 0u;
    bool found_runner = false, found_idle = false;
    struct os_tcb_t *runner_tcb = NULL;
    for (struct os_tcb_t *t = os_task_list_head(); t != NULL; t = os_task_list_next(t)) {
        const char *n = os_task_name(t);
        count++;
        if (str_eq(n, "kt_runner")) {
            found_runner = true;
            runner_tcb = t;
        }
        if (str_eq(n, "idle")) {
            found_idle = true;
        }
    }
    check(found_runner, "runner in task list");
    check(found_idle, "idle in task list");
    check(runner_tcb == NULL || os_task_reset_run_cycles(runner_tcb) > 0u,
          "runner accumulated run cycles");

    // Stack blocks are the scarce resource (8 fixed blocks, one per task
    // including idle). Creating sleepers until failure must succeed for
    // exactly the remaining blocks -- no leak, no phantom slot.
    uint32_t expected = OS_TASK_STACK_COUNT - count;
    uint32_t created = 0u;
    while (os_task_create(OS_TASK_LOW, sleeper, NULL, 128, "kt_sleeper") == 0) {
        created++;
        if (created > OS_TASK_STACK_COUNT) {
            break; // runaway guard
        }
    }
    dbg_print_field_u32("tasks_before:", count);
    dbg_print_field_u32("extra_created:", created);
    dbg_puts("\r\n");
    check(created == expected, "slot accounting exact (alloc until exhaustion)");
    check(os_task_create(OS_TASK_LOW, sleeper, NULL, 128, "bad") == -1,
          "create after exhaustion rejected");
}

static void kt_runner(void *arg)
{
    (void)arg;

#ifdef STM32F405xx
    os_delay_ticks(os_ticks_from_ms(2000)); // let the USB CDC port enumerate
#endif

    dbg_puts("\r\n=== kernel_test: start ===\r\n");

    NVIC_ISER0 |= TEST_IRQ_BIT; // enable the software test IRQ once

    test_tick_and_clock();
    test_semaphores();
    test_isr_semaphore();
    test_mutex_basics();
    test_mutex_handoff();
    test_priority_inheritance();
    test_round_robin_and_registers();
    test_queue();
    test_lfqueue();
    test_mempool();
    test_task_accounting_and_capacity();

    dbg_puts("=== kernel_test: totals ===\r\n");
    dbg_print_field_u32("pass:", g_kt_pass);
    dbg_print_field_u32("fail:", g_kt_fail);
    dbg_puts("\r\n");
    g_kt_done = 1u;

    for (;;) {
        os_delay_ticks(os_ticks_from_ms(5000));
        dbg_print_field_u32("kernel_test done, pass:", g_kt_pass);
        dbg_print_field_u32("fail:", g_kt_fail);
        dbg_puts("\r\n");
    }
}

void os_app_main(void)
{
    for (uint32_t i = 0u; i < KT_SECTIONS; i++) {
        g_kt_results[i] = 0xFFFFFFFFu;
    }

    os_sem_init(&g_go_high, 0);
    os_sem_init(&g_done_high, 0);
    os_sem_init(&g_go_low, 0);
    os_sem_init(&g_done_low, 0);
    os_sem_init(&g_sem_a, 0);
    os_sem_init(&g_low_locked, 0);
    os_sem_init(&g_rr_go, 0);
    os_sem_init(&g_rr_done, 0);
    os_mutex_init(&g_mtx);

#ifdef STM32F405xx
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
#endif
    os_task_create(OS_TASK_MEDIUM, kt_runner, NULL, 512, "kt_runner");
    os_task_create(OS_TASK_HIGH, worker_high, NULL, 256, "kt_high");
    os_task_create(OS_TASK_LOW, worker_low, NULL, 256, "kt_low");
    os_task_create(OS_TASK_MEDIUM, rr_worker, (void *)0, 256, "kt_rr_a");
    os_task_create(OS_TASK_MEDIUM, rr_worker, (void *)1, 256, "kt_rr_b");
}
