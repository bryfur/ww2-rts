#pragma once
#include "map/world.hpp"
#include "sim/sim.hpp"

namespace scenario {
// The design document's what-ifs, and who commands: the plan as it was in history, or the side's own headquarters.
struct Options { bool train = true, scouting = false, together = false, germanStaff = false, polishStaff = false, round = false; int day = 0; };      // day: of the calendar, where a war goes on around it
struct Scene { double x = 0, y = 0; };                                          // map metres of the ground's south-west corner

bool mokra(map::World& world, sim::Battle& battle, Scene& scene, const Options& o);
void villages(map::World& world);                                               // adds the battlefield's to the map's places
int32_t railAt(const sim::Battle& b, int32_t y);                                // metres east, of the line at this northing

struct Result {
    bool held;                              // no German company still fighting east of the railway at the end
    bool crossed;                           // one got across at some time, at the viaduct or near it
    int polishLost, germanLost, tanksOut, tanksWrecked, polishGuns, prisoners;
    int across;                             // German companies fit to fight east of the railway at the end; three make a bridgehead
    bool north;                             // one got across further up the line, by Izbiska
};
constexpr int kStart = 5 * 60, kEnd = 18 * 60 + 45;       // minutes of that day
void watch(const sim::Battle& b, Result& r);            // once a minute
void finish(const sim::Battle& b, Result& r);
}  // namespace scenario
