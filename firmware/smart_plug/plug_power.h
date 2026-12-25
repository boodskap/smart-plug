// Arithmetic of the current clamp. It uses no Arduino code, so it can be tested on a computer.
#pragma once
#include <math.h>
#include <stdint.h>

#include "switch_logic.h"

namespace plug {

// Root mean square of samples around their own mean. The mean is the half voltage that the clamp's
// signal rides on.
class Rms {
 public:
  void add(int32_t sample) {
    count_++;
    sum_ += sample;
    squares_ += static_cast<int64_t>(sample) * sample;
  }
  float mean() const { return count_ ? static_cast<float>(sum_) / count_ : 0; }
  float value() const {
    if (count_ == 0) return 0;
    const double mean = static_cast<double>(sum_) / count_;
    const double variance = static_cast<double>(squares_) / count_ - mean * mean;
    return variance > 0 ? static_cast<float>(sqrt(variance)) : 0;
  }

 private:
  uint32_t count_ = 0;
  int64_t sum_ = 0, squares_ = 0;
};

struct Current {
  bool valid;       // false: the measuring circuit or the clamp's lead is broken
  float milliamps;  // 0 below what can be told from noise
};

// The clamp gives 1 V at clampAmps. The converter has 4096 steps for 3.0 V.
constexpr float kMvPerStep = 3000.0f / 4096.0f;

inline Current currentOf(const Rms& rms, float clampAmps, float smallestMilliamps) {
  const float middleMv = rms.mean() * kMvPerStep;
  if (middleMv < 1200 || middleMv > 1800) return {false, 0};  // it should be 1500
  const float milliamps = rms.value() * kMvPerStep * clampAmps;
  return {true, milliamps < smallestMilliamps ? 0 : milliamps};
}

// Estimated real power. The voltage and the power factor are assumed, not measured.
inline float estimatedWatts(float milliamps, int32_t mainsVolts, int32_t factorPercent) {
  return milliamps / 1000 * mainsVolts * factorPercent / 100;
}

// Counted in microjoules, so that nothing is lost by rounding.
constexpr uint64_t kMicrojoulesPerWh = 3600000000ULL;
inline uint64_t microjoules(float watts, uint32_t ms) { return static_cast<uint64_t>(static_cast<double>(watts) * ms * 1000 + 0.5); }

// Current that flows although the relay is told to be off: its contact may have welded.
class StuckRelay {
 public:
  bool stuck() const { return stuck_; }
  void look(bool on, const Current& current, uint32_t now) {
    if (!current.valid) return;
    const bool flows = !on && current.milliamps > 0;
    if (flowing_(flows, now, 3000)) stuck_ = true;
    if (still_(!on && !flows, now, 3000) || on) stuck_ = false;
  }

 private:
  load::Lasting flowing_, still_;
  bool stuck_ = false;
};

}  // namespace plug
