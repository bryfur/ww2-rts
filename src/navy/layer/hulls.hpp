// Ships as one sees them from near: hulls, wakes, smoke, the fire of their guns and what falls into the sea. Draws Game::vessels and the
// salvoes of the hour (navy::Navy::salvoes, blows); decides nothing.
#pragma once
#include "app/game.hpp"

namespace navy {
class Hulls {
public:
    void init(app::View& v);
    void update(app::View& v, app::Game& g);                    // once a frame, before any pass: adds to v.models
    void draw(app::View& v, app::Game& g);                      // inside the main pass
    void shutdown(Gpu& gpu);
    static constexpr double kReach = 60000;                     // metres of camera distance; beyond, only counters
};
}  // namespace navy
