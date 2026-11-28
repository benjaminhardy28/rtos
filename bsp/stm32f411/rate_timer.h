// TIM2-based periodic wake source for the fast rate/PID task. The OS tick
// is 1ms -- far too coarse for the rate loop's 500us slots and its
// now-slot <= period/2 delivery contract (flight_rate_step), so the task
// blocks on a dedicated hardware timer interrupt instead, same
// ISR-gives-semaphore pattern as the IMU's EXTI1 data-ready wake.
//
// TIM2 is free on this board (no DSHOT here, unlike the F405 where TIM2/
// TIM3 are claimed) and 32-bit, clocked at 100MHz (PCLK1 50MHz x2, see
// clock.c's APB1 /2 prescaler).
#pragma once
#include <stdint.h>

// Starts TIM2 firing every period_us microseconds, with the FIRST update
// after first_delay_us (1..period_us) -- the counter is preloaded so the
// interrupt train can be phase-aligned to an externally chosen epoch
// (flight_rate_step demands delivery within period/2 of each slot
// boundary, so the timer edges must land on the slot grid, not at an
// arbitrary phase). Call from the task that will consume the ticks,
// before the first rate_timer_wait().
void rate_timer_init(uint32_t period_us, uint32_t first_delay_us);

// Blocks the calling task until the next TIM2 update interrupt. Ticks are
// counted by a semaphore, so a late caller sees queued wakes rather than
// missing them -- the caller is responsible for mapping wakes onto its
// slot grid (see app/bringup/rate_loop_test.c).
void rate_timer_wait(void);
