#include "../include/os/app.h"
#include "../include/os/rtt.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "imu.h"   // resolved against $(BSP_DIR) by the Makefile -- board-agnostic, not F103-specific
#include "uart.h"
#include "mspv2.h"
#include "rtt_print.h"
#include <stddef.h>
#include <stdint.h>

#define IMU_BUS SPI_BUS_1
#define MTF02P_BAUD 115200u

volatile int g_imu_init_result; 

int g_in_task_0 = 0;

static void task0(void *arg)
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

        // Gyroscope: 800 Hz (every 0.8ms)
        // Accelerometer: 200 Hz (every .2ms)
        // Gyoscope is the most important data for flight loop. Sleep for 1ms (lowest possible time)
        // Acceleration data will change every ~4 task runs
        os_delay_ticks(os_ticks_from_ms(1));
    }
}

static void task1(void *arg)
{
    uint8_t byte;
    mspv2_sensor_data_t data;
    mspv2_sensor_kind_t kind;

    (void)arg;

    uart_init(MTF02P_BAUD);

    for (;;) {
        while (uart_read_byte(&byte)) {
            kind = mspv2_feed_byte(byte, &data);
            if (kind == MSPV2_SENSOR_RANGEFINDER) {
                print_field_u32("range_q:", data.quality);
                print_field_i32("dist_mm:", data.distance_mm);
                os_rtt_puts("\n");
            } else if (kind == MSPV2_SENSOR_OPTIC_FLOW) {
                print_field_u32("flow_q:", data.quality);
                print_field_i32("mx:", data.motion_x);
                print_field_i32("my:", data.motion_y);
                os_rtt_puts("\n");
            }
        }
        // sensor produces new data at 50Hz (20ms). 
        // Each message is around 14-18 bytes, each byte firing ISR to move into 128 byte ring buffer
        os_delay_ticks(os_ticks_from_ms(10));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_HIGH, task0, NULL, 256);
    os_task_create(OS_TASK_LOW, task1, NULL, 256);
}
