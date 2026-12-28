#include "Engine/QuadLFO.h"

#include <cmath>

namespace reverb {

void QuadLFO::prepare(double sampleRate) noexcept {
  sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
  reset();
}

void QuadLFO::reset() noexcept { phase_ = 0.0f; }

void QuadLFO::setRate(float hz) noexcept { rateHz_ = hz; }

QuadLFOOutputs QuadLFO::next() noexcept {
  constexpr float kTwoPi = 6.283185307179586f;
  const float angle = kTwoPi * phase_;
  QuadLFOOutputs out;
  out.s = std::sin(angle);
  out.c = std::cos(angle);
  out.ns = -out.s;
  out.nc = -out.c;

  phase_ += rateHz_ / static_cast<float>(sampleRate_);
  if (phase_ >= 1.0f)
    phase_ -= 1.0f;
  else if (phase_ < 0.0f)
    phase_ += 1.0f;
  return out;
}

} // namespace reverb
