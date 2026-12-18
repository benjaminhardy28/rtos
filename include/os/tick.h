#pragma once

#include <stdint.h>

uint32_t os_tick_get(void);
uint32_t os_ticks_from_ms(uint32_t ms);
void os_delay_ticks(uint32_t ticks);

// Drift free periodic wait, sleeps to the next absolute release of a fixed
// cycle. Tracks missed deadlines in the TCB, period 0 is a no op.
void os_task_wait_period(uint32_t period_ticks);
