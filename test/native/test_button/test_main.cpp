#include <unity.h>

#include "Debouncer.h"

using Ev = Debouncer::Event;

void setUp() {}
void tearDown() {}

void test_bounce_is_filtered() {
  Debouncer d(30, 1000);
  TEST_ASSERT_TRUE(d.update(true, 0) == Ev::None);
  TEST_ASSERT_TRUE(d.update(false, 5) == Ev::None);  // bounce
  TEST_ASSERT_TRUE(d.update(true, 10) == Ev::None);
  TEST_ASSERT_FALSE(d.isPressed());
  d.update(true, 39);
  TEST_ASSERT_FALSE(d.isPressed());  // only 29 ms stable
  d.update(true, 40);
  TEST_ASSERT_TRUE(d.isPressed());
}

void test_short_press_on_release() {
  Debouncer d(30, 1000);
  d.update(true, 0);
  d.update(true, 30);
  TEST_ASSERT_TRUE(d.update(false, 200) == Ev::None);
  TEST_ASSERT_TRUE(d.update(false, 230) == Ev::ShortPress);
  TEST_ASSERT_TRUE(d.update(false, 300) == Ev::None);  // only once
}

void test_long_press_fires_once_and_suppresses_short() {
  Debouncer d(30, 1000);
  d.update(true, 0);
  d.update(true, 30);
  TEST_ASSERT_TRUE(d.update(true, 1029) == Ev::None);
  TEST_ASSERT_TRUE(d.update(true, 1030) == Ev::LongPress);
  TEST_ASSERT_TRUE(d.update(true, 2000) == Ev::None);
  d.update(false, 2100);
  TEST_ASSERT_TRUE(d.update(false, 2130) == Ev::None);  // no short after long
}

void test_millis_wraparound() {
  Debouncer d(30, 1000);
  const uint32_t t0 = 0xFFFFFFF0u;
  d.update(true, t0);
  d.update(true, t0 + 30);  // wraps past zero
  TEST_ASSERT_TRUE(d.isPressed());
  d.update(false, t0 + 100);
  TEST_ASSERT_TRUE(d.update(false, t0 + 130) == Ev::ShortPress);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_bounce_is_filtered);
  RUN_TEST(test_short_press_on_release);
  RUN_TEST(test_long_press_fires_once_and_suppresses_short);
  RUN_TEST(test_millis_wraparound);
  return UNITY_END();
}
