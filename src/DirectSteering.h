#pragma once
#include <algorithm>
#include <cmath>

namespace directsteer {
// Wheel calibration uses negative=left, positive=right. The named vehicle
// steer-bias API convention in earlier RAGE builds is the opposite.
// GTA VI sign and actual physical response must be verified in the live test.
// This scalar is deliberately independent of road speed.
inline float bias(float calibratedSteering) noexcept {
    if(!std::isfinite(calibratedSteering))return 0.f;
    return -std::clamp(calibratedSteering,-1.f,1.f);
}
}
