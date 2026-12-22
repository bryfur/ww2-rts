// The army of peace on 1 January 1936: every regiment in its own town, a day in the barracks, and the same for whoever watches and whoever comes later. Needs the map: WW2_DATA or ~/ww2-data.
//   test_peace --find France      what is to be seen of one country that morning, for taking pictures: barracks by town, airfields
#include "calendar.hpp"
#include "deploy.hpp"
#include "map/land.hpp"
#include "map/world.hpp"
#include "rear.hpp"
#include "camp.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <numeric>
#include <set>
using namespace campaign;

namespace {
int faults = 0;
void check(bool ok, const std::string& what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what.c_str(), got), faults += !ok; }
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    if (!ground || !readStart(files, world, ground, c, error, notes, "1936-01-01") || !battlefield::readLayout(files.oob, c, layout, error)) return printf("%s\n", error.c_str()), 1;
    deploy::Chart chart(world);
    if (argc > 2 && std::string(argv[1]) == "--find") {
        const std::string who = argv[2];
        double lon, lat;
        deploy::Losses losses;
        std::map<std::string, int> models;
        auto camps = [&](double x, double y) { return deploy::camps(chart, deploy::glimpse(c, losses, x, y, {}, true, &layout), layout, {}, world.bases, 3000); };
        for (auto& u : c.units) if (!u.gone_() && c.nations[u.nation].name == who) if (const auto it = layout.quarters.find(u.id); it != layout.quarters.end()) {
            printf("%s, %d men:", u.name.c_str(), u.men);
            std::set<std::pair<int, int>> seen;
            for (auto& q : it->second) if (seen.insert({int(q.x), int(q.y)}).second) {
                const auto y = chart.yard(q.x, q.y, q.place);
                map::unproject(y.at.x, y.at.y, lon, lat), printf(" %.4f:%.4f:420", lon, lat);
                if (q.job == "line" && q.number % 3 == 0) { const auto t = chart.camp(y); map::unproject(t.at.x, t.at.y, lon, lat), printf(" (camp %.4f:%.4f%s)", lon, lat, battlefield::Layout::inCamp(layout.restsOf(who), q, calendar::dayOf(1936, 7, 7)) ? ", there on 7 July" : ""); }
                for (auto& t : camps(y.at.x, y.at.y).things) ++models[t.name];
            }
            puts("");
        }
        std::map<int, int> at;
        for (auto& w : c.wings) if (w.planes > 0 && c.nations[w.nation].name == who) at[w.cell] += w.planes;
        for (auto [cell, n] : at) {
            const auto q = camps(c.ground->mapX(cell), c.ground->mapY(cell));
            double x = 0, y = 0;
            int k = 0;
            std::map<std::string, int> types;
            for (auto& p : q.planes) if (c.ground->cellAt(p.stand.x, p.stand.y) == cell) x += p.stand.x, y += p.stand.y, ++k, ++types[p.name];
            if (k) map::unproject(x / k, y / k, lon, lat); else map::unproject(c.ground->mapX(cell), c.ground->mapY(cell), lon, lat);
            printf("field %.4f:%.4f:900 %d of %d aircraft (%zu about there, %d told to stand elsewhere):", lon, lat, k, n, q.planes.size(), std::accumulate(q.elsewhere.begin(), q.elsewhere.end(), 0, [](int a, auto& e) { return a + e.second; }));
            for (auto& [t, m] : types) printf(" %d %s,", m, t.c_str());
            puts("");
        }
        printf("models:");
        for (auto& [n, k] : models) printf(" %d %s,", k, n.c_str());
        return puts(""), 0;
    }
    check(layout.parts.empty(), "nobody stands where he stood on 1 September 1939", double(layout.parts.size()));
    int lodged = 0, units = 0, towns = 0, crowded = 0, bad = 0, wet = 0, yards = 0;
    double steep = 0;
    std::vector<deploy::Point> all;
    for (auto& u : c.units) if (!u.gone_() && u.home) {
        ++units;
        const auto it = layout.quarters.find(u.id);
        if (it == layout.quarters.end() || it->second.empty()) continue;
        ++lodged;
        std::set<std::pair<int, int>> seen;
        for (auto& q : it->second) seen.insert({int(q.x / 3000), int(q.y / 3000)});
        towns += seen.size() > 1;
        const auto& nation = c.nations[u.nation].name;
        if (nation != "Germany" && nation != "Poland") continue;        // the yards of two countries are enough to look at
        for (auto& q : it->second) {
            const auto y = chart.yard(q.x, q.y, q.place);
            ++yards, bad += chart.cover(y.at.x, y.at.y) != sim::Open || chart.road(y.at.x, y.at.y), wet += chart.cover(y.at.x, y.at.y) == sim::Water;
            for (auto& o : all) crowded += std::hypot(o.x - y.at.x, o.y - y.at.y) < 180;
            all.push_back(y.at);
            double lo = 1e9, hi = -1e9;
            for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) { const double h = chart.height(y.at.x + i * 100, y.at.y + j * 90); lo = std::min(lo, h), hi = std::max(hi, h); }
            steep += hi - lo;
        }
    }
    printf("       %d divisions and brigades in peace, %d with barracks, %d of them in several towns; %d yards of Germany and Poland\n", units, lodged, towns, yards);
    check(lodged == units, "every division of peace has barracks", units - lodged);
    check(towns > 60, "many have regiments in other towns", towns);
    check(bad * 50 <= yards, "yards in a house, a wood or on a road", bad), check(!wet, "yards in the water", wet);
    check(crowded * 30 <= yards, "pairs of yards that lie in one another", crowded);
    check(steep / std::max(1, yards) < 6, "metres from the lowest to the highest corner of a yard, the mean", steep / std::max(1, yards));

    // Who has the day off: a Sunday is a day like any other in the Soviet Union of 1936, and the 1st of May one in Italy.
    {
        using L = battlefield::Layout;
        auto off = [&](const char* who, int y, int m, int d) { return L::dayOff(layout.restsOf(who), calendar::dayOf(y, m, d)); };
        check(off("Germany", 1936, 3, 1) == L::Off && off("Germany", 1936, 2, 29) == L::Short && off("Germany", 1936, 3, 2) == L::Work && off("Germany", 1936, 5, 1) == L::Off, "Germany: Sunday, Saturday, Monday, 1 May");
        check(off("Soviet Union", 1936, 3, 1) == L::Work && off("Soviet Union", 1936, 3, 6) == L::Off && off("Soviet Union", 1936, 3, 30) == L::Off && off("Soviet Union", 1936, 11, 7) == L::Off, "Soviet Union: no Sunday, but the 6th and the 30th");
        check(off("Soviet Union", 1940, 7, 6) == L::Short && off("Soviet Union", 1940, 7, 7) == L::Off, "and Sundays again from the end of June 1940");
        check(off("Italy", 1936, 4, 21) == L::Off && off("Italy", 1936, 5, 1) == L::Work && off("France", 1936, 7, 14) == L::Off && off("United Kingdom", 1936, 1, 1) == L::Work && off("Spain", 1936, 4, 14) == L::Off && off("Spain", 1939, 4, 14) == L::Work, "Italy, France, Britain, Spain");
    }
    // In summer regiments lie under canvas: in July the Red Army's all, of a French division one in three, and nobody in January.
    {
        int lie[2][2] = {}, near = 0, all = 0, wet_ = 0;
        for (auto& u : c.units) if (u.home && !u.gone_()) if (const auto it = layout.quarters.find(u.id); it != layout.quarters.end()) for (auto& q : it->second) if (q.job == "line") {
            const auto& who = c.nations[u.nation].name;
            if (who != "Soviet Union" && who != "France") continue;
            ++lie[who == "France"][0], lie[who == "France"][1] += battlefield::Layout::inCamp(layout.restsOf(who), q, calendar::dayOf(1936, 7, 10));
            near += battlefield::Layout::inCamp(layout.restsOf(who), q, 0);
            if (q.number % 3) continue;
            const auto y = chart.yard(q.x, q.y, q.place), t = chart.camp(y);
            ++all, wet_ += chart.cover(t.at.x, t.at.y) != sim::Open || std::hypot(t.at.x - y.at.x, t.at.y - y.at.y) < 300;
        }
        check(lie[0][1] == lie[0][0] && lie[1][1] * 2 < lie[1][0] && lie[1][1] * 5 > lie[1][0], "battalions of " + std::to_string(lie[0][0]) + " Soviet and " + std::to_string(lie[1][0]) + " French ones in camp in July", lie[0][1] + lie[1][1]);
        check(!near, "and in January", near);
        check(wet_ * 20 <= all, "camps of " + std::to_string(all) + " on bad ground, or in the barracks", wet_);
    }
    // Works of concrete by the year: what the troops find is what the map draws.
    {
        int apart = 0, days = 0, west[3] = {}, k = 0;
        for (const int day : {calendar::dayOf(1936, 1, 1), calendar::dayOf(1938, 9, 20), calendar::dayOf(1939, 9, 1)}) {
            world.setDay(day), ++days;
            std::map<uint8_t, int> drawn, found;
            for (auto& f : world.forts) if (f.state != map::Fort::Old && f.state != map::Fort::Disarmed && f.strength > 0) for (size_t n = 0; n < c.nations.size(); ++n) if (c.nations[n].name == f.nation)
                for (auto& b : map::pillboxes(f)) drawn[uint8_t(n)] += world.built(f) >= 1 || map::unit32(map::mix32(int32_t(b.x), int32_t(b.y), 87)) < world.built(f);
            for (auto& [n, all] : layout.concrete) for (auto& w : *all) found[n] += w.when.by(day);
            for (size_t n = 0; n < c.nations.size(); ++n) { const int a = drawn[uint8_t(n)], b = found[uint8_t(n)]; if (a != b) ++apart, printf("       %s, %s: %d drawn, %d for the troops\n", calendar::words(day).c_str(), c.nations[n].name.c_str(), a, b); if (c.nations[n].name == "Germany") west[k] = b; }
            ++k;
        }
        world.setDay(calendar::dayOf(1936, 1, 1));
        check(!apart, "countries whose works are others on the map than for their troops, on " + std::to_string(days) + " days", apart);
        check(west[0] < west[1] && west[1] < west[2], "German works in January 1936, September 1938 and 1939: " + std::to_string(west[0]) + ", " + std::to_string(west[1]) + ",", west[2]);
        std::vector<std::string> none;
        for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].id == "ger_d3") {
            const auto r = deploy::unfold(layout, c, int(i), none);
            check(r.concrete && int(r.concrete->size()) == west[0], "and a German division of that January knows only those", r.concrete ? double(r.concrete->size()) : -1);
        }
    }
    // Divisions raised after the first day live in barracks as well, each in its own yards.
    {
        Campaign later = c;
        const size_t before = later.units.size();
        for (size_t i = 0, n = 0; i < before && n < 3; ++i) if (later.units[i].id == "ger_d3" || later.units[i].id == "ger_d1" || later.units[i].id == "pol_d14") {
            Unit u = later.units[i];
            u.id = "raised:" + std::to_string(++n), u.name = "new " + u.name, u.been.clear();
            later.units.push_back(u), later.units.push_back(u), later.units.back().id += "b";
        }
        std::set<std::pair<int, int>> places;
        int all = 0, none = 0;
        std::vector<std::string> notes_;
        for (size_t i = before; i < later.units.size(); ++i) {
            const deploy::Roll r = deploy::unfold(layout, later, int(i), notes_);
            none += r.lodges.empty();
            for (auto& q : r.quarters) { const auto y = chart.yard(q.x, q.y, q.place); places.insert({int(y.at.x / 60), int(y.at.y / 60)}), ++all; }
        }
        check(later.units.size() == before + 6 && !none, "divisions raised later without barracks", none);
        check(int(places.size()) * 10 >= all * 9, "and each battalion has a yard of its own, of " + std::to_string(all), double(places.size()));
    }

    // A week of three divisions, minute by minute.
    for (const char* id : {"ger_d3", "pol_d14", "fra_d11"}) for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].id == id) {
        std::vector<std::string> none;
        const deploy::Roll roll = deploy::unfold(layout, c, int(i), none);
        deploy::Division d(chart, c.ground, roll, c.units[i]);
        int out[7] = {}, night = 0, marches = 0, apart = 0, jumps = 0;
        double far = 0, off = 0;
        std::vector<deploy::Division::Body> was;
        std::vector<deploy::Point> home_;
        const int monday = 12 * 1440;                           // 13 January 1936: the 6th is a day off in Poland
        for (int m = monday; m < monday + 7 * 1440; ++m) {
            d.to(m);
            const auto& now = d.bodies();
            const int day = (m - monday) / 1440, t = m % 1440;
            for (size_t k = 0; k < now.size(); ++k) if (now[k].here) {
                if (now[k].out > 0) out[day]++, night += t < 420 || t > 1080, marches += now[k].moving;
                if (k < was.size() && was[k].here && std::hypot(now[k].at.x - was[k].at.x, now[k].at.y - was[k].at.y) > roll.companies[k].pace * 1.1 + 2) ++jumps;
                if (m == monday) home_.push_back(now[k].at);
                else if (home_.size() > k) far = std::max(far, std::hypot(now[k].at.x - home_[k].x, now[k].at.y - home_[k].y));
            }
            was = now;
            if (m % 211 == 0) {                                 // somebody who looks here for the first time
                deploy::Division e(chart, c.ground, roll, c.units[i]);
                e.to(m);
                for (size_t k = 0; k < now.size(); ++k) { const double w = std::hypot(e.bodies()[k].at.x - now[k].at.x, e.bodies()[k].at.y - now[k].at.y); off = std::max(off, w), apart += e.bodies()[k].here != now[k].here || e.bodies()[k].out != now[k].out; }
            }
        }
        printf("%s: hours of companies out of doors, Monday to Sunday: %d %d %d %d %d %d %d\n", c.units[i].name.c_str(), out[0] / 60, out[1] / 60, out[2] / 60, out[3] / 60, out[4] / 60, out[5] / 60, out[6] / 60);
        check(out[0] > 0 && out[5] < out[0] + out[1] && !out[6], "  they march out on weekdays, less on Saturday, never on Sunday", out[6]);
        check(!night, "  nobody at night", night), check(marches > 0, "  and one sees them on the road", marches);
        check(!jumps, "  nobody jumps", jumps), check(far > 800 && far < 9000, "  how far they go, metres", far);
        check(off < 1 && !apart, "  whoever comes later finds everybody where he was seen", off);
    }
    // What stands and who works in the yards of the 3rd Division: a weekday morning, a Sunday, the night.
    deploy::Losses losses;
    for (auto [day, hour, busy] : {std::tuple{5, 9, true}, {11, 9, false}, {5, 23, false}}) {
        Campaign w = c;
        w.hour = day * 24 + hour;
        const auto& q = layout.quarters.at("ger_d3")[0];
        const auto g = deploy::glimpse(w, losses, q.x, q.y);
        const auto camps = deploy::camps(chart, g, layout, {}, world.bases, 7600);
        int squads = 0, gates = 0;
        for (auto& k : camps.crews) squads += k.folk == deploy::Squad, gates += k.folk == deploy::Gate;
        printf("%s, %02d:00: %zu things, %d squads on the squares, %d gates\n", calendar::words(day).c_str(), hour, camps.things.size(), squads, gates);
        check(camps.things.size() > 100, "  the houses stand", double(camps.things.size())), check(gates > 3, "  sentries at the gates", gates), check((squads > 3) == busy, "  drill when there is drill", squads);
    }
    printf("%d failures\n", faults);
    return faults > 0;
}
