// A war in the desert: Italy and Britain between Tripoli and Suez, begun by hand on the second day. Whether it reaches Libya and Egypt, whether armies live by their ports, roads and
// wells, and whether an army sent into the sand goes hungry. Needs the map with the south: WW2_DATA. Some 20 seconds.
//   test_desert [DAYS] [SEED] [say]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    const std::string at = data ? data : ".";
    const int days = argc > 1 ? std::atoi(argv[1]) : 40;
    const bool say = argc > 3;
    int bad = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s %s\n", ok ? "ok   " : "FAIL ", what.c_str()), fflush(stdout), bad += !ok; };
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    if (!map::ball::southern) return puts("this map has no south: nothing to test"), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", "")) return printf("FAIL %s\n", error.c_str()), 1;
    c.seed = argc > 2 ? uint64_t(std::atoi(argv[2])) : 2, c.player = 0;
    if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    const Ground& g = *c.ground;
    auto id = [&](const char* n) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
    const uint8_t it = id("Italy"), uk = id("United Kingdom"), lby = id("Libya"), egy = id("Egypt"), pal = id("Palestine");
    auto where = [&](int q) { double lon, lat; map::unproject(g.mapX(q), g.mapY(q), lon, lat); char b[40]; snprintf(b, sizeof b, "%.1f E %.1f N", lon, lat); return std::string(b); };
    auto south = [&](const Unit& u) { return u.cell >= 0 && world.inSouth(g.mapX(u.cell), g.mapY(u.cell)); };
    auto list = [&](const char* when) {
        printf("--- %s\n", when);
        for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; !u.gone_() && south(u) && (u.nation == it || u.nation == uk || u.nation == egy || u.nation == id("Germany")))
            printf("   %-14s %-44s %-16s men %5d of %5d, bread %4d shells %4d fuel %4d, haul %3d flow %3d dry %3d%s%s%s\n", c.nations[u.nation].name.c_str(), u.name.c_str(), where(u.cell).c_str(), u.men, u.start, u.supply, u.ammo, u.fuel, c.haul[size_t(u.cell)], c.flow[size_t(u.cell)],
                   g.dry[size_t(u.cell)], u.cut > 0 ? ", CUT OFF" : "", u.mission == Mission::Attack ? ", attacks" : "", u.next >= 0 ? ", marches" : "");
    };
    int itN = 0, ukN = 0;
    for (auto& u : c.units) if (south(u)) itN += u.nation == it, ukN += u.nation == uk;
    check(itN >= 9 && ukN >= 8, std::to_string(itN) + " Italian and " + std::to_string(ukN) + " British divisions and brigades stand in the south");
    Turn t;
    t.hour = c.hour + 24, t.nation = it, t.against = uk, t.what = Turn::War, t.text = "Declares war on the United Kingdom", t.choice = 1;
    c.timeline.push_back(t);
    const std::vector<uint8_t> before = c.owner;
    for (int h = 0; h < 48; ++h) c.step();
    check(c.enemies(it, uk), "Italy and Britain are at war");
    check(c.enemies(uk, lby) && c.enemies(it, egy) && c.enemies(it, pal), "and with them Libya, Egypt and Palestine");
    if (say) list("the third day");
    size_t told = c.events.size();
    const auto t0 = std::chrono::steady_clock::now();
    int fights = 0;
    for (int d = 0; d < days; ++d) {
        for (int h = 0; h < 24; ++h) c.step();
        for (; told < c.events.size(); ++told) if (const Event& e = c.events[told]; e.cell >= 0 && world.inSouth(g.mapX(e.cell), g.mapY(e.cell))) { ++fights; if (say) printf("   day %d, %s: %s\n", d + 3, where(e.cell).c_str(), e.text.c_str()); }
    }
    printf("%d days in %.1f s\n", days, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    if (say) list("at the end");
    if (say) for (uint8_t n : {it, uk}) {
        const Book* b = c.bookOf(n);
        printf("--- the book of %s%s\n", c.nations[n].name.c_str(), b ? "" : ": none");
        if (b) for (auto& f : c.fronts(n)) printf("   %-44s %s\n", f.head.c_str(), f.text.c_str());
    }
    int taken[2] = {}, hungry = 0, fed = 0;
    for (int q : g.landCells) if (world.inSouth(g.mapX(q), g.mapY(q))) taken[0] += before[size_t(q)] == egy && (c.owner[size_t(q)] == it || c.owner[size_t(q)] == lby), taken[1] += before[size_t(q)] == lby && c.friends(uk, c.owner[size_t(q)]) && c.owner[size_t(q)] != lby;
    for (auto& u : c.units) if (!u.gone_() && south(u) && (u.nation == it || u.nation == uk)) (u.supply < 300 ? hungry : fed)++;
    printf("Italy has taken %d squares of Egypt, Britain %d of Libya; %d events; %d units fed, %d hungry\n", taken[0], taken[1], fights, fed, hungry);
    check(fed > hungry, "most of them have bread");
    check(taken[0] + taken[1] > 0 || fights > 0, "something happens there");

    // What the road brings: much by the harbours and the road between them, nothing in the sand sea, 300 km from either.
    auto at_ = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return g.cellAt(x, y); };
    const int port = at_(20.1, 32.0), road = at_(20.24, 30.74), sand = at_(24.5, 28.0);
    if (say) for (auto [name, lon, lat] : {std::tuple{"Tripoli", 13.15, 32.8}, {"Homs", 14.2, 32.55}, {"Misurata", 15.05, 32.3}, {"Buerat", 15.7, 31.35}, {"Sirte", 16.6, 31.15}, {"Nofilia", 17.8, 30.55}, {"El Agheila", 19.2, 30.2}, {"Agedabia", 20.24, 30.74}, {"Benghazi", 20.15, 32.05}, {"Derna", 22.6, 32.7}, {"Tobruk", 23.95, 31.95}, {"Bardia", 25.05, 31.7}, {"Sollum", 25.2, 31.5}, {"Sidi Barrani", 25.9, 31.55}, {"Matruh", 27.2, 31.25}, {"Alamein", 28.95, 30.75}})
        if (const int q = at_(lon, lat); q >= 0) printf("   %-12s land %d of %-14s road %3d dry %3d haul %3d flow %3d\n", name, g.land[size_t(q)], c.nations[c.owner[size_t(q)]].name.c_str(), g.road[size_t(q)], g.dry[size_t(q)], c.haul[size_t(q)], c.flow[size_t(q)]);
    check(port >= 0 && c.flow[size_t(port)] >= 90, "at Benghazi the road brings " + std::to_string(int(c.flow[size_t(port)])) + " of a hundred");
    check(road >= 0 && c.flow[size_t(road)] >= 30 && c.flow[size_t(road)] < 95, "at Agedabia, 160 km down the coast road, " + std::to_string(int(c.flow[size_t(road)])));
    check(sand >= 0 && c.flow[size_t(sand)] == 0, "in the sand sea " + std::to_string(int(c.flow[size_t(sand)])));
    puts(bad ? "FAILED" : "passed");
    return bad > 0;
}
