// The smoke of burning towns from far off: where many houses burn, one column over each kilometre, and at night their light on it. The war's
// record says which cells of 64 m were set alight and when (Campaign::shelled); whether houses stand there says the map. Close by, each
// house has its own fire and smoke (breaking.cpp, src/units/fire.cpp), and these fade. How long a town burns is ours.
#include "app/game.hpp"
#include "campaign/campaign.hpp"
#include "map/codec.hpp"
#include "physics/mark.hpp"
#include "units_fire_frag.h"
#include "units_fire_vert.h"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace {
constexpr double kColumn = 1024;                                // one for each square of this side
constexpr float kNear = 900, kFull = 2600;                      // metres from the eye: none within, all of it beyond
constexpr int kPuffs = 15;
constexpr double kBurns = 20 * 60;                              // minutes until a cell is out
float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
uint32_t rgba(float r, float g, float b, float a) {
    auto q = [](float v) { return uint32_t(std::clamp(v, 0.0f, 1.0f) * 255 + 0.5f); };
    return q(r) | q(g) << 8 | q(b) << 16 | q(a) << 24;
}

class Pall : public app::Layer {
public:
    void init(app::View& v, app::Game&) override {
        PipelineInfo p{.vert = units_fire_vert, .frag = units_fire_frag, .buffers = 1, .textures = {v.terrain.land()}, .colour = v.colour, .depth = v.depth, .samples = v.samples, .write = false, .blend = true};
        pipeline_ = v.gpu.pipeline(p);
    }
    void shutdown(Gpu& gpu) override { if (pipeline_) gpu.destroy(pipeline_); }
    void take(app::Game&, const app::Opening&) override { hour_ = -1, columns_.clear(), homes_.clear(); }

    void update(app::View& v, app::Game& g) override {
        list_.clear(), count_ = 0;
        if (!g.war || v.camera.dist > 80000) return;
        const campaign::Campaign& c = *g.war;
        const double minute = g.minutes();
        if (c.hour != hour_) hour_ = c.hour, gather(v, c, minute);
        if (columns_.empty()) return;
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        const map::Sky& sky = v.terrain.sky;
        const bool fair = v.terrain.fair;
        const float dark = fair ? 0 : ramp(-0.03f, -0.12f, sky.sun), exag = v.terrain.frame.exag;
        const float blow = std::hypot(sky.windX, sky.windY), wx = fair || blow < 0.5f ? 2.6f : sky.windX, wy = fair || blow < 0.5f ? 1.1f : sky.windY;
        const double now = g.reel.now();
        for (const Column& o : columns_) {
            const float x = float(o.x - ex), y = float(o.y - ey), z = v.terrain.groundAt(o.x, o.y) * exag - float(ez), d = std::sqrt(x * x + y * y + z * z);
            const float seen = ramp(kNear, kFull, d) * ramp(90000, 45000, d);
            if (seen <= 0) continue;
            const float much = std::sqrt(o.strong), high = std::min(1500.0f, 170 + 230 * much), far = 1 + 1.6f * ramp(6000, 30000, d), wide = (16 + 14 * std::min(much, 6.0f)) * far;        // from far off they run together
            const double turn = now / (26 + 6 * double(much)) * kPuffs / 6;         // a puff takes the place of the next in some seconds
            for (int i = 0; i < kPuffs; ++i) {
                const auto round = int64_t(std::floor(turn));
                const float u = (float(i) + float(turn - std::floor(turn))) / float(kPuffs);
                const uint32_t h = map::mix32(int32_t(int64_t(i) - round), int32_t(o.id), 91);        // it keeps its number on the way up
                const float r0 = map::unit32(h) - 0.5f, r1 = map::unit32(h * 69069u) - 0.5f, up = high * std::pow(u, 0.85f), size = wide * (0.8f + 0.4f * map::unit32(h * 40503u)) + 0.30f * up * far;
                const float drift = std::min(up / 5.0f + 260 * u * u, 900.0f) * far, tone = 0.13f + 0.20f * u + 0.04f * r0;
                const float a = std::min(0.86f, 0.46f + 0.12f * much) * ramp(0, 0.07f, u) * (1 - u) * (1 - 0.35f * u) * seen;
                const float glow = dark * ramp(0.34f, 0.0f, u) * 0.16f * std::min(1.0f, 0.4f + 0.2f * much) * seen;
                if (a > 0.01f) list_.push_back({{x + wx * drift + r0 * size * 0.9f, y + wy * drift + r1 * size * 0.9f, z + 10 + up}, size, {0, 0, 0}, glow, rgba(tone * 1.10f, tone, tone * 0.90f, a), 0, map::unit32(h * 1664525u), 0});
            }
            if (dark > 0.02f) {                                 // what it throws on the roofs round about
                const float flicker = 0.88f + 0.12f * float(std::sin(std::fmod(now * 5 + double(o.id % 97), 6.2832)));
                list_.push_back({{x, y, z + 22}, 240 + 110 * std::min(much, 8.0f), {0, 0, 0}, 1, rgba(1, 0.50f, 0.22f, std::min(0.17f, 0.05f + 0.025f * much) * dark * flicker * seen), 5, 0, 0});
            }
        }
        if (list_.empty()) return;
        std::sort(list_.begin(), list_.end(), [](const Sprite& a, const Sprite& b) { return a.at.x * a.at.x + a.at.y * a.at.y + a.at.z * a.at.z > b.at.x * b.at.x + b.at.y * b.at.y + b.at.z * b.at.z; });
        sprites_ = v.gpu.alloc<Sprite>(list_.size());
        std::copy(list_.begin(), list_.end(), sprites_.map);
        count_ = uint32_t(list_.size());
    }
    void draw(app::View& v, app::Game&) override {
        if (!count_) return;
        v.gpu.use(pipeline_, {&sprites_.buffer}, {v.terrain.land()});
        v.gpu.draw(6, count_, 0, sprites_.first);
    }

private:
    struct Sprite { Vec3 at; float size; Vec3 axis; float glow; uint32_t colour, kind; float seed, spin; };      // as in units::Fire and shaders/units_fire.vert
    struct Column { double x = 0, y = 0; float strong = 0; uint32_t id = 0; };

