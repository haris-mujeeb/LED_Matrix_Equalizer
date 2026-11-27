#pragma once
#include <FastLED.h>

#include "Graphics.h"
#include "MatrixLayout.h"

// The only module that talks to FastLED. Everything else draws into a
// FrameBuffer; show() maps it through the MatrixLayout onto the LED chain.
class LedDriver {
 public:
  explicit LedDriver(const MatrixLayout& layout) : layout_(layout) {}
  ~LedDriver() { delete[] leds_; }

  // FastLED needs the data pin at compile time, hence the template.
  template <uint8_t DATA_PIN>
  bool begin(uint8_t brightness, uint32_t maxMilliamps) {
    if (leds_) return true;
    leds_ = new (std::nothrow) CRGB[layout_.count()];
    if (!leds_) return false;
    FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds_, layout_.count());
    FastLED.setMaxPowerInVoltsAndMilliamps(5, maxMilliamps);
    FastLED.setBrightness(brightness);
    FastLED.clear(true);
    return true;
  }

  void setBrightness(uint8_t b) { FastLED.setBrightness(b); }
  uint8_t brightness() const { return FastLED.getBrightness(); }

  void show(const FrameBuffer& fb);
  void clear();  // blank all LEDs immediately

  // Raw access, for wiring tests that need to light a physical LED index.
  void setRaw(uint16_t index, const Rgb& c);
  void showRaw() { FastLED.show(); }

  const MatrixLayout& layout() const { return layout_; }

 private:
  const MatrixLayout& layout_;
  CRGB* leds_ = nullptr;
};
