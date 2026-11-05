#include "../include/os/app.h"
#include "../include/os/rtt.h"
#include "../include/os/task.h"
#include "../include/os/tick.h"
#include "../bsp/stm32f103/imu.h"
#include <stddef.h>
#include <stdint.h>

#define IMU_BUS SPI_BUS_1

volatile int g_imu_init_result; // watch in GDB -- 0 == ok, negative == BMI2_E_* code (see bmi2_defs.h); also check g_imu_dev.chip_id/info

int g_in_task_0 = 0;

static void print_field(const char *label, int16_t value)
{
    char buf[8];
    uint32_t len;

    os_rtt_puts(label);
    len = i32_to_str(value, buf);
    os_rtt_write(buf, len);
    os_rtt_puts(" ");
}

static void task0(void *arg)
{
    imu_sample_t sample;

    (void)arg;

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

        os_delay_ticks(os_ticks_from_ms(5)); // matches the 200Hz ACC ODR set in imu_init() -- gyro runs at 800Hz, ahead of this on purpose
    }
}

void os_app_main(void)
{
    g_imu_init_result = imu_init(IMU_BUS);

    if (g_imu_init_result == 0) {
        os_task_create(OS_TASK_MEDIUM, task0, NULL, 256); // OS_TASK_STACK_WORDS (kalloc.h) caps this at 256
    } else {
        char buf[8];
        uint32_t len;

        os_rtt_puts("imu_init failed, result=");
        len = i32_to_str(g_imu_init_result, buf);
        os_rtt_write(buf, len);
        os_rtt_puts("\n");
    }
}
