#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// NimBLE takes UUID bytes least significant first. All three share the upper 120 bits.
#define QC_UUID(low) low, 0x06, 0x88, 0x88, 0xb3, 0xf9, 0xe8, 0x80, 0xf4, 0x46, 0x4d, 0xd2, 0xe2, 0x67, 0x9a, 0x58
enum { QC_INFO_LEN = 14, QC_STATUS_LEN = 6 };
static inline void qc_info(uint8_t out[QC_INFO_LEN], const uint8_t device_id[6], bool simulated) {
    // QC, protocol 1, C3 model 1, direct-flywire variant 1, firmware 0.1.0.
    const uint8_t prefix[] = {'Q', 'C', 1, 1, simulated ? 0x81 : 1, 0, 1, 0};
    memcpy(out, prefix, sizeof(prefix));
    memcpy(out + sizeof(prefix), device_id, 6);
}
static inline void qc_status(uint8_t out[QC_STATUS_LEN], uint16_t number, bool ready) {
    const uint8_t status[] = {'Q', 'S', 1, ready ? 1 : 0, (uint8_t)number, (uint8_t)(number >> 8)};
    memcpy(out, status, sizeof(status));
}
