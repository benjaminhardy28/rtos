// Glue between the ICM42688P/ICM42605 gyro+accel (register-level driver,
// hand-written below -- no vendor sensor API exists for this chip the way
// Bosch's does for the BMI270) and spi.c (which owns the wire transport).
#pragma once
#include <stdint.h>
#include "spi.h"

typedef struct {
    int16_t ax, ay, az; // raw accel counts
    int16_t gx, gy, gz; // raw gyro counts
} imu_sample_t;

// Returns 0 on success, -1 if the WHO_AM_I check fails (wrong/no chip on the
// bus -- check wiring/CS/bus before assuming a register-sequencing bug).
int imu_init(spi_bus_t bus);

// imu_init() must have succeeded first.
void imu_read(imu_sample_t *out);

// imu_init() must have succeeded first. Blocks the calling task until the
// ICM42688P's INT1 data-ready pulse wakes it (see EXTI4_IRQHandler in imu.c)
// -- replaces polling imu_read() on a fixed OS tick delay.
void imu_wait_for_sample(void);
