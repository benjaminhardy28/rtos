#include "tof_flow_task.h"
#include "uart.h"
#include "mspv2.h"
#include "usb_cdc.h"
#include "usb_cdc_print.h"
#include "range_flow_state.h"
#include "../include/os/tick.h"
#include "../include/os/clock_us.h"
#include <stdint.h>

#define MTF02P_BAUD 115200u

// PLACEHOLDER -- not from the MTF-02P datasheet, not bench-verified. quality
// is [0,255] on both message types; these just need *some* threshold so
// range_flow_state's valid flag means something while the real numbers get
// characterized against actual sensor output.
#define RANGE_QUALITY_MIN 50u
#define FLOW_QUALITY_MIN  50u

// PLACEHOLDER (== 1.0, i.e. "unconverted") -- raw motion_x/motion_y counts
// need the sensor's real counts-per-radian (or per-degree) scale factor from
// its datasheet before normalized_flow_radps means an actual angular rate.
#define FLOW_COUNTS_TO_RADPS 1.0

void tof_flow_task(void *arg)
{
    uint8_t byte;
    mspv2_sensor_data_t data;
    mspv2_sensor_kind_t kind;
    uint32_t range_seq = 0u;
    uint32_t flow_seq = 0u;

    (void)arg;

    uart_init(MTF02P_BAUD);
    range_flow_state_init();

    for (;;) {
        while (uart_read_byte(&byte)) {
            kind = mspv2_feed_byte(byte, &data);
            if (kind == MSPV2_SENSOR_RANGEFINDER) {
                usb_cdc_print_field_u32("range_q:", data.quality);
                usb_cdc_print_field_i32("dist_mm:", data.distance_mm);
                usb_cdc_write((const uint8_t *)"\r\n", 2u);

                range_flow_publish_range(data.distance_mm / 1000.0, ++range_seq, os_clock_us_now(),
                                          data.quality >= RANGE_QUALITY_MIN);
            } else if (kind == MSPV2_SENSOR_OPTIC_FLOW) {
                usb_cdc_print_field_u32("flow_q:", data.quality);
                usb_cdc_print_field_i32("mx:", data.motion_x);
                usb_cdc_print_field_i32("my:", data.motion_y);
                usb_cdc_write((const uint8_t *)"\r\n", 2u);

                double flow_radps[2] = {
                    data.motion_x * FLOW_COUNTS_TO_RADPS,
                    data.motion_y * FLOW_COUNTS_TO_RADPS,
                };
                range_flow_publish_flow(flow_radps, ++flow_seq, os_clock_us_now(),
                                         data.quality >= FLOW_QUALITY_MIN);
            }
        }

        // Tof/OF sensor ODR is 50Hz (20ms)
        os_delay_ticks(os_ticks_from_ms(10));
    }
}
