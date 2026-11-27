#pragma once
#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "Graphics.h"

struct BarVisualizerConfig {
  bool peakDots = true;
  uint8_t peakHoldFrames = 12;
  float peakFallPerFrame = 0.03f;  // fraction of display height per frame
  uint8_t hueBottom = 96;          // green
  uint8_t hueTop = 0;              // red
  Rgb peakColor = colors::White;
};

// Classic equaliser: one vertical bar per band, growing from the bottom.
class BarVisualizer {
 public:
  explicit BarVisualizer(const BarVisualizerConfig& cfg = BarVisualizerConfig());

  // levels: n values in 0..1. Bands are spread across the full display width.
  void render(const float* levels, size_t n, FrameBuffer& fb);

  float peak(size_t column) const { return column < peaks_.size() ? peaks_[column] : 0.0f; }
  void reset();

  // Number of lit pixels for a level on a display `height` tall.
  static int barHeight(float level, int height);

 private:
  BarVisualizerConfig cfg_;
  std::vector<float> peaks_;
  std::vector<uint8_t> hold_;
};

namespace patterns {
// Scrolling rainbow; `frame` advances the animation.
void rainbow(FrameBuffer& fb, uint32_t frame);
// Lights each panel in a different colour + marks (0,0) white. For wiring checks.
void panelIdentify(FrameBuffer& fb, uint8_t panelWidth, uint8_t panelHeight);
// Horizontal progress bar, progress 0..1.
void progressBar(FrameBuffer& fb, float progress, const Rgb& color);
}  // namespace patterns
