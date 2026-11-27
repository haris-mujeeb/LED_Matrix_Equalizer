// On-device LED test. Watch the panels while it runs:
//   1. Each physical panel lights in turn (chain order check)
//   2. Panel-identify pattern: red|green|blue|orange, white dot top-left
//   3. A pixel walks along row 0 left->right (layout/orientation check)
//   4. Rainbow for a few seconds
#include <Arduino.h>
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
  Serial.println("Expect left->right: red, green, blue, orange; white dot top-left");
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
  RUN_TEST(test_rainbow);
  UNITY_END();
}

void loop() {}
