#include "imu_task.h"
#include "imu.h"
#include "usb_cdc.h"
#include "usb_cdc_print.h"
#include "imu_state.h"
#include "../include/os/rtt.h"
#include "../include/os/tick.h"
#include "../include/os/clock_us.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define IMU_BUS SPI_BUS_1

// Must match the FS_SEL config imu_init() actually writes (see
// ICM_ACCEL_FS_SEL_8G / ICM_GYRO_FS_SEL_2000_DPS in bsp/stm32f405/imu.c) --
// this conversion has no independent way to detect a mismatch if that
// config ever changes without this being updated too.
#define IMU_INT16_FULL_SCALE 32768.0
#define IMU_ACCEL_FS_G       8.0
#define IMU_GYRO_FS_DPS      2000.0
#define IMU_GRAVITY_MPS2     9.80665
#define IMU_DEG_TO_RAD       0.017453292519943295 // pi/180

#define IMU_ACCEL_SCALE (IMU_ACCEL_FS_G * IMU_GRAVITY_MPS2 / IMU_INT16_FULL_SCALE) // counts -> m/s^2
#define IMU_GYRO_SCALE  (IMU_GYRO_FS_DPS * IMU_DEG_TO_RAD / IMU_INT16_FULL_SCALE)  // counts -> rad/s

volatile int g_imu_init_result;

int g_in_task_0 = 0;

void imu_task(void *arg)
{
    imu_sample_t sample;
    uint32_t imu_seq = 0u;

    (void)arg;

    g_imu_init_result = imu_init(IMU_BUS);
    if (g_imu_init_result != 0) {
        char buf[8];
        uint32_t len;

        usb_cdc_write((const uint8_t *)"imu_init failed, result=", 25u);
        len = i32_to_str(g_imu_init_result, buf);
        usb_cdc_write((const uint8_t *)buf, len);
        usb_cdc_write((const uint8_t *)"\r\n", 2u);
        for (;;) {
            os_delay_ticks(os_ticks_from_ms(1000));
        }
    }

    imu_state_init();

    for (;;) {
        g_in_task_0 = 1;
        imu_read(&sample);
        g_in_task_0 = 2;

        usb_cdc_print_field("ax:", sample.ax);
        usb_cdc_print_field("ay:", sample.ay);
        usb_cdc_print_field("az:", sample.az);
        usb_cdc_print_field("gx:", sample.gx);
        usb_cdc_print_field("gy:", sample.gy);
        usb_cdc_print_field("gz:", sample.gz);

        // Axis mapping passed through unchanged -- chip X/Y/Z as wired on
        // this board, not yet verified against the body frame
        // flight_controller.h assumes (per its position_ned_m/
        // yaw_pitch_roll_rad naming). Needs a bench check (rotate a known
        // axis, confirm sign) before trusting orientation -- same kind of
        // open item as tof_flow_task.c's flow scale factor.
        double specific_force_mps2[3] = {
            sample.ax * IMU_ACCEL_SCALE,
            sample.ay * IMU_ACCEL_SCALE,
            sample.az * IMU_ACCEL_SCALE,
        };
        double angular_rate_radps[3] = {
            sample.gx * IMU_GYRO_SCALE,
            sample.gy * IMU_GYRO_SCALE,
            sample.gz * IMU_GYRO_SCALE,
        };

        // No per-sample health/quality signal from this sensor (unlike
        // MSPv2's quality byte) -- WHO_AM_I was only checked once, at
        // imu_init(). valid is unconditionally true until/unless a real
        // per-sample check (e.g. a self-test flag) exists.
        imu_state_publish(specific_force_mps2, angular_rate_radps, ++imu_seq, os_clock_us_now(), true);

        // ICM42688P gyro+accel  run at 1kHz ODR
        // Blocks on its INT1 data-ready pulse
        imu_wait_for_sample();
    }
}
