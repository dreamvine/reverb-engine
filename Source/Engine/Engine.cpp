#include "Engine/Engine.h"

#include "Engine/DelayLine.h"
#include "Engine/DensityMatrix.h"
#include "Engine/FeedbackEQ.h"
#include "Engine/QuadLFO.h"
#include "Engine/Smoothers.h"

#include <algorithm>
#include <cmath>

namespace reverb {
namespace {

constexpr float kPi = 3.141592653589793f;
constexpr int kMaxStageLines = 16;
constexpr float kNoteQuarters[] = {
    0.0625f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f};
constexpr const char* kNoteNames[] = {
    "1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "1/1", "2/1", "4/1"};

// Pairwise-coprime prime lengths. Index 0 is the longest so r_0 = 1.
constexpr int kPrimeLengths[] = {127, 113, 109, 107, 103, 101, 97, 89, 83, 79, 73, 71, 67, 61, 59, 53};

float clamp01(float x) noexcept { return std::clamp(x, 0.0f, 1.0f); }

float lfoLane(const QuadLFOOutputs& lfo, int index) noexcept {
  switch (index & 3) {
    case 0: return lfo.s;
    case 1: return lfo.c;
    case 2: return lfo.ns;
    default: return lfo.nc;
  }
}

} // namespace

struct Engine::Core {
  DelayLine lines[kAllocatedLines];
  DelayLine looper;
  FeedbackEQ lineEq[kAllocatedLines];
  FeedbackEQ outEqL;
  FeedbackEQ outEqR;
  QuadLFO lfo;
  OnePoleSmoother mix;
  OnePoleSmoother width;
  OnePoleSmoother delayMs;
  OnePoleSmoother warp;
  OnePoleSmoother feedback;
  OnePoleSmoother density;
  OnePoleSmoother modRate;
  OnePoleSmoother modDepth;
  OnePoleSmoother lowCut;
  OnePoleSmoother highCut;
  OnePoleSmoother inputEnv;
  LinearFade clearFade;
  ModeDef def = modeDef(Mode::FastCloud);
  DelaySync delaySync = DelaySync::Msec;
  int delayNoteIndex = 4;
  float bpm = 120.0f;
  float onsetEnv = 0.0f;
  float envState = 0.0f;
  bool freeze = false;
  bool clearing = false;
  bool clearZeroed = false;
  double sampleRate = 48000.0;
  float delayFloor = 4.0f;

  void prepare(double sr, int /*maxBlock*/) {
    sampleRate = sr;
    delayFloor = std::max(4.0f, static_cast<float>(0.001 * sr));
    for (int i = 0; i < kAllocatedLines; ++i) {
      lines[i].prepare(sr, Engine::kMaxDelaySeconds);
      lineEq[i].prepare(sr);
    }
    looper.prepare(sr, Engine::kMaxDelaySeconds * static_cast<float>(Engine::kLooperMultiplier));
    outEqL.prepare(sr);
    outEqR.prepare(sr);
    lfo.prepare(sr);
    mix.prepare(20.0f, sr, 0.5f);
    width.prepare(20.0f, sr, 1.0f);
    delayMs.prepare(120.0f, sr, 250.0f);
    warp.prepare(120.0f, sr, 0.5f);
    feedback.prepare(30.0f, sr, 0.6f);
    density.prepare(30.0f, sr, 0.5f);
    modRate.prepare(50.0f, sr, 0.25f);
    modDepth.prepare(50.0f, sr, 0.25f);
    lowCut.prepare(10.0f, sr, 120.0f);
    highCut.prepare(10.0f, sr, 8000.0f);
    inputEnv.prepare(8.0f, sr, 0.0f);
    clearFade.prepare(5.0f, sr);
    reset();
  }

  void reset() {
    for (int i = 0; i < kAllocatedLines; ++i) {
      lines[i].reset();
      lineEq[i].reset();
    }
    looper.reset();
    outEqL.reset();
    outEqR.reset();
    lfo.reset();
    onsetEnv = 0.0f;
    envState = 0.0f;
    freeze = false;
    clearing = false;
    clearZeroed = false;
    clearFade.snap(1.0f);
  }

