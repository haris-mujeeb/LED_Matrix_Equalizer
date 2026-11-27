#include "SpectrumAnalyzer.h"

#include <math.h>

#include "Fft.h"

SpectrumAnalyzer::SpectrumAnalyzer(const SpectrumConfig& cfg) : cfg_(cfg) {}

float SpectrumAnalyzer::binFrequency(size_t bin) const {
  return static_cast<float>(bin) * cfg_.sampleRate / static_cast<float>(cfg_.fftSize);
}

bool SpectrumAnalyzer::begin() {
  if (!dsp::isPowerOfTwo(cfg_.fftSize) || cfg_.fftSize < 8) return false;
  if (cfg_.numBands == 0 || cfg_.sampleRate <= 0.0f) return false;
  const float nyquist = cfg_.sampleRate / 2.0f;
  if (cfg_.maxFreq > nyquist) cfg_.maxFreq = nyquist;
  if (cfg_.minFreq <= 0.0f || cfg_.minFreq >= cfg_.maxFreq) return false;

  const size_t maxBin = cfg_.fftSize / 2;  // exclusive upper bound (Nyquist)
  const float binHz = cfg_.sampleRate / static_cast<float>(cfg_.fftSize);
  size_t firstBin = static_cast<size_t>(lroundf(cfg_.minFreq / binHz));
  if (firstBin < 1) firstBin = 1;  // never use the DC bin
  if (firstBin + cfg_.numBands > maxBin) return false;

  re_.assign(cfg_.fftSize, 0.0f);
  im_.assign(cfg_.fftSize, 0.0f);
  bandStart_.assign(cfg_.numBands, 0);
  bandEnd_.assign(cfg_.numBands, 0);
  bandDb_.assign(cfg_.numBands, -120.0f);
  levels_.assign(cfg_.numBands, 0.0f);
  topDb_ = cfg_.minTopDb;

  // Log-spaced edges; every band gets >= 1 bin and bands never overlap.
  const float ratio = cfg_.maxFreq / cfg_.minFreq;
  size_t prevEnd = firstBin;
  for (size_t b = 0; b < cfg_.numBands; ++b) {
    const float hiHz =
        cfg_.minFreq * powf(ratio, static_cast<float>(b + 1) / static_cast<float>(cfg_.numBands));
    const size_t start = prevEnd;
    size_t end = static_cast<size_t>(lroundf(hiHz / binHz));
    const size_t bandsLeft = cfg_.numBands - b - 1;
    if (end <= start) end = start + 1;
    if (end > maxBin - bandsLeft) end = maxBin - bandsLeft;  // leave room for the rest
    bandStart_[b] = start;
    bandEnd_[b] = end;
    prevEnd = end;
  }
  return true;
}

void SpectrumAnalyzer::process(const float* samples) {
  const size_t n = cfg_.fftSize;
  if (re_.size() != n) return;  // begin() not called / failed

  // Remove DC offset, window, transform.
  float mean = 0.0f;
  for (size_t i = 0; i < n; ++i) mean += samples[i];
  mean /= static_cast<float>(n);
  for (size_t i = 0; i < n; ++i) {
    re_[i] = samples[i] - mean;
    im_[i] = 0.0f;
  }
  windowGain_ = dsp::applyHann(re_.data(), n);
  dsp::fft(re_.data(), im_.data(), n);

  // Scale so a full-scale sine reads ~0 dBFS in its bin.
  const float scale = 2.0f / (static_cast<float>(n) * windowGain_);
  float frameMaxDb = -120.0f;
  for (size_t b = 0; b < cfg_.numBands; ++b) {
    float peak = 0.0f;
    for (size_t k = bandStart_[b]; k < bandEnd_[b]; ++k) {
      const float mag = sqrtf(re_[k] * re_[k] + im_[k] * im_[k]) * scale;
      if (mag > peak) peak = mag;
    }
    const float db = peak > 1e-6f ? 20.0f * log10f(peak) : -120.0f;
    bandDb_[b] = db;
    if (db > frameMaxDb) frameMaxDb = db;
  }

  // Automatic gain: jump up instantly, release slowly, never below minTopDb.
  topDb_ -= cfg_.agcReleaseDb;
  if (frameMaxDb > topDb_) topDb_ = frameMaxDb;
  if (topDb_ < cfg_.minTopDb) topDb_ = cfg_.minTopDb;

  const float bottomDb = topDb_ - cfg_.rangeDb;
  for (size_t b = 0; b < cfg_.numBands; ++b) {
    float target = (bandDb_[b] - bottomDb) / cfg_.rangeDb;
    if (target < 0.0f) target = 0.0f;
    if (target > 1.0f) target = 1.0f;
    const float k = target > levels_[b] ? cfg_.attack : cfg_.decay;
    levels_[b] += (target - levels_[b]) * k;
  }
}
