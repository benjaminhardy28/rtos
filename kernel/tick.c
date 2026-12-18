#include "tick.h"
#include <stdint.h>

uint32_t volatile g_tick;
static os_task_queue_t g_sleep_queue;

uint32_t os_tick_get(void)
{
  return g_tick;
}

uint32_t os_ticks_from_ms(uint32_t ms)
{
  return ms;
}

void os_delay_ticks(uint32_t ticks)
{
  uint32_t key;

  if (ticks == 0u) {
    os_yield();
    return;
  }

  key = os_port_irq_save();
  os_task_block_locked(&g_sleep_queue, ticks, false);
  os_port_irq_restore(key);
}

void os_task_wait_period(uint32_t period_ticks)
{
  uint32_t key;
  uint32_t now;
  uint32_t deadline;

  if (period_ticks == 0u) {
    return;
  }

  key = os_port_irq_save();
  now = os_tick_get();

  // period is either being set to a different value or set for the first time
  if (g_current->period != period_ticks) {
    g_current->period = period_ticks;
    g_current->release_tick = now;
  }

  deadline = g_current->release_tick + period_ticks;

  // check if deadline has passed
  if ((int32_t)(now - deadline) > 0) {
    uint32_t skipped = (now - deadline) / period_ticks + 1u; // calculate number of misses since deadline
    g_current->deadlines_missed += skipped;
    
    // increment the deadline, this is based on number of misses * period ticks to catch back up
    // note: the new deadline is not calculated based on "now", this prevents drift
    deadline += skipped * period_ticks;
  }

  g_current->release_tick = deadline; // update release tick

  if (deadline != now) { // finishing exactly on the boundary releases immediately
    os_task_block_locked(&g_sleep_queue, deadline - now, false);
  }
  os_port_irq_restore(key);
}

void SysTick_Handler(void)
{
  g_tick++;

  os_process_timeouts();

  if (g_current != NULL) {
    os_ready_queue_rotate(g_current);
  }

  os_schedule();

  if (g_current != g_next) {
    os_port_pendsv_trigger();
  }
}

