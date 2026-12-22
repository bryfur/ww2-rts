// Something that gives way: a roof, a tree, a fence. Filled in by src/physics, heard by src/sound.
#pragma once
#include <cstdint>

namespace sound {
struct Break {
    enum Kind : uint8_t { Roof, Wall, Tree, Fence, Bridge, kKinds } kind;
    double at;                                                  // seconds since midnight, 1 September, when it begins to give way
    float x, y;                                                 // metres on the stand's ground, as in Shot
    float size;                                                 // length of the house, tree or piece of fence, metres
};
}  // namespace sound
