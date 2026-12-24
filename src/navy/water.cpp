#include "water.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <queue>
#include <thread>
#include <zstd.h>

namespace navy {
namespace {
constexpr int kDx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, kDy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
constexpr int kParts = 8, kFine = Water::kSide * kParts;        // parts of 500 m
constexpr uint32_t kSurvey = 2;                                 // goes up when read() comes to say something else
struct Head { char magic[8]; uint32_t version, packed; uint64_t map; };
}  // namespace

double apart(Point a, Point b) { return std::hypot(double(a.x) - b.x, double(a.y) - b.y); }

int Water::at(Point p) const {
    const int x = int(std::floor((p.x - map::kX0) / kSquare)), y = int(std::floor((p.y - map::kY0) / kSquare));
    return x < 0 || y < 0 || x >= kSide || y >= kSide ? -1 : y * kSide + x;
}
Point Water::middle(int s) const {
    const int part = place_[size_t(s)] == kClear ? kParts / 2 * (kParts + 1) : place_[size_t(s)];
    const double off = place_[size_t(s)] == kClear ? 0 : 0.5;
    return {int32_t(map::kX0 + (s % kSide + (part % kParts + off) / kParts) * kSquare), int32_t(map::kY0 + (s / kSide + (part / kParts + off) / kParts) * kSquare)};
}

bool Water::read(map::World& world, const std::vector<std::string>& files) {
    const size_t n = size_t(kSide) * kSide;
    links_.assign(n, 0), place_.assign(n, 0), door_.assign(n, -1);
    for (const std::string& file : files) {
        std::ifstream f(file, std::ios::binary);
        const std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
        Head h;
        if (b.size() >= sizeof h) {
            std::memcpy(&h, b.data(), sizeof h);
            std::vector<uint8_t> all(n * 2);
            if (!std::memcmp(h.magic, "WW2SEA01", 8) && h.version == kSurvey && h.map == world.terrain() && h.packed == b.size() - sizeof h && ZSTD_decompress(all.data(), all.size(), b.data() + sizeof h, h.packed) == all.size()) {
                std::copy_n(all.begin(), n, links_.begin()), std::copy_n(all.begin() + long(n), n, place_.begin());
                return true;
            }
        }
    }
    // Open: a part of 500 m that is water to nineteen parts in twenty. Rivers stay out, and so do skerries.
    std::vector<uint8_t> open(size_t(kFine) * kFine, 1);
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::clamp(std::thread::hardware_concurrency(), 1u, 6u); ++t) pool.emplace_back([&] {
        auto tile = std::make_unique<map::Tile>();
        for (int i; (i = next++) < 64 * 64;) {
            const int tx = i % 64, ty = i / 64;
            world.bare(6, uint32_t(tx), uint32_t(ty), *tile);
            if (tile->sea) continue;
            for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) {
                const uint8_t* c = &tile->cover[(size_t(y + 1) * map::kCoverN + size_t(x + 1)) * 2];
                const int water = ((c[0] & 15) == map::Water ? 510 - c[1] : 0) + ((c[0] >> 4) == map::Water ? c[1] : 0);
                open[size_t(ty * 256 + y) * size_t(kFine) + size_t(tx * 256 + x)] = water >= 484;
            }
        }
    });
    for (auto& t : pool) t.join();
    auto wet = [&](int x, int y) { return x >= 0 && y >= 0 && x < kFine && y < kFine && open[size_t(y) * size_t(kFine) + size_t(x)]; };
    std::vector<uint8_t> any(n, 0);
    for (int s = 0; s < int(n); ++s) {
        const int x0 = s % kSide * kParts, y0 = s / kSide * kParts;
        int all = 0, best = 1 << 30, at = 0;
        for (int y = 0; y < kParts; ++y) for (int x = 0; x < kParts; ++x) if (wet(x0 + x, y0 + y)) {
            ++all;
            int d = std::abs(2 * x - kParts + 1) + std::abs(2 * y - kParts + 1);
            for (int k = 0; k < 8; ++k) d += wet(x0 + x + kDx[k], y0 + y + kDy[k]) ? 0 : 5;       // rather with room around it
            if (d < best) best = d, at = y * kParts + x;
        }
        any[size_t(s)] = all > 0, place_[size_t(s)] = all == kParts * kParts ? kClear : uint8_t(at);
    }
    auto part = [&](int s, int& x, int& y) { const int p = place_[size_t(s)] == kClear ? kParts / 2 * (kParts + 1) : place_[size_t(s)]; x = s % kSide * kParts + p % kParts, y = s / kSide * kParts + p / kParts; };
    for (int s = 0; s < int(n); ++s) if (any[size_t(s)]) for (int d = 0; d < 8; ++d) {
        const int nx = s % kSide + kDx[d], ny = s / kSide + kDy[d], o = ny * kSide + nx;
        if (nx < 0 || ny < 0 || nx >= kSide || ny >= kSide || !any[size_t(o)]) continue;
        int ax, ay, bx, by;
        part(s, ax, ay), part(o, bx, by);
        const int steps = std::max(1, 2 * std::max(std::abs(bx - ax), std::abs(by - ay)));
        bool ok = true;
        for (int k = 0; k <= steps && ok; ++k) ok = wet(int(std::lround(ax + double(bx - ax) * k / steps)), int(std::lround(ay + double(by - ay) * k / steps)));
        if (ok) links_[size_t(s)] |= uint8_t(1 << d);
    }
    // Both ways or not at all; and no ponds: whatever has fewer than 250 squares together is left out, lagoons behind their spits too.
    for (int s = 0; s < int(n); ++s) for (int d = 0; d < 8; ++d) if (links_[size_t(s)] >> d & 1) if (const int o = s + kDy[d] * kSide + kDx[d]; !(links_[size_t(o)] >> (d ^ 4) & 1)) links_[size_t(s)] &= uint8_t(~(1 << d));
    std::vector<uint8_t> seen(n, 0);
    for (int s = 0; s < int(n); ++s) if (links_[size_t(s)] && !seen[size_t(s)]) {
        std::vector<int> all{s};
        seen[size_t(s)] = 1;
        for (size_t k = 0; k < all.size(); ++k) for (int d = 0; d < 8; ++d) if (links_[size_t(all[k])] >> d & 1) if (const int o = all[k] + kDy[d] * kSide + kDx[d]; !seen[size_t(o)]) seen[size_t(o)] = 1, all.push_back(o);
        if (all.size() < 250) for (int o : all) links_[size_t(o)] = 0;
    }
    return true;
}

