// Semaphore tests: counting semantics, blocking take with preemptive wake
// from a task side give, and the same wake driven from ISR context.

#include "kernel_test.h"
#include "../../include/os/semaphore.h"
#include "../../include/os/tick.h"
#include <stdint.h>
#include <stddef.h>

static os_sem_t g_sem_a;
static volatile uint32_t g_flag;
static volatile uint32_t g_wake_t, g_isr_t;

// JOBS

static void job_sem_take_a(void)
{
    os_sem_take(&g_sem_a);
    g_wake_t = kt_us_now();
    g_flag = 1u;
}

// ISR HOOK

static void isr_give_sem(void)
{
    g_isr_t = kt_us_now();
    os_sem_give(&g_sem_a);
}

// TESTS

static void test_semaphores(void)
{
    kt_section(1, "semaphores");

    os_sem_t s;
    kt_check(os_sem_init(&s, 3) == 0, "sem_init");
    kt_check(os_sem_init(NULL, 0) == -1, "init NULL rejected");

    uint32_t t0 = kt_us_now();
    kt_check(os_sem_take(&s) == 0 && os_sem_take(&s) == 0 && os_sem_take(&s) == 0,
             "counting take x3");
    kt_check(kt_us_now() - t0 < 1000u, "counting takes did not block");
    kt_check(os_sem_give(&s) == 0 && os_sem_give(&s) == 0, "give x2");
    kt_check(os_sem_take(&s) == 0 && os_sem_take(&s) == 0, "take the 2 back");

    // HIGH worker blocks on an empty semaphore. Our give must wake it and let
    // it preempt us before os_sem_give returns to this MEDIUM task.
    g_flag = 0u;
    kt_start_high(job_sem_take_a);
    os_delay_ticks(2); // let the worker reach the blocking take
    kt_check(g_flag == 0u, "worker actually blocked");
    uint32_t t_give = kt_us_now();
    os_sem_give(&g_sem_a);
    kt_check(g_flag == 1u, "give woke HIGH waiter preemptively");
    kt_check(g_wake_t >= t_give && g_wake_t - t_give < 500u, "task-give wake latency");
    kt_wait_high();
}

static void test_isr_semaphore(void)
{
    kt_section(2, "ISR semaphore give");

    g_flag = 0u;
    g_kt_isr_count = 0u;
    kt_set_isr_hook(isr_give_sem);
    kt_start_high(job_sem_take_a);
    os_delay_ticks(2);
    kt_check(g_flag == 0u, "worker blocked pre-IRQ");

    kt_trigger_test_irq();
    // The ISR gives the semaphore. The woken HIGH task must have run to
    // completion before we (MEDIUM) execute this line.
    kt_check(g_kt_isr_count == 1u, "test IRQ fired once");
    kt_check(g_flag == 1u, "ISR give woke HIGH waiter preemptively");
    kt_check(g_wake_t >= g_isr_t && g_wake_t - g_isr_t < 500u, "ISR-to-task wake latency");
    kt_wait_high();
    kt_set_isr_hook(NULL);
}

void kt_semaphore_tests(void)
{
    os_sem_init(&g_sem_a, 0);

    test_semaphores();
    test_isr_semaphore();
}
