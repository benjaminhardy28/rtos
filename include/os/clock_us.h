#pragma once

#include <stdint.h>

// Real microsecond resolution monotonic clock, built on the DWT cycle
// counter rather than the 1ms OS tick. os_bench_clock_init() must
// already have run (see kernel/main.c) before this is called.
void os_clock_us_init(void);

// Monotonic microseconds since os_clock_us_init(). Safe to call from
// multiple tasks; internally protected against torn reads of its own
// bookkeeping, same as any other shared state in this codebase.
uint64_t os_clock_us_now(void);
