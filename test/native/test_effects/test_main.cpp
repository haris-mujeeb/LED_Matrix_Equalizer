#include <unity.h>

#include <vector>

#include "AnimationEffects.h"
#include "ImageEffect.h"
#include "MusicEffects.h"

void setUp() {}
void tearDown() {}

static int litPixels(const FrameBuffer& fb) {
  int n = 0;
  for (int y = 0; y < fb.height(); ++y)
    for (int x = 0; x < fb.width(); ++x)
      if (fb.get(x, y) != colors::Black) ++n;
  return n;
}

// Run an effect for `frames` frames on a 32x8 display with given band levels.
static FrameBuffer run(Effect& e, int frames, float level = 0.0f, uint8_t speed = 5) {
  FrameBuffer fb(32, 8);
  std::vector<float> levels(32, level);
  e.reset();
  for (int f = 0; f < frames; ++f) {
    EffectContext ctx;
    ctx.frame = static_cast<uint32_t>(f);
    ctx.speed = speed;
    ctx.levels = levels.data();
    ctx.numLevels = levels.size();
    e.render(fb, ctx);
  }
  return fb;
}

void test_steps_this_frame_averages_speed() {
  uint32_t total = 0;
  for (uint32_t f = 0; f < 100; ++f) total += stepsThisFrame(f, 5);
  TEST_ASSERT_EQUAL(100, total);  // speed 5 / divisor 5 = 1 step per frame
  total = 0;
  for (uint32_t f = 0; f < 100; ++f) total += stepsThisFrame(f, 1);
  TEST_ASSERT_EQUAL(20, total);
  total = 0;
  for (uint32_t f = 0; f < 100; ++f) total += stepsThisFrame(f, 10, 10);
  TEST_ASSERT_EQUAL(100, total);
}

void test_animations_light_the_display() {
  RainbowEffect rainbow;
  PlasmaEffect plasma;
  FireEffect fire;
  TwinkleEffect twinkle;
  RainEffect rain;
  PanelTestEffect panel(8, 8);
  Effect* all[] = {&rainbow, &plasma, &fire, &twinkle, &rain, &panel};
  for (Effect* e : all) {
    const FrameBuffer fb = run(*e, 60);
    TEST_ASSERT_TRUE_MESSAGE(litPixels(fb) > 0, e->name());
  }
}

void test_animations_change_over_time() {
  RainbowEffect rainbow;
  PlasmaEffect plasma;
  FireEffect fire;
  TwinkleEffect twinkle;
  RainEffect rain;
  Effect* all[] = {&rainbow, &plasma, &fire, &twinkle, &rain};
  for (Effect* e : all) {
    const FrameBuffer a = run(*e, 30);
    const FrameBuffer b = run(*e, 60);
    bool differs = false;
    for (int y = 0; y < 8 && !differs; ++y)
      for (int x = 0; x < 32 && !differs; ++x) differs = a.get(x, y) != b.get(x, y);
    TEST_ASSERT_TRUE_MESSAGE(differs, e->name());
  }
}

void test_fire_is_hottest_at_the_bottom() {
  FireEffect fire;
  const FrameBuffer fb = run(fire, 100);
  auto rowSum = [&](int y) {
    int s = 0;
    for (int x = 0; x < 32; ++x) {
      const Rgb c = fb.get(x, y);
      s += c.r + c.g + c.b;
    }
    return s;
  };
  TEST_ASSERT_GREATER_THAN(rowSum(0), rowSum(7));
}

void test_heat_color_ramp() {
  TEST_ASSERT_TRUE(FireEffect::heatColor(0) == colors::Black);
  const Rgb hot = FireEffect::heatColor(255);
  TEST_ASSERT_EQUAL(255, hot.r);
  TEST_ASSERT_EQUAL(255, hot.g);
}

void test_music_effects_dark_in_silence() {
  BarsEffect bars;
  MirrorEffect mirror;
  WaterfallEffect waterfall;
  PulseEffect pulse;
  Effect* all[] = {&bars, &mirror, &waterfall, &pulse};
  for (Effect* e : all) TEST_ASSERT_EQUAL_MESSAGE(0, litPixels(run(*e, 20, 0.0f)), e->name());
}

void test_music_effects_react_to_sound() {
  BarsEffect bars;
  MirrorEffect mirror;
  WaterfallEffect waterfall;
  PulseEffect pulse;
  Effect* all[] = {&bars, &mirror, &waterfall, &pulse};
  for (Effect* e : all) TEST_ASSERT_TRUE_MESSAGE(litPixels(run(*e, 20, 0.8f)) > 32, e->name());
}

void test_music_effects_survive_missing_levels() {
  FrameBuffer fb(32, 8);
  EffectContext ctx;  // levels == nullptr
  BarsEffect bars;
  MirrorEffect mirror;
  WaterfallEffect waterfall;
  PulseEffect pulse;
  Effect* all[] = {&bars, &mirror, &waterfall, &pulse};
  for (Effect* e : all) {
    e->render(fb, ctx);
    TEST_ASSERT_EQUAL_MESSAGE(0, litPixels(fb), e->name());
  }
}

void test_mirror_is_symmetric() {
  MirrorEffect mirror;
  FrameBuffer fb(32, 8);
  std::vector<float> levels(32);
  for (size_t i = 0; i < levels.size(); ++i) levels[i] = 1.0f - i / 32.0f;  // bass loud
  EffectContext ctx;
  ctx.levels = levels.data();
  ctx.numLevels = levels.size();
  mirror.render(fb, ctx);
  for (int y = 0; y < 8; ++y)
    for (int x = 0; x < 16; ++x) TEST_ASSERT_TRUE(fb.get(x, y) == fb.get(31 - x, y));
  // Bass (loud) is in the middle -> centre column is taller than the edge.
  int centre = 0, edge = 0;
  for (int y = 0; y < 8; ++y) {
    centre += fb.get(15, y) != colors::Black;
    edge += fb.get(0, y) != colors::Black;
  }
  TEST_ASSERT_GREATER_THAN(edge, centre);
}

