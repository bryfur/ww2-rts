// Weapons, vehicles and company types of September 1939.
//
// Penetration is millimetres of plate at 30 degrees, so it is compared with plate thickness as built.
//   Bofors: 45 mm at 200 m, 40 at 400, 29 at 1000 (Swedish AP-T m/38, en.wikipedia.org/wiki/Bofors_37_mm_anti-tank_gun).
//   Pak 36: 49 mm at 100 m, 40 at 500, 30 at 1000 (upright plate, en.wikipedia.org/wiki/3.7_cm_Pak_36), less a fifth for the slope.
//   wz. 35 rifle: 33 mm upright at 100 m, 15 mm at 30 degrees at 300 m; 8-10 shots a minute, three to a squadron
//     (en.wikipedia.org/wiki/Wz._35_anti-tank_rifle).
//   2 cm KwK 30: 23 mm at 100 m, 14 at 500 (en.wikipedia.org/wiki/2_cm_KwK_30).
//   7.5 cm KwK 37: 41, 38, 35 mm, from memory of the usual table; the page en.wikipedia.org/wiki/7.5_cm_KwK_37 only has later shells.
//   75 mm wz. 1897, 105 mm howitzer, train guns, 37 mm Puteaux: no table found, estimated from muzzle velocity and calibre.
// Ranges: wz. 1897 8,500 m effective, leFH 18 10,675 m (their pages); less here, for what a battery can watch and correct.
// Ammunition: a Panzer II carries 180 rounds of 20 mm (en.wikipedia.org/wiki/Panzer_II), a TKS 2,000 of 7.92 mm
// (en.wikipedia.org/wiki/TKS): 15 to 30 minutes of firing. Minutes for the others are estimates.
// Field guns were poor anti-tank guns: slow to swing, with sights for other work; the gunners of the 2nd Horse Artillery
// noted that long-range fire at tanks did little (pl.wikipedia.org/wiki/2_Dywizjon_Artylerii_Konnej).
// A minute of a battery's fire is two or three rounds a gun, so its 90 minutes are the 225 rounds of one issue for a light
// field howitzer (from memory, to be confirmed); the column has one more for the day.
// "soft", "noise", "shots" and "hit500" are ours: effects of one weapon in one minute, fitted with the battle runner.
#include "sim.hpp"
#include <cstring>

