#pragma once
#include <stddef.h>

#include <vector>

struct SpectrumConfig {
  size_t fftSize = 512;        // must be a power of two
  float sampleRate = 16000.0f;
  size_t numBands = 32;
  float minFreq = 60.0f;       // lower edge of first band (Hz)
  float maxFreq = 8000.0f;     // upper edge of last band (Hz), clamped to Nyquist
  // Level mapping: a band at `topDb` shows full height, `rangeDb` below shows 0.
  float rangeDb = 45.0f;
  float minTopDb = -40.0f;     // AGC never lowers the top below this (dBFS)
  float agcReleaseDb = 0.05f;  // how fast the AGC top falls per frame (dB)
  // Bar smoothing (0..1, 1 = instant).
  float attack = 0.7f;
  float decay = 0.2f;
};

// Turns a block of audio samples (floats, full scale = 1.0) into `numBands`
// logarithmically spaced levels in 0..1, ready to draw.
class SpectrumAnalyzer {
 public:
  explicit SpectrumAnalyzer(const SpectrumConfig& cfg = SpectrumConfig());

  // Allocates buffers and computes band edges. False on invalid config.
  bool begin();

  // `samples` must contain cfg.fftSize values.
  void process(const float* samples);

  const std::vector<float>& levels() const { return levels_; }     // smoothed 0..1
  const std::vector<float>& bandDb() const { return bandDb_; }     // raw dBFS per band
  size_t bandStartBin(size_t band) const { return bandStart_[band]; }
  size_t bandEndBin(size_t band) const { return bandEnd_[band]; }  // exclusive
  float binFrequency(size_t bin) const;
  float agcTopDb() const { return topDb_; }
  const SpectrumConfig& config() const { return cfg_; }

 private:
  SpectrumConfig cfg_;
  std::vector<float> re_, im_;
  std::vector<size_t> bandStart_, bandEnd_;
  std::vector<float> bandDb_, levels_;
  float windowGain_ = 0.5f;
  float topDb_ = -40.0f;
};
