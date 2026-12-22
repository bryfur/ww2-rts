// What stands about without being anybody's company, and aircraft on and over their fields: app::Game::things.
#pragma once
#include "figures.hpp"
#include <unordered_map>

namespace units {
class Things {
public:
    void draw(app::View& v, const app::Game& g, const Moment& m, Figures& f);
    int count = 0;
private:
    struct Was { double x, y; float z = 0, turned = 0, runs = 0; int seen = 0; };       // turned: of propeller or wheels; runs: seconds on the screen until its engine is off
    std::unordered_map<uint64_t, Was> was_;
    int frame_ = 0;
};
}  // namespace units
