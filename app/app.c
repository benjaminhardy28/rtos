#include "../include/os/app.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "imu_task.h"
#include "cpu_stats_task.h"
#include "tof_flow_task.h"
#include "flight_task.h"
#include "debug_print.h"
#ifdef STM32F405xx
#include "usb_cdc.h"
#include "dshot.h"
#endif
#include <stddef.h>

// usb_cdc_poll_task and dshot_task are F405-only: the other boards debug
// over RTT (no USB CDC port to keep alive, see debug_print.h) and have no
// ESC wired, so neither task exists there at all.
#ifdef STM32F405xx
// Keeps the USB CDC debug port alive -- imu_task/cpu_stats_task both print
// over it (see their own files), since RTT needs a debug probe over SWD
// this board doesn't have. See bsp/stm32f405/usb_cdc.c for what tud_task()
// polling actually does.
static void usb_cdc_poll_task(void *arg)
{
    (void)arg;
    usb_cdc_init();

    for (;;) {
        usb_cdc_task();
        os_delay_ticks(1);
    }
}

// dshot_init() must run after clock_init() (so the 84MHz APB1-timer-clock
// math in dshot.c is actually correct), which happens inside os_start() --
// i.e. after os_app_main() has already returned. Same reasoning as
// usb_cdc_init()/imu_init() above: it has to run from inside a task body,
// not directly from os_app_main().
//
// Stage M3 (see dshot.h): continuously resends the DISARM command (value
// 0, the default every motor starts at) to all 4 motors. Nothing here
// commands a nonzero throttle -- that's M4/M5, deliberately not wired up
// yet. Propellers OFF regardless, since this is still unverified against
// real hardware.
static void dshot_task(void *arg)
{
    (void)arg;
    dshot_init();

    for (;;) {
        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(100));
    }
}
#endif

void os_app_main(void)
{
#ifdef STM32F405xx
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
#endif
    os_task_create(OS_TASK_HIGH, imu_task, NULL, 256, "imu"); // highest priority for PID
    os_task_create(OS_TASK_LOW, tof_flow_task, NULL, 256, "tof_flow"); // MicoAir MTF-02P on USART1 (T1/R1) -- see app/tof_flow_task.c
    os_task_create(OS_TASK_LOW, cpu_stats_task, NULL, 256, "cpu_stats"); // periodic %-CPU report, see app/cpu_stats_task.c
#ifdef STM32F405xx
    os_task_create(OS_TASK_LOW, dshot_task, NULL, 128, "dshot"); // Stage M1 motor timer bring-up, see bsp/stm32f405/dshot.c
#endif

    // Same priority as imu_task: both spend most of their time blocked
    // (interrupt wait / tick delay), so sharing a priority level doesn't
    // starve either one. Needs 1024 words (see kernel/kalloc.h),
    // flightLive_step() alone uses ~472 of them. Return value checked,
    // unlike the tasks above: silently failing to create this one would
    // mean the flight controller never runs at all, with no other signal.
    if (os_task_create(OS_TASK_HIGH, flight_task, NULL, 1024, "flight") != 0) {
        dbg_puts("flight_task creation failed\r\n");
    }
}
