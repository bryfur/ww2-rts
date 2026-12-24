// Two charts in one rectangle of squares (Ground::sheets, docs/asia.md, row A): numbers, places, neighbours, distances; and that a war in Europe goes the same way, square for square and man for man, whether another
// chart lies behind it or not. The other chart here is a copy of Europe's own land, held by a country that does nothing: so no map of Asia is needed. Some seconds a day of war.
//   test_charts [DAYS] [SEED]
#include "campaign.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const char* what, double got = 0) { printf("%s  %-104s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const int days = argc > 1 ? std::atoi(argv[1]) : 3;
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
    if (!days) return failures;

    Campaign one, two;
    std::vector<std::string> notes;
    if (!readStart(findFiles(argv[0]), world, std::make_shared<Ground>(e), one, error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
    map::World again;
    if (!again.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    if (!readStart(findFiles(argv[0]), again, std::make_shared<Ground>(g), two, error, notes)) return printf("FAIL  the start on two charts: %s\n", error.c_str()), 1;
    one.seed = two.seed = seed;
    check(two.owner[size_t(first) + size_t(e.landCells[0])] == kThem, "the war on two charts begins, and the other land is theirs", two.owner[size_t(first) + size_t(e.landCells[0])]);
    double took[2] = {};
    for (int h = 0; h < days * 24; ++h) {
        for (Campaign* c : {&one, &two}) { const auto t = std::chrono::steady_clock::now(); c->step(), took[c == &two] += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }
        std::string what;
        if (one.units.size() != two.units.size()) what = "the number of divisions";
        for (size_t i = 0; i < one.units.size() && what.empty(); ++i) if (const Unit &p = one.units[i], &q = two.units[i]; p.cell != q.cell || p.men != q.men || p.cohesion != q.cohesion || p.state != q.state || p.supply != q.supply || p.target != q.target || p.path != q.path) what = p.name;
        for (size_t c = 0; c < one.owner.size() && what.empty(); ++c) if (one.owner[c] != two.owner[c] || one.law[c] != two.law[c] || one.haul[c] != two.haul[c] || one.track[c] != two.track[c]) what = "square " + std::to_string(c);
        for (size_t i = 0; i < one.hqs.size() && what.empty(); ++i) if (one.hqs[i].stance != two.hqs[i].stance || one.hqs[i].objective != two.hqs[i].objective || one.hqs[i].cell != two.hqs[i].cell) what = one.hqs[i].name;
        for (size_t i = 0; i < std::max(one.events.size(), two.events.size()) && what.empty(); ++i) if (i >= one.events.size() || i >= two.events.size() || one.events[i].text != two.events[i].text) what = "event " + (i < one.events.size() ? one.events[i].text : "-") + " | " + (i < two.events.size() ? two.events[i].text : "-");
        if (!what.empty()) { printf("FAIL  hour %d: %s is not what it is without the other chart\n", h + 1, what.c_str()), ++failures; break; }
        if (h == days * 24 - 1) check(true, "the war in Europe goes the same way with the other chart behind it: hours", h + 1);
    }
    printf("      an hour of it: %.1f ms on one chart, %.1f ms on two\n", took[0] / (days * 24) * 1000, took[1] / (days * 24) * 1000);
    const auto bytes = two.save();
    Campaign three = two;
    check(three.load(bytes) && three.save() == bytes, "and is saved whole: bytes", double(bytes.size()));
    return failures;
}
