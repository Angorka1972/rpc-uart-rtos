
#include "uart_phys.h"
#include "link_layer.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <mutex>

static std::mutex txm;
static std::vector<uint8_t> loopback_rx;

// Simple loopback mock: whatever we write is fed back to RX with a small delay.
bool uart_init(uint32_t baud) {
    (void)baud;
    return true;
}

size_t uart_write(const uint8_t* data, size_t len) {
    std::lock_guard<std::mutex> lk(txm);
    // Push to loopback buffer
    loopback_rx.insert(loopback_rx.end(), data, data + len);
    return len;
}

bool uart_read_byte(uint8_t* out) {
    std::lock_guard<std::mutex> lk(txm);
    if (loopback_rx.empty()) return false;
    *out = loopback_rx.front();
    loopback_rx.erase(loopback_rx.begin());
    return true;
}

void uart_rx_isr_feed(uint8_t byte) {
    std::lock_guard<std::mutex> lk(txm);
    loopback_rx.push_back(byte);
}
