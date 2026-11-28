// V3 carrier only. The original flywire app_main.cpp remains a separate target.
#include "board.hpp"
#include "ble_status.h"
#include "local_controls.hpp"
#include "status_led.hpp"

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#ifndef CONFIG_QC_V3_PCB
#error "Select sdkconfig.v3 for the V3 hardware entry point"
#endif

namespace {
namespace board = queuecaller::v3;
using queuecaller::Action;
using queuecaller::Status;
constexpr char tag[] = "v3_pcb";
constexpr uint8_t systemAddress = 0x24;
constexpr uint8_t firstDigitAddress = 0x34;
constexpr uint8_t displayOn = 0x71;
constexpr unsigned maxNumber = 9999;
constexpr std::array<uint8_t, 10> digit{
    0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};
constexpr int halfUs = 20;
constexpr int holdUs = 5;
constexpr int ackUs = 40;
constexpr int riseTimeoutUs = 100;

constexpr gpio_num_t gpio(unsigned pin) { return static_cast<gpio_num_t>(pin); }
void level(unsigned pin, int value) { ESP_ERROR_CHECK(gpio_set_level(gpio(pin), value)); }
bool high(unsigned pin) { return gpio_get_level(gpio(pin)) != 0; }
uint32_t nowMs() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }

class DisplayBus {
public:
    DisplayBus() {
        // Set released latches before enabling open-drain outputs. External
        // Same 3.3V direct display wiring as the working flywire bench.
        // Retain its internal pull-ups; no level shifter or push-pull high.
        level(board::sda, 1);
        level(board::scl, 1);
        gpio_config_t line{};
        line.pin_bit_mask = board::bus;
        line.mode = GPIO_MODE_INPUT_OUTPUT_OD;
        line.pull_up_en = GPIO_PULLUP_ENABLE;
        line.pull_down_en = GPIO_PULLDOWN_DISABLE;
        ESP_ERROR_CHECK(gpio_config(&line));
    }

    bool initialize() {
        // Nine fixed-pin recovery clocks, never an arbitrary GPIO scan.
        level(board::sda, 1);
        for (int i = 0; i < 9; ++i) {
            if (!release(board::scl)) return false;
            esp_rom_delay_us(halfUs);
            level(board::scl, 0);
            esp_rom_delay_us(halfUs);
        }
        if (!stop() || !high(board::sda) || !high(board::scl)) return false;
        return send(systemAddress, displayOn);
    }

    bool send(uint8_t address, uint8_t value) {
        if (!release(board::sda) || !release(board::scl)) return false;
        esp_rom_delay_us(halfUs);
        level(board::sda, 0);
        esp_rom_delay_us(halfUs);
        level(board::scl, 0);
        esp_rom_delay_us(halfUs);
        const bool acknowledged = write(static_cast<uint8_t>(address << 1)) && write(value);
        const bool stopped = stop();
        return acknowledged && stopped;
    }

private:
    static bool release(unsigned pin) {
        level(pin, 1);
        for (int waited = 0; waited < riseTimeoutUs; waited += 2) {
            if (high(pin)) return true;
            esp_rom_delay_us(2);
        }
        return high(pin);
    }

    static bool stop() {
        level(board::scl, 0);
        level(board::sda, 0);
        esp_rom_delay_us(halfUs);
        if (!release(board::scl)) {
            level(board::sda, 1);
            return false;
        }
        esp_rom_delay_us(halfUs);
        const bool released = release(board::sda);
        esp_rom_delay_us(halfUs);
        return released;
    }

    static bool write(uint8_t value) {
        for (int bit = 7; bit >= 0; --bit) {
            if (value & (1u << bit)) {
                if (!release(board::sda)) return false;
            } else {
                level(board::sda, 0);
            }
            esp_rom_delay_us(halfUs);
            if (!release(board::scl)) return false;
            esp_rom_delay_us(halfUs);
            level(board::scl, 0);
            esp_rom_delay_us(holdUs);
        }
        // Retain the existing TM1650 bench timing: sample ACK during the
        // low period following bit 8, then issue the ninth clock.
        level(board::sda, 1);
        esp_rom_delay_us(ackUs);
        const bool acknowledged = !high(board::sda);
        if (!release(board::scl)) return false;
        esp_rom_delay_us(halfUs);
        level(board::scl, 0);
        esp_rom_delay_us(holdUs);
        return acknowledged;
    }
};

