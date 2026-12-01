#pragma once
#include <stdint.h>

// Health states shown on the board's single on-board LED, highest priority
// last. main() decides the state; this class only turns it into a blink
// pattern. No hardware access, so it is unit-testable on the host.
//
//   Booting  : solid on               (setup() still running)
//   Ok       : 50 ms blip every 2 s   (running, Wi-Fi connected)
//   Offline  : 1 s on / 1 s off       (running, no Wi-Fi; display still works)
//   Ota      : 100 ms on / 100 ms off (firmware update in progress)
//   Error    : N short blinks, pause  (N = error code, e.g. 2 = mic failed)
enum class StatusState : uint8_t { Booting, Ok, Offline, Ota, Error };

class StatusLed {
 public:
  static constexpr uint32_t kHeartbeatOnMs = 50;
  static constexpr uint32_t kHeartbeatPeriodMs = 2000;
  static constexpr uint32_t kOfflineHalfMs = 1000;
  static constexpr uint32_t kOtaHalfMs = 100;
  static constexpr uint32_t kErrorBlinkMs = 200;    // on and off time per blink
  static constexpr uint32_t kErrorPauseMs = 1500;   // gap after N blinks

  // The pattern restarts from its beginning only when the state (or error
  // code) actually changes, so calling this every loop is fine.
  void setState(StatusState s, uint32_t nowMs, uint8_t errorCode = 0);

  StatusState state() const { return state_; }
  uint8_t errorCode() const { return errorCode_; }

  // Whether the LED should be lit at nowMs (logical on, not pin level).
  bool isOn(uint32_t nowMs) const;

 private:
  StatusState state_ = StatusState::Booting;
  uint8_t errorCode_ = 0;
  uint32_t startMs_ = 0;
};
