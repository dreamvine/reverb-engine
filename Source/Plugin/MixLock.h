#pragma once

#include <atomic>

namespace reverb {

class MixLock {
public:
  void setLocked(bool locked) noexcept { locked_.store(locked, std::memory_order_relaxed); }
  bool isLocked() const noexcept { return locked_.load(std::memory_order_relaxed); }

  void capture(float mixPercent) noexcept { heldMix_.store(mixPercent, std::memory_order_relaxed); }
  float heldMix() const noexcept { return heldMix_.load(std::memory_order_relaxed); }

private:
  std::atomic<bool> locked_ {false};
  std::atomic<float> heldMix_ {50.0f};
};

} // namespace reverb
