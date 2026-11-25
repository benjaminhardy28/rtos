#include "tof_flow_task.h"
#include "uart.h"
#include "mspv2.h"
#include "usb_cdc.h"
#include "usb_cdc_print.h"
#include "../include/os/tick.h"
#include <stdint.h>

#define MTF02P_BAUD 115200u

void tof_flow_task(void *arg)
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
                usb_cdc_print_field_u32("range_q:", data.quality);
                usb_cdc_print_field_i32("dist_mm:", data.distance_mm);
                usb_cdc_write((const uint8_t *)"\r\n", 2u);
            } else if (kind == MSPV2_SENSOR_OPTIC_FLOW) {
                usb_cdc_print_field_u32("flow_q:", data.quality);
                usb_cdc_print_field_i32("mx:", data.motion_x);
                usb_cdc_print_field_i32("my:", data.motion_y);
                usb_cdc_write((const uint8_t *)"\r\n", 2u);
            }
        }

        // Tof/OF sensor ODR is 50Hz (20ms)
        os_delay_ticks(os_ticks_from_ms(10));
    }
}
