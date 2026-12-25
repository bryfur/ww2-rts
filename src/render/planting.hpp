// Which model made in Blender stands for each house and tree of the map, and the order in which a tile's things are drawn:
// by model, and within a model by squares of 60 m along a curve, so that neighbours at one level of detail are one draw.
#pragma once
#include "map/world.hpp"
#include "pack.hpp"
#include <string>
#include <vector>

namespace render {

struct Planted {
    static constexpr int kSide = 16, kSquares = kSide * kSide;
    struct Group { uint32_t model, first; float fit; uint16_t at[kSquares + 1]; uint8_t kind; };          // kind: map::ThingKind of the first of them; things [first + at[q], first + at[q + 1]) stand in square q; fit: the model's scale at the thing's scale 1
    std::vector<Group> groups;
};

class Planting {
public:
    // Reads data/map/plants.tsv, or for a further chart plants_asia.tsv after it; the houses' names come from the world's regions. False if the pack has nothing for the map.
    bool init(const Pack& pack, const map::World& world, const std::vector<std::string>& plants);
    // Sorts the things of a tile: first those drawn with the shapes built in C++, by kind, tile.count of each; then the groups.
    // From any thread.
    void sort(map::Tile& tile, Planted& out) const;
    // The square of a place in the tile, 0..kSide - 1 each way, on a Z curve; and back.
    static uint32_t square(uint32_t x, uint32_t y) { return spread(x) | spread(y) << 1; }
    static void corner(uint32_t q, uint32_t& x, uint32_t& y) { x = gather(q), y = gather(q >> 1); }

    // The model that stands for one of them; `many`: how many trees share its square of 60 m. -1: a shape built in C++. fit: its scale at the thing's scale 1.
    int modelOf(const map::Thing& t, int many, float& fit) const;

private:
    static uint32_t spread(uint32_t v) { v = (v | v << 2) & 0x33, v = (v | v << 1) & 0x55; return v; }
    static uint32_t gather(uint32_t v) { v &= 0x55, v = (v | v >> 1) & 0x33, v = (v | v >> 2) & 0x0f; return v; }
    enum Where { Wood, Field, Small_, kWheres };
    std::vector<uint32_t> weight_;                              // by model
    uint32_t pick(const std::vector<uint32_t>& of, uint32_t chance) const;
    std::vector<uint32_t> houses_[map::kThingKinds][map::kMostRegions];        // by region
    std::vector<uint32_t> plants_[map::kThingKinds][kWheres][map::kMostRegions];       // by region too
    std::vector<uint32_t> ruins_[map::kMostRegions];                           // of bunkers, by region
    std::vector<int> fixtures_;                                 // the same of World::fixtureModels
    std::vector<int> marks_;                                    // the model of each of the world's landmarks, -1: none
    std::vector<float> fit_;                                    // of plants, by model
};
}  // namespace render
