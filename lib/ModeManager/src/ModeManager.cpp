#include "ModeManager.h"

#include <ctype.h>

namespace {
bool equalsIgnoreCase(const char* a, const char* b) {
  if (!a || !b) return false;
  for (; *a && *b; ++a, ++b)
    if (tolower(static_cast<unsigned char>(*a)) != tolower(static_cast<unsigned char>(*b)))
      return false;
  return *a == *b;
}
}  // namespace

ModeManager::ModeManager(Mode initial, uint8_t brightness, uint8_t speed)
    : mode_(initial < Mode::Count ? initial : Mode::Music), brightness_(brightness), speed_(kMinSpeed) {
  setSpeed(speed);
}

void ModeManager::set(Mode m) {
  if (m >= Mode::Count) return;
  if (m != mode_) changed_ = true;
  mode_ = m;
}

void ModeManager::next() { set(static_cast<Mode>((idx(mode_) + 1) % kModes)); }

void ModeManager::setEffects(Mode m, const char* const* names, uint8_t count) {
  if (m >= Mode::Count) return;
  names_[idx(m)] = names;
  counts_[idx(m)] = names ? count : 0;
  if (effect_[idx(m)] >= counts_[idx(m)]) effect_[idx(m)] = 0;
  if (m == mode_) changed_ = true;
}

uint8_t ModeManager::effectCount(Mode m) const { return m < Mode::Count ? counts_[idx(m)] : 0; }

uint8_t ModeManager::effect(Mode m) const { return m < Mode::Count ? effect_[idx(m)] : 0; }

const char* ModeManager::effectName(Mode m, uint8_t index) const {
  if (m >= Mode::Count || index >= counts_[idx(m)]) return nullptr;
  return names_[idx(m)][index];
}

const char* ModeManager::effectName() const {
  const char* n = effectName(mode_, effect());
  return n ? n : "";
}

bool ModeManager::setEffect(Mode m, uint8_t index) {
  if (m >= Mode::Count || index >= counts_[idx(m)]) return false;
  set(m);
  if (effect_[idx(m)] != index) changed_ = true;
  effect_[idx(m)] = index;
  return true;
}

bool ModeManager::setEffect(uint8_t index) { return setEffect(mode_, index); }

void ModeManager::nextEffect() {
  const uint8_t n = effectCount();
  if (n > 1) setEffect(static_cast<uint8_t>((effect() + 1) % n));
}

void ModeManager::prevEffect() {
  const uint8_t n = effectCount();
  if (n > 1) setEffect(static_cast<uint8_t>((effect() + n - 1) % n));
}

int ModeManager::findEffect(Mode m, const char* name) const {
  for (uint8_t i = 0; i < effectCount(m); ++i)
    if (equalsIgnoreCase(names_[idx(m)][i], name)) return i;
  return -1;
}

void ModeManager::setSpeed(int s) {
  if (s < kMinSpeed) s = kMinSpeed;
  if (s > kMaxSpeed) s = kMaxSpeed;
  speed_ = static_cast<uint8_t>(s);
}

bool ModeManager::consumeChanged() {
  const bool c = changed_;
  changed_ = false;
  return c;
}

const char* ModeManager::name(Mode m) {
  switch (m) {
    case Mode::Music: return "music";
    case Mode::Animation: return "animation";
    case Mode::Off: return "off";
    default: return "?";
  }
}

bool ModeManager::parse(const char* s, Mode& out) {
  for (uint8_t i = 0; i < kModes; ++i) {
    const Mode m = static_cast<Mode>(i);
    if (equalsIgnoreCase(s, name(m))) {
      out = m;
      return true;
    }
  }
  return false;
}
