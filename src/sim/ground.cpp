#include "sim.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <utility>

namespace sim {
namespace { constexpr int kDx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, kDy[8] = {0, 0, 1, -1, 1, -1, 1, -1}; }

Cover Ground::coverAt(int32_t x, int32_t y) const {
    int i = x / cell, j = y / cell;
    return x < 0 || y < 0 || !inside(i, j) ? Open : Cover(cover[at(i, j)]);
}

// Can a man at a see a man at b? Hills block, and so do more than two cells of wood or houses on the way
// (not counting the edge either stands in).
bool Ground::line(int32_t ax, int32_t ay, int32_t bx, int32_t by) const {
    int x0 = ax / cell, y0 = ay / cell, x1 = bx / cell, y1 = by / cell;
    if (!inside(x0, y0) || !inside(x1, y1)) return false;
    int n = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
    if (n <= 2) return true;
    float ha = float(height[at(x0, y0)]) + 22, hb = float(height[at(x1, y1)]) + 18;
    int thick = 0;
    for (int i = 1; i < n; ++i) {
        float k = float(i) / float(n);
        int x = x0 + int(std::lround(float(x1 - x0) * k)), y = y0 + int(std::lround(float(y1 - y0) * k));
        size_t c = at(x, y);
        float ray = ha + (hb - ha) * k, g = height[c];
        if (g > ray) return false;
        if (i <= 2 || i >= n - 2) continue;
        uint8_t v = cover[c];
        if ((v == Wood && g + 130 > ray) || (v == Buildings && g + 55 > ray)) if (++thick > 2) return false;
        if (edge[c] == Bank && g + 20 > ray) return false;
    }
    return true;
}

float Ground::sight(int32_t ax, int32_t ay, int32_t bx, int32_t by) const {
    float dx = float(bx - ax), dy = float(by - ay), d = std::sqrt(dx * dx + dy * dy) + 1;
    auto px = int32_t(-dy / d * 110), py = int32_t(dx / d * 110);
    int n = 0;
    for (int k = -1; k <= 1; ++k) n += line(ax, ay, bx + px * k, by + py * k) || (k && line(ax + px * k, ay + py * k, bx, by));
    return float(n) / 3;
}

int Ground::squareCost(int x, int y, bool vehicle, bool shut) const {
    int c = 10, water = 0;
    bool bank = false, crossing = false;
    for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) {
        size_t a = at(x * S + i, y * S + j);
        water += cover[a] == Water;
        if (cover[a] == Wood) c += vehicle ? 7 : 2;
        if (cover[a] == Buildings) c += 1;
        bank |= edge[a] == Bank, crossing |= edge[a] == Crossing && !shut, bank |= edge[a] == Crossing && shut && cover[a] != Water;
    }
    if (crossing) return c;
    if (water * 2 > S * S) return 255;                          // too wide to wade
    if (bank) return vehicle ? 255 : c + 15;
    return c + water * (vehicle ? 60 : 30);
}

void Ground::regions(const Shared<uint8_t>& cost, Regions& out, bool vehicle) const {
    const int W = w / S, H = h / S;
    std::vector<int32_t> r(cost.size(), 0), todo;
    int32_t n = 0;
    for (int s = 0; s < W * H; ++s) {
        if (r[size_t(s)] || cost[size_t(s)] == 255) continue;
        r[size_t(s)] = ++n, todo = {s};
        while (!todo.empty()) {
            int a = todo.back(), x = a % W, y = a / W;
            todo.pop_back();
            for (int k = 0; k < 8; ++k) {
                int u = x + kDx[k], v = y + kDy[k];
                if (u < 0 || v < 0 || u >= W || v >= H) continue;
                size_t m = size_t(v * W + u);
                if (r[m] || cost[m] == 255) continue;
                if (k > 3 && vehicle && (cost[size_t(y * W + u)] == 255 || cost[size_t(v * W + x)] == 255)) continue;
                r[m] = n, todo.push_back(int(m));
            }
        }
    }
    out.assign(r, n);
}

