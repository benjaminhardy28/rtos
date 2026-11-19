#include "tof_flow_task.h"
#include "uart.h"
#include "mspv2.h"
#include "usb_cdc.h"
#include "../include/os/rtt.h" // for u32_to_str/i32_to_str -- pure string conversion, no RTT I/O
#include "../include/os/tick.h"
#include <stdint.h>
#include <string.h>

#define MTF02P_BAUD 115200u

// RTT needs a debug probe over SWD to read, which this board doesn't have
// (see bsp/stm32f405/usb_cdc.c) -- output goes over the USB CDC debug port
// instead, same pattern as app/imu_task.c and app/cpu_stats_task.c.
static void print_field_u32(const char *label, uint32_t value)
{
    char buf[10];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = u32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

static void print_field_i32(const char *label, int32_t value)
{
    char buf[12];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = i32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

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
                print_field_u32("range_q:", data.quality);
                print_field_i32("dist_mm:", data.distance_mm);
                usb_cdc_write((const uint8_t *)"\r\n", 2u);
            } else if (kind == MSPV2_SENSOR_OPTIC_FLOW) {
                print_field_u32("flow_q:", data.quality);
                print_field_i32("mx:", data.motion_x);
                print_field_i32("my:", data.motion_y);
                usb_cdc_write((const uint8_t *)"\r\n", 2u);
            }
        }

        // sensor produces new data at 50Hz (20ms). note: not a configurable rate, set to 50Hz
        // Each message is around 14-18 bytes, each byte firing ISR to move into 128 byte ring buffer
        os_delay_ticks(os_ticks_from_ms(10));
    }
}
