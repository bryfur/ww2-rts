// The campaign's squares, made from the map: what covers the land, where rivers must be crossed, how the railways run.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <thread>
#include <zstd.h>

namespace campaign {

int Ground::cellAt(double mx, double my) const {
    int cx = int(std::floor((mx - x0) / kCell)), cy = int(std::floor((my - y0) / kCell));
    return cx < 0 || cy < 0 || cx >= w || cy >= h ? -1 : cy * w + cx;
}
int Ground::step(int c, int d) const {
    int nx = x(c) + kDx[d], ny = y(c) + kDy[d];
    return nx < 0 || ny < 0 || nx >= w || ny >= h ? -1 : ny * w + nx;
}
int Ground::apart(int a, int b) const { return std::max(std::abs(x(a) - x(b)), std::abs(y(a) - y(b))); }
double Ground::metres(int a, int b) const { return std::hypot(x(a) - x(b), y(a) - y(b)) * kCell; }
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
// What only the tiles know: `land`, `wood`, `river` and `great`. Some five thousand of them have to be read for it.
void survey(map::World& world, Ground& g, int bx, int by) {
    // Cover and relief from tiles with cells of 1 km (level 5); rivers from distances to them in cells of 500 m (level 6),
    // which show rivers of Natural Earth's ranks 1 to 8, and of 2 km (level 4), ranks 1 to 6: the great ones.
    const int fine = 16384, coarse = 4096;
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
                s |= wide[size_t(iy) * size_t(fine) + size_t(ix)] <= 30;            // within a cell or so
                l |= large[size_t((iy + by * 16) / 4) * size_t(coarse) + size_t(ix / 4)] <= 26;
            }
            if (s) g.river[size_t(c)] |= uint8_t(1 << d), g.river[size_t(o)] |= uint8_t(1 << (d ^ 4));
            if (s && l) g.great[size_t(c)] |= uint8_t(1 << d), g.great[size_t(o)] |= uint8_t(1 << (d ^ 4));
        }
    }
}

// The same out of europe.squares, a little file beside the map that `out/squares` makes after every change of it. It says which map it is
// of, and one of another map is not looked at. kSurvey goes up whenever survey() or `home` comes to say something else: "squares --check"
// tells. Then the war is the same with the file and without.
constexpr uint32_t kSurvey = 2;
struct SquaresHead { char magic[8]; uint32_t version, w, h, packed; uint64_t map, dry; };
uint64_t dry(const Ground& g) {                                 // where any country is, whichever: that is all survey() asks of `home`
    uint64_t s = 0;
    for (uint8_t o : g.home) s = (s ^ (o != 0)) * 0x9e3779b97f4a7c15u, s ^= s >> 29;
    return s;
}
bool stored(const map::World& world, Ground& g) {
    std::ifstream f(world.folder + "europe.squares", std::ios::binary);
    const std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), {});
    SquaresHead h;
    if (b.size() < sizeof h) return false;
    std::memcpy(&h, b.data(), sizeof h);
    if (std::memcmp(h.magic, "WW2SQRS1", 8) || h.version != kSurvey || int(h.w) != g.w || int(h.h) != g.h || h.map != world.sum() || h.dry != dry(g) || h.packed != b.size() - sizeof h) return false;
    const size_t n = g.size();
    std::vector<uint8_t> all(n * 4);
    if (ZSTD_decompress(all.data(), all.size(), b.data() + sizeof h, h.packed) != all.size()) return false;
    size_t at = 0;
    for (auto* v : {&g.land, &g.wood, &g.river, &g.great}) std::copy_n(all.begin() + long(at), n, v->begin()), at += n;
    return true;
}
}  // namespace

