#include "mark.hpp"
#include "map/codec.hpp"
#include "sim/sim.hpp"
#include <cmath>

namespace physics {
namespace {
uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
float chance(uint32_t h, uint32_t n) { return float(scramble(h ^ (n + 1) * 0x9e3779b1u) >> 8) * (1.0f / 16777216.0f); }
}  // namespace

uint32_t idOf(const Mark& m) { return scramble(scramble(uint32_t(m.cx) * 0x9e3779b1u + 11) ^ scramble(uint32_t(m.cy) * 0x85ebca77u + 5) ^ (uint32_t(m.kind) << 16 | m.n) * 0xc2b2ae3du); }
int32_t cellOf(double v, bool north) { return int32_t(std::floor((v - (north ? map::kY0 : map::kX0)) / kMarkCell)); }
double cornerOf(int32_t c, bool north) { return (north ? map::kY0 : map::kX0) + double(c) * kMarkCell; }

// Explosive by the usual shells of each kind [from memory]: 81 mm mortar 0.5, 75 mm 0.65, 105 mm 1.4 and 150 mm 4, 210 mm 17 kg; a bomb of 250 kg
// about 120, one of 50 kg 23. How many of the heavier kind were of 150 mm is ours: one in four, as in a German division's guns.
int strikesOf(const Mark& m, Strike (&out)[5]) {
    const uint32_t h = idOf(m);
    const double x = cornerOf(m.cx, false) + double(chance(h, 1)) * kMarkCell, y = cornerOf(m.cy, true) + double(chance(h, 2)) * kMarkCell;
    const float u = chance(h, 3);
    switch (m.kind) {
    case sim::Torn::Light: out[0] = {x, y, u < 0.5f ? 0.5f : 0.65f}; return 1;
    case sim::Torn::Heavy: out[0] = {x, y, u < 0.75f ? 1.4f : 4.0f}; return 1;
    case sim::Torn::Huge: out[0] = {x, y, 17}; return 1;
    default:
        out[0] = {x, y, 120};
        for (uint32_t k = 0; k < 4; ++k) {
            const double a = 6.28318 * double(chance(h, 10 + k)), r = 14 + 16 * double(chance(h, 20 + k));
            out[k + 1] = {x + std::cos(a) * r, y + std::sin(a) * r, 23};
        }
        return 5;
    }
}
// Metres from the middle to the rim, in soft ground [from memory: 105 mm a good metre and a half across, 250 kg seven to ten]. Many a
// small shell bursts on touching and only scratches the turf.
float craterOf(const Mark& m, int which, float kilos) {
    const uint32_t h = idOf(m) + uint32_t(which) * 77;
    if (kilos < 1 && chance(h, 30) < 0.6f) return 0;
    return 0.80f * std::cbrt(kilos / 1.4f) * (0.8f + 0.4f * chance(h, 31));
}
}  // namespace physics
