#include "cpu_stats_task.h"
#include "../include/os/task.h"
#include "../include/os/bench.h"
#include "../include/os/tick.h"
#include "usb_cdc.h"
#include "usb_cdc_print.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define CPU_STATS_INTERVAL_MS 1000u

// Periodically reports each task's share of CPU time over the last window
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
            usb_cdc_print_field_u32(" cyc:", cycles);
            usb_cdc_print_field_u32(" pct:", pct);
            usb_cdc_write((const uint8_t *)"\r\n", 2u);

            tcb = os_task_list_next(tcb);
        }
    }
}
