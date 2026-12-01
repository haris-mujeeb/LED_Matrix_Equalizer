#include <unity.h>

#include "ModeManager.h"

static const char* const kMusic[] = {"bars", "mirror", "waterfall"};
static const char* const kAnim[] = {"rainbow", "fire"};

static ModeManager makeManager(Mode initial = Mode::Music) {
  ModeManager m(initial);
  m.setEffects(Mode::Music, kMusic, 3);
  m.setEffects(Mode::Animation, kAnim, 2);
  m.consumeChanged();
  return m;
}

void setUp() {}
void tearDown() {}

void test_starts_in_initial_mode() {
  ModeManager m(Mode::Animation);
  TEST_ASSERT_TRUE(m.mode() == Mode::Animation);
  TEST_ASSERT_TRUE(m.consumeChanged());  // first frame counts as change
  TEST_ASSERT_FALSE(m.consumeChanged());
}

void test_next_cycles_and_wraps() {
  ModeManager m(Mode::Music);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::Animation);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::Off);
  m.next(); TEST_ASSERT_TRUE(m.mode() == Mode::Music);
}

void test_set_same_mode_is_not_a_change() {
  ModeManager m;
  m.consumeChanged();
  m.set(Mode::Music);
  TEST_ASSERT_FALSE(m.consumeChanged());
  m.set(Mode::Off);
  TEST_ASSERT_TRUE(m.consumeChanged());
}

void test_invalid_mode_ignored() {
  ModeManager m;
  m.set(Mode::Count);
  TEST_ASSERT_TRUE(m.mode() == Mode::Music);
}

void test_ota_overrides_without_losing_mode() {
  ModeManager m(Mode::Animation);
  m.setOtaActive(true);
  TEST_ASSERT_TRUE(m.activity() == Activity::OtaUpdate);
  m.setOtaActive(false);
  TEST_ASSERT_TRUE(m.activity() == Activity::Mode);
  TEST_ASSERT_TRUE(m.mode() == Mode::Animation);
}

void test_names_and_parse() {
  TEST_ASSERT_EQUAL_STRING("music", ModeManager::name(Mode::Music));
  TEST_ASSERT_EQUAL_STRING("off", ModeManager::name(Mode::Off));
  Mode m = Mode::Off;
  TEST_ASSERT_TRUE(ModeManager::parse("Animation", m));
  TEST_ASSERT_TRUE(m == Mode::Animation);
  TEST_ASSERT_FALSE(ModeManager::parse("disco", m));
  TEST_ASSERT_TRUE(m == Mode::Animation);  // untouched on failure
}

void test_effects_are_tracked_per_mode() {
  ModeManager m = makeManager();
  TEST_ASSERT_EQUAL(3, m.effectCount());
  TEST_ASSERT_EQUAL_STRING("bars", m.effectName());
  m.nextEffect();
  TEST_ASSERT_EQUAL_STRING("mirror", m.effectName());
  TEST_ASSERT_TRUE(m.consumeChanged());
  m.set(Mode::Animation);
  TEST_ASSERT_EQUAL_STRING("rainbow", m.effectName());
  m.set(Mode::Music);
  TEST_ASSERT_EQUAL_STRING("mirror", m.effectName());  // remembered
}

void test_next_prev_effect_wrap() {
  ModeManager m = makeManager(Mode::Animation);
  m.prevEffect();
  TEST_ASSERT_EQUAL_STRING("fire", m.effectName());
  m.nextEffect();
  TEST_ASSERT_EQUAL_STRING("rainbow", m.effectName());
}

void test_off_has_no_effects() {
  ModeManager m = makeManager(Mode::Off);
  TEST_ASSERT_EQUAL(0, m.effectCount());
  TEST_ASSERT_EQUAL_STRING("", m.effectName());
  m.nextEffect();  // must not crash or change anything
  TEST_ASSERT_FALSE(m.consumeChanged());
  TEST_ASSERT_FALSE(m.setEffect(0));
}

void test_set_effect_in_other_mode_switches_mode() {
  ModeManager m = makeManager(Mode::Music);
  TEST_ASSERT_TRUE(m.setEffect(Mode::Animation, 1));
  TEST_ASSERT_TRUE(m.mode() == Mode::Animation);
  TEST_ASSERT_EQUAL_STRING("fire", m.effectName());
  TEST_ASSERT_TRUE(m.consumeChanged());
  TEST_ASSERT_FALSE(m.setEffect(Mode::Animation, 2));  // out of range
  TEST_ASSERT_FALSE(m.consumeChanged());
}

void test_find_effect_is_case_insensitive() {
  ModeManager m = makeManager();
  TEST_ASSERT_EQUAL(2, m.findEffect(Mode::Music, "WaterFall"));
  TEST_ASSERT_EQUAL(-1, m.findEffect(Mode::Music, "fire"));
  TEST_ASSERT_EQUAL(-1, m.findEffect(Mode::Off, "bars"));
}

void test_speed_is_clamped() {
  ModeManager m;
  m.setSpeed(0);
  TEST_ASSERT_EQUAL(ModeManager::kMinSpeed, m.speed());
  m.setSpeed(99);
  TEST_ASSERT_EQUAL(ModeManager::kMaxSpeed, m.speed());
  m.setSpeed(7);
  TEST_ASSERT_EQUAL(7, m.speed());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_starts_in_initial_mode);
  RUN_TEST(test_next_cycles_and_wraps);
  RUN_TEST(test_set_same_mode_is_not_a_change);
  RUN_TEST(test_invalid_mode_ignored);
  RUN_TEST(test_ota_overrides_without_losing_mode);
  RUN_TEST(test_names_and_parse);
  RUN_TEST(test_effects_are_tracked_per_mode);
  RUN_TEST(test_next_prev_effect_wrap);
  RUN_TEST(test_off_has_no_effects);
  RUN_TEST(test_set_effect_in_other_mode_switches_mode);
  RUN_TEST(test_find_effect_is_case_insensitive);
  RUN_TEST(test_speed_is_clamped);
  return UNITY_END();
}
