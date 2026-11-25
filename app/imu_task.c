#include "imu_task.h"
#include "imu.h"
#include "usb_cdc.h"
#include "usb_cdc_print.h"
#include "../include/os/rtt.h"
#include "../include/os/tick.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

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

        usb_cdc_write((const uint8_t *)"imu_init failed, result=", 25u);
        len = i32_to_str(g_imu_init_result, buf);
        usb_cdc_write((const uint8_t *)buf, len);
        usb_cdc_write((const uint8_t *)"\r\n", 2u);
        for (;;) {
            os_delay_ticks(os_ticks_from_ms(1000));
        }
    }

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

        // ICM42688P gyro+accel  run at 1kHz ODR 
        // Blocks on its INT1 data-ready pulse 
        imu_wait_for_sample();
    }
}
