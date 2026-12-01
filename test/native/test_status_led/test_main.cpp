#include <unity.h>

#include "StatusLed.h"

void setUp() {}
void tearDown() {}

void test_booting_is_solid_on() {
  StatusLed s;
  TEST_ASSERT_TRUE(s.isOn(0));
  TEST_ASSERT_TRUE(s.isOn(12345));
}

void test_ok_is_short_heartbeat() {
  StatusLed s;
  s.setState(StatusState::Ok, 1000);
  TEST_ASSERT_TRUE(s.isOn(1000));
  TEST_ASSERT_TRUE(s.isOn(1049));
  TEST_ASSERT_FALSE(s.isOn(1050));
  TEST_ASSERT_FALSE(s.isOn(2999));
  TEST_ASSERT_TRUE(s.isOn(3000));  // next beat
}

void test_offline_slow_blink() {
  StatusLed s;
  s.setState(StatusState::Offline, 0);
  TEST_ASSERT_TRUE(s.isOn(999));
  TEST_ASSERT_FALSE(s.isOn(1000));
  TEST_ASSERT_FALSE(s.isOn(1999));
  TEST_ASSERT_TRUE(s.isOn(2000));
}

void test_ota_fast_blink() {
  StatusLed s;
  s.setState(StatusState::Ota, 0);
  TEST_ASSERT_TRUE(s.isOn(50));
  TEST_ASSERT_FALSE(s.isOn(150));
  TEST_ASSERT_TRUE(s.isOn(250));
}

// Count rising edges in one error cycle: must equal the error code.
static int countBlinks(const StatusLed& s, uint32_t from, uint32_t to) {
  int blinks = 0;
  bool prev = false;
  for (uint32_t t = from; t < to; ++t) {
    const bool on = s.isOn(t);
    if (on && !prev) ++blinks;
    prev = on;
  }
  return blinks;
}

void test_error_blinks_code_times_then_pauses() {
  StatusLed s;
  s.setState(StatusState::Error, 0, 3);
  const uint32_t cycle = 3 * 2 * StatusLed::kErrorBlinkMs + StatusLed::kErrorPauseMs;
  TEST_ASSERT_EQUAL(3, countBlinks(s, 0, cycle));
  // The pause right after the blinks is dark.
  for (uint32_t t = 3 * 2 * StatusLed::kErrorBlinkMs; t < cycle; t += 50)
    TEST_ASSERT_FALSE(s.isOn(t));
  TEST_ASSERT_TRUE(s.isOn(cycle));  // pattern repeats
}

void test_same_state_does_not_restart_pattern() {
  StatusLed s;
  s.setState(StatusState::Offline, 0);
  s.setState(StatusState::Offline, 1500);  // no change -> keeps phase
  TEST_ASSERT_FALSE(s.isOn(1500));
  s.setState(StatusState::Ota, 1500);      // change -> restarts
  TEST_ASSERT_TRUE(s.isOn(1500));
}

void test_error_code_change_restarts_and_non_error_clears_code() {
  StatusLed s;
  s.setState(StatusState::Error, 0, 2);
  s.setState(StatusState::Error, 700, 3);
  TEST_ASSERT_EQUAL(3, s.errorCode());
  TEST_ASSERT_TRUE(s.isOn(700));
  s.setState(StatusState::Ok, 800, 5);
  TEST_ASSERT_EQUAL(0, s.errorCode());
}

void test_survives_millis_wraparound() {
  StatusLed s;
  s.setState(StatusState::Offline, 0xFFFFFF00u);
  TEST_ASSERT_TRUE(s.isOn(0xFFFFFF00u + 500));
  TEST_ASSERT_TRUE(s.isOn(100));  // 356 ms after start, past the wrap
  TEST_ASSERT_FALSE(s.isOn(1244));  // 1500 ms after start -> off half
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_booting_is_solid_on);
  RUN_TEST(test_ok_is_short_heartbeat);
  RUN_TEST(test_offline_slow_blink);
  RUN_TEST(test_ota_fast_blink);
  RUN_TEST(test_error_blinks_code_times_then_pauses);
  RUN_TEST(test_same_state_does_not_restart_pattern);
  RUN_TEST(test_error_code_change_restarts_and_non_error_clears_code);
  RUN_TEST(test_survives_millis_wraparound);
  return UNITY_END();
}
