#pragma once

#include "Engine/ModeDef.h"

namespace reverb {

enum class DelaySync {
  Msec = 0,
  Note = 1,
  Dotted = 2,
  Triplet = 3
};

struct EngineParams {
  float mix = 0.5f;
  float width = 1.0f;
  float delayMs = 250.0f;
  DelaySync delaySync = DelaySync::Msec;
  int delayNoteIndex = 4;
  float warp = 0.5f;
  float feedback = 0.6f;
  float density = 0.5f;
  float modRateHz = 0.25f;
  float modDepth = 0.25f;
  float lowCutHz = 120.0f;
  float highCutHz = 8000.0f;
  Mode mode = Mode::FastCloud;
  float bpm = 120.0f;
};

class Engine {
public:
  static constexpr int kAllocatedLines = 24;
  static constexpr int kLooperMultiplier = 8;
  static constexpr float kMaxDelaySeconds = 2.1f;
  static constexpr float kFallbackBpm = 120.0f;

  Engine() = default;
  ~Engine();
  Engine(const Engine&) = delete;
  Engine& operator=(const Engine&) = delete;

  void prepare(double sampleRate, int maxBlock);
  void reset();
  void setParams(const EngineParams& params);
  void triggerClear();
  void process(const float* inL, const float* inR, float* outL, float* outR, int numSamples);

  double sampleRate() const noexcept { return sampleRate_; }
  int allocatedLines() const noexcept { return kAllocatedLines; }
  int looperCapacitySamples() const noexcept;
  float delayFloorSamples() const noexcept;
  Mode currentMode() const noexcept { return currentMode_; }

  static float delayNoteQuarterNotes(int index) noexcept;
  static int delayNoteCount() noexcept;
  static const char* delayNoteName(int index) noexcept;
  static float computeDelayMs(const EngineParams& params) noexcept;
  static float warpCurve(float warp01) noexcept;
  static float feedbackCurve(float feedback01) noexcept;
  static float delayRatio(int lineIndex, int lineCount) noexcept;

private:
  struct Core;

  void applyParamsToCore(Core& core, const EngineParams& params, bool snap) noexcept;
  void startModeTransition(Mode nextMode) noexcept;

  double sampleRate_ = 48000.0;
  int maxBlock_ = 512;
  EngineParams params_{};
  Mode currentMode_ = Mode::FastCloud;
  bool prepared_ = false;
  bool pendingClear_ = false;
  int activeCore_ = 0;
  float xfade_ = 1.0f;
  float xfadeStep_ = 0.0f;
  bool fading_ = false;
  Core* cores_ = nullptr;
};

} // namespace reverb
