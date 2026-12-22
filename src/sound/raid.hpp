// Dive bombers: when each one comes, dives, lets go and leaves. Drawn by src/units, heard through src/sound, both from
// here. The battle knows beforehand when and where they are sent, but only in the minute itself where the bombs fall.
#pragma once
#include "sim/sim.hpp"
#include <vector>

namespace sound {
constexpr float kFastest = 90;                                  // game seconds in a real one: beyond that the picture stops hurrying
inline float hurry(double speed) { return std::clamp(float(speed * 60), 1.0f, kFastest); }     // speed: game minutes a real second

struct Point { float x, y; };
struct Raid {
    float px, py, x, y, dir;                                    // sent to; hit; flight direction. Metres on the battle's ground
    int tick, aircraft;
    sim::Side side;
    enum State : uint8_t { Coming, Hits, Nothing } state = Coming;      // Nothing: they saw nothing, and fly on
    // Real seconds since the bombs of one aircraft struck. They dive one after another over most of a minute.
    float since(int plane, double minute, float hurry) const { return float((minute - tick) * 60 / hurry) - 2.5f - float(plane) * std::max(50 / (float(aircraft) * hurry), 0.28f); }
    Point target(int plane) const;                              // from where the raid as a whole falls
    Point aim(double minute, float hurry) const;                // where it is flying to, as well as anybody can tell at that minute
};
// Where a dive bomber is: metres past its target, metres above it, and which way it points, down positive.
struct Plane { float ahead, up, pitch; };
Plane planeAt(float since, bool dives);
constexpr float kComes = -22, kGone = 16;                       // seconds before and after its bombs that it is about

void follow(std::vector<Raid>& raids, const sim::Battle& before, const sim::Battle& now);      // once a minute
}  // namespace sound
