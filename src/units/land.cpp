#include "land.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace units {
namespace {
const double kSide = map::tileSize(map::kThings);
constexpr float kTrunk = 0.35f;                                 // radius
}  // namespace

int64_t Land::key(double x, double y) { return int64_t(std::floor((x - map::kX0) / kSide)) << 32 | int64_t(std::floor((y - map::kY0) / kSide)); }
const Land::Tile* Land::tile(double x, double y) const {
    auto it = tiles_.find(key(x, y));
    return it == tiles_.end() ? nullptr : it->second.get();
}

std::shared_ptr<Land::Tile> Land::read(map::World& world, int64_t tx, int64_t ty) {
    auto t = std::make_unique<map::Tile>();
    world.load(map::kThings, uint32_t(tx), uint32_t(ty), *t);
    auto out = std::make_shared<Tile>();
    const float side = float(kSide);
    out->cover.resize(size_t(map::kCells) * map::kCells);
    for (int y = 0; y < map::kCells; ++y) for (int x = 0; x < map::kCells; ++x)
        out->cover[size_t(y) * map::kCells + size_t(x)] = t->cover[(size_t(y + 1) * map::kCoverN + size_t(x) + 1) * 2] & 15;
    std::vector<std::vector<std::pair<float, float>>> trees(size_t(kGrid) * kGrid);
    std::vector<std::vector<House>> houses(size_t(kBlocks) * kBlocks);
    for (const map::Thing& h : t->things) {
        const float x = float(h.x) / 65535 * side, y = float(h.y) / 65535 * side;
        auto cell = [&](int n) { return size_t(std::min(n - 1, int(y / side * float(n)))) * size_t(n) + size_t(std::min(n - 1, int(x / side * float(n)))); };
        const map::Footprint f = map::footprint(map::kindOf(h));
        if (f.x <= 0) { trees[cell(kGrid)].push_back({x, y}); continue; }
        const float s = float(h.scale) / 128, a = float(h.turn) * (6.28318f / 256);                   // as in shaders/things.vert
        houses[cell(kBlocks)].push_back({x, y, f.x * 0.5f * s + 0.4f, f.y * 0.5f * s + 0.4f, std::cos(a), std::sin(a)});
    }
    for (auto& c : trees) out->first.push_back(uint32_t(out->trees.size())), out->trees.insert(out->trees.end(), c.begin(), c.end());
    for (auto& c : houses) out->block.push_back(uint32_t(out->houses.size())), out->houses.insert(out->houses.end(), c.begin(), c.end());
    out->first.push_back(uint32_t(out->trees.size())), out->block.push_back(uint32_t(out->houses.size()));
    return out;
}

void Land::load(map::World& world, double x, double y) {
    const int64_t k = key(x, y);
    if (!tiles_.count(k)) asked_[k] = true, tiles_[k] = read(world, k >> 32, k & 0xffffffff);
}
void Land::want(map::World& world, double x, double y) {
    if (busy_.valid()) {
        if (busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        tiles_[coming_] = busy_.get();
    }
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        const double wx = x + i * 400, wy = y + j * 400;                // whatever a company spreads over
        if (wx < map::kX0 || wy < map::kY0 || wx >= map::kX0 + map::kRoot || wy >= map::kY0 + map::kRoot) continue;
        const int64_t k = key(wx, wy);
        if (!asked_.try_emplace(k, true).second) continue;
        coming_ = k;
        busy_ = std::async(std::launch::async, [&world, k] { return read(world, k >> 32, k & 0xffffffff); });
        return;
    }
}

int Land::cover(float x, float y) const {
    const double wx = ox + x, wy = oy + y;
    const Tile* t = tile(wx, wy);
    if (!t) return map::Grass;
    const double u = (wx - map::kX0) / kSide, v = (wy - map::kY0) / kSide;
    const int i = std::min(map::kCells - 1, int((u - std::floor(u)) * map::kCells)), j = std::min(map::kCells - 1, int((v - std::floor(v)) * map::kCells));
    return t->cover[size_t(j) * map::kCells + size_t(i)];
}

