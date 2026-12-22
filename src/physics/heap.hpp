// What is left of houses and trees, as ground to walk, drive and hide on. A ruin's shape is that of its model, so whatever a figure goes
// round, climbs or kneels behind is what one sees there. Worked out by src/physics/layer, used by src/units/land.*; no battle hears of it.
#pragma once
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace physics {
// One ruin's model from above, over squares of half a metre, in its own metres.
struct Heap {
    static constexpr float kCell = 0.5f, kStep = 0.05f, kClosed = 1.1f, kRough = 0.45f;       // metres: what nobody climbs; what no wheel does [set by eye]
    float x0 = 0, y0 = 0;                                       // the corner of the first square
    int w = 0, h = 0;
    std::vector<uint8_t> top;                                   // its highest surface, in steps
    std::vector<uint8_t> walk;                                  // where a foot stands, without edges, in steps: what is closed counts as little as its neighbours do
    struct Stub { float x, y; };
    std::vector<Stub> stubs;                                    // of walls, high enough to kneel behind; no closer than 1.2 m together
    float at(float x, float y) const;                           // walk there, metres; 0 outside
};
// Three corners a triangle, x y z each.
Heap heapOf(const std::vector<float>& corners);

// All of it in one tile of level map::kThings, in metres from its south-west corner.
struct Left {
    uint64_t turn = 0;                                          // greater when something has changed
    struct Gone { uint16_t x, y; uint8_t kind; auto operator<=>(const Gone&) const = default; };        // as in map::Thing: it stands no longer
    std::vector<Gone> gone;                                     // sorted
    struct Ruin { float x, y, c, s, scale; std::shared_ptr<const Heap> heap; };
    std::vector<Ruin> ruins;
    struct Trunk { float x, y, turn, length; };                 // it lies from there on, towards `turn`
    std::vector<Trunk> trunks;
};
using Lefts = std::unordered_map<uint64_t, std::shared_ptr<const Left>>;       // by tile, y << 32 | x
}  // namespace physics
