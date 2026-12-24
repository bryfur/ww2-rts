// Whose land is whose on the map, and the lines between those who fight. Worked out by a thread whenever a square has changed hands, and drawn some
// frames later: together they take five to ten milliseconds.
#pragma once
#include "campaign/campaign.hpp"
#include <future>

class Terrain;

namespace app {
class Borders {
public:
    struct Line { std::vector<float> xy; bool ring = false, third = false; uint8_t left = 0, right = 0; };  // map metres, x y pairs; third: between two others; left, right: the two halves of a state, whose colours it has
    std::vector<Line> lines;                                    // as last drawn
    // Once a frame. `wait`: for pictures and scripts, which must show the same every time.
    // Land that changes hands by right, by a treaty or because the war of another start is on the table, is given to World::setOwners() here and nowhere
    // else: between two of the thread's tasks, for it reads what that writes.
    void follow(const campaign::Campaign& war, map::World& world, Terrain& terrain, uint8_t player, bool wait, int day = -1);     // day: Game::bordersOf
    void forget();                                              // another war begins or has been loaded
    struct Held {                                               // what the thread needs of the war
        std::vector<uint8_t> owner, law, drawn;                 // drawn: owners already on the map
        struct Land { std::string name; uint64_t foes, friends; bool fallen; };
        std::vector<Land> nations;
        uint8_t player;
        int day;                                                // on which this war's files begin
        bool first;                                             // nothing has been drawn of this war yet
        std::vector<std::pair<uint8_t, uint8_t>> halves;        // of a state that is in two: src/campaign/split.cpp
        bool half(uint8_t n) const { for (auto& h : halves) if (h.first == n || h.second == n) return true; return false; }
    };
    struct Drawn { uint32_t x = 0, y = 0, w = 0, h = 0; std::vector<uint8_t> out, owner, holders; std::vector<Line> lines; };        // holders: whose each of World::areas is by right
private:
    std::future<Drawn> busy_;
    std::vector<uint8_t> drawn_, holders_;                      // holders_: as last given to the map
    int version_ = -1, day_ = -1;
    bool first_ = true, stale_ = false;
};
}  // namespace app
