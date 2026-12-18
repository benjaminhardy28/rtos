// Tick and clock tests: delay wall time and tick count, ms to tick
// conversion, clock monotonicity and tick vs clock agreement.

#include "kernel_test.h"
#include "../../include/os/tick.h"
#include <stdint.h>
#include <stdbool.h>

void kt_tick_tests(void)
{
    kt_section(0, "tick/clock");

    uint32_t tick0 = os_tick_get();
    uint32_t t0 = kt_us_now();
    os_delay_ticks(10);
    uint32_t dt = kt_us_now() - t0;
    uint32_t dticks = os_tick_get() - tick0;

    // A delay of N ticks wakes on a tick boundary, just under N ms of real
    // time plus scheduling slack
    kt_check(dt >= 9000u && dt <= 13000u, "delay_ticks(10) wall time");
    kt_check(dticks >= 10u && dticks <= 11u, "delay_ticks(10) tick count");
    kt_check(os_ticks_from_ms(50) == 50u, "ticks_from_ms (1ms tick)");

    // kt_us_now wraps every ~171s and this runs well within the first wrap
    uint32_t prev = kt_us_now();
    bool mono = true;
    for (uint32_t i = 0u; i < 20000u; i++) {
        uint32_t now = kt_us_now();
        if (now < prev) {
            mono = false;
        }
        prev = now;
    }
    kt_check(mono, "cycle clock monotonic");

    t0 = kt_us_now();
    os_delay_ticks(50);
    dt = kt_us_now() - t0;
    kt_check(dt >= 49000u && dt <= 54000u, "tick vs cycle clock agreement");
}
