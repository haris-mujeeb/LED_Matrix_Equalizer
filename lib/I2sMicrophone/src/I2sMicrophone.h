#pragma once
#include <Arduino.h>
#include <esp_idf_version.h>

#if ESP_IDF_VERSION_MAJOR >= 5
#include <driver/i2s_std.h>
#endif

struct I2sMicConfig {
  int pinSck = 4;
  int pinWs = 5;
  int pinSd = 6;
  uint32_t sampleRate = 16000;
  bool rightChannel = false;  // INMP441 L/R pin: GND = left, VDD = right
  uint8_t dmaBufCount = 4;
  uint16_t dmaBufLen = 256;   // samples per DMA buffer
};

class I2sMicrophone {
 public:
  bool begin(const I2sMicConfig& cfg);
  void end();
  bool started() const { return started_; }

  // Blocks until `count` samples are read or the timeout expires.
  // Writes floats in [-1, 1) and returns the number of samples written.
  size_t read(float* out, size_t count, uint32_t timeoutMs = 100);

 private:
  static constexpr size_t kChunk = 128;
  int32_t raw_[kChunk];
  bool started_ = false;
#if ESP_IDF_VERSION_MAJOR >= 5
  i2s_chan_handle_t rx_ = nullptr;
#endif
};
