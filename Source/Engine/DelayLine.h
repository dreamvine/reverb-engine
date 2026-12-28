#pragma once

#include <cstddef>
#include <vector>

namespace reverb {

class DelayLine {
public:
  void prepare(double sampleRate, float maxDelaySeconds);
  void reset() noexcept;
  void clear() noexcept;

  void write(float sample) noexcept;
  float readHermite(float delaySamples) const noexcept;

  int capacity() const noexcept { return size_; }
  float maxDelaySamples() const noexcept { return maxDelaySamples_; }

private:
  static int nextPowerOfTwo(int value) noexcept;

  std::vector<float> buffer_;
  int size_ = 0;
  int mask_ = 0;
  int writeIndex_ = 0;
  float maxDelaySamples_ = 0.0f;
};

} // namespace reverb
