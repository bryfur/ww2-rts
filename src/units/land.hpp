// The ground in detail, as the figures need it: tree trunks, houses, water, the edges of woods. Taken from the same
// map tiles the terrain is drawn from, one square kilometre at a time, in the background.
#pragma once
#include "map/world.hpp"
#include <future>
#include <memory>
#include <unordered_map>
#include <vector>

namespace units {

class Land {
public:
    ~Land() { if (busy_.valid()) busy_.wait(); }
    void want(map::World& world, double x, double y);           // the tiles around a place on the map; they come some frames later
    void load(map::World& world, double x, double y);           // this tile, now
    int tiles() const { return int(tiles_.size()); }            // grows when one comes in

    // Everything below is in metres on the battle's ground, whose corner lies here.
    double ox = 0, oy = 0;
    bool has(float x, float y) const { return tile(ox + x, oy + y); }
    bool wood(float x, float y) const { return cover(x, y) == map::Tree; }
    bool water(float x, float y) const { return cover(x, y) == map::Water; }
    // Metres from the nearest trunk or wall, less than 0 inside a house; no more than `cap`.
    float clearance(float x, float y, float cap) const;
    // The same for vehicles, out of a chart with a value every metre: right to some 0.2 m, up to kFar, and many times quicker.
    float space(float x, float y, float cap) const;
    static constexpr float kFar = 5;
    // The nearest place with that much room, and dry unless wading is allowed.
    void settle(float& x, float& y, float room, bool wade) const;
    // From open ground or deep wood to just inside the wood's edge on the side of `dir`, if that is no more than 42 m away.
    bool edge(float& x, float& y, float dir) const;
    // Behind the nearest house or wall, seen from `dir`, no more than `reach` away: at a corner of the one, along the other.
    // `taken`: where others are already. It adds this one.
    enum Shelter : uint8_t { None, Corner, Wall, Ditch };
    Shelter shelter(float& x, float& y, float dir, float reach, std::vector<std::pair<float, float>>& taken) const;
    // Houses near a place, the nearest first: the middle of a yard beside each, and which way its wall runs.
    struct Yard { float x, y, along; };
    std::vector<Yard> yards(float x, float y, float reach, size_t most) const;
    // A way from one place to another round what stands between: how far to the left to keep at evenly spaced points.
    // False if the straight line is clear.
    bool route(float x0, float y0, float x1, float y1, float room, std::vector<float>& left) const;

private:
    static constexpr int kGrid = 128, kBlocks = 32, kRim = 24;  // cells for trees and for houses along a tile
    struct House { float x, y, l, w, c, s; bool low; };        // low: a wall
    struct Tile {
        std::vector<uint32_t> first, block;                     // where a cell's trees and houses start
        std::vector<std::pair<float, float>> trees;             // metres in the tile
        std::vector<House> houses;
        std::vector<uint8_t> cover;
        std::vector<int8_t> space;                              // clearance of its own trees and houses in sixteenths of a metre, one a metre and kRim more on every side, for a house may reach far over the edge
    };
    static std::shared_ptr<Tile> read(map::World& world, int64_t x, int64_t y);
    const Tile* tile(double x, double y) const;
    int cover(float x, float y) const;
    static int64_t key(double x, double y);
    std::unordered_map<int64_t, std::shared_ptr<Tile>> tiles_;
    std::unordered_map<int64_t, bool> asked_;
    void taken(const std::shared_ptr<Tile>& t);
    float widest_ = 6;                                          // half the length of the largest house so far
    mutable int64_t near_ = -1;                                 // the tile asked about last
    mutable const Tile* nearest_ = nullptr;
    std::future<std::shared_ptr<Tile>> busy_;
    int64_t coming_ = 0;
};
}  // namespace units