float Land::clearance(float x, float y, float cap) const {
    const double wx = ox + x - map::kX0, wy = oy + y - map::kY0;
    float best = cap;
    // Cells are counted over the whole map, so that a tile's edge is nothing special.
    auto cells = [&](int n, float reach, auto&& f) {
        const double cell = kSide / n;
        const auto x0 = int64_t(std::floor((wx - reach) / cell)), x1 = int64_t(std::floor((wx + reach) / cell)), y0 = int64_t(std::floor((wy - reach) / cell)), y1 = int64_t(std::floor((wy + reach) / cell));
        const Tile* t = nullptr;
        int64_t held = -1;
        for (int64_t j = y0; j <= y1; ++j) for (int64_t i = x0; i <= x1; ++i) {
            const int64_t tx = i >= 0 ? i / n : -1, ty = j >= 0 ? j / n : -1, k = tx << 32 | ty;
            if (tx < 0 || ty < 0) continue;
            if (k != held) { auto it = tiles_.find(k); held = k, t = it == tiles_.end() ? nullptr : it->second.get(); }
            if (t) f(*t, size_t(j % n) * size_t(n) + size_t(i % n), float(wx - double(tx) * kSide), float(wy - double(ty) * kSide));
        }
    };
    cells(kGrid, cap + kTrunk, [&](const Tile& t, size_t c, float u, float v) {
        for (uint32_t k = t.first[c]; k < t.first[c + 1]; ++k) best = std::min(best, std::hypot(u - t.trees[k].first, v - t.trees[k].second) - kTrunk);
    });
    cells(kBlocks, cap + 11, [&](const Tile& t, size_t c, float u, float v) {
        for (uint32_t k = t.block[c]; k < t.block[c + 1]; ++k) {
            const House& h = t.houses[k];
            const float dx = u - h.x, dy = v - h.y, a = std::fabs(dx * h.c + dy * h.s) - h.l, b = std::fabs(dy * h.c - dx * h.s) - h.w;
            best = std::min(best, std::hypot(std::max(a, 0.0f), std::max(b, 0.0f)) + std::min(std::max(a, b), 0.0f));
        }
    });
    return best;
}

void Land::settle(float& x, float& y, float room, bool wade) const {
    if (!has(x, y)) return;
    auto good = [&](float u, float v) { return (wade || !water(u, v)) && clearance(u, v, room) >= room; };
    if (good(x, y)) return;
    const bool wet = !wade && water(x, y);
    float bx = x, by = y, most = -99;
    for (int k = 1; k <= (wet ? 60 : 24); ++k) {
        const float r = wet ? float(k) * 2.5f : float(k) * std::max(0.35f, room * 0.3f);
        const int n = std::min(28, 8 + k * 2);
        for (int q = 0; q < n; ++q) {
            const float a = 6.28318f * (float(q) + 0.5f * float(k % 2)) / float(n), u = x + std::cos(a) * r, v = y + std::sin(a) * r;
            if (good(u, v)) { x = u, y = v; return; }
            if (wade || !water(u, v)) if (float c = clearance(u, v, room) - 0.05f * r; c > most) most = c, bx = u, by = v;
        }
    }
    x = bx, y = by;                                             // no such place near by: the best there is
}

bool Land::edge(float& x, float& y, float dir) const {
    if (!has(x, y)) return false;
    const float c = std::cos(dir), s = std::sin(dir);
    auto trees = [&](float a) { return wood(x + c * a, y + s * a); };
    float best = 99;
    for (float a = -42; a <= 42; a += 3)                        // trees, then 20 m without
        if (std::fabs(a) < std::fabs(best) && trees(a) && trees(a - 4) && !trees(a + 3) && !trees(a + 9) && !trees(a + 15) && !trees(a + 20)) best = a;
    if (best > 90) return false;
    x += c * (best - 1.5f), y += s * (best - 1.5f);
    return true;
}

bool Land::route(float x0, float y0, float x1, float y1, float room, std::vector<float>& out) const {
    const float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
    if (len < 1 || !has(x0, y0)) return false;
    const float step = std::max(1.0f, room * 0.9f), nx = -dy / len, ny = dx / len;
    const int n = std::clamp(int(len / step), 2, 400);
    bool clear = true, house = false;
    for (int i = 1; i < n && !(house && !clear); ++i) {
        const float u = float(i) / float(n), c = clearance(x0 + dx * u, y0 + dy * u, room);
        clear &= c >= room, house |= c < -0.2f;                 // only a house has an inside worth the name
    }
    if (clear) return false;
    // The cheapest line of offsets: off the straight way as little as can be, bending gently, never through anything.
    const float apart = std::max(0.4f, room * 0.45f);
    const int half = std::min(24, int((house ? 15.0f : room * 3.5f) / apart)), m = 2 * half + 1;
    static thread_local std::vector<float> cost, next;
    static thread_local std::vector<int8_t> from;
    cost.assign(size_t(m), 1e9f), cost[size_t(half)] = 0, from.assign(size_t(m) * size_t(n + 1), 0);
    for (int i = 1; i <= n; ++i) {
        next.assign(size_t(m), 1e9f);
        const float u = float(i) / float(n);
        for (int k = 0; k < m; ++k) {
            if (i == n && k != half) continue;
            const float off = float(k - half) * apart, c = i == n ? room : clearance(x0 + dx * u + nx * off, y0 + dy * u + ny * off, room);
            const float here = std::fabs(off) * 0.04f + std::max(0.0f, room - c) * 9;
            for (int d = -2; d <= 2; ++d) {
                const int q = k + d;
                if (q < 0 || q >= m) continue;
                const float v = cost[size_t(q)] + here + float(d * d) * 0.12f;
                if (v < next[size_t(k)]) next[size_t(k)] = v, from[size_t(i) * size_t(m) + size_t(k)] = int8_t(d);
            }
        }
        cost.swap(next);
    }
    out.resize(size_t(n) + 1);
    for (int i = n, k = half; i >= 0; --i) out[size_t(i)] = float(k - half) * apart, k = i ? k + from[size_t(i) * size_t(m) + size_t(k)] : k;
    out[0] = 0;
    return true;
}
}  // namespace units
