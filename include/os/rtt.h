#pragma once

#include <stdint.h>

// Default buffer sizes
#ifndef OS_RTT_UP_BUF_SIZE
#define OS_RTT_UP_BUF_SIZE   2048u // ~51 lines of app.c's 200Hz IMU print -- absorbs host-side (SSH/OpenOCD) stalls up to ~256ms before os_rtt_write() starts dropping bytes
#endif

#ifndef OS_RTT_DOWN_BUF_SIZE
#define OS_RTT_DOWN_BUF_SIZE 16u
#endif

// Target -> host
void os_rtt_write(const char *data, uint32_t len);
void os_rtt_puts(const char *str); // wrapper for write()

// Host -> target
uint32_t os_rtt_read(char *data, uint32_t len);

// helpers for ints
uint32_t u32_to_str(uint32_t value, char *out);
uint32_t i32_to_str(int32_t value, char *out);