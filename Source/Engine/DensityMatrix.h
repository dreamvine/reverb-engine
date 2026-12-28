#pragma once

#include <cmath>

namespace reverb {

// Lossless Givens-butterfly mixer. theta = 0 is identity; theta = pi/4 is fully dense.
template <int N>
class DensityMatrix {
  static_assert(N >= 2 && (N & (N - 1)) == 0, "DensityMatrix size must be a power of two");

public:
  static constexpr int kStages = [] {
    int n = N;
    int stages = 0;
    while (n > 1) {
      n >>= 1;
      ++stages;
    }
    return stages;
  }();

  static void process(float* x, float theta) noexcept {
    const float c = std::cos(theta);
    const float s = std::sin(theta);
    int stride = 1;
    for (int stage = 0; stage < kStages; ++stage) {
      for (int i = 0; i < N; i += stride * 2) {
        for (int j = 0; j < stride; ++j) {
          const float a = x[i + j];
          const float b = x[i + j + stride];
          x[i + j] = c * a + s * b;
          x[i + j + stride] = -s * a + c * b;
        }
      }
      stride *= 2;
    }
  }

  static float energy(const float* x) noexcept {
    float sum = 0.0f;
    for (int i = 0; i < N; ++i)
      sum += x[i] * x[i];
    return sum;
  }
};

} // namespace reverb
