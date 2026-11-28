#include "ble_status.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void) {
    uint16_t number = 37;
    queue_ble_update(number, false);
    queue_ble_start();
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(2000));
        number = (number + 1) % 10000;
        queue_ble_update(number, false);
    }
}
