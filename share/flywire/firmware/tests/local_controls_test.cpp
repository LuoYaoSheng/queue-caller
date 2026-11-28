#include "main/local_controls.hpp"

#include <cassert>
#include <cstdint>
#include <cstdio>

using queuecaller::Action;
using queuecaller::ActiveBuzzer;
using queuecaller::Buttons;

void testSinglePresses() {
    Buttons keys;
    assert(keys.sample(false, true, 0) == Action::None);
    assert(keys.sample(false, true, 4000) == Action::None);
    assert(keys.sample(false, false, 4010) == Action::None);
    assert(keys.sample(false, false, 4040) == Action::None);

    assert(keys.sample(false, true, 4050) == Action::None);
    assert(keys.sample(false, false, 4055) == Action::None);
    assert(keys.sample(false, false, 4090) == Action::None);
    assert(keys.sample(false, true, 4100) == Action::None);
    assert(keys.sample(false, true, 4130) == Action::None);
    assert(keys.sample(false, false, 4140) == Action::None);
    assert(keys.sample(false, false, 4170) == Action::Next);
    assert(keys.sample(false, false, 4180) == Action::None);

    assert(keys.sample(true, false, 4190) == Action::None);
    assert(keys.sample(true, false, 4220) == Action::None);
    assert(keys.sample(false, false, 4230) == Action::None);
    assert(keys.sample(false, false, 4260) == Action::Undo);
}

void testChord() {
    Buttons keys;
    assert(keys.sample(false, false, 0) == Action::None);
    assert(keys.sample(false, false, 30) == Action::None);
    assert(keys.sample(true, true, 100) == Action::None);
    assert(keys.sample(true, true, 130) == Action::None);
    assert(keys.holdingBoth());
    assert(keys.sample(true, true, 3129) == Action::None);
    assert(keys.sample(true, true, 3130) == Action::Reset);
    assert(keys.sample(true, true, 8000) == Action::None);
    assert(keys.sample(false, false, 8010) == Action::None);
    assert(keys.sample(false, false, 8040) == Action::None);

    assert(keys.sample(true, true, 9000) == Action::None);
    assert(keys.sample(true, true, 9030) == Action::None);
    assert(keys.sample(true, false, 12029) == Action::None);
    assert(keys.sample(true, false, 12059) == Action::None);
    assert(!keys.holdingBoth());
    assert(keys.sample(false, false, 12100) == Action::None);
    assert(keys.sample(false, false, 12130) == Action::None);
}

void testActiveBuzzer() {
    ActiveBuzzer buzzer;
    assert(!buzzer.on(0));
    for (unsigned pulses = 1; pulses <= 3; ++pulses) {
        uint32_t start = UINT32_MAX - 50;
        buzzer.start(pulses, start);
        for (uint32_t t = 0; t < 800; ++t) {
            assert(buzzer.on(start + t) == (t / 180 < pulses && t % 180 < 80));
        }
    }
    buzzer.start(3, 100);
    assert(buzzer.on(100));
    buzzer.start(1, 120);
    assert(buzzer.on(199));
    assert(!buzzer.on(200));
    assert(!buzzer.on(300));
}

int main() {
    testSinglePresses();
    testChord();
    testActiveBuzzer();
    std::puts("PASS: button debounce, boot hold, single release, chord reset/cancel, active-buzzer timing and wraparound");
}
