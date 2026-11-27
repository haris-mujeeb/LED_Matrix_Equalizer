# LED Matrix Equalizer

An audio spectrum equalizer on four WS2812B 8×8 panels (256 LEDs), driven by an
ESP32-C3 mini with an INMP441 I2S microphone. After the first USB flash, you
update the firmware over Wi-Fi (OTA).

The code is split into small libraries in `lib/`. You can build and test each
one on its own, and `src/main.cpp` connects them. Pure-logic modules have no
hardware dependencies, so their unit tests run on your PC in seconds.

---

## Hardware

| Part | Qty | Notes |
|---|---|---|
| ESP32-C3 mini (Super Mini / Lolin C3 Mini) | 1 | `board = esp32-c3-devkitm-1` (switch to `lolin_c3_mini` if that's your board) |
| WS2812B-64 8×8 RGB panel | 4 | Chained DOUT → DIN |
| INMP441 I2S MEMS microphone | 1 | 3.3 V only |
| 5 V power supply | 1 | **≥ 3 A recommended** (see power notes) |
| 330–470 Ω resistor | 1 | In series with LED data line |
| 1000 µF capacitor | 1 | Across 5 V / GND at the first panel |

### Wiring (default pins, set in `include/config.h`)

| Signal | ESP32-C3 GPIO | Connects to |
|---|---|---|
| LED data | **GPIO 7** | Panel 1 DIN (through 330 Ω) |
| I2S SCK (BCLK) | **GPIO 4** | INMP441 SCK |
| I2S WS (LRCLK) | **GPIO 5** | INMP441 WS |
| I2S SD (data) | **GPIO 6** | INMP441 SD |
| Mode button | **GPIO 9** | On-board BOOT button (active low) |
| — | 3V3 | INMP441 VDD |
| — | GND | INMP441 GND **and** L/R (→ left channel) |
| — | GND | Panel GND (common ground with ESP32 is mandatory) |

Panel layout by default: 4 panels in a row → **32 × 8** display (one column per
frequency band). For a 16 × 16 square, set `PANELS_X = 2`, `PANELS_Y = 2`.

GPIOs 2, 8 and 9 are strapping pins on the C3. Don't put the LED data line or
the mic on them.

### Power notes
- 256 LEDs at full white draw up to **~15 A**. FastLED's limiter caps the
  current at `LED_MAX_MILLIAMPS` (1.5 A by default). Raise it only if your
  supply can deliver it.
- Feed 5 V into the panels directly, not through the ESP32 board. If you chain
  all four panels, inject power at both ends.
- WS2812B logic-high is 0.7 × VDD = 3.5 V at 5 V, so the 3.3 V data line is
  marginal. If the LEDs flicker, add a level shifter (74AHCT125) or power the
  first LED from about 4.3 V (5 V through a diode).

---

## Project structure

```
LED_Matrix_Equalizer/
├── platformio.ini          envs: esp32c3 (USB), esp32c3_ota (Wi-Fi), native (PC tests)
├── include/
│   ├── config.h            all pins, panel layout, audio + tuning constants
│   ├── secrets.example.h   copy → secrets.h (git-ignored) with Wi-Fi + OTA password
│   └── secrets_loader.h    falls back to the example so the project always compiles
├── src/main.cpp            integration only: wires modules together, main loop
├── lib/
│   ├── MatrixLayout/       (x,y) → LED index for tiled/serpentine panels     [pure]
│   ├── Graphics/           Rgb, HSV, FrameBuffer                             [pure]
│   ├── AudioDsp/           FFT, Hann window, INMP441 conversion, SpectrumAnalyzer [pure]
│   ├── Visualizer/         equalizer bars + peak dots, rainbow, test/progress patterns [pure]
│   ├── ModeManager/        mode state machine + OTA override                 [pure]
│   ├── Button/             debouncer, short/long press                      [pure]
│   ├── LedDriver/          FrameBuffer → FastLED → WS2812B                  [hardware]
│   ├── I2sMicrophone/      INMP441 over I2S (IDF 4.x and 5.x APIs)           [hardware]
│   └── Connectivity/       Wi-Fi with auto-reconnect + ArduinoOTA          [hardware]
└── test/
    ├── native/             host unit tests (Unity) – one folder per pure module
    └── embedded/           on-device tests – one per hardware block + full pipeline
```

### Data flow

```
 INMP441 ──I2S──▶ I2sMicrophone ──float[512]──▶ SpectrumAnalyzer ──levels[32] 0..1──┐
                                                                                    ▼
 WS2812B ◀── LedDriver ◀── MatrixLayout (x,y→index) ◀── FrameBuffer ◀── BarVisualizer

 BOOT button ─▶ Debouncer ─▶ ModeManager ─▶ main loop picks: Equalizer / Rainbow / PanelTest / Off
 Wi-Fi ─▶ WifiConnection ─▶ OtaService ─▶ ModeManager.setOtaActive() → blue progress bar
```

**Rule for modularity:** only `src/main.cpp` and `test/embedded/*` include
`config.h`. Libraries receive their settings through config structs
(`MatrixLayoutConfig`, `SpectrumConfig`, `I2sMicConfig`, …), so each one can be
reused and tested on its own.

---

## Getting started

```bash
cd LED_Matrix_Equalizer
cp include/secrets.example.h include/secrets.h      # fill in Wi-Fi + OTA password

pio test -e native                                  # 1. logic tests on your PC
pio run  -e esp32c3 -t upload                       # 2. first flash over USB
pio device monitor                                  #    serial log @115200

export LEDEQ_OTA_PASSWORD=<same as OTA_PASSWORD>   # 3. all later flashes over Wi-Fi
pio run  -e esp32c3_ota -t upload
```

If `ledeq.local` doesn't resolve (mDNS is blocked on some networks or on
Windows without Bonjour), use the device IP printed on the serial monitor:
`pio run -e esp32c3_ota -t upload --upload-port 192.168.x.y`.

