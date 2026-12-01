#pragma once
#include <vector>

#include "Effect.h"
#include "Visualizer.h"

// Microphone-reactive effects (Mode::Music). They read ctx.levels (band
// levels 0..1, low -> high frequency) and stay black when everything is 0.

// Classic equaliser bars with falling peak dots.
class BarsEffect : public Effect {
 public:
  const char* name() const override { return "bars"; }
  void reset() override { bars_.reset(); }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

 private:
  BarVisualizer bars_;
};

// Bars mirrored around the centre: bass in the middle, treble at both edges.
class MirrorEffect : public Effect {
 public:
  MirrorEffect();
  const char* name() const override { return "mirror"; }
  void reset() override { bars_.reset(); }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

 private:
  BarVisualizer bars_;
  std::vector<float> mirrored_;
};

// Spectrogram: newest spectrum on the top row, history scrolls down.
class WaterfallEffect : public Effect {
 public:
  const char* name() const override { return "waterfall"; }
  void reset() override { history_.clear(); }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;
  static Rgb levelColor(float level);

 private:
  std::vector<Rgb> history_;
};

// Rings spreading from the centre; size follows loudness, colour drifts.
class PulseEffect : public Effect {
 public:
  const char* name() const override { return "pulse"; }
  void reset() override { loud_ = 0.0f; }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

 private:
  float loud_ = 0.0f;  // smoothed loudness 0..1
};
