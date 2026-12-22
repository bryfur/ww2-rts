// Pieces that fly about when something gives way. Each follows from its number and the time since: thrown, down once more after
// a bounce, and lying where it came to rest until it is forgotten.
#pragma once
#include "app/game.hpp"
#include <cmath>
#include <unordered_map>

namespace physics {
class Chunks {
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    // What comes off, and from where: a box of `wide` around (x, y), map metres, between two heights over the ground.
    enum Sort : uint8_t { Clod, Brick, Tile, Straw, Beam, Board, Branch, Leaf, Girder, Splash };
    struct Burst {
        double x, y;
        float turn, l, w, low, high;                            // the box: its heading, half its length and width
        float away, spread, fast;                               // which way most of it goes, radians; how far to either side; metres a second
        float age;                                              // seconds on the screen
        uint32_t id;
    };
    void begin(app::View& v);
    void add(app::View& v, const Burst& b, Sort s, int many);
    void end(app::View& v);
    void draw(app::View& v, bool sun);
    int count = 0;
private:
    struct Chunk { Vec3 at; float turn; Vec3 axis; float yaw; Vec3 half; uint32_t colour; };     // matches shaders/physics_chunk.vert
    // One of them. With drag a throw comes to v (1 - e^-rt) / r, and a fall to an even pace.
    struct Piece {
        double x, y;
        float up, out, lift, cw, sw, land, hop, roll, spin, turn, yaw, ground0, ground1, grow;
        uint32_t colour;
        float gone(float t, float r) const { return out * (1 - std::exp(-r * t)) / r; }
        float high(float t, float r) const { const float e = (1 - std::exp(-r * t)) / r; return up + lift * e - 9.81f / r * (t - e); }
    };
    struct Made { std::vector<Piece> pieces; uint64_t used = 0; };
    void make(app::View& v, const Burst& b, Sort s, int many, std::vector<Piece>& out);
    std::unordered_map<uint64_t, Made> made_;                   // by burst and sort
    uint64_t turn_ = 0;
    double ex_ = 0, ey_ = 0, ez_ = 0;
    std::vector<Chunk> list_;
    Slice<Chunk> slice_{};
    size_t most_ = 5000;
    Pipeline pipeline_, shadow_;
};
}  // namespace physics
