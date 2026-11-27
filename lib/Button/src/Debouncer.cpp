#include "Debouncer.h"

Debouncer::Event Debouncer::update(bool rawPressed, uint32_t nowMs) {
  if (rawPressed != lastRaw_) {
    lastRaw_ = rawPressed;
    lastChangeMs_ = nowMs;
  }

  if (rawPressed != stable_ && (nowMs - lastChangeMs_) >= debounceMs_) {
    stable_ = rawPressed;
    if (stable_) {
      pressStartMs_ = nowMs;
      longFired_ = false;
    } else if (!longFired_) {
      return Event::ShortPress;
    }
  }

  if (stable_ && !longFired_ && (nowMs - pressStartMs_) >= longPressMs_) {
    longFired_ = true;
    return Event::LongPress;
  }
  return Event::None;
}
