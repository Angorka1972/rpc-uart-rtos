
#include "app.h"
#include "transport.h"
#include <string.h>
#include <stdint.h>

static size_t echo_fn(const uint8_t* args, size_t args_len, uint8_t* out, size_t out_max) {
    size_t n = args_len < out_max ? args_len : out_max;
    memcpy(out, args, n);
    return n;
}

static size_t add_u16_fn(const uint8_t* args, size_t args_len, uint8_t* out, size_t out_max) {
    if (args_len < 4 || out_max < 2) return 0;
    uint16_t a = (uint16_t)args[0] | ((uint16_t)args[1] << 8);
    uint16_t b = (uint16_t)args[2] | ((uint16_t)args[3] << 8);
    uint16_t s = (uint16_t)(a + b);
    out[0] = (uint8_t)(s & 0xFF);
    out[1] = (uint8_t)((s >> 8) & 0xFF);
    return 2;
}

void app_register_functions(void) {
    rpc_register("echo", echo_fn);
    rpc_register("add_u16", add_u16_fn);
}
