// Run the actual V3 app loop against a GPIO-level TM1650/keys model.
#include "driver/gpio.h"
#include "v3/board.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace b = queuecaller::v3;
extern "C" void app_main();
namespace {
struct Finished {};
struct Write { uint64_t us; unsigned pin; int value; };
struct Snapshot { uint64_t us; unsigned number; bool ready; };
uint64_t clockUs, endUs;
std::array<int, 22> latch{};
std::array<gpio_mode_t, 22> mode{};
std::vector<Write> writes;
std::vector<Snapshot> snapshots;
std::vector<std::array<unsigned,2>> transactions;
std::vector<std::string> logs;
std::function<bool(unsigned, uint64_t)> pressed;
std::function<bool(uint64_t)> connected;
bool stuckSda, stuckScl, transaction;
unsigned bitCount, byte;
std::vector<unsigned> bytes;
constexpr uint64_t allowed = b::outputs | b::buttons | b::bus;
void checkPin(unsigned pin) { assert(pin < 22 && (allowed & (1ULL << pin))); }
void reset(unsigned limitMs) {
    clockUs = 0; endUs = limitMs * 1000ULL;
    latch.fill(0); mode.fill(GPIO_MODE_INPUT);
    writes.clear(); snapshots.clear(); transactions.clear(); logs.clear(); bytes.clear();
    stuckSda = stuckScl = transaction = false; bitCount = byte = 0;
    pressed = [](unsigned, uint64_t) { return false; };
    connected = [](uint64_t) { return true; };
}
void run() {
    try { app_main(); assert(false); } catch (const Finished&) {}
    assert(mode[b::undo] == GPIO_MODE_INPUT && mode[b::next] == GPIO_MODE_INPUT);
    assert(mode[b::sda] == GPIO_MODE_INPUT_OUTPUT_OD && mode[b::scl] == GPIO_MODE_INPUT_OUTPUT_OD);
    for (const auto& w : writes) assert(w.pin != b::undo && w.pin != b::next);
    for (unsigned pin : b::rgb) assert(mode[pin] == GPIO_MODE_OUTPUT);
    assert(mode[b::buzzer] == GPIO_MODE_OUTPUT);
}
std::vector<unsigned> numbers() {
    std::vector<unsigned> result;
    for (const auto& s : snapshots) if (s.ready && (result.empty() || result.back() != s.number)) result.push_back(s.number);
    return result;
}
bool logged(const char* part) {
    return std::any_of(logs.begin(), logs.end(), [part](const auto& s) { return s.find(part) != std::string::npos; });
}
}  // namespace

int gpio_config(const gpio_config_t* c) {
    assert(c->pin_bit_mask && !(c->pin_bit_mask & ~allowed));
    if (c->pin_bit_mask & b::buttons) assert(c->mode == GPIO_MODE_INPUT);
    if (c->pin_bit_mask & b::bus) {
        assert(c->mode == GPIO_MODE_INPUT_OUTPUT_OD);
        assert(c->pull_up_en == GPIO_PULLUP_ENABLE);
    }
    for (unsigned i = 0; i < mode.size(); ++i) if (c->pin_bit_mask & (1ULL << i)) {
        if (c->mode == GPIO_MODE_OUTPUT) assert(latch[i] == 0);
        mode[i] = c->mode;
    }
    return 0;
}
int gpio_set_level(gpio_num_t pin, int value) {
    checkPin(pin); assert(pin != static_cast<int>(b::undo) && pin != static_cast<int>(b::next));
    writes.push_back({clockUs, static_cast<unsigned>(pin), value});
    const auto previous = latch[pin]; latch[pin] = value;
    if (mode[b::sda] != GPIO_MODE_INPUT_OUTPUT_OD || mode[b::scl] != GPIO_MODE_INPUT_OUTPUT_OD) return 0;
    if (pin == static_cast<int>(b::sda) && latch[b::scl] && previous != value) {
        if (!value) { transaction = true; bitCount = byte = 0; bytes.clear(); }
        else {
            if (transaction && bytes.size() == 2 && connected(clockUs/1000) && !stuckSda && !stuckScl)
                transactions.push_back({bytes[0],bytes[1]});
            transaction = false;
        }
    }
    if (pin == static_cast<int>(b::scl) && previous != value && transaction && !stuckScl) {
        if (value) {
            if (bitCount < 8) byte = (byte << 1) | latch[b::sda];
            ++bitCount;
        } else if (bitCount == 9) { bytes.push_back(byte); byte = bitCount = 0; }
    }
    return 0;
}
int gpio_get_level(gpio_num_t pin) {
    checkPin(pin);
    if ((1ULL << pin) & b::buttons) return !pressed(pin, clockUs/1000);
    if (pin == static_cast<int>(b::scl) && stuckScl) return 0;
    if (pin == static_cast<int>(b::sda)) {
        if (stuckSda) return 0;
        if (transaction && bitCount == 8 && connected(clockUs/1000)) return 0;
    }
    return latch[pin];
}
void esp_rom_delay_us(unsigned us) { clockUs += us; }
int64_t esp_timer_get_time() { return clockUs; }
void vTaskDelay(unsigned ms) { clockUs += ms * 1000ULL; if (clockUs >= endUs) throw Finished{}; }
void mock_log(const char*, const char* fmt, ...) {
    char buf[512]; va_list args; va_start(args,fmt); vsnprintf(buf,sizeof(buf),fmt,args); va_end(args);
    logs.emplace_back(buf);
}
extern "C" void queue_ble_start() {}
extern "C" void queue_ble_update(uint16_t number, bool ready) { snapshots.push_back({clockUs,number,ready}); }

