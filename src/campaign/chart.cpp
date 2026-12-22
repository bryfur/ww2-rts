// What the ground is like for somebody who has to put troops on it or lead them across: deploy::Chart and deploy::Way.
#include "deploy.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <utility>
#include <queue>

namespace deploy {
namespace {
constexpr double kSheet = map::tileSize(10), kCell = kSheet / 256;       // 8 km; 31.25 m
constexpr size_t kSheets = 700, kWays = 20000;                  // kept
constexpr uint16_t kRoad[] = {10, 10, 10, 12, 12, 15}, kOff[] = {27, 40, 36, 700};        // of crossing a cell, by class of road; by cover
double dist(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }
Point onto(Point q, Point a, Point b) {                         // the nearest point of a line
    const double dx = b.x - a.x, dy = b.y - a.y, u = std::clamp(((q.x - a.x) * dx + (q.y - a.y) * dy) / (dx * dx + dy * dy + 1e-9), 0.0, 1.0);
    return {a.x + dx * u, a.y + dy * u};
}
int sheetOf(double v, double from) { return int(std::floor((v - from) / kSheet)); }
}  // namespace

// ---- A way ----------------------------------------------------------------------------------------------------
void Way::add(Point q) {
    if (p.empty()) { p.push_back(q), at.push_back(0); return; }
    const double l = dist(p.back(), q);
    if (l < 0.05) return;
    p.push_back(q), at.push_back(at.back() + l);
}
Point Way::point(double s, Point* heading) const {
    if (p.size() < 2) { return p.empty() ? Point{} : p[0]; }
    s = std::clamp(s, 0.0, length());
    const size_t i = std::clamp<size_t>(size_t(std::upper_bound(at.begin(), at.end(), s) - at.begin()), 1, p.size() - 1) - 1;
    const double l = at[i + 1] - at[i], ux = (p[i + 1].x - p[i].x) / l, uy = (p[i + 1].y - p[i].y) / l;
    if (heading) *heading = {ux, uy};
    return {p[i].x + ux * (s - at[i]), p[i].y + uy * (s - at[i])};
}
double Way::nearest(Point q, double from, double to, double* off) const {
    double best = 1e18, s = from;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        if (at[i + 1] < from || at[i] > to) continue;
        const double a = std::clamp(at[i] + dist(p[i], onto(q, p[i], p[i + 1])), from, to), d = dist(q, point(a));
        if (d < best) best = d, s = a;
    }
    if (off) *off = best;
    return s;
}

std::atomic<uint64_t> Chart::made_{0};

