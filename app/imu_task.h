#pragma once

#include <stdint.h>

void imu_task(void *arg);

// Weak per-sample extension point, see imu_task.c. Overridden by
// app/bringup/rate_loop_test.c to feed the rate loop's gyro filter.
void imu_sample_hook(uint64_t capture_us, const double angular_rate_radps[3]);
