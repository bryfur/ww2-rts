#include "ground.hpp"
#include <cmath>

namespace sound {
void Survey::on(std::shared_ptr<map::World> w) {
    if (!w || w.get() == world_) return;
    held_ = std::move(w), world_ = held_.get();
    for (Kept& q : kept_) q.key = ~0ull;
}
Land Survey::around(double x, double y, double radius) {
    using namespace map;
    constexpr int kLevel = 10;                                  // cells of 32 m
    const double side = tileSize(kLevel), cells = double(1 << kLevel);
    Land l{0, 0, 0, 0, 0, 0};
    float all = 0;
    constexpr int n = 256;
    for (int i = 0; i < n; ++i) {                               // a sunflower: even over the disc, the middle counting more
        double r = radius * std::sqrt((i + 0.5) / n), a = i * 2.39996323;
        double u = (x + r * std::cos(a) - world_->left) / side, v = (y + r * std::sin(a) - kY0) / side;
        if (u < 0 || v < 0 || u >= cells || v >= cells) continue;
        auto tx = uint32_t(u), ty = uint32_t(v);
        uint64_t k = key(kLevel, tx, ty);
        Kept* t = nullptr;
        for (Kept& q : kept_) if (q.key == k) t = &q;
        if (!t) {
            t = &kept_[0];
            for (Kept& q : kept_) if (q.used < t->used) t = &q;
            if (!t->tile) t->tile = std::make_unique<Tile>();
            world_->bare(kLevel, tx, ty, *t->tile), t->key = k;
        }
        t->used = ++clock_;
        int cx = int((u - tx) * kCells), cy = int((v - ty) * kCells);
        const uint8_t* c = &t->tile->cover[size_t((cy + 1) * kCoverN + cx + 1) * 2];
        const uint16_t h = t->tile->height[(cy + 1) * kHeightN + cx + 1];
        const float w = float(1.3 - r / radius), second = float(c[1]) / 510;
        for (int s = 0; s < 2; ++s) {
            const int kind = s ? c[0] >> 4 : c[0] & 15;
            const float q = w * (s ? second : 1 - second);
            all += q;
            if (kind == Water) (t->tile->sea || h <= kSea + 5 ? l.sea : l.water) += q;
            else (kind == Tree ? l.wood : plain(kind) == Built ? l.village : l.field) += q;
        }
    }
    if (all > 0) for (float* f : {&l.wood, &l.field, &l.village, &l.water, &l.sea}) *f /= all;
    // How much of a town there is around: from the people who lived there.
    double people = 0;
    for (const Place& p : world_->places) if (const double d = std::hypot(double(p.x) - x, double(p.y) - y) / 1000; d < 15) people += p.people / (1 + std::pow(d / (1.5 + std::sqrt(p.people / 1e5)), 4));
    l.town = std::clamp((float(std::log10(people + 1)) - 4.4f) / 1.5f, 0.0f, 1.0f);
    return l;
}
}  // namespace sound
