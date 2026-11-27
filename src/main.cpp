// LED Matrix Equalizer — integration of all modules.
//
// Data flow (Equalizer mode):
//   I2sMicrophone --float samples--> SpectrumAnalyzer --band levels-->
//   BarVisualizer --FrameBuffer--> LedDriver (via MatrixLayout) --> WS2812B
//
// Every module lives in lib/ and is developed/tested on its own; this file
// only wires them together and owns the main loop.
#include <Arduino.h>

#include "Debouncer.h"
#include "Graphics.h"
#include "I2sMicrophone.h"
#include "LedDriver.h"
#include "MatrixLayout.h"
#include "ModeManager.h"
#include "OtaService.h"
#include "SpectrumAnalyzer.h"
#include "Visualizer.h"
#include "WifiConnection.h"
#include "config.h"
#include "secrets_loader.h"

namespace {

MatrixLayoutConfig makeLayoutConfig() {
  MatrixLayoutConfig c;
  c.panelWidth = cfg::PANEL_WIDTH;
  c.panelHeight = cfg::PANEL_HEIGHT;
  c.panelsX = cfg::PANELS_X;
  c.panelsY = cfg::PANELS_Y;
  c.serpentineInPanel = cfg::PANEL_SERPENTINE;
  c.serpentinePanels = cfg::PANEL_CHAIN_SERPENTINE;
  c.flipX = cfg::FLIP_X;
  c.flipY = cfg::FLIP_Y;
  return c;
}

SpectrumConfig makeSpectrumConfig() {
  SpectrumConfig c;
  c.fftSize = cfg::FFT_SIZE;
  c.sampleRate = cfg::SAMPLE_RATE;
  c.numBands = cfg::NUM_BANDS;
  c.minFreq = cfg::BAND_MIN_HZ;
  c.maxFreq = cfg::BAND_MAX_HZ;
  return c;
}

MatrixLayout layout(makeLayoutConfig());
FrameBuffer frame(layout.width(), layout.height());
LedDriver leds(layout);

I2sMicrophone mic;
SpectrumAnalyzer analyzer(makeSpectrumConfig());
BarVisualizer bars;
float samples[cfg::FFT_SIZE];

ModeManager modes(Mode::Equalizer);
Debouncer button(cfg::BUTTON_DEBOUNCE_MS, cfg::BUTTON_LONG_PRESS_MS);

WifiConnection wifi;
OtaService ota;
volatile float otaProgress = 0.0f;

uint32_t animFrame = 0;

void handleButton() {
  const bool pressed = digitalRead(cfg::PIN_BUTTON) == LOW;
  switch (button.update(pressed, millis())) {
    case Debouncer::Event::ShortPress:
      modes.next();
      break;
    case Debouncer::Event::LongPress:
      modes.set(Mode::Off);
      break;
    default:
      break;
  }
}

void renderEqualizer() {
  if (!mic.started()) {
    patterns::progressBar(frame, 1.0f, colors::Red);  // red line = mic error
    leds.show(frame);
    delay(50);
    return;
  }
  // Blocks ~FFT_SIZE / SAMPLE_RATE (32 ms) -> paces the loop at ~30 fps.
  if (mic.read(samples, cfg::FFT_SIZE) != cfg::FFT_SIZE) return;
  analyzer.process(samples);
  bars.render(analyzer.levels().data(), analyzer.levels().size(), frame);
  leds.show(frame);
}

void renderCurrentMode() {
  if (modes.consumeChanged()) {
    Serial.printf("[mode] %s\n", ModeManager::name(modes.mode()));
    bars.reset();
    animFrame = 0;
  }

  if (modes.activity() == Activity::OtaUpdate) {
    patterns::progressBar(frame, otaProgress, colors::Blue);
    leds.show(frame);
    return;
  }

  switch (modes.mode()) {
    case Mode::Equalizer:
      renderEqualizer();
      break;
    case Mode::Rainbow:
      patterns::rainbow(frame, animFrame++);
      leds.show(frame);
      delay(20);
      break;
    case Mode::PanelTest:
      patterns::panelIdentify(frame, cfg::PANEL_WIDTH, cfg::PANEL_HEIGHT);
      leds.show(frame);
      delay(50);
      break;
    case Mode::Off:
    default:
      frame.clear();
      leds.show(frame);
      delay(50);
      break;
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== LED Matrix Equalizer ===");

  pinMode(cfg::PIN_BUTTON, INPUT_PULLUP);

  if (!leds.begin<cfg::PIN_LED_DATA>(cfg::LED_BRIGHTNESS, cfg::LED_MAX_MILLIAMPS))
    Serial.println("[led] init FAILED");

  I2sMicConfig micCfg;
  micCfg.pinSck = cfg::PIN_I2S_SCK;
  micCfg.pinWs = cfg::PIN_I2S_WS;
  micCfg.pinSd = cfg::PIN_I2S_SD;
  micCfg.sampleRate = cfg::SAMPLE_RATE;
  micCfg.rightChannel = cfg::MIC_RIGHT_CHANNEL;
  if (!mic.begin(micCfg)) Serial.println("[mic] init FAILED");
  if (!analyzer.begin()) Serial.println("[dsp] analyzer config invalid");

  WifiConfig wifiCfg;
  wifiCfg.ssid = WIFI_SSID;
  wifiCfg.password = WIFI_PASSWORD;
  wifiCfg.hostname = cfg::HOSTNAME;
  wifiCfg.connectTimeoutMs = cfg::WIFI_CONNECT_TIMEOUT_MS;
  wifi.begin(wifiCfg);  // non-blocking; display starts immediately

  OtaCallbacks otaCb;
  otaCb.onStart = []() {
    otaProgress = 0.0f;
    modes.setOtaActive(true);
    mic.end();  // free CPU/DMA while flashing
  };
  otaCb.onProgress = [](float p) {
    otaProgress = p;
    renderCurrentMode();  // ArduinoOTA blocks loop() during upload
  };
  otaCb.onEnd = [](bool ok) {
    modes.setOtaActive(false);
    if (!ok) ESP.restart();  // restore a clean state after a failed upload
  };
  ota.begin(cfg::HOSTNAME, OTA_PASSWORD, otaCb);
}

void loop() {
  wifi.loop();
  ota.handle();
  handleButton();
  renderCurrentMode();
}
