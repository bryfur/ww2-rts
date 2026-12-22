// Where a company that stays has its trenches and its wire. Worked out from where it stands and how long it has dug; whoever draws
// it (figures.cpp) digs it into the ground or lays models. It decides nothing in the battle.
#pragma once
#include "cast.hpp"
#include <functional>
#include <vector>

namespace units {

// Sim::Company::dug: a company digs some 3 a minute in a battle, but no further than 850; a division that stays gets 6 to 10 an hour, up to
// 1000. So a shallow trench from hole to hole is a matter of hours, the connected line with ways to the rear and wire one of days. The steps are ours.
enum : int { kLinked = 650, kTrench = 860 };

struct Ditch { std::vector<Spot> at; float depth, half; };     // metres of the battle; from its middle to its edge
struct Works {
    std::vector<Ditch> ditches;
    std::vector<std::vector<Spot>> wire;                        // lines of it, with gaps between them for the own patrols
    bool empty() const { return ditches.empty() && wire.empty(); }
};
// How far a trench lies ahead of the straight line at `u` metres along it: bays of 4.5 m and traverses, so that no shell and no
// burst takes more than one; and the whole a little crooked, as the ground has it.
float bayAt(float u, uint32_t seed, int dug);
// wired: there is wire before it, sim::Company::wire, however deep it has dug.
// x, y, dir: the company's place and front. room: metres to the nearest trunk or wall, below 0 inside; a trench stops where there is none.
Works worksOf(const Cast& c, float x, float y, float dir, int dug, bool wired, uint32_t seed, const std::function<float(float, float)>& room);
}  // namespace units
