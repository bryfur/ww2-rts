// The campaign's squares, made from the map: what covers the land, where rivers must be crossed, how the railways run.
#include "campaign.hpp"
#include "map/world.hpp"
#include "map/source.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <sstream>
#include <thread>
#include <zstd.h>

namespace campaign {

int Ground::cellAt(double mx, double my) const {
    if (!sheets.empty()) {
        const int k = map::chartOf(mx);
        if (k < 0 || size_t(k) >= sheets.size()) return -1;
        const Sheet& q = sheets[size_t(k)];
        const int cx = int(std::floor((mx - q.x0) / kCell)), cy = int(std::floor((my - q.y0) / kCell));
        return cx < 0 || cy < 0 || cx >= w || cy >= q.h ? -1 : (q.row + cy) * w + cx;
    }
    int cx = int(std::floor((mx - x0) / kCell)), cy = int(std::floor((my - y0) / kCell));
    return cx < 0 || cy < 0 || cx >= w || cy >= h ? -1 : cy * w + cx;
}
void Ground::round() {
    inner.assign(size(), 0);
    for (int c = 0; c < int(size()); ++c) { bool all = true; for (int d = 0; d < 8 && all; ++d) all = rimStep(c, d) >= 0; inner[size_t(c)] = all; }
}
int Ground::rimStep(int c, int d) const {
    const int row = c / w, nx = c - row * w + kDx[d], ny = row + kDy[d];
    if (nx < 0 || nx >= w || ny < 0 || ny >= h) return -1;
    if (sheets.size() > 1) if (const Sheet& q = sheets[row >= sheets[1].row]; ny < q.row || ny >= q.row + q.h) return -1;
    return ny * w + nx;
}
double Ground::metres(int a, int b) const {
    if (!sheets.empty() && sheet(a) != sheet(b)) return kAcross * kCell;
    return std::hypot(x(a) - x(b), y(a) - y(b)) * kCell;
}
int Ground::direction(int from, int to) const {
    double a = std::atan2(double(y(to) - y(from)), double(x(to) - x(from))) / 0.78539816339744831;
    return int(std::lround(a) + 8) & 7;
}

namespace {
void parallel(int n, const std::function<void(int)>& work) {
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < std::clamp(std::thread::hardware_concurrency(), 1u, 5u); ++t)
        pool.emplace_back([&] { for (int i; (i = next++) < n;) work(i); });
    for (auto& t : pool) t.join();
}
// A table with a head line; what begins with # is a remark.
std::vector<std::map<std::string, std::string>> rows(const char* file) {
    std::ifstream f(file);
    std::vector<std::map<std::string, std::string>> out;
    std::vector<std::string> head;
    for (std::string l; std::getline(f, l);) {
        if (l.empty() || l[0] == '#') continue;
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (head.empty()) { head = c; continue; }
        out.emplace_back();
        for (size_t i = 0; i < head.size() && i < c.size(); ++i) out.back()[head[i]] = c[i];
    }
    return out;
}
// What only the tiles know: `land`, `wood`, `river` and `great`. Some five thousand of them have to be read for it.
void survey(map::World& world, Ground& g, int bx, int by) {
    // Cover and relief from tiles with cells of 1 km (level 5); rivers from distances to them in cells of 500 m (level 6),
    // which show rivers of Natural Earth's ranks 1 to 8, and of 2 km (level 4), ranks 1 to 6: the great ones.
    const int fine = 16384, coarse = 4096;
    auto near = [](double cells) { return int((cells + map::kLineInside) * 255 / (map::kLineReach + map::kLineInside)); };      // as Tile::lines counts
    std::vector<uint8_t> wide(size_t(fine) * size_t(g.h) * 16, 255), large(size_t(coarse) * size_t(coarse), 255);     // `wide`: rows with land only
    parallel(64 * 64, [&](int i) {
        int tx = i % 64, ty = i / 64;
        if ((ty + 1) * 256 <= by * 16 || ty * 256 >= (by + g.h) * 16) return;
        thread_local auto t = std::make_unique<map::Tile>();
        world.load(6, uint32_t(tx), uint32_t(ty), *t);
        if (t->sea) return;
        for (int y = 0; y < 256; ++y) {
            int row = ty * 256 + y - by * 16;
            if (row < 0 || row >= g.h * 16) continue;
            for (int x = 0; x < 256; ++x) wide[size_t(row) * size_t(fine) + size_t(tx * 256 + x)] = t->lines[(size_t(y + 1) * map::kCoverN + size_t(x + 1)) * 4 + map::River];
        }
    });
    parallel(16 * 16, [&](int i) {
        int tx = i % 16, ty = i / 16;
        thread_local auto t = std::make_unique<map::Tile>();
        world.load(4, uint32_t(tx), uint32_t(ty), *t);
        if (t->sea) return;
        for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x)
            large[size_t(ty * 256 + y) * size_t(coarse) + size_t(tx * 256 + x)] = t->lines[(size_t(y + 1) * map::kCoverN + size_t(x + 1)) * 4 + map::River];
    });
    parallel(32 * 32, [&](int i) {
        int tx = i % 32, ty = i / 32;
        thread_local auto t = std::make_unique<map::Tile>();
        world.bare(5, uint32_t(tx), uint32_t(ty), *t);
        if (t->sea) return;
        for (int cy = 0; cy < 32; ++cy) for (int cx = 0; cx < 32; ++cx) {
            int gx = tx * 32 + cx - bx, gy = ty * 32 + cy - by;
            if (gx < 0 || gy < 0 || gx >= g.w || gy >= g.h) continue;
            int share[16] = {};
            uint16_t lo = 65535, hi = 0;
            for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) {
                const uint8_t* c = &t->cover[(size_t(cy * 8 + y + 1) * map::kCoverN + size_t(cx * 8 + x + 1)) * 2];
                share[c[0] & 15] += 510 - c[1], share[c[0] >> 4] += c[1];
                uint16_t v = t->height[size_t(cy * 8 + y + 1) * map::kHeightN + size_t(cx * 8 + x + 1)];
                lo = std::min(lo, v), hi = std::max(hi, v);
            }
            const int all = 64 * 510;
            float relief = float(hi - lo) * map::kHeightScale;
            size_t at = size_t(gy) * size_t(g.w) + size_t(gx);
            g.wood[at] = uint8_t(share[map::Tree] * 100 / all);
            Land l = relief > 420 ? Land::Mountain : relief > 130 ? Land::Hills
                   : share[map::Wetland] * 100 / all > 18 ? Land::Marsh : g.wood[at] > 48 ? Land::Wood : Land::Plain;
            if (share[map::Water] * 100 / all > 70 || !g.home[at]) l = Land::Sea;
            g.land[at] = uint8_t(l);
        }
    });

    // Rivers that armies fought over and Natural Earth is too coarse for: into the same cells, so that they count like the others.
    for (auto& r : rows("data/map/rivers_fought_lines.tsv")) {
        std::istringstream points(r["points"]);
        const bool great = std::atoi(r["great"].c_str()) > 0;
        double px = 0, py = 0;
        int n = 0;
        auto stroke = [&](std::vector<uint8_t>& cells, int side, int high, int from, double metres, double reach, double x, double y) {          // the cells whose middle lies within `reach` of the piece
            const double x0 = (px - world.left) / metres, y0 = (py - map::kY0) / metres - from, x1 = (x - world.left) / metres, y1 = (y - map::kY0) / metres - from, dx = x1 - x0, dy = y1 - y0, l2 = dx * dx + dy * dy + 1e-9;
            for (int j = std::max(0, int(std::min(y0, y1) - 1.5)); j <= std::min(high - 1, int(std::max(y0, y1) + 1.5)); ++j) for (int i = std::max(0, int(std::min(x0, x1) - 1.5)); i <= std::min(side - 1, int(std::max(x0, x1) + 1.5)); ++i) {
                const double u = i + 0.5 - x0, v = j + 0.5 - y0, k = std::clamp((u * dx + v * dy) / l2, 0.0, 1.0);
                if (std::hypot(u - k * dx, v - k * dy) <= reach) cells[size_t(j) * size_t(side) + size_t(i)] = 0;
            }
        };
        for (std::string one; std::getline(points, one, ';');) {
            double lon = 0, lat = 0, x, y;
            if (std::sscanf(one.c_str(), "%lf %lf", &lon, &lat) != 2 || map::whose(lon, lat) != world.chart) { n = 0; continue; }
            map::project(world.chart, lon, lat, x, y);
            if (n++) {
                stroke(wide, fine, g.h * 16, by * 16, 500, 0.94, x, y);
                if (great) stroke(large, coarse, coarse, 0, 2000, 0.82, x, y);
            }
            px = x, py = y;
        }
    }

    // A river lies between two squares when the straight line between their centres meets it.
    for (int c = 0; c < int(g.size()); ++c) {
        if (!g.land[size_t(c)]) continue;
        for (int d = 0; d < 4; ++d) {
            int o = g.step(c, d);
            if (o < 0 || !g.land[size_t(o)]) continue;
            bool s = false, l = false;
            for (int i = 0; i <= 32; ++i) {
                double px = (g.x(c) + 0.5 + kDx[d] * i / 32.0) * 16 + bx * 16, py = (g.y(c) + 0.5 + kDy[d] * i / 32.0) * 16;
                int ix = std::clamp(int(px), 0, fine - 1), iy = std::clamp(int(py), 0, g.h * 16 - 1);
                s |= wide[size_t(iy) * size_t(fine) + size_t(ix)] <= near(0.94);    // within a cell or so
                l |= large[size_t((iy + by * 16) / 4) * size_t(coarse) + size_t(ix / 4)] <= near(0.82);
            }
            if (s) g.river[size_t(c)] |= uint8_t(1 << d), g.river[size_t(o)] |= uint8_t(1 << (d ^ 4));
            if (s && l) g.great[size_t(c)] |= uint8_t(1 << d), g.great[size_t(o)] |= uint8_t(1 << (d ^ 4));
        }
    }
}