void test_waterfall_scrolls_down() {
  WaterfallEffect wf;
  FrameBuffer fb(32, 8);
  std::vector<float> loud(32, 1.0f), quiet(32, 0.0f);
  EffectContext ctx;
  ctx.speed = 10;  // one row per frame
  ctx.numLevels = 32;
  ctx.frame = 0;
  ctx.levels = loud.data();
  wf.render(fb, ctx);
  TEST_ASSERT_TRUE(fb.get(0, 0) != colors::Black);
  ctx.frame = 1;
  ctx.levels = quiet.data();
  wf.render(fb, ctx);
  TEST_ASSERT_TRUE(fb.get(0, 0) == colors::Black);  // now: quiet
  TEST_ASSERT_TRUE(fb.get(0, 1) != colors::Black);  // loud row moved down
}

void test_effects_handle_other_sizes() {
  FrameBuffer fb(16, 16);
  std::vector<float> levels(32, 0.5f);
  RainbowEffect rainbow;
  PlasmaEffect plasma;
  FireEffect fire;
  TwinkleEffect twinkle;
  RainEffect rain;
  BarsEffect bars;
  MirrorEffect mirror;
  WaterfallEffect waterfall;
  PulseEffect pulse;
  Effect* all[] = {&rainbow, &plasma, &fire, &twinkle, &rain, &bars, &mirror, &waterfall, &pulse};
  for (Effect* e : all) {
    for (uint32_t f = 0; f < 10; ++f) {
      EffectContext ctx;
      ctx.frame = f;
      ctx.levels = levels.data();
      ctx.numLevels = levels.size();
      e->render(fb, ctx);
    }
  }
  TEST_PASS();
}

// ---- ImageEffect -------------------------------------------------------------
// 2x2 test image: green, white / transparent, half-transparent red.
static const uint8_t kImg[] = {0, 255, 0, 255,  255, 255, 255, 255,
                               9, 9, 9, 0,      255, 0, 0, 128};

static FrameBuffer renderImage(ImageEffect::Overlay o, int w, int h, uint32_t frame = 0) {
  ImageEffect fx("img", o, kImg, 2, 2);
  FrameBuffer fb(w, h);
  EffectContext ctx;
  ctx.frame = frame;
  fx.render(fb, ctx);
  return fb;
}

void test_image_static_draws_pixels_exactly() {
  const FrameBuffer fb = renderImage(ImageEffect::Overlay::None, 2, 2);
  TEST_ASSERT_TRUE(fb.get(0, 0) == Rgb(0, 255, 0));
  TEST_ASSERT_TRUE(fb.get(1, 0) == Rgb(255, 255, 255));
  TEST_ASSERT_TRUE(fb.get(0, 1) == colors::Black);  // transparent -> dark
  TEST_ASSERT_EQUAL(128, fb.get(1, 1).r);           // alpha scales the colour
}

void test_image_is_centred_on_larger_display() {
  const FrameBuffer fb = renderImage(ImageEffect::Overlay::None, 6, 4);  // offset (2, 1)
  TEST_ASSERT_TRUE(fb.get(2, 1) == Rgb(0, 255, 0));
  TEST_ASSERT_TRUE(fb.get(3, 1) == Rgb(255, 255, 255));
  TEST_ASSERT_EQUAL(1, litPixels(fb) - 2);  // + the half-red pixel, nothing else
}

void test_image_overlays_animate_and_keep_the_image() {
  const ImageEffect::Overlay overlays[] = {ImageEffect::Overlay::Wave, ImageEffect::Overlay::Ripple};
  for (auto o : overlays) {
    const FrameBuffer a = renderImage(o, 16, 16, 0);
    const FrameBuffer b = renderImage(o, 16, 16, 40);
    int changed = 0;
    for (int y = 0; y < 16; ++y)
      for (int x = 0; x < 16; ++x)
        if (a.get(x, y) != b.get(x, y)) ++changed;
    TEST_ASSERT_TRUE(changed > 0);                // it moves
    TEST_ASSERT_TRUE(litPixels(a) > 4);           // overlay draws beyond the image
    TEST_ASSERT_TRUE(a.get(7, 7).g > 0);          // the green pixel is still visible
  }
}

void test_image_without_data_stays_dark() {
  ImageEffect fx("img", ImageEffect::Overlay::None, nullptr, 0, 0);
  FrameBuffer fb(4, 4);
  fb.fill(colors::White);
  EffectContext ctx;
  fx.render(fb, ctx);
  TEST_ASSERT_EQUAL(0, litPixels(fb));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_steps_this_frame_averages_speed);
  RUN_TEST(test_animations_light_the_display);
  RUN_TEST(test_animations_change_over_time);
  RUN_TEST(test_fire_is_hottest_at_the_bottom);
  RUN_TEST(test_heat_color_ramp);
  RUN_TEST(test_music_effects_dark_in_silence);
  RUN_TEST(test_music_effects_react_to_sound);
  RUN_TEST(test_music_effects_survive_missing_levels);
  RUN_TEST(test_mirror_is_symmetric);
  RUN_TEST(test_waterfall_scrolls_down);
  RUN_TEST(test_effects_handle_other_sizes);
  RUN_TEST(test_image_static_draws_pixels_exactly);
  RUN_TEST(test_image_is_centred_on_larger_display);
  RUN_TEST(test_image_overlays_animate_and_keep_the_image);
  RUN_TEST(test_image_without_data_stays_dark);
  return UNITY_END();
}
