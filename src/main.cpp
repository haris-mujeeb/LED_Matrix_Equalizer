// LED Matrix Equalizer — integration of all modules.
//
// Modes (ModeManager), each with its own list of effects (lib/Effects):
//   Music     : I2sMicrophone -> SpectrumAnalyzer -> music effect
//   Animation : self-running RGB animations
//   Off
// Every effect draws into a FrameBuffer; LedDriver maps it onto the panels.
//
// Control: BOOT button, text commands over USB serial, and a web page /
// HTTP API over Wi-Fi. Serial and web both go through CommandProcessor.
//
// Every module lives in lib/ and is developed/tested on its own; this file
// only wires them together and owns the main loop.
#include <Arduino.h>

#include "AnimationEffects.h"
#include "CommandProcessor.h"
#include "Debouncer.h"
#include "Graphics.h"
#include "I2sMicrophone.h"
#include "ImageEffect.h"
#include "LedDriver.h"
#include "MatrixLayout.h"
#include "ModeManager.h"
#include "MusicEffects.h"
#include "OtaService.h"
#include "SpectrumAnalyzer.h"
#include "StatusLed.h"
#include "Visualizer.h"
#include "WebControl.h"
#include "WifiConnection.h"
#include "config.h"
#include "image_data.h" // generated from $LEDEQ_IMAGE by tools/pio_image_hook.py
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
  c.panelFlipX = cfg::PANEL_FLIP_X;
  c.panelFlipY = cfg::PANEL_FLIP_Y;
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
float samples[cfg::FFT_SIZE];

// ---- Effects (order = order in the button cycle and on the web page) -------
BarsEffect fxBars;
MirrorEffect fxMirror;
WaterfallEffect fxWaterfall;
PulseEffect fxPulse;
Effect *const musicEffects[] = {&fxBars, &fxMirror, &fxWaterfall, &fxPulse};

// The image from include/image_data.h (default: resource/square-crop.jpg).
ImageEffect fxImage("image", ImageEffect::Overlay::None, image_data::RGBA,
                    image_data::WIDTH, image_data::HEIGHT);
ImageEffect fxImageWave("image-wave", ImageEffect::Overlay::Wave,
                        image_data::RGBA, image_data::WIDTH,
                        image_data::HEIGHT);
ImageEffect fxImageRipple("image-ripple", ImageEffect::Overlay::Ripple,
                          image_data::RGBA, image_data::WIDTH,
                          image_data::HEIGHT);

RainbowEffect fxRainbow;
PlasmaEffect fxPlasma;
FireEffect fxFire;
TwinkleEffect fxTwinkle;
RainEffect fxRain;
PanelTestEffect fxPanelTest(cfg::PANEL_WIDTH, cfg::PANEL_HEIGHT);
Effect *const animationEffects[] = {&fxImage,   &fxImageRipple, &fxImageWave,
                                    &fxRainbow, &fxPlasma,      &fxFire,
                                    &fxTwinkle, &fxRain,        &fxPanelTest};

constexpr uint8_t kNumMusic = sizeof(musicEffects) / sizeof(musicEffects[0]);
constexpr uint8_t kNumAnimation =
    sizeof(animationEffects) / sizeof(animationEffects[0]);
const char *musicNames[kNumMusic];
const char *animationNames[kNumAnimation];

ModeManager modes(static_cast<Mode>(cfg::BOOT_MODE), cfg::LED_BRIGHTNESS,
                  cfg::DEFAULT_SPEED);
CommandProcessor commands(modes);
LineReader serialLine;
Debouncer button(cfg::BUTTON_DEBOUNCE_MS, cfg::BUTTON_LONG_PRESS_MS);

WifiConnection wifi;
OtaService ota;
WebControl web;
volatile float otaProgress = 0.0f;

uint32_t effectFrame = 0;

StatusLed statusLed;
uint8_t errorCode = 0; // first init failure (cfg::ERR_*), 0 = none

void reportError(uint8_t code, const char *msg) {
  Serial.printf("%s (status LED: %u blinks)\n", msg, code);
  if (errorCode == 0)
    errorCode = code; // keep the first (root) cause
}

void writeStatusLed(bool on) {
  digitalWrite(cfg::PIN_STATUS_LED,
               (on != cfg::STATUS_LED_ACTIVE_LOW) ? HIGH : LOW);
}

void updateStatusLed() {
  const uint32_t now = millis();
  if (errorCode != 0)
    statusLed.setState(StatusState::Error, now, errorCode);
  else if (modes.otaActive())
    statusLed.setState(StatusState::Ota, now);
  else if (wifi.connected())
    statusLed.setState(StatusState::Ok, now);
  else
    statusLed.setState(StatusState::Offline, now);
  writeStatusLed(statusLed.isOn(now));
}

Effect *currentEffect() {
  const uint8_t i = modes.effect();
  switch (modes.mode()) {
  case Mode::Music:
    return i < kNumMusic ? musicEffects[i] : nullptr;
  case Mode::Animation:
    return i < kNumAnimation ? animationEffects[i] : nullptr;
  default:
    return nullptr;
  }
}

// Short press: next effect (or wake up from Off). Long press: next mode.
void handleButton() {
  const bool pressed = digitalRead(cfg::PIN_BUTTON) == LOW;
  switch (button.update(pressed, millis())) {
  case Debouncer::Event::ShortPress:
    if (modes.mode() == Mode::Off)
      modes.next();
    else
      modes.nextEffect();
    break;
  case Debouncer::Event::LongPress:
    modes.next();
    break;
  default:
    break;
  }
}

