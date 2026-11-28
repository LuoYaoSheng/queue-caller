// Bench build-up of the flywire prototype, one part at a time.
// Step 3: display, buttons, RGB status LED and buzzer, i.e. the whole local set.
#include "ble_status.h"
#include "local_controls.hpp"
#include "status_led.hpp"

#include <array>
#include <cstdint>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
using queuecaller::Action;
using queuecaller::Status;

constexpr char tag[] = "bench";

constexpr std::array<gpio_num_t, 3> ledPins{GPIO_NUM_5, GPIO_NUM_6, GPIO_NUM_7};  // red, green, blue
constexpr gpio_num_t left = GPIO_NUM_1;          // to ground, Undo
constexpr gpio_num_t right = GPIO_NUM_0;         // to ground, Next
constexpr gpio_num_t buzzerPin = GPIO_NUM_10;    // to the external low-side driver input only
constexpr unsigned maxNumber = 9999;

// Flywire map first (SDA=3, SCL=4), then every other reachable pin, so a
// swapped Dupont wire shows up in the log instead of as a dark panel. GPIO10
// is the buzzer driver input and is never used as a bus line.
constexpr std::array<gpio_num_t, 12> busPins{
    GPIO_NUM_3, GPIO_NUM_4, GPIO_NUM_0, GPIO_NUM_1, GPIO_NUM_2, GPIO_NUM_5,
    GPIO_NUM_6, GPIO_NUM_7, GPIO_NUM_8, GPIO_NUM_9, GPIO_NUM_20, GPIO_NUM_21};
constexpr unsigned pairCount =
    static_cast<unsigned>(busPins.size() * (busPins.size() - 1));

// TM1650: 0x24 takes the system byte, 0x34..0x37 are DIG1..DIG4.
constexpr uint8_t systemAddress = 0x24;
constexpr uint8_t firstDigitAddress = 0x34;
constexpr uint8_t displayOn = 0x71;  // top brightness, 8 segments, normal mode, on
constexpr std::array<uint8_t, 10> digit{
    0x3f, 0x06, 0x5b, 0x4f, 0x66, 0x6d, 0x7d, 0x07, 0x7f, 0x6f};

// 25 kHz on the ~45 kOhm internal pull-ups. Every rising edge waits for the
// line to arrive, so long fly wires cannot eat into the setup time.
constexpr int halfUs = 20;
constexpr int holdUs = 5;
constexpr int ackUs = 40;
constexpr int riseTimeoutUs = 100;

class SoftI2c {
public:
    SoftI2c(gpio_num_t sda, gpio_num_t scl) : sda_(sda), scl_(scl) {
        gpio_config_t line{};
        line.pin_bit_mask = (1ULL << sda_) | (1ULL << scl_);
        line.mode = GPIO_MODE_INPUT_OUTPUT_OD;
        line.pull_up_en = GPIO_PULLUP_ENABLE;
        gpio_config(&line);
        gpio_set_level(sda_, 1);
        gpio_set_level(scl_, 1);
    }

    // Nine clocks with SDA released set free a device parked in an ACK slot.
    void clear() {
        release(sda_);
        for (int pulse = 0; pulse < 9; ++pulse) {
            release(scl_);
            esp_rom_delay_us(halfUs);
            gpio_set_level(scl_, 0);
            esp_rom_delay_us(halfUs);
        }
        stop();
    }

    // True when nothing holds a line down or clamps it below a logic high.
    bool idleHigh() {
        release(sda_);
        release(scl_);
        esp_rom_delay_us(riseTimeoutUs);
        return gpio_get_level(sda_) == 1 && gpio_get_level(scl_) == 1;
    }

    // Both bytes of a TM1650 write carry an acknowledgement.
    bool send(uint8_t address, uint8_t value) {
        start();
        const bool acknowledged = write(static_cast<uint8_t>(address << 1)) && write(value);
        stop();
        return acknowledged;
    }

private:
    static void release(gpio_num_t pin) {
        gpio_set_level(pin, 1);
        for (int waited = 0; gpio_get_level(pin) == 0 && waited < riseTimeoutUs; waited += 2) {
            esp_rom_delay_us(2);
        }
    }