bool showNumber(DisplayBus& bus, unsigned number) {
    std::array<uint8_t, 4> segments{};
    for (auto it = segments.rbegin(); it != segments.rend(); ++it) {
        *it = digit[number % 10];
        number /= 10;
    }
    for (std::size_t i = 0; i < segments.size(); ++i) {
        if (!bus.send(static_cast<uint8_t>(firstDigitAddress + i), segments[i])) return false;
    }
    return true;
}

void configureControls() {
    // Avoid an on-pulse when switching the four output pins to output mode.
    for (const auto pin : board::rgb) level(pin, 0);
    level(board::buzzer, 0);
    gpio_config_t outputs{};
    outputs.pin_bit_mask = board::outputs;
    outputs.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&outputs));
    gpio_config_t buttons{};
    buttons.pin_bit_mask = board::buttons;
    buttons.mode = GPIO_MODE_INPUT;
    buttons.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&buttons));
}

void bootTest() {
    for (const auto pin : board::rgb) {
        level(pin, 1);
        vTaskDelay(pdMS_TO_TICKS(250));
        level(pin, 0);
    }
    level(board::buzzer, 1);
    vTaskDelay(pdMS_TO_TICKS(80));
    level(board::buzzer, 0);
}

void setRgb(Status status, uint32_t elapsed) {
    const bool on = queuecaller::statusLedOn(status, elapsed);
    level(board::red, on && status == Status::Error);
    level(board::green, on && status == Status::Ready);
    level(board::blue, on && status == Status::Connecting);
}
}  // namespace

extern "C" void app_main() {
    configureControls();
    ESP_LOGI(tag, "V3 FLYWIRE PCB: RGB=5/6/7 Undo=1 Next=0 DAT=4 CLK=3 Buzzer=10 DIRECT; NO GPIO SCAN");
    ESP_LOGI(tag, "Boot check: red, green, blue, one 80ms beep (visual/audio inspection required)");
    bootTest();
    DisplayBus bus;
    queue_ble_start();
    queuecaller::Buttons buttons;
    queuecaller::ActiveBuzzer buzzer;
    unsigned number = 0;
    bool ready = false;
    bool rejected = false;
    uint32_t rejectedSince = 0;
    uint32_t retrySince = nowMs() - 2000;
    uint32_t healthSince = nowMs();
    Status previous = Status::Connecting;
    uint32_t statusSince = nowMs();

    for (;;) {
        const uint32_t now = nowMs();
        if (!ready && now - retrySince >= 2000) {
            retrySince = now;
            ready = bus.initialize() && showNumber(bus, number);
            healthSince = nowMs();
            if (ready) ESP_LOGI(tag, "TM1650 ready on fixed DAT=4 CLK=3, 3V3; number %04u", number);
            else ESP_LOGW(tag, "TM1650 unavailable on DAT=4 CLK=3; check 4-wire cable and 3V3 supply");
        }
        // Detect a disconnected display without waiting for a button press.
        if (ready && now - healthSince >= 1000) {
            healthSince = now;
            ready = showNumber(bus, number);
            if (!ready) {
                retrySince = nowMs();
                ESP_LOGW(tag, "TM1650 lost; retry only DAT=4 CLK=3");
            }
        }

        const auto action = buttons.sample(!high(board::undo), !high(board::next), nowMs());
        if (action != Action::None) {
            unsigned desired = number;
            bool inRange = true;
            const char* name = "RESET both keys";
            switch (action) {
                case Action::Next:
                    name = "NEXT GPIO0";
                    inRange = number < maxNumber;
                    if (inRange) ++desired;
                    break;
                case Action::Undo:
                    name = "UNDO GPIO1";
                    inRange = number > 0;
                    if (inRange) --desired;
                    break;
                case Action::Reset: desired = 0; break;
                case Action::None: break;
            }
            if (ready && inRange) {
                ready = showNumber(bus, desired);
                if (ready) number = desired;
                else retrySince = nowMs();
            }
            const bool ok = ready && inRange;
            rejected = !ok;
            if (rejected) rejectedSince = nowMs();
            buzzer.start(!ok ? 3 : action == Action::Next ? 1 : 2, nowMs());
            ESP_LOGI(tag, "%s %s; number %04u", name, ok ? "accepted" : "rejected", number);
        }

        const auto outputTime = nowMs();
        if (rejected && outputTime - rejectedSince >= 1000) rejected = false;
        const auto status = !ready || rejected ? Status::Error
                            : buttons.holdingBoth() ? Status::Connecting : Status::Ready;
        if (status != previous) { previous = status; statusSince = outputTime; }
        setRgb(status, outputTime - statusSince);
        level(board::buzzer, buzzer.on(outputTime));
        queue_ble_update(number, ready);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
