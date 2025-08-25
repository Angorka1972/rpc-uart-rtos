
#include "transport.h"
#include "link_layer.h"
#include "uart_phys.h"
#include "rtos_port.h"
#include "protocol_config.h"
#include <string.h>
#include <vector>
#include <map>
#include <string>

// RPC registry
static std::map<std::string, rpc_handler_t> g_registry;
bool rpc_register(const char* name, rpc_handler_t fn) {
    if (!name || !fn) return false;
    g_registry[name] = fn;
    return true;
}

// Queues
typedef struct {
    uint8_t tl[TX_FRAME_MAX];
    size_t  len;
} frame_t;

static QueueHandle_t q_tx;
static QueueHandle_t q_rx;

// Pending requests map: seq -> response buffer
struct Pending {
    std::mutex m;
    std::map<uint8_t, std::vector<uint8_t>> resp; // when response arrives
};
static Pending pending;

static uint8_t next_seq = 1;

static void tl_build(uint8_t type, uint8_t seq, const char* name, const uint8_t* args, size_t args_len,
                     std::vector<uint8_t>& out) {
    out.clear();
    out.push_back(type);
    out.push_back(seq);
    size_t name_len = strlen(name);
    out.insert(out.end(), name, name + name_len);
    out.push_back(0x00); // terminator
    if (args && args_len) out.insert(out.end(), args, args + args_len);
}

static void tx_task(void*) {
    uart_init(115200);
    // Pump frames from q_tx into UART
    for (;;) {
        frame_t f{};
        if (xQueueReceive(q_tx, &f, 50)) {
            uart_write(f.tl, f.len);
        } else {
            vTaskDelay(1);
        }
    }
}

static void rx_task(void*) {
    ll_decoder_t dec;
    ll_decoder_init(&dec);
    auto cb = [](const uint8_t* tl, size_t tl_len, void* /*user*/){
        if (tl_len < 2) return;
        uint8_t type = tl[0];
        uint8_t seq  = tl[1];
        const char* name = (const char*)&tl[2];
        size_t name_len = strnlen(name, TL_NAME_MAX);
        const uint8_t* args = (const uint8_t*)&tl[2 + name_len + 1];
        size_t args_len = tl_len - (2 + name_len + 1);

        if (type == TL_RESP || type == TL_ERR) {
            std::lock_guard<std::mutex> lk(pending.m);
            pending.resp[seq] = std::vector<uint8_t>(tl, tl + tl_len);
            return;
        }

        if (type == TL_REQ || type == TL_STREAM) {
            auto it = g_registry.find(std::string(name, name_len));
            std::vector<uint8_t> resp_payload;
            uint8_t resp_type = TL_RESP;
            if (it == g_registry.end()) {
                // build error: name not found
                resp_type = TL_ERR;
                const char* msg = "fn_not_found";
                std::vector<uint8_t> out;
                tl_build(resp_type, seq, name, (const uint8_t*)msg, strlen(msg), out);
                uint8_t frame[TX_FRAME_MAX]; size_t flen = ll_encode_frame(out.data(), out.size(), frame, sizeof(frame));
                frame_t f{}; f.len = flen; memcpy(f.tl, frame, flen);
                xQueueSend(q_tx, &f, 10);
                return;
            } else {
                uint8_t out_buf[TX_FRAME_MAX];
                size_t out_len = it->second(args, args_len, out_buf, sizeof(out_buf));
                std::vector<uint8_t> out;
                tl_build(resp_type, seq, name, out_buf, out_len, out);
                uint8_t frame[TX_FRAME_MAX]; size_t flen = ll_encode_frame(out.data(), out.size(), frame, sizeof(frame));
                frame_t f{}; f.len = flen; memcpy(f.tl, frame, flen);
                xQueueSend(q_tx, &f, 10);
                return;
            }
        }
    };

    for (;;) {
        uint8_t b;
        if (uart_read_byte(&b)) {
            ll_decoder_feed(&dec, b, cb, nullptr);
        } else {
            vTaskDelay(1);
        }
    }
}

void transport_init(void) {
    q_tx = xQueueCreate(8, sizeof(frame_t));
    q_rx = xQueueCreate(8, sizeof(frame_t));
    xTaskCreate(tx_task, "tx", 1024, nullptr, 1, nullptr);
    xTaskCreate(rx_task, "rx", 1024, nullptr, 1, nullptr);
}

size_t transport_call(const char* name, const uint8_t* args, size_t args_len,
                      uint8_t* out_buf, size_t out_max, uint32_t timeout_ms) {
    if (!name) return 0;
    uint8_t seq = next_seq++;
    std::vector<uint8_t> tl;
    tl_build(TL_REQ, seq, name, args, args_len, tl);
    uint8_t frame[TX_FRAME_MAX];
    size_t flen = ll_encode_frame(tl.data(), tl.size(), frame, sizeof(frame));
    if (!flen) return 0;
    frame_t f{}; f.len = flen; memcpy(f.tl, frame, flen);
    if (!xQueueSend(q_tx, &f, 50)) return 0;

    uint32_t start = xTaskGetTickCount();
    for (;;) {
        {
            std::lock_guard<std::mutex> lk(pending.m);
            auto it = pending.resp.find(seq);
            if (it != pending.resp.end()) {
                const auto& resp = it->second;
                // resp TL: [type][seq][name...0][payload...]
                if (resp.size() <= out_max) {
                    memcpy(out_buf, resp.data(), resp.size());
                    size_t len = resp.size();
                    pending.resp.erase(it);
                    return len;
                } else {
                    size_t len = out_max;
                    memcpy(out_buf, resp.data(), len);
                    pending.resp.erase(it);
                    return len;
                }
            }
        }
        if (xTaskGetTickCount() - start > timeout_ms) return 0;
        vTaskDelay(1);
    }
}