// ---- Sheets ---------------------------------------------------------------------------------------------------
std::shared_ptr<const Chart::Sheet> Chart::sheet(int x, int y) {
    const uint8_t open = world_.quarter(day_);
    const uint64_t key = (uint64_t(uint32_t(y)) << 32 | uint32_t(x)) ^ uint64_t(open) << 55;
    {
        std::lock_guard lock(mutex_);
        if (auto it = sheets_.find(key); it != sheets_.end()) return it->second.used = ++clock_, it->second.sheet;
    }
    auto s = std::make_shared<Sheet>();
    s->height.assign(size_t(N) * N, 0), s->cover.assign(size_t(N) * N, sim::Water), s->piece.assign(size_t(N) * N, kNone);
    if (x >= 0 && y >= 0 && x < 1 << 10 && y < 1 << 10) {
        static thread_local std::unique_ptr<map::Tile> t;
        if (!t) t = std::make_unique<map::Tile>();
        world_.bare(10, uint32_t(x), uint32_t(y), *t);
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
            s->height[size_t(j * N + i)] = int16_t(t->height[(j + 1) * map::kHeightN + i + 1] - 5000);
            const int k = t->cover[((j + 1) * map::kCoverN + i + 1) * 2] & 15;
            s->cover[size_t(j * N + i)] = k == map::Tree ? sim::Wood : k == map::Built ? sim::Buildings : k == map::Water ? sim::Water : sim::Open;
        }
        const double x0 = map::kX0 + x * kSheet, y0 = map::kY0 + y * kSheet;
        for (const map::Line& l : world_.roads(x0, y0, x0 + kSheet, y0 + kSheet, map::RoadClass::Track, day_)) for (size_t i = 0; i + 1 < l.size(); ++i) {
            const Piece p{float(l.xy[2 * i] - x0), float(l.xy[2 * i + 1] - y0), float(l.xy[2 * i + 2] - x0), float(l.xy[2 * i + 3] - y0), l.cls};
            const double len = std::hypot(p.x1 - p.x0, p.y1 - p.y0);
            if (len < 0.1) continue;
            const int m = int(len / 12) + 1;
            uint16_t me = kNone;
            for (int q = 0; q <= m; ++q) {
                const int u = int(std::floor((p.x0 + (p.x1 - p.x0) * float(q) / float(m)) / kCell)), v = int(std::floor((p.y0 + (p.y1 - p.y0) * float(q) / float(m)) / kCell));
                if (u < 0 || v < 0 || u >= N || v >= N) continue;
                uint16_t& at = s->piece[size_t(v * N + u)];
                if (at != kNone && p.cls >= s->pieces[size_t(at)].cls) continue;
                if (me == kNone) { if (s->pieces.size() >= kNone) continue; me = uint16_t(s->pieces.size()), s->pieces.push_back(p); }
                at = me;
            }
        }
    }
    s->bar.assign(size_t(N) * N, false);
    if (x >= 0 && y >= 0 && x < 1 << 10 && y < 1 << 10) {
        const double x0 = map::kX0 + x * kSheet, y0 = map::kY0 + y * kSheet;
        auto along = [&](double ax, double ay, double bx, double by) {
            const int m = int(std::hypot(bx - ax, by - ay) / 12) + 1;
            for (int q = 0; q <= m; ++q) {
                const int u = int(std::floor((ax + (bx - ax) * q / m - x0) / kCell)), v = int(std::floor((ay + (by - ay) * q / m - y0) / kCell));
                if (u >= 0 && v >= 0 && u < N && v < N) s->bar[size_t(v * N + u)] = true;
            }
        };
        const auto rails = world_.rail(x0, y0, x0 + kSheet, y0 + kSheet);
        for (size_t i = 0; i + 3 < rails.size(); i += 4) along(rails[i], rails[i + 1], rails[i + 2], rails[i + 3]);
        for (const map::Line& l : world_.rivers(x0, y0, x0 + kSheet, y0 + kSheet)) for (size_t i = 0; i + 1 < l.size(); ++i) along(l.xy[2 * i], l.xy[2 * i + 1], l.xy[2 * i + 2], l.xy[2 * i + 3]);
    }
    s->cost.resize(size_t(N / 2) * (N / 2)), s->best.assign(size_t(N / 2) * (N / 2), kNone);
    for (int j = 0; j < N / 2; ++j) for (int i = 0; i < N / 2; ++i) {
        int sum = 0, wet = 0, dry = 0, way = 1 << 20;
        uint16_t& best = s->best[size_t(j * (N / 2) + i)];
        for (int q = 0; q < 4; ++q) {
            const size_t k = size_t((2 * j + (q >> 1)) * N + 2 * i + (q & 1));
            if (s->piece[k] != kNone) if (const int c = kRoad[std::min<int>(5, s->pieces[s->piece[k]].cls)]; c < way) way = c, best = s->piece[k];
            if (s->cover[k] == sim::Water) ++wet;
            else sum += kOff[s->cover[k]], ++dry;
        }
        s->cost[size_t(j * (N / 2) + i)] = uint16_t(way < 1 << 20 ? way : wet >= 2 ? 700 : sum / dry + wet * 60);
    }
    std::lock_guard lock(mutex_);
    if (sheets_.size() >= kSheets) {                            // the half not asked for lately
        std::vector<uint64_t> age;
        for (auto& [k, v] : sheets_) age.push_back(v.used);
        std::nth_element(age.begin(), age.begin() + long(age.size() / 2), age.end());
        std::erase_if(sheets_, [&](auto& e) { return e.second.used < age[age.size() / 2]; });
    }
    sheets_[key] = {s, ++clock_};
    return s;
}
// The sheet a place is on, without a lock when this thread has just been there.
const Chart::Sheet& Chart::here(double x, double y, size_t& cell) {
    static thread_local struct Held { uint64_t of = 0; int x = 0, y = 0, open = 0; std::shared_ptr<const Sheet> s; } held[16];
    const int i = sheetOf(x, map::kX0), j = sheetOf(y, map::kY0);
    Held& h = held[(i & 3) + 4 * (j & 3)];
    const int open = world_.quarter(day_);
    if (h.of != serial_ || h.x != i || h.y != j || h.open != open) h = {serial_, i, j, open, sheet(i, j)};
    cell = size_t(std::clamp(int((y - map::kY0 - j * kSheet) / kCell), 0, N - 1) * N + std::clamp(int((x - map::kX0 - i * kSheet) / kCell), 0, N - 1));
    return *h.s;
}
sim::Cover Chart::cover(double x, double y) { size_t c; const Sheet& s = here(x, y, c); return sim::Cover(s.cover[c]); }
double Chart::height(double x, double y) { size_t c; const Sheet& s = here(x, y, c); return s.height[c] / 10.0; }
bool Chart::barred(double x, double y) { size_t c; const Sheet& s = here(x, y, c); return s.bar[c]; }
bool Chart::road(double x, double y) { size_t c; const Sheet& s = here(x, y, c); return s.piece[c] != kNone; }
void Chart::cut(int tx, int ty, int wide, int high, sim::Ground& g, scenario::Scene& at) {
    at.x = map::kX0 + tx * kSheet, at.y = map::kY0 + ty * kSheet;
    constexpr int per = int(kSheet / 32);                       // the battle's cells are 32 m; each takes what lies at its middle
    g.w = wide * per, g.h = high * per, g.cell = 32;
    const size_t n = size_t(g.w) * size_t(g.h);
    g.height.assign(n, 0), g.cover.assign(n, sim::Open), g.edge.assign(n, sim::None);
    int16_t* h = &g.height[0];
    uint8_t* c = &g.cover[0];
    int from[per];
    for (int k = 0; k < per; ++k) from[k] = int((k + 0.5) * 32 * N / kSheet);
    for (int j = 0; j < high; ++j) for (int i = 0; i < wide; ++i) {
        const auto s = sheet(tx + i, ty + j);
        for (int v = 0; v < per; ++v) {
            const size_t row = size_t(j * per + v) * size_t(g.w) + size_t(i * per), of = size_t(from[v]) * N;
            for (int u = 0; u < per; ++u) h[row + size_t(u)] = s->height[of + size_t(from[u])], c[row + size_t(u)] = s->cover[of + size_t(from[u])];
        }
    }
}
void Chart::ground(double x, double y, int tiles, sim::Ground& g, scenario::Scene& at) {
    const int tx = sheetOf(x, map::kX0) - (tiles - 1) / 2, ty = sheetOf(y, map::kY0) - (tiles - 1) / 2;
    cut(tx, ty, tiles, tiles, g, at);
    uint8_t* e = &g.edge[0];
    for (int v = 0; v < g.h; ++v) for (int u = 0; u < g.w; ++u) {        // roads cross water on bridges
        const size_t to = size_t(v) * size_t(g.w) + size_t(u);
        if (std::as_const(g.cover)[to] == sim::Water && road(at.x + (u + 0.5) * 32, at.y + (v + 0.5) * 32)) e[to] = sim::Crossing;
    }
}

