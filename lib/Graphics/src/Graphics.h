#pragma once
#include <stddef.h>
#include <stdint.h>

#include <vector>

struct Rgb {
  uint8_t r = 0, g = 0, b = 0;
  constexpr Rgb() = default;
  constexpr Rgb(uint8_t r_, uint8_t g_, uint8_t b_) : r(r_), g(g_), b(b_) {}
  bool operator==(const Rgb& o) const { return r == o.r && g == o.g && b == o.b; }
  bool operator!=(const Rgb& o) const { return !(*this == o); }
};

namespace colors {
constexpr Rgb Black{0, 0, 0};
constexpr Rgb White{255, 255, 255};
constexpr Rgb Red{255, 0, 0};
constexpr Rgb Green{0, 255, 0};
constexpr Rgb Blue{0, 0, 255};
}  // namespace colors

// hue 0..255 (0 = red, 85 = green, 170 = blue), sat/val 0..255.
Rgb hsvToRgb(uint8_t hue, uint8_t sat, uint8_t val);

// Logical image of the display. (0,0) = top-left. Knows nothing about wiring.
class FrameBuffer {
 public:
  FrameBuffer(uint16_t width, uint16_t height);

  uint16_t width() const { return width_; }
  uint16_t height() const { return height_; }

  void clear() { fill(colors::Black); }
  void fill(const Rgb& c);
  void set(int x, int y, const Rgb& c);  // silently ignores out-of-range
  Rgb get(int x, int y) const;           // Black when out-of-range
  bool inBounds(int x, int y) const {
    return x >= 0 && y >= 0 && x < width_ && y < height_;
  }

 private:
  uint16_t width_;
  uint16_t height_;
  std::vector<Rgb> pixels_;
};