// The same out of europe.squares, a little file beside the map that `out/squares` makes after every change of it. It says which map it is
// of, and one of another map is not looked at. kSurvey goes up whenever survey(), data/map/rivers_fought_lines.tsv or `home` comes to say something else: "squares --check"
// tells. Then the war is the same with the file and without.
constexpr uint32_t kSurvey = 4;
struct SquaresHead { char magic[8]; uint32_t version, w, h, packed; uint64_t map, dry; };
uint64_t dry(const Ground& g) {                                 // where any country is, whichever: that is all survey() asks of `home`
    uint64_t s = 0;
    for (uint8_t o : g.home) s = (s ^ (o != 0)) * 0x9e3779b97f4a7c15u, s ^= s >> 29;
    return s;
}
// Where every tile is a journey nobody looks at thousands of them: there the file is taken as it is, and without one there are no squares of a further chart.
#ifdef __EMSCRIPTEN__
constexpr bool kTilesFar = true;
#else
constexpr bool kTilesFar = false;
#endif
bool stored(const map::World& world, Ground& g) {
    const bool away = kTilesFar && world.chart;
    const std::string path = world.folder + map::charts[world.chart].name + ".squares";
    std::ifstream f(path, std::ios::binary);
    const std::vector<uint8_t> b = world.chart ? map::readFar(path) : std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {});
    SquaresHead h;
    if (b.size() < sizeof h) return false;
    std::memcpy(&h, b.data(), sizeof h);
    if (std::memcmp(h.magic, "WW2SQRS1", 8) || h.version != kSurvey || int(h.w) != g.w || int(h.h) != g.h || (h.map != world.sum() && !away) || h.dry != dry(g) || h.packed != b.size() - sizeof h) return false;
    const size_t n = g.size();
    std::vector<uint8_t> all(n * 4);
    if (ZSTD_decompress(all.data(), all.size(), b.data() + sizeof h, h.packed) != all.size()) return false;
    size_t at = 0;
    for (auto* v : {&g.land, &g.wood, &g.river, &g.great}) std::copy_n(all.begin() + long(at), n, v->begin()), at += n;
    return true;
}
// Railways: follow each line and link the squares it passes. The net is one of land squares, but a line along the shore or over a causeway also
// passes squares that are mostly water and count as sea. There its kilometres belong to the land square next to them: next by way of land
// of the same country, or along the line itself, never over open water. Where such places lie apart (a spit before a lagoon) the line is laid over
// the land squares between them that touch one another by land. So a line goes on, and two shores are joined only where a line is drawn from one to
// the other: the map's lines have bridges and dams, no ferries (docs/map.md, test_rail).
void layRails(const map::World& world, Ground& g, int bx, int by) {
    constexpr int k = kCell / 1000;
    const int side = int(world.ownerSide);
    const auto rail = world.rail(world.left, map::kY0, world.left + map::kRoot, map::kY0 + map::kRoot);
    struct Km { int c, i; };                                    // a square, and which of its kilometres
    auto at = [&](double x, double y) {
        const int c = g.cellAt(x, y);
        return Km{c, c < 0 ? 0 : std::clamp(int((y - g.y0) / 1000) - g.y(c) * k, 0, k - 1) * k + std::clamp(int((x - g.x0) / 1000) - g.x(c) * k, 0, k - 1)};
    };
    auto owner = [&](int c, int i) { const uint8_t o = world.owner[size_t((g.y(c) + by) * k + i / k) * size_t(side) + size_t((g.x(c) + bx) * k + i % k)]; return o == 255 ? uint8_t(0) : o; };
    auto follow = [&](size_t i, auto&& each) {                  // the line's piece, every 500 m
        const double dx = rail[i + 2] - rail[i], dy = rail[i + 3] - rail[i + 1];
        const int steps = std::max(1, int(std::hypot(dx, dy) / 500));
        for (int s = 0; s <= steps; ++s) each(at(rail[i] + dx * s / steps, rail[i + 1] + dy * s / steps));
    };

    // The wet squares with a line, by kilometre: whether the line passes there, and to which land square the place belongs.
    struct Wet { int cell; bool line[k * k]; int32_t to[k * k]; };
    std::vector<Wet> wet;
    std::vector<int32_t> slot(g.size(), -1);
    for (size_t i = 0; i + 3 < rail.size(); i += 4) follow(i, [&](Km p) {
        if (p.c < 0 || g.land[size_t(p.c)]) return;
        int32_t& s = slot[size_t(p.c)];
        if (s < 0) { s = int32_t(wet.size()), wet.push_back({p.c, {}, {}}); std::fill(std::begin(wet.back().to), std::end(wet.back().to), -1); }
        wet[size_t(s)].line[p.i] = true;
    });
    for (bool more = true; more;) {                             // a kilometre further each time; the lower number where two are as near
        more = false;
        const std::vector<Wet> was = wet;
        for (auto& w : wet) for (int i = 0; i < k * k; ++i) {
            const uint8_t mine = owner(w.cell, i);
            if (w.to[i] >= 0 || (!mine && !w.line[i])) continue;
            int best = -1;
            for (int d = 0; d < 8; ++d) {
                const int x = i % k + kDx[d], y = i / k + kDy[d], ox = x < 0 ? -1 : x >= k, oy = y < 0 ? -1 : y >= k, qx = g.x(w.cell) + ox, qy = g.y(w.cell) + oy;
                if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
                const int q = qy * g.w + qx, j = (y - oy * k) * k + x - ox * k;
                const uint8_t his = owner(q, j);
                int to = -1;
                if (g.land[size_t(q)]) to = his && his == g.home[size_t(q)] ? q : -1;
                else if (slot[size_t(q)] >= 0) to = was[size_t(slot[size_t(q)])].to[j];
                if (to >= 0 && (!mine || mine == g.home[size_t(to)]) && (best < 0 || to < best)) best = to;
            }
            if (best >= 0) w.to[i] = best, more = true;
        }
    }

    auto link = [&](int a, int b) {
        const int d = g.direction(a, b);
        g.rail[size_t(a)] |= uint8_t(1 << d), g.rail[size_t(b)] |= uint8_t(1 << (d ^ 4));
    };
    auto touch = [&](int a, int b) {                            // two neighbours of one country: whether its land goes on from one to the other
        const uint8_t n = g.home[size_t(a)];
        if (!g.land[size_t(b)] || g.home[size_t(b)] != n) return false;
        const int dx = (g.x(b) - g.x(a)) * k, dy = (g.y(b) - g.y(a)) * k;
        for (int i = 0; i < k * k; ++i) if (owner(a, i) == n) for (int d = 0; d < 8; ++d) if (const int x = i % k + kDx[d] - dx, y = i / k + kDy[d] - dy; x >= 0 && y >= 0 && x < k && y < k && owner(b, y * k + x) == n) return true;
        return false;
    };
    auto round = [&](int a, int b) {                            // the shortest way over land, no more than two squares longer than the straight one
        const int most = g.apart(a, b) + 2;
        std::vector<std::pair<int, int>> way{{a, -1}};          // a square, and where in this list the one before it is
        std::vector<int> seen{a};
        for (size_t i = 0, end = 1, step = 0; int(step) < most; ++step, end = way.size()) for (; i < end; ++i) for (int d = 0; d < 8; ++d) {
            const int q = g.step(way[i].first, d);
            if (q < 0 || g.apart(q, b) > most || std::find(seen.begin(), seen.end(), q) != seen.end() || !touch(way[i].first, q)) continue;
            way.push_back({q, int(i)}), seen.push_back(q);
            if (q != b) continue;
            for (int j = int(way.size()) - 1; way[size_t(j)].second >= 0; j = way[size_t(j)].second) link(way[size_t(way[size_t(j)].second)].first, way[size_t(j)].first);
            return;
        }
    };
    for (size_t i = 0; i + 3 < rail.size(); i += 4) {
        int last = -1;
        follow(i, [&](Km p) {
            const int c = p.c < 0 || g.land[size_t(p.c)] ? p.c : wet[size_t(slot[size_t(p.c)])].to[p.i];
            if (c >= 0 && last >= 0 && c != last) g.apart(c, last) == 1 ? link(last, c) : round(last, c);
            last = c;
        });
    }
}
}  // namespace

