#pragma once
#include <stdint.h>

// Feed it the raw "is pressed" state and the current time; it reports clean
// press events. No hardware access, so it is unit-testable on the host.
class Debouncer {
 public:
  enum class Event : uint8_t { None, ShortPress, LongPress };

  explicit Debouncer(uint32_t debounceMs = 30, uint32_t longPressMs = 1000)
      : debounceMs_(debounceMs), longPressMs_(longPressMs) {}

  Event update(bool rawPressed, uint32_t nowMs);
  bool isPressed() const { return stable_; }

 private:
  uint32_t debounceMs_;
  uint32_t longPressMs_;
  bool stable_ = false;
  bool lastRaw_ = false;
  uint32_t lastChangeMs_ = 0;
  uint32_t pressStartMs_ = 0;
  bool longFired_ = false;
};
