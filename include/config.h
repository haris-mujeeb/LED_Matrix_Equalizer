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
constexpr uint8_t PANELS_X = 4;  // 4x1 -> 32x8 display (one column per band)
constexpr uint8_t PANELS_Y = 1;  // set PANELS_X=2, PANELS_Y=2 for a 16x16 square

// Wiring inside each panel: false = every row starts on the left (most 8x8
// WS2812B-64 boards), true = rows zig-zag.
constexpr bool PANEL_SERPENTINE = false;
// Panel chain: true if a 2D arrangement of panels zig-zags row by row.
constexpr bool PANEL_CHAIN_SERPENTINE = false;
constexpr bool FLIP_X = false;
constexpr bool FLIP_Y = false;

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

// ---- Network --------------------------------------------------------------
constexpr const char* HOSTNAME = "ledeq";  // -> ledeq.local for OTA
constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 15000;

}  // namespace cfg
