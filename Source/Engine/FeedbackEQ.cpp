#include "Engine/FeedbackEQ.h"

#include <algorithm>
#include <cmath>

namespace reverb {

void FeedbackEQ::prepare(double sampleRate) noexcept {
  sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
  updateCoeffs();
  reset();
}

void FeedbackEQ::reset() noexcept {
  lpState_ = 0.0f;
  hpState_ = 0.0f;
  hpInput_ = 0.0f;
  dcX_ = 0.0f;
  dcY_ = 0.0f;
}

void FeedbackEQ::setLowCut(float hz) noexcept {
  lowCutHz_ = hz;
  updateCoeffs();
}

void FeedbackEQ::setHighCut(float hz) noexcept {
  highCutHz_ = hz;
  updateCoeffs();
}

void FeedbackEQ::updateCoeffs() noexcept {
  const float nyquist = static_cast<float>(sampleRate_ * 0.49);
  const float lpHz = std::clamp(highCutHz_, 20.0f, nyquist);
  const float hpHz = std::clamp(lowCutHz_, 5.0f, nyquist);
  lpCoeff_ = 1.0f - std::exp(-2.0f * 3.141592653589793f * lpHz / static_cast<float>(sampleRate_));
  hpCoeff_ = 1.0f - std::exp(-2.0f * 3.141592653589793f * hpHz / static_cast<float>(sampleRate_));
}

float FeedbackEQ::process(float x, bool freeze) noexcept {
  const float dc = x - dcX_ + 0.995f * dcY_;
  dcX_ = x;
  dcY_ = dc;
  float y = dc;

  if (freeze) {
    if (y > 1.0f)
      y = 1.0f;
    else if (y < -1.0f)
      y = -1.0f;
    return y;
  }

  hpState_ += hpCoeff_ * (y - hpState_);
  const float hp = y - hpState_;
  lpState_ += lpCoeff_ * (hp - lpState_);
  y = lpState_;
  return std::tanh(1.2f * y) / 1.2f;
}

} // namespace reverb