    void start() {
        release(sda_);
        release(scl_);
        esp_rom_delay_us(halfUs);
        gpio_set_level(sda_, 0);
        esp_rom_delay_us(halfUs);
        gpio_set_level(scl_, 0);
    }

    void stop() {
        gpio_set_level(sda_, 0);
        esp_rom_delay_us(halfUs);
        release(scl_);
        esp_rom_delay_us(halfUs);
        release(sda_);
        esp_rom_delay_us(halfUs);
    }

    bool write(uint8_t value) {
        for (int bit = 7; bit >= 0; --bit) {
            if (value >> bit & 1) {
                release(sda_);
            } else {
                gpio_set_level(sda_, 0);
            }
            esp_rom_delay_us(halfUs);
            release(scl_);
            esp_rom_delay_us(halfUs);
            gpio_set_level(scl_, 0);
            esp_rom_delay_us(holdUs);
        }
        // The TM1650 pulls SDA low after the 8th falling edge and lets go on the
        // next rising edge, so the ACK bit is read while SCL is still low.
        gpio_set_level(sda_, 1);
        esp_rom_delay_us(ackUs);
        const bool acknowledged = gpio_get_level(sda_) == 0;
        release(scl_);
        esp_rom_delay_us(halfUs);
        gpio_set_level(scl_, 0);
        esp_rom_delay_us(holdUs);
        return acknowledged;
    }

    gpio_num_t sda_;
    gpio_num_t scl_;
};

struct Link {
    gpio_num_t sda = GPIO_NUM_3;
    gpio_num_t scl = GPIO_NUM_4;
};

bool onBus(const Link& link, gpio_num_t pin) {
    return pin == link.sda || pin == link.scl;
}

void park(gpio_num_t pin) {
    gpio_config_t input{};
    input.pin_bit_mask = 1ULL << pin;
    input.mode = GPIO_MODE_INPUT;
    gpio_config(&input);
}

void configureOutput(gpio_num_t pin) {
    ESP_ERROR_CHECK(gpio_set_level(pin, 0));
    gpio_config_t output{};
    output.pin_bit_mask = 1ULL << pin;
    output.mode = GPIO_MODE_OUTPUT;
    ESP_ERROR_CHECK(gpio_config(&output));
}

bool showNumber(SoftI2c& bus, unsigned number) {
    std::array<uint8_t, 4> segments{};
    for (auto it = segments.rbegin(); it != segments.rend(); ++it) {
        *it = digit[number % 10];
        number /= 10;
    }
    bool shown = true;
    for (std::size_t i = 0; i < segments.size(); ++i) {
        shown = bus.send(static_cast<uint8_t>(firstDigitAddress + i), segments[i]) && shown;
    }
    return shown;
}

// The first picture is 8888 at full brightness, so a hit is visible at once.
bool drivesDisplay(gpio_num_t sda, gpio_num_t scl) {
    SoftI2c bus{sda, scl};
    bus.clear();
    // A line that cannot rise, the RGB LED pins for instance, would read as an
    // acknowledgement on every byte, so only a properly idle bus is probed.
    if (!bus.idleHigh()) return false;
    if (!bus.send(systemAddress, displayOn)) return false;
    for (uint8_t address = firstDigitAddress; address < firstDigitAddress + 4; ++address) {
        if (!bus.send(address, 0x7f)) return false;
    }
    return true;
}

bool findDisplay(Link& link) {
    for (const auto sda : busPins) {
        for (const auto scl : busPins) {
            if (sda == scl) continue;
            if (drivesDisplay(sda, scl)) {
                link = Link{sda, scl};
                return true;
            }
            park(sda);
            park(scl);
        }
    }
    return false;
}

// Both are called after every search, which borrows all reachable pins.
void configureButtons(const Link& link) {
    gpio_config_t keys{};
    keys.pin_bit_mask = ((1ULL << left) | (1ULL << right)) &
                        ~((1ULL << link.sda) | (1ULL << link.scl));
    keys.mode = GPIO_MODE_INPUT;
    keys.pull_up_en = GPIO_PULLUP_ENABLE;
    if (keys.pin_bit_mask != 0) ESP_ERROR_CHECK(gpio_config(&keys));
}

// The RGB LED reports the state unless the display turned out to sit on its pins.
void restoreLed(const Link& link) {
    for (const auto pin : ledPins) {
        if (!onBus(link, pin)) configureOutput(pin);
    }
}

