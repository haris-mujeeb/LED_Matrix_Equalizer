#pragma once
#include <stddef.h>
#include <stdint.h>

namespace dsp {

bool isPowerOfTwo(size_t n);

// In-place iterative radix-2 complex FFT. Returns false if n is not a power of 2.
bool fft(float* re, float* im, size_t n);

// Multiplies data by a Hann window. Returns the window's coherent gain (mean).
float applyHann(float* data, size_t n);

// INMP441 delivers 24-bit two's-complement samples left-aligned in a 32-bit
// I2S slot. Converts one raw slot to a float in [-1, 1).
inline float inmp441ToFloat(int32_t raw) {
  return static_cast<float>(raw >> 8) / 8388608.0f;
}

}  // namespace dsp
