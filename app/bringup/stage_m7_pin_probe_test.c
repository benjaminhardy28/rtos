// Stage M7 -- raw pin-toggle diagnostic for bsp/stm32f405/dshot.c.
//
// Context: stage_m6 proved the DMA burst genuinely completes (NDTR hits 0,
// EN auto-clears) once dma_burst_send() clears leftover LIFCR flags before
// re-arming -- that real bug is now fixed in dshot.c. But even with it
// fixed, the delayed-beep test (stage_m5e) still produced zero ESC
// response. That means the bug is somewhere below "does the DMA transfer
// complete" -- in whether the timer's PWM output is actually reaching the
// physical pin at all.
//
// GPIOx->IDR always reflects the real electrical pin level, even when the
// pin is configured as an AF push-pull output (it's not just "what we last
// wrote" -- it's the actual input sampler on the pad). So we can directly
// detect, in software, whether PB0 (Motor 1) is toggling at all during a
// send, with no scope, no ESC, no battery required:
//   - Any value's DSHOT150 frame should produce a repeating ~150kHz PWM
//     carrier on the pin (even an all-zero/disarm frame toggles at the bit
//     rate -- every bit, 0 or 1, is still a HIGH-then-LOW pulse, just with
//     different widths). Zero transitions over hundreds of microseconds of
//     polling means the pin isn't actually being driven by TIM3_CH3 at
//     all -- wrong AF, wrong pin, GPIO mode not really ALTERNATE, etc.
//   - Nonzero transitions confirm the timer/AF/GPIO path is live, which
//     would point the remaining bug at frame content/bit timing instead.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m7_pin_probe_test.c
// USB power only -- no battery, no props, nothing to listen for.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../../include/os/bench.h"
#include "dshot.h"
#include "usb_cdc.h"
#include "stm32f4xx.h"
#include <stddef.h>
#include <stdint.h>

#define PROBE_WINDOW_CYCLES 50400u // ~300us @ 168MHz CPU -- several full DSHOT150 frames (~107us each)

static void usb_cdc_poll_task(void *arg)
{
    (void)arg;
    usb_cdc_init();

    for (;;) {
        usb_cdc_task();
        os_delay_ticks(1);
    }
}

static void print(const char *s)
{
    uint32_t len = 0u;

    while (s[len] != '\0') {
        len++;
    }
    usb_cdc_write((const uint8_t *)s, len);
}

static void print_u32(uint32_t value)
{
    char buf[10];
    uint32_t len = 0u;
    uint32_t tmp = value;

    if (tmp == 0u) {
        usb_cdc_write((const uint8_t *)"0", 1u);
        return;
    }
    while (tmp > 0u) {
        buf[len++] = (char)('0' + (tmp % 10u));
        tmp /= 10u;
    }
    while (len > 0u) {
        len--;
        usb_cdc_write((const uint8_t *)&buf[len], 1u);
    }
}

// Busy-polls PB0 (Motor 1) for PROBE_WINDOW_CYCLES CPU cycles right after a
// send, counting every level change seen on the real pin via IDR, and
// records the CPU cycle timestamp of the last one -- used to measure the
// REAL elapsed time of the 16-bit burst against the CPU's own cycle
// counter (an independently-trusted clock, since UART/USB timing already
// depends on it working correctly), rather than trusting the 84MHz APB1
// timer-clock assumption baked into dshot.c's tick math.
static uint32_t probe_pb0_transitions(uint32_t *out_last_transition_cycle)
{
    uint32_t start = os_bench_clock_now();
    uint32_t prev = GPIOB->IDR & 1u;
    uint32_t transitions = 0u;
    uint32_t last_transition_cycle = start;

    while ((os_bench_clock_now() - start) < PROBE_WINDOW_CYCLES) {
        uint32_t now = GPIOB->IDR & 1u;
        if (now != prev) {
            transitions++;
            prev = now;
            last_transition_cycle = os_bench_clock_now();
        }
    }
    *out_last_transition_cycle = last_transition_cycle;
    return transitions;
}

static void dshot_task(void *arg)
{
    uint32_t iter = 0u;

    (void)arg;
    os_bench_clock_init();
    dshot_init();

    print("dshot_init done. Polling PB0 (Motor1) IDR directly during sends -- no battery/props needed.\r\n\r\n");

    dshot_set_throttle(DSHOT_MOTOR_1, 1000u);
    dshot_set_throttle(DSHOT_MOTOR_2, 1000u);
    dshot_set_throttle(DSHOT_MOTOR_3, 1000u);
    dshot_set_throttle(DSHOT_MOTOR_4, 1000u);

    for (;;) {
        uint32_t transitions;
        uint32_t last_transition_cycle;
        uint32_t send_cycle = os_bench_clock_now();

        dshot_send_all();
        transitions = probe_pb0_transitions(&last_transition_cycle);

        print(">>> iteration ");
        print_u32(iter);
        print(": PB0 transitions in ~300us window = ");
        print_u32(transitions);
        print(transitions == 0u ? "  -> PIN FROZEN, NOT TOGGLING\r\n" : "  -> PIN IS TOGGLING\r\n");
        print("    measured burst span (call -> last edge) = ");
        print_u32((last_transition_cycle - send_cycle) / 168u); // 168 cycles/us @ 168MHz CPU
        print("us (expect ~103-106us for 16 real DSHOT150 bits if the 84MHz timer-clock assumption is right)\r\n");

        iter++;
        os_delay_ticks(os_ticks_from_ms(500u));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_LOW, dshot_task, NULL, 256, "dshot");
}