// ---- Places ---------------------------------------------------------------------------------------------------
std::vector<Point> Chart::villages(double x0, double y0, double x1, double y1) {
    struct Named { Point at; uint32_t people; };
    std::vector<Named> all;
    for (auto& s : world_.sites(x0, y0, x1, y1)) if (s.kind == map::SiteKind::Village || s.kind == map::SiteKind::Town || s.kind == map::SiteKind::Church || s.kind == map::SiteKind::Mosque) all.push_back({{s.x, s.y}, s.people + 1});
    for (auto& p : world_.places) if (p.x >= x0 && p.x < x1 && p.y >= y0 && p.y < y1) all.push_back({{p.x, p.y}, p.people + 2});
    std::sort(all.begin(), all.end(), [](const Named& a, const Named& b) { return a.people != b.people ? a.people > b.people : a.at.x != b.at.x ? a.at.x < b.at.x : a.at.y < b.at.y; });
    std::vector<Point> out;
    for (auto& n : all) if (std::none_of(out.begin(), out.end(), [&](Point q) { return dist(q, n.at) < 800; })) out.push_back(n.at);
    return out;
}
Point Chart::station(double x, double y) {
    Point best{x, y};
    double d = 12000;
    const auto r = world_.rail(x - d, y - d, x + d, y + d);
    for (size_t i = 0; i + 3 < r.size(); i += 4) if (const Point q = onto({x, y}, {r[i], r[i + 1]}, {r[i + 2], r[i + 3]}); dist(q, {x, y}) < d) d = dist(q, {x, y}), best = q;
    return best;
}
Point Chart::crossroads(double x, double y) {
    const uint64_t key = uint64_t(uint32_t(int32_t(std::lround(x)))) << 32 | uint32_t(int32_t(std::lround(y)));
    {
        std::lock_guard lock(mutex_);
        if (auto it = crossroads_.find(key); it != crossroads_.end()) return it->second;
    }
    x = double(std::lround(x)), y = double(std::lround(y));
    double best = 1e18;
    Point at{x, y};
    constexpr int R = 56;                                       // 1.8 km
    for (int j = -R; j <= R; j += 1) for (int i = -R; i <= R; i += 1) {
        const double qx = x + i * kCell, qy = y + j * kCell, d = std::hypot(double(i), double(j)) * kCell;
        if (d > R * kCell) continue;
        size_t c;
        const Sheet& h = here(qx, qy, c);
        const uint16_t k = h.piece[c];
        const double ox = map::kX0 + sheetOf(qx, map::kX0) * kSheet, oy = map::kY0 + sheetOf(qy, map::kY0) * kSheet;
        if (k == kNone) continue;
        const Piece& p = h.pieces[k];
        if (const double w = d + 420.0 * p.cls; w < best) best = w, at = onto({qx, qy}, {ox + p.x0, oy + p.y0}, {ox + p.x1, oy + p.y1});
    }
    if (best >= 1e18) at = dry(x, y, 4000, false);
    std::lock_guard lock(mutex_);
    return crossroads_[key] = at;
}
Point Chart::dry(double x, double y, double reach, bool open) {
    x = map::kX0 + (std::floor((x - map::kX0) / kCell) + 0.5) * kCell, y = map::kY0 + (std::floor((y - map::kY0) / kCell) + 0.5) * kCell;       // the middle of a cell
    Point second{x, y};
    bool any = false;
    for (int r = 0; r * kCell <= reach; ++r) {                  // rings, the nearest first
        double best = 1e18;
        Point at;
        for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; i += std::abs(j) == r ? 1 : std::max(1, 2 * r)) {
            const double qx = x + i * kCell, qy = y + j * kCell, d = std::hypot(double(i), double(j));
            if (d >= best) continue;
            const auto c = cover(qx, qy);
            if (c == sim::Water) continue;
            if (!open) { best = d, at = {qx, qy}; continue; }
            if (!any) any = true, second = {qx, qy};
            if (c != sim::Open || road(qx, qy)) continue;
            best = d, at = {qx, qy};
        }
        if (best < 1e18) return at;
    }
    return second;
}

