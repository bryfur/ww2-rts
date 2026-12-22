// Things that break and things that burn: a house loses its roof, a tree falls, a tank blows up. Worked out by src/physics and
// src/units, drawn by them, heard here: all from one list, so that what is seen to fall is heard to fall.
#pragma once
#include <cstdint>

namespace sound {
struct Break {
    // Burnt: a vehicle goes up with its petrol and shells. Knocked: it only stops. Turret: comes down again.
    enum Kind : uint8_t { Roof, Wall, Tree, Fence, Bridge, Burnt, Knocked, Turret, kKinds } kind;
    double at;                                                  // when it begins to give way, seconds of the calendar
    float x, y;                                                 // metres on the ground of the stand
    float size;                                                 // how long it is, metres: the house, the tree, the piece of fence, the tank
};
struct Fire {
    uint64_t id;                                                // the same as long as it is the same fire
    double x, y;                                                // map metres
    float size, strong;                                         // metres across; 0 to 1
};
}  // namespace sound
