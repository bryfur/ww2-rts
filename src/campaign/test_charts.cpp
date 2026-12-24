// Two charts in one rectangle of squares (Ground::sheets, docs/asia.md, row A): numbers, places, neighbours, distances; and that a war in Europe goes the same way, square for square and man for man, whether another
// chart lies behind it or not. The other chart here is a copy of Europe's own land, held by a country that does nothing: so no map of Asia is needed. Some seconds a day of war.
//   test_charts [DAYS] [SEED]          that; without a map of Asia
//   test_charts DAYS SEED DIR slow     where the time of an hour goes with the other chart awake: looks.hpp
//   test_charts [DAYS] [SEED] DIR      the same with Asia's own land out of DIR/asia.map, .areas, .vec, .squares: whose it is, where known towns lie, and Europe's war beside it
#include "campaign.hpp"
#include "looks.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace campaign;

namespace {
int failures = 0;
bool slow = false;
void check(bool ok, const char* what, double got = 0) { printf("%s  %-104s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
// Two wars from the same start and the same seed: one on Europe alone, and one with another chart `there` behind it, which sleeps for `sleeps` hours and is awake from then on.
int beside_(char** argv, const Ground& europe, const Ground& there, const map::Globe* globe, int days, int sleeps, uint64_t seed) {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    Campaign one;
    std::vector<std::string> notes;
    if (!readStart(findFiles(argv[0]), world, std::make_shared<Ground>(europe), one, error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
    one.seed = seed;
    Campaign two = one;
    int lost = 0;
    const int none = globe ? lay(two, there, *globe, two.hour / 24, &lost) : (two.europe = two.ground, two.atlas = beside(*two.ground, there, &lost), 0);
    check(two.ground == one.ground && !two.awake(), "a chart that sleeps: the war has the squares it had; land that is nobody's there", none);
    double took[4] = {};                                        // Europe alone in the hours in which the other sleeps, in which it is awake; the same two with it
    int hours[2] = {};
    const size_t n = one.owner.size();
    for (int h = 0; h < days * 24; ++h) {
        if (h == sleeps) {
            two.wake();
            const auto land = std::count_if(two.ground->landCells.begin(), two.ground->landCells.end(), [&](int c) { return size_t(c) >= n && two.owner[size_t(c)]; });
            check(two.awake() && two.owner.size() == two.ground->size() && land > 100000, "awake: squares of land there that somebody holds", double(land));
            if (slow) { watch(true); for (int k = 0; k < 48; ++k) two.step(); return watch(false), failures; }
        }
        for (Campaign* c : {&one, &two}) { const auto t = std::chrono::steady_clock::now(); c->step(); took[(c == &two) * 2 + two.awake()] += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }
        ++hours[two.awake()];
        std::string what;
        if (one.units.size() != two.units.size()) what = "the number of divisions";
        for (size_t i = 0; i < one.units.size() && what.empty(); ++i) if (const Unit &p = one.units[i], &q = two.units[i]; p.cell != q.cell || p.men != q.men || p.cohesion != q.cohesion || p.state != q.state || p.supply != q.supply || p.target != q.target || p.path != q.path) what = p.name;
        for (size_t c = 0; c < n && what.empty(); ++c) if (one.owner[c] != two.owner[c] || one.law[c] != two.law[c] || one.haul[c] != two.haul[c] || one.track[c] != two.track[c]) what = "square " + std::to_string(c);
        for (size_t i = 0; i < one.hqs.size() && what.empty(); ++i) if (one.hqs[i].stance != two.hqs[i].stance || one.hqs[i].objective != two.hqs[i].objective || one.hqs[i].cell != two.hqs[i].cell) what = one.hqs[i].name;
        for (size_t i = 0; i < std::max(one.events.size(), two.events.size()) && what.empty(); ++i) if (i >= one.events.size() || i >= two.events.size() || one.events[i].text != two.events[i].text) what = "event " + (i < one.events.size() ? one.events[i].text : "-") + " | " + (i < two.events.size() ? two.events[i].text : "-");
        if (!what.empty()) { printf("FAIL  hour %d: %s is not what it is without the other chart\n", h + 1, what.c_str()), ++failures; break; }
        if (h == days * 24 - 1) check(true, "the war in Europe goes the same way with the other chart behind it: hours", h + 1);
    }
    for (int k = 0; k < 2; ++k) if (hours[k]) printf("      an hour of it with the other chart %s: %.1f ms, and %.1f ms on Europe alone\n", k ? "awake" : "asleep", took[2 + k] / hours[k] * 1000, took[k] / hours[k] * 1000);
    const auto bytes = two.save();
    Campaign three = one, four = two;
    three.europe = two.europe, three.atlas = two.atlas;
    const auto alone = three.save();
    check(four.load(bytes) && four.save() == bytes, "it is saved whole: bytes", double(bytes.size()));
    check(three.load(bytes) && three.awake() == two.awake() && three.save() == bytes && three.law == two.law, "and a war in which the other chart sleeps reads it, and wakes it");
    check(four.load(alone) && !four.awake() && four.save() == alone && four.law == one.law, "and the other way round: a war of before that hour is read by one that is awake");
    one.step(), two.step(), three.step(), four.step();
    check(three.save() == two.save() && four.save() == one.save(), "each goes on as it would have");
    return failures;
}
int real(int, char** argv, map::World&, const std::shared_ptr<Ground>& europe, int days, uint64_t seed) {
    map::openCharts(2);
    map::World asia;
    std::string error;
    const std::string dir = argv[3];
    asia.chart = 1;
    if (!asia.open(dir + "/asia.map", dir + "/asia.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    const auto there = readGround(asia, error);
    if (!there) return printf("FAIL  %s\n", error.c_str()), 1;
    int lost = 0;
    const auto g = beside(*europe, *there, &lost);
    printf("      Asia: %d x %d squares, %zu of land, of which %d lie in the columns left out; from %.0f km east of its middle\n", there->w, there->h, there->landCells.size(), lost, (g->sheets[1].x0 - map::east(1)) / 1000);
    // Known places: on land, and on whose, in a war that has begun and is woken there.
    Campaign c;
    std::vector<std::string> notes;
    map::World again;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!again.open(data + "/europe.map", data + "/europe.vec", error) || !readStart(findFiles(argv[0]), again, std::make_shared<Ground>(*europe), c, error, notes)) return printf("FAIL  the start: %s\n", error.c_str()), 1;
    if (!asia.globe) return printf("FAIL  no world.globe beside it\n"), 1;
    printf("      squares of its land that are nobody's: %d\n", lay(c, *there, *asia.globe, c.hour / 24));
    c.wake();
    struct Known { const char* what; double lon, lat; const char *law, *owner; };
    for (const Known& k : {Known{"Tokyo", 139.69, 35.69, "Japan", "Japan"}, {"Chungking", 106.55, 29.56, "China", "China"}, {"Peiping", 116.40, 39.90, "China", "Japan"}, {"Nanking", 118.78, 32.06, "China", "Japan"}, {"Hankow", 114.28, 30.60, "China", "Japan"}, {"Changsha", 112.97, 28.20, "China", "China"},
        {"Hsinking", 125.32, 43.88, "Manchukuo", "Manchukuo"}, {"Kunming", 102.71, 25.04, "Yunnan", "Yunnan"}, {"Rangoon", 96.16, 16.85, "United Kingdom", "United Kingdom"}, {"Delhi", 77.21, 28.65, "British India", "British India"}, {"Bangkok", 100.50, 13.75, "Thailand", "Thailand"},
        {"Hanoi", 105.85, 21.03, "France", "France"}, {"Manila", 121.00, 14.60, "Philippines", "Philippines"}, {"Batavia", 106.83, -6.20, "Netherlands", "Netherlands"}, {"Ulan Bator", 106.90, 47.90, "Mongolia", "Mongolia"}, {"Irkutsk", 104.30, 52.29, "Soviet Union", "Soviet Union"}, {"Lhasa", 91.13, 29.65, "Tibet", "Tibet"}}) {
        double x, y;
        map::project(k.lon, k.lat, x, y);
        int q = c.ground->cellAt(x, y);
        for (int d = 0; d < 8 && q >= 0 && !c.ground->land[size_t(q)]; ++d) if (const int o = c.ground->step(q, d); o >= 0 && c.ground->land[size_t(o)]) q = o;
        const std::string law = q < 0 ? "off the squares" : c.nations[c.law[size_t(q)]].name, owner = q < 0 ? "" : c.nations[c.owner[size_t(q)]].name;
        check(q >= 0 && c.ground->sheet(q) == 1 && law == k.law && owner == k.owner, (std::string(k.what) + ": of " + law + ", held by " + owner).c_str(), q);
    }
    return days ? beside_(argv, *europe, *there, asia.globe.get(), days, days * 12, seed) : failures;
}
}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const int days = argc > 1 ? std::atoi(argv[1]) : 3;
    slow = argc > 4 && std::string(argv[4]) == "slow";
    const uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    const auto europe = readGround(world, error);
    if (!europe) return printf("FAIL  %s\n", error.c_str()), 1;
    // The other chart: Europe once more, on the next place of the table, a hundred columns wider, all of it held by number 63 and without a capital or a mine of anybody's.
    constexpr uint8_t kThem = 63;
    Ground there = *europe;
    there.x0 += map::east(1);
    for (auto& h : there.home) if (h) h = kThem;
    for (auto& q : there.cities) q.country = kThem, q.capital = false, q.garrison = 0;
    there.works.clear();
    int lost = 0;
    const auto both = beside(*europe, there, &lost);
    const Ground &e = *europe, &g = *both;
    const int n = int(e.size()), first = g.sheets[1].row * g.w;
    check(!lost && g.w == e.w && g.sheets.size() == 2 && g.sheets[1].row >= e.h + Ground::kGap && g.sheets[1].row % kZone == 0, "as wide as Europe, the other whole behind it; its first row", g.sheets[1].row);
    int bad = 0;
    for (int c = 0; c < n; ++c) bad += g.x(c) != e.x(c) || g.y(c) != e.y(c) || g.mapX(c) != e.mapX(c) || g.mapY(c) != e.mapY(c) || g.land[size_t(c)] != e.land[size_t(c)] || g.home[size_t(c)] != e.home[size_t(c)] || g.city[size_t(c)] != e.city[size_t(c)] || g.name(c) != e.name(c);
    check(!bad, "every square of Europe has the number, the place and the land it had", bad);
    for (int c = 0; c < n; ++c) for (int d = 0; d < 8; ++d) bad += g.step(c, d) != e.step(c, d);
    check(!bad, "and the neighbours it had, none beyond the rim", bad);
    for (int c = 0; c < n; ++c) if (e.land[size_t(c)]) {
        const int q = first + c;
        bad += g.sheet(q) != 1 || !g.land[size_t(q)] || g.cellAt(g.mapX(q), g.mapY(q)) != q || g.cellAt(g.mapX(c), g.mapY(c)) != c || std::abs(g.mapX(q) - e.mapX(c) - map::kTable) > 1e-6 || g.mapY(q) != e.mapY(c);
        for (int d = 0; d < 8; ++d) bad += (g.step(q, d) < 0) != (e.step(c, d) < 0) || (g.step(q, d) >= 0 && g.step(q, d) != first + e.step(c, d));
    }
    check(!bad, "on the other chart the same, a table's width further on", bad);
    const int a = e.cellAt(0, 0), b = first + a;
    check(g.apart(a, a + 5) == 5 && g.apart(b, b + 5) == 5 && g.apart(a, b) == Ground::kAcross && !g.byLand(e.landCells[0], first + e.landCells[0]), "from one to the other it is far, and there is no way by land", g.apart(a, b));
    check(g.cities.size() == 2 * e.cities.size() && g.landCells.size() == 2 * e.landCells.size(), "all its towns and all its land are there", double(g.cities.size()));
    if (argc > 3) return real(argc, argv, world, europe, days, seed);
    if (!days) return failures;

    return beside_(argv, *europe, there, nullptr, days, days * 12, seed);
}
