// Two charts in one rectangle of squares (Ground::sheets, docs/asia.md, row A): numbers, places, neighbours, distances; and that a war in Europe goes the same way, square for square and man for man, whether another
// chart lies behind it or not. The other chart here is a copy of Europe's own land, held by a country that does nothing: so no map of Asia is needed. Some seconds a day of war.
//   test_charts [DAYS] [SEED]          that; without a map of Asia
//   test_charts DAYS SEED DIR front [START [QUESTION]]     the armies of both sides on their squares: who stands where, some days of it, the save
//   test_charts DAYS SEED DIR slow     where the time of an hour goes with the other chart awake: looks.hpp
//   test_charts [DAYS] [SEED] DIR      the same with Asia's own land out of DIR/asia.map, .areas, .vec, .squares: whose it is, where known towns lie, and Europe's war beside it
#include "campaign.hpp"
#include "looks.hpp"
#include "map/world.hpp"
#include "map/weather.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <array>
#include <map>
using namespace campaign;

namespace {
int failures = 0;
bool slow = false;
// What the program holds in memory now, MB.
int memory() { long all = 0, in = 0, files = 0; if (FILE* f = fopen("/proc/self/statm", "r")) { if (fscanf(f, "%ld %ld %ld", &all, &in, &files) != 3) in = files = 0; fclose(f); } return int((in - files) * 4096 / 1000000); }       // without the files it looks into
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
    const int none = globe ? lay(two, there, *globe, two.hour / 24, "", notes, &lost) : (two.europe = two.ground, two.atlas = beside(*two.ground, there, &lost), 0);
    check(two.ground == one.ground && !two.awake(), "a chart that sleeps: the war has the squares it had; land that is nobody's there", none);
    double took[4] = {};                                        // Europe alone in the hours in which the other sleeps, in which it is awake; the same two with it
    int hours[2] = {};
    const size_t n = one.owner.size();
    for (int h = 0; h < days * 24; ++h) {
        if (h == sleeps) {
            two.wake();
            const auto land = std::count_if(two.ground->landCells.begin(), two.ground->landCells.end(), [&](int c) { return size_t(c) >= n && two.owner[size_t(c)]; });
            check(two.awake() && two.owner.size() == two.ground->size() && land > 100000, "awake: squares of land there that somebody holds", double(land));
            if (slow) {
                for (Campaign* c : {&one, &two}) c->step();         // what is made once in a war
                for (Campaign* c : {&one, &two}) { printf("%s\n", c->awake() ? "awake" : "alone"); watch(true, 1000); for (int k = 0; k < 96; ++k) c->step(); watch(false); }
                return failures;
            }
        }
        for (Campaign* c : {&one, &two}) { const auto t = std::chrono::steady_clock::now(); c->step(); took[(c == &two) * 2 + two.awake()] += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }
        ++hours[two.awake()];
        std::string what;
        if (one.units.size() != two.units.size()) what = "the number of divisions";
        for (size_t i = 0; i < one.units.size() && what.empty(); ++i) if (const Unit &p = one.units[i], &q = two.units[i]; p.cell != q.cell || p.men != q.men || p.cohesion != q.cohesion || p.state != q.state || p.supply != q.supply || p.target != q.target || p.path != q.path) what = p.name;
        for (size_t c = 0; c < n && what.empty(); ++c) if (one.owner[c] != two.owner[c] || one.law[c] != two.law[c] || one.haul[c] != two.haul[c] || one.track[c] != two.track[c]) what = "square " + std::to_string(c);
        for (size_t i = 0; i < one.hqs.size() && what.empty(); ++i) if (one.hqs[i].stance != two.hqs[i].stance || one.hqs[i].objective != two.hqs[i].objective || one.hqs[i].cell != two.hqs[i].cell) what = one.hqs[i].name;
        // Of the powers beyond Europe the news may differ: awake, their land war is no longer reckoned in the account.
        auto ours = [](const Campaign& c) { std::vector<std::string> l; for (auto& e : c.events) if (e.nation < kFar && e.other < kFar) l.push_back(e.text); return l; };
        if (what.empty()) if (const auto p = ours(one), q = ours(two); p != q) what = "event " + (p.size() > q.size() ? p.back() : q.back());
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
// Both sides on their squares: a war begun on `start`, woken in its first hour; who stands where, how the front lies about Hankow, some days of it, and the save.
int front(char** argv, const Ground& europe, const Ground& there, const map::Globe& globe, int days, const std::string& start, uint64_t seed, const std::string& marches) {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    map::World world;
    std::string error;
    std::vector<std::string> notes;
    Campaign c;
    const Files files = findFiles(argv[0]);
    if (!world.open(data + "/europe.map", data + "/europe.vec", error) || !readStart(files, world, std::make_shared<Ground>(europe), c, error, notes, start)) return printf("FAIL  %s\n", error.c_str()), 1;
    notes.clear(), c.seed = seed;
    const auto laid = std::chrono::steady_clock::now();
    lay(c, there, globe, c.hour / 24, files.own + "/../world", notes);
    printf("      its squares and armies are made ready in %.0f ms\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - laid).count() * 1000);
    for (auto& n : notes) printf("      %s\n", n.c_str());
    if (!(c.farSky = map::Weather::of(std::string(argv[3]) + "/asia.sky", error))) printf("      %s\n", error.c_str());
    if (!c.arrays) return printf("FAIL  no armies\n"), 1;
    const size_t before = c.units.size(), staffs = c.hqs.size();
    printf("      memory: %d MB, squares and armies ready\n", memory());
    Campaign alone = c;                                         // the same war with that chart asleep: what an hour costs without it
    printf("      memory: %d MB with a second war beside it\n", memory());
    const auto woken = std::chrono::steady_clock::now();
    c.wake();
    printf("      memory: %d MB, awake, %.0f ms\n", memory(), std::chrono::duration<double>(std::chrono::steady_clock::now() - woken).count() * 1000);
    auto told = [&] {
        struct Sum { int n = 0, men = 0, fed = 0, fights = 0; int64_t supply = 0, cohesion = 0; };
        std::map<uint8_t, Sum> all;
        for (size_t i = before; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; !u.gone_()) { Sum& s = all[u.nation]; ++s.n, s.men += u.men, s.supply += u.supply, s.cohesion += u.cohesion, s.fights += u.assault >= 0; }
        for (auto [name, lon, lat] : {std::tuple{"Hankow", 114.3, 30.6}, {"Canton", 113.3, 23.2}, {"Peiping", 116.4, 39.9}, {"Harbin", 126.6, 45.8}, {"Rangoon", 96.2, 16.9}}) {
            double x, y;
            map::project(1, lon, lat, x, y);
            if (const int k = c.ground->cellAt(x, y); k >= 0) { const Soil& s = c.soil(k); printf("      %-8s mud %d %%, frost %d cm, snow %d cm, %d to %d degrees, %.1f hours of light; on foot %d, lorries %d %%\n", name, s.mud, s.frost, s.snow, s.night, s.noon, c.lit(k) / 4.0, s.foot, s.wheels); }
        }
        for (auto& [n, s] : all) printf("      %-20s %4d divisions and brigades, %5d thousand men, supply %4d, cohesion %4d, %d attack\n", c.nations[n].name.c_str(), s.n, s.men / 1000, int(s.supply / s.n), int(s.cohesion / s.n), s.fights);
    };
    check(c.units.size() > before + 300 && c.hqs.size() > staffs + 100, "divisions and brigades that take the field", double(c.units.size() - before));
    told();
    if (const int q = marches.empty() || !c.cabinets ? -1 : c.cabinets.data->question(marches); q >= 0) c.cabinets.states.marches(q);       // this question, so that one sees troops fight over it
    std::map<std::string, uint8_t> id;
    for (size_t n = 1; n < c.nations.size(); ++n) id[c.nations[n].name] = uint8_t(n);
    double x, y;
    map::project(1, 114.3, 30.6, x, y);
    const Ground& g = *c.ground;
    const int hankow = g.cellAt(x, y);
    // Two hundred kilometres round Hankow: whose land, and how many divisions on it. Capitals: Japan and its friends; small letters: China and its friends.
    auto picture = [&] {
        for (int r = 34; r >= -34; r -= 1) {
            std::string l = "      ";
            for (int q = -56; q <= 56; ++q) {
                const int k = hankow + r * g.w + q;
                const uint8_t o = c.owner[size_t(k)];
                const bool jp = o == id["Japan"] || c.friends(o, id["Japan"]);
                const int n = g.land[size_t(k)] ? int(c.at(k).size()) : 0;
                l += !g.land[size_t(k)] ? '~' : n ? char((jp ? 'A' : 'a') + std::min(n, 9) - 1) : jp ? '#' : '.';
            }
            printf("%s\n", l.c_str());
        }
    };
    picture();
    { std::map<std::string, int> planes; for (auto& w : c.wings) if (c.ground->sheet(w.cell)) planes[c.nations[w.nation].name] += w.planes; for (auto& [n, k] : planes) printf("      %-20s %4d aircraft\n", n.c_str(), k); }
    size_t seen = c.events.size();
    if (slow) { for (int h = 0; h < days * 24; ++h) alone.step(), c.step(); for (Campaign* w : {&alone, &c}) { printf("%s\n", w == &c ? "awake" : "alone"); watch(true, 1000); for (int h = 0; h < 48; ++h) w->step(); watch(false); } return failures; }
    double took[2] = {};
    for (int h = 0; h < days * 24; ++h) {
        for (Campaign* w : {&alone, &c}) if (w == &c || days <= 14) { const auto t = std::chrono::steady_clock::now(); w->step(), took[w == &c] += std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }
        if (h == 0 || h == 23) printf("      memory: %d MB after %d hours\n", memory(), h + 1);
        if (h == days * 12) { Campaign b = c; const auto bytes = c.save(); check(b.load(bytes) && b.save() == bytes, "half way it is saved, and read again whole", double(bytes.size())); c = b; }
    }
    printf("      an hour of it: %.1f ms, and %.1f ms with that chart asleep\n", took[1] / std::max(1, days * 24) * 1000, took[0] / std::max(1, days * 24) * 1000);
    int lines = 0;
    for (; seen < c.events.size(); ++seen) if (const Event& e = c.events[seen]; e.nation >= kFar && lines++ < 60) printf("      %s\n", e.text.c_str());
    { std::map<std::string, std::array<int, 3>> air; for (auto& w : c.wings) if (c.ground->sheet(w.cell)) { auto& a = air[c.nations[w.nation].name]; a[0] += w.planes, a[1] += w.start, a[2] += w.sortie != Sortie::Rest; } for (auto& [n, a] : air) printf("      %-20s %4d of %4d aircraft, %d groups in the air today\n", n.c_str(), a[0], a[1], a[2]); }
    told(), picture();
    // Who thinks of an attack, and what weighs for and against it: tenths of points.
    for (int n = kFar; n < c.here(); ++n) for (int o = kFar; o < c.here(); ++o) if (c.enemies(uint8_t(n), uint8_t(o))) if (const auto q = c.offensive(uint8_t(n), uint8_t(o))) {
        const states::Urge& u = q.u;
        printf("      %-18s on %-18s near %-14s all %4d a week %4.1f %%: aim %d want %d chance %d unready %d burden %d time %d ground %d fear %d; odds %d ready %d fed %d stormed %d elsewhere %d bare %d needs %d lasts %d works %d\n", c.nations[size_t(n)].name.c_str(), c.nations[size_t(o)].name.c_str(), c.place(q.s.place).c_str(), u.all(), c.cabinets.states.chance(u.all()) / 1e4,
               u.aim, u.want, u.chance, u.unready, u.burden, u.time, u.ground, u.fear, q.p.odds, q.p.ready, q.p.fed, q.p.stormed, q.p.elsewhere, q.p.bare, q.p.needs, q.p.lasts, q.s.works);
    }
    return failures;
}
int real(int argc, char** argv, map::World&, const std::shared_ptr<Ground>& europe, int days, uint64_t seed) {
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
    printf("      squares of its land that are nobody's: %d\n", lay(c, *there, *asia.globe, c.hour / 24, "", notes));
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
    if (argc > 4 && std::string(argv[4]) == "front") return front(argv, *europe, *there, *asia.globe, days, argc > 5 ? argv[5] : "1939-09-01", seed, argc > 6 && !slow ? argv[6] : "");
    return days ? beside_(argv, *europe, *there, asia.globe.get(), days, days * 12, seed) : failures;
}
}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    const int days = argc > 1 ? std::atoi(argv[1]) : 3;
    slow = argc > 4 && std::string(argv[argc - 1]) == "slow";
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