bool Water::store(const map::World& world, const std::string& path) const {
    std::vector<uint8_t> all = links_, z;
    all.insert(all.end(), place_.begin(), place_.end());
    z.resize(ZSTD_compressBound(all.size())), z.resize(ZSTD_compress(z.data(), z.size(), all.data(), all.size(), 19));
    const Head h{{'W', 'W', '2', 'S', 'E', 'A', '0', '1'}, kSurvey, uint32_t(z.size()), world.terrain()};
    std::ofstream f(path + ".new", std::ios::binary);
    f.write(reinterpret_cast<const char*>(&h), sizeof h), f.write(reinterpret_cast<const char*>(z.data()), long(z.size())), f.close();
    std::error_code e;
    if (f) std::filesystem::rename(path + ".new", path, e);         // over the older one, on every system
    return f && !e;
}

int Water::nearest(Point p, int reach) const {
    const int c = at(p);
    if (c < 0) return -1;
    int best = -1;
    double far = 1e18;
    for (int r = 0; r <= reach; ++r) {                          // one ring further than the first found, for the corners
        if (best >= 0 && double(r - 1) * kSquare > far) break;
        for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; x += std::abs(y) == r ? 1 : std::max(1, 2 * r)) {
            const int nx = c % kSide + x, ny = c / kSide + y;
            if (nx < 0 || ny < 0 || nx >= kSide || ny >= kSide) continue;
            const int o = ny * kSide + nx;
            if (!links_[size_t(o)]) continue;
            if (const double d = apart(middle(o), p); d < far) far = d, best = o;
        }
    }
    return best;
}