// What the south asks for beyond Europe's rules: data/world/roads, wells and ports .tsv.
static void desert(const map::World& world, Ground& g) {
    std::vector<uint8_t> in(g.size(), 0);
    bool any = false;
    for (int c : g.landCells) if (world.inSouth(g.mapX(c), g.mapY(c))) in[size_t(c)] = 1, any = true;
    if (!any) return;
    auto at = [&](const std::string& lon, const std::string& lat) { double x, y; map::project(std::atof(lon.c_str()), std::atof(lat.c_str()), x, y); return g.cellAt(x, y); };
    auto shore = [&](int c) {                                   // the land by it, for a point just off the coast
        if (c < 0 || g.land[size_t(c)]) return c;
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) return q;
        return -1;
    };
    // Kilometres to water: from rivers, towns and wells outwards. A poor well counts as one that lies a day further off.
    std::vector<int> far(g.size(), 9999);
    std::vector<std::vector<int>> ring(256);
    auto well = [&](int c, int km) { if (c >= 0 && g.land[size_t(c)] && km < far[size_t(c)]) far[size_t(c)] = km, ring[size_t(km)].push_back(c); };
    for (int c : g.landCells) if (!in[size_t(c)] || g.river[size_t(c)]) well(c, 0);
    for (auto& t : g.cities) well(t.cell, 0);
    for (auto& p : world.places) if (p.people >= 1500 && world.inSouth(p.x, p.y)) well(shore(g.cellAt(p.x, p.y)), 0);
    for (auto& w : rows("data/world/wells.tsv")) if (w["water"] != "none" && w["kind"] != "salt") well(shore(at(w["lon"], w["lat"])), w["water"] == "little" ? 25 : 0);
    for (int k = 0; k < 256; ++k) for (size_t i = 0; i < ring[size_t(k)].size(); ++i) {
        const int c = ring[size_t(k)][i];
        if (far[size_t(c)] != k) continue;
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d), v = k + (d & 1 ? 11 : 8); q >= 0 && v < 256 && g.land[size_t(q)] && v < far[size_t(q)]) far[size_t(q)] = v, ring[size_t(v)].push_back(q);
    }
    g.dry.assign(g.size(), 0), g.desert = in;
    // Roads, per cent as elsewhere: open desert, fields along rivers and round towns, then what is built. A metalled road that has all its traffic to itself carries further than Europe's.
    for (int c : g.landCells) if (in[size_t(c)]) g.dry[size_t(c)] = uint8_t(std::min(255, far[size_t(c)])), g.road[size_t(c)] = far[size_t(c)] < 9 ? 45 : 20;
    g.lorries.assign(g.size(), 0);
    for (int c : g.landCells) if (in[size_t(c)]) g.lorries[size_t(c)] = far[size_t(c)] < 9 ? 500 : 60;        // tons a day. Ours, as the classes below where the table has no figure
    for (auto& w : rows("data/world/roads.tsv")) {
        if (std::atoi(w["opened"].c_str()) > 1939) continue;
        const uint8_t good = w["surface"] == "metalled" ? 180 : w["surface"] == "gravel" ? 90 : 60;
        const uint16_t tons = uint16_t(std::atoi(w["tons_day"].c_str()) > 0 ? std::atoi(w["tons_day"].c_str()) : good == 180 ? 1500 : good == 90 ? 800 : 250);
        std::istringstream points(w["points"]);
        int last = -1;
        double px = 0, py = 0;
        for (std::string one; std::getline(points, one, ';');) {
            double lon = 0, lat = 0, x, y;
            if (std::sscanf(one.c_str(), "%lf %lf", &lon, &lat) != 2) continue;
            map::project(lon, lat, x, y);
            const int n = last < 0 ? 0 : std::max(1, int(std::hypot(x - px, y - py) / 1000));
            for (int k = last < 0 ? 0 : 1; k <= n; ++k) {
                const double u = n ? double(k) / n : 1;
                const int c = g.cellAt(px + (x - px) * u, py + (y - py) * u);
                auto pave = [&](int q) { if (q >= 0 && g.land[size_t(q)] && in[size_t(q)]) g.road[size_t(q)] = std::max(g.road[size_t(q)], good), g.lorries[size_t(q)] = std::max(g.lorries[size_t(q)], tons); };
                pave(c);
                if (c >= 0 && !g.land[size_t(c)]) for (int d = 0; d < 8; ++d) pave(g.step(c, d));        // between two towns on a bay it follows the shore
                if (c >= 0) for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && !g.land[size_t(q)]) for (int e = 0; e < 8; e += 2) if (const int o = g.step(q, e); o >= 0 && o != c && g.apart(o, c) == 1) pave(o);
            }
            px = x, py = y, last = 1;
        }
    }
    // A town a square away from the great road has its street to it.
    std::vector<int> towns;
    for (auto& t : g.cities) towns.push_back(t.cell);
    for (auto& p : world.places) if (world.inSouth(p.x, p.y)) towns.push_back(shore(g.cellAt(p.x, p.y)));
    std::vector<std::pair<int, int>> streets;
    for (int c : towns) if (c >= 0 && in[size_t(c)] && g.road[size_t(c)] < 50) {
        int best = -1;
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && in[size_t(q)] && g.road[size_t(q)] >= 50 && (best < 0 || g.road[size_t(q)] > g.road[size_t(best)])) best = q;
        if (best >= 0) streets.push_back({c, best});
    }
    for (auto [c, q] : streets) g.road[size_t(c)] = g.road[size_t(q)], g.lorries[size_t(c)] = g.lorries[size_t(q)];
    for (auto& p : world.places) if (world.inSouth(p.x, p.y)) if (const int c = shore(g.cellAt(p.x, p.y)); c >= 0 && in[size_t(c)]) g.spots.push_back({c, p.name});
    for (auto& w : rows("data/world/wells.tsv")) if (const int c = shore(at(w["lon"], w["lat"])); c >= 0 && std::none_of(g.spots.begin(), g.spots.end(), [&](auto& s) { return s.first == c || s.second == w["name"]; })) g.spots.push_back({c, w["name"]});
    for (auto& w : rows("data/world/ports.tsv")) if (const int c = shore(at(w["lon"], w["lat"])); c >= 0) g.harbours.push_back({c, std::atoi(w["tons_day_war"].c_str()), w["base"]});
}

