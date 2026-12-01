#pragma once
#include <stddef.h>
#include <stdint.h>

#include "Graphics.h"

// Input for one rendered frame.
struct EffectContext {
  uint32_t frame = 0;             // frames since this effect was (re)started
  uint8_t speed = 5;              // 1..10, user-controlled
  const float* levels = nullptr;  // music effects: band levels 0..1
  size_t numLevels = 0;
};

// One selectable effect. Effects own whatever state they need (heat maps,
// trails, history) so they never depend on the frame buffer's old contents.
class Effect {
 public:
  virtual ~Effect() = default;
  virtual const char* name() const = 0;  // short lowercase id used in commands
  virtual void reset() {}                // called when the effect is (re)selected
  virtual void render(FrameBuffer& fb, const EffectContext& ctx) = 0;
};

// Small deterministic PRNG (xorshift32): no Arduino/libc dependency, and the
// same sequence on host and device, which keeps the tests reproducible.
class Rng {
 public:
  explicit Rng(uint32_t seed = 0x1234567u) : s_(seed ? seed : 1u) {}
  uint32_t next() {
    s_ ^= s_ << 13;
    s_ ^= s_ >> 17;
    s_ ^= s_ << 5;
    return s_;
  }
  uint32_t below(uint32_t n) { return n ? next() % n : 0; }  // 0..n-1
  void seed(uint32_t s) { s_ = s ? s : 1u; }

 private:
  uint32_t s_;
};

// How many simulation steps to run this frame so an effect advances at
// `speed / divisor` steps per frame on average (speed 1..10).
inline uint32_t stepsThisFrame(uint32_t frame, uint8_t speed, uint32_t divisor = 5) {
  const uint64_t f = frame;
  return static_cast<uint32_t>(((f + 1) * speed) / divisor - (f * speed) / divisor);
}
