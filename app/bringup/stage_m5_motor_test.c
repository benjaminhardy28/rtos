// Stage M5 bring-up test for bsp/stm32f405/dshot.c -- the first test that
// actually commands real motor motion, now that Stage M4's beep test
// confirmed the framing/CRC/timing/DMA path is correct end-to-end.
//
// PROPELLERS MUST BE OFF. Unlike the beep test, a bug here can genuinely
// spin something.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m5_motor_test.c
//
// Deliberately conservative: tests motors ONE AT A TIME, not all four
// together, so a problem with any single motor/pin/timer path is easy to
// isolate rather than masked by three other motors spinning normally at
// the same time. Each motor gets ~1.5s at a low throttle value, then a
// full return to DISARM with a pause before the next motor, rather than
// anything continuous.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include <stddef.h>
#include <stdint.h>

// 48 is DSHOT's lowest real throttle value (0-47 are special commands).
// 150, then 500 (both with a fresh battery power-on reset before each
// attempt) produced no visible/audible/felt motion on any of the 4
// motors, despite Stage M4 already confirming correct wiring/timing/
// framing for all of them via the beep command. 1700 (~83% of full
// range) is a deliberately large jump specifically as a diagnostic step:
// confirmed safe for this motor/battery pairing (11000KV on 2S matches
// the manufacturer's own recommended combination), and a value this close
// to max should produce clear motion under basically any throttle-mapping
// convention -- including a leftover 3D/bidirectional mode from this
// ESC's prior Betaflight configuration, where a mid-range value like 500
// could otherwise land somewhere ambiguous in a split throttle range.
#define TEST_THROTTLE 1700u
#define SPIN_DURATION_MS 1500u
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

static void spin_one_motor(dshot_motor_t motor, const char *label)
{
    print("spinning ");
    print(label);
    print(" at low throttle...\r\n");

    all_motors_disarm();
    dshot_set_throttle(motor, TEST_THROTTLE);
    send_for(SPIN_DURATION_MS, 10u);

    all_motors_disarm();
    print(label);
    print(" back to disarm, settling before next motor\r\n");
    send_for(SETTLE_DURATION_MS, 100u);
}

static void dshot_task(void *arg)
{
    (void)arg;
    dshot_init();

    print("dshot_init done, sending DISARM for 1s before starting...\r\n");
    all_motors_disarm();
    send_for(1000u, 100u);

    spin_one_motor(DSHOT_MOTOR_1, "motor 1");
    spin_one_motor(DSHOT_MOTOR_2, "motor 2");
    spin_one_motor(DSHOT_MOTOR_3, "motor 3");
    spin_one_motor(DSHOT_MOTOR_4, "motor 4");

    print("all 4 motors tested, back to continuous DISARM\r\n");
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