void setRgb(Status status, uint32_t elapsed, const Link& link) {
    const bool on = queuecaller::statusLedOn(status, elapsed);
    const bool lit[3]{on && status == Status::Error, on && status == Status::Ready,
                      on && status == Status::Connecting};
    for (std::size_t i = 0; i < ledPins.size(); ++i) {
        if (!onBus(link, ledPins[i])) gpio_set_level(ledPins[i], lit[i]);
    }
}

uint32_t nowMs() {
    return static_cast<uint32_t>(esp_timer_get_time() / 1000);
}
}  // namespace

extern "C" void app_main() {
    configureOutput(buzzerPin);
    queue_ble_start();

    Link link;
    SoftI2c bus{link.sda, link.scl};
    queuecaller::Buttons buttons;
    queuecaller::ActiveBuzzer buzzer;
    bool ready = false;
    unsigned number = 0;
    unsigned nextCount = 0;
    unsigned undoCount = 0;
    unsigned resetCount = 0;
    unsigned rejectedCount = 0;
    bool showRejected = false;
    uint32_t rejectedSince = 0;
    uint32_t searchSince = nowMs() - 2000;  // search at once
    uint32_t logSince = 0;
    Status previous = Status::Connecting;
    uint32_t statusSince = nowMs();

    for (;;) {
        const uint32_t now = nowMs();
        if (!ready && now - searchSince >= 2000) {
            searchSince = now;
            ready = findDisplay(link);
            configureButtons(link);
            restoreLed(link);
            if (ready) {
                bus = SoftI2c{link.sda, link.scl};
                ready = bus.send(systemAddress, displayOn) && showNumber(bus, number);
                logSince = now;
                ESP_LOGI(tag, "TM1650 on SDA=GPIO%d SCL=GPIO%d",
                         static_cast<int>(link.sda), static_cast<int>(link.scl));
            } else {
                ESP_LOGW(tag, "TM1650 silent: no answer on any of %u pin pairs", pairCount);
            }
        }

        const auto action = buttons.sample(gpio_get_level(left) == 0, gpio_get_level(right) == 0, nowMs());
        if (action != Action::None) {
            unsigned desired = number;
            bool inRange = true;
            const char* name = "RESET from both";
            switch (action) {
                case Action::Next:
                    name = "NEXT from GPIO0";
                    ++nextCount;
                    inRange = number < maxNumber;
                    if (inRange) ++desired;
                    break;
                case Action::Undo:
                    name = "UNDO from GPIO1";
                    ++undoCount;
                    inRange = number > 0;
                    if (inRange) --desired;
                    break;
                case Action::Reset:
                    ++resetCount;
                    desired = 0;
                    break;
                case Action::None:
                    break;
            }
            if (ready && inRange) {
                ready = showNumber(bus, desired);
                if (ready) {
                    number = desired;
                } else {
                    searchSince = nowMs();  // lost while writing: search again after the pause
                }
            }
            const bool ok = ready && inRange;
            showRejected = !ok;
            rejectedCount += !ok;
            if (showRejected) rejectedSince = nowMs();
            // Three pulses for a rejected action, one for Next, two for Undo and Reset.
            buzzer.start(!ok ? 3 : action == Action::Next ? 1 : 2, nowMs());
            ESP_LOGI(tag, "%s %s; number %04u", name, ok ? "accepted" : "rejected", number);
        }

        const uint32_t outputTime = nowMs();
        if (showRejected && outputTime - rejectedSince >= 1000) showRejected = false;
        const auto status = !ready || showRejected ? Status::Error
                           : buttons.holdingBoth() ? Status::Connecting
                           : Status::Ready;
        if (status != previous) {
            previous = status;
            statusSince = outputTime;
        }
        setRgb(status, outputTime - statusSince, link);
        gpio_set_level(buzzerPin, buzzer.on(outputTime));

        if (ready && now - logSince >= 3000) {
            logSince = now;
            ESP_LOGI(tag, "number %04u; next=%u undo=%u reset=%u rejected=%u; SDA=GPIO%d SCL=GPIO%d",
                     number, nextCount, undoCount, resetCount, rejectedCount,
                     static_cast<int>(link.sda), static_cast<int>(link.scl));
        }
        queue_ble_update(number, ready);
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
