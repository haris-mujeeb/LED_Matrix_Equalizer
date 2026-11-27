#include "Visualizer.h"

#include <math.h>

BarVisualizer::BarVisualizer(const BarVisualizerConfig& cfg) : cfg_(cfg) {}

void BarVisualizer::reset() {
  peaks_.clear();
  hold_.clear();
}

int BarVisualizer::barHeight(float level, int height) {
  if (!(level > 0.0f)) return 0;  // also catches NaN
  if (level > 1.0f) level = 1.0f;
  return static_cast<int>(lroundf(level * height));
}

void BarVisualizer::render(const float* levels, size_t n, FrameBuffer& fb) {
  const int w = fb.width();
  const int h = fb.height();
  fb.clear();
  if (n == 0 || w == 0 || h == 0) return;
  if (peaks_.size() != static_cast<size_t>(w)) {
    peaks_.assign(w, 0.0f);
    hold_.assign(w, 0);
  }

  for (int x = 0; x < w; ++x) {
    // Columns -> bands: take the loudest band that maps onto this column.
    const size_t b0 = static_cast<size_t>(x) * n / w;
    size_t b1 = static_cast<size_t>(x + 1) * n / w;
    if (b1 <= b0) b1 = b0 + 1;
    float level = 0.0f;
    for (size_t b = b0; b < b1 && b < n; ++b)
      if (levels[b] > level) level = levels[b];
    if (level > 1.0f) level = 1.0f;

    const int bar = barHeight(level, h);
    for (int i = 0; i < bar; ++i) {
      const int y = h - 1 - i;
      const int hue = cfg_.hueBottom + (cfg_.hueTop - cfg_.hueBottom) * i / (h > 1 ? h - 1 : 1);
      fb.set(x, y, hsvToRgb(static_cast<uint8_t>(hue), 255, 255));
    }

    if (!cfg_.peakDots) continue;
    float& pk = peaks_[x];
    if (level >= pk) {
      pk = level;
      hold_[x] = cfg_.peakHoldFrames;
    } else if (hold_[x] > 0) {
      --hold_[x];
    } else {
      pk -= cfg_.peakFallPerFrame;
      if (pk < 0.0f) pk = 0.0f;
    }
    const int pkH = barHeight(pk, h);
    if (pkH > 0) fb.set(x, h - pkH, cfg_.peakColor);
  }
}

namespace patterns {

void rainbow(FrameBuffer& fb, uint32_t frame) {
  const int w = fb.width();
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < w; ++x)
      fb.set(x, y, hsvToRgb(static_cast<uint8_t>(frame + (x * 256 / (w ? w : 1)) + y * 4), 255, 255));
}

void panelIdentify(FrameBuffer& fb, uint8_t panelWidth, uint8_t panelHeight) {
  static const Rgb kPanelColors[] = {colors::Red, colors::Green, colors::Blue, Rgb(255, 160, 0),
                                     Rgb(160, 0, 255), Rgb(0, 200, 200)};
  const int panelsX = panelWidth ? fb.width() / panelWidth : 0;
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x) {
      const int p = (y / panelHeight) * panelsX + x / panelWidth;
      fb.set(x, y, kPanelColors[p % 6]);
    }
  fb.set(0, 0, colors::White);
}

void progressBar(FrameBuffer& fb, float progress, const Rgb& color) {
  fb.clear();
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;
  const int filled = static_cast<int>(lroundf(progress * fb.width()));
  const int y0 = fb.height() / 2 - 1;
  for (int x = 0; x < filled; ++x) {
    fb.set(x, y0, color);
    fb.set(x, y0 + 1, color);
  }
}

}  // namespace patterns
