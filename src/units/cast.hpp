// Who and what a company is made of, and where each of them stands in every formation.
// The simulation knows a company as one point with counts; the rest is worked out here from its type.
// How many trucks, horses and motorcycles there are, and every distance, is invented to look right.
#pragma once
#include "models.hpp"
#include "sim/sim.hpp"

namespace units {

enum Form : uint8_t { Line, Rest, Column, kForms };             // deployed towards the enemy, waiting, on the march
enum class Travel : uint8_t { Foot, Horse, Truck, Cycle, Own, Rail };
struct Spot { float x, y; };                                    // forward and left

struct Item {
    enum Role : uint8_t { Rifleman, Leader, Crew, Holder, Weapon, Fighting, Transport, Mount, Team, Prisoner, Guard } role;
    Model model;
    Model marching;                                             // what it looks like in a column
    int8_t group = -1;                                          // weapon group or vehicle kind it counts for
    int16_t index = 0;                                          // number within the crew, group or squad
    int16_t host = -1;                                          // an earlier item it keeps to, in the formations of hosted
    uint8_t hosted = 0;                                         // bit per formation
    bool inside = false;                                        // out of sight in a column
    Spot at[kForms] = {};                                       // from the company or the host; in a column x runs along the way
};
struct Cast {
    std::vector<Item> items;
    Travel travel = Travel::Foot;
    float room = 60;                                            // radius while resting
    float column = 0;                                           // length
};
const Cast& castOf(int type, sim::Side side);
// What a vehicle fires is in the battle's tables, not in how it looks: a gun, a machine gun, or both.
struct Mouths { bool cannon, mg; int store; };                  // store: whose ammunition the cannon uses
Mouths mouthsOf(int type, const Item& it);

inline uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
inline uint32_t hashOf(uint32_t a, uint32_t b = 0, uint32_t c = 0) { return scramble(scramble(scramble(a * 0x9e3779b1u + 7) ^ b * 0x85ebca77u) ^ c * 0xc2b2ae3du); }
inline float chance(uint32_t h) { return float(h >> 8) * (1.0f / 16777216.0f); }

}  // namespace units
