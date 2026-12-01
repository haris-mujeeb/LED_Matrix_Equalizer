#include "StatusLed.h"

void StatusLed::setState(StatusState s, uint32_t nowMs, uint8_t errorCode) {
  if (s != StatusState::Error) errorCode = 0;
  if (s == state_ && errorCode == errorCode_) return;
  state_ = s;
  errorCode_ = errorCode;
  startMs_ = nowMs;
}

bool StatusLed::isOn(uint32_t nowMs) const {
  const uint32_t t = nowMs - startMs_;  // unsigned: survives millis() wrap
  switch (state_) {
    case StatusState::Booting:
      return true;
    case StatusState::Ok:
      return (t % kHeartbeatPeriodMs) < kHeartbeatOnMs;
    case StatusState::Offline:
      return (t % (2 * kOfflineHalfMs)) < kOfflineHalfMs;
    case StatusState::Ota:
      return (t % (2 * kOtaHalfMs)) < kOtaHalfMs;
    case StatusState::Error: {
      const uint32_t n = errorCode_ == 0 ? 1 : errorCode_;
      const uint32_t blinks = n * 2 * kErrorBlinkMs;
      const uint32_t p = t % (blinks + kErrorPauseMs);
      return p < blinks && (p % (2 * kErrorBlinkMs)) < kErrorBlinkMs;
    }
  }
  return false;
}
