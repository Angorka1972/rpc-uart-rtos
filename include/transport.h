
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Message types
enum {
    TL_REQ   = 0x0B,
    TL_STREAM= 0x0C,
    TL_RESP  = 0x16,
    TL_ERR   = 0x21
};

// Initialize transport (starts tasks)
void transport_init(void);

// Send request; blocks until response or timeout.
// seq is auto-assigned. Returns response size or 0 on error.
size_t transport_call(const char* name, const uint8_t* args, size_t args_len,
                      uint8_t* out_buf, size_t out_max, uint32_t timeout_ms);

// Register function handler
typedef size_t (*rpc_handler_t)(const uint8_t* args, size_t args_len, uint8_t* out, size_t out_max);
bool rpc_register(const char* name, rpc_handler_t fn);

#ifdef __cplusplus
}
#endif