bool writeSquares(const map::World& world, const Ground& g) {
    std::vector<uint8_t> all, z;
    for (auto* v : {&g.land, &g.wood, &g.river, &g.great}) all.insert(all.end(), v->begin(), v->end());
    z.resize(ZSTD_compressBound(all.size())), z.resize(ZSTD_compress(z.data(), z.size(), all.data(), all.size(), 19));
    const SquaresHead h{{'W', 'W', '2', 'S', 'Q', 'R', 'S', '1'}, kSurvey, uint32_t(g.w), uint32_t(g.h), uint32_t(z.size()), world.sum(), dry(g)};
    const std::string path = world.folder + map::charts[world.chart].name + ".squares";
    std::ofstream f(path + ".new", std::ios::binary);
    f.write(reinterpret_cast<const char*>(&h), sizeof h), f.write(reinterpret_cast<const char*>(z.data()), long(z.size())), f.close();
    std::error_code e;
    if (f) std::filesystem::rename(path + ".new", path, e);         // over the older one, on every system
    return f && !e;
}

std::shared_ptr<Ground> readGround(map::World& world, std::string& error, bool afresh, bool north) {
    auto g = std::make_shared<Ground>();
    const size_t added = north && map::ball::southern && world.globe && !world.chart ? world.globe->south.size() : 0;
    auto held = [&](size_t i) { return i < added && world.globe->south[i] != 65535 ? uint8_t(255) : world.owner[i]; };        // whose a kilometre is
    // The part of the map with land on it, in whole squares counted from the map's corner.
    const int side = int(world.ownerSide), k = kCell / 1000;
    int lx = side, ly = side, hx = 0, hy = 0;
    for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
        uint8_t o = held(size_t(y) * size_t(side) + size_t(x));
        if (o && o != 255) lx = std::min(lx, x), hx = std::max(hx, x), ly = std::min(ly, y), hy = std::max(hy, y);
    }
    if (hx <= lx) { error = "the map has no countries"; return nullptr; }
    int bx = std::max(0, lx / k - 1), by = std::max(0, ly / k - 1);
    if (!added && map::ball::southern && world.globe && !world.chart) {         // the corner of the ground before the south came, and this one whole zones of the air away from it
        int ox = side, oy = side, ex = 0, ey = 0;
        for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
            const size_t i = size_t(y) * size_t(side) + size_t(x);
            if (const uint8_t o = world.owner[i]; o && o != 255 && (i >= world.globe->south.size() || world.globe->south[i] == 65535)) ox = std::min(ox, x), ex = std::max(ex, x), oy = std::min(oy, y), ey = std::max(ey, y);
        }
        const int cx = std::max(0, ox / k - 1), cy = std::max(0, oy / k - 1);
        while (bx > 0 && (cx - bx) % kZone) --bx;
        while (by > 0 && (cy - by) % kZone) --by;
        g->oldX = cx - bx, g->oldY = cy - by, g->oldW = std::min(ex / k + 2, side / k) - cx, g->oldH = std::min(ey / k + 2, side / k) - cy;
    }
    g->w = std::min(hx / k + 2, side / k) - bx, g->h = std::min(hy / k + 2, side / k) - by;
    g->x0 = world.left + bx * double(kCell), g->y0 = map::kY0 + by * double(kCell);
    const size_t n = size_t(g->w) * size_t(g->h);
    g->land.assign(n, 0), g->wood.assign(n, 0), g->river.assign(n, 0), g->great.assign(n, 0), g->rail.assign(n, 0);
    g->home.assign(n, 0), g->fort.assign(n, 0), g->road.assign(n, 0), g->city.assign(n, -1);

    // Country: the one with the most land in the square.
    for (int y = 0; y < g->h; ++y) for (int x = 0; x < g->w; ++x) {
        int votes[256] = {}, best = 0;
        for (int j = 0; j < k; ++j) for (int i = 0; i < k; ++i) ++votes[held(size_t((y + by) * k + j) * size_t(side) + size_t((x + bx) * k + i))];
        for (int c = 1; c < 255; ++c) if (votes[c] > votes[best] || !best) if (votes[c] > 0) best = c;
        g->home[size_t(y * g->w + x)] = votes[best] >= k * k / 5 && best < kNations ? uint8_t(best) : 0;
    }

    if (afresh || !stored(world, *g)) {
        if (kTilesFar && world.chart) return error = std::string(map::charts[world.chart].name) + ".squares is missing, or of another program", nullptr;
        survey(world, *g, bx, by);
    }
    for (int c = 0; c < int(n); ++c) if (g->land[size_t(c)]) g->landCells.push_back(c);
    g->round();

    layRails(world, *g, bx, by);
    g->mass.assign(n, 0);
    {
        uint16_t next = 0;
        std::vector<int> queue;
        for (int c0 : g->landCells) if (!g->mass[size_t(c0)] && next < 65535) {
            g->mass[size_t(c0)] = ++next, queue.assign(1, c0);
            for (size_t i = 0; i < queue.size(); ++i) for (int d = 0; d < 8; ++d) if (const int q = g->step(queue[i], d); q >= 0 && g->land[size_t(q)] && !g->mass[size_t(q)]) g->mass[size_t(q)] = next, queue.push_back(q);
        }
    }

    // Roads: per cent of western Europe's. Invented, but in the order contemporaries gave them.
    std::map<std::string, int> roads = {{"Soviet Union", 50}, {"Poland", 72}, {"Romania", 60}, {"Lithuania", 65}, {"Latvia", 68}, {"Estonia", 68}, {"Finland", 60}, {"Slovakia", 72},
        {"Hungary", 75}, {"Yugoslavia", 55}, {"Bulgaria", 55}, {"Greece", 50}, {"Turkey", 40}, {"Albania", 35}, {"Spain", 65}, {"Portugal", 65}, {"Norway", 65}, {"Sweden", 80}, {"Italy", 90}};
    int quality[256];
    std::fill(std::begin(quality), std::end(quality), 100);
    for (auto& c : world.countries) if (auto it = roads.find(c.name); it != roads.end()) quality[c.id] = it->second;
    for (int c : g->landCells) g->road[size_t(c)] = uint8_t(quality[g->home[size_t(c)]]);
    g->area.assign(n, 0);                                       // the area with most of the square
    if (!world.areas.empty()) for (int c : g->landCells) {
        std::map<uint8_t, int> votes;
        for (int y = 0; y < 8; ++y) for (int x = 0; x < 8; ++x) if (const uint8_t a = world.areaAt(g->mapX(c) + (x - 3.5) * 1000, g->mapY(c) + (y - 3.5) * 1000); a && a != 255) ++votes[a];
        int best = 0;
        for (auto& [a, k] : votes) if (k > best) best = k, g->area[size_t(c)] = a;
    }

    // Towns of more than 40,000 people today. Where the size in 1939 matters it is set in data/campaign/cities.tsv.
    std::vector<const std::remove_reference_t<decltype(world.places[0])>*> towns;
    for (auto& p : world.places) {
        if (p.people < 40000 && !p.capital) continue;
        int c = g->cellAt(p.x, p.y);
        if (c < 0) continue;
        if (!g->land[size_t(c)]) {                              // a harbour whose square is mostly water
            for (int d = 0; d < 8; ++d) if (int o = g->step(c, d); o >= 0 && g->land[size_t(o)] && g->home[size_t(o)] == p.owner) { c = o; break; }
            if (!g->land[size_t(c)]) continue;
        }
        if (g->city[size_t(c)] >= 0) continue;                  // the list has the greater one first
        bool suburb = false;                                    // part of a much larger city by now, a village then
        for (int d = 0; d < 8; ++d) if (int o = g->step(c, d); o >= 0 && g->city[size_t(o)] >= 0) suburb |= g->cities[size_t(g->city[size_t(o)])].people > 4 * int(p.people / 1000);
        if (suburb) continue;
        // A square on a border goes to the country of the town in it, not to whoever has more of its fields: Beuthen would be Polish.
        if (p.owner && g->home[size_t(c)] != p.owner) for (int d = 0; d < 8; ++d) if (int o = g->step(c, d); o >= 0 && g->home[size_t(o)] == p.owner) { g->home[size_t(c)] = p.owner; break; }
        g->city[size_t(c)] = int16_t(g->cities.size());
        // The map gives every place within 4 km of a town that town's people (people39 in tools/map/vectors.py): Ougrée has as many as Liège to the last man. The greater name comes first in the list.
        // Not always to the last man, for the town itself may have its number from another table: "Cut off the enemy at Amby" was Maastricht.
        const bool twin = std::any_of(g->cities.begin(), g->cities.end(), [&](const City& o) { return !o.suburb && o.people == int(p.people / 1000) && g->apart(o.cell, c) <= 1; })
            || std::any_of(towns.begin(), towns.end(), [&](const auto* o) { return std::hypot(o->x - p.x, o->y - p.y) < 4200 && std::abs(int64_t(o->people) - int64_t(p.people)) * 10 <= int64_t(o->people); });
        if (!twin) towns.push_back(&p);
        g->cities.push_back({p.name, c, int(p.people / 1000), p.owner, p.capital != 0});
        g->cities.back().suburb = twin;
    }
    if (!added && !world.chart) desert(world, *g);
    if (world.chart) {                                          // whose it is stands in the globe's table and is asked there once a war begins; until then `home` has the picture's numbers
        g->earth16.assign(n, 0);
        for (int c : g->landCells) {
            std::map<uint16_t, int> votes;
            for (int y = 0; y < k; ++y) for (int x = 0; x < k; ++x) if (const uint16_t a = world.areaKm((g->x(c) + bx) * k + x, (g->y(c) + by) * k + y)) ++votes[a];
            int most = 0;
            for (auto& [a, v] : votes) if (v > most) most = v, g->earth16[size_t(c)] = a;
        }
    }
    if (g->south()) {
        g->part.assign(n, 0);
        for (int c : g->landCells) {
            double lon, lat;
            map::unproject(g->mapX(c), g->mapY(c), lon, lat);
            if (lon < 32.3 && (lat < 35.95 || (lon > -1.5 && lon < 12 && lat < 37.6))) g->part[size_t(c)] = 2;         // Suez; the Strait of Gibraltar; the coast of Algeria and Tunisia
            else if (lat > 43.8 || (lon < 26 && lat >= 35.95)) g->part[size_t(c)] = 1;                                // the Dardanelles; the Caucasus
        }
    }
    for (auto& b : world.bases) if (!b.port) if (const int c = g->cellAt(b.x, b.y); c >= 0 && g->land[size_t(c)]) g->fields.push_back({c, int16_t(std::clamp(b.size, 1, 5)), b.name});
    return g;
}