void Water::join(std::vector<Passage> all) {
    passages = std::move(all);
    std::fill(door_.begin(), door_.end(), int16_t(-1)), doors_.clear();
    for (size_t i = 0; i < passages.size(); ++i) {
        Passage& p = passages[i];
        if (p.way.size() < 2) continue;
        for (int e = 0; e < 2; ++e) {
            const int s = p.ends[e] = nearest(e ? p.way.back() : p.way.front());
            if (s < 0) continue;
            if (door_[size_t(s)] < 0) door_[size_t(s)] = int16_t(doors_.size()), doors_.emplace_back();
            doors_[size_t(door_[size_t(s)])].push_back({int(i), e});
        }
    }
    // Which waters hang together, so that nobody looks for a way from the Caspian to the Baltic.
    part_.assign(links_.size(), 0);
    int next = 1;
    std::vector<int> found;
    for (int s = 0; s < int(links_.size()) && next < 255; ++s) if (links_[size_t(s)] && !part_[size_t(s)]) {
        found.assign(1, s), part_[size_t(s)] = uint8_t(next);
        auto reach = [&](int o) { if (o >= 0 && !part_[size_t(o)]) part_[size_t(o)] = uint8_t(next), found.push_back(o); };
        for (size_t k = 0; k < found.size(); ++k) {
            const int q = found[k];
            for (int d = 0; d < 8; ++d) if (links_[size_t(q)] >> d & 1) reach(q + kDy[d] * kSide + kDx[d]);
            if (door_[size_t(q)] >= 0) for (auto& [p, e] : doors_[size_t(door_[size_t(q)])]) reach(passages[size_t(p)].ends[!e]);
        }
        ++next;
    }
    pool_.assign(links_.size(), 0);
    int pools = 0;
    for (int s = 0; s < int(links_.size()) && pools < 65535; ++s) if (links_[size_t(s)] && !pool_[size_t(s)]) {
        found.assign(1, s), pool_[size_t(s)] = uint16_t(++pools);
        for (size_t k = 0; k < found.size(); ++k) for (int d = 0; d < 8; ++d) if (links_[size_t(found[k])] >> d & 1) if (const int o = found[k] + kDy[d] * kSide + kDx[d]; !pool_[size_t(o)]) pool_[size_t(o)] = uint16_t(pools), found.push_back(o);
    }
}

bool Water::clear(Point a, Point b, const Ship& s) const {
    const double l = apart(a, b);
    const int steps = int(l / 1000) + 1;
    // Asked thousands of times for one way: whole numbers, and first of all only the places the line can come near to. All squares here are exact.
    struct Ring { int64_t x, y, r2; };
    thread_local std::vector<Ring> near;
    near.clear();
    auto off = [](Point p, Point q) { const int64_t x = int64_t(p.x) - q.x, y = int64_t(p.y) - q.y; return x * x + y * y; };
    auto may = [&](Point q, int64_t r) {
        const int64_t e = r + 1;                                // the steps are cut to whole metres
        return q.x >= std::min(a.x, b.x) - e && q.x <= std::max(a.x, b.x) + e && q.y >= std::min(a.y, b.y) - e && q.y <= std::max(a.y, b.y) + e;
    };
    for (auto& c : shoals) if (s.draught > c.draught && may(c.at, c.radius)) near.push_back({c.at.x, c.at.y, int64_t(c.radius) * c.radius});
    if (s.avoid) for (auto& [q, r] : *s.avoid) if (const int64_t r2 = int64_t(r) * r; may(q, r) && off(a, q) >= r2 && off(b, q) >= r2) near.push_back({q.x, q.y, r2});
    for (int k = 0; k <= steps; ++k) {
        const Point p{int32_t(a.x + (double(b.x) - a.x) * k / steps), int32_t(a.y + (double(b.y) - a.y) * k / steps)};
        if (!open(p)) return false;
        for (auto& c : near) { const int64_t x = p.x - c.x, y = p.y - c.y; if (x * x + y * y < c.r2) return false; }
    }
    return true;
}

