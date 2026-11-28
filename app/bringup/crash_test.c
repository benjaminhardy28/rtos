// Deliberately HardFaults ~2s after boot to validate the crash post-mortem
// path (arch/arm_cm/crash_dump.c): flash it, wait, then read g_crash_dump
// over the debug link and confirm magic/pc/task point at crash_task's
// bad write. NOT part of any soak -- this app's only job is to die.
//   make build BOARD=stm32f411 APP_SRC=app/bringup/crash_test.c
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../debug_print.h"
#include <stddef.h>
#include <stdint.h>

static void crash_task(void *arg)
{
    (void)arg;
    dbg_puts("crash_test: faulting in 2s\r\n");
    os_delay_ticks(os_ticks_from_ms(2000));
    *(volatile uint32_t *)0xCCCCCCCCu = 0xDEADBEEFu; // unmapped: BusFault -> escalates to HardFault
    dbg_puts("crash_test: still alive?! fault did not fire\r\n");
    for (;;) {
        os_delay_ticks(os_ticks_from_ms(1000));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_MEDIUM, crash_task, NULL, 256, "crasher");
}
