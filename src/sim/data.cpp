// Weapons, vehicles and company types of September 1939. Ranges, armour and penetration are rounded from memory of
// commonly quoted figures and still need sources; effects per minute are starting values, tuned with the battle runner.
#include "sim.hpp"
#include <cstring>

namespace sim {
enum { kRifle, kLmg, kHmg, kMortar, kAt37pl, kAt37de, kAtRifle, kField75, kHow105, kTankMg, kTank20, kTank75, kCar37, kTrainGun, kWeapons };
const Weapon weapons[] = {
    // name                      range  soft  noise shots hit500  p100 p500 p1000 indirect minutes
    {"rifles",                     500, 0.0045f, 2.0f, 0,   0,       0,   0,   0,  false, 240},
    {"light machine guns",         800, 0.045f, 3.0f, 0,   0,       0,   0,   0,  false, 150},
    {"heavy machine guns",        1800, 0.095f, 3.4f, 0,   0,       0,   0,   0,  false, 180},
    {"81 mm mortars",             2800, 0.200f, 2.4f, 0,   0,       0,   0,   0,  true,   70},
    {"37 mm Bofors",              1200, 0.025f, 1.5f, 3,   0.24f,  40,  33,  26,  false,  60},
    {"37 mm Pak 36",              1200, 0.025f, 1.5f, 3,   0.23f,  38,  30,  22,  false,  60},
    {"anti-tank rifles",           300, 0.002f, 1.0f, 3,   0.05f,  28,  14,   0,  false,  50},
    {"75 mm field guns",          8000, 0.280f, 2.3f, 4,   0.30f,  62,  54,  44,  true,  110},
    {"105 mm howitzers",          9500, 0.500f, 2.4f, 2,   0.13f,  46,  42,  38,  true,   90},
    {"tank machine guns",          800, 0.050f, 3.4f, 0,   0,       0,   0,   0,  false, 150},
    {"20 mm tank guns",            900, 0.060f, 3.0f, 8,   0.20f,  28,  18,  10,  false, 100},
    {"75 mm tank guns",           1600, 0.300f, 2.4f, 4,   0.30f,  42,  38,  34,  false,  80},
    {"37 mm car guns",             900, 0.030f, 2.0f, 5,   0.23f,  26,  18,  12,  false,  70},
    {"train guns",                7000, 0.350f, 2.6f, 5,   0.32f,  62,  54,  44,  true,  160},
};
enum { kPz1, kPz2, kPz4, kPzCommand, kSdkfz, kTks, kWz34, kTrainCar, kVehicles };
const Vehicle vehicles[] = {
    {"Panzer I",          13, 13, 37, 18, 2, kTankMg, -1},
    {"Panzer II",         15, 14, 40, 19, 3, kTankMg, kTank20},
    {"Panzer IV",         30, 20, 40, 18, 5, kTankMg, kTank75},
    {"command tank",      13, 13, 37, 18, 3, kTankMg, -1},
    {"armoured car",      14,  8, 80, 20, 3, kTankMg, kTank20},
    {"TKS tankette",      10,  8, 45, 20, 2, kHmg, -1},
    {"wz. 34 car",         8,  6, 50, 14, 2, kLmg, kCar37},
    {"train wagon",       25, 20, 45, 45, 30, kHmg, kTrainGun},
};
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
    {"Polish armoured car squadron", Branch::ArmouredCar, 45, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kWz34, 8}, {-1, 0}, {-1, 0}},       350, 120},
    {"armoured train",         Branch::Train,      190, {{-1, 0}, {-1, 0}, {-1, 0}, {-1, 0}}, {{kTrainCar, 4}, {-1, 0}, {-1, 0}},         500, 300},
};
int typeByName(const char* n) {
    for (size_t i = 0; i < sizeof types / sizeof *types; ++i) if (!std::strcmp(types[i].name, n)) return int(i);
    return -1;
}
static_assert(sizeof weapons / sizeof *weapons == kWeapons && sizeof vehicles / sizeof *vehicles == kVehicles);
}  // namespace sim
