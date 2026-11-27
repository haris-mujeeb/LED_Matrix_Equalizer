#include <math.h>
#include <unity.h>

#include <vector>

#include "Fft.h"
#include "SpectrumAnalyzer.h"

void setUp() {}
void tearDown() {}

static const float kPi = 3.14159265f;

static std::vector<float> sine(float freq, float amp, float fs, size_t n) {
  std::vector<float> v(n);
  for (size_t i = 0; i < n; ++i) v[i] = amp * sinf(2 * kPi * freq * i / fs);
  return v;
}

void test_power_of_two() {
  TEST_ASSERT_TRUE(dsp::isPowerOfTwo(512));
  TEST_ASSERT_FALSE(dsp::isPowerOfTwo(0));
  TEST_ASSERT_FALSE(dsp::isPowerOfTwo(500));
}

void test_fft_rejects_bad_size() {
  float re[6] = {0}, im[6] = {0};
  TEST_ASSERT_FALSE(dsp::fft(re, im, 6));
}

void test_fft_impulse_is_flat() {
  float re[16] = {1}, im[16] = {0};
  TEST_ASSERT_TRUE(dsp::fft(re, im, 16));
  for (int k = 0; k < 16; ++k) {
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, re[k]);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, im[k]);
  }
}

void test_fft_sine_peaks_at_its_bin() {
  const size_t n = 64;
  std::vector<float> re = sine(8, 1.0f, n, n), im(n, 0.0f);  // exactly bin 8
  dsp::fft(re.data(), im.data(), n);
  size_t best = 0;
  float bestMag = 0;
  for (size_t k = 0; k < n / 2; ++k) {
    float m = sqrtf(re[k] * re[k] + im[k] * im[k]);
    if (m > bestMag) { bestMag = m; best = k; }
  }
  TEST_ASSERT_EQUAL(8, best);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, n / 2.0f, bestMag);
}

void test_inmp441_conversion() {
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, dsp::inmp441ToFloat(0));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, -1.0f, dsp::inmp441ToFloat(INT32_MIN));
  TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, dsp::inmp441ToFloat(0x7FFFFF00));
  TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.5f, dsp::inmp441ToFloat(0x40000000));
}

void test_analyzer_rejects_invalid_config() {
  SpectrumConfig c;
  c.fftSize = 500;
  TEST_ASSERT_FALSE(SpectrumAnalyzer(c).begin());
  c = SpectrumConfig();
  c.numBands = 400;  // more bands than bins
  TEST_ASSERT_FALSE(SpectrumAnalyzer(c).begin());
}

void test_band_edges_are_contiguous_and_increasing() {
  SpectrumAnalyzer a;
  TEST_ASSERT_TRUE(a.begin());
  const auto& c = a.config();
  TEST_ASSERT_GREATER_OR_EQUAL(1, a.bandStartBin(0));
  for (size_t b = 0; b < c.numBands; ++b) {
    TEST_ASSERT_GREATER_THAN(a.bandStartBin(b), a.bandEndBin(b));  // >= 1 bin
    if (b > 0) TEST_ASSERT_EQUAL(a.bandEndBin(b - 1), a.bandStartBin(b));
  }
  TEST_ASSERT_LESS_OR_EQUAL(c.fftSize / 2, a.bandEndBin(c.numBands - 1));
}

void test_silence_gives_zero_levels() {
  SpectrumAnalyzer a;
  a.begin();
  std::vector<float> zeros(a.config().fftSize, 0.0f);
  for (int i = 0; i < 5; ++i) a.process(zeros.data());
  for (float l : a.levels()) TEST_ASSERT_EQUAL_FLOAT(0.0f, l);
}

void test_dc_offset_is_ignored() {
  SpectrumAnalyzer a;
  a.begin();
  std::vector<float> dc(a.config().fftSize, 0.3f);
  a.process(dc.data());
  for (float l : a.levels()) TEST_ASSERT_EQUAL_FLOAT(0.0f, l);
}

static size_t bandOf(const SpectrumAnalyzer& a, float hz) {
  for (size_t b = 0; b < a.config().numBands; ++b)
    if (a.binFrequency(a.bandStartBin(b)) <= hz && hz < a.binFrequency(a.bandEndBin(b))) return b;
  return SIZE_MAX;
}

void test_tone_lights_the_right_band() {
  SpectrumConfig c;
  c.attack = 1.0f;  // no smoothing for the test
  SpectrumAnalyzer a(c);
  a.begin();
  const float hz = 1000.0f;
  auto s = sine(hz, 0.5f, c.sampleRate, c.fftSize);
  a.process(s.data());
  const size_t expected = bandOf(a, hz);
  TEST_ASSERT_NOT_EQUAL(SIZE_MAX, expected);
  size_t loudest = 0;
  for (size_t b = 1; b < c.numBands; ++b)
    if (a.levels()[b] > a.levels()[loudest]) loudest = b;
  TEST_ASSERT_EQUAL(expected, loudest);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, a.levels()[expected]);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, -6.0f, a.bandDb()[expected]);  // 0.5 FS ~ -6 dBFS
}

void test_levels_decay_after_tone_stops() {
  SpectrumConfig c;
  c.attack = 1.0f;
  SpectrumAnalyzer a(c);
  a.begin();
  auto s = sine(2000.0f, 0.5f, c.sampleRate, c.fftSize);
  a.process(s.data());
  const size_t b = bandOf(a, 2000.0f);
  const float before = a.levels()[b];
  std::vector<float> zeros(c.fftSize, 0.0f);
  a.process(zeros.data());
  TEST_ASSERT_LESS_THAN_FLOAT(before, a.levels()[b]);
  TEST_ASSERT_GREATER_THAN_FLOAT(0.0f, a.levels()[b]);  // decays, not instant
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_power_of_two);
  RUN_TEST(test_fft_rejects_bad_size);
  RUN_TEST(test_fft_impulse_is_flat);
  RUN_TEST(test_fft_sine_peaks_at_its_bin);
  RUN_TEST(test_inmp441_conversion);
  RUN_TEST(test_analyzer_rejects_invalid_config);
  RUN_TEST(test_band_edges_are_contiguous_and_increasing);
  RUN_TEST(test_silence_gives_zero_levels);
  RUN_TEST(test_dc_offset_is_ignored);
  RUN_TEST(test_tone_lights_the_right_band);
  RUN_TEST(test_levels_decay_after_tone_stops);
  return UNITY_END();
}