### Running tests

| Command | What it does |
|---|---|
| `pio test -e native` | All host tests (no hardware) |
| `pio test -e native -f native/test_audio_dsp` | One module |
| `pio test -e esp32c3 -f embedded/test_led_matrix` | Flash + run LED test on the board |
| `pio test -e esp32c3 -f embedded/test_microphone` | Mic test (make noise when asked) |
| `pio test -e esp32c3 -f embedded/test_wifi_ota` | Wi-Fi + 60 s OTA window |
| `pio test -e esp32c3 -f embedded/test_equalizer_pipeline` | Full mic→LED chain, reports fps |
| `pio test -e esp32c3 --without-uploading --without-testing` | Compile-check all embedded tests |

### Controls

- **Short press on BOOT:** next mode (Equalizer → Rainbow → PanelTest → Off).
- **Long press (1 s):** Off.
- **During OTA:** a blue progress bar overrides whatever mode is running.

---

## Current status

| Item | Status |
|---|---|
| Project skeleton, all modules, `main.cpp` integration | ✅ written |
| Native unit tests | ✅ **38/38 passing** (`pio test -e native`) |
| Firmware build `esp32c3` | ✅ compiles: RAM 14 %, Flash 62 % of one OTA slot |
| Embedded tests | ✅ compile; ⬜ not yet run on hardware |
| Anything on real hardware | ⬜ not yet verified |

FastLED is pinned to **3.7.8** because 3.10.x fails to link with Arduino core
2.0.x on the ESP32-C3.

---

## Task list

Work through the phases in order. Each module has its own tests, so you can
finish one before touching the next. Phase 7 is the only integration phase.

### Phase 0: Setup
- [x] PlatformIO project with `esp32c3`, `esp32c3_ota` and `native` envs
- [x] Modular `lib/` structure + `config.h` + secrets handling
- [ ] Confirm the exact board (Super Mini vs Lolin C3 Mini) and set `board =` accordingly
- [ ] `cp include/secrets.example.h include/secrets.h` and fill it in
- [ ] `git init` and make the first commit (`secrets.h` is already git-ignored)
- [ ] First USB flash; confirm the serial log shows `=== LED Matrix Equalizer ===`

### Phase 1: LED matrix (`MatrixLayout`, `Graphics`, `LedDriver`)
- [x] XY → index mapping (progressive/serpentine panels, panel chains, flips) + tests
- [x] FrameBuffer + HSV + tests
- [x] FastLED driver with power limit
- [ ] Wire one panel, run `embedded/test_led_matrix`, then chain all 4
- [ ] **Chain order:** in `test_physical_chain_order`, panels must light left → right
- [ ] **Orientation:** the white dot walks left → right along the **top** row. If not, set `FLIP_X`/`FLIP_Y`/`PANEL_SERPENTINE` in `config.h`
- [ ] Verify there's no flicker at full brightness on the real supply; add a level shifter if needed
- [ ] Choose the final `LED_BRIGHTNESS` and `LED_MAX_MILLIAMPS` for your PSU
- [ ] (Optional) Gamma correction table in `LedDriver::show()` for smoother low levels

