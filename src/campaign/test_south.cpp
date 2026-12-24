// The land south of 34 N: without it the ground is the one of before, square by square; with it the desert has roads, water and harbours, and the wars reach it. Seconds.
//   test_south DIR_WITH [DIR_BEFORE]
#include "campaign.hpp"
#include "map/world.hpp"
#include "navy/water.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
using namespace campaign;

int main(int argc, char** argv) {
    const std::string with = argc > 1 ? argv[1] : std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    int bad = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s %s\n", ok ? "ok    " : "FAULT:", what.c_str()), bad += !ok; };
    std::string error;
    map::World world;
    if (!world.open(with + "/europe.map", with + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!map::ball::southern) return puts("this map has no south: nothing to test"), 0;
    const auto t0 = std::chrono::steady_clock::now();
    auto g = readGround(world, error), n = readGround(world, error, false, true);
    if (!g || !n) return puts("no ground"), 1;
    printf("%d x %d squares, %zu of land; without the south %d x %d, %zu; %.1f s\n", g->w, g->h, g->landCells.size(), n->w, n->h, n->landCells.size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    check(g->south() && !n->south(), "the south is there, and can be left out");
    // The same square in both, for land north of 35 N.
    size_t other = 0, seen = 0;
    for (int c : n->landCells) if (const int q = g->cellAt(n->mapX(c), n->mapY(c)); q >= 0) {
        double lon, lat;
        map::unproject(n->mapX(c), n->mapY(c), lon, lat);
        if (lat < 34.3) continue;
        ++seen, other += g->land[size_t(q)] != n->land[size_t(c)] || g->home[size_t(q)] != n->home[size_t(c)] || g->rail[size_t(q)] != n->rail[size_t(c)] || g->river[size_t(q)] != n->river[size_t(c)] || g->road[size_t(q)] != n->road[size_t(c)];
    }
    check(other == 0, std::to_string(seen) + " squares of Europe are the same with the south and without, but for " + std::to_string(other));
    auto at = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return g->cellAt(x, y); };
    auto id = [&](const char* name) { for (auto& c : world.countries) if (c.name == name) return int(c.id); return -1; };
    struct { const char* what; double lon, lat; const char* owner; } spots[] = {{"Tobruk", 23.95, 31.9, "Libya"}, {"Tripoli", 13.18, 32.7, "Libya"}, {"Siwa", 25.5, 29.2, "Egypt"}, {"El Alamein", 28.9, 30.7, "Egypt"}, {"Cairo", 31.2, 29.9, "Egypt"},
        {"Beersheba", 34.8, 31.25, "Palestine"}, {"Amman", 35.9, 31.95, "Transjordan"}, {"Basra", 47.6, 30.5, "Iraq"}, {"Riyadh", 46.7, 24.6, "Saudi Arabia"}, {"Damascus", 36.4, 33.6, "Syria"}, {"Ahvaz", 48.8, 31.4, "Iran"}};
    for (auto& s : spots) { const int c = at(s.lon, s.lat); check(c >= 0 && g->land[size_t(c)] && int(g->home[size_t(c)]) == id(s.owner), std::string(s.what) + " is " + s.owner + "'s"); }
    {   // data/world/newer_lakes.tsv: where Lake Nasser lies today stands no water, and the lakes of 1939 are there
        auto water = [&](double lon, double lat) {
            double x, y;
            map::project(lon, lat, x, y);
            auto tile = std::make_unique<map::Tile>();
            const double side = map::kRoot / 512;
            const int tx = int((x - map::kX0) / side), ty = int((y - map::kY0) / side), cx = int((x - map::kX0 - tx * side) / side * 256), cy = int((y - map::kY0 - ty * side) / side * 256);
            world.bare(9, uint32_t(tx), uint32_t(ty), *tile);
            return (tile->cover[(size_t(cy + 1) * map::kCoverN + size_t(cx + 1)) * 2] & 15) == map::Water;
        };
        check(!water(32.75, 22.65) && !water(32.85, 23.2) && !water(43.25, 34.0) && !water(43.65, 32.75), "Lake Nasser, Tharthar and Razazah are not there yet");
        check(water(30.6, 29.46) && water(43.45, 33.28) && water(35.45, 31.5) && water(35.59, 32.8), "Lake Qarun, Lake Habbaniya, the Dead Sea and the Sea of Galilee are");
    }
    const int coast = at(21.0, 32.55), deep = at(24.0, 27.5);
    check(coast >= 0 && g->dry[size_t(coast)] < 40, "by the coast there is water");
    check(deep >= 0 && g->dry[size_t(deep)] > 100 && g->road[size_t(deep)] < 30, "in the sand sea there is none, and no road");
    int via = 0;
    for (int c : g->landCells) via += g->road[size_t(c)] == 180;
    check(via > 300, std::to_string(via) + " squares with a metalled road in the desert");
    {   // Ships stay at sea: neither the desert west of the Delta nor its lakes are any.
        navy::Water w;
        std::ifstream there(with + "/europe.sea");
        check(there.good(), "the map has its grid of the sea beside it");
        w.read(world, {with + "/europe.sea"});
        auto open = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return w.sea(w.at({int32_t(x), int32_t(y)})); };
        std::string wrong;
        struct { const char* name; double lon, lat; bool sea; } all[] = {{"Wadi Natrun", 30.1, 30.4, false}, {"south of Alexandria", 29.9, 30.9, false}, {"El Hammam", 29.4, 30.75, false}, {"the Delta", 30.9, 31.0, false}, {"Qattara", 27.5, 29.9, false}, {"Galilee", 35.6, 32.8, false}, {"off Alexandria", 29.8, 31.4, true}, {"off Tobruk", 24.1, 32.3, true}, {"the Gulf of Sirte", 18.5, 31.5, true}, {"off Haifa", 34.8, 32.9, true}, {"the Gulf of Suez", 32.8, 29.2, true}};
        for (auto& q : all) if (open(q.lon, q.lat) != q.sea) wrong += std::string(wrong.empty() ? "" : ", ") + q.name;
        if (!wrong.empty()) for (int level : {6, 9}) for (auto [lon, lat] : {std::pair{30.1, 30.4}, {27.5, 29.9}, {29.8, 31.4}}) {
            double x, y;
            map::project(lon, lat, x, y);
            auto tile = std::make_unique<map::Tile>();
            const double side = map::kRoot / double(1 << level);
            const int tx = int((x - map::kX0) / side), ty = int((y - map::kY0) / side), cx = int((x - map::kX0 - tx * side) / side * 256), cy = int((y - map::kY0 - ty * side) / side * 256);
            world.bare(level, uint32_t(tx), uint32_t(ty), *tile);
            const uint8_t* c = &tile->cover[(size_t(cy + 1) * map::kCoverN + size_t(cx + 1)) * 2];
            printf("       %.1f E %.1f N, level %d: %s, cover %d and %d, %d, water is %d\n", lon, lat, level, tile->sea ? "sea" : "a tile", c[0] & 15, c[0] >> 4, c[1], int(map::Water));
        }
        check(wrong.empty(), "ships find water where the sea is, and nowhere else" + (wrong.empty() ? "" : ": not at " + wrong));
    }
    std::string ports;
    for (auto& h : g->harbours) ports += h.name + " " + std::to_string(h.tons) + ", ";
    check(g->harbours.size() > 20, std::to_string(g->harbours.size()) + " harbours: " + ports.substr(0, 160));
    if (argc > 2) {
        map::World old;
        if (!old.open(std::string(argv[2]) + "/europe.map", std::string(argv[2]) + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
        const auto m = readGround(old, error);
        size_t d = 0, north = 0, of[7] = {};
        if (m && m->size() == n->size()) for (size_t i = 0; i < m->size(); ++i) {
            const bool is[7] = {m->land[i] != n->land[i], m->home[i] != n->home[i], m->rail[i] != n->rail[i], m->river[i] != n->river[i], m->great[i] != n->great[i], m->wood[i] != n->wood[i], m->city[i] != n->city[i]};
            bool any = false;
            for (int k = 0; k < 7; ++k) of[k] += is[k], any |= is[k];
            if (!any) continue;
            double lon, lat;
            map::unproject(m->mapX(int(i)), m->mapY(int(i)), lon, lat), ++d, north += lat > 35;
        }
        printf("       land %zu, home %zu, rail %zu, river %zu, great %zu, wood %zu, city %zu; %zu of them north of 35 N\n", of[0], of[1], of[2], of[3], of[4], of[5], of[6], north);
        check(m && m->w == n->w && m->h == n->h && m->cities.size() == n->cities.size(), "the old ground and the new one without the south have one size");
        check(north == 0, std::to_string(d) + " squares differ from the ground of before, none of them north of 35 N");
    }
    puts(bad ? "FAILED" : "passed");
    return bad > 0;
}
