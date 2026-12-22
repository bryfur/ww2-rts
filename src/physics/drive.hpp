// The way a vehicle takes from where it stands to where it should be: from the heading it has, round what stands in between, in
// bends it can drive, tracks turning on the spot where that is shorter. Worked out once and then only looked up.
#pragma once
#include "ride.hpp"
#include <vector>

namespace physics {
struct Point2 { float x, y; };
struct Drive {
    struct Step { float x, y, yaw, at; };                       // at: metres from the start; turning on the spot counts as way, see kTurn
    std::vector<Step> steps;
    float length = 0;
    float reverse = 0;                                          // so many metres at the start are made backwards
    Pose pose(float metres) const;                              // held at both ends
    bool empty() const { return steps.size() < 2; }
};
struct Driver {
    float bend = 6;                                             // the narrowest circle it can drive, radius, metres
    bool spins = false;                                         // tracks: it can turn on the spot
    float half = 1.2f;                                          // half its width, with room to spare
};
constexpr float kTurn = 3.2f;                                   // metres of way that turning by one radian on the spot takes the time of
// How much room there is at a place, no more than `cap`; below 0 inside something.
using Room = std::function<float(float x, float y, float cap)>;

// `guide`: where to pass, first the start and last the end, as Land::route or a road gives it. `facing`: the heading it should have
// in the end, if `faced`. Ends exactly at the last point.
void plan(const Driver& d, Pose from, const std::vector<Point2>& guide, bool faced, float facing, const Room& room, Drive& out);
}  // namespace physics
