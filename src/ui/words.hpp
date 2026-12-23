// What a unit is doing, in the words of a report.
#pragma once
#include "paint.hpp"
#include "saying.hpp"

namespace ui {
// The private phases of a battalion's task (src/sim/command.cpp).
enum Phase { Forming, Attacking, PullingBack, Gathering, Holding };

class Words {
public:
    void init(const map::World& world, const app::Game& game);
    std::string near(double x, double y) const;                 // "Mokra Druga", "1.5 km W of Popowice"; map metres
    std::string near(const app::Game& g, int32_t x, int32_t y) const { return near(g.scene.x + x, g.scene.y + y); }     // ground metres
    std::string at(double x, double y) const;                   // "at Mokra Druga", "1.5 km W of Popowice"
    std::string at(const app::Game& g, int32_t x, int32_t y) const { return at(g.scene.x + x, g.scene.y + y); }
    // "3./1. Infantry" of "3./1. Infantry 30th Infantry Division": without the staff above, wherever that stands beside it or goes without saying.
    static std::string bare(const app::Game& g, const sim::Company& c);
    static std::string bare(const app::Game& g, const sim::Battalion& b);
    std::string goal(const app::Game& g, int32_t x, int32_t y) const;           // "Mokra Druga", "a point 1.5 km W of Popowice"
    std::string doing(const app::Game& g, const sim::Company& c) const;
    std::string doing(const app::Game& g, const sim::Battalion& b) const;
    struct Place { std::string name; double x, y; };
    std::vector<Place> places;
};
const char* state(const sim::Company& c);                       // one word
std::string capital(std::string s);
std::string shortName(std::string s);                         // for the map: "I./Pz 36", "Recon Bn 7"
std::string tiny(std::string name);                             // shorter still, for a place an inch wide: "I./Pz 35", "Recon 7"
std::string article(const std::string& s);                      // "an uhlan squadron"
}  // namespace ui