void Ground::prepare() {
    const int W = w / S, H = h / S;
    const size_t n = size_t(W) * size_t(H);
    static std::atomic<uint32_t> stamps{0};
    stamp_ = ++stamps;
    auto &walk = cost_[size_t(Mover::Men)], &light = cost_[size_t(Mover::Light)], &heavy = cost_[size_t(Mover::Heavy)];
    walk.assign(n, 0), light.assign(n, 0), heavy = {}, gap_.assign(n, 0);
    if (!n) return;
    uint8_t *a = &walk[0], *b = &light[0], *g = &gap_[0];
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) a[y * W + x] = uint8_t(squareCost(x, y, false)), b[y * W + x] = uint8_t(squareCost(x, y, true));
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
        if (std::as_const(edge)[at(x, y)] == Crossing)
            for (int j = std::max(0, y / S - 1); j <= std::min(H - 1, y / S + 1); ++j) for (int i = std::max(0, x / S - 1); i <= std::min(W - 1, x / S + 1); ++i) g[j * W + i] = 1;
    // Crossings: cells of one lie within a few of each other.
    ways_.clear();
    std::vector<int> count;
    struct Part { int square; size_t way; };
    std::vector<Part> parts;
    for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
        if (std::as_const(edge)[at(x, y)] != Crossing) continue;
        const int32_t px = x * cell + cell / 2, py = y * cell + cell / 2;
        size_t k = 0;
        while (k < ways_.size() && std::abs(ways_[k].first / count[k] - px) + std::abs(ways_[k].second / count[k] - py) > 10 * cell) ++k;
        if (k == ways_.size()) ways_.push_back({0, 0}), count.push_back(0);
        ways_[k].first += px, ways_[k].second += py, ++count[k];
        if (x / S < W && y / S < H) parts.push_back({y / S * W + x / S, k});
    }
    for (size_t k = 0; k < ways_.size(); ++k) ways_[k].first /= count[k], ways_[k].second /= count[k];
    // What each of them carries: as the nearest point that was given for it says.
    carry_.assign(ways_.size(), Carry::All);
    Carry least = Carry::All;
    for (size_t k = 0; k < ways_.size(); ++k) {
        int32_t best = 10 * cell;
        for (const Load& l : loads) if (const int32_t d = std::abs(l.x - ways_[k].first) + std::abs(l.y - ways_[k].second); d < best) best = d, carry_[k] = l.carry;
        least = std::min(least, carry_[k]);
    }
    // A square is open if one of its crossings is.
    std::vector<uint8_t> open;
    auto shut = [&](Shared<uint8_t>& cost, Mover who) {
        if (carries(least, who)) return;
        open.assign(n, 0);
        for (const Part& p : parts) if (carries(carry_[p.way], who)) open[size_t(p.square)] = 1;
        for (const Part& p : parts) if (!open[size_t(p.square)]) cost[size_t(p.square)] = uint8_t(squareCost(p.square % W, p.square / W, who != Mover::Men, true));
    };
    heavy = light;
    shut(walk, Mover::Men), shut(light, Mover::Light), shut(heavy, Mover::Heavy);
    auto &walks = region_[size_t(Mover::Men)], &lights = region_[size_t(Mover::Light)], &heavies = region_[size_t(Mover::Heavy)];
    regions(walk, walks, false), regions(light, lights, true);
    if (carries(least, Mover::Heavy)) heavies = lights; else regions(heavy, heavies, true);
    // The same with every crossing shut.
    Shared<uint8_t> foot = walk, wheels = light;
    for (const Part& p : parts) foot[size_t(p.square)] = wheels[size_t(p.square)] = 255;
    regions(foot, side_[size_t(Mover::Men)], false), regions(wheels, side_[size_t(Mover::Light)], true), side_[size_t(Mover::Heavy)] = side_[size_t(Mover::Light)];
}

bool Ground::gap(int32_t x, int32_t y) const {
    const int W = w / S, H = h / S, size = cell * S;
    return W && H && gap_[size_t(std::clamp(y / size, 0, H - 1) * W + std::clamp(x / size, 0, W - 1))];
}

