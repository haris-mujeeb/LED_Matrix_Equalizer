// Integration test: mic -> analyzer -> visualizer -> LEDs, no Wi-Fi.
// Play music near the mic for 20 s; also measures the achieved frame rate.
#include <Arduino.h>
#include <unity.h>

#include "I2sMicrophone.h"
#include "LedDriver.h"
#include "MatrixLayout.h"
#include "SpectrumAnalyzer.h"
#include "Visualizer.h"
#include "config.h"

static MatrixLayoutConfig layoutCfg() {
  MatrixLayoutConfig c;
  c.panelWidth = cfg::PANEL_WIDTH;
  c.panelHeight = cfg::PANEL_HEIGHT;
  c.panelsX = cfg::PANELS_X;
  c.panelsY = cfg::PANELS_Y;
  c.serpentineInPanel = cfg::PANEL_SERPENTINE;
  c.serpentinePanels = cfg::PANEL_CHAIN_SERPENTINE;
  c.flipX = cfg::FLIP_X;
  c.flipY = cfg::FLIP_Y;
  c.panelFlipX = cfg::PANEL_FLIP_X;
  c.panelFlipY = cfg::PANEL_FLIP_Y;
  return c;
}

static MatrixLayout layout(layoutCfg());
static LedDriver leds(layout);
static FrameBuffer fb(layout.width(), layout.height());
static I2sMicrophone mic;
static SpectrumAnalyzer* analyzer;
static BarVisualizer bars;
static float buf[cfg::FFT_SIZE];

void setUp() {}
void tearDown() {}

void test_init_all() {
  TEST_ASSERT_TRUE(leds.begin<cfg::PIN_LED_DATA>(cfg::LED_BRIGHTNESS, cfg::LED_MAX_MILLIAMPS));
  I2sMicConfig m;
  m.pinSck = cfg::PIN_I2S_SCK;
  m.pinWs = cfg::PIN_I2S_WS;
  m.pinSd = cfg::PIN_I2S_SD;
  m.sampleRate = cfg::SAMPLE_RATE;
  m.rightChannel = cfg::MIC_RIGHT_CHANNEL;
  TEST_ASSERT_TRUE(mic.begin(m));
  SpectrumConfig s;
  s.fftSize = cfg::FFT_SIZE;
  s.sampleRate = cfg::SAMPLE_RATE;
  s.numBands = cfg::NUM_BANDS;
  s.minFreq = cfg::BAND_MIN_HZ;
  s.maxFreq = cfg::BAND_MAX_HZ;
  analyzer = new SpectrumAnalyzer(s);
  TEST_ASSERT_TRUE(analyzer->begin());
}

void test_run_equalizer() {
  Serial.println("Equalizer running for 20 s - play some music");
  uint32_t frames = 0, worstUs = 0;
  const uint32_t t0 = millis();
  while (millis() - t0 < 20000) {
    if (mic.read(buf, cfg::FFT_SIZE) != cfg::FFT_SIZE) continue;
    const uint32_t s = micros();
    analyzer->process(buf);
    bars.render(analyzer->levels().data(), analyzer->levels().size(), fb);
    leds.show(fb);
    worstUs = max(worstUs, micros() - s);
    ++frames;
  }
  leds.clear();
  const float fps = frames / 20.0f;
  Serial.printf("%.1f fps, worst processing+show %u us, free heap %u\n", fps, (unsigned)worstUs,
                (unsigned)ESP.getFreeHeap());
  TEST_ASSERT_GREATER_THAN_FLOAT(25.0f, fps);
}

void setup() {
  delay(2000);
  UNITY_BEGIN();
  RUN_TEST(test_init_all);
  RUN_TEST(test_run_equalizer);
  UNITY_END();
}

void loop() {}
