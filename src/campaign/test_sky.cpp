// The weather the armies feel (sky.cpp, docs/weather.md): the same whole numbers whoever asks, what mud, frost, snow and ice do to a march, to supply, to works and to men; and the theatre of
// Finland by itself. Needs the map: WW2_DATA. Seconds.
//   test_sky                                            the checks
//   test_sky finland [--seed S] [--days D] [--log] [--fair] [--where N] [--wave DAY]      the winter of 1939 out of data/oob/units_1939-11-30.tsv
//   test_sky roads FILE, test_sky climate FILE          make the roads and the usual seasons anew, a minute each: after another map ("europe.roads" beside it, or data/map/roads_1939.sq), or another table of days
//                                                       (data/campaign/climate.tsv)
#include "campaign.hpp"
#include "map/codec.hpp"
#include "map/weather.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <string>
#include <thread>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-110s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }

// Kilometres of road in each square, hard and earth, of the net as it was in 1939. Village roads count, field tracks do not.
int roads(map::World& world, const Ground& g, const std::string& to) {
    std::vector<uint8_t> hard(g.size(), 255), earth(g.size(), 255);
    std::atomic<size_t> next{0};
    std::vector<std::thread> crew;
    const int day = calendar::dayOf(1939, 9, 1);
    for (int t = 0; t < 6; ++t) crew.emplace_back([&] {
        for (size_t k; (k = next++) < g.landCells.size();) {
            const int c = g.landCells[k];
            const double x0 = g.mapX(c) - kCell / 2, y0 = g.mapY(c) - kCell / 2;
            double km[2] = {};
            for (const map::Line& l : world.roads(x0, y0, x0 + kCell, y0 + kCell, map::RoadClass::Minor, day)) for (size_t i = 0; i + 1 < l.size(); ++i) {
                const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], bx = l.xy[2 * i + 2], by = l.xy[2 * i + 3], mx = (ax + bx) / 2 - x0, my = (ay + by) / 2 - y0;
                if (mx >= 0 && my >= 0 && mx < kCell && my < kCell) km[l.surface == uint8_t(map::Surface::Dirt)] += std::hypot(bx - ax, by - ay) / 1000;
            }
            hard[size_t(c)] = uint8_t(std::min(254.0, km[0] + 0.5)), earth[size_t(c)] = uint8_t(std::min(254.0, km[1] + 0.5));
        }
    });
    for (auto& t : crew) t.join();
    if (!writeRoads(to, g, hard, earth)) return printf("cannot write %s\n", to.c_str()), 1;
    for (auto [name, lon, lat] : {std::tuple{"Suomussalmi, the road to Raate", 29.4, 64.85}, {"Summa on the Isthmus", 28.9, 60.45}, {"north of Ladoga", 31.6, 61.9}, {"Mozhaisk", 36.0, 55.5}, {"Vyazma", 34.3, 55.2}, {"Pripet", 27.5, 52.2}, {"Radom", 21.1, 51.4}, {"Sedan", 4.95, 49.7}, {"Cologne", 6.9, 50.9}, {"Kursk", 36.2, 51.7}}) {
        double x, y;
        map::project(lon, lat, x, y);
        const int c = g.cellAt(x, y);
        printf("%-34s", name);
        for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? c : g.step(c, d); q >= 0) printf(" %3d+%-3d", hard[size_t(q)], earth[size_t(q)]);
        puts("");
    }
    // By country, km in a hundred square kilometres: to be held against what its own statistics said. data/campaign/roads.tsv
    std::map<int, std::array<double, 3>> all;
    for (int c : g.landCells) { auto& a = all[g.home[size_t(c)]]; a[0] += hard[size_t(c)], a[1] += earth[size_t(c)], a[2] += 1; }
    for (auto& c : world.countries) if (auto a = all.find(c.id); a != all.end() && a->second[2] > 60) printf("%-24s %8.0f km2  %6.1f made %6.1f earth\n", c.name.c_str(), a->second[2] * 64, a->second[0] / a->second[2] / 0.64, a->second[1] / a->second[2] / 0.64);
    return 0;
}

