// Scheduler tests: same priority round robin, and core register (r4 to r11)
// preservation across real PendSV context switches. Runner is MEDIUM.

#include "kernel_test.h"
#include "../../include/os/task.h"
#include "../../include/os/semaphore.h"
#include <stdint.h>
#include <stddef.h>

// Fills r4 to r10 with seed values, parks the out pointer in r11, yields, then
// stores r4 to r11 back out. PendSV must preserve all of them per AAPCS.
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

static os_sem_t g_rr_go, g_rr_done;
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

// Called from os_app_main since there is no task delete, so the two MEDIUM
// workers must exist from boot
void kt_sched_workers_create(void)
{
    os_sem_init(&g_rr_go, 0);
    os_sem_init(&g_rr_done, 0);
    os_task_create(OS_TASK_MEDIUM, rr_worker, (void *)0, 256);
    os_task_create(OS_TASK_MEDIUM, rr_worker, (void *)1, 256);
}

void kt_sched_tests(void)
{
    kt_section(6, "round robin + register preservation");

    g_rr_count[0] = g_rr_count[1] = 0u;
    g_rr_reg_fail[0] = g_rr_reg_fail[1] = 0u;
    g_rr_run = 1u;
    os_sem_give(&g_rr_go);
    os_sem_give(&g_rr_go);

    // Three MEDIUM tasks (us and two workers) yielding in a ring. Timebox it,
    // the counters prove the ring actually rotated.
    for (uint32_t i = 0u; i < 3000u; i++) {
        os_yield();
    }
    g_rr_run = 0u;
    os_sem_take(&g_rr_done);
    os_sem_take(&g_rr_done);

    kt_check(g_rr_count[0] > 500u, "rr worker A got CPU share");
    kt_check(g_rr_count[1] > 500u, "rr worker B got CPU share");
    kt_check(g_rr_reg_fail[0] == 0u, "worker A r4-r11 preserved across switches");
    kt_check(g_rr_reg_fail[1] == 0u, "worker B r4-r11 preserved across switches");
}
