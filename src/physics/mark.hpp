// The record of shelled ground (sim::Battle::torn, Campaign::shelled) says how many shells of a kind fell in a cell of 64 m; here it is
// said where in it the n-th of them came down. From the cell, the kind and the number alone, so ruins and craters are the same for
// whoever comes, and a shell that is seen on its way goes exactly there.
#pragma once
#include <cstdint>

namespace physics {
struct Mark {
    int32_t cx = -1, cy = -1;                                   // the cell, counted from the map's south-west corner; -1: none
    uint16_t n = 0;                                             // the how manieth of its kind there, from 0
    uint8_t kind = 0;                                           // sim::Torn::Kind
    explicit operator bool() const { return cx >= 0; }
    uint64_t key() const { return uint64_t(uint32_t(cx)) << 40 | uint64_t(uint32_t(cy)) << 20 | uint64_t(kind) << 16 | n; }
};
constexpr int kMarkCell = 64;
struct Strike { double x, y; float kilos; };                    // map metres; explosive
int strikesOf(const Mark& m, Strike (&out)[5]);                 // one; for a dive bomber's load its heavy bomb and the four small ones
uint32_t idOf(const Mark& m);
int32_t cellOf(double x, bool north);                           // of map metres east or north
double cornerOf(int32_t c, bool north);
// A crater that can be seen from some way off. radius 0: it leaves a scratch.
float craterOf(const Mark& m, int which, float kilos);
}  // namespace physics
