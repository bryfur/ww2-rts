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
        out->cover[size_t(y) * map::kCells + size_t(x)] = uint8_t(map::plain(t->cover[(size_t(y + 1) * map::kCoverN + size_t(x) + 1) * 2] & 15));
    std::vector<std::vector<std::pair<float, float>>> trees(size_t(kGrid) * kGrid);
    std::vector<std::vector<House>> houses(size_t(kBlocks) * kBlocks);
    for (const map::Thing& h : t->things) {
        const float x = float(h.x) / 65535 * side, y = float(h.y) / 65535 * side;
        auto cell = [&](int n) { return size_t(std::min(n - 1, int(y / side * float(n)))) * size_t(n) + size_t(std::min(n - 1, int(x / side * float(n)))); };
        map::Footprint f = map::footprint(map::kindOf(h));
        if (map::kindOf(h) == map::Monument && h.variant < world.landmarks.size()) f = {world.landmarks[h.variant].length, world.landmarks[h.variant].depth};
        if (const map::ThingKind k = map::kindOf(h); f.x <= 0) {       // what has a trunk to stand behind; not fern, reeds, stooks that are carted off
            if (map::kindInfo(k).plant && k != map::Fern && k != map::Reed) trees[cell(kGrid)].push_back({x, y});
            continue;
        }
        const float s = float(h.scale) / 128, a = float(h.turn) * (6.28318f / 256);                   // as in shaders/things.vert
        houses[cell(kBlocks)].push_back({x, y, f.x * 0.5f * s + 0.4f, f.y * 0.5f * s + 0.4f, std::cos(a), std::sin(a), map::kindOf(h) == map::Wall});
    }
    for (auto& c : trees) out->first.push_back(uint32_t(out->trees.size())), out->trees.insert(out->trees.end(), c.begin(), c.end());
    for (auto& c : houses) out->block.push_back(uint32_t(out->houses.size())), out->houses.insert(out->houses.end(), c.begin(), c.end());
    out->first.push_back(uint32_t(out->trees.size())), out->block.push_back(uint32_t(out->houses.size()));

    // The chart: whatever stands there writes itself into the metres around it.
    const int n = int(side) + 1 + 2 * kRim;
    out->space.assign(size_t(n) * size_t(n), int8_t(kFar * 16));
    auto stamp = [&](float x, float y, float reach, auto&& gap) {
        const int x0 = std::max(0, int(std::ceil(x - reach)) + kRim), x1 = std::min(n - 1, int(std::floor(x + reach)) + kRim), y0 = std::max(0, int(std::ceil(y - reach)) + kRim), y1 = std::min(n - 1, int(std::floor(y + reach)) + kRim);
        for (int j = y0; j <= y1; ++j) for (int i = x0; i <= x1; ++i) {
            int8_t& v = out->space[size_t(j) * size_t(n) + size_t(i)];
            v = std::min(v, int8_t(std::clamp(gap(float(i - kRim) - x, float(j - kRim) - y), -7.9f, kFar) * 16));
        }
    };
    for (const auto& [x, y] : out->trees) stamp(x, y, kFar + kTrunk, [](float dx, float dy) { return std::sqrt(dx * dx + dy * dy) - kTrunk; });
    for (const House& h : out->houses) stamp(h.x, h.y, kFar + h.l + h.w, [&](float dx, float dy) {
        const float a = std::fabs(dx * h.c + dy * h.s) - h.l, b = std::fabs(dy * h.c - dx * h.s) - h.w, p = std::max(a, 0.0f), q = std::max(b, 0.0f);
        return std::sqrt(p * p + q * q) + std::min(std::max(a, b), 0.0f);
    });
    return out;
}

