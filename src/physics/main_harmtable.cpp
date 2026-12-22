// Of the houses in a cell of 64 m, how many are ruins after so many hits of each of sim::Torn's kinds: over real cells of the map, by direct harm alone, without fire.
// Battle::ruin() in src/sim/torn.cpp is a curve through these numbers. They follow from strengthOf() in harm.cpp, which is set by eye: a table of ours, not of history.
//   WW2_DATA=... out/harmtable
#include "physics/harm.hpp"
#include "physics/mark.hpp"
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <memory>
#include <string>
using namespace physics;
static bool house(map::ThingKind k) { return !map::kindInfo(k).plant && map::footprint(k).x > 0 && strengthOf(k) >= 2.5f && strengthOf(k) < 100; }
int main() {
    std::string d = std::getenv("WW2_DATA"), e; map::World w; if (!w.open(d + "/europe.map", d + "/europe.vec", e)) return puts(e.c_str()), 1;
    const double side = map::tileSize(map::kThings);
    struct Place { const char* name; double lon, lat, reach; float least, most; };      // which houses make the cell: strength of the middle one
    for (const Place& p : {Place{"villages around Mokra", 18.88, 50.95, 9000, 2.4f, 2.6f}, Place{"Czestochowa, town houses and blocks", 19.12, 50.81, 2500, 4.9f, 30}, Place{"Warsaw, blocks", 21.012, 52.235, 1800, 11, 30}}) {
        double x, y; map::project(p.lon, p.lat, x, y);
        std::map<uint64_t, std::vector<map::Thing>> tiles;
        for (double v = y - p.reach - side; v <= y + p.reach + side; v += side) for (double u = x - p.reach - side; u <= x + p.reach + side; u += side) {
            const uint64_t k = Harm::key(u, v); if (tiles.count(k)) continue;
            auto t = std::make_unique<map::Tile>(); w.load(map::kThings, uint32_t(k), uint32_t(k >> 32), *t); tiles[k] = std::move(t->things);
        }
        struct H { double x, y; float s; };
        std::map<std::pair<int, int>, std::vector<H>> cells;
        for (auto& [k, l] : tiles) for (auto& t : l) if (const auto q = map::kindOf(t); house(q)) {
            const double u = map::kX0 + double(uint32_t(k)) * side + t.x * side / 65535, v = map::kY0 + double(k >> 32) * side + t.y * side / 65535;
            if (std::fabs(u - x) < p.reach && std::fabs(v - y) < p.reach) cells[{cellOf(u, false), cellOf(v, true)}].push_back({u, v, strengthOf(q)});
        }
        std::vector<std::pair<std::pair<int, int>, std::vector<H>>> use;
        double houses = 0;
        for (auto& [c, h] : cells) { if (h.size() < 2) continue; std::vector<float> s; for (auto& q : h) s.push_back(q.s); std::nth_element(s.begin(), s.begin() + long(s.size() / 2), s.end()); if (s[s.size() / 2] >= p.least && s[s.size() / 2] <= p.most) use.push_back({c, h}); }
        const size_t step = std::max<size_t>(1, use.size() / 300); std::vector<std::pair<std::pair<int, int>, std::vector<H>>> some; for (size_t i = 0; i < use.size(); i += step) some.push_back(use[i]), houses += double(use[i].second.size());
        printf("\n%s: %zu cells of %zu, %.1f houses each\n", p.name, some.size(), use.size(), houses / double(some.size()));
        auto load = [&](uint32_t a, uint32_t b) { const auto it = tiles.find(uint64_t(b) << 32 | a); return Harm::Land(it == tiles.end() ? std::vector<map::Thing>{} : it->second); };
        const int ns[] = {1, 2, 5, 10, 20, 50, 100, 200};
        Harm harm;
        for (int around = 0; around < 2; ++around) for (int kind = 0; kind < 4; ++kind) {
            std::vector<float> share[8];
            for (auto& [c, h] : some) {
                harm.clear(); int had = 0;
                for (int k = 0; k < 8; ++k) {
                    for (; had < ns[k]; ++had) for (int j = -around; j <= around; ++j) for (int i = -around; i <= around; ++i) {
                        Mark m; m.cx = c.first + i, m.cy = c.second + j, m.kind = uint8_t(kind), m.n = uint16_t(had); Strike to[5]; const int n = strikesOf(m, to);
                        for (int q = 0; q < n; ++q) harm.burst({1, to[q].x, to[q].y, to[q].kilos, idOf(m) + uint32_t(q) * 7919});
                    }
                    harm.step(2, load, true);
                    int down = 0; for (auto& b : harm.all()) if (b.state & Ruin && house(map::kindOf(b.thing)) && cellOf(b.x, false) == c.first && cellOf(b.y, true) == c.second) ++down;
                    share[k].push_back(std::min(1.0f, float(down) / float(h.size())));       // one on the very edge may be counted here and there
                }
            }
            printf("%s %-6s", around ? "with its 8 neighbours" : "that cell alone      ", (const char*[]){"Light", "Heavy", "Huge", "Load"}[kind]);
            for (auto& s : share) { double m = 0, v = 0; for (float f : s) m += double(f); m /= double(s.size()); for (float f : s) v += (double(f) - m) * (double(f) - m); printf("  %.2f+-%.2f", m, std::sqrt(v / double(s.size()))); }
            puts(""); fflush(stdout);
        }
    }
}
