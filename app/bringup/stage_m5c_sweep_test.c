// Stage M5c -- value sweep diagnostic for bsp/stm32f405/dshot.c.
//
// Context: Stage M4's BEEP1 (value 1) works. Stage M5b's boundary test
// found that value 47 -- assumed to behave like a recognized special
// command since it's in the same 0-47 range -- actually produced nothing,
// same as every real throttle value tried. That means 47 may simply be
// an unassigned/reserved command the ESC correctly ignores, not evidence
// of a real/throttle boundary -- the actual point where behavior changes
// could be anywhere between 5 (last confirmed-working value) and 47.
//
// This sweeps through a spread of values on Motor 1 only, each for a
// short window, to find exactly where the response changes rather than
// guessing at another single boundary.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m5c_sweep_test.c
// PROPELLERS OFF.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>

#define TEST_DURATION_MS 1200u
#define SETTLE_DURATION_MS 1000u

static const uint16_t g_sweep_values[] = {
    1u,   // BEEP1 -- known-working reference point (Stage M4)
    5u,   // BEEP5 -- last of the defined beep commands
    6u,   // ESC_INFO -- defined command, different category
    10u,
    20u,
    30u,
    40u,
    47u,  // highest possible special command value
    48u,  // lowest real throttle value
    100u,
    500u, // previously tried, no response
};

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
    uint32_t i;

    (void)arg;
    dshot_init();

    print("dshot_init done, sending DISARM for 1s before starting...\r\n");
    all_motors_disarm();
    send_for(1000u, 100u);

    for (i = 0; i < sizeof(g_sweep_values) / sizeof(g_sweep_values[0]); i++) {
        print(">>> value ");
        print_u32(g_sweep_values[i]);
        print(" to motor 1...\r\n");

        all_motors_disarm();
        dshot_set_throttle(DSHOT_MOTOR_1, g_sweep_values[i]);
        send_for(TEST_DURATION_MS, 10u);

        all_motors_disarm();
        print("done, settling\r\n");
        send_for(SETTLE_DURATION_MS, 100u);
    }

    print("sweep done, back to continuous DISARM\r\n");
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