// Vehicles cannot cross a railway bank except at a crossing, nobody a wide water except at a bridge or ford.
bool Ground::path(int32_t x0, int32_t y0, int32_t x1, int32_t y1, Mover who, std::vector<int32_t>& out) const {
    out.clear();
    const int W = w / S, H = h / S, size = cell * S;
    const Shared<uint8_t>& cost = cost_[size_t(who)];
    const Regions& region = region_[size_t(who)];
    if (cost.empty()) return false;
    int sx = std::clamp(int(x0 / size), 0, W - 1), sy = std::clamp(int(y0 / size), 0, H - 1);
    int gx = std::clamp(int(x1 / size), 0, W - 1), gy = std::clamp(int(y1 / size), 0, H - 1);
    // The nearest square to (x, y) that is part of a region, or of any region if r is 0.
    auto nearest = [&](int& x, int& y, int32_t r) {
        const int cx = x, cy = y;
        int64_t best = INT64_MAX;
        for (int d = 0; d < std::max(W, H) && int64_t(d) * d < best; ++d)
            for (int j = std::max(0, cy - d); j <= std::min(H - 1, cy + d); ++j) {
                const int step = std::abs(j - cy) == d ? 1 : std::max(1, 2 * d);
                for (int i = cx - d; i <= cx + d; i += step) {
                    if (i < 0 || i >= W) continue;
                    const int32_t q = region[size_t(j * W + i)];
                    const int64_t l = int64_t(i - cx) * (i - cx) + int64_t(j - cy) * (j - cy);
                    if (q && (!r || q == r) && l < best) best = l, x = i, y = j;
                }
            }
        return best != INT64_MAX;
    };
    if (!region[size_t(sy * W + sx)] && !nearest(sx, sy, 0)) return false;
    bool whole = true;
    if (region[size_t(gy * W + gx)] != region[size_t(sy * W + sx)]) {
        nearest(gx, gy, region[size_t(sy * W + sx)]);
        x1 = gx * size + size / 2, y1 = gy * size + size / 2, whole = false;
    }
    if (sx == gx && sy == gy) { out = {x1, y1}; return whole; }

    // Ways are remembered by square, by this thread: battalions, and staffs playing one attack many times, ask again and again.
    struct Known { uint32_t ground = 0; int32_t from = -1, to = -1; Mover who = Mover::Men; bool found = false; std::vector<int32_t> way; };
    static thread_local std::vector<Known> table(1 << 12);
    const int start = sy * W + sx, goal = gy * W + gx;
    uint64_t key = (uint64_t(uint32_t(start)) << 32 | uint32_t(goal)) * 0x9e3779b97f4a7c15ull + uint64_t(who);
    Known& k = table[(key ^ key >> 29) * 0xbf58476d1ce4e5b9ull >> 52];
    if (k.ground != stamp_ || k.from != start || k.to != goal || k.who != who) {
        k.ground = stamp_, k.from = start, k.to = goal, k.who = who, k.way.clear();
        k.found = search(start, goal, who, k.way);
    }
    if (!k.found) return false;
    out.reserve(k.way.size() + 2), out = {x1, y1}, out.insert(out.end(), k.way.begin(), k.way.end());
    return whole;
}

