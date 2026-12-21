// Who fires when. The simulation says that a company fired during a minute; this spreads the single shots and bursts of
// that minute over its sixty seconds and over the company's front. A function of the battle alone, so whoever draws
// muzzle flashes can ask for the same list and be in step with what is heard.
#pragma once
#include "sim/sim.hpp"
#include <vector>

namespace sound {
enum class Arm : uint8_t { Rifle, Mg34, Mg13, Wz30, Wz28, Hotchkiss, AtRifle, Mortar, Gun20, Gun37, Gun75Short, Gun75, Gun105, Count };

struct Shot {
    float at;                                                   // seconds into the minute, 0..60
    float x, y;                                                 // metres on the battle's ground: the muzzle
    float tx, ty;                                               // and where it goes
    float flight;                                               // seconds until it arrives
    float chance;                                               // 0..1, even: to play one in n, take those below 1/n
    Arm arm;
    uint8_t rounds;                                             // in a burst
    int16_t company;
    bool armour;                                                // at a vehicle
    bool smoke;                                                 // the shell makes smoke, not splinters
};
Arm armOf(const sim::Weapon& w, sim::Side side, const char* vehicle);       // vehicle: its name, or null for men on foot
bool small(Arm a);                                              // bullets, not shells

// Adds the shots of one company in the minute from `before` to `now`, in no particular order.
void fire(const sim::Battle& before, const sim::Battle& now, int company, std::vector<Shot>& out);
}  // namespace sound
