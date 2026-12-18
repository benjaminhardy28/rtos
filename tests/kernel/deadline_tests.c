// Periodic wait tests: anchor on first call, drift free cadence under load,
// miss counting on overrun, skip ahead release, and rate change re anchor.

// Reads the runner's own TCB via g_current, same kernel internal reach as
// the mempool and kalloc includes elsewhere in the suite

#include "kernel_test.h"
#include "../../include/os/tick.h"
#include "../../kernel/task.h"
#include <stdint.h>

static void busy_ticks(uint32_t n)
{
    uint32_t start = os_tick_get();
    while (os_tick_get() - start < n) {
    }
}

void kt_deadline_tests(void)
{
    kt_section(11, "periodic wait + deadline tracking");

    uint32_t m0 = g_current->deadlines_missed;

    // First call anchors at the current tick and sleeps one full period
    uint32_t t0 = os_tick_get();
    os_task_wait_period(5);
    uint32_t dt = os_tick_get() - t0;
    kt_check(dt >= 4u && dt <= 6u, "first call anchors and sleeps one period");
    kt_check(g_current->deadlines_missed == m0, "anchor counts no miss");

    // Four cycles each doing ~2 ticks of work must hold a 5 tick cadence.
    // A relative delay would drift to ~28, absolute releases stay at 20.
    t0 = os_tick_get();
    for (uint32_t i = 0u; i < 4u; i++) {
        busy_ticks(2);
        os_task_wait_period(5);
    }
    dt = os_tick_get() - t0;
    kt_check(dt >= 19u && dt <= 22u, "cadence holds under work (no drift)");
    kt_check(g_current->deadlines_missed == m0, "on time cycles count no miss");

    // Overrun by 12 ticks on a 5 tick period: 7 late = 2 whole periods blown,
    // and the next release skips ahead so the sleep is short, not negative
    busy_ticks(12);
    t0 = os_tick_get();
    os_task_wait_period(5);
    dt = os_tick_get() - t0;
    kt_check(g_current->deadlines_missed == m0 + 2u, "overrun counted per missed period");
    kt_check(dt >= 2u && dt <= 4u, "release skipped into the future");

    // Changing rate re anchors instead of counting a bogus miss
    t0 = os_tick_get();
    os_task_wait_period(3);
    dt = os_tick_get() - t0;
    kt_check(dt >= 2u && dt <= 4u, "rate change sleeps the new period");
    kt_check(g_current->deadlines_missed == m0 + 2u, "rate change counts no miss");
}
