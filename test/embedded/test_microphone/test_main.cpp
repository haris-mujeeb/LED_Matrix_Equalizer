// On-device INMP441 test. Make some noise (clap/talk/music) during the
// "loudness" test; the printed level should jump by >20 dB.
#include <Arduino.h>
#include <math.h>
#include <unity.h>

#include "I2sMicrophone.h"
#include "SpectrumAnalyzer.h"
#include "config.h"

static I2sMicrophone mic;
static float buf[cfg::FFT_SIZE];

static float rmsDbfs(const float* s, size_t n) {
  double mean = 0, acc = 0;
  for (size_t i = 0; i < n; ++i) mean += s[i];
  mean /= n;
  for (size_t i = 0; i < n; ++i) acc += (s[i] - mean) * (s[i] - mean);
  const double rms = sqrt(acc / n);
  return rms > 1e-9 ? 20.0f * log10(rms) : -180.0f;
}

void setUp() {}
void tearDown() {}

void test_begin() {
  I2sMicConfig c;
  c.pinSck = cfg::PIN_I2S_SCK;
  c.pinWs = cfg::PIN_I2S_WS;
  c.pinSd = cfg::PIN_I2S_SD;
  c.sampleRate = cfg::SAMPLE_RATE;
  c.rightChannel = cfg::MIC_RIGHT_CHANNEL;
  TEST_ASSERT_TRUE(mic.begin(c));
  mic.read(buf, cfg::FFT_SIZE);  // discard start-up samples
}

void test_read_returns_full_block() {
  TEST_ASSERT_EQUAL(cfg::FFT_SIZE, mic.read(buf, cfg::FFT_SIZE, 200));
}

void test_signal_is_alive() {
  // All-zero or constant data => wrong wiring, wrong L/R channel or no clock.
  mic.read(buf, cfg::FFT_SIZE);
  float mn = buf[0], mx = buf[0];
  for (float v : buf) { mn = min(mn, v); mx = max(mx, v); }
  Serial.printf("min %.6f max %.6f\n", mn, mx);
  TEST_ASSERT_TRUE_MESSAGE(mx - mn > 1e-6f, "samples are constant - check wiring / L/R pin");
}

void test_sample_rate() {
  const uint32_t t0 = millis();
  size_t total = 0;
  while (total < cfg::SAMPLE_RATE) total += mic.read(buf, cfg::FFT_SIZE);
  const uint32_t dt = millis() - t0;
  Serial.printf("%u samples in %u ms\n", (unsigned)total, (unsigned)dt);
  TEST_ASSERT_UINT32_WITHIN(100, 1000, dt);
}

void test_loudness_report() {
  Serial.println("Make noise for 5 s...");
  float quiet = 0, loud = -200;
  const uint32_t t0 = millis();
  bool first = true;
  while (millis() - t0 < 5000) {
    mic.read(buf, cfg::FFT_SIZE);
    const float db = rmsDbfs(buf, cfg::FFT_SIZE);
    if (first) { quiet = db; first = false; }
    quiet = min(quiet, db);
    loud = max(loud, db);
    Serial.printf("%6.1f dBFS  |%.*s\n", db, (int)constrain((db + 90) / 2, 0, 45),
                  "#############################################");
  }
  Serial.printf("quietest %.1f dBFS, loudest %.1f dBFS\n", quiet, loud);
  TEST_ASSERT_GREATER_THAN_FLOAT_MESSAGE(quiet + 10.0f, loud, "no level change - was there noise?");
}

void test_spectrum_on_device() {
  SpectrumConfig c;
  c.fftSize = cfg::FFT_SIZE;
  c.sampleRate = cfg::SAMPLE_RATE;
  c.numBands = cfg::NUM_BANDS;
  SpectrumAnalyzer a(c);
  TEST_ASSERT_TRUE(a.begin());
  mic.read(buf, cfg::FFT_SIZE);
  const uint32_t t0 = micros();
  a.process(buf);
  const uint32_t us = micros() - t0;
  Serial.printf("FFT+bands took %u us\n", (unsigned)us);
  TEST_ASSERT_LESS_THAN_UINT32(15000, us);  // must fit well inside a 32 ms frame
}

void setup() {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_begin);
  RUN_TEST(test_read_returns_full_block);
  RUN_TEST(test_signal_is_alive);
  RUN_TEST(test_sample_rate);
  RUN_TEST(test_loudness_report);
  RUN_TEST(test_spectrum_on_device);
  UNITY_END();
}

void loop() {}
