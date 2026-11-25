#pragma once

#include <stdint.h>

// Real microsecond-resolution monotonic clock, built on top of the DWT
// cycle counter (see benchmark/bench_clock.c) rather than the 1ms OS tick
// -- os_tick_get() only moves once per SysTick interrupt, too coarse to
// timestamp a ~1kHz IMU or measure a 5ms control loop's own jitter.
//
// os_bench_clock_init() must already have run (see kernel/main.c) before
// os_clock_us_init() -- this only wraps that counter, it doesn't start it.
void os_clock_us_init(void);

// Monotonic microseconds since os_clock_us_init(). Safe to call from
// multiple tasks -- internally protected against torn reads of its own
// bookkeeping, same as any other shared state in this codebase.
uint64_t os_clock_us_now(void);
