// Things that break: a house loses its roof, a tree falls. Worked out by src/physics, drawn by the land, heard here: all
// from one list, so that what is seen to fall is heard to fall.
#pragma once
#include <cstdint>

namespace sound {
struct Break {
    enum Kind : uint8_t { Roof, Wall, Tree, Fence, Bridge, kKinds } kind;
    double at;                                                  // when it begins to give way, seconds since midnight, 1 September
    float x, y;                                                 // metres on the ground of the stand
    float size;                                                 // how long it is, metres: the house, the tree, the piece of fence
};
}  // namespace sound
