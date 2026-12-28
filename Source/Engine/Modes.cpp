#include "Engine/ModeDef.h"

#include <cstring>

namespace reverb {
namespace {

constexpr ModeDef kModes[] = {
    {Mode::FastCloud, "FastCloud", 16, 1, false, 1.0f, 0.0f, 4.0f, 8.0f, false, 0.0f, false, 0.25f, 8.0f, false},
    {Mode::DampedHall, "DampedHall", 16, 1, true, 0.65f, 0.55f, 18.0f, 40.0f, false, 0.28f, true, 0.35f, 10.0f, false},
    {Mode::SlowSwell, "SlowSwell", 8, 3, false, 1.0f, 0.15f, 420.0f, 420.0f, true, 0.0f, false, 0.25f, 8.0f, true},
};

} // namespace

const ModeDef& modeDef(Mode mode) noexcept {
  const int index = static_cast<int>(mode);
  if (index < 0 || index >= modeCount())
    return kModes[0];
  return kModes[index];
}

const ModeDef& modeDefByName(const char* name) noexcept {
  return modeDef(modeFromName(name));
}

const char* modeName(Mode mode) noexcept { return modeDef(mode).name; }

Mode modeFromName(const char* name) noexcept {
  if (name == nullptr)
    return Mode::FastCloud;
  for (const auto& def : kModes) {
    if (std::strcmp(def.name, name) == 0)
      return def.mode;
  }
  return Mode::FastCloud;
}

int modeCount() noexcept { return 3; }

} // namespace reverb
