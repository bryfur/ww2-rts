// The earth as a ball. Every place is a unit vector from its middle: x to 0 E, y to 90 E on the equator, z to the north pole. The ball has the earth's
// surface (authalic): on it the chart's projection is a few multiplications, and areas are right. shaders/globe.glsl has the same.
#pragma once
#include <algorithm>
#include <cmath>

namespace map {
// The charts lie side by side on one table of map metres: chart k about x = k * kTable, each on a plane of its own (charts[] in world.hpp). Europe is chart 0 and keeps every number it has.
constexpr double kTable = 32768000;                             // metres from one chart to the next
constexpr double east(int chart) { return chart * kTable; }
constexpr int chartOf(double x) { return x < kTable / 2 ? 0 : int((x + kTable / 2) / kTable); }
}  // namespace map

namespace map::ball {

struct Dir { double x = 0, y = 0, z = 0; };
constexpr Dir operator+(Dir a, Dir b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
constexpr Dir operator-(Dir a, Dir b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
constexpr Dir operator*(Dir a, double k) { return {a.x * k, a.y * k, a.z * k}; }
constexpr double dot(Dir a, Dir b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
constexpr Dir cross(Dir a, Dir b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline Dir unit(Dir a) { return a * (1 / std::sqrt(dot(a, a))); }

constexpr double kR = 6371007.180918476, kDeg = 3.14159265358979323846 / 180, kStretch = 1.0004253945259203;      // as project() in world.cpp works them out
constexpr double kBulge = 0.00223923;               // how much further from the equator a place is on the earth than on the ball: that x sin 2b
constexpr Dir kMid{0.5801407714710233, 0.2111539724996837, 0.7866706332224489};                                      // the chart's middle, 52 N 20 E
constexpr Dir kEast{-0.3420201433256687, 0.9396926207859084, 0}, kNorth{-0.7392285890281132, -0.2690572027248365, 0.6173729139064907};

inline Dir at(double lon, double lat) {
    double b = lat * kDeg;
    for (int i = 0; i < 3; ++i) b = lat * kDeg - kBulge * std::sin(2 * b);
    return {std::cos(b) * std::cos(lon * kDeg), std::cos(b) * std::sin(lon * kDeg), std::sin(b)};
}
inline void lonLat(Dir u, double& lon, double& lat) {
    const double b = std::asin(std::clamp(u.z, -1.0, 1.0));
    lon = std::atan2(u.y, u.x) / kDeg, lat = (b + kBulge * std::sin(2 * b)) / kDeg;
}
// Europe's chart, metres. It holds the whole ball but for the point opposite its middle, in the empty South Pacific.
inline void toChart(Dir u, double& x, double& y) {
    const double k = kR * std::sqrt(2 / std::max(1e-9, 1 + dot(u, kMid)));
    x = k * kStretch * dot(u, kEast), y = k / kStretch * dot(u, kNorth);
}
inline Dir fromChart(double x, double y) {
    const double u = x / kStretch / kR, v = y * kStretch / kR, r = std::min(3.9999, u * u + v * v), k = std::sqrt(1 - r / 4);
    return unit(kMid * (1 - r / 2) + kEast * (u * k) + kNorth * (v * k));
}
// Metres over the ground.
inline double metres(Dir a, Dir b) { const Dir d = a - b; return 2 * kR * std::asin(std::min(1.0, std::sqrt(dot(d, d)) / 2)); }

// Where Europe's chart lies on the ball, degrees: the map as it was first made, and the land south of it once that is there (World::openSouth). shaders/globe.glsl,
// chartShare(), has the same.
inline bool southern = false;                       // set once, when the map is opened
constexpr bool european(double lon, double lat) { return lon > -25 && lon < 60 && lat > 34 && lat < 72; }
constexpr double kSouth = 20, kSouthWest = -17;
inline bool charted(double lon, double lat) { return european(lon, lat) || (southern && lon > kSouthWest && lon < 60 && lat > kSouth && lat < 72); }
// Far enough inside that nothing of the globe shows through.
inline bool inner(double lon, double lat) {
    return lon < 56.7 && lat < 69.95 && ((lon > -21.7 && lat > 36.05) || (southern && lon > kSouthWest + 3.3 && lat > kSouth + 2.05));
}

}  // namespace map::ball
