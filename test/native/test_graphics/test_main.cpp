#include <unity.h>

#include "Graphics.h"

void setUp() {}
void tearDown() {}

void test_new_framebuffer_is_black() {
  FrameBuffer fb(32, 8);
  for (int y = 0; y < 8; ++y)
    for (int x = 0; x < 32; ++x) TEST_ASSERT_TRUE(fb.get(x, y) == colors::Black);
}

void test_set_get_and_bounds() {
  FrameBuffer fb(4, 3);
  fb.set(3, 2, colors::Red);
  TEST_ASSERT_TRUE(fb.get(3, 2) == colors::Red);
  fb.set(4, 0, colors::Red);   // ignored
  fb.set(-1, 0, colors::Red);  // ignored
  TEST_ASSERT_TRUE(fb.get(4, 0) == colors::Black);
  TEST_ASSERT_TRUE(fb.get(-1, -1) == colors::Black);
}

void test_fill_and_clear() {
  FrameBuffer fb(4, 4);
  fb.fill(colors::Blue);
  TEST_ASSERT_TRUE(fb.get(2, 2) == colors::Blue);
  fb.clear();
  TEST_ASSERT_TRUE(fb.get(2, 2) == colors::Black);
}

void test_hsv_primaries() {
  Rgb red = hsvToRgb(0, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, red.r);
  TEST_ASSERT_LESS_THAN_UINT8(10, red.g);
  TEST_ASSERT_LESS_THAN_UINT8(10, red.b);
  Rgb green = hsvToRgb(86, 255, 255);
  TEST_ASSERT_EQUAL_UINT8(255, green.g);
  TEST_ASSERT_LESS_THAN_UINT8(10, green.r);
  Rgb grey = hsvToRgb(123, 0, 77);
  TEST_ASSERT_TRUE(grey == Rgb(77, 77, 77));
  TEST_ASSERT_TRUE(hsvToRgb(40, 255, 0) == colors::Black);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_new_framebuffer_is_black);
  RUN_TEST(test_set_get_and_bounds);
  RUN_TEST(test_fill_and_clear);
  RUN_TEST(test_hsv_primaries);
  return UNITY_END();
}
