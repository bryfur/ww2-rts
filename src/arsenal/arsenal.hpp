// What a weapon of one's own can do, before anybody has built it: docs/arsenal.md. A library of its own: no map, no clock, and no files but data/arsenal (load.cpp).
// A drawing is a few choices (TankDraft, PlaneDraft, ShipDraft); what comes of it is a list of whole numbers (Tank, Plane, Vessel) that everything else goes by: the page, the laboratories, the
// economy, the battle and the file. Each is reckoned from a real model whose weight, speed and price are known, and only the difference is ours: an unchanged drawing is that model.
// Tanks are measured with the terms of the battle itself, src/sim/duel.hpp.
#pragma once
#include "calendar.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace arsenal {
constexpr int kNever = 1 << 20;

// ---- Tanks: tank.cpp ------------------------------------------------------------------------------------------
enum Purpose : uint8_t { Breakthrough, Infantry, Pursuit, AntiTank, kPurposes };          // AntiTank: the gun in the hull, and no turret
struct Gun {                                                    // data/arsenal/guns.tsv; the numbers of the battle are those of data/oob/weapons.tsv
    std::string nation, id, name, needs;
    int calibre = 0, pierce[3] = {}, range = 0, minutes = 0, velocity = 0, ring = 0, kg = 0, price = 0, from = 0;
    float barrel = 0, shots = 0, hit = 0, soft = 0, noise = 0, shell = 0;
    bool smoke = false;
};
struct Engine { std::string nation, id, name, needs; int hp = 0, kg = 0, from = 0; };
struct Hull {
    std::string nation, id, name, vehicle, design, needs, look, casemate, gun;
    int from = 0, kg = 0, ring = 0, front = 0, side = 0, hp = 0, bay = 0, gear = 0, road = 0, cross = 0, bears = 0, crew = 0, turret = 0, frail = 0, litres = 0, price = 0, steel = 0;
    float length = 0, width = 0, height = 0;
    uint8_t purpose = Breakthrough;                             // as it is built
    bool slope = false;
};
struct TankDraft {
    std::string hull, gun, engine;
    int16_t front = 0;                                          // millimetres
    uint8_t purpose = Breakthrough, gear = 0, men = 0, radio = 0;           // gear: 1 wider tracks and stronger springs; men in the turret; radio: 1 in every tank
    bool operator==(const TankDraft&) const = default;
};
struct Tank {
    int32_t kg = 0, front = 0, side = 0, road = 0, cross = 0, hp = 0, crew = 0, calibre = 0;
    int32_t pierce[3] = {};
    int32_t shots = 0, hit = 0, soft = 0;                       // rounds a minute in hundredths, thousandths that hit at 500 m, men in ten thousandths
    int32_t load = 0, stands = 0, litres = 0;                   // thousandths of what its springs bear; of a hundred, so many stand still after 200 km; on 100 km
    int32_t price = 0, steel = 0, hours = 0;                    // Reichsmark, kilograms, of work
    int32_t days = 0, risk = 0;                                 // of one team; thousandths that its trials fail
    int32_t from = 0;                                           // the day before which one of its parts cannot be had
    bool turret = true;
};
// Somebody it may meet: a tank or a gun that others have.
struct Foe { std::string name; int pierce[3] = {}, front = 0, side = 0; float shots = 3.5f, hit = 0.26f; bool gun = false; };        // gun: dug in, and no plate to go through

