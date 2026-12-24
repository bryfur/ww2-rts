#include "earth.hpp"
#include "map/codec.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <tuple>

namespace physics {
namespace {
uint64_t name(int64_t i, int64_t j) { return uint64_t(uint32_t(int32_t(j))) << 32 | uint32_t(int32_t(i)); }
int64_t down(double v) { return int64_t(std::floor(v)); }
uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
float knot(int64_t x, int64_t y) { return float(scramble(uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u) >> 8) * (1.0f / 16777216.0f); }
constexpr int kTile = 64;
constexpr int64_t kOld = int64_t(1) << 62;                       // a block with something new in it: what stands there is still good to look at
float square_(float v) { return v * v; }
}  // namespace

void Earth::init(int side) {
    side_ = side, placed_ = false;
    for (int l = 0; l < kLevels; ++l) height_[l].assign(size_t(side) * size_t(side), 32768), skin_[l].assign(size_t(side) * size_t(side), 0), holds_[l].assign(size_t(side / kBlock) * size_t(side / kBlock), -1), blank_[l].assign(holds_[l].size(), 0), good_[l] = 0;
}

void Earth::mark(const Dig& d, int by) {
    if (std::fabs(d.depth) < 0.05f && std::fabs(d.rim) < 0.05f) return;
    const float r = d.r * 1.6f + 0.3f;
    const auto x0 = down((d.x - map::kX0 - double(std::fabs(d.ax) + r)) / kQuad), x1 = down((d.x - map::kX0 + double(std::fabs(d.ax) + r)) / kQuad);
    const auto y0 = down((d.y - map::kY0 - double(std::fabs(d.ay) + r)) / kQuad), y1 = down((d.y - map::kY0 + double(std::fabs(d.ay) + r)) / kQuad);
    for (int64_t j = std::max<int64_t>(y0, 0); j <= y1; ++j) for (int64_t i = std::max<int64_t>(x0, 0); i <= x1; ++i) {
        const uint64_t k = uint64_t(j / kTile) << 32 | uint64_t(i / kTile);
        auto& t = quads_[k];
        if (t.empty()) t.assign(size_t(kTile) * kTile, 0);
        uint16_t& n = t[size_t(j % kTile) * kTile + size_t(i % kTile)];
        const uint16_t was = n;
        n = uint16_t(n + by);
        if (!was != !n) ++changes_;
    }
}
void Earth::soil(double x0, double y0, double x1, double y1) {
    if (!side_) return;
    for (int l = 0; l < kLevels; ++l) {
        const double b = double(kCell[l]) * kBlock, w = double(kThrown * kCell[l]);
        const int64_t n = side_ / kBlock, i0 = down((x0 - w + kShift) / b), i1 = down((x1 + w + kShift) / b), j0 = down((y0 - w + kShift) / b), j1 = down((y1 + w + kShift) / b);
        for (int64_t j = j0; j <= j1; ++j) for (int64_t i = i0; i <= i1; ++i) {
            int64_t& h = holds_[l][size_t(j % n) * size_t(n) + size_t(i % n)];
            if (h == (j << 32 | i)) h |= kOld, idle_ = false;
        }
    }
}
void Earth::enter(uint64_t owner, const Owner& o, bool in) {
    for (int64_t j = down(o.y0 / kIndex); j <= down(o.y1 / kIndex); ++j) for (int64_t i = down(o.x0 / kIndex); i <= down(o.x1 / kIndex); ++i) {
        auto& list = index_[name(i, j)];
        if (in) list.push_back(owner);
        else {
            std::erase(list, owner);
            if (list.empty()) index_.erase(name(i, j));
        }
    }
}
void Earth::soil(const Dig& d) {
    const double r = double(reach(d)), a = double(std::fabs(d.ax)) + r, b = double(std::fabs(d.ay)) + r;
    soil(d.x - a, d.y - b, d.x + a, d.y + b);
}
// What it had already and has again stays as it is: a company that digs one hole more costs one hole.
void Earth::set(uint64_t owner, std::vector<Dig> digs) {
    auto name_ = [](const Dig& d) { return std::tie(d.x, d.y, d.ax, d.ay, d.r, d.depth, d.rim, d.wall, d.bare, d.soot, d.id); };
    auto before = [&](const Dig& a, const Dig& b) { return name_(a) < name_(b); };
    std::sort(digs.begin(), digs.end(), before);
    {
        static const std::vector<Dig> none;
        const auto it = owners_.find(owner);
        std::vector<Dig> had = it == owners_.end() ? none : it->second.digs, changed;
        std::sort(had.begin(), had.end(), before);
        std::set_symmetric_difference(had.begin(), had.end(), digs.begin(), digs.end(), std::back_inserter(changed), before);
        if (changed.empty()) return;
        for (const Dig& d : changed) soil(d);
    }
    if (const auto it = owners_.find(owner); it != owners_.end()) {
        for (const Dig& d : it->second.digs) mark(d, -1);
        enter(owner, it->second, false), owners_.erase(it);
    }
    if (digs.empty()) return;
    Owner o{std::move(digs), 1e18, 1e18, -1e18, -1e18};
    for (const Dig& d : o.digs) {
        const double r = double(reach(d)), a = double(std::fabs(d.ax)) + r, b = double(std::fabs(d.ay)) + r;
        o.x0 = std::min(o.x0, d.x - a), o.x1 = std::max(o.x1, d.x + a), o.y0 = std::min(o.y0, d.y - b), o.y1 = std::max(o.y1, d.y + b), mark(d, 1);
    }
    enter(owner, o, true), owners_.emplace(owner, std::move(o));
}
void Earth::add(uint64_t owner, const Dig& d) {
    const double r = double(reach(d)), a = double(std::fabs(d.ax)) + r, b = double(std::fabs(d.ay)) + r;
    const auto it = owners_.find(owner);
    if (it == owners_.end()) { set(owner, {d}); return; }
    Owner& o = it->second;
    if (d.x - a >= o.x0 && d.x + a <= o.x1 && d.y - b >= o.y0 && d.y + b <= o.y1) o.digs.push_back(d), mark(d, 1), soil(d);
    else {                                                      // it reaches further than the others
        enter(owner, o, false);
        o.digs.push_back(d), mark(d, 1), soil(d);
        o.x0 = std::min(o.x0, d.x - a), o.x1 = std::max(o.x1, d.x + a), o.y0 = std::min(o.y0, d.y - b), o.y1 = std::max(o.y1, d.y + b);
        enter(owner, o, true);
    }
}
void Earth::clear() {
    for (auto& [k, o] : owners_) soil(o.x0, o.y0, o.x1, o.y1);
    owners_.clear(), index_.clear(), quads_.clear(), ++changes_;
}

void Earth::look(double x, double y) {
    if (!side_) return;
    for (int l = 0; l < kLevels; ++l) {
        const double b = double(kCell[l]) * kBlock;
        const int64_t i = std::llround((x + kShift) / b) * kBlock, j = std::llround((y + kShift) / b) * kBlock;
        if (placed_ && i == at_[l][0] && j == at_[l][1]) continue;
        at_[l][0] = i, at_[l][1] = j, idle_ = false;
    }
    placed_ = true;
}

bool Earth::work(double budget, int most) {
    if (!side_ || !placed_) return true;
    if (idle_) return true;
    const auto begun = std::chrono::steady_clock::now();
    auto late = [&] { return most <= 0 || std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begun).count() > budget; };
    const int n = side_ / kBlock, half = n / 2;
    bool all = true;
    for (int l = 0; l < kLevels; ++l) {
        // Rings round the middle, so that what is in order is always a square there.
        const int64_t ci = at_[l][0] / kBlock, cj = at_[l][1] / kBlock;
        int sound = half;
        for (int r = 0; r < half; ++r) for (int b = -r - 1; b <= r; ++b) for (int a = -r - 1; a <= r; a += b == -r - 1 || b == r ? 1 : 2 * r + 1) {
            const int64_t i = ci + a, j = cj + b;
            int64_t& h = holds_[l][size_t(j % n) * size_t(n) + size_t(i % n)];
            const int64_t want = j << 32 | i;
            if (h == want) continue;
            if (late()) { if ((h & ~kOld) != want) sound = std::min(sound, r); all = false; continue; }
            most -= fill(l, int(i), int(j)), h = want;
        }
        good_[l] = std::max(0.0f, float(sound) * kBlock * kCell[l] - 2 * kCell[l]);
    }
    return idle_ = all;
}

