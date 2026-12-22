// Pieces that fly about when something gives way. Each follows from its number and the time since: thrown, down once more after
// a bounce, and lying where it came to rest until it is forgotten.
#pragma once
#include "app/game.hpp"

namespace physics {
class Chunks {
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    // What comes off, and from where: a box of `wide` around (x, y), map metres, between two heights over the ground.
    enum Sort : uint8_t { Clod, Brick, Tile, Straw, Beam, Board, Branch, Leaf };
    struct Burst {
        double x, y;
        float turn, l, w, low, high;                            // the box: its heading, half its length and width
        float away, spread, fast;                               // which way most of it goes, radians; how far to either side; metres a second
        float age;                                              // seconds on the screen
        uint32_t id;
    };
    void begin(app::View& v) { list_.clear(), most_ = v.gpu.small ? 700 : 5000; }
    void add(app::View& v, const Burst& b, Sort s, int many);
    void end(app::View& v);
    void draw(app::View& v, bool sun);
    int count = 0;
private:
    struct Chunk { Vec3 at; float turn; Vec3 axis; float yaw; Vec3 half; uint32_t colour; };     // matches shaders/physics_chunk.vert
    std::vector<Chunk> list_;
    Slice<Chunk> slice_{};
    size_t most_ = 5000;
    Pipeline pipeline_, shadow_;
};
}  // namespace physics
