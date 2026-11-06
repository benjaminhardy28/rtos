#pragma once
#include <stdint.h>

// "label:value " helpers for debug prints over RTT
void print_field(const char *label, int16_t value);
void print_field_u32(const char *label, uint32_t value);
void print_field_i32(const char *label, int32_t value);
