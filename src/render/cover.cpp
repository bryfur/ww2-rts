// What covers the ground close up: tufts of grass, stubble in its rows, clods, leaves of potatoes and beet, standing corn, field stones, molehills.
// The ground is cut into squares of 12.5 m; each square near the eye is given its 625 sprigs once, here, by the rules of `grownOn()` and the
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
constexpr double kSquare = render::Trodden::kSquare;                                // 40 of them along a tile of the finest level
constexpr int kSide = render::Trodden::kSide, kSprigs = kSide * kSide, kCorners = 24;   // a sprig is eight triangles; grass near by has two more tufts beside it
constexpr int kPlaces = 384;                                    // squares on the graphics card, 15 kB each
constexpr float kReach = 110, kFull = 40;                        // metres from the eye: none beyond, all of them within
enum Kind : uint8_t { None, Tuft, Stubble, Corn, Leaves, Lump, Seeds, Thistle, Dock, Pat, Beet };

struct Sprig { uint32_t xy; float z; uint32_t look, crop, grass, aside; };                      // look: kind on tilled land, on grass, their sizes, turn; matches shaders/cover.vert
struct Colour { float r, g, b; };
Colour mix(Colour a, Colour b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
Colour times(Colour a, float k) { return {a.r * k, a.g * k, a.b * k}; }
float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }

struct Plant { Kind kind = None; float size = 0; Colour c{}; float across = 0; };        // size: metres high, or wide for what lies; across: distance between its rows, 0 for none; of Seeds on a meadow, the colour of its heads

// What stands on tilled land: as grownOn() in shaders/fields.glsl, in the colours of tilled() in shaders/terrain.frag, which paints the ground under it.
Plant tilled(const map::Field& f, map::Style style, float month, float lot) {
    const float v = unit32(f.id * 7919u), r = unit32(f.id * 53u);
    const map::Tilth t = map::tilth(f.id, style);
    float m = month + t.shift;
    if (m >= 13) m -= 12;
    const Colour earth = style == map::Style::Russian ? mix({.285f, .24f, .20f}, {.355f, .30f, .245f}, v) : style == map::Style::South ? mix({.515f, .40f, .30f}, {.585f, .475f, .36f}, v) : mix({.41f, .355f, .285f}, {.505f, .45f, .37f}, v);
    const Colour straw = mix({.65f, .58f, .44f}, {.585f, .53f, .41f}, v), young = mix({.315f, .385f, .185f}, {.36f, .42f, .215f}, v);
    const Plant clod{Lump, 0.04f + 0.20f * lot * lot * lot, times(earth, 0.76f + 0.30f * lot)};
    if (f.edge < 0.55f) return {Tuft, 0.26f + 0.34f * lot, mix({.36f, .39f, .21f}, {.55f, .50f, .34f}, lot * (1 - 0.8f * smooth(4.2f, 5.0f, m) * (1 - smooth(6.3f, 7.8f, m))))};          // the baulk, fresh in May
    if (t.crop <= map::Crop_::SummerCorn) {
        const bool winter = t.crop == map::Crop_::WinterCorn;
        if (m >= t.plough || (!winter && m < 4.6f)) {
            const float sown = winter ? smooth(10.7f, 11.6f, m) : 0;
            return lot < sown ? Plant{Tuft, 0.05f + 0.05f * lot, young, 0.4f} : clod;
        }
        if (m >= t.skimmed) return lot < 0.45f ? Plant{Stubble, 0.05f + 0.10f * lot, times(straw, 0.95f)} : clod;
        if (m >= t.cut) return {Stubble, 0.13f + 0.07f * lot, times(straw, 1.0f + 0.16f * lot), 0.36f};
        const float up = winter ? 0.10f + 1.0f * smooth(4.0f, 6.0f, m) : 0.85f * smooth(4.6f, 6.4f, m);
        if (up < 0.05f) return clod;
        return {up < 0.3f ? Tuft : Corn, up * (0.85f + 0.25f * lot), mix(mix(young, {.41f, .45f, .25f}, lot), mix({.70f, .595f, .385f}, {.62f, .545f, .38f}, v), smooth(6.4f, 7.4f, m)), 0.4f};
    }
    if (t.crop == map::Crop_::Roots) {
        const float grown = smooth(5.8f, 6.9f, m) * (1 - smooth(9.9f, 10.5f, m));
        if (grown < 0.1f) return clod;
        const bool beet = unit32(f.id * 104729u) < 0.35f;
        const Colour leaf = beet ? mix(mix({.29f, .335f, .205f}, {.335f, .375f, .23f}, v), {.38f, .43f, .26f}, 0.6f * lot) : mix(mix({.325f, .35f, .22f}, {.375f, .39f, .245f}, v), {.48f, .425f, .27f}, smooth(8.3f, 9.7f, m) * (0.15f + 0.85f * r * lot));       // the haulm of potatoes dies in September
        return {beet ? Beet : Leaves, (0.24f + 0.13f * lot) * (0.4f + 0.6f * grown), times(leaf, 0.92f + 0.25f * lot), beet ? 0.5f : 0.70f};
    }
    const float dead = 1 - smooth(3.5f, 5.0f, m) + smooth(10.8f, 12.0f, m);
    if (unit32(f.id) < 0.94f) return {Tuft, 0.16f + 0.14f * lot, mix(times(mix({.34f, .385f, .235f}, {.395f, .425f, .265f}, v), 0.85f + 0.35f * lot), {.45f, .42f, .30f}, dead)};     // clover
    return {Tuft, 0.14f + 0.36f * lot * lot, mix(times(mix({.44f, .435f, .29f}, {.50f, .475f, .335f}, v), 0.82f + 0.36f * lot), {.45f, .42f, .30f}, dead)};     // fallow
}

