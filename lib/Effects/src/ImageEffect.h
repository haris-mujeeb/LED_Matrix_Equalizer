#pragma once
#include "Effect.h"

// Shows a still RGBA image centred on the display, optionally with an animated
// overlay. The image is any r,g,b,a byte array (row-major, (0,0) = top-left,
// alpha 0 = transparent), e.g. include/image_data.h made by
// tools/image_to_header.py. The effect only keeps a pointer to it.
class ImageEffect : public Effect {
 public:
  enum class Overlay : uint8_t {
    None,    // the image alone
    Wave,    // rainbow sine wave sweeping across the image
    Ripple,  // rings from the centre that pulse the image brightness
  };

  ImageEffect(const char* name, Overlay overlay, const uint8_t* rgba, uint16_t width, uint16_t height)
      : name_(name), overlay_(overlay), rgba_(rgba), w_(width), h_(height) {}

  const char* name() const override { return name_; }
  void render(FrameBuffer& fb, const EffectContext& ctx) override;

  // Image sampled at display coordinates (image centred on a w x h display).
  // Outside the image: alpha 0 / black.
  float alphaAt(int x, int y, int displayW, int displayH) const;
  Rgb pixelAt(int x, int y, int displayW, int displayH, float gain = 1.0f) const;

 private:
  const uint8_t* at(int x, int y, int displayW, int displayH) const;

  const char* name_;
  Overlay overlay_;
  const uint8_t* rgba_;
  uint16_t w_, h_;
};
