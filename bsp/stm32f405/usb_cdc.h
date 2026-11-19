// Debug-only USB CDC (virtual serial port) over the same USB-C/SH1.0
// connection already used for power and DFU flashing -- this board has no
// SWD, so this exists purely as a second, independently-verifiable debug
// channel alongside USART1 during bring-up. See bsp/stm32f405/usb_cdc.c.
#pragma once
#include <stdint.h>

// Brings up OTG_FS (clock, PA11/PA12 pins, VBUS-sensing workaround) and
// calls tud_init(). Must run before usb_cdc_task()/usb_cdc_write().
void usb_cdc_init(void);

// Call periodically from a task -- drives tinyusb's device stack
// (enumeration, endpoint servicing). Never blocks.
void usb_cdc_task(void);

// Best-effort, non-blocking: silently drops bytes if the host hasn't
// opened the port yet or the TX buffer is full, rather than stalling the
// calling task waiting on a terminal that may never connect.
void usb_cdc_write(const uint8_t *data, uint32_t len);
