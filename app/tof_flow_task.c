#include "tof_flow_task.h"
#include "uart.h"
#include "mspv2.h"
#include "../include/os/rtt_print.h"
#include "../include/os/rtt.h"
#include "../include/os/tick.h"
#include "../include/os/bench.h"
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
        // Busy time of one wake: drain + parse, measured wall-clock. Runs at
        // OS_TASK_LOW, so imu_task preemptions land inside the measurement --
        // outliers ~13k cycles above the floor are one IMU wake+read, not
        // parser cost.
        uint32_t burst_start = os_bench_clock_now();
        uint32_t bytes_drained = 0;

        while (uart_read_byte(&byte)) {
            bytes_drained++;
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

        // Only report wakes that found data (~every other wake: 50Hz sensor
        // vs 10ms poll); empty polls are a single failed ring check, not
        // worth the RTT traffic. "tof_" prefix keeps lines identifiable when
        // interleaved with imu_task's prints.
        if (bytes_drained > 0) {
            uint32_t burst_cycles = os_bench_clock_now() - burst_start;

            print_field_u32("tof_bytes:", bytes_drained);
            print_field_u32("tof_cyc:", burst_cycles);
            os_rtt_puts("\n");
        }

        // sensor produces new data at 50Hz (20ms). note: not a configurable rate, set to 50Hz
        // Each message is around 14-18 bytes, each byte firing ISR to move into 128 byte ring buffer
        os_delay_ticks(os_ticks_from_ms(10));
    }
}
