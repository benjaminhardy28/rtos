// Stage M5e -- delayed-beep diagnostic for bsp/stm32f405/dshot.c.
//
// Context: the same melody has played at the start of every single test
// so far, regardless of what command was actually sent -- strong
// evidence it's just the ESC's own automatic power-on boot chime, not a
// real response to any DSHOT command. If that's true, Stage M4's
// "successful" beep test was never actually confirming our signal works
// at all -- the timing just happened to coincide with power-up.
//
// This separates the two in time: send DISARM only for 8 seconds first,
// long enough for any power-on chime to finish completely on its own,
// THEN send BEEP1 to all 4 motors. A second, distinct beep well after
// the initial power-on sound is real confirmation. Silence after the
// pause means our DSHOT signal isn't being received as a valid command
// at all, regardless of what we send.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m5e_delayed_beep_test.c
// PROPELLERS OFF (though beep commands never move a motor regardless).
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>

#define DSHOT_CMD_BEEP1 1u
#define INITIAL_WAIT_MS 8000u
#define BEEP_REPEAT_COUNT 20u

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

static void set_all_motors(uint16_t value)
{
    dshot_set_throttle(DSHOT_MOTOR_1, value);
    dshot_set_throttle(DSHOT_MOTOR_2, value);
    dshot_set_throttle(DSHOT_MOTOR_3, value);
    dshot_set_throttle(DSHOT_MOTOR_4, value);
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

    print("dshot_init done. Sending DISARM only for 8s -- let any power-on chime finish, then wait for silence...\r\n");
    set_all_motors(0u);
    send_for(INITIAL_WAIT_MS, 100u);

    print(">>> 8s elapsed. Sending BEEP1 to all 4 motors NOW -- listen for a second, separate beep\r\n");
    set_all_motors(DSHOT_CMD_BEEP1);
    for (i = 0; i < BEEP_REPEAT_COUNT; i++) {
        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(10));
    }

    print("beep attempt done, back to continuous DISARM\r\n");
    set_all_motors(0u);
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
