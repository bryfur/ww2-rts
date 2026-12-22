// Who and what a company is made of, and where each of them stands in every formation.
// The simulation knows a company as one point with counts; the rest is worked out here from its type.
// How many trucks, horses and motorcycles there are, and every distance, is invented to look right.
#pragma once
#include "looks.hpp"
#include "models.hpp"
#include "sim/sim.hpp"
#include <string>
#include <vector>

namespace units {

enum Form : uint8_t { Line, Rest, Column, kForms };             // deployed towards the enemy, waiting, on the march
enum class Travel : uint8_t { Foot, Horse, Truck, Cycle, Bicycle, Own, Rail };
struct Spot { float x, y; };                                    // forward and left

struct Item {
    enum Role : uint8_t { Rifleman, Leader, Crew, Holder, Weapon, Fighting, Transport, Mount, Team, Prisoner, Guard, Crewman } role;      // Crewman: of a vehicle, on foot
    Model model;
    Model marching;                                             // what it looks like in a column
    int8_t group = -1;                                          // weapon group or vehicle kind it counts for
    int16_t index = 0;                                          // number within the crew, group or squad
    int16_t host = -1;                                          // an earlier item it keeps to, in the formations of hosted
    uint8_t hosted = 0;                                         // bit per formation
    bool inside = false;                                        // out of sight in a column
    bool packed = false;                                        // a mountain gun: in a column it is in pieces on mules
    bool trench = false;                                        // his place is in the trench, once there is one: works.hpp
    float front = 0;                                            // and that lies so many metres ahead of the company's middle
    bool pierces = false;                                       // his is an anti-tank rifle
    bool turned = false;                                        // a wagon that stands the other way round in its train
    bool leads = false;                                         // of his group: first up, a few steps ahead
    bool direct = false;                                        // a weapon that fires at what it sees, and hides at the edge of a wood
    uint16_t rests = 0;                                         // the same for a man at rest, who has laid down his kit
    uint16_t look = 0;                                          // looks.hpp: its model from Blender, if that has a name of its own; `model` stands in for it and says how it behaves
    uint16_t walks = 0, waits = 0, hides = 0;                   // packed.hpp: movements of his own on the way, at a halt, and under aircraft; 0: those of a soldier
    float faces = 0;                                            // at a place of work: where he looks, from the direction of all of them to the left
    int8_t ride = -1;                                           // in a lorry, on a tractor: his number there, the driver is 0. He is seen if its model has so many seats, else he is inside
    int8_t place = -1;                                          // the how manieth seat of its host, if the host's model says where these are
    uint8_t seat = kClips;                                      // how he sits in a column, if he rides; else kClips
    Spot at[kForms] = {};                                       // from the company or the host; in a column x runs along the way
};
struct Cast {
    std::vector<Item> items;
    Travel travel = Travel::Foot;
    Nation nation = German;                                     // whose models stand in where the country has none of its own
    std::string country = "Germany";
    uint16_t plain = 0, crew = 0;                               // looks.hpp: a man of it without a weapon, and one of a tank's crew; 0: the nation's
    float room = 60;                                            // radius while resting
    float column = 0;                                           // length
    bool service = false;                                       // staff, supply, workshops: not there to fight
    bool unarmed = false;                                       // wounded, prisoners, refugees
    bool works = false;                                         // on an airfield, in a hospital, at a station: they stay where they are put, Item::at[Rest]
    bool housed = false;                                        // in a barracks or a house: nobody lights a fire
    bool escort = false;                                        // guards beside prisoners
    bool nameless = false;                                      // nobody's troops: no counter
    int men = 0;                                                // at full strength, those inside vehicles too
    std::vector<std::string> arms;                              // by weapon group, if it is dressed as something the battle does not know; else empty
    // Does this figure stand for weapon group g of its type in the battle? For somebody dressed as something else, whatever is most like it.
    bool serves(const Item& it, int g, const char* weapon) const;
};
const Cast& castOf(int type, sim::Side side);

// A company type by the names of what it has, so that those of data/oob/company_types.tsv can be cast before the battle
// knows them.
struct Kit {
    struct Part { std::string name; int count, group; };        // group: of the weapons, or kind of the vehicles
    std::string name;
    Nation nation = German;
    std::string special;                                        // specialDress(); of an armoured train its name, for data/units/trains.tsv
    bool winter = false;                                        // coats, if the file has them
    std::string service;                                        // as Outfit::service: "wounded", "prisoners", "refugees" and so on
    int day = kWarDay;                                          // of the calendar, for looks
    std::string country;                                        // as the map calls it, for looks; empty: by nation
    sim::Branch branch = sim::Branch::Rifle;
    int men = 0, march = 75;                                    // metres a minute
    std::vector<Part> weapons, vehicles;
    std::vector<Part> train;                                    // lorries, carts and the like: they carry, and are nobody's armour
};
Kit kitOf(int type, sim::Side side);
// From a line of company_types.tsv: "rifles:120,81 mm mortars:6"; vehicles likewise.
Kit kitOf(const std::string& name, sim::Branch branch, Nation nation, int men, const std::string& weapons, const std::string& vehicles);
Cast make(const Kit& kit, uint32_t seed);
// Armies without models of their own yet have what is nearest. [ours]
Nation likeness(const std::string& country);
// Troops with a dress of their own, by a company's name or its division's: "alpine ", "blackshirt " and so on, put before the role when looks.tsv is
// asked. It finds the plain role where there is no line with the word. Empty for all others.
const char* specialDress(const std::string& name, const std::string& country);
// The model for a name. `own`: false if it is only a stand-in for something we have no model of.
Model vehicleModel(const std::string& name, Nation nation, bool& own);
struct Heavy { Model model; int crew; float reach; bool direct; };         // reach: from the wheels to the end of the trail, 0 if it is carried
bool weaponModel(const std::string& name, Nation nation, Heavy& out, bool& own);     // false: something a man carries

// What a vehicle fires is in the battle's tables, not in how it looks: a gun, a machine gun, or both.
struct Mouths { bool cannon, mg; int store; };                  // store: whose ammunition the cannon uses
Mouths mouthsOf(int type, const Item& it);

inline uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
inline uint32_t hashOf(uint32_t a, uint32_t b = 0, uint32_t c = 0) { return scramble(scramble(scramble(a * 0x9e3779b1u + 7) ^ b * 0x85ebca77u) ^ c * 0xc2b2ae3du); }
inline float chance(uint32_t h) { return float(h >> 8) * (1.0f / 16777216.0f); }

}  // namespace units
