
#include "link_layer.h"
#include "protocol_config.h"
#include "crc8.h"
#include <string.h>

size_t ll_encode_frame(const uint8_t* tl_payload, size_t tl_len, uint8_t* out_buf, size_t out_max) {
    // Layout:
    // [0]=0xFA [1]=len_l [2]=len_h [3]=crc8_hdr [4]=0xFB [5..n]=TL [n+1]=crc8_all [n+2]=0xFE
    // len = 1 (0xFB) + tl_len
    const size_t len = 1 + tl_len;
    if (5 + tl_len + 2 > out_max) return 0;

    out_buf[0] = LL_HEAD_MAGIC;
    out_buf[1] = (uint8_t)(len & 0xFFu);
    out_buf[2] = (uint8_t)((len >> 8) & 0xFFu);
    out_buf[3] = crc8_compute(out_buf, 3);
    out_buf[4] = LL_DATA_MAGIC;
    memcpy(&out_buf[5], tl_payload, tl_len);
    const size_t n = 4 + 1 + tl_len; // bytes [0..n] inclusive for full-packet CRC
    out_buf[5 + tl_len] = crc8_compute(out_buf, n + 1); // CRC over [0..n]
    out_buf[6 + tl_len] = LL_TAIL_MAGIC;
    return 7 + tl_len;
}

void ll_decoder_init(ll_decoder_t* d) {
    memset(d, 0, sizeof(*d));
    d->state = S_SYNC;
}

void ll_decoder_feed(ll_decoder_t* d, uint8_t byte, ll_on_frame_t cb, void* user) {
    switch (d->state) {
        case S_SYNC:
            if (byte == LL_HEAD_MAGIC) {
                d->hdr[0] = byte;
                d->idx = 1;
                d->state = S_HDR1;
            }
            break;
        case S_HDR1:
            d->hdr[1] = byte;
            d->idx = 2;
            d->state = S_HDR2;
            break;
        case S_HDR2:
            d->hdr[2] = byte;
            d->idx = 3;
            d->state = S_HDRCRC;
            break;
        case S_HDRCRC: {
            uint8_t calc = crc8_compute(d->hdr, 3);
            if (calc != byte) { d->state = S_SYNC; break; }
            d->hdr[3] = byte;
            // expected length includes 0xFB
            d->expected = (size_t)d->hdr[1] | ((size_t)d->hdr[2] << 8);
            if (d->expected < 1 || d->expected > RX_FRAME_MAX) { d->state = S_SYNC; break; }
            d->state = S_DATAMARK;
            break;
        }
        case S_DATAMARK:
            if (byte != LL_DATA_MAGIC) { d->state = S_SYNC; break; }
            d->payload_len = d->expected - 1; // exclude 0xFB
            d->idx = 0;
            d->state = S_PAYLOAD;
            break;
        case S_PAYLOAD:
            if (d->idx < d->payload_len) {
                d->buf[d->idx++] = byte;
                if (d->idx == d->payload_len) d->state = S_PKGSUM;
            } else {
                d->state = S_SYNC;
            }
            break;
        case S_PKGSUM: {
            // compute CRC over [0..n] where n = 4 + 1 + payload_len - 1
            // Reconstruct a temp header to compute
            uint8_t tmp[5];
            tmp[0] = d->hdr[0];
            tmp[1] = d->hdr[1];
            tmp[2] = d->hdr[2];
            tmp[3] = d->hdr[3];
            tmp[4] = LL_DATA_MAGIC;
            // Compute over tmp[0..4] + payload
            uint8_t crc = crc8_compute(tmp, 5);
            crc = crc8_compute(d->buf, d->payload_len) ^ crc; // naive combine won't work; compute in one pass:
            // Fix: compute in one pass:
            uint8_t calc = 0;
            {
                uint8_t accum[5];
                memcpy(accum, tmp, 5);
                calc = crc8_compute(accum, 5);
                calc = crc8_compute(d->buf, d->payload_len) ^ calc; // still wrong; do incremental
            }
            // Proper incremental computation:
            // We'll re-run CRC over header+payload to be safe.
            uint8_t header_plus_payload[5 + RX_FRAME_MAX];
            memcpy(header_plus_payload, tmp, 5);
            memcpy(header_plus_payload + 5, d->buf, d->payload_len);
            uint8_t calc_all = crc8_compute(header_plus_payload, 5 + d->payload_len);
            if (calc_all != byte) { d->state = S_SYNC; break; }
            d->state = S_TAIL;
            break;
        }
        case S_TAIL:
            if (byte == LL_TAIL_MAGIC) {
                // emit frame
                if (cb) cb(d->buf, d->payload_len, user);
            }
            d->state = S_SYNC;
            break;
        default:
            d->state = S_SYNC;
            break;
    }
}
