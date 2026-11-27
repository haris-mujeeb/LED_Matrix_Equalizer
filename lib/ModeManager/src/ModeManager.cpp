#include "ModeManager.h"

void ModeManager::set(Mode m) {
  if (m >= Mode::Count) return;
  if (m != mode_) changed_ = true;
  mode_ = m;
}

void ModeManager::next() {
  const uint8_t n = static_cast<uint8_t>(Mode::Count);
  set(static_cast<Mode>((static_cast<uint8_t>(mode_) + 1) % n));
}

bool ModeManager::consumeChanged() {
  const bool c = changed_;
  changed_ = false;
  return c;
}

const char* ModeManager::name(Mode m) {
  switch (m) {
    case Mode::Equalizer: return "Equalizer";
    case Mode::Rainbow: return "Rainbow";
    case Mode::PanelTest: return "PanelTest";
    case Mode::Off: return "Off";
    default: return "?";
  }
}
