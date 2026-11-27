#include "Graphics.h"

Rgb hsvToRgb(uint8_t hue, uint8_t sat, uint8_t val) {
  if (sat == 0) return Rgb(val, val, val);
  const uint8_t region = hue / 43;
  const uint8_t remainder = (hue - region * 43) * 6;
  const uint8_t p = (val * (255 - sat)) >> 8;
  const uint8_t q = (val * (255 - ((sat * remainder) >> 8))) >> 8;
  const uint8_t t = (val * (255 - ((sat * (255 - remainder)) >> 8))) >> 8;
  switch (region) {
    case 0: return Rgb(val, t, p);
    case 1: return Rgb(q, val, p);
    case 2: return Rgb(p, val, t);
    case 3: return Rgb(p, q, val);
    case 4: return Rgb(t, p, val);
    default: return Rgb(val, p, q);
  }
}

FrameBuffer::FrameBuffer(uint16_t width, uint16_t height)
    : width_(width), height_(height), pixels_(static_cast<size_t>(width) * height) {}

void FrameBuffer::fill(const Rgb& c) {
  for (auto& p : pixels_) p = c;
}

void FrameBuffer::set(int x, int y, const Rgb& c) {
  if (inBounds(x, y)) pixels_[static_cast<size_t>(y) * width_ + x] = c;
}

Rgb FrameBuffer::get(int x, int y) const {
  return inBounds(x, y) ? pixels_[static_cast<size_t>(y) * width_ + x] : colors::Black;
}
