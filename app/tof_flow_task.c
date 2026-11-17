#include "tof_flow_task.h"
#include "uart.h"
#include "mspv2.h"
#include "../include/os/rtt_print.h"
#include "../include/os/rtt.h"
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
                // print_field_u32("range_q:", data.quality);
                // print_field_i32("dist_mm:", data.distance_mm);
                // os_rtt_puts("\n");
            } else if (kind == MSPV2_SENSOR_OPTIC_FLOW) {
                // print_field_u32("flow_q:", data.quality);
                // print_field_i32("mx:", data.motion_x);
                // print_field_i32("my:", data.motion_y);
                // os_rtt_puts("\n");
            }
        }

        // sensor produces new data at 50Hz (20ms). note: not a configurable rate, set to 50Hz
        // Each message is around 14-18 bytes, each byte firing ISR to move into 128 byte ring buffer
        os_delay_ticks(os_ticks_from_ms(10));
    }
}