// The squares between two, the last first.
bool Ground::search(int start, int goal, Mover who, std::vector<int32_t>& out) const {
    const int W = w / S, H = h / S, size = cell * S, gx = goal % W, gy = goal / W, sx = start % W, sy = start / W;
    const bool vehicle = who != Mover::Men;
    const Shared<uint8_t>& cost = cost_[size_t(who)];
    // The search keeps its arrays between calls; a square belongs to this search if it carries its number. Eight bytes each, for every
    // thread keeps as many as its largest ground has squares: the number, the direction in which it was entered, and whether it is settled.
    struct Node { uint32_t search : 28, step : 3, done : 1; int32_t best; };
    static_assert(sizeof(Node) == 8);
    static thread_local std::vector<Node> nodes;
    static thread_local std::vector<std::pair<int32_t, int32_t>> open;
    static thread_local uint32_t search = 0;
    if (nodes.size() < size_t(W) * size_t(H)) nodes.assign(size_t(W) * size_t(H), {0, 0, 0, 0}), search = 0;
    if (++search >> 28) { for (Node& n : nodes) n.search = 0; search = 1; }
    open.clear();
    const auto later = std::greater<>();
    // A little more than the least it can cost: not always the very best way, but found sooner. If the goal lies across a
    // bank or river, the way leads over one of the crossings, and the guess knows it.
    auto far = [](int x, int y, int u, int v) { int a = std::abs(x - u), b = std::abs(y - v); return 12 * std::max(a, b) + 5 * std::min(a, b); };
    const Regions& side = side_[size_t(who)];
    const int32_t over = side[size_t(goal)];
    struct Way { int x, y, rest; };
    static thread_local std::vector<Way> ways;
    ways.clear();
    if (over && side[size_t(start)] && side[size_t(start)] != over)
        for (size_t k = 0; k < ways_.size(); ++k) if (carries(carry_[k], who)) { const auto [x, y] = ways_[k]; ways.push_back({x / size, y / size, far(x / size, y / size, gx, gy)}); }
    auto guess = [&](int x, int y) {
        const int32_t here = side[size_t(y * W + x)];
        if (ways.empty() || !here || here == over) return far(x, y, gx, gy);
        int best = INT32_MAX;
        for (const Way& w : ways) best = std::min(best, far(x, y, w.x, w.y) + w.rest);
        return best;
    };
    nodes[size_t(start)] = {search, 0, 0, 0}, open.push_back({guess(sx, sy), start});
    while (!open.empty()) {
        const int n = open.front().second;
        std::pop_heap(open.begin(), open.end(), later), open.pop_back();
        if (n == goal) break;
        const int x = n % W, y = n / W, g = nodes[size_t(n)].best;
        if (nodes[size_t(n)].done) continue;                    // a square is settled once
        nodes[size_t(n)].done = 1;
        for (int k = 0; k < 8; ++k) {
            const int u = x + kDx[k], v = y + kDy[k];
            if (u < 0 || v < 0 || u >= W || v >= H) continue;
            const int m = v * W + u;
            int c = cost[size_t(m)];
            if (c == 255) continue;
            if (k > 3) {                                        // no slipping through the corner of a bank
                if (vehicle && (cost[size_t(y * W + u)] == 255 || cost[size_t(v * W + x)] == 255)) continue;
                c = c * 14 / 10;
            }
            Node& q = nodes[size_t(m)];
            if (q.search != search || (!q.done && g + c < q.best)) q = {search, uint32_t(k), 0, g + c}, open.push_back({g + c + guess(u, v), m}), std::push_heap(open.begin(), open.end(), later);
        }
    }
    if (nodes[size_t(goal)].search != search) return false;
    auto from = [&](int n) { const uint32_t k = nodes[size_t(n)].step; return n - kDy[k] * W - kDx[k]; };
    for (int n = goal == start ? start : from(goal); n != start; n = from(n)) out.push_back((n % W) * size + size / 2), out.push_back((n / W) * size + size / 2);
    return true;
}

// Views are worked out from cell to cell and remembered, by this thread, for every battle on the same ground. A small
// table; a clash only costs the work again.
float Ground::view(int32_t ax, int32_t ay, int32_t bx, int32_t by) const {
    struct Seen { uint32_t ground = 0; int32_t a = 0, b = 0; float share = 0; };
    static thread_local std::vector<Seen> table(1 << 18);
    const int i = std::clamp(ax / cell, 0, w - 1), j = std::clamp(ay / cell, 0, h - 1), u = std::clamp(bx / cell, 0, w - 1), v = std::clamp(by / cell, 0, h - 1);
    const int32_t from = j * w + i, to = v * w + u;
    const uint64_t key = (uint64_t(uint32_t(from)) << 32 | uint32_t(to)) * 0x9e3779b97f4a7c15ull;
    Seen& s = table[(key ^ key >> 31) * 0xbf58476d1ce4e5b9ull >> 46];
    if (s.ground != stamp_ || s.a != from || s.b != to)
        s = {stamp_, from, to, sight(i * cell + cell / 2, j * cell + cell / 2, u * cell + cell / 2, v * cell + cell / 2)};
    return s.share;
}

}  // namespace sim
