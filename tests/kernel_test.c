// Kernel level, platform agnostic, CI tests.
//
// This file is the harness and entry app (APP_SRC); the tests themselves
// live one-subsystem-per-file in tests/kernel/, declared in
// tests/kernel/kernel_test.h and called from kt_runner below.

#include "kernel/kernel_test.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "../include/os/semaphore.h"
#include "../include/os/rtt.h"
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

volatile uint32_t g_reached_main;

// Results block signifier
#define KT_MAGIC    0x4B544553u // "KTES"
#define KT_SECTIONS 16u
volatile uint32_t g_kt_magic = KT_MAGIC;
volatile uint32_t g_kt_pass, g_kt_fail, g_kt_done;
volatile uint32_t g_kt_results[KT_SECTIONS];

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

// spin without yielding (tests prove preemption happened, not that we
// gave the CPU away)
bool kt_spin_until(volatile uint32_t *flag)
{
    for (uint32_t i = 0u; i < 2000000u; i++) {
        if (*flag != 0u) {
            return true;
        }
    }
    return false;
}

// Two persistent workers (HIGH and LOW) run one job per go-signal, so
// tests can orchestrate cross-priority behavior without burning the
// fixed task slots on throwaway tasks (there is no task delete).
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

// ---------------------------------------------------------------------

static void kt_runner(void *arg)
{
    (void)arg;

    os_rtt_puts("\r\n=== kernel_test: start ===\r\n");

    kt_mutex_tests();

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
}
