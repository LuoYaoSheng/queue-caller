#pragma once
#include <cstdint>

namespace queuecaller {

enum class Action { None, Next, Undo, Reset };

class Buttons {
public:
    Action sample(bool left, bool right, uint32_t now) {
        const unsigned raw = (left ? 1u : 0u) | (right ? 2u : 0u);
        if (raw != candidate_) {
            candidate_ = raw;
            candidateSince_ = now;
        }
        if (now - candidateSince_ < 30) return Action::None;

        const unsigned previous = stable_;
        stable_ = candidate_;
        if (!armed_) {
            armed_ = stable_ == 0;
            return Action::None;
        }
        if (stable_ == 3 && !chord_) {
            chord_ = true;
            chordSince_ = now;
        }
        if (chord_) {
            if (stable_ != 3) {
                chord_ = false;
                armed_ = stable_ == 0;
            } else if (now - chordSince_ >= 3000) {
                chord_ = false;
                armed_ = false;
                return Action::Reset;
            }
            return Action::None;
        }
        if (stable_ != 0) return Action::None;
        if (previous == 1) return Action::Undo;
        if (previous == 2) return Action::Next;
        return Action::None;
    }

    bool holdingBoth() const { return chord_; }

private:
    uint32_t candidateSince_ = 0;
    uint32_t chordSince_ = 0;
    unsigned candidate_ = 3;
    unsigned stable_ = 3;
    bool armed_ = false;
    bool chord_ = false;
};

class ActiveBuzzer {
public:
    void start(unsigned pulses, uint32_t now) {
        pulses_ = pulses;
        started_ = now;
    }

    bool on(uint32_t now) {
        if (pulses_ == 0) return false;
        const uint32_t elapsed = now - started_;
        if (elapsed / periodMs >= pulses_) {
            pulses_ = 0;
            return false;
        }
        return elapsed % periodMs < pulseMs;
    }

private:
    static constexpr uint32_t pulseMs = 80;
    static constexpr uint32_t periodMs = pulseMs + 100;
    uint32_t started_ = 0;
    unsigned pulses_ = 0;
};

}  // namespace queuecaller
