#include "chunks.hpp"
#include "physics_chunk_frag.h"
#include "physics_chunk_vert.h"

namespace physics {
namespace {
uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
struct Dice { uint32_t s; float operator()() { s = s * 1664525u + 1013904223u; return float(scramble(s) >> 8) * (1.0f / 16777216.0f); } };
// Half its size, how much it varies, colours, and how it flies: light things are held back by the air.
struct Kind { float l, w, h, vary; uint8_t c[2][3]; float drag, life; };
const Kind kinds[] = {
    /* Clod   */ {0.10f, 0.09f, 0.07f, 1.4f, {{92, 74, 54}, {70, 56, 42}}, 0.15f, 14},
    /* Brick  */ {0.16f, 0.11f, 0.09f, 1.5f, {{142, 92, 74}, {178, 168, 150}}, 0.08f, 40},
    /* Tile   */ {0.19f, 0.12f, 0.02f, 0.6f, {{136, 72, 52}, {110, 62, 50}}, 0.5f, 40},
    /* Straw  */ {0.32f, 0.20f, 0.05f, 1.0f, {{150, 134, 92}, {116, 104, 78}}, 1.1f, 40},
    /* Beam   */ {1.30f, 0.09f, 0.08f, 0.8f, {{98, 78, 58}, {60, 48, 38}}, 0.06f, 50},
    /* Board  */ {0.70f, 0.09f, 0.018f, 0.7f, {{128, 108, 82}, {92, 76, 58}}, 0.3f, 45},
    /* Branch */ {0.80f, 0.045f, 0.04f, 1.2f, {{94, 76, 56}, {116, 98, 74}}, 0.25f, 45},
    /* Leaf   */ {0.16f, 0.12f, 0.02f, 0.8f, {{78, 96, 44}, {96, 110, 56}}, 2.4f, 12},
};
}  // namespace

void Chunks::init(app::View& v) {
    PipelineInfo p{.vert = physics_chunk_vert, .frag = physics_chunk_frag, .buffers = 1, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples};
    pipeline_ = v.gpu.pipeline(p);
    PipelineInfo d{.vert = physics_chunk_vert, .buffers = 1, .depth = Format::Depth, .compare = Compare::Less, .bias = 1.5f};
    shadow_ = v.gpu.pipeline(d);
}
void Chunks::shutdown(Gpu& gpu) { gpu.destroy(pipeline_), gpu.destroy(shadow_); }

void Chunks::add(app::View& v, const Burst& b, Sort s, int many) {
    const Kind& k = kinds[s];
    if (b.age < 0 || b.age > k.life) return;
    double ex, ey, ez;
    v.camera.eye(ex, ey, ez);
    const float exag = v.terrain.frame.exag, far = std::hypot(float(b.x - ex), float(b.y - ey), float(ez) - v.terrain.groundAt(b.x, b.y) * exag);
    // Nobody sees a brick from a kilometre away: fewer of them, and then none.
    const float reach = (v.gpu.small ? 260.0f : 700.0f) * std::sqrt(std::max(k.l, 0.15f) / 0.2f);
    if (far > reach) return;
    many = int(float(many) * std::clamp(2 - 2 * far / reach, 0.0f, 1.0f) * (v.gpu.small ? 0.5f : 1.0f));
    const float ct = std::cos(b.turn), st = std::sin(b.turn);
    for (int i = 0; i < many && list_.size() < most_; ++i) {
        Dice d{scramble(b.id * 0x9e3779b1u + uint32_t(i) * 7919u + uint32_t(s) * 104729u)};
        const float u = (d() * 2 - 1) * b.l, w = (d() * 2 - 1) * b.w, up = b.low + (b.high - b.low) * d(), grow = 0.5f + k.vary * d() * d();
        const double x0 = b.x + double(u * ct - w * st), y0 = b.y + double(u * st + w * ct);
        const float way = b.away + (d() + d() - 1) * b.spread, out = b.fast * (0.25f + 0.9f * d()), lift = b.fast * (0.15f + 0.9f * d());
        // With drag: v e^-kt; falling, it comes to an even pace.
        const float ground0 = v.terrain.groundAt(x0, y0) * exag, r = k.drag;
        auto gone = [&](float t) { return out * (1 - std::exp(-r * t)) / r; };
        auto high = [&](float t) { const float e = (1 - std::exp(-r * t)) / r; return up + lift * e - 9.81f / r * (t - e); };
        // When it is down: the ground there is taken to be as high as where most of its kind fall.
        const float cw = std::cos(way), sw = std::sin(way);
        float lo = 0, hi = 1;
        while (high(hi) > 0 && hi < 16) hi *= 1.5f;
        for (int q = 0; q < 14; ++q) { const float m = (lo + hi) / 2; (high(m) > 0 ? lo : hi) = m; }
        const float land = std::max(hi, 0.02f), a = gone(land), hop = r > 1 || s == Beam ? 0 : 0.35f * d(), roll = out * std::exp(-r * land) * hop;
        const float g1 = v.terrain.groundAt(x0 + double(cw * (a + roll)), y0 + double(sw * (a + roll))) * exag;
        float t = std::min(b.age, land), z, along, spin = (3 + 9 * d()) * (d() < 0.5f ? -1 : 1) / (0.4f + k.l), turn = d() * 6.28f + spin * t;
        const float half = k.h * grow;
        if (b.age < land) along = gone(t), z = ground0 + (g1 - ground0) * along / std::max(a, 0.01f) + high(t) + half;
        else {                                                  // one hop, then it lies
            const float after = b.age - land, last = 0.45f * hop / 0.35f, h = last > 0.02f ? std::min(after / last, 1.0f) : 1;
            along = a + roll * h, z = g1 + half + 0.8f * roll * 0.25f * 4 * h * (1 - h);
            // It turns on until it lies flat.
            const float flat = std::round(turn / 3.14159265f) * 3.14159265f;
            turn += (flat - turn) * h * h * (3 - 2 * h);
        }
        const float fade = std::clamp((k.life - b.age) / 3, 0.0f, 1.0f), mix = d(), dark = 0.8f + 0.35f * d();
        auto tone = [&](int q) { return uint32_t(std::clamp((float(k.c[0][q]) + float(k.c[1][q] - k.c[0][q]) * mix) * dark, 0.0f, 255.0f)); };
        Chunk c;
        c.at = {float(x0 - ex) + cw * along, float(y0 - ey) + sw * along, z - float(ez) - (1 - fade) * 2 * half};
        c.turn = turn, c.axis = {0, 1, 0}, c.yaw = d() * 6.28f;
        c.half = {k.l * grow, k.w * (0.6f + 0.4f * grow), half}, c.colour = tone(0) | tone(1) << 8 | tone(2) << 16 | 0xff000000u;
        list_.push_back(c);
    }
}
void Chunks::end(app::View& v) {
    count = int(list_.size());
    if (list_.empty()) return;
    slice_ = v.gpu.alloc<Chunk>(list_.size());
    std::memcpy(slice_.map, list_.data(), list_.size() * sizeof(Chunk));
}
void Chunks::draw(app::View& v, bool sun) {
    if (list_.empty()) return;
    const uint32_t push = sun;
    v.gpu.use(sun ? shadow_ : pipeline_, {&slice_.buffer}, {sun ? Textures{} : v.terrain.land()});
    v.gpu.constants(push);
    v.gpu.draw(36, uint32_t(list_.size()), 0, slice_.first);
}
}  // namespace physics
