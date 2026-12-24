// What has been dug and blown out of the ground, as differences of height from the map: three square sheets that move with the camera, a
// quarter of a metre, one metre and four metres from value to value. Made here on the processor, so that whoever stands on the ground stands on
// what is drawn; the graphics card gets copies (src/render/terrain.cpp). It knows no battle: what lies where is given to it, by owner.
#pragma once
#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace physics {

// Round, or a strip from (x - ax, y - ay) to (x + ax, y + ay). Metres.
struct Dig {
    double x, y;
    float ax = 0, ay = 0;
    float r = 1, depth = 0.5f, rim = 0.1f;                      // from the middle to the edge; the edge is so much higher than the land around
    float wall = 0;                                             // 0: a bowl; 1: cut with a spade
    float bare = 1, soot = 0;                                   // how much of the earth shows, and how black it is
    uint32_t id = 0;                                            // its own, for a ragged edge
};

class Earth {
public:
    static constexpr int kLevels = 3, kBlock = 32;
    static constexpr float kCell[kLevels] = {0.25f, 1, 4};
    static constexpr double kQuad = 7.8125;                     // squares of the land's finest mesh
    void init(int side = 1024);                                 // values along a sheet: a power of two
    int side() const { return side_; }

    void set(uint64_t owner, std::vector<Dig> digs);            // in place of what it had; none: it has nothing any more
    void add(uint64_t owner, const Dig& d);
    bool has(uint64_t owner) const { return owners_.count(owner); }
    void clear();

    void look(double x, double y);                              // where the sheets are to lie; before work()
    bool work(double milliseconds, int most = 1 << 30);         // fills what is new, the nearest first, no more blocks than that; true when all is done
    bool done() const { return idle_; }
    float at(double x, double y) const;                         // difference of height there, 0 beyond the sheets
    bool dug(double x, double y, float reach) const;            // is there a hole deeper than a hand within so many metres? Anywhere
    // Metres from the middle of a sheet that are in order.
    float good(int level) const { return good_[level]; }
    bool empty(int level) const { return std::all_of(blank_[level].begin(), blank_[level].end(), [](uint8_t b) { return b; }); }       // nothing is dug anywhere in that sheet
    double middle(int level, int axis) const { return double(at_[level][axis]) * double(kCell[level]) - kShift; }

    // For the graphics card: heights in 1/4096 m from 32768, and bare, soot, spare, spare; rows from the south, going round.
    const std::vector<uint16_t>& heights(int level) const { return height_[level]; }
    const std::vector<uint32_t>& skin(int level) const { return skin_[level]; }
    struct Fresh { int level, x, y; };                          // blocks written since the last call, by their corner
    std::vector<Fresh> fresh() { return std::exchange(fresh_, {}); }
    // Which squares of kQuad metres in a tile of 64 x 64 of them have holes; null: none. By tile, counted from the south-west corner of the map.
    const std::vector<uint16_t>* quads(uint32_t tx, uint32_t ty) const { const auto it = quads_.find(uint64_t(ty) << 32 | tx); return it == quads_.end() ? nullptr : &it->second; }
    uint32_t changes() const { return changes_; }               // counts what quads() would answer differently
    static constexpr double kShift = 20971520;                  // the sheets are counted from here, as `frame.eye` in the shaders: west and south of everything the camera can look at, America too, so that no place counts below 0

private:
    static constexpr double kIndex = 32;
    struct Owner { std::vector<Dig> digs; double x0, y0, x1, y1; };
    void mark(const Dig& d, int by);                            // quads_
    void soil(double x0, double y0, double x1, double y1);      // to be made anew
    void soil(const Dig& d);
    void enter(uint64_t owner, const Owner& o, bool in);
    bool fill(int level, int bx, int by);                       // a block, counted from kShift; false: there was nothing to do
    static constexpr float kThrown = 3.4f;                      // so many times its radius from the middle of a hole the last crumbs of earth lie
    static float reach(const Dig& d) { return d.r * kThrown + 0.3f; }
    int side_ = 0;
    int64_t at_[kLevels][2] = {};                               // the middle, in values from kShift; whole blocks
    float good_[kLevels] = {};
    bool placed_ = false, idle_ = true;
    std::vector<uint16_t> height_[kLevels];
    std::vector<uint32_t> skin_[kLevels];
    std::vector<int64_t> holds_[kLevels];                       // which block lies in each place; -1: none
    std::vector<uint8_t> blank_[kLevels];                       // there is nothing in that place, and the graphics card knows it
    std::vector<Fresh> fresh_;
    std::unordered_map<uint64_t, Owner> owners_;
    std::unordered_map<uint64_t, std::vector<uint64_t>> index_; // owners by squares of kIndex metres
    std::unordered_map<uint64_t, std::vector<uint16_t>> quads_;
    uint32_t changes_ = 0;
};
}  // namespace physics
