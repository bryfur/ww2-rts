// What covers the ground close up: tufts of grass, stubble in its rows, clods, leaves of potatoes and beet, standing corn, field stones, molehills.
// The ground is cut into squares of 12.5 m; each square near the eye is given its 625 sprigs once, here, by the rules of `tilled()` and the
// colours of `main()` in shaders/terrain.frag, and keeps them until the month has moved on. The shader decides by the ground a sprig stands on
// which of its two kinds it is, one for tilled land and one for grass, or none. Sprigs are in an order drawn by lot, so that a square farther
// off simply shows fewer of them.
#include "app/game.hpp"
#include "cover_frag.h"
#include "cover_vert.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <numeric>
#include <unordered_map>
#include <vector>

namespace {
using map::mix32;
using map::unit32;
constexpr double kSquare = 12.5;                                // 40 of them along a tile of the finest level
constexpr int kSide = 25, kSprigs = kSide * kSide, kCorners = 24;   // a sprig is eight triangles
constexpr int kPlaces = 384;                                    // squares on the graphics card, 12.5 kB each
constexpr float kReach = 110, kFull = 40;                        // metres from the eye: none beyond, all of them within
enum Kind : uint8_t { None, Tuft, Stubble, Corn, Leaves, Lump };

struct Sprig { uint32_t xy; float z; uint32_t look, crop, grass; };                      // look: kind on tilled land, on grass, their sizes, turn; matches shaders/cover.vert
struct Colour { float r, g, b; };
Colour mix(Colour a, Colour b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
Colour times(Colour a, float k) { return {a.r * k, a.g * k, a.b * k}; }
float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }

struct Plant { Kind kind = None; float size = 0; Colour c{}; float across = 0; };        // size: metres high, or wide for what lies; across: distance between its rows, 0 for none

// What stands on tilled land: as tilled() in shaders/terrain.frag, which paints the ground under it.
Plant tilled(const map::Field& f, map::Style style, float month, float lot) {
    const float u = unit32(f.id), v = unit32(f.id * 7919u);
    float m = month + (style == map::Style::South ? 0.8f : style == map::Style::North ? -0.6f : 0.0f) + 0.5f * (v - 0.5f);
    if (m >= 13) m -= 12;
    const Colour earth = style == map::Style::Russian ? mix({.27f, .22f, .18f}, {.34f, .28f, .22f}, v) : style == map::Style::South ? mix({.52f, .38f, .26f}, {.58f, .45f, .32f}, v) : mix({.40f, .32f, .24f}, {.48f, .39f, .29f}, v);
    const Colour stubble = mix({.70f, .61f, .39f}, {.61f, .54f, .35f}, v), corn = mix({.76f, .63f, .33f}, {.70f, .60f, .36f}, v), young = mix({.30f, .42f, .16f}, {.36f, .46f, .20f}, v);
    const Plant clod{Lump, 0.04f + 0.20f * lot * lot * lot, times(earth, 0.80f + 0.35f * lot)};
    if (f.edge < 0.6f) return {Tuft, 0.22f + 0.25f * lot, mix({.36f, .39f, .20f}, {.50f, .47f, .28f}, lot)};          // the baulk
    const bool winter = u < 0.44f;
    if (u < 0.64f) {
        const float cut = winter ? 7.9f : 8.3f, turned = winter ? 10.0f : 8.7f;
        if (m >= turned || (!winter && m < 4.6f)) {
            const float sown = winter ? smooth(10.7f, 11.6f, m) : 0;
            return lot < sown ? Plant{Tuft, 0.05f + 0.05f * lot, young, 0.4f} : clod;
        }
        if (m >= cut) return {Stubble, 0.13f + 0.07f * lot, times(stubble, 1.06f + 0.14f * lot), 0.35f};
        const float up = winter ? 0.10f + 0.85f * smooth(4.0f, 6.0f, m) : 0.85f * smooth(4.6f, 6.4f, m);
        if (up < 0.05f) return clod;
        return {up < 0.3f ? Tuft : Corn, up * (0.85f + 0.25f * lot), mix(mix(times(young, 0.95f), young, lot), corn, smooth(6.4f, 7.4f, m)), 0.4f};
    }
    if (u < 0.86f) {
        const float grown = smooth(5.8f, 6.9f, m) * (1 - smooth(9.9f, 10.5f, m));
        if (grown < 0.1f) return clod;
        const bool beet = unit32(f.id * 104729u) < 0.35f;
        const Colour leaf = mix(mix({.31f, .38f, .18f}, {.37f, .42f, .20f}, v), beet ? Colour{.33f, .47f, .20f} : Colour{.47f, .43f, .22f}, (beet ? 0.7f : 0.6f * smooth(8.3f, 9.4f, m)) * (0.6f + 0.4f * lot));       // potatoes yellow in September
        return {Leaves, (0.20f + 0.12f * lot) * (0.4f + 0.6f * grown), leaf, 0.75f};
    }
    return {Tuft, 0.16f + 0.14f * lot, mix(times(mix({.44f, .47f, .25f}, {.51f, .51f, .29f}, v), 0.80f + 0.35f * lot), {.45f, .42f, .28f}, 1 - smooth(3.5f, 5.0f, m) + smooth(10.8f, 12.0f, m))};     // clover, fallow
}
uint32_t packed(Colour c) {
    auto b = [](float v) { return uint32_t(std::clamp(v * 255.0f + 0.5f, 0.0f, 255.0f)); };
    return b(c.r) | b(c.g) << 8 | b(c.b) << 16 | 0xff000000u;
}

class Cover : public app::Layer {
public:
    void init(app::View& v, app::Game&) override {
        const char* off = std::getenv("WW2_COVER");             // 0: bare ground, to see what it costs
        if (off && *off == '0') return;
        PipelineInfo p{.vert = cover_vert, .frag = cover_frag, .buffers = 1, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples};
        pipeline_ = v.gpu.pipeline(p);
        sprigs_ = v.gpu.buffer(uint64_t(kPlaces) * kSprigs * sizeof(Sprig));
        places_.resize(kPlaces);
        order_.resize(kSprigs);
        std::iota(order_.begin(), order_.end(), 0);
        for (int i = kSprigs - 1; i > 0; --i) std::swap(order_[size_t(i)], order_[mix32(i, 17, 5) % uint32_t(i + 1)]);
    }
    void shutdown(Gpu& gpu) override { if (pipeline_) gpu.destroy(pipeline_), gpu.destroy(sprigs_); }