std::vector<Point> Water::way(Point from, Point to, const Ship& s, std::vector<int>* used) const {
    if (used) used->clear();
    const int a = nearest(from), b = nearest(to);
    if (a < 0 || b < 0 || part_.empty() || part_[size_t(a)] != part_[size_t(b)]) return {};
    if (a == b || clear(from, to, s)) return {from, to};
    // Behind a strait that is shut, or too shallow for it, there is no way, and it must not cost a look at every square of all seas to know that: a squadron
    // that is cut off asks every hour, nine times, and in June 1940 a day of the war took half a minute.
    if (pool_[size_t(a)] != pool_[size_t(b)]) {
        std::vector<uint16_t> in{pool_[size_t(a)]};
        for (size_t k = 0; k < in.size() && std::find(in.begin(), in.end(), pool_[size_t(b)]) == in.end(); ++k) for (size_t p = 0; p < passages.size(); ++p) {
            const Passage& g = passages[p];
            if ((p < 64 && (s.shut >> p & 1)) || s.length > g.length || s.draught > g.draught || g.ends[0] < 0 || g.ends[1] < 0) continue;
            for (int e = 0; e < 2; ++e) if (pool_[size_t(g.ends[e])] == in[k]) if (const uint16_t o = pool_[size_t(g.ends[!e])]; std::find(in.begin(), in.end(), o) == in.end()) in.push_back(o);
        }
        if (std::find(in.begin(), in.end(), pool_[size_t(b)]) == in.end()) return {};
    }
    struct Mark { int32_t cost; int32_t from; int16_t by; uint32_t round; };      // by: 0..7 a direction, 8 + passage * 2 + end it was entered by
    thread_local std::vector<Mark> marks;
    thread_local uint32_t round = 0;
    if (marks.empty()) marks.assign(size_t(kSide) * kSide, {0, -1, 0, 0});
    ++round;
    thread_local std::vector<uint32_t> shy;                     // squares to keep away from, by round
    if (shy.empty()) shy.assign(size_t(kSide) * kSide, 0);
    if (s.avoid) for (auto& [c, r] : *s.avoid) if (const int o = at(c); o >= 0) {
        const int far = (r + 2000) / kSquare + 1;
        for (int y = std::max(0, o / kSide - far); y <= std::min(kSide - 1, o / kSide + far); ++y) for (int x = std::max(0, o % kSide - far); x <= std::min(kSide - 1, o % kSide + far); ++x) if (const int q = y * kSide + x; shy[size_t(q)] != round && links_[size_t(q)] && apart(middle(q), c) < r + 2000) shy[size_t(q)] = round;
    }
    bool deep = false;
    for (auto& c : shoals) deep |= s.draught > c.draught;
    auto extra = [&](int q) {
        int e = place_[size_t(q)] == kClear ? 0 : 900;          // rather not along the coast
        if (shy[size_t(q)] == round) e += 60000;
        if (deep) for (auto& c : shoals) if (s.draught > c.draught) if (const Point p = middle(q); std::abs(double(p.x) - c.at.x) < c.radius && std::abs(double(p.y) - c.at.y) < c.radius && apart(p, c.at) < c.radius) e += 400000;
        return e;
    };
    const int bx = b % kSide, by = b / kSide;
    auto rest = [&](int q) { const int dx = std::abs(q % kSide - bx), dy = std::abs(q / kSide - by); return (std::max(dx, dy) * 4000 + std::min(dx, dy) * 1657) / 100 * 112; };           // a little too much: one square in four is looked at then, and the way is hardly longer
    using Entry = std::pair<int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> queue;
    marks[size_t(a)] = {0, -1, 0, round}, queue.push({rest(a), a});
    bool there = false;
    while (!queue.empty()) {
        const auto [f, q] = queue.top();
        queue.pop();
        const Mark m = marks[size_t(q)];
        if (f > m.cost + rest(q)) continue;
        if (q == b) { there = true; break; }
        auto reach = [&](int o, int cost, int16_t how) {
            Mark& n = marks[size_t(o)];
            if (n.round == round && n.cost <= cost) return;
            n = {cost, q, how, round}, queue.push({cost + rest(o), o});
        };
        for (int d = 0; d < 8; ++d) if (links_[size_t(q)] >> d & 1) { const int o = q + kDy[d] * kSide + kDx[d]; reach(o, m.cost + (d & 1 ? 5657 : 4000) + extra(o), int16_t(d)); }
        if (door_[size_t(q)] >= 0) for (auto& [p, e] : doors_[size_t(door_[size_t(q)])]) {
            const Passage& k = passages[size_t(p)];
            if ((p < 64 && (s.shut >> p & 1)) || s.length > k.length || s.draught > k.draught || k.ends[!e] < 0) continue;
            double l = 0;
            for (size_t i = 0; i + 1 < k.way.size(); ++i) l += apart(k.way[i], k.way[i + 1]);
            if (k.knots) l *= 14.0 / k.knots;
            reach(k.ends[!e], m.cost + int(l) + k.hours * 26000, int16_t(8 + p * 2 + e));
        }
    }
    if (!there) return {};
    // Back along the marks. Points a straight line over open water can do without are left out; those of a passage stay.
    struct Knot { Point p; bool keep; };
    std::vector<Knot> back{{to, true}};
    for (int q = b; q != a;) {
        const Mark& m = marks[size_t(q)];
        back.push_back({middle(q), false});
        if (m.by >= 8) {
            const Passage& k = passages[size_t((m.by - 8) / 2)];
            if (used) used->push_back((m.by - 8) / 2);
            const bool on = (m.by - 8) % 2 == 0;                // entered at the first point: its last comes first here
            for (size_t i = 0; i < k.way.size(); ++i) back.push_back({on ? k.way[k.way.size() - 1 - i] : k.way[i], true});
        }
        q = m.from;
    }
    back.push_back({middle(a), false}), back.push_back({from, true});
    std::reverse(back.begin(), back.end());
    std::vector<Point> out{from};
    for (size_t i = 0; i + 1 < back.size();) {
        size_t j = i + 1;
        while (j + 1 < back.size() && !back[j].keep && j - i < 200 && clear(back[i].p, back[j + 1].p, s)) ++j;
        if (!(back[j].p == out.back())) out.push_back(back[j].p);
        i = j;
    }
    return out;
}

