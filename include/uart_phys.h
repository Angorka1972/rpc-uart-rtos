
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Initialize UART (mock on PC, real UART on MCU)
bool uart_init(uint32_t baud);

// Write bytes (blocking)
size_t uart_write(const uint8_t* data, size_t len);

// Non-blocking read of a single byte. Returns true if a byte was read.
bool uart_read_byte(uint8_t* out);

// Feed a byte from IRQ (optional for MCU builds)
void uart_rx_isr_feed(uint8_t byte);

#ifdef __cplusplus
}
#endif