// ---- Aircraft: plane.cpp --------------------------------------------------------------------------------------
enum Duty : uint8_t { Fights, Escorts, Strikes, Bombs, kDuties };          // over our own land; far out; at the front; behind it
struct Frame {                                                  // data/arsenal/frames.tsv
    std::string nation, id, name, design, needs, engine, gun;
    int from = 0, kg = 0, wing = 0, hp = 0, bay = 0, speed = 0, climb = 0, reach = 0, bombs = 0, carries = 0, crew = 0, engines = 1, price = 0, steel = 0, aluminium = 0, duty = 0;       // wing: tenths of square metres; hp of one engine; climb: tenths of metres a second; reach: km there and back; carries: kg above what it weighs that its wings bear
    float span = 0, length = 0;
};
struct AeroEngine { std::string nation, id, name, needs; int hp = 0, kg = 0, from = 0; };
struct PlaneArms { std::string nation, id, name, needs; int kg = 0, punch = 0, from = 0, price = 0; };         // punch: kilograms of fire in three seconds, tenths
struct PlaneDraft {
    std::string frame, engine, arms;
    int16_t bombs = 0;                                          // kilograms
    uint8_t duty = Fights, tanks = 1, armour = 0;               // tanks: 0 small, 1 as it has, 2 large, 3 and one to drop; armour: 0 none, 1 the pilot, 2 engine and all
    bool operator==(const PlaneDraft&) const = default;
};
struct Plane {
    int32_t kg = 0, speed = 0, climb = 0, reach = 0, bombs = 0, punch = 0, hp = 0, engines = 1, crew = 1, load = 0, turns = 0;          // turns: kg on a square metre of wing
    int32_t armour = 0, losses = 0;                             // thousandths of those hit that come home all the same; of a hundred, so many crash or stand still in a month
    int32_t price = 0, steel = 0, aluminium = 0, hours = 0, days = 0, risk = 0, from = 0;
};

// ---- Ships: ship.cpp ------------------------------------------------------------------------------------------
enum ShipKind : uint8_t { Battleship, Carrier, HeavyCruiser, LightCruiser, Destroyer, Submarine, Escort, kShipKinds };
extern const char* const kShipKind[kShipKinds];                 // "battleship", as in data/oob/ships.tsv
int shipKind(std::string_view kind);                            // of a word of data/oob; -1
struct ShipGun { std::string nation, name; int calibre = 0, barrels = 0, range = 0, tonnes = 0; };         // data/arsenal/turrets.tsv: of one turret with its barbette and shells
struct NavyFacts { std::string nation; int pace = 1000, boats = 1000, crew = 1000, reach = 5000; };         // navies.tsv: how long its yards take, thousandths of Britain's; men; miles of a destroyer
struct ShipDraft {
    uint8_t kind = Destroyer, turrets = 4, flak = 1, asw = 1, reach = 1, tubes = 0, planes = 0;      // reach: 0 the home seas, 1 usual, 2 an ocean; flak, asw: 0 little, 1 usual, 2 much; planes: tens
    std::string gun;                                            // ShipGun::name
    int16_t belt = 0, knots = 0;                                // millimetres
    bool operator==(const ShipDraft&) const = default;
};
struct Vessel {
    int32_t kind = 0, tons = 0, length = 0, beam = 0, draught = 0, knots = 0, cruise = 0, range = 0, belt = 0, deck = 0;         // draught in decimetres
    int32_t guns = 0, calibre = 0, reach = 0, second = 0, secondCalibre = 0, flak = 0, tubes = 0, torpedoes = 0, mines = 0, asw = 0, men = 0, planes = 0;
    int32_t shaft = 0;                                          // horsepower
    int32_t steel = 0, price = 0, hours = 0, slip = 0, days = 0;             // tonnes; thousands of Reichsmark; thousands of hours; days on the slip and altogether, when nothing keeps her waiting
};
// The treaties: data/arsenal/treaties.tsv. What a state had signed, between two days. share: per cent of the whole tonnage of `of`'s fleet.
struct Treaty { std::string id, name, nation, of; int kind = -1, tons = 0, calibre = 0, from = 0, until = kNever, share = 0; };        // kind -1: every kind
struct Yard { std::string id, nation, name, town; int slips[3] = {}; double lon = 0, lat = 0; };          // yards.tsv: great, middle and small ones
struct Laid { std::string id, nation, name, cls, yard, source; int kind = 0, tons = 0, laid = 0, launched = kNever, done = kNever; bool sure = false; };       // laid.tsv: a ship of history. id: of data/oob; empty: no list there has her
struct Meant { std::string nation, name; Vessel v; };             // classes.tsv: ships that were laid down and never finished, or finished after 1941
struct Small { std::string id, name, many; int men = 0, tonnes = 0, lift = 0, price = 0, days = 0, from = 0; double length = 0, beam = 0; };       // smallcraft.tsv: what is built in rows: landing craft, troop transports
struct ShipNames { std::string nation; int kind = 0; std::vector<std::string> names; };

