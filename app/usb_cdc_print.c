#include "usb_cdc_print.h"
#include "usb_cdc.h"
#include "../include/os/rtt.h" // for u32_to_str/i32_to_str -- pure string conversion, no RTT I/O
#include <string.h>

void usb_cdc_print_field(const char *label, int16_t value)
{
    char buf[8];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = i32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

void usb_cdc_print_field_u32(const char *label, uint32_t value)
{
    char buf[10];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = u32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

void usb_cdc_print_field_i32(const char *label, int32_t value)
{
    char buf[12];
    uint32_t len;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));
    len = i32_to_str(value, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)" ", 1u);
}
