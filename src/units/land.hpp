// The ground in detail, as the figures need it: tree trunks, houses, water, the edges of woods. Taken from the same
// map tiles the terrain is drawn from, one square kilometre at a time, in the background.
#pragma once
#include "map/world.hpp"
#include "physics/heap.hpp"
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
    int cover(float x, float y) const;                          // map::Cover there
    bool pale(float x, float y, float month) const;             // stubble, against which khaki and grey do not show
    int tiles() const { return read_; }            // grows when one comes in
    // What the war has left of the houses and trees, by whoever keeps count of it; null: all stand. A tile in which something changed is
    // worked out anew in the background, no more than one at a time.
    const physics::Lefts* left = nullptr;
    // tiles(), and more for everything that has fallen since within some 250 m of there. Grows, never shrinks.
    int seen(float x, float y) const;
    // What is parked or lies about, which the map does not know: nobody stands in it. All of it each time; map metres, half its length and width, its bearing.
    struct Lot { double x, y; float l, w, turn; bool operator==(const Lot&) const = default; };
    void parked(const std::vector<Lot>& all);

    // Everything below is in metres on the battle's ground, whose corner lies here.
    double ox = 0, oy = 0;
    bool has(float x, float y) const { return tile(ox + x, oy + y); }
    bool wood(float x, float y) const { return cover(x, y) == map::Tree; }
    bool water(float x, float y) const { return cover(x, y) == map::Water; }
    // Metres from the nearest trunk or wall, less than 0 inside a house; no more than `cap`.
    float clearance(float x, float y, float cap) const;
    // The same for vehicles, out of a chart with a value every metre: right to some 0.2 m, up to kFar, and many times quicker.
    // `tracks`: a heap of rubble or a fallen trunk is dear to go over but not closed.
    float space(float x, float y, float cap, bool tracks = false) const;
    // The same to rubble and fallen trunks alone, for whoever wants to stay clear of them: pits, tents, a place to park.
    float rubble(float x, float y, float cap) const { return ruined_ ? chart(x, y, cap, &Tile::rough) : cap; }
    // How high the rubble lies there, over the ground; 0 nearly everywhere, and quick.
    float heap(float x, float y) const;
    static constexpr float kFar = 5;
    // The nearest place with that much room, and dry unless wading is allowed.
    void settle(float& x, float& y, float room, bool wade) const;
    // From open ground or deep wood to just inside the wood's edge on the side of `dir`, if that is no more than 42 m away.
    bool edge(float& x, float& y, float dir) const;
    // Behind the nearest house, wall, fallen trunk or stump of a ruin, seen from `dir`, no more than `reach` away: at a corner of the one, along the other.
    // `taken`: where others are already. It adds this one.
    enum Shelter : uint8_t { None, Corner, Wall, Ditch };
    Shelter shelter(float& x, float& y, float dir, float reach, std::vector<std::pair<float, float>>& taken) const;
    // Houses near a place, the nearest first: the middle of a yard beside each, and which way its wall runs.
    struct Yard { float x, y, along; };
    std::vector<Yard> yards(float x, float y, float reach, size_t most) const;
    std::vector<std::pair<float, float>> bunkers(float x, float y, float reach, size_t most) const;     // the nearest first
    // A way from one place to another round what stands between: how far to the left to keep at evenly spaced points.
    // False if the straight line is clear.
    bool route(float x0, float y0, float x1, float y1, float room, std::vector<float>& left, bool tracks = false, float part = 1) const;

private:
    static constexpr int kGrid = 128, kBlocks = 32, kRim = 24;  // cells for trees and for houses along a tile
    struct House { float x, y, l, w, c, s; bool low, bunker; };      // low: a wall
    template <class F> void around(float x, float y, float reach, F&& f) const;    // f(house, x, y, distance) for each within reach of a place
    struct Tile {
        std::vector<uint32_t> first, block;                     // where a cell's trees and houses start
        std::vector<std::pair<float, float>> trees;             // metres in the tile
        std::vector<House> houses;
        std::vector<uint8_t> cover;
        map::Look look;
        std::vector<map::Thing> things;                         // as the map has them, for the next time
        std::shared_ptr<const physics::Left> left;              // what is taken into account of it
        std::vector<std::pair<uint32_t, uint32_t>> over;        // sorted: a block of houses, and which ruin reaches into it
        std::vector<physics::Heap::Stub> stubs;                 // what of all this one can kneel behind: of ruins and along trunks, by blocks
        std::vector<uint32_t> stub;
        std::vector<int8_t> rough, stands;                      // charts as below, empty where nothing has fallen: to rubble and trunks; to what still stands of a ruin
        std::vector<int8_t> space;                              // clearance of its own trees and houses in sixteenths of a metre, one a metre and kRim more on every side, for a house may reach far over the edge
    };
    static std::shared_ptr<Tile> read(map::World& world, int64_t x, int64_t y, std::shared_ptr<const physics::Left> left, std::shared_ptr<const Tile> old);
    static void ruin(Tile& t);
    std::shared_ptr<const physics::Left> leftOf(int64_t key) const;
    float chart(float x, float y, float cap, std::vector<int8_t> Tile::*of) const;
    const Tile* near(int64_t key) const { if (key != near_) { const auto it = tiles_.find(key); near_ = key, nearest_ = it == tiles_.end() ? nullptr : it->second.get(); } return nearest_; }
    const Tile* tile(double x, double y) const;
    static int64_t key(double x, double y);
    std::unordered_map<int64_t, std::shared_ptr<Tile>> tiles_;
    std::unordered_map<int64_t, double> asked_;                 // when somebody stood near last, seconds
    static constexpr size_t kKept = 64;
    int read_ = 0;                                              // tiles so far: more only, also when some are dropped
    void drop(double now);
    void taken(int64_t key, std::shared_ptr<Tile> t);
    bool ruined_ = false;                                       // anywhere
    std::vector<Lot> lots_;
    std::unordered_map<int64_t, std::vector<uint32_t>> lotsAt_;       // by squares of 16 m, wherever one is within 5 m
    float lot(double wx, double wy, float cap) const;                 // map metres
    std::unordered_map<int64_t, int> fell_;                     // by squares of 128 m
    float widest_ = 6;                                          // half the length of the largest house so far
    mutable int64_t near_ = -1;                                 // the tile asked about last
    mutable const Tile* nearest_ = nullptr;
    std::future<std::shared_ptr<Tile>> busy_;
    int64_t coming_ = 0;
};
}  // namespace units
