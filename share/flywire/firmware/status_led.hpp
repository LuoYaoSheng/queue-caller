#pragma once
#include <stdint.h>
namespace queuecaller {
enum class Status { Connecting, Ready, Error };
// Call with uint32_t(now_ms - state_since_ms), once per non-blocking loop.
inline bool statusLedOn(Status state, uint32_t elapsed_ms) {
  if (state == Status::Ready) return true;
  if (state == Status::Connecting) return elapsed_ms % 1000u < 250u;
  return elapsed_ms % 250u < 125u;
}
inline uint8_t statusLedLevel(Status state, uint32_t elapsed_ms, bool active_low = true) {
  const bool on = statusLedOn(state, elapsed_ms);
  return (on != active_low) ? 1u : 0u;
}
}  // namespace queuecaller
