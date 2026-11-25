// Stage M5d -- paired-channel diagnostic for bsp/stm32f405/dshot.c.
//
// Context: Stage M4 commanded all 4 motors to the SAME value (BEEP1)
// simultaneously and got a clear response. Every test since (M5, M5b,
// M5c) commanded only ONE motor to a nonzero value while the other three
// stayed at 0 -- and got nothing, including value 1, which definitely
// works when all 4 motors share it.
//
// Motor 1 and Motor 2 share TIM3 (different channels, CH3/CH4). This
// tests whether the real bug is specifically about two channels on the
// same timer being commanded to DIFFERENT values from each other, by
// comparing:
//   A) Motor 1 = Motor 2 = BEEP1 (same value, reproducing M4's pattern
//      but isolated to just this one timer pair)
//   B) Motor 1 = BEEP1, Motor 2 = 0 (different values -- the pattern
//      every failing test so far has actually used)
// If A produces a response and B doesn't, that confirms a real bug in
// how the DMA burst handles two channels getting different values, not
// anything about special-command vs throttle ranges.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m5d_pair_test.c
// PROPELLERS OFF.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>

#define DSHOT_CMD_BEEP1 1u
#define TEST_DURATION_MS 1500u
#define SETTLE_DURATION_MS 1500u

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

static void all_motors_disarm(void)
{
    dshot_set_throttle(DSHOT_MOTOR_1, 0u);
    dshot_set_throttle(DSHOT_MOTOR_2, 0u);
    dshot_set_throttle(DSHOT_MOTOR_3, 0u);
    dshot_set_throttle(DSHOT_MOTOR_4, 0u);
}

static void send_for(uint32_t duration_ms, uint32_t period_ms)
{
    uint32_t elapsed = 0u;

    while (elapsed < duration_ms) {
        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(period_ms));
        elapsed += period_ms;
    }
}

static void dshot_task(void *arg)
{
    (void)arg;
    dshot_init();

    print("dshot_init done, sending DISARM for 1s before starting...\r\n");
    all_motors_disarm();
    send_for(1000u, 100u);

    print(">>> A: Motor1=Motor2=BEEP1 (SAME value) -- listen on both\r\n");
    all_motors_disarm();
    dshot_set_throttle(DSHOT_MOTOR_1, DSHOT_CMD_BEEP1);
    dshot_set_throttle(DSHOT_MOTOR_2, DSHOT_CMD_BEEP1);
    send_for(TEST_DURATION_MS, 10u);
    all_motors_disarm();
    print("A done, settling\r\n");
    send_for(SETTLE_DURATION_MS, 100u);

    print(">>> B: Motor1=BEEP1, Motor2=0 (DIFFERENT values) -- listen on Motor1\r\n");
    all_motors_disarm();
    dshot_set_throttle(DSHOT_MOTOR_1, DSHOT_CMD_BEEP1);
    send_for(TEST_DURATION_MS, 10u);
    all_motors_disarm();
    print("B done, settling\r\n");
    send_for(SETTLE_DURATION_MS, 100u);

    print("pair test done, back to continuous DISARM\r\n");
    all_motors_disarm();
    for (;;) {
        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(100));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_LOW, dshot_task, NULL, 256, "dshot");
}
