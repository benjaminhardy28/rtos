#include "../include/os/app.h"
#include "../include/os/bench.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "../include/os/rtt.h"
#include "../include/os/rtt_print.h"
#include <stdint.h>

// Alternate app (make bench-sched, or build APP_SRC=benchmark/bench_yield_app.c):
// measures voluntary context-switch cost by ping-ponging os_yield() between two
// OS_TASK_MEDIUM tasks. os_yield() rotates the ready queue within a priority
// level, so each timed os_yield() in bench_task switches to partner_task, which
// immediately yields back -- exactly 2 switches per round. Each switch covers
// the full path a task actually pays: os_yield (rotate + schedule under
// PRIMASK), PendSV entry, register save, os_commit_switch, restore, exception
// return.

#define BENCH_ROUNDS 1000u

static void partner_task(void *arg)
{
    (void)arg;
    for (;;) {
        os_yield();
    }
}

static void bench_task(void *arg)
{
    (void)arg;

    os_task_create(OS_TASK_MEDIUM, partner_task, (void *)0, 256, "partner");

    for (;;) {
        uint32_t sum = 0u;
        uint32_t min = 0xFFFFFFFFu;
        uint32_t max = 0u;
        uint32_t i;

        for (i = 0; i < BENCH_ROUNDS; i++) {
            uint32_t start = os_bench_clock_now();
            os_yield(); // round trip: switch to partner + its yield back
            uint32_t delta = os_bench_clock_now() - start;

            sum += delta;
            if (delta < min) min = delta;
            if (delta > max) max = delta;
        }

        // Per-switch = half a round trip. min is the clean path (no tick
        // preemption); max catches rounds a SysTick landed in; avg carries a
        // few cycles of DWT-read + loop overhead per round on top of the
        // switches themselves.
        print_field_u32("rounds:", BENCH_ROUNDS);
        print_field_u32("avg_switch_cyc:", sum / (2u * BENCH_ROUNDS));
        print_field_u32("min_switch_cyc:", min / 2u);
        print_field_u32("max_switch_cyc:", max / 2u);
        os_rtt_puts("\n");

        os_delay_ticks(os_ticks_from_ms(1000));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_MEDIUM, bench_task, (void *)0, 256, "bench");
}
