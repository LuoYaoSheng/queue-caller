#include "local_controls.hpp"
#include "status_led.hpp"

#include <array>
#include <cstdint>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
using queuecaller::Action;
using queuecaller::Status;

constexpr char tag[] = "queue-caller";
// Direct flywire assembly: RGB occupies one contiguous header group;
// display and buttons each occupy adjacent pins on the opposite header.
constexpr gpio_num_t red = GPIO_NUM_5;
constexpr gpio_num_t green = GPIO_NUM_6;
constexpr gpio_num_t blue = GPIO_NUM_7;
constexpr gpio_num_t left = GPIO_NUM_1;
constexpr gpio_num_t right = GPIO_NUM_0;
#if CONFIG_QCALL_ACTIVE_BUZZER
constexpr gpio_num_t buzzerPin = GPIO_NUM_10;
#endif
constexpr unsigned maxNumber = 9999;

uint32_t nowMs() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}

void configureOutput(gpio_num_t pin) {
    ESP_ERROR_CHECK(gpio_set_level(pin, 0));
    gpio_config_t output{};
    output.pin_bit_mask = 1ULL << pin;
    output.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&output));
}

void setRgb(Status status, uint32_t elapsed) {
    const bool on = queuecaller::statusLedOn(status, elapsed);
    gpio_set_level(red, on && status == Status::Error);
    gpio_set_level(green, on && status == Status::Ready);
    gpio_set_level(blue, on && status == Status::Connecting);
}

class Display {
public:
    void initialize() {
        i2c_master_bus_config_t bus{};
        bus.i2c_port = I2C_NUM_0;
        bus.sda_io_num = GPIO_NUM_3;
        bus.scl_io_num = GPIO_NUM_4;
        bus.clk_source = I2C_CLK_SRC_DEFAULT;
        bus.glitch_ignore_cnt = 7;
        bus.flags.enable_internal_pullup = true;
        ESP_ERROR_CHECK(i2c_new_master_bus(&bus, &bus_));

        for (std::size_t i = 0; i < address_.size(); ++i) {
            i2c_device_config_t device{};
            device.dev_addr_length = I2C_ADDR_BIT_LEN_7;
            device.device_address = address_[i];
            device.scl_speed_hz = 100000;
            ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_, &device, &device_[i]));
        }
    }

    bool show(unsigned number) const {
        // DIG1..DIG4 correspond to data addresses 0x68..0x6e on the wire.
        constexpr std::array<uint8_t, 10> digit{
            0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
        std::array<uint8_t, 4> segments{};
        for (auto it = segments.rbegin(); it != segments.rend(); ++it) {
            *it = digit[number % 10];
            number /= 10;
        }
        // Blank the panel until all four writes have succeeded.
        if (!send(0, 0x40)) return false;
        for (std::size_t i = 0; i < segments.size(); ++i) {
            if (!send(i + 1, segments[i])) return false;
        }
        return send(0, 0x41);
    }

private:
    bool send(std::size_t device, uint8_t value) const {
        return i2c_master_transmit(device_[device], &value, 1, 15) == ESP_OK;
    }

    const std::array<uint8_t, 5> address_{0x24, 0x34, 0x35, 0x36, 0x37};
    std::array<i2c_master_dev_handle_t, 5> device_{};
    i2c_master_bus_handle_t bus_ = nullptr;
};
}  // namespace

extern "C" void app_main() {
#if CONFIG_QCALL_ACTIVE_BUZZER
    configureOutput(buzzerPin);
#endif
    for (auto pin : {red, green, blue}) configureOutput(pin);
    gpio_config_t keys{};
    keys.pin_bit_mask = (1ULL << left) | (1ULL << right);
    keys.mode = GPIO_MODE_INPUT;
    keys.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&keys));

    Display display;
    display.initialize();
    queuecaller::Buttons buttons;
#if CONFIG_QCALL_ACTIVE_BUZZER
    queuecaller::ActiveBuzzer buzzer;
#endif

    unsigned number = 0;
    bool displayReady = display.show(number);
    uint32_t retrySince = nowMs();
    uint32_t statusSince = retrySince;
    uint32_t rejectedSince = 0;
    bool showRejected = false;
    Status previous = Status::Connecting;
    ESP_LOGI(tag, "Local hardware test; display %s; local number %04u",
             displayReady ? "ready" : "not responding", number);

    for (;;) {
        const uint32_t now = nowMs();
        const auto action = buttons.sample(gpio_get_level(left) == 0, gpio_get_level(right) == 0, now);
        if (action != Action::None) {
            unsigned desired = number;
            bool inRange = true;
            switch (action) {
                case Action::Next:
                    inRange = number < maxNumber;
                    if (inRange) ++desired;
                    break;
                case Action::Undo:
                    inRange = number > 0;
                    if (inRange) --desired;
                    break;
                case Action::Reset:
                    desired = 0;
                    break;
                case Action::None:
                    break;
            }
            if (inRange) {
                displayReady = display.show(desired);
                if (displayReady) number = desired;
                retrySince = nowMs();
            }
            const bool ok = inRange && displayReady;
            showRejected = !ok;
            if (showRejected) rejectedSince = nowMs();
#if CONFIG_QCALL_ACTIVE_BUZZER
            buzzer.start(!ok ? 3 : action == Action::Next ? 1 : 2, nowMs());
#endif
            const char* name = action == Action::Next ? "NEXT"
                               : action == Action::Undo ? "UNDO" : "RESET";
            ESP_LOGI(tag, "Action %s %s; display %s; local number %04u",
                     name, ok ? "accepted" : "rejected",
                     displayReady ? "ready" : "not responding", number);
        } else if (!displayReady && now - retrySince >= 1000) {
            displayReady = display.show(number);
            if (displayReady) ESP_LOGI(tag, "Display recovered; local number %04u", number);
            retrySince = nowMs();
        }

        const uint32_t outputTime = nowMs();
        if (showRejected && outputTime - rejectedSince >= 1000) showRejected = false;
        const auto status = !displayReady || showRejected ? Status::Error
                           : buttons.holdingBoth() ? Status::Connecting
                           : Status::Ready;
        if (status != previous) {
            previous = status;
            statusSince = outputTime;
        }
        setRgb(status, outputTime - statusSince);
#if CONFIG_QCALL_ACTIVE_BUZZER
        gpio_set_level(buzzerPin, buzzer.on(outputTime));
#endif
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
