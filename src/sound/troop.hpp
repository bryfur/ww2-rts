// One company near the camera as it is drawn, for whoever makes it heard: where it is, how it goes, what it consists of, and
// how much of that the player may know. src/units fills it in; muster() does without the pictures.
#pragma once
#include "sim/sim.hpp"
#include <vector>

namespace sound {
struct Troop {
    enum Way : uint8_t { Foot, Horse, Truck, Cycle, Bicycle, Own, Rail } way = Foot;      // Own: tanks and cars; Rail: an armoured train
    int64_t id = -1;                                            // the same as long as it is the same company, whatever battle it is in
    float x = 0, y = 0;                                         // metres from the corner of its ground
    float dirX = 1, dirY = 0;                                   // the way it faces, or marches
    float length = 0;                                           // of a column on a road, metres; 0: spread out
    float pace = 0;                                             // metres a minute
    float known = 0;                                            // 0: the player knows nothing of it, and nothing may tell him; 1: he sees it
    // What they are there for. Whoever is not Fighting never sings.
    enum Role : uint8_t { Fighting, Supply, Medical, Wounded, Captives, Guards, People, Airfield, Hospital, Dump, Railhead, Staff } role = Fighting;
    bool ours = false, firing = false, running = false;         // running: engines are on
    int16_t men = 0;
    uint8_t light = 0, heavy = 0, cars = 0, carts = 0;          // tracked vehicles, armoured cars, horse-drawn carts and guns
    bool here() const { return men > 0 || light || heavy || cars; }
};
Troop::Role roleOf(const char* service);                        // Outfit::service: "refugees", "medical"; what it does not know is Supply
// From the battle alone, one for each company.
void muster(const sim::Battle& before, const sim::Battle& now, float between, sim::Side player, int key, std::vector<Troop>& out);
}  // namespace sound