struct Data {
    std::vector<Hull> hulls;
    std::vector<Gun> guns;
    std::vector<Engine> engines;
    std::vector<Frame> frames;
    std::vector<AeroEngine> aero;
    std::vector<PlaneArms> arms;
    std::vector<ShipGun> turrets;
    std::vector<NavyFacts> navies;
    std::vector<Treaty> treaties;
    std::vector<Yard> yards;
    std::vector<Laid> laid;                                     // by day
    std::vector<ShipNames> names;
    std::vector<Meant> meant;
    std::vector<Small> small;                                   // campaign::Row::kind
    const Meant* meantBy(std::string_view nation, std::string_view name) const { for (auto& m : meant) if (m.nation == nation && m.name == name) return &m; return nullptr; }
    const ShipGun* turret(std::string_view nation, std::string_view name) const;
    const NavyFacts& navy(std::string_view nation) const;
    int yard(std::string_view id) const;                        // -1
    int slips(int yard, int size, int day) const;               // small ones grow in number as they did in history: as many as it had ships on at any time until half a year after that day
    const Hull* hull(std::string_view nation, std::string_view id) const;
    const Gun* gun(std::string_view nation, std::string_view id) const;
    const Engine* engine(std::string_view nation, std::string_view id) const;
    const Frame* frame(std::string_view nation, std::string_view id) const;
    const AeroEngine* aeroOf(std::string_view nation, std::string_view id) const;
    const PlaneArms* armsOf(std::string_view nation, std::string_view id) const;
};
bool load(const std::string& folder, Data& d, std::string& error);

// Aircraft.
PlaneDraft usual(const Frame& f);
std::vector<const AeroEngine*> engines(const Data& d, const Frame& f);
std::vector<const PlaneArms*> arms(const Data& d, const Frame& f);
Plane plane(const Data& d, std::string_view nation, const PlaneDraft& p);
std::vector<std::string> needs(const Data& d, std::string_view nation, const PlaneDraft& p);
std::string wrong(const Data& d, std::string_view nation, const PlaneDraft& p, const Plane& made);
int worth(const Plane& p, const Plane& than, int duty);
inline int reachOf(const Plane& p, bool bomber) { return p.reach * (bomber ? 6 : 9) / 10; }          // as the war's squadrons have it: data/campaign/air.tsv

// Ships.
int slipOf(int kind, int tons);                                 // 0 a great one, 1 a middle one, 2 a small one
ShipDraft usual(const Data& d, std::string_view nation, int kind);         // a ship of that kind as her navy builds them
std::vector<const ShipGun*> guns(const Data& d, std::string_view nation, int kind);          // that ships of that kind carry
struct Bounds { int turrets[2], belt[2], knots[2], tubes[2], planes[2]; };
Bounds bounds(int kind);
Vessel vessel(const Data& d, std::string_view nation, const ShipDraft& s);
int usualDays(const Data& d, std::string_view nation, int kind, int tons);          // from laying down to commission
int price(int kind, int tons);                                  // of a ship of history, thousands of Reichsmark
std::vector<const Treaty*> breaks(const Data& d, std::string_view nation, const Vessel& v, int day);       // the treaties that such a ship would break
// Tanks.
TankDraft usual(const Data& d, const Hull& h);                  // that hull as it is built
constexpr int kFronts[] = {8, 14, 20, 30, 40, 50, 60, 70, 80, 100, 120, 150, 180};        // what can be ordered; and what the hull has
int thicker(const Hull& h, int front, int by);                  // the next step
std::vector<const Engine*> engines(const Data& d, const Hull& h);          // that fit into it, the weakest first
bool fits(const Hull& h, const Gun& g, bool turret);
Tank tank(const Data& d, std::string_view nation, const TankDraft& t);
std::string wrong(const Data& d, std::string_view nation, const TankDraft& t, const Tank& made);            // why it cannot be signed; "" if it can
std::vector<std::string> needs(const Data& d, std::string_view nation, const TankDraft& t);                 // programmes of data/research
int through(const int32_t (&pierce)[3], int plate);             // from how many metres on a shot goes through more often than not; 0: not even at 100 m
struct Duel { int ours = 10, theirs = 10, minutes = 0; };       // how many of ten are left when one side breaks off
Duel duel(const Tank& t, const Foe& f, int metres);
// What one is worth against another in the war at large, thousandths: by what both do to such a foe and he to them, by what they do to infantry, by their speed, and by how many arrive.
int worth(const Tank& t, const Tank& than, const Foe& f);
}  // namespace arsenal
