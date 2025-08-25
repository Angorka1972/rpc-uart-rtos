
#pragma once

// ---------- CRC parameters ----------
#define CRC8_POLY   0x07u  // CRC-8/ATM
#define CRC8_INIT   0x00u

// ---------- Sizes / limits ----------
#define RX_FRAME_MAX    1024u
#define TX_FRAME_MAX    1024u
#define TL_NAME_MAX     64u

// ---------- Timeouts (ms) ----------
#define RPC_REQUEST_TIMEOUT_MS   500u
