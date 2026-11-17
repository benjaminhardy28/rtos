#include "../include/os/app.h"
#include "../include/os/task.h"
#include "imu_task.h"
#include "tof_flow_task.h"
#include "cpu_stats_task.h"
#include <stddef.h>

void os_app_main(void)
{
    // read in data from IMU and ToF/Flow sensors
    os_task_create(OS_TASK_HIGH, imu_task, NULL, 256, "imu"); // highest priority for PID
    os_task_create(OS_TASK_LOW, tof_flow_task, NULL, 256, "tof_flow"); // lower priority
    os_task_create(OS_TASK_LOW, cpu_stats_task, NULL, 256, "cpu_stats"); // periodic %-CPU report, see app/cpu_stats_task.c
}
