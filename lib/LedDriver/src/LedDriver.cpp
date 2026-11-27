#include "LedDriver.h"

void LedDriver::show(const FrameBuffer& fb) {
  if (!leds_) return;
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x) {
      const int32_t i = layout_.index(x, y);
      if (i < 0) continue;
      const Rgb c = fb.get(x, y);
      leds_[i] = CRGB(c.r, c.g, c.b);
    }
  FastLED.show();
}

void LedDriver::clear() {
  if (!leds_) return;
  fill_solid(leds_, layout_.count(), CRGB::Black);
  FastLED.show();
}

void LedDriver::setRaw(uint16_t index, const Rgb& c) {
  if (leds_ && index < layout_.count()) leds_[index] = CRGB(c.r, c.g, c.b);
}
