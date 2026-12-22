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
    /* Girder */ {1.60f, 0.09f, 0.09f, 0.9f, {{84, 82, 80}, {104, 78, 62}}, 0.05f, 50},
    /* Splash */ {0.30f, 0.22f, 0.20f, 1.8f, {{196, 208, 214}, {226, 232, 236}}, 0.35f, 3.2f},
};
}  // namespace

void Chunks::init(app::View& v) {
    PipelineInfo p{.vert = physics_chunk_vert, .frag = physics_chunk_frag, .buffers = 1, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples};
    pipeline_ = v.gpu.pipeline(p);
    PipelineInfo d{.vert = physics_chunk_vert, .buffers = 1, .depth = Format::Depth, .compare = Compare::Less, .bias = 1.5f};
    shadow_ = v.gpu.pipeline(d);
}
void Chunks::shutdown(Gpu& gpu) { gpu.destroy(pipeline_), gpu.destroy(shadow_); }

// All that does not change while it flies and lies, worked out once.
void Chunks::make(app::View& v, const Burst& b, Sort s, int many, std::vector<Piece>& out) {
    const Kind& k = kinds[s];
    const float exag = v.terrain.frame.exag, ct = std::cos(b.turn), st = std::sin(b.turn), r = k.drag;
    out.reserve(size_t(many));
    for (int i = 0; i < many; ++i) {
        Dice d{scramble(b.id * 0x9e3779b1u + uint32_t(i) * 7919u + uint32_t(s) * 104729u)};
        const float u = (d() * 2 - 1) * b.l, w = (d() * 2 - 1) * b.w;
        Piece p;
        p.up = b.low + (b.high - b.low) * d(), p.grow = 0.5f + k.vary * d() * d();
        p.x = b.x + double(u * ct - w * st), p.y = b.y + double(u * st + w * ct);
        const float way = b.away + (d() + d() - 1) * b.spread;
        p.out = b.fast * (0.25f + 0.9f * d()), p.lift = b.fast * (0.15f + 0.9f * d()), p.cw = std::cos(way), p.sw = std::sin(way);
        // When it is down: the ground there is taken to be as high as where it sets out.
        float lo = 0, hi = 1;
        while (p.high(hi, r) > 0 && hi < 16) hi *= 1.5f;
        for (int q = 0; q < 14; ++q) { const float m = (lo + hi) / 2; (p.high(m, r) > 0 ? lo : hi) = m; }
        p.land = std::max(hi, 0.02f), p.hop = r > 1 || s == Beam ? 0 : 0.35f * d(), p.roll = p.out * std::exp(-r * p.land) * p.hop;
        p.spin = (3 + 9 * d()) * (d() < 0.5f ? -1 : 1) / (0.4f + k.l), p.turn = d() * 6.28f, p.yaw = d() * 6.28f;
        const float a = p.gone(p.land, r) + p.roll;
        p.ground0 = v.terrain.groundAt(p.x, p.y) * exag, p.ground1 = v.terrain.groundAt(p.x + double(p.cw * a), p.y + double(p.sw * a)) * exag;
        const float mix = d(), dark = 0.8f + 0.35f * d();
        auto tone = [&](int q) { return uint32_t(std::clamp((float(k.c[0][q]) + float(k.c[1][q] - k.c[0][q]) * mix) * dark, 0.0f, 255.0f)); };
        p.colour = tone(0) | tone(1) << 8 | tone(2) << 16 | 0xff000000u;
        out.push_back(p);
    }
}

void Chunks::add(app::View& v, const Burst& b, Sort s, int many) {
    const Kind& k = kinds[s];
    if (b.age < 0 || b.age > k.life || list_.size() >= most_ || many <= 0) return;
    // Nobody sees a brick from a kilometre away: fewer of them, and then none.
    const float reach = (v.gpu.small ? 220.0f : 700.0f) * std::sqrt(std::max(k.l, 0.15f) / 0.2f), rough = std::hypot(float(b.x - ex_), float(b.y - ey_));
    if (rough > reach) return;
    if (v.gpu.small) many = (many + 1) / 2;
    auto& made = made_[uint64_t(b.id) << 8 | s];
    if (made.pieces.empty()) make(v, b, s, many, made.pieces);
    made.used = turn_;
    const float far = std::hypot(rough, float(ez_) - made.pieces[0].ground0), r = k.drag, thin = std::clamp(2 - 2 * far / reach, 0.0f, 1.0f);
    const size_t n = std::min(size_t(float(made.pieces.size()) * thin), most_ - list_.size());
    for (size_t i = 0; i < n; ++i) {
        const Piece& p = made.pieces[i];
        float z, along, turn = p.turn + p.spin * std::min(b.age, p.land);
        const float half = k.h * p.grow;
        if (b.age < p.land) along = p.gone(b.age, r), z = p.ground0 + (p.ground1 - p.ground0) * b.age / p.land + p.high(b.age, r) + half;
        else {                                                  // one hop, then it lies
            const float after = b.age - p.land, last = 0.45f * p.hop / 0.35f, h = last > 0.02f ? std::min(after / last, 1.0f) : 1;
            along = p.gone(p.land, r) + p.roll * h, z = p.ground1 + half + 0.8f * p.roll * h * (1 - h);
            const float flat = std::round(turn / 3.14159265f) * 3.14159265f;          // it turns on until it lies flat
            turn += (flat - turn) * h * h * (3 - 2 * h);
        }
        const float fade = std::clamp((k.life - b.age) / 3, 0.0f, 1.0f);
        Chunk c;
        c.at = {float(p.x - ex_) + p.cw * along, float(p.y - ey_) + p.sw * along, z - float(ez_) - (1 - fade) * 2 * half};
        c.turn = turn, c.axis = {0, 1, 0}, c.yaw = p.yaw, c.half = {k.l * p.grow, k.w * (0.6f + 0.4f * p.grow), half}, c.colour = p.colour;
        list_.push_back(c);
    }
}
void Chunks::begin(app::View& v) {
    list_.clear(), most_ = v.gpu.small ? 700 : 5000, v.camera.eye(ex_, ey_, ez_);
    if (++turn_ % 64 == 0) std::erase_if(made_, [&](const auto& m) { return m.second.used + 120 < turn_; });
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
