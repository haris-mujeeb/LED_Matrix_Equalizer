#include "Fft.h"

#include <math.h>

namespace dsp {

static constexpr float kPi = 3.14159265358979323846f;

bool isPowerOfTwo(size_t n) { return n != 0 && (n & (n - 1)) == 0; }

bool fft(float* re, float* im, size_t n) {
  if (!isPowerOfTwo(n) || n < 2) return false;

  // Bit-reversal permutation.
  for (size_t i = 1, j = 0; i < n; ++i) {
    size_t bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) {
      float t = re[i]; re[i] = re[j]; re[j] = t;
      t = im[i]; im[i] = im[j]; im[j] = t;
    }
  }

  // Butterflies.
  for (size_t len = 2; len <= n; len <<= 1) {
    const float ang = -2.0f * kPi / static_cast<float>(len);
    const float wRe = cosf(ang), wIm = sinf(ang);
    for (size_t i = 0; i < n; i += len) {
      float curRe = 1.0f, curIm = 0.0f;
      for (size_t k = 0; k < len / 2; ++k) {
        const size_t a = i + k, b = i + k + len / 2;
        const float tRe = re[b] * curRe - im[b] * curIm;
        const float tIm = re[b] * curIm + im[b] * curRe;
        re[b] = re[a] - tRe; im[b] = im[a] - tIm;
        re[a] += tRe;        im[a] += tIm;
        const float nRe = curRe * wRe - curIm * wIm;
        curIm = curRe * wIm + curIm * wRe;
        curRe = nRe;
      }
    }
  }
  return true;
}

float applyHann(float* data, size_t n) {
  if (n < 2) return 1.0f;
  float sum = 0.0f;
  for (size_t i = 0; i < n; ++i) {
    const float w = 0.5f * (1.0f - cosf(2.0f * kPi * i / static_cast<float>(n - 1)));
    data[i] *= w;
    sum += w;
  }
  return sum / static_cast<float>(n);
}

}  // namespace dsp
