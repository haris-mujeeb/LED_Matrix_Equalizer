// On-device LED test. Watch the panels while it runs:
//   1. Each physical panel lights in turn (chain order check)
//   2. Panel-identify pattern: panels 1..4 = red, green, blue, orange; white dot top-left
//   3. A pixel walks along row 0 left->right (layout/orientation check)
//   4. Circles propagating from the centre, from (0,0), and from each panel's
//      own corner (any wiring/layout error shows up as a torn ring)
//   5. Rainbow for a few seconds
#include <Arduino.h>
#include <math.h>
#include <unity.h>

#include "Graphics.h"
#include "LedDriver.h"
#include "MatrixLayout.h"
#include "Visualizer.h"
#include "config.h"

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

void setUp() {}
void tearDown() {}

void test_begin() {
  TEST_ASSERT_TRUE(leds.begin<cfg::PIN_LED_DATA>(cfg::LED_BRIGHTNESS, cfg::LED_MAX_MILLIAMPS));
  TEST_ASSERT_EQUAL(cfg::PANEL_WIDTH * cfg::PANELS_X, layout.width());
}

void test_physical_chain_order() {
  const uint16_t perPanel = cfg::PANEL_WIDTH * cfg::PANEL_HEIGHT;
  for (uint16_t p = 0; p < cfg::PANELS_X * cfg::PANELS_Y; ++p) {
    leds.clear();
    for (uint16_t i = 0; i < perPanel; ++i) leds.setRaw(p * perPanel + i, Rgb(0, 0, 80));
    leds.showRaw();
    Serial.printf("Physical panel %u lit (index %u..%u)\n", p, p * perPanel, (p + 1) * perPanel - 1);
    delay(1000);
  }
  leds.clear();
  TEST_PASS();
}

void test_panel_identify() {
  patterns::panelIdentify(fb, cfg::PANEL_WIDTH, cfg::PANEL_HEIGHT);
  leds.show(fb);
  Serial.println("Expect panels in chain order 1..4: red, green, blue, orange");
  Serial.println("  (2x2: red=top-left, green=top-right, blue=bottom-left, orange=bottom-right)");
  Serial.println("  white dot = top-left LED of the whole display");
  delay(4000);
  TEST_PASS();
}

void test_walk_row0() {
  for (int x = 0; x < fb.width(); ++x) {
    fb.clear();
    fb.set(x, 0, colors::White);
    fb.set(x, fb.height() - 1, colors::Red);
    leds.show(fb);
    delay(60);
  }
  TEST_PASS();
}

// ---- Propagating circles ----------------------------------------------------
// Draws anti-aliased rings of growing radius around (cx, cy). A round ring is
// easy to judge by eye, so any mapping error shows up as a visible tear.
static void drawRings(float cx, float cy, float radius, float spacing, uint32_t frame) {
  fb.clear();
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x) {
      const float d = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy));
      // distance to the nearest ring (rings sit at radius, radius - spacing, ...)
      const float behind = radius - d;
      if (behind < -1.0f) continue;  // not reached yet
      const float ring = fmodf(behind + 1.0f, spacing) - 1.0f;
      const float glow = 1.0f - fabsf(ring);
      if (glow <= 0.0f) continue;
      const uint8_t hue = static_cast<uint8_t>(static_cast<int>(behind / spacing) * 40 + frame);
      fb.set(x, y, hsvToRgb(hue, 255, static_cast<uint8_t>(255 * glow)));
    }
  if (fb.inBounds(static_cast<int>(cx), static_cast<int>(cy)))
    fb.set(static_cast<int>(cx), static_cast<int>(cy), colors::White);
}

static void runRings(float cx, float cy, uint32_t frames) {
  const float maxR = sqrtf(fb.width() * fb.width() + fb.height() * fb.height()) + 8.0f;
  for (uint32_t f = 0; f < frames; ++f) {
    drawRings(cx, cy, fmodf(f * 0.25f, maxR), 6.0f, f);
    leds.show(fb);
    delay(20);
  }
}

// Rings grow from the centre of the whole display (the seam between the middle
// panels on a 4x1 chain). Expect perfectly round, smooth rings spreading
// symmetrically left and right.
//   - rows in a panel look torn / zig-zag  -> PANEL_SERPENTINE is wrong
//   - a ring breaks or jumps at a panel seam -> panel chain order/orientation
//   - one panel shows the ring mirrored/upside down -> that panel is rotated
void test_circle_from_center() {
  Serial.println("Expect: round rings growing from the display centre, no tears at panel seams");
  runRings((fb.width() - 1) * 0.5f, (fb.height() - 1) * 0.5f, 400);
  TEST_PASS();
}

// Rings grow from logical (0,0). Expect them to start at the TOP-LEFT LED of the
// leftmost panel and sweep right through the panels in order.
//   - starts in another corner -> set FLIP_X and/or FLIP_Y
//   - panels light out of order -> physical chain order differs from the layout
void test_circle_from_origin() {
  Serial.println("Expect: rings start at the TOP-LEFT corner (white dot) and sweep right");
  runRings(0.0f, 0.0f, 400);
  // One ring per panel, each from that panel's own top-left corner: every panel
  // should look identical. A panel that differs is mounted rotated or flipped.
  Serial.println("Expect: every panel shows the same quarter-rings from its own top-left");
  for (uint32_t f = 0; f < 300; ++f) {
    fb.clear();
    const float r = fmodf(f * 0.12f, cfg::PANEL_WIDTH * 1.5f);
    for (int y = 0; y < fb.height(); ++y)
      for (int x = 0; x < fb.width(); ++x) {
        const int lx = x % cfg::PANEL_WIDTH, ly = y % cfg::PANEL_HEIGHT;
        const float glow = 1.0f - fabsf(sqrtf(lx * lx + ly * ly) - r);
        if (glow > 0.0f) fb.set(x, y, hsvToRgb(static_cast<uint8_t>(f), 255, static_cast<uint8_t>(255 * glow)));
        if (lx == 0 && ly == 0) fb.set(x, y, colors::White);
      }
    leds.show(fb);
    delay(20);
  }
  leds.clear();
  TEST_PASS();
}

void test_rainbow() {
  for (uint32_t f = 0; f < 200; ++f) {
    patterns::rainbow(fb, f);
    leds.show(fb);
    delay(15);
  }
  leds.clear();
  TEST_PASS();
}

void setup() {
  delay(2000);  // give the USB serial monitor time to attach
  UNITY_BEGIN();
  RUN_TEST(test_begin);
  RUN_TEST(test_physical_chain_order);
  RUN_TEST(test_panel_identify);
  RUN_TEST(test_walk_row0);
  RUN_TEST(test_circle_from_center);
  RUN_TEST(test_circle_from_origin);
  RUN_TEST(test_rainbow);
  UNITY_END();
}

void loop() {}
