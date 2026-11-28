#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void queue_ble_start(void);
void queue_ble_update(uint16_t number, bool display_ready);
#ifdef __cplusplus
}
#endif
