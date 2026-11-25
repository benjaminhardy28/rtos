#pragma once
#include <stdint.h>

// "label:value " helpers for debug prints over the USB CDC port -- named
// usb_cdc_print_field* rather than kernel/rtt_print.c's print_field* since
// both are linked into the same stm32f405 binary.
void usb_cdc_print_field(const char *label, int16_t value);
void usb_cdc_print_field_u32(const char *label, uint32_t value);
void usb_cdc_print_field_i32(const char *label, int32_t value);
