#include <unity.h>

#include <vector>

#include "Visualizer.h"

void setUp() {}
void tearDown() {}

static int litInColumn(const FrameBuffer& fb, int x) {
  int n = 0;
  for (int y = 0; y < fb.height(); ++y)
    if (fb.get(x, y) != colors::Black) ++n;
  return n;
}

void test_bar_height_rounding_and_clamp() {
  TEST_ASSERT_EQUAL(0, BarVisualizer::barHeight(0.0f, 8));
  TEST_ASSERT_EQUAL(0, BarVisualizer::barHeight(-1.0f, 8));
  TEST_ASSERT_EQUAL(4, BarVisualizer::barHeight(0.5f, 8));
  TEST_ASSERT_EQUAL(8, BarVisualizer::barHeight(1.0f, 8));
  TEST_ASSERT_EQUAL(8, BarVisualizer::barHeight(3.0f, 8));
}

void test_bars_grow_from_bottom() {
  BarVisualizerConfig c;
  c.peakDots = false;
  BarVisualizer v(c);
  FrameBuffer fb(32, 8);
  std::vector<float> levels(32, 0.0f);
  levels[0] = 1.0f;
  levels[5] = 0.5f;
  v.render(levels.data(), levels.size(), fb);
  TEST_ASSERT_EQUAL(8, litInColumn(fb, 0));
  TEST_ASSERT_EQUAL(4, litInColumn(fb, 5));
  TEST_ASSERT_TRUE(fb.get(5, 7) != colors::Black);  // bottom row lit
  TEST_ASSERT_TRUE(fb.get(5, 3) == colors::Black);  // top half dark
  TEST_ASSERT_EQUAL(0, litInColumn(fb, 1));
}

void test_fewer_bands_than_columns_are_stretched() {
  BarVisualizerConfig c;
  c.peakDots = false;
  BarVisualizer v(c);
  FrameBuffer fb(32, 8);
  float levels[4] = {1.0f, 0.0f, 0.0f, 0.0f};
  v.render(levels, 4, fb);
  for (int x = 0; x < 8; ++x) TEST_ASSERT_EQUAL(8, litInColumn(fb, x));
  TEST_ASSERT_EQUAL(0, litInColumn(fb, 8));
}

void test_peak_holds_then_falls() {
  BarVisualizerConfig c;
  c.peakHoldFrames = 2;
  c.peakFallPerFrame = 0.25f;
  BarVisualizer v(c);
  FrameBuffer fb(1, 8);
  float hi = 1.0f, lo = 0.0f;
  v.render(&hi, 1, fb);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, v.peak(0));
  v.render(&lo, 1, fb);  // hold 2 -> 1
  v.render(&lo, 1, fb);  // hold 1 -> 0
  TEST_ASSERT_EQUAL_FLOAT(1.0f, v.peak(0));
  TEST_ASSERT_TRUE(fb.get(0, 0) == colors::White);  // peak dot at top
  v.render(&lo, 1, fb);  // starts falling
  TEST_ASSERT_EQUAL_FLOAT(0.75f, v.peak(0));
  for (int i = 0; i < 10; ++i) v.render(&lo, 1, fb);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, v.peak(0));
  TEST_ASSERT_EQUAL(0, litInColumn(fb, 0));
}

void test_progress_bar() {
  FrameBuffer fb(32, 8);
  patterns::progressBar(fb, 0.5f, colors::Blue);
  TEST_ASSERT_TRUE(fb.get(15, 3) == colors::Blue);
  TEST_ASSERT_TRUE(fb.get(16, 3) == colors::Black);
  patterns::progressBar(fb, 2.0f, colors::Blue);  // clamped
  TEST_ASSERT_TRUE(fb.get(31, 4) == colors::Blue);
}

void test_panel_identify_colours_each_panel() {
  FrameBuffer fb(32, 8);
  patterns::panelIdentify(fb, 8, 8);
  TEST_ASSERT_TRUE(fb.get(0, 0) == colors::White);
  TEST_ASSERT_TRUE(fb.get(1, 0) == colors::Red);
  TEST_ASSERT_TRUE(fb.get(8, 0) == colors::Green);
  TEST_ASSERT_TRUE(fb.get(16, 5) == colors::Blue);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_bar_height_rounding_and_clamp);
  RUN_TEST(test_bars_grow_from_bottom);
  RUN_TEST(test_fewer_bands_than_columns_are_stretched);
  RUN_TEST(test_peak_holds_then_falls);
  RUN_TEST(test_progress_bar);
  RUN_TEST(test_panel_identify_colours_each_panel);
  return UNITY_END();
}