float Land::space(float x, float y, float cap) const {
    const double wx = ox + x - map::kX0, wy = oy + y - map::kY0;
    const auto tx = int64_t(std::floor(wx / kSide)), ty = int64_t(std::floor(wy / kSide));
    const int n = int(kSide) + 1 + 2 * kRim;
    float best = std::min(cap, kFar);
    auto ask = [&](int64_t i, int64_t j) {
        if (i < 0 || j < 0) return;
        if (const int64_t k = i << 32 | j; k != near_) { const auto it = tiles_.find(k); near_ = k, nearest_ = it == tiles_.end() ? nullptr : it->second.get(); }
        if (!nearest_) return;
        const float u = float(wx - double(i) * kSide) + kRim, v = float(wy - double(j) * kSide) + kRim;
        if (u < 0 || v < 0 || u >= float(n - 1) || v >= float(n - 1)) return;
        const int a = int(u), b = int(v);
        const int8_t* p = &nearest_->space[size_t(b) * size_t(n) + size_t(a)];
        const float s = u - float(a), t = v - float(b), low = float(p[0]) + (float(p[1]) - float(p[0])) * s, high = float(p[n]) + (float(p[n + 1]) - float(p[n])) * s;
        best = std::min(best, (low + (high - low) * t) / 16);
    };
    // What stands beyond a tile's edge is in the neighbour's chart.
    const float u = float(wx - double(tx) * kSide), v = float(wy - double(ty) * kSide), side = float(kSide);
    const int left = u < kRim ? -1 : 0, right = u > side - kRim ? 1 : 0, down = v < kRim ? -1 : 0, up = v > side - kRim ? 1 : 0;
    for (int j = down; j <= up; ++j) for (int i = left; i <= right; ++i) if (i || j) ask(tx + i, ty + j);
    ask(tx, ty);
    return best;
}

