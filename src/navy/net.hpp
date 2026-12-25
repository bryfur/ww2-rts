// The seas of the whole earth as a net of harbours, narrows and turning points: data/navy/oceans.tsv, docs/oceans.md. A way over it is a list of points and a length; whoever is under way has nothing but that and
// a clock. Europe's own sea stays in squares (water.hpp): the two meet at the gates. Never changes during a war.
#pragma once
#include "map/ball.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace navy {

class Net {
public:
    enum Kind : uint8_t { Turn, Harbour, Narrow, Gate };
    struct Link { int16_t to; int32_t miles; std::vector<map::ball::Dir> by; };       // by: where it bends round land, data/navy/ocean_lanes.tsv
    struct Point_ {
        std::string name, power;                                // power: whose fleet used it on the first day, by name
        double lon = 0, lat = 0;
        map::ball::Dir at;
        Kind kind = Turn;
        int size = 0, hours = 0, draught = 999;                 // locks and pilots; decimetres
        std::vector<std::string> owners;                        // who can close it
        std::vector<Link> links;
    };
    struct Way {
        std::vector<int16_t> by;                                // the points, both ends included; empty: there is none
        int miles = 0, hours = 0;                               // sea miles; hours lost in canals
        explicit operator bool() const { return !by.empty(); }
        int takes(int knots) const { return miles / (knots > 0 ? knots : 1) + hours; }
    };
    bool read(const std::string& folder, std::string& error);   // data/navy
    std::vector<Point_> points;
    int find(const std::string& name) const;                    // -1
    int nearest(map::ball::Dir at, bool harbour) const;
    // The shortest way for a ship of that draught that may not pass the points of `shut`. The same question again costs nothing.
    Way way(int from, int to, const std::vector<int16_t>& shut = {}, int draught = 0) const;
    // Where one is that has made so many of its miles; ahead: a place a little farther on, for the course.
    map::ball::Dir along(const Way& w, double miles, map::ball::Dir* ahead = nullptr) const;
    float straight(int a, int b) const { return straight_[size_t(a) * points.size() + size_t(b)]; }       // miles over the ball, whatever lies between
    const Link* link(int from, int to) const;                   // null: they are not neighbours
    explicit operator bool() const { return !points.empty(); }

private:
    std::vector<float> straight_;
};

inline double seaMiles(map::ball::Dir a, map::ball::Dir b) { return map::ball::metres(a, b) / 1852; }
}  // namespace navy
