#include "imu_task.h"
#include "imu.h"
#include "usb_cdc.h"
#include "../include/os/rtt.h" // for i32_to_str -- pure string conversion, no RTT I/O
#include "../include/os/tick.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define IMU_BUS SPI_BUS_1

volatile int g_imu_init_result;

int g_in_task_0 = 0;

// RTT needs a debug probe over SWD to read, which this board doesn't have
// (see bsp/stm32f405/usb_cdc.c) -- output goes over the USB CDC debug port
// instead. Local helper rather than kernel/rtt_print.c's print_field(),
// which is hardwired to RTT.
static void print_field(const char *label, int16_t value)
{
    char buf[8];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = i32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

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

        print_field("ax:", sample.ax);
        print_field("ay:", sample.ay);
        print_field("az:", sample.az);
        print_field("gx:", sample.gx);
        print_field("gy:", sample.gy);
        print_field("gz:", sample.gz);
        // usb_cdc_write((const uint8_t *)"\r\n", 2u); // was terminating the prints above -- with those off, this was flooding the port at 1kHz instead

        // ICM42688P gyro+accel both run at 1kHz ODR (see
        // bsp/stm32f405/imu.c). Blocks on its INT1 data-ready pulse (see
        // imu_wait_for_sample()) instead of polling a fixed OS tick delay,
        // so this wakes at the sensor's own rate rather than the 1kHz tick.
        imu_wait_for_sample();
    }
}
