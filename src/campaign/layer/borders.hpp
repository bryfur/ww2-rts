// Whose land is whose on the map, and the lines between those who fight. Worked out by a thread whenever a square has changed hands, and drawn some
// frames later: together they take five to ten milliseconds.
#pragma once
#include "campaign/campaign.hpp"
#include <future>

class Terrain;

namespace app {
class Borders {
public:
    struct Line { std::vector<float> xy; bool ring = false, third = false; };  // map metres, x y pairs; third: between two others
    std::vector<Line> lines;                                    // as last drawn
    // Once a frame. `wait`: for pictures and scripts, which must show the same every time.
    void follow(const campaign::Campaign& war, const map::World& world, Terrain& terrain, uint8_t player, bool wait);
    void forget();                                              // another war begins or has been loaded
    struct Held {                                               // what the thread needs of the war
        std::vector<uint8_t> owner, law, drawn;                 // drawn: owners already on the map
        struct Land { std::string name; uint64_t foes, friends; bool fallen; };
        std::vector<Land> nations;
        uint8_t player;
        bool first;                                             // nothing has been drawn of this war yet
    };
    struct Drawn { uint32_t x = 0, y = 0, w = 0, h = 0; std::vector<uint8_t> out, owner; std::vector<Line> lines; };
private:
    std::future<Drawn> busy_;
    std::vector<uint8_t> drawn_;
    int version_ = -1;
    bool first_ = true, stale_ = false;
};
}  // namespace app