// Seven years of days, and what is usual: the mean of each half month, for each square of 256 km with land in it.
int climate(const map::Weather& like, const Ground& g, const std::string& to) {
    constexpr int S = map::Weather::kSide;
    const auto w = like.another();
    w->start(1, 1 << 30, calendar::dayOf(1939, 1, 1));
    std::vector<uint8_t> land(size_t(S) * S);
    for (int c : g.landCells) land[size_t(std::clamp(int((g.mapY(c) - map::kY0) / map::kRoot * S), 0, S - 1) * S + std::clamp(int((g.mapX(c) - map::kX0) / map::kRoot * S), 0, S - 1))] = 1;
    static const char* const name[] = {"mean", "night", "mud", "frost", "snow", "ice", "low", "fog", "stuck"};
    std::vector<std::array<std::array<double, 24>, 9>> sum(size_t(S) * S);
    for (int year = 1939; year < 1946; ++year) for (int month = 1; month <= 12; ++month) for (int day = 1; day <= calendar::daysIn(year, month); day += 2) {
        const auto d = w->whole(calendar::dayOf(year, month, day));
        const int k = (month - 1) * 2 + (day > 15);
        for (size_t c = 0; c < sum.size(); ++c) if (land[c]) {
            const double v[] = {d->mean[c] / 10.0, d->least[c] / 10.0, d->mud[c] / 10.0, d->frost[c] / 10.0, d->snow[c] / 10.0, d->ice[c] / 10.0, 50.0 * ((d->low[c] >> 1 & 1) + (d->low[c] >> 2 & 1)), 50.0 * ((d->low[c] >> 5 & 1) + (d->low[c] >> 6 & 1)), d->mud[c] >= 400 || d->snow[c] >= 200 ? 100.0 : 0.0};
            for (int f = 0; f < 9; ++f) sum[c][size_t(f)][size_t(k)] += v[f];
        }
    }
    FILE* f = std::fopen(to.c_str(), "w");
    if (!f) return printf("cannot write %s\n", to.c_str()), 1;
    std::fputs("# What is usual: means of the years 1939 to 1945 for the 24 halves of the months, first half of January to second half of December, in squares of 256 km. Made by out/test_sky climate out of\n"
               "# europe.sky (20th Century Reanalysis, tools/map/weather.py) with the ground as src/map/weather.cpp works it out; do not edit. What the staffs plan by, and the weather itself where there is no europe.sky.\n"
               "# x, y: the square, counted from the south-west corner of the map. mean, night: degrees. mud: per cent. frost, snow, ice: cm. low, fog: per cent of the daylight in which cloud or rain keep dive bombers, and all bombers, on the ground.\n"
               "# stuck: per cent of the days with deep mud or deep snow, on which columns stick: a mean of the mud shows none of its bad days.\n"
               "x\ty\twhat", f);
    for (int k = 0; k < 24; ++k) std::fprintf(f, "\t%d%s", k / 2 + 1, k & 1 ? "b" : "a");
    std::fputs("\n", f);
    double days[24] = {};
    for (int year = 1939; year < 1946; ++year) for (int month = 1; month <= 12; ++month) for (int day = 1; day <= calendar::daysIn(year, month); day += 2) days[(month - 1) * 2 + (day > 15)] += 1;
    for (size_t c = 0; c < sum.size(); ++c) if (land[c]) for (size_t n = 0; n < 9; ++n) {
        std::fprintf(f, "%zu\t%zu\t%s", c % S, c / S, name[n]);
        for (size_t k = 0; k < 24; ++k) std::fprintf(f, "\t%ld", std::lround(sum[c][n][k] / days[k]));
        std::fputs("\n", f);
    }
    return std::fclose(f), 0;
}
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
int cellOf(const Ground& g, double lon, double lat) { double x, y; map::project(lon, lat, x, y); return g.cellAt(x, y); }