Point Chart::street(double x, double y, double reach) {
    double best = reach * reach;
    Point at{x, y};
    const int r = int(reach / kCell) + 1;
    for (int j = -r; j <= r; ++j) for (int i = -r; i <= r; ++i) {
        size_t c;
        const double qx = x + i * kCell, qy = y + j * kCell;
        const Sheet& s = here(qx, qy, c);
        if (s.piece[c] == kNone || s.cover[c] == sim::Water) continue;
        const Piece& p = s.pieces[size_t(s.piece[c])];
        const double ox = map::kX0 + sheetOf(qx, map::kX0) * kSheet, oy = map::kY0 + sheetOf(qy, map::kY0) * kSheet;
        const Point q = onto({x, y}, {ox + p.x0, oy + p.y0}, {ox + p.x1, oy + p.y1});
        if (const double d = (q.x - x) * (q.x - x) + (q.y - y) * (q.y - y); d < best && cover(q.x, q.y) != sim::Water) best = d, at = q;
    }
    return best < reach * reach ? at : dry(x, y, 2500, true);
}

// A line an armoured train can use: the battle knows only lines that run north and south. The longest one through the ground, or nothing.
std::vector<int32_t> Chart::trainLine(const sim::Ground& g, const scenario::Scene& at) const {
    const double w = g.w * g.cell, h = g.h * g.cell;
    auto seg = world_.rail(at.x, at.y, at.x + w, at.y + h);
    const int step = 200, rows = int(h) / step;
    std::vector<std::vector<int32_t>> cross(size_t(rows) + 1);  // where lines cut each row
    for (size_t k = 0; k + 3 < seg.size(); k += 4) {
        double x0 = seg[k] - at.x, y0 = seg[k + 1] - at.y, x1 = seg[k + 2] - at.x, y1 = seg[k + 3] - at.y;
        if (y0 > y1) std::swap(x0, x1), std::swap(y0, y1);
        for (int r = std::max(0, int(std::ceil(y0 / step))); r <= rows && r * step <= y1; ++r) if (y1 > y0) if (double x = x0 + (x1 - x0) * (r * step - y0) / (y1 - y0); x >= 0 && x <= w) cross[size_t(r)].push_back(int32_t(x));
    }
    std::vector<int32_t> best;
    for (int r = 0; r <= rows; ++r) for (int32_t x : cross[size_t(r)]) {
        std::vector<int32_t> line{x, r * step};
        int32_t at_ = x;
        for (int q = r + 1; q <= rows; ++q) {
            int32_t next = -1;
            for (int32_t o : cross[size_t(q)]) if (std::abs(o - at_) < 500 && (next < 0 || std::abs(o - at_) < std::abs(next - at_))) next = o;
            if (next < 0) break;
            line.push_back(next), line.push_back(q * step), at_ = next;
        }
        if (line.size() > best.size()) best = std::move(line);
    }
    return best.size() >= 2 * 40 ? best : std::vector<int32_t>{};                       // eight kilometres at least
}