// The same on Asia's fields, by map::asian().
Plant farmed(const map::Field& f, const map::Look& look, float month, float lot) {
    const float v = unit32(f.id * 7919u);
    const map::Asian a = map::asian(f.id, f.block, look, month);
    const Colour earth = look.layout() == map::Layout::Narrow ? mix({.505f, .435f, .325f}, {.57f, .50f, .39f}, v) : mix({.41f, .355f, .285f}, {.505f, .45f, .37f}, v);
    if (f.edge < 0.55f) return {Tuft, 0.10f + 0.20f * lot, mix({.34f, .39f, .19f}, {.50f, .47f, .30f}, lot * 0.7f)};
    const Colour young = mix({.395f, .475f, .195f}, {.43f, .50f, .23f}, v), deep = mix({.255f, .36f, .14f}, {.31f, .405f, .165f}, v), gold = mix({.60f, .515f, .30f}, {.55f, .495f, .305f}, v);
    switch (a.kind) {
    case map::Asian::Flood: return {};
    case map::Asian::Rice: return {a.far < 0.8f ? Tuft : Corn, a.high * (0.8f + 0.3f * lot), times(a.far < 1 ? mix(young, deep, a.far) : mix(deep, gold, smooth(1.35f, 2, a.far + 0.3f * (lot - 0.5f))), 0.92f + 0.25f * lot), 0.30f};
    case map::Asian::Stubble: return {Stubble, a.high * (0.7f + 0.6f * lot), times(mix({.55f, .49f, .35f}, {.60f, .53f, .38f}, v), 0.95f + 0.16f * lot), 0.30f};
    case map::Asian::Young: return {Tuft, a.high * (0.7f + 0.6f * lot), mix({.315f, .385f, .185f}, {.36f, .42f, .215f}, v), 0.4f};
    case map::Asian::Corn: return {a.high < 0.3f ? Tuft : Corn, a.high * (0.85f + 0.25f * lot), mix(mix({.33f, .40f, .19f}, {.41f, .45f, .25f}, lot), mix({.66f, .555f, .35f}, {.56f, .45f, .29f}, v), a.far), 0.5f};
    case map::Asian::Leaves: return {Leaves, a.high * (0.7f + 0.5f * lot), times({.33f, .38f, .21f}, 0.92f + 0.25f * lot), 0.6f};
    default: return {Lump, 0.03f + 0.12f * lot * lot * lot, times(earth, 0.76f + 0.30f * lot)};
    }
}

