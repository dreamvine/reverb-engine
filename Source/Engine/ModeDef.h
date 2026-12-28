#pragma once

namespace reverb {

enum class Mode {
  FastCloud = 0,
  DampedHall = 1,
  SlowSwell = 2
};

struct ModeDef {
  Mode mode = Mode::FastCloud;
  const char* name = "FastCloud";
  int lineCount = 16;
  int stageCount = 1;
  bool eqInLoop = false;
  float densityExponent = 1.0f;
  float densityFloor = 0.0f;
  float attackMs = 8.0f;
  float releaseMs = 12.0f;
  bool symmetricalEnvelope = false;
  float modOnsetSec = 0.0f;
  bool jotDecay = false;
  float jotT60Min = 0.25f;
  float jotT60Max = 8.0f;
  bool cascade = false;
};

const ModeDef& modeDef(Mode mode) noexcept;
const ModeDef& modeDefByName(const char* name) noexcept;
const char* modeName(Mode mode) noexcept;
Mode modeFromName(const char* name) noexcept;
int modeCount() noexcept;

} // namespace reverb
