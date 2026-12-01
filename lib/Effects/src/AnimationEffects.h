#pragma once
#include <vector>

#include "Effect.h"

// Self-running animations (Mode::Animation). They ignore ctx.levels.

class RainbowEffect : public Effect {
 public:
  const char* name() const override { return "rainbow"; }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;
};

// Overlapping sine waves -> smooth flowing colours.
class PlasmaEffect : public Effect {
 public:
  const char* name() const override { return "plasma"; }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;
};

// Heat simulation rising from the bottom row.
class FireEffect : public Effect {
 public:
  const char* name() const override { return "fire"; }
  void reset() override;
  void render(FrameBuffer& fb, const EffectContext& ctx) override;
  static Rgb heatColor(uint8_t heat);

 private:
  void step(int w, int h);
  std::vector<uint8_t> heat_;
  Rng rng_{0xF1E1u};
};

// Random pixels flash in random colours and fade out.
class TwinkleEffect : public Effect {
 public:
  const char* name() const override { return "twinkle"; }
  void reset() override;
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

 private:
  std::vector<uint8_t> value_, hue_;
  Rng rng_{0x7A1Eu};
};

// Green "digital rain" drops falling down the columns.
class RainEffect : public Effect {
 public:
  const char* name() const override { return "rain"; }
  void reset() override;
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

 private:
  void step(int w, int h);
  std::vector<uint8_t> trail_;
  std::vector<int16_t> head_;  // row of each column's drop, -1 = none
  Rng rng_{0x5EEDu};
};

// Static wiring check: one colour per panel + white dot top-left.
class PanelTestEffect : public Effect {
 public:
  PanelTestEffect(uint8_t panelWidth, uint8_t panelHeight) : pw_(panelWidth), ph_(panelHeight) {}
  const char* name() const override { return "panel-test"; }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

 private:
  uint8_t pw_, ph_;
};
