#include <unity.h>

#include <string>

#include "CommandProcessor.h"

static const char* const kMusic[] = {"bars", "mirror"};
static const char* const kAnim[] = {"rainbow", "fire", "panel-test"};

struct Fixture {
  ModeManager modes{Mode::Animation, 40, 5};
  CommandProcessor cmd{modes};
  Fixture() {
    modes.setEffects(Mode::Music, kMusic, 2);
    modes.setEffects(Mode::Animation, kAnim, 3);
  }
};

static bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

void setUp() {}
void tearDown() {}

void test_status() {
  Fixture f;
  TEST_ASSERT_EQUAL_STRING("OK mode=animation effect=rainbow brightness=40 speed=5",
                           f.cmd.execute("status").c_str());
}

void test_mode_switch_and_errors() {
  Fixture f;
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("mode music"), "OK mode=music effect=bars"));
  TEST_ASSERT_TRUE(f.modes.mode() == Mode::Music);
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("  MODE   Off "), "OK mode=off brightness"));
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("mode disco"), "ERR"));
  TEST_ASSERT_TRUE(f.modes.mode() == Mode::Off);
  f.cmd.execute("mode next");
  TEST_ASSERT_TRUE(f.modes.mode() == Mode::Music);
}

void test_effect_by_name_number_and_other_mode() {
  Fixture f;
  f.cmd.execute("effect fire");
  TEST_ASSERT_EQUAL_STRING("fire", f.modes.effectName());
  f.cmd.execute("effect 3");
  TEST_ASSERT_EQUAL_STRING("panel-test", f.modes.effectName());
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("effect 4"), "ERR effect number must be 1-3"));
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("effect 0"), "ERR"));
  // A music effect name switches to music mode.
  f.cmd.execute("effect Mirror");
  TEST_ASSERT_TRUE(f.modes.mode() == Mode::Music);
  TEST_ASSERT_EQUAL_STRING("mirror", f.modes.effectName());
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("effect nope"), "ERR unknown effect"));
}

void test_next_prev() {
  Fixture f;
  f.cmd.execute("next");
  TEST_ASSERT_EQUAL_STRING("fire", f.modes.effectName());
  f.cmd.execute("prev");
  f.cmd.execute("prev");
  TEST_ASSERT_EQUAL_STRING("panel-test", f.modes.effectName());
  f.cmd.execute("off");
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("next"), "ERR"));
}

void test_on_restores_last_mode() {
  Fixture f;
  f.cmd.execute("mode music");
  f.cmd.execute("off");
  TEST_ASSERT_TRUE(f.modes.mode() == Mode::Off);
  f.cmd.execute("on");
  TEST_ASSERT_TRUE(f.modes.mode() == Mode::Music);
}

void test_brightness_and_speed_validation() {
  Fixture f;
  f.cmd.execute("brightness 200");
  TEST_ASSERT_EQUAL(200, f.modes.brightness());
  f.cmd.execute("b 0");
  TEST_ASSERT_EQUAL(0, f.modes.brightness());
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("brightness 256"), "ERR"));
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("brightness abc"), "ERR"));
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("brightness"), "ERR"));
  TEST_ASSERT_EQUAL(0, f.modes.brightness());
  f.cmd.execute("speed 9");
  TEST_ASSERT_EQUAL(9, f.modes.speed());
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("s 11"), "ERR speed must be 1-10"));
  TEST_ASSERT_EQUAL(9, f.modes.speed());
}

void test_unknown_and_empty() {
  Fixture f;
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("jump"), "ERR unknown command 'jump'"));
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("   "), "ERR empty"));
  TEST_ASSERT_TRUE(startsWith(f.cmd.execute("help"), "OK\nCommands:"));
}

void test_list() {
  Fixture f;
  TEST_ASSERT_EQUAL_STRING("OK\nmusic: 1.bars 2.mirror\nanimation: 1.rainbow 2.fire 3.panel-test\noff:",
                           f.cmd.execute("list").c_str());
}

void test_json() {
  Fixture f;
  TEST_ASSERT_EQUAL_STRING(
      "{\"mode\":\"animation\",\"effect\":\"rainbow\",\"brightness\":40,\"speed\":5,"
      "\"modes\":{\"music\":[\"bars\",\"mirror\"],\"animation\":[\"rainbow\",\"fire\",\"panel-test\"],"
      "\"off\":[]}}",
      f.cmd.statusJson().c_str());
}

void test_line_reader() {
  LineReader r;
  const char* in = "status\r\nnext\n\n";
  std::string got;
  for (const char* p = in; *p; ++p)
    if (r.feed(*p)) got += "[" + r.line() + "]";
  TEST_ASSERT_EQUAL_STRING("[status][next]", got.c_str());  // \r\n and blank lines ignored
}

void test_line_reader_drops_overlong_lines() {
  LineReader r;
  for (size_t i = 0; i < LineReader::kMaxLine + 10; ++i) TEST_ASSERT_FALSE(r.feed('x'));
  TEST_ASSERT_FALSE(r.feed('\n'));  // dropped
  for (const char* p = "ok"; *p; ++p) r.feed(*p);
  TEST_ASSERT_TRUE(r.feed('\n'));
  TEST_ASSERT_EQUAL_STRING("ok", r.line().c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_status);
  RUN_TEST(test_mode_switch_and_errors);
  RUN_TEST(test_effect_by_name_number_and_other_mode);
  RUN_TEST(test_next_prev);
  RUN_TEST(test_on_restores_last_mode);
  RUN_TEST(test_brightness_and_speed_validation);
  RUN_TEST(test_unknown_and_empty);
  RUN_TEST(test_list);
  RUN_TEST(test_json);
  RUN_TEST(test_line_reader);
  RUN_TEST(test_line_reader_drops_overlong_lines);
  return UNITY_END();
}
