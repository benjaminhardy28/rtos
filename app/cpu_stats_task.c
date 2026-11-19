#include "cpu_stats_task.h"
#include "../include/os/task.h"
#include "../include/os/bench.h"
#include "../include/os/tick.h"
#include "../include/os/rtt.h" // for u32_to_str -- pure string conversion, no RTT I/O
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CPU_STATS_INTERVAL_MS 1000u

// RTT needs a debug probe over SWD to read, which this board doesn't have
// (see bsp/stm32f405/usb_cdc.c) -- output goes over the USB CDC debug port
// instead. Local helper rather than kernel/rtt_print.c's print_field_u32(),
// which is hardwired to RTT.
static void print_field_u32(const char *label, uint32_t value)
{
    char buf[10];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = u32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

// Periodically reports each task's share of CPU time over the last
// window, including idle -- see os_commit_switch() in kernel/scheduler.c
// for where the underlying run_cycles accounting happens. Walking
// os_task_list_head()/os_task_list_next() (rather than the scheduler's
// ready/wait queues) is what lets this see tasks that are currently
// blocked, not just ones actively runnable right now.
void cpu_stats_task(void *arg)
{
    uint32_t last_report_cycle = os_bench_clock_now();

    (void)arg;

    for (;;) {
        struct os_tcb_t *tcb;
        uint32_t now;
        uint32_t window;
        uint32_t window_pct_unit; // dividing by this instead of doing cycles*100/window avoids overflowing uint32 at ~1s windows (~1e8 cycles)

        os_delay_ticks(os_ticks_from_ms(CPU_STATS_INTERVAL_MS));

        now = os_bench_clock_now();
        window = now - last_report_cycle;
        last_report_cycle = now;
        window_pct_unit = window / 100u;

        tcb = os_task_list_head();
        while (tcb != NULL) {
            uint32_t cycles = os_task_reset_run_cycles(tcb);
            uint32_t pct = window_pct_unit ? (cycles / window_pct_unit) : 0u;
            const char *name = os_task_name(tcb);

            name = name ? name : "?";
            usb_cdc_write((const uint8_t *)name, (uint32_t)strlen(name));
            print_field_u32(" cyc:", cycles);
            print_field_u32(" pct:", pct);
            usb_cdc_write((const uint8_t *)"\r\n", 2u);

            tcb = os_task_list_next(tcb);
        }
    }
}
