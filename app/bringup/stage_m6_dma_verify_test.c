// Stage M6 -- DMA burst completion diagnostic for bsp/stm32f405/dshot.c.
//
// Context: DSHOT600 and DSHOT150 have now both failed identically -- no
// ESC response beyond the automatic power-on chime, at any value, on any
// motor, in any combination. Since the two speeds differ only in their
// tick-period math (BIT_PERIOD_TICKS/CCR_BIT0/CCR_BIT1) and failed exactly
// the same way, the bug is most likely in something common to both: the
// DMA burst mechanism itself (DCR/DMAR/DIER_UDE wiring in dma_burst_send()).
//
// If that burst never actually completes -- for any reason -- the timer
// just keeps outputting whatever CCR3/CCR4 were last set to directly (the
// fixed CCR_BIT0 idle value from setup_timer()), forever, regardless of
// what dshot_send_all() thinks it's sending. That would explain zero
// response at every speed/value we've tried: the ESC would just be seeing
// a constant, repeating ~37.5%-duty square wave -- not a changing DSHOT
// frame at all.
//
// This is directly checkable in software, no scope needed: we don't set
// DMA_SxCR_CIRC, so in one-shot mode the hardware auto-clears the stream's
// EN bit the instant NDTR reaches 0 (transfer actually finished). Call
// dshot_send_all(), wait 1ms (~10x longer than even DSHOT150's slowest
// full-frame burst, ~107us), then read back CR/NDTR for both streams:
//   - EN cleared to 0 and NDTR == 0  -> burst genuinely completed
//   - EN still 1 and/or NDTR != 0    -> burst never ran/finished; this is
//     the bug, independent of protocol speed
//
// This test needs USB power only -- no battery, no props, nothing to
// listen for. It's pure register readback over the USB CDC console.
//
// Build/flash with: make build BOARD=stm32f405 APP_SRC=app/stage_m6_dma_verify_test.c
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "dshot.h"
#include "usb_cdc.h"
#include "stm32f4xx.h"
#include <stddef.h>
#include <stdint.h>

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

static void print_hex32(uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    char buf[10];
    int i;

    buf[0] = '0';
    buf[1] = 'x';
    for (i = 0; i < 8; i++) {
        buf[2 + i] = hex[(value >> (28 - 4 * i)) & 0xFu];
    }
    usb_cdc_write((const uint8_t *)buf, 10u);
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

static void report_stream(const char *name, DMA_Stream_TypeDef *stream, uint32_t teif, uint32_t dmeif, uint32_t feif)
{
    uint32_t cr = stream->CR;
    uint32_t ndtr = stream->NDTR;
    uint32_t lisr = DMA1->LISR;

    print(name);
    print(": CR=");
    print_hex32(cr);
    print(" EN=");
    print_u32(cr & DMA_SxCR_EN);
    print(" NDTR=");
    print_u32(ndtr);
    print(" TEIF=");
    print_u32((lisr & teif) ? 1u : 0u);
    print(" DMEIF=");
    print_u32((lisr & dmeif) ? 1u : 0u);
    print(" FEIF=");
    print_u32((lisr & feif) ? 1u : 0u);
    print(ndtr == 0u && (cr & DMA_SxCR_EN) == 0u ? "  -> COMPLETED\r\n" : "  -> STUCK\r\n");
}

static void dshot_task(void *arg)
{
    uint32_t iter = 0u;

    (void)arg;
    dshot_init();

    print("dshot_init done. Checking DMA burst completion directly via register readback.\r\n");
    print("No battery/props needed -- this only exercises MCU-side DMA, not the ESC.\r\n\r\n");

    dshot_set_throttle(DSHOT_MOTOR_1, 1u);
    dshot_set_throttle(DSHOT_MOTOR_2, 1u);
    dshot_set_throttle(DSHOT_MOTOR_3, 1u);
    dshot_set_throttle(DSHOT_MOTOR_4, 1u);

    for (;;) {
        print(">>> iteration ");
        print_u32(iter);
        print(": calling dshot_send_all(), then waiting 1ms before readback...\r\n");

        DMA1->LIFCR = 0x0FFFFFFFu; // clear all low-register flags before this round

        dshot_send_all();
        os_delay_ticks(os_ticks_from_ms(1u));

        report_stream("TIM3 (DMA1_Stream2, Motor1/2)", DMA1_Stream2, DMA_LISR_TEIF2, DMA_LISR_DMEIF2, DMA_LISR_FEIF2);
        report_stream("TIM2 (DMA1_Stream1, Motor3/4)", DMA1_Stream1, DMA_LISR_TEIF1, DMA_LISR_DMEIF1, DMA_LISR_FEIF1);
        print("\r\n");

        iter++;
        os_delay_ticks(os_ticks_from_ms(1000u));
    }
}

void os_app_main(void)
{
    os_task_create(OS_TASK_LOW, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_LOW, dshot_task, NULL, 256, "dshot");
}
