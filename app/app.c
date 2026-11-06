#include "../include/os/app.h"
#include "../include/os/rtt.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "../bsp/stm32f103/imu.h"
#include "../bsp/stm32f103/uart.h"
#include "../bsp/stm32f103/mspv2.h"
#include "rtt_print.h"
#include <stddef.h>
#include <stdint.h>

#define IMU_BUS SPI_BUS_1
#define MTF02P_BAUD 115200u

volatile int g_imu_init_result; // watch in GDB -- 0 == ok, negative == BMI2_E_* code (see bmi2_defs.h); also check g_imu_dev.chip_id/info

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

        os_delay_ticks(os_ticks_from_ms(10)); // matches the 200Hz ACC ODR set in imu_init() -- gyro runs at 800Hz, ahead of this on purpose
    }
}

static void task1(void *arg)
{
    uint8_t byte;
    mspv2_sensor_data_t data;
    mspv2_sensor_kind_t kind;

    (void)arg;

    // Deliberately not called from os_app_main(): that runs before os_start() prevent clock issues with baud rate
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
        os_delay_ticks(os_ticks_from_ms(1)); // drain often enough that the 128-byte RX ring buffer never overflows mid-burst
    }
}


void os_app_main(void)
{

    os_task_create(OS_TASK_MEDIUM, task0, NULL, 256); // OS_TASK_STACK_WORDS (kalloc.h) caps this at 256
    os_task_create(OS_TASK_LOW, task1, NULL, 256); // lower priority than task0 (IMU) -- rangefinder/flow matters less than the fast gyro/accel loop
}
