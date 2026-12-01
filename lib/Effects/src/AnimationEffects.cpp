#include "AnimationEffects.h"

#include <math.h>

#include "Visualizer.h"

// ---- Rainbow ---------------------------------------------------------------
void RainbowEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  patterns::rainbow(fb, ctx.frame * ctx.speed / 2);
}

// ---- Plasma ----------------------------------------------------------------
void PlasmaEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const float t = ctx.frame * ctx.speed * 0.004f;
  const float cx = (fb.width() - 1) * 0.5f;
  const float cy = (fb.height() - 1) * 0.5f;
  for (int y = 0; y < fb.height(); ++y) {
    for (int x = 0; x < fb.width(); ++x) {
      const float dx = x - cx, dy = y - cy;
      const float v = sinf(x * 0.35f + t) + sinf(y * 0.5f - t * 1.3f) +
                      sinf((x + y) * 0.25f + t * 0.7f) + sinf(sqrtf(dx * dx + dy * dy) * 0.5f - t);
      // v is in -4..4 -> hue 0..255, plus a slow drift through the palette.
      const uint8_t hue = static_cast<uint8_t>(static_cast<int>((v + 4.0f) * 32.0f + t * 20.0f));
      fb.set(x, y, hsvToRgb(hue, 255, 255));
    }
  }
}

// ---- Fire ------------------------------------------------------------------
void FireEffect::reset() { heat_.clear(); }

Rgb FireEffect::heatColor(uint8_t heat) {
  // black -> red -> yellow -> white
  const uint8_t t = static_cast<uint8_t>((heat * 191) / 255);
  const uint8_t ramp = static_cast<uint8_t>((t & 0x3F) << 2);
  if (t & 0x80) return Rgb(255, 255, ramp);
  if (t & 0x40) return Rgb(255, ramp, 0);
  return Rgb(ramp, 0, 0);
}

void FireEffect::step(int w, int h) {
  const uint32_t cooling = 2 + 320 / (h > 0 ? h : 1);  // shorter display -> cool less
  for (int x = 0; x < w; ++x) {
    // 1. cool every cell a little
    for (int y = 0; y < h; ++y) {
      uint8_t& c = heat_[y * w + x];
      const uint32_t cool = rng_.below(cooling);
      c = c > cool ? static_cast<uint8_t>(c - cool) : 0;
    }
    // 2. heat drifts up (row 0 is the top)
    for (int y = 0; y < h - 1; ++y) {
      const int below1 = (y + 1) * w + x;
      const int below2 = (y + 2 < h ? y + 2 : h - 1) * w + x;
      heat_[y * w + x] = static_cast<uint8_t>((heat_[below1] * 2 + heat_[below2]) / 3);
    }
    // 3. random sparks at the bottom
    if (rng_.below(255) < 120) {
      uint8_t& c = heat_[(h - 1) * w + x];
      const uint32_t v = c + 160 + rng_.below(96);
      c = static_cast<uint8_t>(v > 255 ? 255 : v);
    }
  }
}

void FireEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const int w = fb.width(), h = fb.height();
  if (heat_.size() != static_cast<size_t>(w * h)) heat_.assign(w * h, 0);
  for (uint32_t s = stepsThisFrame(ctx.frame, ctx.speed); s > 0; --s) step(w, h);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) fb.set(x, y, heatColor(heat_[y * w + x]));
}

// ---- Twinkle ---------------------------------------------------------------
void TwinkleEffect::reset() {
  value_.clear();
  hue_.clear();
}

void TwinkleEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const size_t n = static_cast<size_t>(fb.width()) * fb.height();
  if (value_.size() != n) {
    value_.assign(n, 0);
    hue_.assign(n, 0);
  }
  if (n == 0) return;
  for (uint32_t s = stepsThisFrame(ctx.frame, ctx.speed, 10); s > 0; --s) {
    for (auto& v : value_) v = static_cast<uint8_t>((v * 235) >> 8);  // fade
    for (size_t k = 0; k < 1 + n / 64; ++k) {                         // new stars
      const size_t i = rng_.below(static_cast<uint32_t>(n));
      value_[i] = 255;
      hue_[i] = static_cast<uint8_t>(rng_.next());
    }
  }
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x) {
      const size_t i = static_cast<size_t>(y) * fb.width() + x;
      fb.set(x, y, hsvToRgb(hue_[i], 200, value_[i]));
    }
}

// ---- Rain ------------------------------------------------------------------
void RainEffect::reset() {
  trail_.clear();
  head_.clear();
}

void RainEffect::step(int w, int h) {
  for (auto& v : trail_) v = static_cast<uint8_t>((v * 170) >> 8);
  for (int x = 0; x < w; ++x) {
    int16_t& hd = head_[x];
    if (hd < 0) {
      if (rng_.below(10) == 0) hd = 0;  // new drop at the top
    } else if (++hd >= h) {
      hd = -1;  // fell off the bottom
    }
    if (hd >= 0) trail_[hd * w + x] = 255;
  }
}

void RainEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const int w = fb.width(), h = fb.height();
  if (trail_.size() != static_cast<size_t>(w * h)) {
    trail_.assign(w * h, 0);
    head_.assign(w, -1);
  }
  for (uint32_t s = stepsThisFrame(ctx.frame, ctx.speed, 10); s > 0; --s) step(w, h);
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x) {
      const uint8_t v = trail_[y * w + x];
      fb.set(x, y, head_[x] == y ? Rgb(170, 255, 170) : Rgb(0, v, v / 6));
    }
}

// ---- Panel test ------------------------------------------------------------
void PanelTestEffect::render(FrameBuffer& fb, const EffectContext&) {
  patterns::panelIdentify(fb, pw_, ph_);
}
