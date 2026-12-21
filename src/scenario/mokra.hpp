#pragma once
#include "map/world.hpp"
#include "sim/sim.hpp"

namespace scenario {
struct Options { bool train = true, scouting = false, together = false; };      // the design document's what-ifs
struct Scene { double x = 0, y = 0; };                                          // map metres of the ground's south-west corner

bool mokra(map::World& world, sim::Battle& battle, Scene& scene, const Options& o);
void villages(map::World& world);                                               // adds the battlefield's to the map's places
int32_t railAt(const sim::Battle& b, int32_t y);                                // metres east, of the line at this northing

struct Result {
    bool held;                              // no German company still fighting east of the railway at the end
    bool crossed;                           // one got across at some time
    int polishLost, germanLost, tanksOut, tanksWrecked, polishGuns;
};
constexpr int kStart = 5 * 60, kEnd = 18 * 60 + 45;
void watch(const sim::Battle& b, Result& r);            // once a minute
void finish(const sim::Battle& b, Result& r);
}  // namespace scenario
