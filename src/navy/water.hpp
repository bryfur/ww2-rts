// Where ships can go: the sea in squares of 4 km with the ways between them, straits and canals that are too narrow for those, and
// the lanes that lead into harbours. Never changes during a war.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace map { class World; }

namespace navy {

struct Point { int32_t x = 0, y = 0; bool operator==(const Point&) const = default; };     // map metres
double apart(Point a, Point b);

struct Passage {                                                // data/navy/passages.tsv, its way from lanes.tsv
    std::string name;
    std::vector<std::string> owners;                            // states that can close it; empty: nobody
    int length = 999, draught = 99, knots = 0;                  // the largest ship, metres and decimetres; how fast one may go, 0: as one likes
    int hours = 0;                                              // locks and waiting for a pilot
    std::vector<Point> way;
    int ends[2] = {-1, -1};                                     // squares it joins
};

class Water {
public:
    static constexpr int kSide = 2048, kSquare = 4000;
    // From the first of these files that is of this very map, or from the map's tiles, all of them. store(): writes such a file.
    bool read(map::World& world, const std::vector<std::string>& files = {});
    bool store(const map::World& world, const std::string& file) const;
    void join(std::vector<Passage> p);                          // links them to the squares at their ends
    std::vector<Passage> passages;
    struct Shoal { Point at; int radius, draught; };            // metres; decimetres: who has more keeps away
    std::vector<Shoal> shoals;

    struct Ship {                                               // who asks for a way
        int length = 100, draught = 40;
        uint64_t shut = 0;                                      // passages he may not use, by bit
        const std::vector<std::pair<Point, int>>* avoid = nullptr;     // places to keep away from, with a radius in metres: minefields he knows, enemy batteries
    };
    // The shortest way over water, from and to included; empty if there is none. used: the passages on it.
    std::vector<Point> way(Point from, Point to, const Ship& s, std::vector<int>* used = nullptr) const;
    int nearest(Point p, int reach = 12) const;                 // the square of open sea nearest to a place, within so many squares; -1
    Point middle(int square) const;                             // a place in it where there is water
    bool sea(int square) const { return square >= 0 && links_[size_t(square)] != 0; }
    bool open(Point p) const { const int s = at(p); return s >= 0 && place_[size_t(s)] == kClear; }      // nothing but water in its square
    int at(Point p) const;

private:
    static constexpr uint8_t kClear = 255;
    std::vector<uint8_t> links_;                                // bit d: one can go on to the neighbour d; 0: no sea, or a pond
    std::vector<uint8_t> place_;                                // which of its 8 x 8 parts is taken for its middle, or kClear
    std::vector<std::vector<std::pair<int, int>>> doors_;       // by square of a passage's end: which passage, which end
    std::vector<int16_t> door_;                                 // [square]: into doors_, or -1
    std::vector<uint16_t> pool_;                                // [square]: the same without the passages: what is left when they are shut
    std::vector<uint8_t> part_;                                 // [square]: which sea, those that a passage joins being one; 0: none
    bool clear(Point a, Point b, const Ship& s) const;
};

// A way through narrow water on the map's own cells of 64 m, land only where there is no other way: for the tool that makes
// data/navy/lanes.tsv. `reached` ends the search.
std::vector<Point> thread(const map::World& world, Point from, const std::function<bool(Point)>& reached, int reach);
}  // namespace navy
