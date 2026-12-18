// Kernel level, platform agnostic CI tests. This file is the harness and the
// entry app, the tests live one subsystem per file in tests/kernel/.

// Build: make build BOARD=stm32f103 APP_SRC=tests/kernel_test.c
// Results go over RTT and into a RAM readable block (g_kt_results, "KTES").

#include "kernel/kernel_test.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "../include/os/semaphore.h"
#include "../include/os/bench.h"
#include "../include/os/rtt.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

volatile uint32_t g_reached_main;

// Software pended test interrupt, no peripheral, pure NVIC
#define NVIC_ISER0   (*(volatile uint32_t *)0xE000E100u)
#define NVIC_ISPR0   (*(volatile uint32_t *)0xE000E200u)
#define TEST_IRQ_BIT (1u << 8) // EXTI2_IRQn == 8 maps to ISER0/ISPR0 bit 8

// Results block signifier
#define KT_MAGIC    0x4B544553u // "KTES"
#define KT_SECTIONS 16u
volatile uint32_t g_kt_magic = KT_MAGIC;
volatile uint32_t g_kt_pass, g_kt_fail, g_kt_done;
volatile uint32_t g_kt_results[KT_SECTIONS]; // per section fail count, 0xFFFFFFFF = not run

static uint32_t s_section;

static void kt_put_u32(uint32_t v)
{
    char buf[10];
    uint32_t len = u32_to_str(v, buf);
    os_rtt_write(buf, len);
}

void kt_section(uint32_t idx, const char *name)
{
    s_section = idx;
    g_kt_results[idx] = 0u;
    os_rtt_puts("--- ");
    os_rtt_puts(name);
    os_rtt_puts("\r\n");
}

void kt_check(bool ok, const char *what)
{
    if (ok) {
        g_kt_pass++;
        return;
    }
    g_kt_fail++;
    g_kt_results[s_section]++;
    os_rtt_puts("FAIL ");
    os_rtt_puts(what);
    os_rtt_puts("\r\n");
}

uint32_t kt_us_now(void)
{
    // DWT_CYCCNT is already running (os_boot_main gates it on)
    return os_bench_clock_now() / (OS_CPU_HZ / 1000000u);
}

bool kt_spin_until(volatile uint32_t *flag, uint32_t timeout_us)
{
    uint32_t t0 = kt_us_now();

    while (*flag == 0u) {
        if (kt_us_now() - t0 > timeout_us) {
            return false;
        }
    }
    return true;
}

// ISR side of the software pended EXTI2 test interrupt
volatile uint32_t g_kt_isr_count;
static kt_isr_hook_t volatile s_isr_hook;

void kt_set_isr_hook(kt_isr_hook_t hook)
{
    s_isr_hook = hook;
}

void EXTI2_IRQHandler(void)
{
    // Pended via NVIC_ISPR so entry alone clears the pending bit.
    // Nothing to acknowledge, no EXTI peripheral involved.
    g_kt_isr_count++;
    if (s_isr_hook != NULL) {
        s_isr_hook();
    }
}

void kt_trigger_test_irq(void)
{
    NVIC_ISPR0 = TEST_IRQ_BIT;
    __asm volatile("dsb \n isb \n"); // pend and let it preempt before the caller's next line
}

// Two persistent workers (HIGH and LOW) run one job per go signal. Tests use
// them to orchestrate cross priority behavior since there is no task delete.
static os_sem_t g_go_high, g_done_high, g_go_low, g_done_low;
static kt_job_t volatile g_job_high, g_job_low;

static void worker_high(void *arg)
{
    (void)arg;
    for (;;) {
        os_sem_take(&g_go_high);
        g_job_high();
        os_sem_give(&g_done_high);
    }
}

static void worker_low(void *arg)
{
    (void)arg;
    for (;;) {
        os_sem_take(&g_go_low);
        g_job_low();
        os_sem_give(&g_done_low);
    }
}

void kt_start_high(kt_job_t job)
{
    g_job_high = job;
    os_sem_give(&g_go_high);
}

void kt_wait_high(void)
{
    os_sem_take(&g_done_high);
}

void kt_start_low(kt_job_t job)
{
    g_job_low = job;
    os_sem_give(&g_go_low);
}

void kt_wait_low(void)
{
    os_sem_take(&g_done_low);
}

static void kt_runner(void *arg)
{
    (void)arg;

    os_rtt_puts("\r\n=== kernel_test: start ===\r\n");

    NVIC_ISER0 |= TEST_IRQ_BIT; // enable the software test IRQ once

    kt_tick_tests();
    kt_semaphore_tests();
    kt_mutex_tests();
    kt_sched_tests();
    kt_queue_tests();
    kt_lfqueue_tests();
    kt_mempool_tests();
    kt_deadline_tests();
    kt_task_tests(); // exhausts task slots so keep last

    os_rtt_puts("=== kernel_test: totals ===\r\npass: ");
    kt_put_u32(g_kt_pass);
    os_rtt_puts(" fail: ");
    kt_put_u32(g_kt_fail);
    os_rtt_puts("\r\n");
    g_kt_done = 1u;

    for (;;) {
        os_delay_ticks(os_ticks_from_ms(5000));
    }
}

void os_app_main(void)
{
    g_reached_main = 0xA5A5A5A5;

    for (uint32_t i = 0u; i < KT_SECTIONS; i++) {
        g_kt_results[i] = 0xFFFFFFFFu;
    }

    os_sem_init(&g_go_high, 0);
    os_sem_init(&g_done_high, 0);
    os_sem_init(&g_go_low, 0);
    os_sem_init(&g_done_low, 0);

    os_task_create(OS_TASK_MEDIUM, kt_runner, NULL, 256);
    os_task_create(OS_TASK_HIGH, worker_high, NULL, 256);
    os_task_create(OS_TASK_LOW, worker_low, NULL, 256);
    kt_sched_workers_create(); // two MEDIUM round robin workers

    // Task count here must match KT_BOOT_TASKS (kernel_test.h)
}