    void gather(app::View& v, const campaign::Campaign& c, double minute) {
        std::unordered_map<uint64_t, Column> all;
        constexpr int side = campaign::Campaign::Shelled::kSide;
        const auto burning = [&](double x, double y, int32_t lit) {
            const double age = minute - lit;
            if (lit < 0 || age < 0 || age > kBurns) return;
            const auto cx = int32_t(std::floor(x / physics::kMarkCell)), cy = int32_t(std::floor(y / physics::kMarkCell));
            auto [home, fresh] = homes_.try_emplace(uint64_t(uint32_t(cx)) << 32 | uint32_t(cy), false);
            if (fresh) for (double a : {-20.0, 20.0}) for (double b : {-20.0, 20.0}) home->second |= map::plain(v.world.cover(x + a, y + b)) == map::Built;
            if (!home->second) return;
            const float strong = ramp(0, 40, float(age)) * (1 - 0.8f * ramp(180, 480, float(age))) * (1 - ramp(600, float(kBurns), float(age)));
            Column& o = all[uint64_t(uint32_t(int32_t(std::floor(x / kColumn)))) << 32 | uint32_t(int32_t(std::floor(y / kColumn)))];
            o.x += x * double(strong), o.y += y * double(strong), o.strong += strong;
        };
        for (const auto& s : c.shelled) for (const auto& p : *s.spots) if (p.lit >= 0)
            burning(c.ground->x0 + (s.cell % c.ground->w * side + p.at % side + 0.5) * physics::kMarkCell, c.ground->y0 + (s.cell / c.ground->w * side + p.at / side + 0.5) * physics::kMarkCell, p.lit);
        columns_.clear();
        for (auto& [key, o] : all) if (o.strong > 0.05f) o.x /= double(o.strong), o.y /= double(o.strong), o.id = uint32_t(key * 0x9e3779b97f4a7c15ull >> 40), columns_.push_back(o);
        std::sort(columns_.begin(), columns_.end(), [](const Column& a, const Column& b) { return a.strong > b.strong; });
        if (columns_.size() > 160) columns_.resize(160);
        if (std::getenv("WW2_PALL")) printf("pall: %zu columns, the greatest %.1f, of %zu cells\n", columns_.size(), columns_.empty() ? 0.0 : double(columns_[0].strong), homes_.size());
    }

    Pipeline pipeline_;
    Slice<Sprite> sprites_{};
    std::vector<Sprite> list_;
    std::vector<Column> columns_;
    std::unordered_map<uint64_t, bool> homes_;                  // of cells of 64 m: whether houses stand there
    uint32_t count_ = 0;
    int hour_ = -1;
};
}  // namespace

std::unique_ptr<app::Layer> app::makePall() { return std::make_unique<Pall>(); }
