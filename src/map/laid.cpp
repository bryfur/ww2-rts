// Streets for towns that have none on the map: the network stops at 34 N, and south of it a town would be houses on bare ground. Laid by rule out of the town's people, its built ground, its old
// town and the kind of plan of its land (data/map/town_plans.tsv): an old town of bent lanes and dead ends, a road round it where its wall stood, a grid beyond. For the picture alone:
// no battle and no march knows of them. Every one of them is invented; they come out the same each time.
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>

namespace map {
namespace {
constexpr double kPi = 3.14159265358979;
double wave(double x, double y, uint32_t s) {                   // -1..1, one knot a unit
    const double fx = std::floor(x), fy = std::floor(y);
    const auto ix = int32_t(fx), iy = int32_t(fy);
    double u = x - fx, v = y - fy;
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    const double a = unit32(mix32(ix, iy, s)), b = unit32(mix32(ix + 1, iy, s)), c = unit32(mix32(ix, iy + 1, s)), d = unit32(mix32(ix + 1, iy + 1, s));
    return 2 * (a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v) - 1;
}
}  // namespace

void World::openPlans(const std::string& path) {
    std::ifstream f(path);
    struct Row { std::string name; bool arab; double w, s, e, n, x, y, radius, turn; bool town; };
    std::vector<Row> rows;
    for (std::string l; std::getline(f, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 11 || c[0] == "kind") continue;
        auto num = [&](size_t i, double none) { return c[i].empty() ? none : std::strtod(c[i].c_str(), nullptr); };
        rows.push_back({c[1], c[8] == "arab", num(4, 0), num(5, 0), num(6, 0), num(7, 0), num(2, 0), num(3, 0), num(9, -1), num(10, 1e9), c[0] == "town"});
    }
    for (auto& p : places) {
        if (p.people < 3000) continue;
        double lon, lat;
        unproject(double(p.x), double(p.y), lon, lat);
        const auto land = std::find_if(rows.begin(), rows.end(), [&](auto& r) { return !r.town && lon > r.w && lon < r.e && lat > r.s && lat < r.n; });
        if (land == rows.end()) continue;
        const auto own = std::find_if(rows.begin(), rows.end(), [&](auto& r) { return r.town && r.name == p.name; });
        Laid t;
        t.x = t.ox = double(p.x), t.y = t.oy = double(p.y), t.seed = mix32(int32_t(p.people), int32_t(p.name.size() * 131 + uint8_t(p.name[0])), 93);
        t.reach = 1000 * std::sqrt(double(p.people) / 12000 / kPi);                 // 120 people to a hectare, the whole town through; ours
        t.old = land->arab ? 0.42 * t.reach : 0, t.people = p.people;
        if (own != rows.end()) {
            project(chart, own->x, own->y, t.ox, t.oy);
            if (!own->arab) t.old = 0; else if (own->radius > 0) t.old = own->radius;
            if (own->turn < 1e8) {                              // from true east to the chart's
                double ex, ey;
                project(chart, own->x + 0.01, own->y, ex, ey), t.turn = own->turn * kPi / 180 + std::atan2(ey - t.oy, ex - t.ox), t.turned = true;
            }
        }
        laidTowns_.push_back(t);
        if (t.old > 200) seenCores_.push_back({Core::Old, t.ox, t.oy, float(t.old), float(t.old), 0, NAN, -1});
    }
}

// Is this ground that today's land cover shows built on, though the town of then did not reach so far? Only where towns are laid by rule.
bool World::later(double x, double y) const {
    if (laidTowns_.empty() || chart) return false;
    double lon, lat;
    unproject(x, y, lon, lat);
    if (lat > 33.9) return false;
    for (auto& t : laidTowns_) if (std::hypot(x - t.x, y - t.y) < t.reach * 1.1 || std::hypot(x - t.ox, y - t.oy) < t.old * 1.2) return false;
    return true;
}

// The streets laid in a square of the network.
std::shared_ptr<const Chunk> World::laid(int64_t cx, int64_t cy) const {
    static const auto none = std::make_shared<const Chunk>();
    if (laidTowns_.empty()) return none;
    const double side = tileSize(kNetLevels[0]), X = left + double(cx) * side, Y = kY0 + double(cy) * side;
    std::vector<const Laid*> here;
    for (auto& t : laidTowns_) if (const double r = t.reach * 1.3 + 400; t.x + r > X && t.x - r < X + side && t.y + r > Y && t.y - r < Y + side) here.push_back(&t);
    if (here.empty()) return none;
    const uint64_t name = uint64_t(cx) << 32 | uint64_t(uint32_t(cy));
    {
        std::lock_guard lock(laidMutex_);
        if (auto it = laidCache_.find(name); it != laidCache_.end()) return it->second;
    }
    auto out = std::make_shared<Chunk>();
    const auto hearts = coresSeen(X - 200, Y - 200, X + side + 200, Y + side + 200);
    const std::vector<double> rails = rail(X - 200, Y - 200, X + side + 200, Y + side + 200);
    // The great roads that come in.
    std::vector<Segment> great;
    for (auto& q : detail_[0].squares) for (auto& s : q) if (s.kind == Road && std::max(s.x0, s.x1) > (X - 3000) * 10 && std::min(s.x0, s.x1) < (X + side + 3000) * 10 && std::max(s.y0, s.y1) > (Y - 3000) * 10 && std::min(s.y0, s.y1) < (Y + side + 3000) * 10) great.push_back(s);
    for (const Laid* t : here) {
        // Has it streets of its own? Those within its middle, metres to the hectare.
        {
            const double r = std::clamp(t->reach * 0.5, 250.0, 600.0);
            double sum = 0;
            for (auto& l : roads(t->x - r, t->y - r, t->x + r, t->y + r, RoadClass::Street)) for (size_t i = 0; i + 1 < l.size(); ++i) if (std::hypot(l.xy[2 * i] - t->x, l.xy[2 * i + 1] - t->y) < r) sum += std::hypot(l.xy[2 * i + 2] - l.xy[2 * i], l.xy[2 * i + 3] - l.xy[2 * i + 1]);
            if (sum > kPi * r * r / 1e4 * 45) continue;
        }
        double turn = t->turn;
        if (!t->turned) {
            turn = 0.4 * double(t->seed % 8);
            double best = 1500;
            for (auto& s : great) {
                const double ax = s.x0 * 0.1, ay = s.y0 * 0.1, dx = s.x1 * 0.1 - ax, dy = s.y1 * 0.1 - ay, m = dx * dx + dy * dy + 1e-9, k = std::clamp(((t->x - ax) * dx + (t->y - ay) * dy) / m, 0.0, 1.0);
                if (const double d = std::hypot(t->x - ax - dx * k, t->y - ay - dy * k); m > 2500 && d < best) best = d, turn = std::atan2(dy, dx);
            }
        }
        // Where the wall stood, and how far the town goes: neither is a circle.
        auto wall = [&](double x, double y) { const double a = std::atan2(y - t->oy, x - t->ox); return t->old * (1 + 0.10 * std::sin(2 * a + t->seed % 7) + 0.07 * std::sin(3 * a + t->seed % 11) + 0.04 * std::sin(5 * a + t->seed % 13)); };
        auto inOld = [&](double x, double y) { return t->old > 0 && std::hypot(x - t->ox, y - t->oy) < wall(x, y); };
        auto built = [&](double x, double y) {
            const double d = std::hypot(x - t->x, y - t->y) / t->reach + 0.22 * wave(x / 500, y / 500, 95) + 0.10 * wave(x / 160, y / 160, 96);
            if (d > 1.05 && !inOld(x, y)) return false;
            const Cover c = cover(x, y);
            if (c == Water) return false;
            return c == Built || c == Bare || inOld(x, y) || coreAt(hearts, x, y) != nullptr;
        };
        auto line = [&](std::vector<double> xy, RoadClass cls, Surface surface, float width, uint8_t town, uint32_t id, double start) {
            Line l;
            l.kind = Road, l.cls = uint8_t(cls), l.surface = uint8_t(surface), l.town = town, l.width = width, l.id = id, l.start = float(start), l.xy = std::move(xy);
            out->lines.push_back(std::move(l));
        };
        auto mine = [&](double x, double y) { return x >= X && y >= Y && x < X + side && y < Y + side; };
        const uint8_t rank = t->people >= 250000 ? 5 : t->people >= 60000 ? 4 : t->people >= 12000 ? 3 : 2;
        struct Plan { bool old; double a, b, turn, jitter, warp, drop; int every; float width, great; };
        std::vector<Plan> plans;
        if (t->old > 0) plans.push_back({true, 44, 60, turn + 0.35, 0.34, 14, 0.30, 5, 3.0f, 5.0f});
        const bool large = t->people >= 40000;
        plans.push_back({false, large ? 84.0 : 62.0, large ? 124.0 : 92.0, turn, large ? 0.05 : 0.10, large ? 6.0 : 9.0, 0.10, 4, large ? 10.0f : 7.0f, large ? 17.0f : 9.0f});
        for (auto& z : plans) {
            const double cs = std::cos(z.turn), sn = std::sin(z.turn), ox = z.old ? t->ox : t->x, oy = z.old ? t->oy : t->y, far = z.old ? t->old * 1.3 : t->reach * 1.3;
            const uint32_t seed = t->seed + (z.old ? 17 : 0);
            // The part of the net that can lie in this square.
            double u0 = 1e18, u1 = -1e18, v0 = 1e18, v1 = -1e18;
            for (double px : {X, X + side}) for (double py : {Y, Y + side}) { const double u = (px - ox) * cs + (py - oy) * sn, v = (py - oy) * cs - (px - ox) * sn; u0 = std::min(u0, u), u1 = std::max(u1, u), v0 = std::min(v0, v), v1 = std::max(v1, v); }
            const int i0 = int(std::floor(std::max(u0, -far) / z.a)) - 1, i1 = int(std::ceil(std::min(u1, far) / z.a)) + 1, j0 = int(std::floor(std::max(v0, -far) / z.b)) - 1, j1 = int(std::ceil(std::min(v1, far) / z.b)) + 1;
            struct P { double x, y; };
            auto at = [&](int i, int j) {
                const uint32_t h = mix32(i, j, seed);
                double u = (i + z.jitter * (2 * double(unit32(h)) - 1)) * z.a, v = (j + z.jitter * (2 * double(unit32(h * 69069u + 7u)) - 1)) * z.b;
                const double du = z.warp * wave(u / 260, v / 260, seed + 1), dv = z.warp * wave(u / 260, v / 260, seed + 2);
                u += du + (z.old ? 0 : 55 * wave(u / 1100, v / 1100, seed + 3)), v += dv + (z.old ? 0 : 55 * wave(u / 1100, v / 1100, seed + 4));       // no grid is ruled across a whole city
                return P{ox + u * cs - v * sn, oy + u * sn + v * cs};
            };
            auto wanted = [&](P& p, P& q, bool main, uint32_t dice) {
                const double mx = (p.x + q.x) / 2, my = (p.y + q.y) / 2;
                if (z.old) { if (!inOld(p.x, p.y) || !inOld(q.x, q.y)) return false; }
                else {
                    const bool a = inOld(p.x, p.y), b = inOld(q.x, q.y);
                    if (a && b) return false;
                    if (a || b) {                               // up to the road round the old town
                        P in = a ? p : q, o = a ? q : p;
                        for (int k = 0; k < 7; ++k) { const P m{(in.x + o.x) / 2, (in.y + o.y) / 2}; (inOld(m.x, m.y) ? in : o) = m; }
                        (a ? p : q) = in;
                        if (std::hypot(p.x - q.x, p.y - q.y) < 12) return false;
                    }
                }
                const double out_ = std::hypot(mx - t->x, my - t->y) / t->reach;
                if (!main && unit32(dice) < z.drop + (z.old ? 0 : 0.45 * std::clamp((out_ - 0.55) / 0.5, 0.0, 1.0))) return false;
                if (!built(mx, my) || !built(p.x, p.y) || !built(q.x, q.y)) return false;
                const double dx = q.x - p.x, dy = q.y - p.y, len = std::hypot(dx, dy) + 1e-9;
                for (auto& s : great) {                         // beside a road that is there already
                    const double ax = s.x0 * 0.1, ay = s.y0 * 0.1, ex = s.x1 * 0.1 - ax, ey = s.y1 * 0.1 - ay, m = ex * ex + ey * ey + 1e-9, k = std::clamp(((mx - ax) * ex + (my - ay) * ey) / m, 0.0, 1.0);
                    if (std::hypot(mx - ax - ex * k, my - ay - ey * k) < 26 && std::fabs(dx * ey - dy * ex) < 0.5 * len * std::sqrt(m)) return false;
                }
                for (size_t r = 0; r + 3 < rails.size(); r += 4) {
                    const double ax = rails[r], ay = rails[r + 1], ex = rails[r + 2] - ax, ey = rails[r + 3] - ay, m = ex * ex + ey * ey + 1e-9, k = std::clamp(((mx - ax) * ex + (my - ay) * ey) / m, 0.0, 1.0);
                    if (std::hypot(mx - ax - ex * k, my - ay - ey * k) > len) continue;
                    if (!main || std::fabs(dx * ey - dy * ex) < 0.5 * len * std::sqrt(m)) return false;
                }
                return true;
            };
            for (int way = 0; way < 2; ++way) for (int j = way ? i0 : j0; j <= (way ? i1 : j1); ++j) {
                const bool main = ((j % z.every) + z.every) % z.every == 0;
                std::vector<double> run;
                double start = 0;
                auto flush = [&] {
                    if (run.size() > 2) line(std::move(run), main && !z.old ? RoadClass::Secondary : RoadClass::Street, z.old ? main ? Surface::Setts : Surface::Dirt : main ? Surface::Asphalt : large ? Surface::Setts : Surface::Macadam, main ? z.great : z.width,
                                               z.old ? uint8_t(std::min<int>(rank, 4)) : rank, mix32(int32_t(seed), j * 2 + way, 94), start);
                    run.clear();
                };
                for (int i = way ? j0 : i0; i < (way ? j1 : i1); ++i) {
                    P p = way ? at(j, i) : at(i, j), q = way ? at(j, i + 1) : at(i + 1, j);
                    const double mx = (p.x + q.x) / 2, my = (p.y + q.y) / 2;
                    if (!mine(mx, my) || !wanted(p, q, main, mix32(way ? j : i, way ? i : j, seed + 5 + uint32_t(way)))) { flush(); continue; }
                    if (run.empty() || std::hypot(run[run.size() - 2] - p.x, run.back() - p.y) > 0.5) flush(), run = {p.x, p.y}, start = (i - (way ? j0 : i0)) * (way ? z.b : z.a);
                    run.push_back(q.x), run.push_back(q.y);
                }
                flush();
            }
        }
        if (t->old > 0) {                                       // the road round the old town
            const int n = std::max(16, int(t->old * 2 * kPi / 45));
            std::vector<double> run;
            auto flush = [&] { if (run.size() > 2) line(std::move(run), RoadClass::Secondary, Surface::Setts, large ? 12.0f : 7.0f, rank, mix32(int32_t(t->seed), 1, 97), 0); run.clear(); };
            auto rim = [&](int k) { const double a = 2 * kPi * k / n, x = t->ox + std::cos(a), y = t->oy + std::sin(a), r = wall(x, y); return std::pair{t->ox + std::cos(a) * r, t->oy + std::sin(a) * r}; };
            for (int k = 0; k < n; ++k) {
                const auto [ax, ay] = rim(k);
                const auto [bx, by] = rim(k + 1);
                if (!mine((ax + bx) / 2, (ay + by) / 2) || cover(ax, ay) == Water || cover(bx, by) == Water || cover((ax + bx) / 2, (ay + by) / 2) == Water) { flush(); continue; }
                if (run.empty()) run = {ax, ay};
                run.push_back(bx), run.push_back(by);
            }
            flush();
        }
    }
    std::lock_guard lock(laidMutex_);
    if (laidCache_.size() > 200) laidCache_.clear();
    return laidCache_[name] = out;
}
}  // namespace map