int main() {
    reset(6200);
    pressed = [](unsigned pin, uint64_t ms) {
        if (ms >= 2200 && ms < 5500) return true;
        return pin == b::next ? (ms>=1200 && ms<1300) || (ms>=1800 && ms<1900)
                              : (ms>=1500 && ms<1600);
    };
    run();
    assert((numbers() == std::vector<unsigned>{0,1,0,1,0}));
    assert(logged("NEXT GPIO0 accepted") && logged("UNDO GPIO1 accepted") && logged("RESET both keys accepted"));
    assert(std::count_if(logs.begin(),logs.end(),[](const auto& s){ return s.find("RESET both keys accepted")!=std::string::npos; })==1);
    for (const auto& t : transactions) assert(t[0] == 0x48 || t[0] == 0x68 || t[0] == 0x6a || t[0] == 0x6c || t[0] == 0x6e);
    assert(!transactions.empty());
    for (const auto pair : {std::array<unsigned,2>{b::red,0}, {b::green,250}, {b::blue,500}, {b::buzzer,750}}) {
        const auto it = std::find_if(writes.begin(),writes.end(),[&](const auto& w){return w.pin==pair[0] && w.value==1;});
        assert(it!=writes.end() && it->us == pair[1]*1000ULL);
    }

    reset(4000); connected = [](uint64_t){return false;};
    pressed = [](unsigned pin,uint64_t ms){return pin==b::next && ms>=1200 && ms<1300;};
    run(); assert(numbers().empty() && logged("NEXT GPIO0 rejected"));
    assert(std::all_of(snapshots.begin(),snapshots.end(),[](auto s){return !s.ready && s.number==0;}));

    for (bool scl : {false,true}) {
        reset(5000); stuckScl=scl; stuckSda=!scl; run();
        assert(numbers().empty() && snapshots.size()>100);
    }

    reset(6500);
    connected = [](uint64_t ms){return ms<2000 || ms>=4500;};
    pressed = [](unsigned pin,uint64_t ms){return pin==b::next && ((ms>=1200 && ms<1300)||(ms>=3000 && ms<3100)||(ms>=5500 && ms<5600));};
    run(); assert((numbers()==std::vector<unsigned>{0,1,2}));
    assert(logged("TM1650 lost") && logged("NEXT GPIO0 rejected"));

    reset(2500);
    pressed = [](unsigned pin,uint64_t ms){return pin==b::next && (ms<1100 || (ms>=1500 && ms<1600));};
    run(); assert((numbers()==std::vector<unsigned>{0,1}));
    std::puts("PASS: actual V3 app GPIO allowlist/directions, boot outputs, fixed bus, ACK/no-ACK/stuck-line recovery, Next/Undo/reset, boot-held key, display disconnect/reconnect and BLE snapshot");
}
