// Stage M5b -- boundary diagnostic test for bsp/stm32f405/dshot.c.
//
// Context: Stage M4's beep command (DSHOT value 1) gets a clear audible
// response from all 4 ESCs. Stage M5's real throttle values (150, 500,
// 1700 all tried) produce zero response -- no motion, no sound, nothing --
// despite M4 already confirming the wiring/timing/framing is correct.
//
// This tests right at the special-command/throttle boundary instead of
// deep into either range: value 47 (the highest defined DSHOT special
// command) and value 48 (the lowest real throttle value), on Motor 1
// only. If 47 produces some response while 48 produces the same silence
// seen at every other throttle value tried, that's strong evidence this
// ESC is treating a "mode" distinction between command ranges, not
// reacting to magnitude -- i.e. something about triggering real throttle
// mode specifically, not the encoding itself.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m5b_boundary_test.c
// PROPELLERS OFF, same as every motor test.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>

#define VALUE_HIGHEST_SPECIAL_CMD 47u
#define VALUE_LOWEST_THROTTLE     48u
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

static void try_value(uint16_t value, const char *label)
{
    print("sending value ");
    print(label);
    print(" to motor 1...\r\n");

    all_motors_disarm();
    dshot_set_throttle(DSHOT_MOTOR_1, value);
    send_for(TEST_DURATION_MS, 10u);

    all_motors_disarm();
    print(label);
    print(" done, settling\r\n");
    send_for(SETTLE_DURATION_MS, 100u);
}

static void dshot_task(void *arg)
{
    (void)arg;
    dshot_init();

    print("dshot_init done, sending DISARM for 1s before starting...\r\n");
    all_motors_disarm();
    send_for(1000u, 100u);

    try_value(VALUE_HIGHEST_SPECIAL_CMD, "47 (highest special command)");
    try_value(VALUE_LOWEST_THROTTLE, "48 (lowest real throttle)");

    print("boundary test done, back to continuous DISARM\r\n");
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