void Land::taken(const std::shared_ptr<Tile>& t) {
    near_ = -1;
    for (const House& h : t->houses) widest_ = std::max(widest_, std::sqrt(h.l * h.l + h.w * h.w));
}
void Land::load(map::World& world, double x, double y) {
    const int64_t k = key(x, y);
    if (!tiles_.count(k)) asked_[k] = true, taken(tiles_[k] = read(world, k >> 32, k & 0xffffffff));
}
void Land::want(map::World& world, double x, double y) {
    if (busy_.valid()) {
        if (busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        taken(tiles_[coming_] = busy_.get());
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
    // Cells are counted over the whole map, so that a tile's edge is nothing special. Asked some ten thousand times for a company in a wood.
    auto cells = [&](int n, float reach, auto&& f) {
        const double per = n / kSide;
        const auto x0 = int64_t(std::floor((wx - reach) * per)), x1 = int64_t(std::floor((wx + reach) * per)), y0 = int64_t(std::floor((wy - reach) * per)), y1 = int64_t(std::floor((wy + reach) * per));
        for (int64_t j = std::max<int64_t>(y0, 0); j <= y1; ++j) for (int64_t i = std::max<int64_t>(x0, 0); i <= x1; ++i) {
            const int64_t tx = i / n, ty = j / n, k = tx << 32 | ty;
            if (k != near_) { const auto it = tiles_.find(k); near_ = k, nearest_ = it == tiles_.end() ? nullptr : it->second.get(); }
            if (nearest_) f(*nearest_, size_t(j - ty * n) * size_t(n) + size_t(i - tx * n), float(wx - double(tx) * kSide), float(wy - double(ty) * kSide));
        }
    };
    float least = (cap + kTrunk) * (cap + kTrunk);
    cells(kGrid, cap + kTrunk, [&](const Tile& t, size_t c, float u, float v) {
        for (uint32_t k = t.first[c]; k < t.first[c + 1]; ++k) { const float dx = u - t.trees[k].first, dy = v - t.trees[k].second; least = std::min(least, dx * dx + dy * dy); }
    });
    best = std::min(best, std::sqrt(least) - kTrunk);
    cells(kBlocks, cap + widest_, [&](const Tile& t, size_t c, float u, float v) {
        for (uint32_t k = t.block[c]; k < t.block[c + 1]; ++k) {
            const House& h = t.houses[k];
            const float dx = u - h.x, dy = v - h.y, a = std::fabs(dx * h.c + dy * h.s) - h.l, b = std::fabs(dy * h.c - dx * h.s) - h.w, p = std::max(a, 0.0f), q = std::max(b, 0.0f);
            best = std::min(best, std::sqrt(p * p + q * q) + std::min(std::max(a, b), 0.0f));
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

Land::Shelter Land::shelter(float& x, float& y, float dir, float reach, std::vector<std::pair<float, float>>& taken) const {
    const double wx = ox + x, wy = oy + y;
    const Tile* t = tile(wx, wy);
    if (!t) return None;
    const float c = std::cos(dir), s = std::sin(dir), u = float(std::fmod(wx - map::kX0, kSide)), v = float(std::fmod(wy - map::kY0, kSide)), cell = float(kSide) / kBlocks;
    float best = reach, bx = 0, by = 0;
    Shelter what = None;
    const int i0 = std::max(0, int((u - reach - 14) / cell)), i1 = std::min(kBlocks - 1, int((u + reach + 14) / cell)), j0 = std::max(0, int((v - reach - 14) / cell)), j1 = std::min(kBlocks - 1, int((v + reach + 14) / cell));
    for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) for (uint32_t k = t->block[size_t(j * kBlocks + i)]; k < t->block[size_t(j * kBlocks + i) + 1]; ++k) {
        const House& h = t->houses[k];
        if (std::hypot(h.x - u, h.y - v) > reach + h.l + h.w) continue;
        auto offer = [&](float px, float py, Shelter kind) {
            const float d = std::hypot(px - u, py - v);
            if (d >= best) return;
            const float gx = x + px - u, gy = y + py - v;
            for (auto& q : taken) if (std::hypot(q.first - gx, q.second - gy) < 1.0f) return;
            if (water(gx, gy) || clearance(gx, gy, 0.5f) < 0.45f) return;
            best = d, bx = gx, by = gy, what = kind;
        };
        if (h.low) {
            for (int q = -1; q <= 1; ++q) { const float a = float(q) * h.l * 0.6f; offer(h.x + h.c * a - c * 1.3f, h.y + h.s * a - s * 1.3f, Wall); }
            continue;
        }
        // The two corners that stick out furthest to either side of the enemy's view; three men behind each.
        for (float side : {-1.0f, 1.0f}) {
            float most = -1e9f, kx = 0, ky = 0;
            for (float a : {-h.l, h.l}) for (float b : {-h.w, h.w}) {
                const float px = h.c * a - h.s * b, py = h.s * a + h.c * b, across = (-s * px + c * py) * side + (c * px + s * py) * 0.05f;
                if (across > most) most = across, kx = px, ky = py;
            }
            for (int q = 0; q < 3; ++q) offer(h.x + kx - s * side * 0.55f - c * (0.5f + 1.2f * float(q)), h.y + ky + c * side * 0.55f - s * (0.5f + 1.2f * float(q)), Corner);
        }
    }
    if (what) x = bx, y = by, taken.push_back({x, y});
    return what;
}

std::vector<Land::Yard> Land::yards(float x, float y, float reach, size_t most) const {
    std::vector<std::pair<float, Yard>> found;
    for (int tj = -1; tj <= 1; ++tj) for (int ti = -1; ti <= 1; ++ti) {
        const double wx = ox + x + ti * double(reach), wy = oy + y + tj * double(reach);
        const double cx = map::kX0 + std::floor((wx - map::kX0) / kSide) * kSide, cy = map::kY0 + std::floor((wy - map::kY0) / kSide) * kSide;
        // each tile once: only from the corner of the square that is in it first
        bool again = false;
        for (int q = 0; q < (tj + 1) * 3 + ti + 1; ++q) again |= key(ox + x + (q % 3 - 1) * double(reach), oy + y + (q / 3 - 1) * double(reach)) == key(wx, wy);
        const Tile* t = again ? nullptr : tile(wx, wy);
        if (t) for (const House& h : t->houses) {
            if (h.low) continue;
            const float hx = float(cx + double(h.x) - ox), hy = float(cy + double(h.y) - oy), d = std::hypot(hx - x, hy - y);
            if (d > reach) continue;
            const float side = (int(hx) + int(hy)) % 2 ? 1.0f : -1.0f, off = h.w + 4.2f;      // to one side of its long wall
            found.push_back({d, {hx - h.s * off * side, hy + h.c * off * side, std::atan2(h.s, h.c)}});
        }
    }
    std::sort(found.begin(), found.end(), [](auto& a, auto& b) { return a.first < b.first; });
    std::vector<Yard> out;
    for (auto& [d, q] : found) {
        if (out.size() >= most) break;
        if (!water(q.x, q.y) && clearance(q.x, q.y, 2.0f) >= 1.6f && std::none_of(out.begin(), out.end(), [&](const Yard& o) { return std::hypot(o.x - q.x, o.y - q.y) < 7; })) out.push_back(q);
    }
    return out;
}

bool Land::route(float x0, float y0, float x1, float y1, float room, std::vector<float>& out) const {
    const float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
    if (len < 1 || !has(x0, y0)) return false;
    const bool wide = room > 1;                                 // men slip through where the chart is too coarse
    auto gap = [&](float x, float y) { return wide ? space(x, y, room) : clearance(x, y, room); };
    const float step = std::max(1.0f, room * 0.9f), nx = -dy / len, ny = dx / len;
    const int n = std::clamp(int(len / step), 2, 400);
    bool clear = true, house = false;
    for (int i = 1; i < n && !(house && !clear); ++i) {
        const float u = float(i) / float(n), c = gap(x0 + dx * u, y0 + dy * u);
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
            const float off = float(k - half) * apart, c = i == n ? room : gap(x0 + dx * u + nx * off, y0 + dy * u + ny * off);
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
