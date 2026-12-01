// On-device image test: shows include/image_data.h with the same ImageEffect
// animations the firmware uses (image, image-wave, image-ripple).
//
//   pio test -e esp32c3 -f embedded/test_image_wave                    # resource/square-crop.jpg
//   LEDEQ_IMAGE=path/to/any.png pio test -e esp32c3 -f embedded/test_image_wave
//
// image_data.h is regenerated before every build by tools/pio_image_hook.py.
// Watch the panels while it runs:
//   1. The image alone (check orientation and colours)
//   2. A rainbow sine wave sweeping across, over the image
//   3. A ripple spreading out from the centre that pulses the image brightness
#include <Arduino.h>
#include <unity.h>

#include "Graphics.h"
#include "ImageEffect.h"
#include "LedDriver.h"
#include "MatrixLayout.h"
#include "config.h"
#include "image_data.h"

static_assert(image_data::WIDTH == cfg::PANEL_WIDTH * cfg::PANELS_X &&
                  image_data::HEIGHT == cfg::PANEL_HEIGHT * cfg::PANELS_Y,
              "image_data.h does not match the matrix size in config.h - rebuild to regenerate it");

static MatrixLayoutConfig layoutCfg() {
  MatrixLayoutConfig c;
  c.panelWidth = cfg::PANEL_WIDTH;
  c.panelHeight = cfg::PANEL_HEIGHT;
  c.panelsX = cfg::PANELS_X;
  c.panelsY = cfg::PANELS_Y;
  c.serpentineInPanel = cfg::PANEL_SERPENTINE;
  c.serpentinePanels = cfg::PANEL_CHAIN_SERPENTINE;
  c.flipX = cfg::FLIP_X;
  c.flipY = cfg::FLIP_Y;
  c.panelFlipX = cfg::PANEL_FLIP_X;
  c.panelFlipY = cfg::PANEL_FLIP_Y;
  return c;
}

static MatrixLayout layout(layoutCfg());
static LedDriver leds(layout);
static FrameBuffer fb(layout.width(), layout.height());

static ImageEffect fxImage("image", ImageEffect::Overlay::None, image_data::RGBA, image_data::WIDTH,
                           image_data::HEIGHT);
static ImageEffect fxWave("image-wave", ImageEffect::Overlay::Wave, image_data::RGBA, image_data::WIDTH,
                          image_data::HEIGHT);
static ImageEffect fxRipple("image-ripple", ImageEffect::Overlay::Ripple, image_data::RGBA, image_data::WIDTH,
                            image_data::HEIGHT);

// ---- helpers ----------------------------------------------------------------
static char asciiPixel(const Rgb& c) {
  const uint8_t hi = c.r > c.g ? (c.r > c.b ? c.r : c.b) : (c.g > c.b ? c.g : c.b);
  const uint8_t lo = c.r < c.g ? (c.r < c.b ? c.r : c.b) : (c.g < c.b ? c.g : c.b);
  if (hi < 8) return '.';
  char ch;
  if (hi - lo < hi / 3) {
    ch = 'W';
  } else {
    const bool r = c.r > hi / 2, g = c.g > hi / 2, b = c.b > hi / 2;
    ch = r && g ? 'Y' : g && b ? 'C' : r && b ? 'M' : r ? 'R' : g ? 'G' : 'B';
  }
  return hi < 96 ? static_cast<char>(ch - 'A' + 'a') : ch;
}

// Renders `fx` at the firmware's frame rate for `ms` milliseconds.
static void play(Effect& fx, uint32_t ms) {
  fx.reset();
  const uint32_t frames = ms / cfg::ANIMATION_FRAME_MS;
  const uint32_t start = millis();
  for (uint32_t f = 0; f < frames; ++f) {
    EffectContext ctx;
    ctx.frame = f;
    ctx.speed = cfg::DEFAULT_SPEED;
    fx.render(fb, ctx);
    leds.show(fb);
    const int32_t wait = static_cast<int32_t>(start + (f + 1) * cfg::ANIMATION_FRAME_MS - millis());
    if (wait > 0) delay(wait);
  }
}

// ---- tests ------------------------------------------------------------------
void setUp() {}
void tearDown() {}

void test_begin() {
  TEST_ASSERT_TRUE(leds.begin<cfg::PIN_LED_DATA>(cfg::LED_BRIGHTNESS, cfg::LED_MAX_MILLIAMPS));
  TEST_ASSERT_EQUAL(image_data::WIDTH, fb.width());
  TEST_ASSERT_EQUAL(image_data::HEIGHT, fb.height());
}

void test_image_has_content() {
  const int w = fb.width(), h = fb.height();
  uint32_t opaque = 0;
  for (int y = 0; y < h; ++y)
    for (int x = 0; x < w; ++x)
      if (fxImage.alphaAt(x, y, w, h) > 0.5f) ++opaque;
  Serial.printf("Image \"%s\": %ux%u, %u opaque pixels\n", image_data::SOURCE, image_data::WIDTH,
                image_data::HEIGHT, static_cast<unsigned>(opaque));
  // What the panels should show, so a wiring/layout problem can be told apart
  // from a conversion problem. Letter = dominant colour, '.' = transparent.
  Serial.println("Expected picture (R/G/B/Y/C/M = colour, W = white/grey, lowercase = dim):");
  for (int y = 0; y < h; ++y) {
    char line[image_data::WIDTH + 1];
    for (int x = 0; x < w; ++x) line[x] = asciiPixel(fxImage.pixelAt(x, y, w, h));
    line[w] = '\0';
    Serial.printf("  |%s|\n", line);
  }
  TEST_ASSERT_GREATER_THAN_MESSAGE(0, opaque, "image is fully transparent - check --key/--tolerance");
}

void test_image_static() {
  Serial.println("Expect: the image alone, upright, background dark");
  play(fxImage, 3000);
  TEST_PASS();
}

void test_sine_wave_overlay() {
  Serial.println("Expect: rainbow sine wave sweeping across, on top of the image");
  play(fxWave, 10000);
  TEST_PASS();
}

void test_ripple_overlay() {
  Serial.println("Expect: ripples spreading from the centre, pulsing the image");
  play(fxRipple, 8000);
  leds.clear();
  TEST_PASS();
}

void setup() {
  delay(2000);  // give the USB serial monitor time to attach
  UNITY_BEGIN();
  RUN_TEST(test_begin);
  RUN_TEST(test_image_has_content);
  RUN_TEST(test_image_static);
  RUN_TEST(test_sine_wave_overlay);
  RUN_TEST(test_ripple_overlay);
  UNITY_END();
}

void loop() {}