    void update(app::View& v, app::Game&) override {
        draws_.clear(), many_.clear();
        if (!pipeline_ || v.camera.dist > 160) return;
        ++turn_;
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        const float reach = v.gpu.small ? kReach * 0.8f : kReach, high = float(ez) - v.terrain.groundAt(ex, ey) * v.terrain.frame.exag;
        if (high > reach) return;
        const float round = std::sqrt(reach * reach - high * high);
        const int month = int(std::floor(v.terrain.frame.season * 10));
        const float* m = v.terrain.frame.viewProj.m;
        float planes[4][4];
        for (int i = 0; i < 4; ++i) for (int k = 0; k < 4; ++k) planes[k][i] = m[i * 4 + 3] + (k & 1 ? -1.0f : 1.0f) * m[i * 4 + (k >> 1)];
        near_.clear();
        for (auto j = int64_t(std::floor((ey - round) / kSquare)); j <= int64_t(std::floor((ey + round) / kSquare)); ++j)
            for (auto i = int64_t(std::floor((ex - round) / kSquare)); i <= int64_t(std::floor((ex + round) / kSquare)); ++i) {
                const auto x = float((double(i) + 0.5) * kSquare - ex), y = float((double(j) + 0.5) * kSquare - ey);
                const float z = -high, d = std::sqrt(x * x + y * y + z * z);
                if (d - 8.8f > reach) continue;
                bool seen = true;
                for (auto& p : planes) seen = seen && p[0] * x + p[1] * y + p[2] * z + p[3] > -11.0f * std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
                if (seen) near_.push_back({i, j, std::max(0.0f, d - 6)});
            }
        std::sort(near_.begin(), near_.end(), [](auto& a, auto& b) { return a.d < b.d; });
        const auto t0 = std::chrono::steady_clock::now();
        for (const Near& n : near_) {
            Terrain::Under tile;
            const double x = double(n.i) * kSquare, y = double(n.j) * kSquare;
            if (!v.terrain.under(x + kSquare / 2, y + kSquare / 2, tile)) continue;
            const uint64_t key = uint64_t(uint32_t(int32_t(n.i))) << 32 | uint32_t(int32_t(n.j));
            auto it = where_.find(key);
            Place* p = it == where_.end() ? nullptr : &places_[size_t(it->second)];
            if (!p || p->month != month || p->fine != tile.size) {
                const bool late = std::chrono::steady_clock::now() - t0 > std::chrono::microseconds(1500);
                if (late && !p) continue;
                if (!late) {
                    if (!p) {
                        size_t old = 0;
                        for (size_t k = 1; k < places_.size(); ++k) if (places_[k].used < places_[old].used) old = k;
                        if (places_[old].used && places_[old].used + 3 > turn_) break;          // all of them in sight, or in a frame still being drawn
                        if (places_[old].key != ~0ull) where_.erase(places_[old].key);
                        p = &places_[old], p->key = key, where_[key] = int(old);
                    }
                    grow(v, n.i, n.j, v.terrain.frame.season);
                    p->month = month, p->fine = tile.size;
                    v.gpu.write(sprigs_, uint64_t(p - places_.data()) * kSprigs * sizeof(Sprig), made_.data(), made_.size() * sizeof(Sprig));
                }
            }
            p->used = turn_;
            const float share = std::pow(std::clamp((reach - n.d) / (reach - kFull), 0.0f, 1.0f), 1.3f);
            const auto many = uint32_t(std::ceil(share * kSprigs));
            if (many) draws_.push_back({{float(x - ex), float(y - ey)}, {float((x - tile.x) / tile.size), float((y - tile.y) / tile.size)}, tile.size, tile.layer, uint32_t(p - places_.data()) * kSprigs, share, {int32_t(std::floor(x)), int32_t(std::floor(y))}, float(x - std::floor(x)), float(y - std::floor(y))}), many_.push_back(many);
        }
    }
    void draw(app::View& v, app::Game&) override {
        if (draws_.empty()) return;
        v.gpu.use(pipeline_, {&sprigs_}, {v.terrain.land()});
        for (size_t i = 0; i < draws_.size(); ++i) {
            v.gpu.constants(draws_[i]);
            v.gpu.draw(kCorners, many_[i], 0, draws_[i].first);
        }
    }

private:
    struct Near { int64_t i, j; float d; };
    struct Place { uint64_t key = ~0ull, used = 0; int month = -1; float fine = 0; };
    struct Draw { float at[2], corner[2]; float tile; uint32_t layer, first; float share; int32_t world[2]; float part[2]; };       // matches the constants in shaders/cover.vert

