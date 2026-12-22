// What the rest of the units' code may ask of the models made in Blender. Everything answers sensibly without a file of models too.
#pragma once
#include "models.hpp"
#include "physics/ride.hpp"
#include <string>
#include <vector>

namespace units {

// A movement of the pack by its name, for those enum Clip has no word for: "Eat" (any of Eat, Eat.1, Eat.2, by the man's own number), "Eat.1" (that one).
// The number stays the same for the whole run, whatever file is loaded; 0 is none. Into Figures::Pose::act.
uint16_t actOf(const std::string& name);
struct Gait { float metres = 0, seconds = 0; bool there = false; float kick = -1; };          // of one round; metres 0: it stays on the spot; there: the pack has it; kick: the share of it at which the shot falls, -1: none
Gait gaitOf(uint16_t act, bool horse = false);

// Where men stand and sit at a gun or vehicle, from its own origin: x ahead, y left, z up; in the order of the names (crew_1, crew_2 ... then seat_...).
struct Post { std::string name; float x, y, z, yaw; uint16_t act; bool seat, loads = false; };      // act: what he does there, 0 if it is not said; loads: it is his to load
std::vector<Post> postsOf(Model m, uint16_t look = 0);
// What it stands on; look, who: as in Figures::Pose. A towed gun hangs on its hook with its trail closed.
const physics::Chassis& chassisOf(Model m, uint16_t look, uint32_t who);
// Those of the crew in the order of their numbers, whether they stand or sit (seat_1, crew_2, crew_3), worked out once; none without a file of models. Set by packed.cpp, so that tests can do without it.
extern const std::vector<Post>& (*crewPosts)(Model m, uint16_t look);
// Its seats, those on top of what it is laden with after its own; worked out once.
const std::vector<Post>& seatsOf(Model m, uint16_t look, uint32_t who);
// Whether a look is a man or a horse, and not a thing.
bool livesOf(uint16_t look);
// Whether it is an aircraft: it has an airscrew.
bool flownBy(uint16_t look);
// The how manieth of those that a look or a model stands for he is: PolishWounded.1 is 1.
int variantOf(Model m, uint16_t look, uint32_t who);
// By how much the file has somebody smaller or larger than its skeleton.
float sizeOf(Model m, uint16_t look, uint32_t who);
// How far below the ground men and guns stand in a field work, metres.
float depthOf(Model m);
// A look for a name out of the war's lists or for a model by its own name, found once; 0: the file has neither.
uint16_t named(const std::string& name, const std::string& nation, int day);
// What it covers of the ground, metres from its middle, its nose to +x: ahead and across. Of an aircraft the body: one walks under its wings. False: not in the pack.
bool coveredBy(uint16_t look, float& x0, float& x1, float& y0, float& y1);
// How long the thing is that a look stands for, metres; 0 if the file has none.
float lengthOf(uint16_t look);
bool placeOn(uint16_t look, uint32_t who, const char* name, Vec3& out);      // where its model has a place of that name, or false
}  // namespace units