// What grows and lies on a meadow. Each block of fields is hay or pasture, and pastures have what cattle leave: thistles, docks, pats. Tussocks and
// path as in shaders/meadow.glsl. Mends `crop` too, for what both have.
Plant meadow(const map::Field& f, double wx, double wy, uint32_t h, float lot, Colour green, float dead, float month, Plant& crop) {
    const auto cell = [&](double side, uint32_t s) { return mix32(int32_t(std::floor(wx / side)), int32_t(std::floor(wy / side)), s); };
    const float odd = unit32(h * 48271u), odd2 = unit32(h * 2246822519u + 77u);
    const uint32_t c = cell(3, 63);
    const float dx = float(wx - std::floor(wx / 3) * 3) - 0.9f - 1.2f * unit32(c * 1664525u), dy = float(wy - std::floor(wy / 3) * 3) - 0.9f - 1.2f * unit32(c * 69069u);
    const float tussock = unit32(c * 40503u) < 0.35f ? 0 : std::max(0.0f, 1 - std::sqrt(dx * dx + dy * dy) / (0.35f + 0.75f * unit32(c)));
    const float k = float(f.block & 255u);
    const float path = unit32(f.block * 9176u) < 0.65f ? std::fabs(f.across + 7 * std::sin(f.along * 0.023f + k) + 1.9f * std::sin(f.along * 0.087f + 2 * k)) : 99;
    const Colour stone = times({.42f, .40f, .36f}, 0.80f + 0.35f * lot);
    if (crop.kind == Tuft && !crop.across) crop.size *= 0.8f + 0.8f * tussock;
    if (odd < (f.edge < 0.8f ? 0.05f : 0.004f)) crop = {Lump, 0.07f + 0.16f * lot * lot, stone};
    if (path < 0.45f) return {};
    const bool pasture = unit32(f.block * 7177u) < 0.6f;
    const bool grown = month > 5.2f && month < 11;
    if (odd < 0.0015f) return {Lump, 0.08f + 0.2f * lot, stone};
    if (odd < 0.05f && unit32(cell(7, 62)) < 0.06f) return {Lump, 0.17f + 0.06f * lot, times({.33f, .26f, .19f}, 0.9f + 0.2f * lot)};
    if (pasture && month > 4.4f && month < 11.5f && odd > 0.995f) return {Pat, 0.11f + 0.08f * lot, mix({.21f, .17f, .10f}, {.40f, .34f, .23f}, lot)};
    if (pasture && grown && unit32(cell(11, 64)) < 0.16f && odd > 0.80f) return {Thistle, 0.40f + 0.45f * lot, mix({.40f, .46f, .28f}, {.50f, .47f, .33f}, smooth(8, 10, month))};
    if (grown && unit32(cell(8, 65)) < 0.14f && odd > 0.90f) return {Dock, 0.45f + 0.35f * lot, green};
    if (!tussock && lot > 0.80f) return {};
    const float high = (0.15f + 0.18f * lot) * (1 - 0.4f * dead) * (pasture ? 0.85f : month > 4.8f && month < 6.4f ? 1.9f : 1) * (1 + 0.9f * tussock);       // hay is cut in the middle of June
    const bool flowers = month > 4.7f && month < 7.8f;
    if (month > 5.5f && month < 11 && odd2 < (pasture ? 0.05f : 0.10f) + 0.30f * tussock) return {Seeds, std::min(1.2f, 0.18f + 1.3f * high), mix(green, {.58f, .53f, .33f}, 0.5f), 0};
    if (flowers && odd2 > 0.80f && unit32(cell(5, 66)) < 0.45f) return {Seeds, 0.10f + high, green, float(1 + cell(5, 67) % 3)};
    return {Tuft, high, green};
}
uint32_t packed(Colour c) {
    auto b = [](float v) { return uint32_t(std::clamp(v * 255.0f + 0.5f, 0.0f, 255.0f)); };
    return b(c.r) | b(c.g) << 8 | b(c.b) << 16 | 0xff000000u;
}

class Cover : public app::Layer {
public:
    void init(app::View& v, app::Game&) override {
        const char* off = std::getenv("WW2_COVER");             // 0: bare ground, to see what it costs; 2: as on a big card
        if (off && *off == '0') return;
        few_ = v.gpu.small && !(off && *off == '2');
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
        const float reach = few_ ? kReach * 0.8f : kReach, high = float(ez) - v.terrain.groundAt(ex, ey) * v.terrain.frame.exag;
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
            const render::Trodden::Square* under = v.terrain.trodden.at(n.i, n.j);
            const bool pressed = p && p->changes != (under ? under->changes : 0) && turn_ - p->grown > 12;       // not in every frame while a column passes
            if (!p || p->month != month || p->fine != tile.size || pressed) {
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
                    grow(v, n.i, n.j, v.terrain.frame.season, under);
                    p->month = month, p->fine = tile.size, p->grown = turn_, p->changes = under ? under->changes : 0;
                    v.gpu.write(sprigs_, uint64_t(p - places_.data()) * kSprigs * sizeof(Sprig), made_.data(), made_.size() * sizeof(Sprig));
                }
            }
            p->used = turn_;
            const float share = (few_ ? 0.5f : 1.0f) * std::pow(std::clamp((reach - n.d) / (reach - kFull), 0.0f, 1.0f), 1.3f);
            const auto many = uint32_t(std::ceil(share * kSprigs));
            if (many) draws_.push_back({{float(x - ex), float(y - ey)}, {float((x - tile.x) / tile.size), float((y - tile.y) / tile.size)}, tile.size, tile.layer, uint32_t(p - places_.data()) * kSprigs, share, {int32_t(std::floor(x)), int32_t(std::floor(y))}, float(x - std::floor(x)), float(y - std::floor(y))}), many_.push_back({many, few_ || n.d > 80 ? 1u : n.d > 45 ? 2u : 3u});
        }
    }
    void draw(app::View& v, app::Game&) override {
        if (draws_.empty()) return;
        v.gpu.use(pipeline_, {&sprigs_}, {v.terrain.land()});
        for (size_t i = 0; i < draws_.size(); ++i) {
            v.gpu.constants(draws_[i]);
            v.gpu.draw(kCorners * many_[i].tufts, many_[i].sprigs, 0, draws_[i].first);
        }
    }

