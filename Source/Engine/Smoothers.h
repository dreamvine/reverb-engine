#pragma once

#include <algorithm>
#include <cmath>

namespace reverb {

inline float onePoleCoeff(float timeMs, double sampleRate) noexcept {
  const double samples = std::max(1.0, static_cast<double>(timeMs) * 0.001 * sampleRate);
  return static_cast<float>(std::exp(-1.0 / samples));
}

class OnePoleSmoother {
public:
  void prepare(float timeMs, double sampleRate, float initial = 0.0f) noexcept {
    coeff_ = onePoleCoeff(timeMs, sampleRate);
    current_ = initial;
    target_ = initial;
  }

  void setTarget(float target) noexcept { target_ = target; }
  void snap(float value) noexcept {
    current_ = value;
    target_ = value;
  }

  float next() noexcept {
    current_ = target_ + coeff_ * (current_ - target_);
    return current_;
  }

  float current() const noexcept { return current_; }
  float target() const noexcept { return target_; }

private:
  float coeff_ = 0.0f;
  float current_ = 0.0f;
  float target_ = 0.0f;
};

class LinearFade {
public:
  void prepare(float timeMs, double sampleRate) noexcept {
    length_ = std::max(1, static_cast<int>(std::lround(static_cast<double>(timeMs) * 0.001 * sampleRate)));
    remaining_ = 0;
    value_ = 1.0f;
    start_ = 1.0f;
    end_ = 1.0f;
  }

  void snap(float value) noexcept {
    value_ = value;
    start_ = value;
    end_ = value;
    remaining_ = 0;
  }

  void fadeTo(float target) noexcept {
    start_ = value_;
    end_ = target;
    remaining_ = length_;
  }

  float next() noexcept {
    if (remaining_ <= 0) {
      value_ = end_;
      return value_;
    }
    const float t = 1.0f - static_cast<float>(remaining_ - 1) / static_cast<float>(length_);
    value_ = start_ + (end_ - start_) * t;
    --remaining_;
    return value_;
  }

  bool active() const noexcept { return remaining_ > 0; }
  float current() const noexcept { return value_; }
  int length() const noexcept { return length_; }

private:
  int length_ = 1;
  int remaining_ = 0;
  float value_ = 1.0f;
  float start_ = 1.0f;
  float end_ = 1.0f;
};

} // namespace reverb