  void configureMode(Mode mode, bool snapSmoothers) {
    def = modeDef(mode);
    const float attack = def.symmetricalEnvelope ? def.attackMs : def.attackMs;
    inputEnv.prepare(attack, sampleRate, snapSmoothers ? 1.0f : envState);
    if (snapSmoothers)
      envState = def.mode == Mode::SlowSwell ? 0.0f : 1.0f;
  }

  void applyEq(float lowHz, float highHz) {
    for (int i = 0; i < kAllocatedLines; ++i) {
      lineEq[i].setLowCut(lowHz);
      lineEq[i].setHighCut(highHz);
    }
    outEqL.setLowCut(lowHz);
    outEqL.setHighCut(highHz);
    outEqR.setLowCut(lowHz);
    outEqR.setHighCut(highHz);
  }

  float baseDelayMs() const noexcept {
    EngineParams p;
    p.delayMs = delayMs.current();
    p.delaySync = delaySync;
    p.delayNoteIndex = delayNoteIndex;
    p.bpm = bpm;
    return Engine::computeDelayMs(p);
  }

  void processSample(float inL, float inR, float& outL, float& outR) {
    const float mixNow = mix.next();
    const float widthNow = width.next();
    delayMs.next();
    const float warpNow = warp.next();
    const float feedbackNow = feedback.next();
    const float densityNow = density.next();
    const float rateNow = std::max(0.01f, modRate.next());
    const float depthNow = modDepth.next();
    applyEq(lowCut.next(), highCut.next());
    lfo.setRate(rateNow);
    const auto lfoOut = lfo.next();

    freeze = feedbackNow >= 0.999f;
    const float gUser = freeze ? 1.0f : Engine::feedbackCurve(feedbackNow);
    const float inputGain = freeze ? 0.0f : 1.0f;

    const float peak = std::max(std::abs(inL), std::abs(inR));
    const float onsetCoeff = peak > onsetEnv ? 0.2f : 0.002f;
    onsetEnv += onsetCoeff * (peak - onsetEnv);

    float envTarget = 1.0f;
    if (def.mode == Mode::SlowSwell) {
      const float shortened = def.attackMs / (1.0f + 2.5f * clamp01(feedbackNow));
      inputEnv.prepare(shortened, sampleRate, envState);
      envTarget = peak > 1.0e-4f ? 1.0f : 0.0f;
    } else if (def.mode == Mode::FastCloud) {
      envTarget = 1.0f;
    } else {
      envTarget = 1.0f;
    }
    envState = inputEnv.next();
    inputEnv.setTarget(envTarget);
    const float attackGain = def.mode == Mode::SlowSwell ? envState : 1.0f;

    float modScale = 1.0f;
    if (def.modOnsetSec > 0.0f) {
      const float onset = std::clamp(onsetEnv * 4.0f, 0.0f, 1.0f);
      modScale = onset;
    }

    const float excursionMs = depthNow * 4.0f * std::min(1.0f, 0.5f / rateNow) * modScale;
    const float excursionSamples = excursionMs * 0.001f * static_cast<float>(sampleRate);
    const float delayBaseMs = baseDelayMs();
    const float warpAmt = Engine::warpCurve(warpNow);

    float dens = std::pow(clamp01(densityNow), def.densityExponent);
    dens = clamp01(std::max(dens, def.densityFloor));
    const float theta = dens * kPi * 0.25f;

    float wetL = 0.0f;
    float wetR = 0.0f;

    if (def.cascade) {
      float stageL = inL * inputGain * attackGain;
      float stageR = inR * inputGain * attackGain;
      const float coupling = 0.35f + 0.65f * clamp01(feedbackNow);
      for (int stage = 0; stage < def.stageCount; ++stage) {
        float taps[8] {};
        const int offset = stage * 8;
        for (int i = 0; i < 8; ++i) {
          const float ratio = Engine::delayRatio(i, 8);
          float delaySamp = delayBaseMs * 0.001f * static_cast<float>(sampleRate) * (1.0f - warpAmt * (1.0f - ratio));
          delaySamp = std::max(delaySamp, delayFloor);
          delaySamp += lfoLane(lfoOut, i + stage) * excursionSamples;
          delaySamp = std::clamp(delaySamp, delayFloor, lines[offset + i].maxDelaySamples());
          taps[i] = lines[offset + i].readHermite(delaySamp);
        }
        float mixed[8];
        for (int i = 0; i < 8; ++i)
          mixed[i] = taps[i];
        DensityMatrix<8>::process(mixed, theta);
        float stageOutL = 0.0f;
        float stageOutR = 0.0f;
        const float inject = (stage == 0) ? 1.0f : coupling;
        for (int i = 0; i < 8; ++i) {
          const float inTap = ((i & 1) == 0 ? stageL : stageR) * ((i < 4) ? 0.5f : -0.5f) * inject;
          float fb = mixed[i] * gUser;
          if (def.eqInLoop)
            fb = lineEq[offset + i].process(fb, freeze);
          else if (freeze)
            fb = lineEq[offset + i].process(fb, true);
          lines[offset + i].write(inTap + fb);
          stageOutL += taps[i] * ((i & 2) == 0 ? 1.0f : -1.0f);
          stageOutR += taps[i] * ((i & 1) == 0 ? 1.0f : -1.0f);
        }
        const float stageNorm = 1.0f / std::sqrt(8.0f);
        stageOutL *= stageNorm;
        stageOutR *= stageNorm;
        stageL = stageOutL;
        stageR = stageOutR;
      }
      wetL = stageL;
      wetR = stageR;
    } else {
      float taps[kMaxStageLines] {};
      const int n = def.lineCount;
      for (int i = 0; i < n; ++i) {
        const float ratio = Engine::delayRatio(i, n);
        float delaySamp = delayBaseMs * 0.001f * static_cast<float>(sampleRate) * (1.0f - warpAmt * (1.0f - ratio));
        delaySamp = std::max(delaySamp, delayFloor);
        delaySamp += lfoLane(lfoOut, i) * excursionSamples;
        delaySamp = std::clamp(delaySamp, delayFloor, lines[i].maxDelaySamples());
        taps[i] = lines[i].readHermite(delaySamp);
        wetL += taps[i] * ((i & 2) == 0 ? 1.0f : -1.0f);
        wetR += taps[i] * ((i & 1) == 0 ? 1.0f : -1.0f);
      }
      const float norm = 1.0f / std::sqrt(static_cast<float>(n));
      wetL *= norm;
      wetR *= norm;

      float mixed[kMaxStageLines];
      for (int i = 0; i < n; ++i)
        mixed[i] = taps[i];
      DensityMatrix<16>::process(mixed, theta);

      const float t60 = def.jotT60Min + (def.jotT60Max - def.jotT60Min) * clamp01(feedbackNow);
      for (int i = 0; i < n; ++i) {
        const float sign = (i & 2) == 0 ? 1.0f : -1.0f;
        const float inj = (((i & 1) == 0 ? inL : inR) * 0.7f + ((i & 1) == 0 ? inR : inL) * 0.3f) * sign * inputGain * 0.35f;
        float g = gUser;
        if (def.jotDecay && !freeze) {
          const float ratio = Engine::delayRatio(i, n);
          const float delaySec = std::max(delayFloor, delayBaseMs * 0.001f * static_cast<float>(sampleRate) * (1.0f - warpAmt * (1.0f - ratio))) / static_cast<float>(sampleRate);
          g *= std::pow(10.0f, -3.0f * delaySec / std::max(0.05f, t60));
        }
        float fb = mixed[i] * g;
        if (def.eqInLoop)
          fb = lineEq[i].process(fb, freeze);
        else if (freeze)
          fb = lineEq[i].process(fb, true);
        lines[i].write(inj + fb);
      }
    }

    if (!def.eqInLoop) {
      wetL = outEqL.process(wetL, freeze);
      wetR = outEqR.process(wetR, freeze);
    } else if (freeze) {
      wetL = outEqL.process(wetL, true);
      wetR = outEqR.process(wetR, true);
    }

    const float mid = 0.5f * (wetL + wetR);
    const float side = 0.5f * (wetL - wetR) * std::clamp(widthNow, -1.0f, 1.0f);
    wetL = mid + side;
    wetR = mid - side;

    const float clearGain = clearFade.next();
    if (clearing && !clearFade.active() && !clearZeroed && clearGain <= 0.0001f) {
      for (int i = 0; i < kAllocatedLines; ++i) {
        lines[i].clear();
        lineEq[i].reset();
      }
      looper.clear();
      outEqL.reset();
      outEqR.reset();
      clearZeroed = true;
      clearFade.fadeTo(1.0f);
    } else if (clearing && clearZeroed && !clearFade.active()) {
      clearing = false;
    }
    wetL *= clearGain;
    wetR *= clearGain;

    constexpr float kHalfPi = 1.5707963267948966f;
    const float dryGain = std::cos(clamp01(mixNow) * kHalfPi);
    const float wetGain = std::sin(clamp01(mixNow) * kHalfPi);
    outL = inL * dryGain + wetL * wetGain;
    outR = inR * dryGain + wetR * wetGain;
  }
};

float Engine::delayNoteQuarterNotes(int index) noexcept {
  if (index < 0 || index >= delayNoteCount())
    return kNoteQuarters[4];
  return kNoteQuarters[index];
}

int Engine::delayNoteCount() noexcept { return 9; }

const char* Engine::delayNoteName(int index) noexcept {
  if (index < 0 || index >= delayNoteCount())
    return kNoteNames[4];
  return kNoteNames[index];
}

float Engine::computeDelayMs(const EngineParams& params) noexcept {
  float delayMs = params.delayMs;
  if (params.delaySync != DelaySync::Msec) {
    const float bpm = params.bpm > 1.0f ? params.bpm : kFallbackBpm;
    float quarters = delayNoteQuarterNotes(params.delayNoteIndex);
    if (params.delaySync == DelaySync::Dotted)
      quarters *= 1.5f;
    else if (params.delaySync == DelaySync::Triplet)
      quarters *= 2.0f / 3.0f;
    delayMs = quarters * 60000.0f / bpm;
  }
  return std::clamp(delayMs, 0.0f, 2000.0f);
}

float Engine::warpCurve(float warp01) noexcept {
  return std::pow(clamp01(warp01), 0.7f);
}

float Engine::feedbackCurve(float feedback01) noexcept {
  const float x = clamp01(feedback01);
  if (x >= 0.999f)
    return 1.0f;
  return std::min(0.9995f, 1.0f - std::pow(1.0f - x, 1.5f));
}

float Engine::delayRatio(int lineIndex, int lineCount) noexcept {
  if (lineCount <= 0)
    return 1.0f;
  const int i = std::clamp(lineIndex, 0, lineCount - 1);
  const int n = std::min(lineCount, 16);
  return static_cast<float>(kPrimeLengths[i]) / static_cast<float>(kPrimeLengths[0]);
}

Engine::~Engine() { delete[] cores_; }

void Engine::prepare(double sampleRate, int maxBlock) {
  sampleRate_ = sampleRate > 0.0 ? sampleRate : 48000.0;
  maxBlock_ = std::max(1, maxBlock);
  if (cores_ == nullptr)
    cores_ = new Core[2];
  cores_[0].prepare(sampleRate_, maxBlock_);
  cores_[1].prepare(sampleRate_, maxBlock_);
  cores_[0].configureMode(params_.mode, true);
  cores_[1].configureMode(params_.mode, true);
  currentMode_ = params_.mode;
  activeCore_ = 0;
  fading_ = false;
  xfade_ = 1.0f;
  prepared_ = true;
  applyParamsToCore(cores_[0], params_, true);
  applyParamsToCore(cores_[1], params_, true);
}

void Engine::reset() {
  if (!prepared_)
    return;
  cores_[0].reset();
  cores_[1].reset();
  fading_ = false;
  xfade_ = 1.0f;
}

void Engine::applyParamsToCore(Core& core, const EngineParams& params, bool snap) noexcept {
  core.delaySync = params.delaySync;
  core.delayNoteIndex = params.delayNoteIndex;
  core.bpm = params.bpm > 1.0f ? params.bpm : kFallbackBpm;
  if (snap) {
    core.mix.snap(params.mix);
    core.width.snap(params.width);
    core.delayMs.snap(params.delayMs);
    core.warp.snap(params.warp);
    core.feedback.snap(params.feedback);
    core.density.snap(params.density);
    core.modRate.snap(params.modRateHz);
    core.modDepth.snap(params.modDepth);
    core.lowCut.snap(params.lowCutHz);
    core.highCut.snap(params.highCutHz);
  } else {
    core.mix.setTarget(params.mix);
    core.width.setTarget(params.width);
    core.delayMs.setTarget(params.delayMs);
    core.warp.setTarget(params.warp);
    core.feedback.setTarget(params.feedback);
    core.density.setTarget(params.density);
    core.modRate.setTarget(params.modRateHz);
    core.modDepth.setTarget(params.modDepth);
    core.lowCut.setTarget(params.lowCutHz);
    core.highCut.setTarget(params.highCutHz);
  }
}

void Engine::setParams(const EngineParams& params) {
  params_ = params;
  params_.mix = clamp01(params_.mix);
  params_.width = std::clamp(params_.width, -1.0f, 1.0f);
  params_.delayMs = std::clamp(params_.delayMs, 0.0f, 2000.0f);
  params_.warp = clamp01(params_.warp);
  params_.feedback = clamp01(params_.feedback);
  params_.density = clamp01(params_.density);
  params_.modRateHz = std::clamp(params_.modRateHz, 0.01f, 10.0f);
  params_.modDepth = clamp01(params_.modDepth);
  params_.lowCutHz = std::clamp(params_.lowCutHz, 10.0f, 2000.0f);
  params_.highCutHz = std::clamp(params_.highCutHz, 200.0f, 20000.0f);
  if (params_.bpm <= 1.0f)
    params_.bpm = kFallbackBpm;

  if (!prepared_)
    return;

  if (params_.mode != currentMode_)
    startModeTransition(params_.mode);

  applyParamsToCore(cores_[0], params_, false);
  applyParamsToCore(cores_[1], params_, false);

  if (pendingClear_) {
    cores_[0].clearing = true;
    cores_[0].clearZeroed = false;
    cores_[0].clearFade.fadeTo(0.0f);
    cores_[1].clearing = true;
    cores_[1].clearZeroed = false;
    cores_[1].clearFade.fadeTo(0.0f);
    pendingClear_ = false;
  }
}

void Engine::startModeTransition(Mode nextMode) noexcept {
  const int incoming = 1 - activeCore_;
  cores_[incoming].reset();
  cores_[incoming].configureMode(nextMode, true);
  applyParamsToCore(cores_[incoming], params_, true);
  currentMode_ = nextMode;
  fading_ = true;
  xfade_ = 0.0f;
  const float samples = std::max(1.0f, 0.050f * static_cast<float>(sampleRate_));
  xfadeStep_ = 1.0f / samples;
}

void Engine::triggerClear() { pendingClear_ = true; }

int Engine::looperCapacitySamples() const noexcept {
  if (!prepared_)
    return 0;
  return cores_[0].looper.capacity();
}

float Engine::delayFloorSamples() const noexcept {
  if (!prepared_)
    return 4.0f;
  return cores_[0].delayFloor;
}

void Engine::process(const float* inL, const float* inR, float* outL, float* outR, int numSamples) {
  if (!prepared_ || inL == nullptr || inR == nullptr || outL == nullptr || outR == nullptr)
    return;

  for (int i = 0; i < numSamples; ++i) {
    float aL = 0.0f, aR = 0.0f, bL = 0.0f, bR = 0.0f;
    cores_[activeCore_].processSample(inL[i], inR[i], aL, aR);
    if (fading_) {
      const int incoming = 1 - activeCore_;
      cores_[incoming].processSample(inL[i], inR[i], bL, bR);
      xfade_ += xfadeStep_;
      if (xfade_ >= 1.0f) {
        xfade_ = 1.0f;
        fading_ = false;
        activeCore_ = incoming;
        outL[i] = bL;
        outR[i] = bR;
      } else {
        const float fadeIn = std::sin(xfade_ * kPi * 0.5f);
        const float fadeOut = std::cos(xfade_ * kPi * 0.5f);
        outL[i] = aL * fadeOut + bL * fadeIn;
        outR[i] = aR * fadeOut + bR * fadeIn;
      }
    } else {
      outL[i] = aL;
      outR[i] = aR;
    }
  }
}

} // namespace reverb
