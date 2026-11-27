#pragma once
#include <stdint.h>

// User-selectable display modes (cycled with the button).
enum class Mode : uint8_t {
  Equalizer = 0,
  Rainbow,
  PanelTest,
  Off,
  Count  // keep last
};

// What main() should actually draw this frame. OTA overrides the user's mode.
enum class Activity : uint8_t { Mode, OtaUpdate };

class ModeManager {
 public:
  explicit ModeManager(Mode initial = Mode::Equalizer) : mode_(initial) {}

  Mode mode() const { return mode_; }
  void set(Mode m);
  void next();  // cycles through all user modes, wrapping around

  void setOtaActive(bool active) { otaActive_ = active; }
  bool otaActive() const { return otaActive_; }
  Activity activity() const { return otaActive_ ? Activity::OtaUpdate : Activity::Mode; }

  // True once after each mode change (lets main reset per-mode state).
  bool consumeChanged();

  static const char* name(Mode m);

 private:
  Mode mode_;
  bool otaActive_ = false;
  bool changed_ = true;  // first frame counts as a change
};
