// How fast somebody gets on over ground as it is, against dry, level, open ground (or a dry, level road): for the battle's
// rules. Whole numbers in and out and nothing remembered, so that it is the same on every machine. It depends on no other file
// of ours. Woods and houses are not in it.
#pragma once
#include <string_view>

namespace physics {
struct Under {
    int slope = 0;                                              // along the way: metres of rise in a kilometre, below 0 downhill
    int mud = 0;                                                // 0 firm to 1000 bottomless, for bare earth: map::Sky::mud
    int snow = 0, frost = 0;                                    // millimetres lying; and that the soil is frozen
    bool road = false;                                          // a made one
};
enum class Goer { Foot, Rider, Team, Lorry, Halftrack };        // Team: horses that draw guns or wagons
int going(Goer who, const Under& u);                            // thousandths, 25 to 1000
// Of the vehicles by name, as in data/oob/vehicles.tsv: from their power and weight and how hard they press on the ground.
// `cross`, `road`: their speeds on dry level ground, km/h, as the battle has them.
int machineOf(std::string_view name);                           // -1: unknown; then it goes as a tank or car like most
int going(int machine, bool tracks, int cross, int road, const Under& u);
}  // namespace physics
