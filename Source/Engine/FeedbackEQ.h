#pragma once

namespace reverb {

class FeedbackEQ {
public:
  void prepare(double sampleRate) noexcept;
  void reset() noexcept;
  void setLowCut(float hz) noexcept;
  void setHighCut(float hz) noexcept;

  float process(float x, bool freeze) noexcept;

private:
  void updateCoeffs() noexcept;

  double sampleRate_ = 48000.0;
  float lowCutHz_ = 120.0f;
  float highCutHz_ = 8000.0f;
  float lpCoeff_ = 0.0f;
  float hpCoeff_ = 0.0f;
  float lpState_ = 0.0f;
  float hpState_ = 0.0f;
  float hpInput_ = 0.0f;
  float dcX_ = 0.0f;
  float dcY_ = 0.0f;
};

} // namespace reverb
