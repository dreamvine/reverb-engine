#include "Engine/DelayLine.h"
#include "Engine/DensityMatrix.h"
#include "Engine/Engine.h"
#include "Engine/FeedbackEQ.h"
#include "Engine/ModeDef.h"
#include "Engine/QuadLFO.h"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void expect(bool cond, const std::string& message) {
  if (!cond) {
    ++gFailures;
    std::cerr << "FAIL: " << message << "\n";
  }
}

void expectNear(float actual, float expected, float tol, const std::string& message) {
  expect(std::fabs(actual - expected) <= tol,
         message + " actual=" + std::to_string(actual) + " expected=" + std::to_string(expected));
}

bool finiteBuffer(const std::vector<float>& x) {
  for (float v : x) {
    if (!std::isfinite(v))
      return false;
  }
  return true;
}

} // namespace

int main() {
  {
    reverb::DelayLine line;
    line.prepare(48000.0, 2.1f);
    expect(line.capacity() >= 1024, "delay line capacity");
    for (int i = 0; i < 64; ++i)
      line.write(i == 10 ? 1.0f : 0.0f);
    const float delayed = line.readHermite(53.0f);
    expect(delayed > 0.5f, "hermite read recovers impulse");
  }

  {
    reverb::QuadLFO lfo;
    lfo.prepare(48000.0);
    lfo.setRate(1.0f);
    float maxAbs = 0.0f;
    for (int i = 0; i < 48000; ++i) {
      const auto o = lfo.next();
      expectNear(o.ns, -o.s, 1.0e-6f, "quad -s");
      expectNear(o.nc, -o.c, 1.0e-6f, "quad -c");
      expectNear(o.s * o.s + o.c * o.c, 1.0f, 1.0e-4f, "quad unit circle");
      maxAbs = std::max(maxAbs, std::fabs(o.s));
    }
    expect(maxAbs > 0.99f, "quad reaches full scale");
  }

  {
    float x[16];
    for (int i = 0; i < 16; ++i)
      x[i] = (i == 0) ? 1.0f : 0.0f;
    const float before = reverb::DensityMatrix<16>::energy(x);
    reverb::DensityMatrix<16>::process(x, 0.0f);
    expectNear(x[0], 1.0f, 1.0e-5f, "density identity");
    reverb::DensityMatrix<16>::process(x, 3.14159265f * 0.25f);
    const float after = reverb::DensityMatrix<16>::energy(x);
    expectNear(after, before, 1.0e-4f, "density preserves energy");
    int nonzero = 0;
    for (float v : x)
      nonzero += std::fabs(v) > 1.0e-4f ? 1 : 0;
    expect(nonzero >= 8, "density spreads energy");
    expect(reverb::DensityMatrix<16>::kStages == 4, "16-line stage count");
    expect(reverb::DensityMatrix<8>::kStages == 3, "8-line stage count");
  }

  {
    reverb::FeedbackEQ eq;
    eq.prepare(48000.0);
    eq.setLowCut(120.0f);
    eq.setHighCut(8000.0f);
    float y = 0.0f;
    for (int i = 0; i < 256; ++i)
      y = eq.process(i == 0 ? 1.0f : 0.0f, false);
    expect(std::isfinite(y), "eq finite");
    const float frozen = eq.process(1.5f, true);
    expectNear(frozen, 1.0f, 1.0e-6f, "freeze unity clamp");
  }

  expect(std::string(reverb::modeName(reverb::Mode::FastCloud)) == "FastCloud", "mode FastCloud");
  expect(std::string(reverb::modeName(reverb::Mode::DampedHall)) == "DampedHall", "mode DampedHall");
  expect(std::string(reverb::modeName(reverb::Mode::SlowSwell)) == "SlowSwell", "mode SlowSwell");
  expect(reverb::modeFromName("DampedHall") == reverb::Mode::DampedHall, "mode from name");
  expect(reverb::modeDef(reverb::Mode::FastCloud).lineCount == 16, "FastCloud lines");
  expect(reverb::modeDef(reverb::Mode::FastCloud).eqInLoop == false, "FastCloud eq");
  expect(reverb::modeDef(reverb::Mode::DampedHall).eqInLoop == true, "DampedHall eq");
  expect(reverb::modeDef(reverb::Mode::DampedHall).jotDecay == true, "DampedHall jot");
  expect(reverb::modeDef(reverb::Mode::SlowSwell).lineCount == 8, "SlowSwell lines");
  expect(reverb::modeDef(reverb::Mode::SlowSwell).stageCount == 3, "SlowSwell stages");
  expectNear(reverb::Engine::delayRatio(0, 16), 1.0f, 1.0e-6f, "r0 = 1");

  {
    reverb::EngineParams p;
    p.delaySync = reverb::DelaySync::Note;
    p.delayNoteIndex = 4;
    p.bpm = 120.0f;
    expectNear(reverb::Engine::computeDelayMs(p), 500.0f, 0.01f, "quarter note at 120 bpm");
    p.bpm = 0.0f;
    expectNear(reverb::Engine::computeDelayMs(p), 500.0f, 0.01f, "fallback 120 bpm");
    p.delaySync = reverb::DelaySync::Msec;
    p.delayMs = 0.0f;
    expectNear(reverb::Engine::computeDelayMs(p), 0.0f, 0.0f, "delay 0 allowed at param");
  }

  expectNear(reverb::Engine::warpCurve(0.0f), 0.0f, 1.0e-6f, "warp 0");
  expectNear(reverb::Engine::feedbackCurve(1.0f), 1.0f, 1.0e-6f, "freeze feedback");
  expect(reverb::Engine::feedbackCurve(0.99f) <= 0.9995f, "feedback clamp");

  {
    reverb::Engine engine;
    engine.prepare(48000.0, 128);
    expect(engine.allocatedLines() == 24, "24 delay lines");
    expect(engine.looperCapacitySamples() > engine.delayFloorSamples() * 8.0f, "8x looper reserved");
    expectNear(engine.delayFloorSamples(), 48.0f, 0.01f, "1 ms floor at 48 kHz");

    reverb::EngineParams p;
    p.mix = 1.0f;
    p.delayMs = 0.0f;
    p.feedback = 0.0f;
    p.density = 0.0f;
    p.modDepth = 0.0f;
    engine.setParams(p);

    std::vector<float> inL(256, 0.0f), inR(256, 0.0f), outL(256, 0.0f), outR(256, 0.0f);
    for (int n = 0; n < 200; ++n)
      engine.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);

    inL[0] = 1.0f;
    inR[0] = 1.0f;
    engine.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    expect(finiteBuffer(outL) && finiteBuffer(outR), "engine finite at delay 0");

    int firstWet = -1;
    for (int i = 0; i < 256; ++i) {
      if (std::fabs(outL[static_cast<size_t>(i)]) > 1.0e-4f) {
        firstWet = i;
        break;
      }
    }
    expect(firstWet >= 4, "delay 0 does not bypass, firstWet=" + std::to_string(firstWet));
    expect(firstWet >= 40, "delay 0 uses ~1 ms floor, firstWet=" + std::to_string(firstWet));

    p.mode = reverb::Mode::DampedHall;
    engine.setParams(p);
    engine.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    expect(finiteBuffer(outL), "DampedHall finite");

    p.mode = reverb::Mode::SlowSwell;
    engine.setParams(p);
    engine.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    expect(finiteBuffer(outL), "SlowSwell finite");

    p.feedback = 1.0f;
    p.mix = 1.0f;
    engine.setParams(p);
    std::fill(inL.begin(), inL.end(), 0.25f);
    std::fill(inR.begin(), inR.end(), 0.25f);
    engine.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    expect(finiteBuffer(outL), "freeze finite");
    for (float v : outL)
      expect(std::fabs(v) <= 1.0001f, "freeze safety clamp");

    engine.triggerClear();
    engine.setParams(p);
    engine.process(inL.data(), inR.data(), outL.data(), outR.data(), 256);
    expect(finiteBuffer(outL), "clear finite");
  }

  if (gFailures != 0) {
    std::cerr << gFailures << " test(s) failed\n";
    return 1;
  }
  std::cout << "All engine tests passed\n";
  return 0;
}
