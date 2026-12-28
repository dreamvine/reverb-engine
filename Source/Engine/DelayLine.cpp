#include "Engine/DelayLine.h"

#include <algorithm>
#include <cmath>

namespace reverb {

int DelayLine::nextPowerOfTwo(int value) noexcept {
  int n = 1;
  while (n < value)
    n <<= 1;
  return n;
}

void DelayLine::prepare(double sampleRate, float maxDelaySeconds) {
  const int needed = static_cast<int>(std::ceil(maxDelaySeconds * sampleRate)) + 8;
  size_ = nextPowerOfTwo(std::max(16, needed));
  mask_ = size_ - 1;
  maxDelaySamples_ = static_cast<float>(size_ - 4);
  buffer_.assign(static_cast<size_t>(size_), 0.0f);
  writeIndex_ = 0;
}

void DelayLine::reset() noexcept { clear(); }

void DelayLine::clear() noexcept {
  std::fill(buffer_.begin(), buffer_.end(), 0.0f);
  writeIndex_ = 0;
}

void DelayLine::write(float sample) noexcept {
  buffer_[static_cast<size_t>(writeIndex_)] = sample;
  writeIndex_ = (writeIndex_ + 1) & mask_;
}

float DelayLine::readHermite(float delaySamples) const noexcept {
  const float clamped = std::clamp(delaySamples, 1.0f, maxDelaySamples_);
  const int delayInt = static_cast<int>(clamped);
  const float frac = clamped - static_cast<float>(delayInt);

  const int i0 = (writeIndex_ - delayInt - 1 + size_) & mask_;
  const int im1 = (i0 - 1 + size_) & mask_;
  const int i1 = (i0 + 1) & mask_;
  const int i2 = (i0 + 2) & mask_;

  const float ym1 = buffer_[static_cast<size_t>(im1)];
  const float y0 = buffer_[static_cast<size_t>(i0)];
  const float y1 = buffer_[static_cast<size_t>(i1)];
  const float y2 = buffer_[static_cast<size_t>(i2)];

  const float c0 = y0;
  const float c1 = 0.5f * (y1 - ym1);
  const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
  const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
  return ((c3 * frac + c2) * frac + c1) * frac + c0;
}

} // namespace reverb
