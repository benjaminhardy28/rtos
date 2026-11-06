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