std::shared_ptr<Ground> beside(const Ground& e, const Ground& o, int* lost) {
    auto g = std::make_shared<Ground>(e);
    const int W = e.w, first = (e.h + Ground::kGap + kZone - 1) / kZone * kZone;            // whole zones of the air away from it
    // Of a wider chart the window with the most land, zone by zone.
    int from = 0, most = -1, all = 0;
    std::vector<int> land(size_t(o.w), 0);
    for (int c : o.landCells) ++land[size_t(o.x(c))], ++all;
    for (int x = 0; x == 0 || x + W <= o.w; x += kZone) {
        int n = 0;
        for (int i = x; i < std::min(o.w, x + W); ++i) n += land[size_t(i)];
        if (n > most) most = n, from = x;
    }
    if (lost) *lost = all - most;
    const int many = std::min(W, o.w - from);
    auto at = [&](int c) { const int x = o.x(c) - from; return c < 0 || x < 0 || x >= many ? -1 : (first + o.y(c)) * W + x; };
    g->h = first + o.h;
    const size_t n = size_t(W) * size_t(g->h);
    auto lay = [&](auto& to, const auto& of, auto none) {
        if (to.empty() && of.empty()) return;                   // neither chart has it
        if (to.empty()) to.assign(e.size(), none);
        to.resize(n, none);
        if (!of.empty()) for (int y = 0; y < o.h; ++y) std::copy_n(of.begin() + long(y) * o.w + from, many, to.begin() + long(first + y) * W);
    };
    lay(g->land, o.land, uint8_t(0)), lay(g->wood, o.wood, uint8_t(0)), lay(g->river, o.river, uint8_t(0)), lay(g->great, o.great, uint8_t(0)), lay(g->rail, o.rail, uint8_t(0)), lay(g->home, o.home, uint8_t(0));
    lay(g->fort, o.fort, uint8_t(0)), lay(g->road, o.road, uint8_t(0)), lay(g->dry, o.dry, uint8_t(0)), lay(g->desert, o.desert, uint8_t(0)), lay(g->lorries, o.lorries, uint16_t(0)), lay(g->metalled, o.metalled, uint8_t(0));
    lay(g->hard, o.hard, uint8_t(0)), lay(g->earth, o.earth, uint8_t(0)), lay(g->pact, std::vector<uint8_t>{}, uint8_t(0)), lay(g->area, std::vector<uint8_t>{}, uint8_t(0)), lay(g->part, std::vector<uint8_t>{}, uint8_t(0));
    lay(g->earth16, o.earth16, uint16_t(0)), lay(g->mass, o.mass, uint16_t(0)), lay(g->city, o.city, int16_t(-1));
    // Land that hangs together on the one chart never hangs together with the other's; and its towns stand behind Europe's in the list.
    const uint16_t masses = e.mass.empty() ? uint16_t(0) : *std::max_element(e.mass.begin(), e.mass.end());
    std::vector<int> town(o.cities.size(), -1);
    for (size_t i = 0; i < o.cities.size(); ++i) if (City q = o.cities[i]; (q.cell = at(q.cell)) >= 0) town[i] = int(g->cities.size()), g->cities.push_back(std::move(q));
    for (size_t c = size_t(first) * size_t(W); c < n; ++c) {
        if (!g->mass.empty() && g->mass[c]) g->mass[c] = uint16_t(g->mass[c] + masses);
        if (g->city[c] >= 0) g->city[c] = int16_t(town[size_t(g->city[c])]);
    }
    for (int c : o.landCells) if (const int q = at(c); q >= 0) g->landCells.push_back(q);
    for (Ground::Harbour q : o.harbours) if ((q.cell = at(q.cell)) >= 0) g->harbours.push_back(std::move(q));
    for (auto [c, name] : o.spots) if (const int q = at(c); q >= 0) g->spots.push_back({q, name});
    for (Field q : o.fields) if ((q.cell = at(q.cell)) >= 0) g->fields.push_back(std::move(q));
    for (Ground::Works q : o.works) { for (int32_t& c : q.cells) c = at(c); std::erase(q.cells, -1); if (!q.cells.empty()) g->works.push_back(std::move(q)); }
    g->sheets = {{0, e.h, e.x0, e.y0}, {first, o.h, o.x0 + from * double(kCell), o.y0}};
    g->round();
    return g;
}

}  // namespace campaign
