#pragma once
#include <stdint.h>

// "label:value " helpers for app.c's debug prints over RTT -- a format
// convention specific to this app's sensor-logging style, not a generic
// number-to-string primitive (those live in os/rtt.h: u32_to_str/i32_to_str).
void print_field(const char *label, int16_t value);
void print_field_u32(const char *label, uint32_t value);
void print_field_i32(const char *label, int32_t value);
