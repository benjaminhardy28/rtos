#include "../include/os/clock_us.h"
#include "../include/os/bench.h"
#include "../arch/arm_cm/port.h"

// microsecond level precision clock
// OS_CPU_HZ / 1,000,000 represents number clock cycles per microseconds
// divide g_cycle_accum by that number of cycles to get number of microseconds

static uint64_t g_cycle_accum;
static uint32_t g_last_raw;

void os_clock_us_init(void)
{
    g_cycle_accum = 0u;
    g_last_raw = os_bench_clock_now();
}

uint64_t os_clock_us_now(void)
{
    uint32_t primask;
    uint32_t raw;
    uint32_t delta;
    uint64_t result;

    primask = os_port_irq_save(); // guards g_last_raw/g_cycle_accum against concurrent callers

    raw = os_bench_clock_now();
    delta = raw - g_last_raw; // unsigned subtraction -- correct across DWT_CYCCNT's ~25.6s wraparound
    g_cycle_accum += delta;
    g_last_raw = raw;
    result = g_cycle_accum / (OS_CPU_HZ / 1000000u);

    os_port_irq_restore(primask);

    return result;
}
