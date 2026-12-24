// The terms by which a shot and a plate meet, for the battle (combat.cpp) and for whoever wants to know beforehand (src/arsenal). One of them, not two.
#pragma once
#include <algorithm>
#include <cmath>

namespace sim {
constexpr float kMostHits = 0.85f;                              // of aimed rounds at a tank, however near
constexpr float kStops = 0.38f;                                 // of the holes that put it out of the fight
inline float farther(float metres) { return std::exp(-(metres - 500) / 480); }            // times hit500
inline float pierces(float at100, float at500, float at1000, float d) { return d < 100 ? at100 : d < 500 ? at100 + (at500 - at100) * (d - 100) / 400 : std::max(0.0f, at500 + (at1000 - at500) * (d - 500) / 500); }
inline float goesThrough(float pierced, float plate) { return std::clamp(0.5f + (pierced - plate) / (plate * 0.7f), 0.0f, 0.95f); }
}  // namespace sim
