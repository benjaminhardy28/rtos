#include "imu_task.h"
#include "imu.h"
#include "../include/os/rtt_print.h"
#include "../include/os/rtt.h"
#include "../include/os/tick.h"
#include "../include/os/bench.h"
#include <stddef.h>
#include <stdint.h>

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

        os_rtt_puts("imu_init failed, result=");
        len = i32_to_str(g_imu_init_result, buf);
        os_rtt_write(buf, len);
        os_rtt_puts("\n");
        for (;;) {
            os_delay_ticks(os_ticks_from_ms(1000));
        }
    }

    uint32_t wake_cycles = 0; // set at the loop bottom; 0 on the first pass, which never blocked

    for (;;) {
        uint32_t read_start, read_cycles;

        g_in_task_0 = 1;
        read_start = os_bench_clock_now();
        imu_read(&sample);
        read_cycles = os_bench_clock_now() - read_start;
        g_in_task_0 = 2;

        // print_field("ax:", sample.ax);
        // print_field("ay:", sample.ay);
        // print_field("az:", sample.az);
        // print_field("gx:", sample.gx);
        // print_field("gy:", sample.gy);
        // print_field("gz:", sample.gz);
        print_field_u32("IMU read_cyc:", read_cycles);
        print_field_u32("IMU read_us:", read_cycles / (OS_CPU_HZ / 1000000u));
        print_field_u32("IMU wake_cyc:", wake_cycles);
        // Of read_cycles above, this is how much of it was spent off-core
        // (blocked in spi1_transfer_dma() while DMA ran) rather than
        // actually executing imu_task -- the window freed up for
        // tof_flow_task. read_cycles minus this is everything else: the
        // DMA setup, the two context switches themselves, and the Bosch
        // driver's non-SPI overhead.
        print_field_u32("IMU dma_wait_cyc:", g_spi1_dma_wait_cycles);
        os_rtt_puts("\n");

        // Gyroscope: 1600 Hz (every 625us), accelerometer: 200 Hz (every
        // 5 ms). Blocks on the BMI270's INT1 data-ready pulse (see
        // imu_wait_for_sample()) instead of polling a fixed OS tick delay,
        // so this wakes at the sensor's own rate rather than the 1kHz tick.
        imu_wait_for_sample();
        // ISR-to-task wake latency for the sample we're about to read:
        // EXTI1 ISR stamps g_imu_int1_cycle at entry, so this delta spans the
        // rest of the ISR (sem give + reschedule), PendSV, and the context
        // switch back here. Only a true wake latency if we were blocked when
        // INT1 fired -- if it grows toward the 625us sample period, the loop
        // is overrunning and the sem was already pending when we got here.
        wake_cycles = os_bench_clock_now() - g_imu_int1_cycle;
    }
}
