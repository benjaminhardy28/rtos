#include "../include/os/rtt_print.h"
#include "../include/os/rtt.h"

void print_field(const char *label, int16_t value)
{
    char buf[8];
    uint32_t len;

    os_rtt_puts(label);
    len = i32_to_str(value, buf);
    os_rtt_write(buf, len);
    os_rtt_puts(" ");
}

void print_field_u32(const char *label, uint32_t value)
{
    char buf[10];
    uint32_t len;

    os_rtt_puts(label);
    len = u32_to_str(value, buf);
    os_rtt_write(buf, len);
    os_rtt_puts(" ");
}

void print_field_i32(const char *label, int32_t value)
{
    char buf[12];
    uint32_t len;

    os_rtt_puts(label);
    len = i32_to_str(value, buf);
    os_rtt_write(buf, len);
    os_rtt_puts(" ");
}
