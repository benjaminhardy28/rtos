#pragma once

#include <stdint.h>

// Single source of truth for the scheduler's tick rate -- systick_init()'s
// call site and os_ticks_from_ms()'s conversion both derive from this, so
// changing the tick rate can't desync one from the other.
#define OS_TICK_HZ 1000u

uint32_t os_tick_get(void);
uint32_t os_ticks_from_ms(uint32_t ms);
void os_delay_ticks(uint32_t ticks);