// ---- Ways -----------------------------------------------------------------------------------------------------
// The cheapest line over cells, roads far cheaper than fields; then every cell on a road becomes a point of that road.
// Roads over water are bridges and fords. src/units leads whoever one can see along the very bends of the road.
std::shared_ptr<const Way> Chart::way(Point a, Point b) { return find(a, b, false); }
std::shared_ptr<const Way> Chart::line(Point a, Point b) { return find(a, b, true); }
std::shared_ptr<const Way> Chart::find(Point a, Point b, bool rails) {
    const Walk key{std::llround(a.x), std::llround(a.y), std::llround(b.x), std::llround(b.y), rails, world_.quarter(day_)};
    {
        std::lock_guard lock(mutex_);
        if (auto it = ways_.find(key); it != ways_.end()) return it->second.used = ++clock_, it->second.way;
    }
    a = {double(key.ax), double(key.ay)}, b = {double(key.bx), double(key.by)};       // the same question, the same answer
    auto out = std::make_shared<Way>();
    out->add(a);
    const double far = dist(a, b);
    bool straight = far <= 60;
    if (!rails && far < 900) {                                  // across the fields, unless there is water in between
        straight = true;
        for (double q = 0; q < far && straight; q += 25) straight = cover(a.x + (b.x - a.x) * q / far, a.y + (b.y - a.y) * q / far) != sim::Water;
    }
    if (!straight) {
        const double margin = std::min(4000.0, 500 + far * 0.35);
        const int F = rails || far < 700 ? 1 : 2, M = N / F;     // short ways over cells of 31 m, longer ones of 62
        const double C = kCell * F;
        const auto gx0 = int64_t(std::floor((std::min(a.x, b.x) - margin - map::kX0) / C)), gy0 = int64_t(std::floor((std::min(a.y, b.y) - margin - map::kY0) / C));
        const int W = int(std::floor((std::max(a.x, b.x) + margin - map::kX0) / C) - double(gx0)) + 1, H = int(std::floor((std::max(a.y, b.y) + margin - map::kY0) / C) - double(gy0)) + 1;
        static thread_local std::vector<uint16_t> cost;
        static thread_local std::vector<int32_t> sum, from;
        static thread_local std::vector<std::pair<int32_t, int32_t>> open;
        const size_t n = size_t(W) * size_t(H);
        cost.resize(n), sum.assign(n, INT32_MAX), from.assign(n, -1), open.clear();
        // A railway: its pieces are marked on the same cells, and nothing else will do.
        std::vector<double> track;
        std::vector<int32_t> laid;
        if (rails) {
            track = world_.rail(map::kX0 + double(gx0) * C, map::kY0 + double(gy0) * C, map::kX0 + double(gx0 + W) * C, map::kY0 + double(gy0 + H) * C), laid.assign(n, -1);
            for (size_t i = 0; i + 3 < track.size(); i += 4) {
                const int m = int(std::hypot(track[i + 2] - track[i], track[i + 3] - track[i + 1]) / 12) + 1;
                for (int q = 0; q <= m; ++q) {
                    const auto u = int64_t(std::floor((track[i] + (track[i + 2] - track[i]) * q / m - map::kX0) / C)) - gx0, v = int64_t(std::floor((track[i + 1] + (track[i + 3] - track[i + 1]) * q / m - map::kY0) / C)) - gy0;
                    if (u >= 0 && v >= 0 && u < W && v < H) laid[size_t(v) * size_t(W) + size_t(u)] = int32_t(i);
                }
            }
        }
        std::unordered_map<uint64_t, std::shared_ptr<const Sheet>> mine;
        auto floorDiv = [M](int64_t v) { return int(v >= 0 ? v / M : -((-v + M - 1) / M)); };
        for (int sy = floorDiv(gy0); sy <= floorDiv(gy0 + H - 1); ++sy) for (int sx = floorDiv(gx0); sx <= floorDiv(gx0 + W - 1); ++sx) {
            const auto s = sheet(sx, sy);
            mine[uint64_t(uint32_t(sy)) << 32 | uint32_t(sx)] = s;
            const int x0 = int(std::max<int64_t>(0, int64_t(sx) * M - gx0)), x1 = int(std::min<int64_t>(W, int64_t(sx + 1) * M - gx0)), y0 = int(std::max<int64_t>(0, int64_t(sy) * M - gy0)), y1 = int(std::min<int64_t>(H, int64_t(sy + 1) * M - gy0));
            for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) {
                const size_t k = size_t(gy0 + y - int64_t(sy) * M) * M + size_t(gx0 + x - int64_t(sx) * M);
                cost[size_t(y) * size_t(W) + size_t(x)] = F == 2 ? s->cost[k] : s->piece[k] != kNone ? kRoad[std::min<int>(5, s->pieces[s->piece[k]].cls)] : kOff[std::min<int>(3, s->cover[k])];
            }
        }
        if (rails) for (size_t i = 0; i < n; ++i) cost[i] = laid[i] >= 0 ? 10 : 400;
        auto cell = [&](Point q) { return int32_t(std::floor((q.y - map::kY0) / C) - double(gy0)) * W + int32_t(std::floor((q.x - map::kX0) / C) - double(gx0)); };
        const int32_t start = cell(a), goal = cell(b);
        const int bx = goal % W, by = goal / W;
        auto guess = [&](int x, int y) { const int u = std::abs(x - bx), v = std::abs(y - by); return 150 * std::max(u, v) + 62 * std::min(u, v); };        // more than the least it can cost: not always the very best way, but found much sooner
        const auto later = std::greater<>();
        sum[size_t(start)] = 0, open.push_back({guess(start % W, start / W), start});
        while (!open.empty()) {
            const auto [f, c] = open.front();
            std::pop_heap(open.begin(), open.end(), later), open.pop_back();
            if (c == goal) break;
            const int x = c % W, y = c / W, g = sum[size_t(c)];
            if (f > g + guess(x, y)) continue;
            for (int k = 0; k < 8; ++k) {
                static constexpr int dx[] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[] = {0, 0, 1, -1, 1, -1, 1, -1};
                const int u = x + dx[k], v = y + dy[k];
                if (u < 0 || v < 0 || u >= W || v >= H) continue;
                const int32_t m = v * W + u, t = g + (cost[size_t(c)] + cost[size_t(m)]) * (k < 4 ? 5 : 7);
                if (t < sum[size_t(m)]) sum[size_t(m)] = t, from[size_t(m)] = c, open.push_back({t + guess(u, v), m}), std::push_heap(open.begin(), open.end(), later);
            }
        }
        std::vector<int32_t> steps;
        for (int32_t c = goal; c >= 0; c = from[size_t(c)]) steps.push_back(c);
        std::reverse(steps.begin(), steps.end());
        struct Step { Point q; bool road; };
        std::vector<Step> pts{{a, false}};
        for (size_t i = 1; i + 1 < steps.size(); ++i) {
            const int64_t cx = gx0 + steps[i] % W, cy = gy0 + steps[i] / W;
            const int sx = floorDiv(cx), sy = floorDiv(cy);
            Point q{map::kX0 + (double(cx) + 0.5) * C, map::kY0 + (double(cy) + 0.5) * C};
            const Sheet& s = *mine[uint64_t(uint32_t(sy)) << 32 | uint32_t(sx)];
            int32_t k = rails ? laid[size_t(steps[i])] : (F == 1 ? s.piece : s.best)[size_t(cy - int64_t(sy) * M) * size_t(M) + size_t(cx - int64_t(sx) * M)];
            if (!rails && k == kNone) k = -1;
            if (rails && k >= 0) q = onto(q, {track[size_t(k)], track[size_t(k) + 1]}, {track[size_t(k) + 2], track[size_t(k) + 3]});
            else if (k >= 0) {
                const Piece& p = s.pieces[size_t(k)];
                const double ox = map::kX0 + sx * kSheet, oy = map::kY0 + sy * kSheet;
                q = onto(q, {ox + p.x0, oy + p.y0}, {ox + p.x1, oy + p.y1});
            } else if (i % (4 / F)) continue;
            pts.push_back({q, k >= 0});
        }
        pts.push_back({b, false});
        for (bool again = true; again;) {                       // what goes back on itself
            again = false;
            for (size_t i = 1; i + 1 < pts.size(); ++i) {
                const Point p = pts[i - 1].q, q = pts[i].q, r = pts[i + 1].q;
                const double u = dist(p, q), v = dist(q, r);
                if (u < 3 || v < 3 || (q.x - p.x) * (r.x - q.x) + (q.y - p.y) * (r.y - q.y) < -0.2 * u * v) { pts.erase(pts.begin() + long(i)), again = true; if (i > 1) i -= 2; else --i; }
            }
        }
        std::vector<uint8_t> keep(pts.size(), 0);               // and what was nearly straight becomes so
        std::vector<std::pair<size_t, size_t>> todo{{0, pts.size() - 1}};
        keep.front() = keep.back() = 1;
        while (!todo.empty()) {
            const auto [i, j] = todo.back();
            todo.pop_back();
            double worst = 0;
            size_t w = i;
            for (size_t k = i + 1; k < j; ++k) if (const double d = dist(pts[k].q, onto(pts[k].q, pts[i].q, pts[j].q)) * (pts[k].road ? 1 : 0.3); d > worst) worst = d, w = k;
            if (worst > 4) keep[w] = 1, todo.push_back({i, w}), todo.push_back({w, j});
        }
        for (size_t i = 1; i < pts.size(); ++i) if (keep[i]) out->add(pts[i].q);
    } else out->add(b);
    std::lock_guard lock(mutex_);
    if (ways_.size() >= kWays) {
        std::vector<uint64_t> age;
        for (auto& [k, v] : ways_) age.push_back(v.used);
        std::nth_element(age.begin(), age.begin() + long(age.size() / 2), age.end());
        std::erase_if(ways_, [&](auto& e) { return e.second.used < age[age.size() / 2]; });
    }
    ways_[key] = {out, ++clock_};
    return out;
}
}  // namespace deploy
