
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Frame markers
enum {
    LL_HEAD_MAGIC = 0xFA,
    LL_DATA_MAGIC = 0xFB,
    LL_TAIL_MAGIC = 0xFE
};

// Encode TL payload into link-layer frame, write to out_buf.
// Returns total frame size, or 0 on error.
size_t ll_encode_frame(const uint8_t* tl_payload, size_t tl_len, uint8_t* out_buf, size_t out_max);

// Stateful decoder: feed bytes from UART, call callback on full frame.
typedef void (*ll_on_frame_t)(const uint8_t* tl_payload, size_t tl_len, void* user);

typedef struct {
    uint8_t  buf[RX_FRAME_MAX];
    size_t   idx;
    size_t   expected; // expected TL length + 1 (includes 0xFB)
    enum { S_SYNC, S_HDR1, S_HDR2, S_HDRCRC, S_DATAMARK, S_PAYLOAD, S_PKGSUM, S_TAIL } state;
    uint8_t  hdr[4];
    size_t   payload_len;
} ll_decoder_t;

void ll_decoder_init(ll_decoder_t* d);
void ll_decoder_feed(ll_decoder_t* d, uint8_t byte, ll_on_frame_t cb, void* user);

#ifdef __cplusplus
}
#endif