// Text commands over USB serial (any terminal at 115200, line ending LF/CR).
void handleSerial() {
  while (Serial.available() > 0) {
    if (serialLine.feed(static_cast<char>(Serial.read())))
      Serial.println(commands.execute(serialLine.line()).c_str());
  }
}

void renderEffect(Effect &fx, const float *levels, size_t numLevels) {
  EffectContext ctx;
  ctx.frame = effectFrame++;
  ctx.speed = modes.speed();
  ctx.levels = levels;
  ctx.numLevels = numLevels;
  fx.render(frame, ctx);
  leds.show(frame);
}

void renderMusic(Effect &fx) {
  if (!mic.started()) {
    patterns::progressBar(frame, 1.0f, colors::Red); // red line = mic error
    leds.show(frame);
    delay(50);
    return;
  }
  // Blocks ~FFT_SIZE / SAMPLE_RATE (32 ms) -> paces the loop at ~30 fps.
  if (mic.read(samples, cfg::FFT_SIZE) != cfg::FFT_SIZE)
    return;
  analyzer.process(samples);
  renderEffect(fx, analyzer.levels().data(), analyzer.levels().size());
}

void renderCurrentMode() {
  if (modes.consumeChanged()) {
    Serial.printf("[mode] %s %s\n", ModeManager::name(modes.mode()),
                  modes.effectName());
    if (Effect *fx = currentEffect())
      fx->reset();
    effectFrame = 0;
  }
  if (leds.brightness() != modes.brightness())
    leds.setBrightness(modes.brightness());

  if (modes.activity() == Activity::OtaUpdate) {
    patterns::progressBar(frame, otaProgress, colors::Blue);
    leds.show(frame);
    return;
  }

  Effect *fx = currentEffect();
  if (fx && modes.mode() == Mode::Music) {
    renderMusic(*fx);
  } else if (fx) {
    renderEffect(*fx, nullptr, 0);
    delay(cfg::ANIMATION_FRAME_MS);
  } else { // Off
    frame.clear();
    leds.show(frame);
    delay(50);
  }
}

} // namespace

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== LED Matrix Equalizer ===");

  pinMode(cfg::PIN_STATUS_LED, OUTPUT);
  writeStatusLed(true); // solid on while booting
  pinMode(cfg::PIN_BUTTON, INPUT_PULLUP);

  for (uint8_t i = 0; i < kNumMusic; ++i)
    musicNames[i] = musicEffects[i]->name();
  for (uint8_t i = 0; i < kNumAnimation; ++i)
    animationNames[i] = animationEffects[i]->name();
  modes.setEffects(Mode::Music, musicNames, kNumMusic);
  modes.setEffects(Mode::Animation, animationNames, kNumAnimation);

  if (!leds.begin<cfg::PIN_LED_DATA>(cfg::LED_BRIGHTNESS,
                                     cfg::LED_MAX_MILLIAMPS))
    reportError(cfg::ERR_LED_INIT, "[led] init FAILED");

  I2sMicConfig micCfg;
  micCfg.pinSck = cfg::PIN_I2S_SCK;
  micCfg.pinWs = cfg::PIN_I2S_WS;
  micCfg.pinSd = cfg::PIN_I2S_SD;
  micCfg.sampleRate = cfg::SAMPLE_RATE;
  micCfg.rightChannel = cfg::MIC_RIGHT_CHANNEL;
  if (!mic.begin(micCfg))
    reportError(cfg::ERR_MIC_INIT, "[mic] init FAILED");
  if (!analyzer.begin())
    reportError(cfg::ERR_DSP_CONFIG, "[dsp] analyzer config invalid");

  WifiConfig wifiCfg;
  wifiCfg.ssid = WIFI_SSID;
  wifiCfg.password = WIFI_PASSWORD;
  wifiCfg.hostname = cfg::HOSTNAME;
  wifiCfg.connectTimeoutMs = cfg::WIFI_CONNECT_TIMEOUT_MS;
  wifi.begin(wifiCfg); // non-blocking; display starts immediately

  OtaCallbacks otaCb;
  otaCb.onStart = []() {
    otaProgress = 0.0f;
    modes.setOtaActive(true);
    mic.end(); // free CPU/DMA while flashing
  };
  otaCb.onProgress = [](float p) {
    otaProgress = p;
    renderCurrentMode(); // ArduinoOTA blocks loop() during upload
    updateStatusLed();
  };
  otaCb.onEnd = [](bool ok) {
    modes.setOtaActive(false);
    if (!ok)
      ESP.restart(); // restore a clean state after a failed upload
  };
  ota.begin(cfg::HOSTNAME, OTA_PASSWORD, otaCb);

  web.begin(
      cfg::WEB_PORT,
      [](const String &line) {
        return String(commands.execute(line.c_str()).c_str());
      },
      []() { return String(commands.statusJson().c_str()); });

  Serial.println("Type 'help' for commands. Current: " +
                 String(commands.statusText().c_str()));
}

void loop() {
  wifi.loop();
  ota.handle();
  web.handle(wifi.connected());
  handleSerial();
  handleButton();
  renderCurrentMode();
  updateStatusLed();
}
