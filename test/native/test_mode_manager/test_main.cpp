#include <unity.h>

#include "ModeManager.h"

void setUp() {}
void tearDown() {}

void test_starts_in_initial_mode() {
  ModeManager m(Mode::Rainbow);
  TEST_ASSERT_TRUE(m.mode() == Mode::Rainbow);
  TEST_ASSERT_TRUE(m.consumeChanged());   // first frame counts as change
  TEST_ASSERT_FALSE(m.consumeChanged());
}

void test_next_cycles_and_wraps() {
  ModeManager m(Mode::Equalizer);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::Rainbow);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::PanelTest);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::Off);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::Equalizer);
}

void test_set_same_mode_is_not_a_change() {
  ModeManager m;
  m.consumeChanged();
  m.set(Mode::Equalizer);
  TEST_ASSERT_FALSE(m.consumeChanged());
  m.set(Mode::Off);
  TEST_ASSERT_TRUE(m.consumeChanged());
}

void test_invalid_mode_ignored() {
  ModeManager m;
  m.set(Mode::Count);
  TEST_ASSERT_TRUE(m.mode() == Mode::Equalizer);
}

void test_ota_overrides_without_losing_mode() {
  ModeManager m(Mode::Rainbow);
  m.setOtaActive(true);
  TEST_ASSERT_TRUE(m.activity() == Activity::OtaUpdate);
  m.setOtaActive(false);
  TEST_ASSERT_TRUE(m.activity() == Activity::Mode);
  TEST_ASSERT_TRUE(m.mode() == Mode::Rainbow);
}

void test_names() {
  TEST_ASSERT_EQUAL_STRING("Equalizer", ModeManager::name(Mode::Equalizer));
  TEST_ASSERT_EQUAL_STRING("Off", ModeManager::name(Mode::Off));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_in_initial_mode);
  RUN_TEST(test_next_cycles_and_wraps);
  RUN_TEST(test_set_same_mode_is_not_a_change);
  RUN_TEST(test_invalid_mode_ignored);
  RUN_TEST(test_ota_overrides_without_losing_mode);
  RUN_TEST(test_names);
  return UNITY_END();
}
