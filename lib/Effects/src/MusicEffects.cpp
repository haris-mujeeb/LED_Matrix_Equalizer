#include "MusicEffects.h"

#include <math.h>

namespace {
float clamp01(float v) { return v > 1.0f ? 1.0f : (v > 0.0f ? v : 0.0f); }  // NaN -> 0

// Loudest band among those that map onto column x of a w-wide display.
float columnLevel(const float* levels, size_t n, int x, int w) {
  if (n == 0 || w <= 0) return 0.0f;
  const size_t b0 = static_cast<size_t>(x) * n / w;
  size_t b1 = static_cast<size_t>(x + 1) * n / w;
  if (b1 <= b0) b1 = b0 + 1;
  float level = 0.0f;
  for (size_t b = b0; b < b1 && b < n; ++b)
    if (levels[b] > level) level = levels[b];
  return clamp01(level);
}
}  // namespace

// ---- Bars ------------------------------------------------------------------
void BarsEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  bars_.render(ctx.levels, ctx.levels ? ctx.numLevels : 0, fb);
}

// ---- Mirror ----------------------------------------------------------------
static BarVisualizerConfig mirrorConfig() {
  BarVisualizerConfig c;
  c.hueBottom = 140;  // cyan-blue
  c.hueTop = 210;     // magenta
  return c;
}

MirrorEffect::MirrorEffect() : bars_(mirrorConfig()) {}

void MirrorEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const int w = fb.width();
  const size_t n = ctx.levels ? ctx.numLevels : 0;
  mirrored_.assign(w, 0.0f);
  if (n > 0 && w > 1) {
    for (int x = 0; x < w; ++x) {
      const float d = fabsf(2.0f * x - (w - 1)) / (w - 1);  // 0 centre .. 1 edge
      mirrored_[x] = clamp01(ctx.levels[static_cast<size_t>(lroundf(d * (n - 1)))]);
    }
  }
  bars_.render(mirrored_.data(), mirrored_.size(), fb);
}

// ---- Waterfall -------------------------------------------------------------
Rgb WaterfallEffect::levelColor(float level) {
  level = clamp01(level);
  // quiet = dim blue, loud = bright red
  const uint8_t hue = static_cast<uint8_t>(160.0f - level * 160.0f);
  return hsvToRgb(hue, 255, static_cast<uint8_t>(level * 255.0f));
}

void WaterfallEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const int w = fb.width(), h = fb.height();
  if (history_.size() != static_cast<size_t>(w * h)) history_.assign(w * h, colors::Black);
  if (w == 0 || h == 0) return;
  const size_t n = ctx.levels ? ctx.numLevels : 0;

  // Scroll at speed/10 rows per frame; the top row always shows "now".
  if (stepsThisFrame(ctx.frame, ctx.speed, 10) > 0)
    for (int y = h - 1; y > 0; --y)
      for (int x = 0; x < w; ++x) history_[y * w + x] = history_[(y - 1) * w + x];
  for (int x = 0; x < w; ++x) history_[x] = levelColor(columnLevel(ctx.levels, n, x, w));

  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) fb.set(x, y, history_[y * w + x]);
}

// ---- Pulse -----------------------------------------------------------------
void PulseEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  fb.clear();
  const size_t n = ctx.levels ? ctx.numLevels : 0;
  float sum = 0.0f, bass = 0.0f;
  const size_t nBass = n >= 4 ? n / 4 : n;
  for (size_t i = 0; i < n; ++i) {
    const float v = clamp01(ctx.levels[i]);
    sum += v;
    if (i < nBass) bass += v;
  }
  const float target = n ? clamp01(0.5f * sum / n + 0.5f * (nBass ? bass / nBass : 0.0f)) : 0.0f;
  loud_ += (target - loud_) * (target > loud_ ? 0.6f : 0.12f);  // fast attack, slow release

  const float cx = (fb.width() - 1) * 0.5f, cy = (fb.height() - 1) * 0.5f;
  const float maxR = sqrtf(cx * cx + cy * cy) + 1.0f;
  const float radius = loud_ * maxR;
  if (radius < 0.5f) return;
  const uint8_t baseHue = static_cast<uint8_t>(ctx.frame * ctx.speed / 4);
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x) {
      const float dx = x - cx, dy = y - cy;
      const float d = sqrtf(dx * dx + dy * dy);
      if (d > radius) continue;
      const float fade = 1.0f - d / (radius + 1.0f);  // bright centre, soft edge
      fb.set(x, y, hsvToRgb(static_cast<uint8_t>(baseHue + d * 8.0f), 255,
                            static_cast<uint8_t>(255.0f * fade)));
    }
}