    void grow(app::View& v, int64_t i, int64_t j, float month) {
        const double X = double(i) * kSquare, Y = double(j) * kSquare;
        const map::Look look = v.world.look(X + kSquare / 2, Y + kSquare / 2);
        const map::Style style = look.style();
        made_.resize(kSprigs);
        const float dead = std::clamp(1 - smooth(3.6f, 5.0f, month) + smooth(10.5f, 12.0f, month), 0.0f, 1.0f);
        for (int n = 0; n < kSprigs; ++n) {
            const int c = order_[size_t(n)], gx = c % kSide, gy = c / kSide;
            const uint32_t h = mix32(int32_t(i) * kSide + gx, int32_t(j) * kSide + gy, 61), h2 = h * 1664525u + 1013904223u;
            const float lot = unit32(h2 * 2654435769u), cell = float(kSquare) / kSide;
            float x = (float(gx) + unit32(h)) * cell, y = (float(gy) + unit32(h2)) * cell, turn = unit32(h2 ^ h >> 7) * 6.2832f;
            const map::Field f = map::fieldAt(X + x, Y + y, look.layout());
            Plant crop = tilled(f, style, month, lot);
            if (crop.across > 0) {                              // into its row
                const float to = (std::floor(f.across / crop.across) + 0.25f) * crop.across - f.across;
                x += std::cos(f.lie) * to, y += std::sin(f.lie) * to, turn = f.lie + 1.5708f;
            }
            // Meadows and pastures, in the colours of the ground there.
            Colour green = style == map::Style::South ? Colour{.56f, .505f, .32f} : style == map::Style::Russian ? Colour{.48f, .47f, .27f} : Colour{.425f, .45f, .235f};
            green = mix(green, style == map::Style::South ? Colour{.42f, .45f, .24f} : Colour{.45f, .42f, .28f}, dead * 0.75f);
            if (style != map::Style::South) green = mix(green, {.36f, .47f, .17f}, smooth(4.3f, 5.2f, month) * (1 - smooth(6.0f, 7.3f, month)) * 0.6f);
            green = mix(green, {.55f, .52f, .32f}, 0.45f * lot * lot);
            const float mown = look.layout() == map::Layout::Small ? 0.7f + 0.6f * unit32(f.id * 31u) : 1;
            Plant grass{Tuft, (0.14f + 0.20f * lot * lot) * mown * (1 - 0.4f * dead), green};
            // By lot a stone, or in meadows a molehill; stones gather at the edges of fields.
            const float odd = unit32(h * 48271u);
            const Colour stone = times({.42f, .40f, .36f}, 0.80f + 0.35f * lot);
            const float clump = unit32(mix32(int32_t(std::floor((X + x) / 1.7)), int32_t(std::floor((Y + y) / 1.7)), 63)), thick = 0.6f + clump;          // it grows in clumps
            if (crop.kind == Tuft && !crop.across) crop.size *= thick;
            grass.size *= thick;
            if (lot > 0.45f + 0.7f * clump) grass.kind = None;
            if (odd < (f.edge < 0.8f ? 0.05f : 0.004f)) crop = {Lump, 0.07f + 0.16f * lot * lot, stone};
            if (odd < 0.0015f) grass = {Lump, 0.08f + 0.2f * lot, stone};
            else if (odd < 0.05f && unit32(mix32(int32_t(std::floor((X + x) / 7)), int32_t(std::floor((Y + y) / 7)), 62)) < 0.06f) grass = {Lump, 0.17f + 0.06f * lot, times({.33f, .26f, .19f}, 0.9f + 0.2f * lot)};
            const auto cm = [](float s) { return uint32_t(std::clamp(s, 0.0f, 1.27f) * 100); };
            const auto place = [](float a) { return uint32_t(std::clamp((a + 1) / float(kSquare + 2), 0.0f, 1.0f) * 65535); };           // a row may lie a little outside
            turn = std::fmod(turn + 12.5664f, 6.2832f) / 6.2832f;
            made_[size_t(n)] = {place(x) | place(y) << 16, v.terrain.groundAt(X + x, Y + y), uint32_t(crop.kind) | uint32_t(grass.kind) << 4 | cm(crop.size) << 8 | cm(grass.size) << 15 | uint32_t(turn * 1023) << 22,
                                 (packed(crop.c) & 0xffffffu) | uint32_t(lot * 255) << 24, packed(grass.c)};
        }
    }

    Pipeline pipeline_;
    Buffer sprigs_;
    std::vector<int> order_;
    std::vector<Place> places_;
    std::unordered_map<uint64_t, int> where_;
    std::vector<Near> near_;
    std::vector<Sprig> made_;
    std::vector<Draw> draws_;
    std::vector<uint32_t> many_;                                // sprigs of each
    uint64_t turn_ = 0;
};
}  // namespace

std::unique_ptr<app::Layer> app::makeCover() { return std::make_unique<Cover>(); }