// ---- For the tool ---------------------------------------------------------------------------------------------
std::vector<Point> thread(const map::World& world, Point from, const std::function<bool(Point)>& reached, int reach) {
    constexpr int cell = 64;
    const int half = reach / cell, side = 2 * half + 1;
    auto place = [&](int i) { return Point{from.x + (i % side - half) * cell, from.y + (i / side - half) * cell}; };
    std::vector<int32_t> cost(size_t(side) * size_t(side), 1 << 30);
    std::vector<int8_t> by(cost.size(), -1), wet(cost.size(), -1);
    auto water = [&](int x, int y) {
        if (x < 0 || y < 0 || x >= side || y >= side) return false;
        int8_t& w = wet[size_t(y) * size_t(side) + size_t(x)];
        if (w < 0) { const Point p = place(y * side + x); w = world.cover(p.x, p.y) == map::Water; }
        return w > 0;
    };
    using Entry = std::pair<int, int>;
    std::priority_queue<Entry, std::vector<Entry>, std::greater<>> queue;
    const int start = half * side + half;
    cost[size_t(start)] = 0, queue.push({0, start});
    while (!queue.empty()) {
        const auto [c, q] = queue.top();
        queue.pop();
        if (c > cost[size_t(q)]) continue;
        const int x = q % side, y = q / side;
        if (q != start && water(x, y) && reached(place(q))) {
            std::vector<Point> out;
            for (int k = q;; k -= kDy[by[size_t(k)]] * side + kDx[by[size_t(k)]]) { out.push_back(place(k)); if (k == start) break; }
            std::reverse(out.begin(), out.end());
            return out;
        }
        for (int d = 0; d < 8; ++d) {
            const int nx = x + kDx[d], ny = y + kDy[d];
            if (nx < 0 || ny < 0 || nx >= side || ny >= side) continue;
            int step = d & 1 ? 91 : 64;
            if (!water(nx, ny)) step *= 40;                     // bridges, locks, and where the map has lost a river
            else {                                              // the middle of the water is where it is deep
                int bank = 0;
                for (int k = 0; k < 8; ++k) bank += !water(nx + 2 * kDx[k], ny + 2 * kDy[k]) + !water(nx + 5 * kDx[k], ny + 5 * kDy[k]);
                step = step * (10 + 3 * bank) / 10;
            }
            const int o = ny * side + nx;
            if (c + step < cost[size_t(o)]) cost[size_t(o)] = c + step, by[size_t(o)] = int8_t(d), queue.push({c + step, o});
        }
    }
    return {};
}
}  // namespace navy
