
#pragma once
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

uint8_t crc8_compute(const uint8_t* data, size_t len);

#ifdef __cplusplus
}
#endif
