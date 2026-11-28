#ifndef DEBUG_PRINT_H
#define DEBUG_PRINT_H

#include <stdint.h>

// Board-selected debug output. The F405 AIO flight controller has no SWD
// pads, so it prints over the TinyUSB CDC port (bsp/stm32f405/usb_cdc.c,
// kept alive by app.c's usb_cdc_poll_task). Every other board (F411 Black
// Pill bench rig, F103) debugs over SWD, so output goes to RTT instead.
// The board check lives in debug_print.c -- call sites stay board-agnostic.
void dbg_write(const uint8_t *data, uint32_t len);
void dbg_puts(const char *str);

void dbg_print_field(const char *label, int16_t value);
void dbg_print_field_u32(const char *label, uint32_t value);
void dbg_print_field_i32(const char *label, int32_t value);

#endif
