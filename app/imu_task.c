#include "imu_task.h"
#include "imu.h"
#include "../include/os/rtt_print.h"
#include "../include/os/rtt.h"
#include "../include/os/tick.h"
#include <stddef.h>
#include <stdint.h>

#define IMU_BUS SPI_BUS_1

volatile int g_imu_init_result;

int g_in_task_0 = 0;

void imu_task(void *arg)
{
    imu_sample_t sample;

    (void)arg;

    g_imu_init_result = imu_init(IMU_BUS);
    if (g_imu_init_result != 0) {
        char buf[8];
        uint32_t len;

        os_rtt_puts("imu_init failed, result=");
        len = i32_to_str(g_imu_init_result, buf);
        os_rtt_write(buf, len);
        os_rtt_puts("\n");
        for (;;) {
            os_delay_ticks(os_ticks_from_ms(1000));
        }
    }

    for (;;) {
        g_in_task_0 = 1;
        imu_read(&sample);
        g_in_task_0 = 2;

        print_field("ax:", sample.ax);
        print_field("ay:", sample.ay);
        print_field("az:", sample.az);
        print_field("gx:", sample.gx);
        print_field("gy:", sample.gy);
        print_field("gz:", sample.gz);
        os_rtt_puts("\n");

        // Gyroscope: 800 Hz (every 1.25 ms)
        // Accelerometer: 200 Hz (every 5 ms)
        // Gyoscope is the most important data for flight loop. Sleep for 1ms (lowest possible time)
        // Acceleration data will change every ~5 task runs
        os_delay_ticks(os_ticks_from_ms(1));
    }
}
