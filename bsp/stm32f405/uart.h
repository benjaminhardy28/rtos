// USART1 driver (PA9=TX/PA10=RX), backed by ST's LL USART driver
// (third_party/stm32f4xx_ll). Only one bus is supported -- add a uart_bus_t
// enum like spi.c's if a second UART is ever needed.
#pragma once
#include <stdint.h>

void uart_init(uint32_t baud_hz);
void uart_write(const uint8_t *data, uint32_t len); // blocking

// Pulls one byte out of the RX ring buffer (filled by USART1_IRQHandler).
// Returns 1 and writes *out if a byte was available, 0 otherwise.
int uart_read_byte(uint8_t *out);

// Diagnostics -- see their definitions in uart.c for what each counts.
extern volatile uint32_t g_uart_isr_byte_count;
extern volatile uint32_t g_uart_framing_error_count;

// For bring-up: with TX jumpered straight to RX (PA9-PA10), whatever this
// sends must come back unchanged, with zero framing errors. Call from GDB
// (e.g. `call uart_write_then_read_echo(0xA5)`) -- uart_init() must already
// have run. Returns the received byte, or -1 if nothing arrived within the
// timeout (~entire function is a tight spin, no task-level delay involved).
int uart_write_then_read_echo(uint8_t tx);
