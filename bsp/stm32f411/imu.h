// Glue between Bosch's official BMI270 Sensor API (third_party/bmi270_sensor_api,
// which owns the chip protocol) and spi.c (which owns the wire transport).
// This file is just the read/write/delay callbacks plus our ODR/range picks.
#pragma once
#include <stdint.h>
#include "spi.h"

typedef struct {
    int16_t ax, ay, az; // raw accel counts
    int16_t gx, gy, gz; // raw gyro counts
} imu_sample_t;

// Returns 0 on success, a negative BMI2_E_* code on failure (see
// bmi2_defs.h) -- also check g_imu_dev.chip_id/info for more detail in GDB.
int imu_init(spi_bus_t bus);

// imu_init() must have succeeded first.
void imu_read(imu_sample_t *out);

// imu_init() must have succeeded first. Blocks the calling task until the
// BMI270's INT1 data-ready pulse wakes it (see EXTI1_IRQHandler in imu.c) --
// replaces polling imu_read() on a fixed OS tick delay.
void imu_wait_for_sample(void);

// Microsecond timestamp of the most recent INT1 data-ready pulse, stamped
// inside the ISR (scheduling-jitter-free). This is the capture time the
// rate loop's gyro filter wants -- see app/bringup/rate_loop_test.c.
uint64_t imu_last_drdy_us(void);