### Phase 2: Microphone (`I2sMicrophone`)
- [x] I2S driver (legacy IDF 4.4 API, plus an IDF 5 branch)
- [x] INMP441 24-bit → float conversion + test
- [ ] Wire the INMP441 and run `embedded/test_microphone`
- [ ] `test_signal_is_alive` passes. If samples are constant, swap `MIC_RIGHT_CHANNEL` or check the L/R pin
- [ ] `test_sample_rate`: 16 000 samples in about 1000 ms
- [ ] `test_loudness_report`: clapping raises the level by more than 10 dB
- [ ] Record the noise-floor dBFS reading in silence. It's used to tune `minTopDb` in Phase 3

### Phase 3: Audio analysis (`AudioDsp`)
- [x] Radix-2 FFT, Hann window, DC removal
- [x] Log-spaced band edges (60 Hz – 8 kHz, 32 bands, ≥ 1 bin each)
- [x] dB scaling, AGC, attack/decay smoothing
- [x] Host tests: impulse, tone → correct band, silence → 0, DC ignored, decay
- [ ] Measure FFT time on the device (`test_spectrum_on_device` prints it; target < 15 ms)
- [ ] Tune `rangeDb`, `minTopDb`, `attack` and `decay` on real music
- [ ] (Optional) Per-band gain or pink-noise tilt so the treble bands aren't always low
- [ ] (Optional) 50 % overlapping frames for a smoother display (~60 fps)
- [ ] (Optional) Replace with ESP-DSP or arduinoFFT if more speed is needed

### Phase 4: Visualization (`Visualizer`)
- [x] Bar renderer with green → red gradient, peak dots with hold and fall
- [x] Rainbow, panel-identify and progress-bar patterns + tests
- [ ] Look at it on real panels and adjust colours, peak hold and fall speed
- [ ] (Optional) More visualizer styles: mirrored bars, center-out, waterfall/spectrogram, VU meter
- [ ] (Optional) Colour palettes selectable at runtime

### Phase 5: Modes & input (`ModeManager`, `Button`)
- [x] Mode state machine with OTA override + tests
- [x] Debouncer with short and long press, millis() wraparound safe + tests
- [ ] Check the BOOT button on GPIO 9 cycles modes on hardware
- [ ] Save the last mode in NVS (`Preferences`) so it survives a reboot
- [ ] (Optional) Brightness control via long press, or a second button

### Phase 6: Connectivity & OTA (`Connectivity`)
- [x] Non-blocking Wi-Fi with auto-reconnect (the display keeps running offline)
- [x] ArduinoOTA with password, starts lazily once Wi-Fi is up
- [x] OTA progress callback → blue progress bar; mic is stopped during the update
- [x] `esp32c3_ota` env using espota + `LEDEQ_OTA_PASSWORD` env var
- [ ] Run `embedded/test_wifi_ota`; upload from a second terminal during the 60 s window
- [ ] Do a real OTA of the main firmware and confirm it reboots into the new build
- [ ] Test a failed or interrupted OTA (pull power, wrong password): the device must keep running the old firmware
- [ ] (Optional) Wi-Fi provisioning via an AP/captive portal instead of a hard-coded `secrets.h`
- [ ] (Optional) Web UI for mode, brightness and sensitivity, plus HTTP firmware upload

### Phase 7: Integration (`src/main.cpp`)
- [x] Everything wired together; the loop runs at ~30 fps, paced by the mic block (32 ms)
- [ ] Run `embedded/test_equalizer_pipeline`: fps > 25 and stable free heap
- [ ] Run the full firmware with Wi-Fi on. Check the LEDs don't glitch during Wi-Fi activity
- [ ] Soak test: run for 1 h+ and watch the serial log for resets or heap leaks
- [ ] OTA while the equalizer is running
- [ ] (Optional) Move audio and DSP into a FreeRTOS task so OTA and Wi-Fi never stall the display

### Phase 8: Finishing
- [ ] Enclosure / diffuser
- [ ] Final power wiring (fuse, injection points)
- [ ] Photos and a wiring diagram in this README
- [ ] Tag release v1.0

---

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Nothing on serial after flashing | Hold BOOT while plugging in USB; check that `ARDUINO_USB_CDC_ON_BOOT=1` is set |
| LEDs show random colours or flicker | Missing common GND, no series resistor, or 3.3 V data too weak → level shifter |
| Image mirrored or scrambled | Adjust `FLIP_X`/`FLIP_Y`/`PANEL_SERPENTINE`, re-run `test_led_matrix` |
| Mic reads all zeros | L/R pin floating or on the wrong side → tie it to GND and keep `MIC_RIGHT_CHANNEL=false` |
| Bars always full | `minTopDb` is too low for your mic's noise floor → raise it (e.g. -35) |
| `ledeq.local` not found | Use the IP with `--upload-port`; mDNS is blocked on the network |
| OTA "Authentication Failed" | `LEDEQ_OTA_PASSWORD` doesn't match `OTA_PASSWORD` in `secrets.h` |
