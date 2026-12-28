#pragma once

namespace reverb {

struct QuadLFOOutputs {
  float s = 0.0f;
  float c = 1.0f;
  float ns = 0.0f;
  float nc = -1.0f;
};

class QuadLFO {
public:
  void prepare(double sampleRate) noexcept;
  void reset() noexcept;
  void setRate(float hz) noexcept;
  QuadLFOOutputs next() noexcept;

private:
  double sampleRate_ = 48000.0;
  float rateHz_ = 0.25f;
  float phase_ = 0.0f;
};

} // namespace reverb
