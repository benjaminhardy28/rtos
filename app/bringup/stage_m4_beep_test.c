// Stage M4 bring-up test for bsp/stm32f405/dshot.c -- the first real test
// of DSHOT special-command handling against the actual ESCs. Sends BEEP1
// (DSHOT command value 1) to all 4 motors at once, audible confirmation
// that framing/CRC/timing/DMA are all correct end-to-end, with zero risk
// of spinning anything -- beep commands never move a motor.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m4_beep_test.c
//
// This is deliberately NOT folded into the real app.c: a one-shot beep a
// few seconds after every boot has no business being in normal flight
// firmware, same reasoning as Stage A/B's separate throwaway test apps
// earlier in this board's bring-up.
//
// Sequence: send DISARM (0) for ~1s first -- DSHOT special commands 0-36
// are only executed while the motor is already stopped (confirmed against
// the DSHOT command reference), so this isn't optional. Then BEEP1,
// repeated 10x for reliable reception (some commands document needing
// "6x" explicitly; beep doesn't, but repeating costs nothing and is safer
// against a single dropped frame). Then back to continuous DISARM for the
// rest of runtime -- it does not keep beeping on a loop.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>

#define DSHOT_CMD_BEEP1 1u
#define BEEP_REPEAT_COUNT 10u

static void usb_cdc_poll_task(void *arg)
{
    (void)arg;
    usb_cdc_init();

    for (;;) {
        usb_cdc_task();
        os_delay_ticks(1);
    }
}

static void set_all_motors(uint16_t value)
{
    dshot_set_throttle(DSHOT_MOTOR_1, value);
    dshot_set_throttle(DSHOT_MOTOR_2, value);
    dshot_set_throttle(DSHOT_MOTOR_3, value);
    dshot_set_throttle(DSHOT_MOTOR_4, value);
}

static void print(const char *s)
{
    uint32_t len = 0u;

    while (s[len] != '\0') {
        len++;
    }
    usb_cdc_write((const uint8_t *)s, len);
}

static void dshot_task(void *arg)
{
    uint32_t i;

    (void)arg;
    dshot_init();

    print("dshot_init done, sending DISARM for 1s (ESC must see stopped state before any command)...\r\n");
    set_all_motors(0u);
    for (i = 0; i < 10u; i++) {
        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(100));
    }

    print("sending BEEP1 to all 4 motors -- listen now\r\n");
    set_all_motors(DSHOT_CMD_BEEP1);
    for (i = 0; i < BEEP_REPEAT_COUNT; i++) {
        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(10));
    }

    print("beep sequence done, back to continuous DISARM\r\n");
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