// Where several overlap the deepest counts, and the highest rim: so it does not matter which was first.
bool Earth::fill(int l, int bi, int bj) {
    const float cell = kCell[l];
    const double x0 = double(int64_t(bi) * kBlock) * double(cell) - kShift, y0 = double(int64_t(bj) * kBlock) * double(cell) - kShift, size = double(cell) * kBlock;
    static thread_local std::vector<const Dig*> near;
    static thread_local std::vector<uint64_t> whose;
    near.clear(), whose.clear();
    const double w = double(kThrown * cell);
    for (int64_t j = down((y0 - w) / kIndex); j <= down((y0 + size + w) / kIndex); ++j) for (int64_t i = down((x0 - w) / kIndex); i <= down((x0 + size + w) / kIndex); ++i)
        if (const auto it = index_.find(name(i, j)); it != index_.end()) whose.insert(whose.end(), it->second.begin(), it->second.end());
    std::sort(whose.begin(), whose.end()), whose.erase(std::unique(whose.begin(), whose.end()), whose.end());
    for (const uint64_t w : whose) for (const Dig& d : owners_.at(w).digs) {
        const double r = double(std::max(reach(d), kThrown * cell)), a = double(std::fabs(d.ax)) + r, b = double(std::fabs(d.ay)) + r;
        if (d.x + a > x0 && d.x - a < x0 + size && d.y + b > y0 && d.y - b < y0 + size) near.push_back(&d);
    }
    const int n = side_, px = int((int64_t(bi) * kBlock) % n), py = int((int64_t(bj) * kBlock) % n);
    uint8_t& blank = blank_[l][size_t(py / kBlock) * size_t(n / kBlock) + size_t(px / kBlock)];
    if (near.empty() && blank) return false;
    blank = near.empty();
    static thread_local float low[kBlock * kBlock], high[kBlock * kBlock], bare[kBlock * kBlock], soot[kBlock * kBlock], rag[kBlock * kBlock];
    std::fill_n(low, kBlock * kBlock, 0.0f), std::fill_n(high, kBlock * kBlock, 0.0f), std::fill_n(bare, kBlock * kBlock, 0.0f), std::fill_n(soot, kBlock * kBlock, 0.0f);
    if (!near.empty() && l < 2) {                               // ragged edges: smooth noise with knots every metre and a half
        const double k = 1 / 1.5;
        for (int v = 0; v < kBlock; ++v) for (int u = 0; u < kBlock; ++u) {
            const double x = (x0 + (u + 0.5) * double(cell)) * k, y = (y0 + (v + 0.5) * double(cell)) * k;
            const int64_t i = down(x), j = down(y);
            auto s = [](float t) { return t * t * (3 - 2 * t); };
            const float a = s(float(x - double(i))), b = s(float(y - double(j)));
            const float p = knot(i, j) * (1 - a) + knot(i + 1, j) * a, q = knot(i, j + 1) * (1 - a) + knot(i + 1, j + 1) * a;
            rag[v * kBlock + u] = p * (1 - b) + q * b - 0.5f;
        }
    } else std::fill_n(rag, kBlock * kBlock, 0.0f);
    for (const Dig* d : near) {
        // What is smaller than a square of the sheet is spread over it, and so much shallower: a hole both ways, a trench only across. Its colour fades
        // less than its depth, for that is what one sees from above; in the widest sheet it fades alike, or a field with some holes would be bare.
        const float r = std::max(d->r, cell * 0.9f), length = std::sqrt(d->ax * d->ax + d->ay * d->ay), share = length > r ? d->r / r : square_(d->r / r), seen = l == 2 ? share : std::sqrt(share);
        const float depth = d->depth * share, rim = d->rim * share, full = d->bare * seen, black = d->soot * seen, out = kThrown * r, steep = 1 + 5 * d->wall;
        const float ox = float(x0 - d->x) + cell * 0.5f, oy = float(y0 - d->y) + cell * 0.5f, ex = length > 0 ? d->ax / length : 1, ey = length > 0 ? d->ay / length : 0;
        const float wx = std::fabs(d->ax) + out, wy = std::fabs(d->ay) + out;
        const int u0 = std::max(0, int((-wx - ox) / cell)), u1 = std::min(kBlock - 1, int((wx - ox) / cell) + 1), v0 = std::max(0, int((-wy - oy) / cell)), v1 = std::min(kBlock - 1, int((wy - oy) / cell) + 1);
        for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
            const float x = ox + float(u) * cell, y = oy + float(v) * cell, along = std::clamp(x * ex + y * ey, -length, length), qx = x - ex * along, qy = y - ey * along;
            const int at = v * kBlock + u;
            const float t = std::sqrt(qx * qx + qy * qy) / r + rag[at] * (d->wall > 0.5f ? 0.15f : 0.35f);
            if (t > kThrown) continue;
            if (t < 1) {
                float down_ = 1 - std::max(t, 0.0f) * std::max(t, 0.0f);
                down_ = std::min(1.0f, down_ * steep);
                low[at] = std::min(low[at], -depth * down_);
            }
            const float k = (t - 1.12f) / 0.38f;
            if (k > -1 && k < 1) high[at] = std::max(high[at], rim * square_(1 - k * k));
            bare[at] = std::max({bare[at], full * std::clamp((2.1f - t + rag[at] * 1.6f) / 0.9f, 0.0f, 1.0f), full * 0.34f * std::clamp((kThrown - t + rag[at] * 1.2f) / 1.4f, 0.0f, 1.0f)});       // and crumbs beyond
            soot[at] = std::max(soot[at], black * std::clamp(1.5f - t, 0.0f, 1.0f));
        }
    }
    for (int v = 0; v < kBlock; ++v) for (int u = 0; u < kBlock; ++u) {
        const int at = v * kBlock + u;
        const size_t to = size_t(py + v) * size_t(n) + size_t(px + u);
        const float h = low[at] < 0 ? low[at] + high[at] * std::max(0.0f, 1 + low[at] * 4) : high[at];
        height_[l][to] = uint16_t(std::clamp(h * 4096 + 32768.5f, 0.0f, 65535.0f));
        skin_[l][to] = uint32_t(bare[at] * 255 + 0.5f) | uint32_t(soot[at] * 255 + 0.5f) << 8;
    }
    fresh_.push_back({l, px, py});
    return true;
}