// The winter of 1939 in Finland and nothing else: everybody on that border on 30 November, and who comes later is not in it. What it cost: docs/weather.md.
int finland(const Files& files, map::World& world, std::shared_ptr<const Ground> base, uint64_t seed, int days, bool log, bool fair, int where, int wave) {
    Campaign c;
    std::string error;
    std::vector<std::string> notes;
    auto g = std::make_shared<Ground>(*base);
    if (!readStart(files, world, g, c, error, notes, "1939-11-30", "Finland")) return printf("FAIL  %s\n", error.c_str()), 1;
    if (log) for (auto& n : notes) printf("note: %s\n", n.c_str());
    const uint8_t fi = id(c, "Finland"), su = id(c, "Soviet Union");
    c.seed = seed, c.player = log ? fi : 0;                      // --log: with what is told to who leads Finland
    if (fair) c.season = nullptr, c.sky = nullptr;
    // What came to the Isthmus for the second attack in February 1940: some fourteen more divisions by the first of that month. They are not in the files; copies of those of the first day.
    if (wave > 0) {
        const int at = cellOf(*g, 30.35, 59.95);
        int n = 0;
        for (size_t i = 0; i < c.units.size() && n < 14; ++i) if (const Unit u = c.units[i]; u.nation == su && c.types[size_t(u.type)].id == "Soviet rifle division") { Unit k = u; k.id += "_2", k.name += " (second wave)", k.cell = k.target = at, k.ready = c.midnight() + (wave - 14 + n) * 24, k.dug = 0, k.men = k.start = c.types[size_t(u.type)].men; for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].id == "sov_a7") k.hq = int16_t(h); c.later.push_back(k), ++n; }
    }
    Turn t;
    t.hour = c.midnight(), t.nation = su, t.against = fi, t.what = Turn::Enter, t.text = "The Soviet Union attacks Finland";
    c.timeline.push_back(t);
    c.begin();
    for (auto& q : c.hqs) if (q.nation == su && q.level <= 2) q.stance = Stance::Attack; else if (q.nation == fi && q.level <= 2) q.stance = Stance::Hold;
    struct Place { const char* name; double lon, lat; int cell = -1, day = -1; } towns[] = {{"Terijoki", 29.7, 60.2}, {"Summa", 28.95, 60.5}, {"Viipuri", 28.75, 60.71}, {"Taipale", 30.45, 60.65}, {"Kollaa", 32.2, 62.0}, {"Sortavala", 30.69, 61.7}, {"Tolvajarvi", 31.48, 62.28}, {"Suomussalmi", 28.9, 64.89}, {"Kuhmo", 29.5, 64.13}, {"Salla", 28.8, 66.82}, {"Petsamo", 31.2, 69.55}, {"Helsinki", 24.94, 60.17}};
    for (auto& p : towns) p.cell = cellOf(*g, p.lon, p.lat);
    // --where: the Isthmus and Ladoga as a picture. F, S: a division; f, s: whose land; #: works; +: a railway; ~ water.
    auto picture = [&](double lon0, double lat0, double lon1, double lat1) {
        const int a = cellOf(*g, lon0, lat0), b = cellOf(*g, lon1, lat1);
        for (int y = std::max(g->y(a), g->y(b)); y >= std::min(g->y(a), g->y(b)); --y) {
            std::string l;
            for (int x = g->x(a); x <= g->x(b); ++x) {
                const int q = y * g->w + x;
                char k = !g->land[size_t(q)] ? '~' : c.owner[size_t(q)] == fi ? 'f' : c.owner[size_t(q)] == su ? 's' : '?';
                int n = 0;
                for (int i : c.at(q)) if (c.units[size_t(i)].nation == fi || c.units[size_t(i)].nation == su) k = c.units[size_t(i)].nation == fi ? 'F' : 'S', ++n;
                l += k, l += n > 1 ? char('0' + std::min(n, 9)) : c.fort(q) > 0 ? '#' : g->rail[size_t(q)] ? '+' : ' ';
            }
            printf("    %s\n", l.c_str());
        }
    };
    size_t told = 0;
    printf("seed %llu, %s\n%-12s %-34s %-46s %-46s %s\n", static_cast<unsigned long long>(seed), fair ? "without weather" : "with its weather", "", "ground at Summa and Suomussalmi", "Finland: divisions, men, lost, frozen, heart", "Soviet Union: the same, supply and shells", "Finnish squares taken");
    for (int d = 0; d <= days; ++d) {
        if (d % 7 == 0 || d == days) {
            auto side = [&](uint8_t n) {
                int k = 0; int64_t men = 0, heart = 0, bread = 0, ammo = 0;
                for (auto& u : c.units) if (u.nation == n && !u.gone_()) ++k, men += u.men, heart += u.cohesion, bread += u.supply, ammo += u.ammo;
                char s[120]; snprintf(s, sizeof s, "%3d %7lld %7d %6d %4lld, %4lld %4lld", k, static_cast<long long>(men), c.nations[n].dead + c.nations[n].prisoners + c.nations[n].scattered, c.frozen.empty() ? 0 : c.frozen[n], static_cast<long long>(heart / std::max(1, k)), static_cast<long long>(bread / std::max(1, k)), static_cast<long long>(ammo / std::max(1, k)));
                return std::string(s);
            };
            auto lies = [&](int q) { const Soil& s = c.soil(q); char b[80]; snprintf(b, sizeof b, "%3d C %2d cm, %2d cm ice", s.night, s.snow, s.ice); return std::string(b); };
            int lost = 0;
            for (int q : g->landCells) lost += c.law[size_t(q)] == fi && c.owner[size_t(q)] == su;
            printf("%-12s %-34s %-46s %-46s %d\n", dateOf(c.hour / 24).substr(0, 11).c_str(), (lies(towns[1].cell) + "; " + lies(towns[7].cell).substr(0, 12)).c_str(), side(fi).c_str(), side(su).c_str(), lost), fflush(stdout);
        }
        if (where && d % where == 0) {
            picture(27.3, 59.9, 33.4, 62.3);
            const auto comes = c.carried();
            for (auto& q : c.hqs) if ((q.nation == fi || q.nation == su) && q.level == 2) { printf("  %s: %s, plan %d;", q.name.c_str(), q.stance == Stance::Attack ? "attacks" : q.stance == Stance::Hold ? "holds" : "else", int(q.plan)); for (auto& o : q.options) printf(" %s %d (%d %%),", o.name.c_str(), o.score, o.chance); puts(""); }
            if (const auto p = c.offensive(su, fi)) printf("  Moscow: %d = aim %d want %d chance %d fear %d unready %d burden %d ground %d time %d; %s\n", p.u.all(), p.u.aim, p.u.want, p.u.chance, p.u.fear, p.u.unready, p.u.burden, p.u.ground, p.u.time, c.because(p, false).c_str()), printf("    %s from %s, towards %s: odds %d, ready %d, fed %d, lasts %d, needs %d, works %d\n", c.place(p.s.place).c_str(), c.place(p.s.from).c_str(), p.s.goal >= 0 ? c.place(p.s.goal).c_str() : "", p.s.odds, p.s.ready, p.s.fed, p.s.lasts, p.s.needs, p.s.works); else puts("  Moscow: nowhere to attack");
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; (u.nation == fi || u.nation == su) && u.inField()) {
                double lon, lat;
                map::unproject(g->mapX(u.cell), g->mapY(u.cell), lon, lat);
                printf("  %-34s %5.2f %5.2f %6d men, heart %4d bread %4d shells %4d dug %4d cut %3d road %3d %% haul %3d, pace %3d, room %3.0f, %d>%d%s%s\n", u.name.substr(0, 34).c_str(), lon, lat, u.men, u.cohesion, u.supply, u.ammo, u.dug, u.cut, comes[i], c.haul[size_t(u.cell)], c.pace(u, u.cell), 100 * c.room(u, u.cell), int(u.mission), u.target >= 0 ? g->apart(u.cell, u.target) : -1, u.assault >= 0 ? " attacks" : u.reason == Reason::TooStrong ? " too strong" : u.reason == Reason::Neighbours ? " waits for others" : u.reason == Reason::Worn ? " worn" : u.reason == Reason::NoWay ? " no way" : u.reason == Reason::NoSupply ? " no supply" : u.reason == Reason::Tired ? " tired" : "", c.fort(u.cell) > 20 ? ", works" : "");
            }
        }
        // Ten days after the last of them its government has them attack again, whatever it thinks here, where there is no other war to be reckoned with.
        if (wave > 0 && d == wave + 10) for (auto& q : c.hqs) if (q.nation == su && q.id == "sov_a7") q.stance = Stance::Attack, q.plan = Hq::None, q.until = c.hour;
        if (d < days) for (int h = 0; h < 24; ++h) {
            c.step();
            for (auto& p : towns) if (p.day < 0 && p.cell >= 0 && c.owner[size_t(p.cell)] == su) p.day = d;
        }
        if (log) for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; e.weight > 0 || e.what == Event::Lost) printf("  %s %02d:00  %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.text.c_str());
        if (c.nations[fi].fallen) { printf("Finland has no army left on day %d\n", d); break; }
    }
    printf("taken on day:");
    for (auto& p : towns) if (p.day >= 0) printf(" %s %d,", p.name, p.day);
    puts("");
    return 0;
}
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    const std::string what = argc > 1 ? argv[1] : "";
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    if (!ground) return printf("FAIL  %s\n", error.c_str()), 1;
    if (what == "roads" && argc > 2) return roads(world, *ground, argv[2]);
    if (what == "finland") {
        uint64_t seed = 1;
        int days = 105;
        bool log = false, fair = false;
        int where = 0, wave = 63;
        for (int i = 2; i < argc; ++i) if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10); else if (!std::strcmp(argv[i], "--days") && i + 1 < argc) days = std::atoi(argv[++i]); else if (!std::strcmp(argv[i], "--log")) log = true; else if (!std::strcmp(argv[i], "--fair")) fair = true; else if (!std::strcmp(argv[i], "--where") && i + 1 < argc) where = std::atoi(argv[++i]); else if (!std::strcmp(argv[i], "--wave") && i + 1 < argc) wave = std::atoi(argv[++i]);
        return finland(findFiles(argv[0]), world, ground, seed, days, log, fair, where, wave);
    }
    map::Weather sky;
    if (!sky.open(std::string(data) + "/europe.sky", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    if (what == "climate" && argc > 2) return climate(sky, *ground, argv[2]);
    // One war, from its first day; and the same ground on other days, as they were.
    Campaign c;
    std::vector<std::string> notes;
    if (!readStart(findFiles(argv[0]), world, std::make_shared<Ground>(*ground), c, error, notes, "1939-09-01")) return printf("FAIL  %s\n", error.c_str()), 1;
    check(c.season && c.season->ready() && c.sky && !c.ground->hard.empty(), "tables, days and roads are there", double(c.season ? c.season->kits.size() : 0));
    const Ground& g = *c.ground;
    c.player = 0, c.begin();
    Campaign was = c;
    was.skyReal = 1 << 28;                                      // history throughout
    auto on = [&](int y, int m, int d) { was.hour = calendar::dayOf(y, m, d) * 24 + 12, was.weather(); };
    auto mean = [&](double lon, double lat, auto f) { const int m = cellOf(g, lon, lat); double s = 0; int n = 0; for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x) if (const int q = m + y * g.w + x; g.land[size_t(q)]) s += f(q), ++n; return s / std::max(1, n); };
    auto wheels = [&](int q) { return double(was.soil(q).wheels); };
    auto horses = [&](int q) { return double(was.soil(q).horse); };
    on(1939, 9, 5);
    check(mean(19.5, 51.5, wheels) > 95, "Poland, 5 September 1939: lorries at their full pace, per cent", mean(19.5, 51.5, wheels));
    on(1941, 10, 22);
    check(mean(35, 55.4, wheels) < 45 && mean(35, 55.4, horses) > mean(35, 55.4, wheels) + 8, "before Moscow, 22 October 1941: lorries stick, per cent", mean(35, 55.4, wheels));
    check(mean(35, 55.4, horses) > 0, "    horses get on better, per cent", mean(35, 55.4, horses));
    {
        const int q = cellOf(g, 35, 55.4);
        const Unit* lorry = nullptr;
        for (auto& u : was.units) if (was.types[size_t(u.type)].motorised && !was.types[size_t(u.type)].armoured && u.nation == id(was, "Germany")) lorry = &u;
        const int d = lorry ? was.ready(q, *lorry, 60) : -2;
        check(lorry && d > 5 && d < 60, "    the staff expects the frost to carry them in so many days", d);
    }
    on(1941, 12, 1);
    check(mean(35, 55.4, wheels) > 60, "1 December 1941: the frost carries them, per cent", mean(35, 55.4, wheels));
    on(1940, 1, 20);
    check(was.bears(cellOf(g, 28.8, 61.2), 12, false), "lakes of Karelia, 20 January 1940: the ice carries a light tank, cm", was.soil(cellOf(g, 28.8, 61.2)).ice);
    check(was.lit(cellOf(g, 25, 65)) < 28 && was.lit(cellOf(g, 12, 42)) > 38, "    short days in the north, hours of light", was.lit(cellOf(g, 25, 65)) / 4.0);
    // Aircraft and cold.
    on(1941, 7, 10);
    const double summer = mean(35, 55.4, [&](int q) { return double(was.fair(q, false)); });
    double winter = 0;
    int night = 0;
    for (int d = 5; d <= 25; d += 4) { on(1941, 12, d); winter += mean(35, 55.4, [&](int q) { return double(was.fair(q, false)); }) / 6, night = std::min<int>(night, was.soil(cellOf(g, 35, 55.4)).night); }
    check(summer > 60 && winter < 0.7 * summer, "    of a full day's sorties dive bombers fly over Vyazma in December, per cent, and in July " + std::to_string(int(summer)), winter);
    check(night < -15 && was.kit(id(was, "Germany")).coat > night + 5 && was.kit(id(was, "Finland")).coat < was.kit(id(was, "Germany")).coat - 10, "    and the coldest of those nights, for men dressed down to " + std::to_string(was.kit(id(was, "Germany")).coat), night);
    // Marching and supply by it: the same division, the same way.
    {
        const Unit *foot = nullptr, *panzer = nullptr;
        for (auto& u : was.units) if (u.nation == id(was, "Germany")) { if (!foot && was.types[size_t(u.type)].kind == Type::Infantry) foot = &u; if (!panzer && was.types[size_t(u.type)].kind == Type::Panzer) panzer = &u; }
        on(1941, 10, 22);
        const int q = cellOf(g, 35, 55.4), f = was.pace(*foot, q), p = was.pace(*panzer, q);
        check(f > p && p < 60, "    in the mud infantry outmarches a Panzer division: per cent of its own dry pace, against", p);
        on(1941, 1, 20);
        Unit ski = *foot;
        for (size_t t = 0; t < was.types.size(); ++t) if (was.types[t].nation == id(was, "Finland")) { ski.type = int16_t(t), ski.nation = id(was, "Finland"); break; }
        const int s = cellOf(g, 29, 64.9);
        check(was.pace(ski, s) > was.pace(*foot, s) + 10, "    in the snow of Suomussalmi who has skis gets on better by, per cent", was.pace(ski, s) - was.pace(*foot, s));
        check(was.roadTons(s) < was.roadTons(cellOf(g, 6.9, 50.9)) / 5, "    and its roads carry so many tonnes a day", double(was.roadTons(s)));
    }
    // The same numbers whoever asks, in whatever order, and out of a file; without a table of days too.
    {
        Campaign a = c, b = c;
        for (int h = 0; h < 60; ++h) a.step();
        const auto bytes = a.save();
        check(b.load(bytes) && b.hash() == a.hash(), "a war is saved and read again: bytes", double(bytes.size()));
        for (int h = 0; h < 40; ++h) {
            a.step(), b.step();
            if (a.hash() == b.hash()) continue;                 // the hour it goes another way, and who does first
            printf("      after %d hours, at %d o'clock\n", h + 1, a.hour % 24);
            int said = 0;
            for (size_t i = 0; i < a.units.size() && said < 6; ++i) {
                const Unit &x = a.units[i], &y = b.units[i];
                if (x.cell != y.cell || x.target != y.target || x.mission != y.mission || x.supply != y.supply || x.men != y.men || x.wait != y.wait || x.state != y.state || x.sent != y.sent || x.ammo != y.ammo || x.fatigue != y.fatigue)
                    ++said, printf("      %s (%s): cell %d %d, target %d %d, mission %d %d, supply %d %d, men %d %d, wait %d %d, state %d %d, sent %d %d, ammo %d %d, fatigue %d %d\n", x.name.c_str(), a.nations[x.nation].name.c_str(), x.cell, y.cell, x.target, y.target, int(x.mission), int(y.mission), x.supply, y.supply, x.men, y.men, x.wait, y.wait, int(x.state), int(y.state), int(x.sent), int(y.sent), x.ammo, y.ammo, x.fatigue, y.fatigue);
            }
            auto differs = [](const auto& p, const auto& q) { size_t n = p.size() != q.size() ? 1 : 0; for (size_t i = 0; i < std::min(p.size(), q.size()); ++i) n += p[i] != q[i]; return n; };
            printf("      owner %zu, track %zu, flow %zu, haul %zu, stock %zu, events %zu %zu, governments %d, sea %d, overseas %zu %zu\n", differs(a.owner, b.owner), differs(a.track, b.track), differs(a.flow, b.flow), differs(a.haul, b.haul), differs(a.stock, b.stock), a.events.size(), b.events.size(), int(a.cabinets.states.save() != b.cabinets.states.save()), int(a.sea.save() != b.sea.save()), a.overseas.size(), b.overseas.size());
            printf("      squadrons %zu %zu, fleets %zu %zu\n", a.sea.squadrons.size(), b.sea.squadrons.size(), a.sea.fleets.size(), b.sea.fleets.size());
            for (size_t i = 0; i < std::min(a.sea.squadrons.size(), b.sea.squadrons.size()); ++i) if (const auto &x = a.sea.squadrons[i], &y = b.sea.squadrons[i]; x.fleet != y.fleet) printf("      squadron %zu %s (%s): %zu ships %zu, port %d %d, home %d, fleet %d %d %s\n", i, x.name.c_str(), a.nations[x.nation].name.c_str(), x.ships.size(), y.ships.size(), x.port, y.port, x.home, x.fleet, y.fleet, x.fleet >= 0 ? a.sea.fleets[size_t(x.fleet)].name.c_str() : "-");
            const auto p = a.save(), q = b.save();
            size_t at = 0, n = 0;
            while (at < p.size() && at < q.size() && p[at] == q[at]) ++at;
            for (size_t i = 0; i < std::min(p.size(), q.size()); ++i) n += p[i] != q[i];
            printf("      files: %zu and %zu bytes, the first other at %zu (%zu before the end), %zu others:", p.size(), q.size(), at, p.size() - at, n);
            for (size_t i = at > 24 ? at - 24 : 0; i < std::min({p.size(), q.size(), at + 24}); ++i) printf(p[i] == q[i] ? " %d" : " [%d|%d]", p[i], q[i]);
            printf("\n");
            break;
        }
        check(a.hash() == b.hash(), "    and goes on the same", 0);
        {   // A war saved before there was a weather: it has that of its seed from the hour it is opened.
            Campaign old = c, now = c;
            old.season = nullptr, old.sky = nullptr;
            for (int h = 0; h < 30; ++h) old.step();
            const bool opens = now.load(old.save());
            const int there = cellOf(g, 28.8, 61.2);
            Campaign same = c;
            same.hour = now.hour, same.weather();
            check(opens && now.hour == old.hour && now.soil(there).night == same.soil(there).night, "a war saved without a weather opens, and has its seed's from then on: degrees by night", now.soil(there).night);
            now.step();
        }
        Campaign n = c;
        n.sky = nullptr, n.hour = calendar::dayOf(1940, 1, 20) * 24, n.weather();
        const int q = cellOf(g, 28.8, 61.2), cold = n.soil(q).snow;
        n.hour = calendar::dayOf(1940, 7, 20) * 24, n.weather();
        check(cold > 15 && n.soil(q).snow == 0 && n.soil(q).wheels == 100, "without a table of days the seasons are as usual: snow in January, cm", cold);
        Campaign early = c;
        early.start = 0, early.hour = 24 * 20, early.weather();
        check(early.soil(q).snow > 5, "and January 1936, before the table begins, is winter: snow, cm", early.soil(q).snow);
    }
    // What it costs.
    {
        // In turns, a day at a time, and the best of each hour of it: others work on the machine as well.
        Campaign a = c, b = c;
        b.season = nullptr, b.sky = nullptr;
        double with = 0, without = 0;
        for (int day = 0; day < 4; ++day) {
            const Campaign a0 = a, b0 = b;
            double best[2] = {1e9, 1e9};
            for (int k = 0; k < 3; ++k) {
                a = a0, b = b0;
                std::clock_t t = std::clock();
                for (int h = 0; h < 24; ++h) a.step();
                best[0] = std::min(best[0], double(std::clock() - t)), t = std::clock();
                for (int h = 0; h < 24; ++h) b.step();
                best[1] = std::min(best[1], double(std::clock() - t));
            }
            with += best[0], without += best[1];
        }
        printf("      an hour of the war: %.2f ms with weather, %.2f without: %+.1f %%\n", 1000 * with / CLOCKS_PER_SEC / 96, 1000 * without / CLOCKS_PER_SEC / 96, 100 * (with / without - 1));
        const auto t = std::clock();
        int many = 0;
        for (int k = 1; k <= 20; ++k) { was.hour += 24, was.weather(); for (int q : g.landCells) many += was.soil(q).mud; }
        printf("      a day's weather for every square there is: %.2f ms (%d)\n", 1000.0 * double(std::clock() - t) / CLOCKS_PER_SEC / 20, many % 10);
        const auto w = was.sky->another();
        const auto t2 = std::clock();
        for (int k = 1; k <= 20; ++k) w->whole(was.hour / 24 + 30 + k);
        printf("      of it the squares of 256 km: %.2f ms; %zu squares of 8 km\n", 1000.0 * double(std::clock() - t2) / CLOCKS_PER_SEC / 20, g.landCells.size());
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
