#include "ImageEffect.h"

#include <math.h>

namespace {
uint8_t clamp8(float v) { return v <= 0.0f ? 0 : v >= 255.0f ? 255 : static_cast<uint8_t>(v); }

Rgb add(const Rgb& a, const Rgb& b, float kb) {
  return Rgb(clamp8(a.r + b.r * kb), clamp8(a.g + b.g * kb), clamp8(a.b + b.b * kb));
}
}  // namespace

const uint8_t* ImageEffect::at(int x, int y, int displayW, int displayH) const {
  if (!rgba_) return nullptr;
  const int ix = x - (displayW - w_) / 2;
  const int iy = y - (displayH - h_) / 2;
  if (ix < 0 || iy < 0 || ix >= w_ || iy >= h_) return nullptr;
  return &rgba_[(static_cast<size_t>(iy) * w_ + ix) * 4];
}

float ImageEffect::alphaAt(int x, int y, int displayW, int displayH) const {
  const uint8_t* p = at(x, y, displayW, displayH);
  return p ? p[3] / 255.0f : 0.0f;
}

Rgb ImageEffect::pixelAt(int x, int y, int displayW, int displayH, float gain) const {
  const uint8_t* p = at(x, y, displayW, displayH);
  if (!p) return colors::Black;
  const float k = gain * p[3] / 255.0f;
  return Rgb(clamp8(p[0] * k), clamp8(p[1] * k), clamp8(p[2] * k));
}

void ImageEffect::render(FrameBuffer& fb, const EffectContext& ctx) {
  const int w = fb.width(), h = fb.height();

  switch (overlay_) {
    case Overlay::None:
      for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) fb.set(x, y, pixelAt(x, y, w, h));
      break;

    case Overlay::Wave: {
      // Full strength over the background, dimmer over the image so it stays readable.
      const float t = ctx.frame * ctx.speed * 0.024f;
      const float mid = (h - 1) * 0.5f;
      const float amp = h * 0.4f;
      for (int x = 0; x < w; ++x) {
        const float yc = mid + amp * sinf(x * 0.45f - t);
        const Rgb wave = hsvToRgb(static_cast<uint8_t>(x * 8 + ctx.frame * 2), 255, 255);
        for (int y = 0; y < h; ++y) {
          Rgb c = pixelAt(x, y, w, h);
          const float d = fabsf(y - yc);
          if (d < 1.5f) c = add(c, wave, (1.0f - d / 1.5f) * (1.0f - 0.65f * alphaAt(x, y, w, h)));
          fb.set(x, y, c);
        }
      }
      break;
    }

    case Overlay::Ripple: {
      const float t = ctx.frame * ctx.speed * 0.03f;
      const float cx = (w - 1) * 0.5f, cy = (h - 1) * 0.5f;
      for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
          const float dx = x - cx, dy = y - cy;
          const float m = 0.5f + 0.5f * sinf(sqrtf(dx * dx + dy * dy) * 0.9f - t);  // 0..1
          const Rgb ring = hsvToRgb(160, 220, clamp8(90.0f * m * m));
          fb.set(x, y, add(pixelAt(x, y, w, h, 0.35f + 0.85f * m), ring, 1.0f - alphaAt(x, y, w, h)));
        }
      break;
    }
  }
}