float Earth::at(double x, double y) const {
    if (!placed_) return 0;
    for (int l = 0; l < 2; ++l) {
        const double c = double(kCell[l]);
        if (std::max(std::fabs(x - middle(l, 0)), std::fabs(y - middle(l, 1))) > double(good_[l])) continue;
        const double u = (x + kShift) / c - 0.5, v = (y + kShift) / c - 0.5;
        const int64_t i = down(u), j = down(v);
        const auto s = float(u - double(i)), t = float(v - double(j));
        const auto n = int64_t(side_);
        auto h = [&](int64_t a, int64_t b) { return (float(height_[l][size_t(b % n) * size_t(n) + size_t(a % n)]) - 32768) / 4096; };
        const float a = h(i, j) + (h(i + 1, j) - h(i, j)) * s, b = h(i, j + 1) + (h(i + 1, j + 1) - h(i, j + 1)) * s;
        return a + (b - a) * t;
    }
    return 0;
}
bool Earth::dug(double x, double y, float within) const {
    const double w = double(within);
    for (int64_t j = down((y - w) / kIndex); j <= down((y + w) / kIndex); ++j) for (int64_t i = down((x - w) / kIndex); i <= down((x + w) / kIndex); ++i)
        if (const auto it = index_.find(name(i, j)); it != index_.end()) for (const uint64_t o : it->second) for (const Dig& d : owners_.at(o).digs) {
            if (d.depth < 0.15f) continue;
            const double l = std::sqrt(double(d.ax * d.ax + d.ay * d.ay)), dx = x - d.x, dy = y - d.y, a = l > 0 ? std::clamp((dx * double(d.ax) + dy * double(d.ay)) / l, -l, l) / l : 0;
            const double px = dx - a * double(d.ax), py = dy - a * double(d.ay);
            if (px * px + py * py < (double(d.r) + w) * (double(d.r) + w)) return true;
        }
    return false;
}
}  // namespace physics
