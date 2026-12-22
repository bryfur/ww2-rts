// The way a column really takes. The battle marches companies along the cheapest squares and knows nothing of roads; the
// picture leads them along the nearest ones, over bridges and through fords, and across country where there is none. It never
// strays far: a column is drawn within some 250 m of where the battle has it.
#pragma once
#include "cast.hpp"
#include "map/world.hpp"
#include "sim/sim.hpp"
#include <functional>
#include <vector>

namespace units {

// A line on the ground with its length worked out. `half`: half the width of the road there, 0 across country.
struct Way {
    std::vector<Spot> p;
    std::vector<float> at, half;
    bool empty() const { return p.size() < 2; }
    float length() const { return at.empty() ? 0 : at.back(); }
    void add(Spot q, float h);
    void join(const Way& o);                                    // its end is where the other begins
    void cut(float from, float to);                             // keeps only this part; what was at `from` is at 0
    void turn();                                                // end for end
    size_t piece(float s) const;                                // the one that s lies on
    Spot point(float s, float* heading = nullptr) const;        // beyond the ends it goes straight on
    float width(float s) const { return empty() ? 0 : half[piece(s)]; }
    // Where between the two one is closest to q. `within`: whoever only wants to know of a way so near gets the same answer much sooner; if there is none, off is large.
    float nearest(Spot q, float from, float to, float* off = nullptr, float within = 1e9f) const;
};

class Roads {
public:
    // Everything on a battle's ground; its corner on the map and its size in metres. May run in the background.
    void read(const map::World& world, double x, double y, float w, float h);
    bool known() const { return known_; }
    // From one place along a guide to its end, as somebody would go who prefers roads. False if there is no telling.
    bool lead(const sim::Ground& g, Spot from, const std::vector<Spot>& guide, bool toRoad, Way& out) const;
    // The nearest point of a road, if it is no further than `reach`.
    bool near(Spot q, float reach, Spot& on, float* half = nullptr, float* heading = nullptr) const;
    // Height above sea of the deck, if there is a bridge under (or over) this place; else `ground`.
    float deck(float x, float y, float ground) const;

private:
    struct Piece { Spot a, b; float half; uint8_t cls; uint32_t id; };
    struct Deck { float x, y, c, s, l, w, z, down; };           // half its length and width
    static constexpr float kCell = 64;
    template <class F> void around(float x0, float y0, float x1, float y1, F f) const;
    std::vector<Piece> pieces_;
    std::vector<Deck> decks_;
    std::vector<uint32_t> first_, list_, dfirst_, dlist_;       // by cell of kCell
    int w_ = 0, h_ = 0;
    bool known_ = false;
};
}  // namespace units
