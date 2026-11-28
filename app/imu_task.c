#include "imu_task.h"
#include "imu.h"
#include "debug_print.h"
#include "imu_state.h"
#include "../include/os/rtt.h"
#include "../include/os/tick.h"
#include "../include/os/clock_us.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define IMU_BUS SPI_BUS_1

// Must match the FS_SEL config imu_init() actually writes (see
// ICM_ACCEL_FS_SEL_8G / ICM_GYRO_FS_SEL_2000_DPS in bsp/stm32f405/imu.c).
// No automatic check exists if that config ever changes without this.
#define IMU_INT16_FULL_SCALE 32768.0
#define IMU_ACCEL_FS_G       8.0
#define IMU_GYRO_FS_DPS      2000.0
#define IMU_GRAVITY_MPS2     9.80665
#define IMU_DEG_TO_RAD       0.017453292519943295 // pi/180

#define IMU_ACCEL_SCALE (IMU_ACCEL_FS_G * IMU_GRAVITY_MPS2 / IMU_INT16_FULL_SCALE) // counts -> m/s^2
#define IMU_GYRO_SCALE  (IMU_GYRO_FS_DPS * IMU_DEG_TO_RAD / IMU_INT16_FULL_SCALE)  // counts -> rad/s

volatile int g_imu_init_result;

int g_in_task_0 = 0;

// Per-sample extension point: called after every imu_state_publish() with
// the converted body rates and the publish timestamp. The default is a
// no-op; app/bringup/rate_loop_test.c overrides it (strong definition) to
// feed flight_gyro_push() without this shared file knowing about the rate
// loop. Same weak-override pattern as the ISR handlers in startup.c.
__attribute__((weak)) void imu_sample_hook(uint64_t capture_us, const double angular_rate_radps[3])
{
    (void)capture_us;
    (void)angular_rate_radps;
}

void imu_task(void *arg)
{
    imu_sample_t sample;
    uint32_t imu_seq = 0u;

    (void)arg;

    g_imu_init_result = imu_init(IMU_BUS);
    if (g_imu_init_result != 0) {
        dbg_print_field_i32("imu_init failed, result:", g_imu_init_result);
        dbg_puts("\r\n");
        for (;;) {
            os_delay_ticks(os_ticks_from_ms(1000));
        }
    }

    imu_state_init();

    for (;;) {
        // Block for the data-ready pulse BEFORE reading: reading first
        // published an all-zero sample marked valid on the very first
        // iteration (observed on hardware), because the chip hadn't
        // produced anything yet when imu_init() returned.
        imu_wait_for_sample();

        g_in_task_0 = 1;
        imu_read(&sample);
        g_in_task_0 = 2;

        // Raw-count debug print, decimated: at the gyro-driven sample rates
        // (1kHz ICM42688P on the F405, 3.2kHz BMI270 on the F411) printing
        // every sample floods either backend -- a ~60-byte line at 3.2kHz is
        // ~190KB/s against RTT's 2KB buffer, so nearly everything would drop
        // and the CPU would burn formatting it. Every 16384th sample (~5s at
        // 3.2kHz) is enough for a liveness check; anything more frequent
        // showed up as >1.25ms sample gaps that fault the rate loop's gyro
        // continuity contract (observed on the F411 bench).
        if ((imu_seq & 0x3FFFu) == 0u) {
            dbg_print_field("ax:", sample.ax);
            dbg_print_field("ay:", sample.ay);
            dbg_print_field("az:", sample.az);
            dbg_print_field("gx:", sample.gx);
            dbg_print_field("gy:", sample.gy);
            dbg_print_field("gz:", sample.gz);
            dbg_puts("\r\n");
        }

        // Axis mapping passed through unchanged, chip X/Y/Z as wired on
        // this board, not yet verified against the body frame
        // flight_controller.h assumes. Needs a bench check before trusting it.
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

        // No per-sample health signal from this sensor, unlike MSPv2's
        // quality byte. WHO_AM_I was only checked once at imu_init(); valid
        // is unconditionally true until a real per-sample check exists.
        uint64_t capture_us = os_clock_us_now();

        imu_state_publish(specific_force_mps2, angular_rate_radps, ++imu_seq, capture_us, true);
        imu_sample_hook(capture_us, angular_rate_radps);
    }
}