private:
    struct Near { int64_t i, j; float d; };
    struct Place { uint64_t key = ~0ull, used = 0; int month = -1; float fine = 0; uint64_t grown = 0; uint32_t changes = 0; };
    struct Draw { float at[2], corner[2]; float tile; uint32_t layer, first; float share; int32_t world[2]; float part[2]; };       // matches the constants in shaders/cover.vert

    void grow(app::View& v, int64_t i, int64_t j, float month, const render::Trodden::Square* under) {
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
            Plant crop = look.asia() ? farmed(f, look, month, lot) : tilled(f, style, month, lot);
            if (crop.across > 0) {                              // into its row
                const float to = (std::floor(f.across / crop.across) + 0.25f) * crop.across - f.across;
                x += std::cos(f.lie) * to, y += std::sin(f.lie) * to, turn = f.lie + 1.5708f;
            }
            Colour green = style == map::Style::South ? Colour{.56f, .505f, .32f} : style == map::Style::Russian ? Colour{.48f, .47f, .27f} : Colour{.405f, .43f, .25f};       // meadows, in the colours of the ground there
            green = mix(green, style == map::Style::South ? Colour{.42f, .45f, .24f} : Colour{.45f, .42f, .28f}, dead * 0.75f);
            if (style != map::Style::South) green = mix(green, {.36f, .47f, .17f}, smooth(4.3f, 5.2f, month) * (1 - smooth(6.0f, 7.3f, month)) * 0.6f);
            green = mix(green, {.55f, .52f, .32f}, 0.45f * lot * lot);
            Plant grass = meadow(f, X + x, Y + y, h, lot, green, dead, month, crop);
            const int bx = int(std::floor(x / cell)), by = int(std::floor(y / cell));
            if (under && bx >= 0 && by >= 0 && bx < kSide && by < kSide) {
                const auto bit = size_t(by * kSide + bx);
                if (under->is[render::Trodden::Gone][bit]) crop.kind = grass.kind = None;
                else if (under->is[render::Trodden::Flat][bit]) for (Plant* q : {&crop, &grass}) if (q->kind != Lump) q->size *= 0.22f, q->c = mix(q->c, {.42f, .37f, .24f}, 0.35f);       // the ruts themselves are in the earth: src/physics
            }
            const auto snorm = [](float v) { return uint32_t(uint16_t(int16_t(std::lround(std::clamp(v / 64, -1.0f, 1.0f) * 32767)))); };
            const auto cm = [](float s) { return uint32_t(std::clamp(s, 0.0f, 1.27f) * 100); };
            const auto place = [](float a) { return uint32_t(std::clamp((a + 1) / float(kSquare + 2), 0.0f, 1.0f) * 65535); };           // a row may lie a little outside
            turn = std::fmod(turn + 12.5664f, 6.2832f) / 6.2832f;
            made_[size_t(n)] = {place(x) | place(y) << 16, v.terrain.landAt(X + x, Y + y), uint32_t(crop.kind) | uint32_t(grass.kind) << 4 | cm(crop.size) << 8 | cm(grass.size) << 15 | uint32_t(turn * 1023) << 22,
                                 (packed(crop.c) & 0xffffffu) | uint32_t(lot * 255) << 24, (packed(grass.c) & 0xffffffu) | uint32_t(grass.across) << 24, snorm(std::cos(f.lie) * f.aside) | snorm(std::sin(f.lie) * f.aside) << 16};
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
    struct Many { uint32_t sprigs, tufts; };
    std::vector<Many> many_;                                    // of each
    uint64_t turn_ = 0;
    bool few_ = false;                                          // a small card: half as many, and not as far
};
}  // namespace

std::unique_ptr<app::Layer> app::makeCover() { return std::make_unique<Cover>(); }
