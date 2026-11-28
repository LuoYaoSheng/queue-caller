#pragma once
#include <array>
#include <cstdint>

namespace queuecaller::v3 {
// Current Control PCB; SW1 is Undo, SW2 is Next. All outputs active high.
inline constexpr unsigned red = 5;
inline constexpr unsigned green = 6;
inline constexpr unsigned blue = 7;
inline constexpr unsigned undo = 1;
inline constexpr unsigned next = 0;
inline constexpr unsigned sda = 4;
inline constexpr unsigned scl = 3;
inline constexpr unsigned buzzer = 10;
inline constexpr std::array<unsigned, 3> rgb{red, green, blue};
inline constexpr uint64_t outputs = (1ULL << red) | (1ULL << green) |
                                    (1ULL << blue) | (1ULL << buzzer);
inline constexpr uint64_t buttons = (1ULL << undo) | (1ULL << next);
inline constexpr uint64_t bus = (1ULL << sda) | (1ULL << scl);
static_assert((outputs & buttons) == 0 && (outputs & bus) == 0 && (buttons & bus) == 0);
}  // namespace queuecaller::v3
