#include "debug_print.h"
#include "../include/os/rtt.h" // u32_to_str/i32_to_str on all boards; os_rtt_write on the RTT boards
#include <string.h>

// USB CDC vs RTT backend switch -- see debug_print.h. STM32F405xx comes
// from the Makefile's CHIP_CFLAGS, same macro the vendor headers key off.
#ifdef STM32F405xx
#include "usb_cdc.h"

void dbg_write(const uint8_t *data, uint32_t len)
{
    usb_cdc_write(data, len);
}
#else
void dbg_write(const uint8_t *data, uint32_t len)
{
    os_rtt_write((const char *)data, len);
}
#endif

void dbg_puts(const char *str)
{
    dbg_write((const uint8_t *)str, (uint32_t)strlen(str));
}

void dbg_print_field(const char *label, int16_t value)
{
    char buf[8];
    uint32_t len;

    dbg_puts(label);
    len = i32_to_str(value, buf);
    dbg_write((const uint8_t *)buf, len);
    dbg_write((const uint8_t *)" ", 1u);
}

void dbg_print_field_u32(const char *label, uint32_t value)
{
    char buf[10];
    uint32_t len;

    dbg_puts(label);
    len = u32_to_str(value, buf);
    dbg_write((const uint8_t *)buf, len);
    dbg_write((const uint8_t *)" ", 1u);
}

void dbg_print_field_i32(const char *label, int32_t value)
{
    char buf[12];
    uint32_t len;

    dbg_puts(label);
    len = i32_to_str(value, buf);
    dbg_write((const uint8_t *)buf, len);
    dbg_write((const uint8_t *)" ", 1u);
}
