#pragma once
// ---------------------------------------------------------------------------
// Hardware + tuning configuration. Only src/main.cpp and the embedded tests
// include this file; the libraries in lib/ receive values via their config
// structs so they stay independent and host-testable.
// ---------------------------------------------------------------------------
#include <stdint.h>

namespace cfg {

// ---- LED matrix: 4x WS2812B 8x8 panels ------------------------------------
constexpr uint8_t PIN_LED_DATA = 7;

constexpr uint8_t PANEL_WIDTH = 8;
constexpr uint8_t PANEL_HEIGHT = 8;
// 2x2 -> 16x16 display. Chain order: 1 = top-left, 2 = top-right,
// 3 = bottom-left, 4 = bottom-right. (4x1 -> 32x8: PANELS_X=4, PANELS_Y=1)
constexpr uint8_t PANELS_X = 2;
constexpr uint8_t PANELS_Y = 2;

// Wiring inside each panel: false = every row starts on the left (most 8x8
// WS2812B-64 boards), true = rows zig-zag.
constexpr bool PANEL_SERPENTINE = false;
// Panel chain: true if a 2D arrangement of panels zig-zags row by row.
constexpr bool PANEL_CHAIN_SERPENTINE = false;
constexpr bool FLIP_X = false;  // mirror the whole display
constexpr bool FLIP_Y = false;
// Mirror inside each panel. Our panels start at the bottom-right LED and run
// right-to-left, bottom-to-top (panel rotated 180 deg) -> both true.
constexpr bool PANEL_FLIP_X = true;
constexpr bool PANEL_FLIP_Y = true;

constexpr uint8_t LED_BRIGHTNESS = 40;        // 0..255, keep low while testing
constexpr uint32_t LED_MAX_MILLIAMPS = 1500;  // FastLED power limiter (5V)

// ---- INMP441 I2S microphone -----------------------------------------------
constexpr int PIN_I2S_SCK = 4;  // INMP441 SCK
constexpr int PIN_I2S_WS = 5;   // INMP441 WS
constexpr int PIN_I2S_SD = 6;   // INMP441 SD
// INMP441 L/R pin tied to GND -> left channel.
constexpr bool MIC_RIGHT_CHANNEL = false;

constexpr uint32_t SAMPLE_RATE = 16000;  // Hz -> spectrum up to 8 kHz
constexpr uint16_t FFT_SIZE = 512;       // 32 ms per frame, 31.25 Hz/bin
constexpr uint8_t NUM_BANDS = 32;        // one per column on a 32x8 display
constexpr float BAND_MIN_HZ = 60.0f;
constexpr float BAND_MAX_HZ = 8000.0f;

// ---- User input -----------------------------------------------------------
constexpr uint8_t PIN_BUTTON = 9;  // on-board BOOT button, active low
constexpr uint32_t BUTTON_DEBOUNCE_MS = 30;
constexpr uint32_t BUTTON_LONG_PRESS_MS = 1000;

// ---- On-board status LED (blue LED on the ESP32-C3 Super Mini) ------------
// GPIO 8 is a strapping pin, but the board already wires its LED there with a
// pull-up, so driving it after boot is safe. Patterns: see lib/StatusLed.
constexpr uint8_t PIN_STATUS_LED = 8;
constexpr bool STATUS_LED_ACTIVE_LOW = true;  // Super Mini: LOW = LED on

// Error codes = number of blinks on the status LED.
constexpr uint8_t ERR_LED_INIT = 1;     // FastLED / LED driver failed to start
constexpr uint8_t ERR_MIC_INIT = 2;     // INMP441 / I2S failed to start
constexpr uint8_t ERR_DSP_CONFIG = 3;   // SpectrumAnalyzer config invalid

// ---- Modes / effects --------------------------------------------------------
// 0 = Music (microphone), 1 = Animation, 2 = Off. Animation shows something
// even without a microphone wired.
constexpr uint8_t BOOT_MODE = 1;
constexpr uint8_t DEFAULT_SPEED = 5;           // 1..10
constexpr uint32_t ANIMATION_FRAME_MS = 20;    // ~50 fps for animations

// ---- Network --------------------------------------------------------------
constexpr const char* HOSTNAME = "ledeq";  // -> ledeq.local for OTA and the web page
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;
constexpr uint16_t WEB_PORT = 80;          // control page: http://ledeq.local/

}  // namespace cfg