namespace sim {
enum { kRifle, kLmg, kHmg, kMortar, kAt37pl, kAt37de, kAtRifle, kField75, kHow105, kTankMg, kTank20, kTank75, kCar37, kTrainGun, kTksMg, kWeapons };
const Weapon weapons[] = {
    // name                      range  soft  noise shots hit500  p100 p500 p1000 indirect minutes
    {"rifles",                     500, 0.0045f, 2.0f, 0,   0,       0,   0,   0,  false, 240},
    {"light machine guns",         800, 0.045f, 3.0f, 0,   0,       0,   0,   0,  false, 150},
    {"heavy machine guns",        1800, 0.095f, 3.4f, 0,   0,       0,   0,   0,  false, 180},
    {"81 mm mortars",             2800, 0.200f, 2.4f, 0,   0,       0,   0,   0,  true,   70},
    {"37 mm Bofors",              1200, 0.025f, 1.5f, 3,   0.20f,  47,  38,  29,  false,  60},
    {"37 mm Pak 36",              1200, 0.025f, 1.5f, 3,   0.19f,  39,  32,  24,  false,  60},
    {"anti-tank rifles",           300, 0.002f, 1.0f, 3,   0.05f,  26,  10,   0,  false,  50},
    {"75 mm field guns",          8000, 0.200f, 3.0f, 3,   0.08f,  62,  54,  44,  true,  110},
    {"105 mm howitzers",          9500, 0.400f, 3.0f, 2,   0.10f,  46,  42,  38,  true,   90},
    {"tank machine guns",          800, 0.050f, 3.4f, 0,   0,       0,   0,   0,  false,  30},
    {"20 mm tank guns",            900, 0.060f, 3.0f, 8,   0.20f,  23,  14,   8,  false,  25},
    {"75 mm tank guns",           1600, 0.300f, 2.4f, 4,   0.30f,  41,  38,  35,  false,  30},
    {"37 mm car guns",             900, 0.030f, 2.0f, 5,   0.23f,  21,  15,  10,  false,  20},
    {"train guns",                7000, 0.590f, 3.0f, 6,   0.20f,  58,  50,  42,  true,  100},      // a 75 mm gun and a 100 mm howitzer
    {"tankette machine guns",     1000, 0.070f, 3.4f, 0,   0,       0,   0,   0,  false,  20},
};
enum { kPz1, kPz2, kPz4, kPzCommand, kSdkfz, kTks, kWz34, kTrainCar, kWz34Gun, kTrainAssault, kVehicles };
// Plate from en.wikipedia.org: Panzer I 13 mm; Panzer II A-C 14.5 mm all round; Panzer IV B and C 30 mm front, 15 mm side;
// TKS 10 mm, 8 on the sides; wz. 34 6 to 8 mm (pl.wikipedia.org). Speeds from the same pages, off the road where given.
const Vehicle vehicles[] = {
    {"Panzer I",          13, 13, 37, 18, 2, kTankMg, -1},
    {"Panzer II",         15, 14, 40, 19, 3, kTankMg, kTank20},
    {"Panzer IV",         30, 15, 40, 18, 5, kTankMg, kTank75},
    {"command tank",      13, 13, 37, 18, 3, kTankMg, -1},
    {"armoured car",      14,  8, 80, 20, 3, kTankMg, kTank20},
    {"TKS tankette",      10,  8, 45, 20, 2, kTksMg, -1},
    {"wz. 34 car",         8,  6, 50, 14, 2, kTksMg, -1},
    {"artillery wagon",   25, 20, 45, 45, 30, kHmg, kTrainGun},
    {"wz. 34 gun car",     8,  6, 50, 14, 2, kCar37, -1},
    {"assault wagon",     25, 20, 45, 45, 30, kHmg, -1},
};
// A cavalry regiment had 874 men and 4 anti-tank guns, a third or so of them holding horses or behind the line
// (en.wikipedia.org/wiki/Polish_cavalry_brigade_order_of_battle_in_1939). Tank companies share out the 183 Panzer I,
// 130 Panzer II, 12 Panzer IV and 16 command tanks of the 4th Panzer Division (its page). The train: two 75 mm guns, two
// 100 mm howitzers and about 19 machine guns (pl.wikipedia.org/wiki/Pociag_pancerny_nr_53). The rest is estimated.
const CompanyType types[] = {
    {"light tank company",     Branch::Tank,       90,  {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kPz1, 12}, {kPz2, 8}, {kPzCommand, 1}}, 230, 130},
    {"mixed tank company",     Branch::Tank,       95,  {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kPz1, 11}, {kPz2, 9}, {kPz4, 3}},       230, 120},
    {"motorised rifle company", Branch::MotorRifle, 180, {{kRifle, 110}, {kLmg, 12}, {kHmg, 2}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},    350, 55},
    {"German machine-gun company", Branch::MachineGun, 160, {{kRifle, 50}, {kHmg, 8}, {kMortar, 6}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}}, 350, 45},
    {"motorcycle company",     Branch::MotorRifle, 170, {{kRifle, 100}, {kLmg, 12}, {kHmg, 2}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},    450, 55},
    {"armoured car company",   Branch::ArmouredCar, 90, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kSdkfz, 18}, {-1, 0}, {-1, 0}},          450, 150},
    {"German anti-tank company", Branch::AntiTank, 120, {{kRifle, 50}, {kAt37de, 12}, {kLmg, 4}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},  300, 30},
    {"German engineer company", Branch::Engineer,  170, {{kRifle, 110}, {kLmg, 9}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},       300, 50},
    {"105 mm battery",         Branch::Artillery,  140, {{kHow105, 4}, {kLmg, 2}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},        250, 20},
    {"uhlan squadron",         Branch::Cavalry,    135, {{kRifle, 85}, {kLmg, 4}, {kAtRifle, 3}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},  200, 55},
    {"cavalry machine-gun squadron", Branch::MachineGun, 150, {{kRifle, 40}, {kHmg, 12}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}}, 180, 40},
    {"cavalry anti-tank platoon", Branch::AntiTank, 40, {{kRifle, 16}, {kAt37pl, 4}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},      180, 30},
    {"Polish rifle company",   Branch::Rifle,      190, {{kRifle, 130}, {kLmg, 9}, {kAtRifle, 3}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}}, 75, 50},
    {"Polish machine-gun company", Branch::MachineGun, 170, {{kRifle, 50}, {kHmg, 12}, {kMortar, 2}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}}, 75, 40},
    {"horse artillery battery", Branch::Artillery, 150, {{kField75, 4}, {kLmg, 2}, {-1, 0}, {-1, 0}}, {{-1, 0}, {-1, 0}, {-1, 0}},       180, 20},
    {"tankette squadron",      Branch::Tankette,    45, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kTks, 13}, {-1, 0}, {-1, 0}},             300, 130},
    {"Polish armoured car squadron", Branch::ArmouredCar, 45, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kWz34, 5}, {kWz34Gun, 3}, {-1, 0}},       350, 120},
    {"armoured train",         Branch::Train,      190, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kTrainCar, 2}, {kTrainAssault, 2}, {-1, 0}},         500, 300},
};
int typeByName(const char* n) {
    for (size_t i = 0; i < sizeof types / sizeof *types; ++i) if (!std::strcmp(types[i].name, n)) return int(i);
    return -1;
}
int typeCount() { return int(sizeof types / sizeof *types); }
static_assert(sizeof weapons / sizeof *weapons == kWeapons && sizeof vehicles / sizeof *vehicles == kVehicles);
}  // namespace sim
