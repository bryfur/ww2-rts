// What kind of land lies around a point: woods, fields, houses, water. Reads map tiles, so it belongs off the main thread.
#pragma once
#include "director.hpp"
#include "map/world.hpp"

namespace sound {
class Survey {
public:
    explicit Survey(map::World& w) : world_(&w) {}
    void on(std::shared_ptr<map::World> w);                     // the chart one looks at now
    Land around(double x, double y, double radius);             // map metres
private:
    struct Kept { uint64_t key = ~0ull, used = 0; std::unique_ptr<map::Tile> tile; };
    map::World* world_;
    std::shared_ptr<map::World> held_;
    Kept kept_[4];
    uint64_t clock_ = 0;
};
}  // namespace sound
