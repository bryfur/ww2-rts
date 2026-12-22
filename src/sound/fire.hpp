// Who fires when. The simulation says that a company is firing; this spreads the single shots and bursts
// over the minute and over the company's front. A function of the battle alone, so whoever draws
// muzzle flashes can ask for the same list and be in step with what is heard.
#pragma once
#include "physics/mark.hpp"
#include "sim/sim.hpp"
#include <string>
#include <vector>

namespace sound {
enum class Arm : uint8_t { Rifle, Mg34, Mg13, Wz30, Wz28, Hotchkiss, AtRifle, Mortar, Gun20, Gun37, Gun75Short, Gun75, Gun105, Count };

struct Shot {
    float at;                                                   // seconds since `before`
    float x, y;                                                 // metres on the battle's ground: the muzzle
    float tx, ty;                                               // and where it goes
    float flight;                                               // seconds until it arrives
    float chance;                                               // 0..1, even: to play one in n, take those below 1/n
    Arm arm;
    uint8_t rounds;                                             // in a burst
    int16_t company;
    bool armour;                                                // at a vehicle
    bool smoke;                                                 // the shell makes smoke, not splinters
    bool vehicle;                                               // fired by one
    int8_t group;                                               // of the company's weapons, or kind of its vehicles
    uint8_t gun;                                                // which one of those: whoever draws them can say where it stands
    physics::Mark mark{};                                       // the one of the record that it is, when it leaves its trace on the ground
    bool kill = false;                                          // puts a vehicle out of action: set by whoever draws the battle
};
Arm armOf(const sim::Weapon& w, sim::Side side, const char* vehicle);       // vehicle: its name, or null for men on foot
Arm armOf(const sim::Weapon& weapon, const std::string& country, const char* vehicle);
bool small(Arm a);                                              // bullets, not shells

// Faster than real time only some of the shots are played and drawn: those with a chance below this. Sixty times as fast
// is then nine times as busy. `times`: game seconds in a real one.
float share(double times);

// Adds the shots of one company in the time from `before` to `now`, a beat, a minute or several, in no particular order.
void fire(const sim::Battle& before, const sim::Battle& now, int company, std::vector<Shot>& out, const std::string& country = {});       // country: whose company it is; else by its side, as at Mokra
}  // namespace sound
