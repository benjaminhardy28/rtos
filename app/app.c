#include "../include/os/app.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "imu_task.h"
#include "cpu_stats_task.h"
#include "tof_flow_task.h"
#include "usb_cdc.h"
#include <stddef.h>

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

void os_app_main(void)
{
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_HIGH, imu_task, NULL, 256, "imu"); // highest priority for PID
    os_task_create(OS_TASK_LOW, tof_flow_task, NULL, 256, "tof_flow"); // MicoAir MTF-02P on USART1 (T1/R1) -- see app/tof_flow_task.c
    os_task_create(OS_TASK_LOW, cpu_stats_task, NULL, 256, "cpu_stats"); // periodic %-CPU report, see app/cpu_stats_task.c
}
