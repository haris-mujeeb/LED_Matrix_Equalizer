#pragma once
#include <stdint.h>

// Top-level display modes. Each mode (except Off) has a list of effects.
enum class Mode : uint8_t {
  Music = 0,  // microphone-reactive effects
  Animation,  // self-running RGB animations
  Off,
  Count  // keep last
};

// What main() should actually draw this frame. OTA overrides the user's mode.
enum class Activity : uint8_t { Mode, OtaUpdate };

// Everything the user can change: mode, effect per mode, brightness, speed.
// Button, serial and web commands all go through this class, so they always
// agree on the current state. No hardware access (host-testable).
class ModeManager {
 public:
  static constexpr uint8_t kMinSpeed = 1;
  static constexpr uint8_t kMaxSpeed = 10;

  explicit ModeManager(Mode initial = Mode::Music, uint8_t brightness = 40, uint8_t speed = 5);

  // ---- mode ----
  Mode mode() const { return mode_; }
  void set(Mode m);
  void next();  // cycles through all modes, wrapping around

  // ---- effects ----
  // `names` must outlive the manager (string literals or effect objects).
  void setEffects(Mode m, const char* const* names, uint8_t count);
  uint8_t effectCount(Mode m) const;
  uint8_t effect(Mode m) const;  // current effect index of that mode
  const char* effectName(Mode m, uint8_t index) const;  // nullptr if invalid
  uint8_t effectCount() const { return effectCount(mode_); }
  uint8_t effect() const { return effect(mode_); }
  const char* effectName() const;  // current effect, "" if the mode has none

  bool setEffect(uint8_t index);         // in the current mode
  bool setEffect(Mode m, uint8_t index); // switches to mode m as well
  void nextEffect();
  void prevEffect();
  // Case-insensitive name lookup; -1 when not found.
  int findEffect(Mode m, const char* name) const;

  // ---- settings ----
  uint8_t brightness() const { return brightness_; }
  void setBrightness(uint8_t b) { brightness_ = b; }
  uint8_t speed() const { return speed_; }
  void setSpeed(int s);  // clamped to kMinSpeed..kMaxSpeed

  // ---- OTA override ----
  void setOtaActive(bool active) { otaActive_ = active; }
  bool otaActive() const { return otaActive_; }
  Activity activity() const { return otaActive_ ? Activity::OtaUpdate : Activity::Mode; }

  // True once after each mode or effect change (lets main reset effect state).
  bool consumeChanged();

  static const char* name(Mode m);                // "music", "animation", "off"
  static bool parse(const char* s, Mode& out);    // inverse of name(), any case

 private:
  static constexpr uint8_t kModes = static_cast<uint8_t>(Mode::Count);
  static uint8_t idx(Mode m) { return static_cast<uint8_t>(m); }

  Mode mode_;
  const char* const* names_[kModes] = {};
  uint8_t counts_[kModes] = {};
  uint8_t effect_[kModes] = {};
  uint8_t brightness_;
  uint8_t speed_;
  bool otaActive_ = false;
  bool changed_ = true;  // first frame counts as a change
};