bool writeSquares(const map::World& world, const Ground& g) {
    std::vector<uint8_t> all, z;
    for (auto* v : {&g.land, &g.wood, &g.river, &g.great}) all.insert(all.end(), v->begin(), v->end());
    z.resize(ZSTD_compressBound(all.size())), z.resize(ZSTD_compress(z.data(), z.size(), all.data(), all.size(), 19));
    const SquaresHead h{{'W', 'W', '2', 'S', 'Q', 'R', 'S', '1'}, kSurvey, uint32_t(g.w), uint32_t(g.h), uint32_t(z.size()), world.sum(), dry(g)};
    const std::string path = world.folder + "europe.squares";
    std::ofstream f(path + ".new", std::ios::binary);
    f.write(reinterpret_cast<const char*>(&h), sizeof h), f.write(reinterpret_cast<const char*>(z.data()), long(z.size())), f.close();
    return f && !std::rename((path + ".new").c_str(), path.c_str());
}

std::shared_ptr<Ground> readGround(map::World& world, std::string& error, bool afresh) {
    auto g = std::make_shared<Ground>();
    // The part of the map with land on it, in whole squares counted from the map's corner.
    const int side = int(world.ownerSide), k = kCell / 1000;
    int lx = side, ly = side, hx = 0, hy = 0;
    for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
        uint8_t o = world.owner[size_t(y) * size_t(side) + size_t(x)];
        if (o && o != 255) lx = std::min(lx, x), hx = std::max(hx, x), ly = std::min(ly, y), hy = std::max(hy, y);
    }
    if (hx <= lx) { error = "the map has no countries"; return nullptr; }
    const int bx = std::max(0, lx / k - 1), by = std::max(0, ly / k - 1);
    g->w = std::min(hx / k + 2, side / k) - bx, g->h = std::min(hy / k + 2, side / k) - by;
    g->x0 = map::kX0 + bx * double(kCell), g->y0 = map::kY0 + by * double(kCell);
    const size_t n = size_t(g->w) * size_t(g->h);
    g->land.assign(n, 0), g->wood.assign(n, 0), g->river.assign(n, 0), g->great.assign(n, 0), g->rail.assign(n, 0);
    g->home.assign(n, 0), g->fort.assign(n, 0), g->road.assign(n, 0), g->city.assign(n, -1);

    // Country: the one with the most land in the square.
    for (int y = 0; y < g->h; ++y) for (int x = 0; x < g->w; ++x) {
        int votes[256] = {}, best = 0;
        for (int j = 0; j < k; ++j) for (int i = 0; i < k; ++i) ++votes[world.owner[size_t((y + by) * k + j) * size_t(side) + size_t((x + bx) * k + i)]];
        for (int c = 1; c < 255; ++c) if (votes[c] > votes[best] || !best) if (votes[c] > 0) best = c;
        g->home[size_t(y * g->w + x)] = votes[best] >= k * k / 5 && best < kNations ? uint8_t(best) : 0;
    }

    if (afresh || !stored(world, *g)) survey(world, *g, bx, by);
    for (int c = 0; c < int(n); ++c) if (g->land[size_t(c)]) g->landCells.push_back(c);

    // Railways: follow each line and link the squares it passes.
    auto rail = world.rail(map::kX0, map::kY0, map::kX0 + map::kRoot, map::kY0 + map::kRoot);
    for (size_t i = 0; i + 3 < rail.size(); i += 4) {
        double dx = rail[i + 2] - rail[i], dy = rail[i + 3] - rail[i + 1];
        int steps = std::max(1, int(std::hypot(dx, dy) / 500)), last = -1;
        for (int s = 0; s <= steps; ++s) {
            int c = g->cellAt(rail[i] + dx * s / steps, rail[i + 1] + dy * s / steps);
            if (c < 0 || !g->land[size_t(c)]) { last = -1; continue; }
            if (last >= 0 && c != last && g->apart(c, last) == 1) {
                int d = g->direction(last, c);
                g->rail[size_t(last)] |= uint8_t(1 << d), g->rail[size_t(c)] |= uint8_t(1 << (d ^ 4));
            }
            last = c;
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
        g->cities.push_back({p.name, c, int(p.people / 1000), p.owner, p.capital != 0});
    }
    for (auto& b : world.bases) if (!b.port) if (const int c = g->cellAt(b.x, b.y); c >= 0 && g->land[size_t(c)]) g->fields.push_back({c, int16_t(std::clamp(b.size, 1, 5)), b.name});
    return g;
}

}  // namespace campaign
