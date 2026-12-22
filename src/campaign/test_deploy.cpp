// Where the companies of a division are, over the first days of the war: that nobody jumps, nobody stands in the water, that
// it does not matter who looked before, and that a battle finds them where they were seen. Needs the map: WW2_DATA or ~/ww2-data.
//   test_deploy [--days N] [--every N] [--watch NAME] [--from DAY]
#include "deploy.hpp"
#include "fights.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
using namespace campaign;

namespace {
int faults = 0;
void check(bool ok, const char* what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what, got), faults += !ok; }
using Clock = std::chrono::steady_clock;
double since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }
const char* const kinds[] = {"rest", "line", "assault", "march", "loading", "riding", "unloading", "battle", "gone", "garrison"};
}  // namespace

int main(int argc, char** argv) {
    int days = 3, every = 25, from = -1;                         // from -1: the first days, and then some of the second week, when marches have become long
    std::string watch;
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!std::strcmp(argv[i], "--days")) days = std::atoi(argv[i + 1]);
        if (!std::strcmp(argv[i], "--every")) every = std::atoi(argv[i + 1]);
        if (!std::strcmp(argv[i], "--from")) from = std::atoi(argv[i + 1]);
        if (!std::strcmp(argv[i], "--watch")) watch = argv[i + 1];
    }
    const char* data = std::getenv("WW2_DATA");
    const char* home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    if (!ground || !readStart(files, world, ground, c, error, notes) || !battlefield::readLayout(files.oob, c, layout, error)) return printf("%s\n", error.c_str()), 1;
    deploy::Chart chart(world), other(world);
    uint8_t germany = 0;
    for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == "Germany") germany = uint8_t(i);

    {   // The troops of a war use the roads of its day, whatever day the map shows: over the Vistula at Swidry Male, by a bridge that was opened in the summer of 1939.
        double ax, ay, bx, by;
        map::project(21.150, 52.125, ax, ay), map::project(21.206, 52.125, bx, by);
        auto far = [&](int day, int shown) { deploy::Chart one(world); one.on(day), world.setDay(shown); const double l = one.way({ax, ay}, {bx, by})->length(); world.setDay(calendar::dayOf(1939, 9, 1)); return l; };
        const int before = calendar::dayOf(1938, 6, 1), after = calendar::dayOf(1939, 9, 1);
        const double none = far(before, before), there = far(after, after);
        check(far(before, after) == none && far(after, before) == there, "a way does not hang on the day the map shows: metres without the bridge", none);
        deploy::Chart both(world);
        both.on(before);
        const double first = both.way({ax, ay}, {bx, by})->length();
        both.on(after);
        // Crossroads, barracks and camps are kept as well. Where a road has been opened in between, a chart that was there before must find what a new one finds.
        double mx, my;                                          // the road over the Hollandsch Diep at Moerdijk, of November 1936
        map::project(4.6369, 51.7172, mx, my);
        const int shut = calendar::dayOf(1936, 6, 1), open = calendar::dayOf(1937, 6, 1);
        const auto lines = world.roads(mx - 8000, my - 8000, mx + 8000, my + 8000, map::RoadClass::Track, open);
        int looked = 0, other_ = 0, moved = 0;
        for (auto& l : lines) if (l.opened > world.quarter(shut) && looked < 40) {
            const double x = l.xy[l.size() / 2 * 2], y = l.xy[l.size() / 2 * 2 + 1];              // on it: nothing is nearer once it is there
            deploy::Chart old(world), fresh(world);
            old.on(shut);
            const deploy::Point was = old.crossroads(x, y);
            const deploy::Chart::Yard yard = old.yard(x, y, 0), camp = old.camp(yard);
            old.on(open), fresh.on(open);
            const deploy::Point is = old.crossroads(x, y), would = fresh.crossroads(x, y);
            const deploy::Chart::Yard y1 = old.yard(x, y, 0), y2 = fresh.yard(x, y, 0), c1 = old.camp(yard), c2 = fresh.camp(yard);
            ++looked, moved += was.x != is.x || was.y != is.y;
            other_ += is.x != would.x || is.y != would.y || y1.at.x != y2.at.x || y1.at.y != y2.at.y || c1.at.x != c2.at.x || c1.at.y != c2.at.y;
            (void)camp;
        }
        check(looked > 0 && moved > 0 && !other_, "crossroads, barracks and camps by a road opened since: as a war read from a file finds them; places that moved", moved);
        printf("       %d pieces of road opened since\n", looked);
        check(first == none && both.way({ax, ay}, {bx, by})->length() == there, "nor on what has been looked up before: metres with it", there);
    }
    // Every division has somebody to show, of every nation.
    int empty = 0, most = 0, companies = 0;
    std::map<std::string, int> without;
    for (size_t i = 0; i < c.units.size(); ++i) {
        std::vector<std::string> n;
        const auto r = deploy::unfold(layout, c, int(i), n);
        empty += r.companies.empty(), most = std::max(most, int(r.companies.size())), companies += int(r.companies.size());
        if (!n.empty()) ++without[c.types[size_t(c.units[i].type)].id];
    }
    check(!empty, "divisions without a company", empty);
    check(most < 500, "companies in the largest", most);
    printf("       %zu divisions, %d companies; stand-ins for %zu types:", c.units.size(), companies, without.size());
    for (auto& [n, k] : without) printf(" %s (%d);", n.c_str(), k);
    puts("");
    for (auto* name : {"31st Infantry Division", "1st Panzer Division", "1st Light Division", "10th Infantry Division", "Volhynian Cavalry Brigade", "5th Rifle Division"}) for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].name == name) {
        std::vector<std::string> n;
        const deploy::Division d(chart, c.ground, deploy::unfold(layout, c, int(i), n), c.units[i]);
        printf("       on the road, %s (%s):", name, c.nations[c.units[i].nation].name.c_str());
        for (double l : d.columns()) printf(" %.1f km", l / 1000);
        puts("");
        break;
    }

    struct Seen { int unit; std::unique_ptr<deploy::Division> live; std::vector<deploy::Division::Body> was; };
    std::vector<Seen> seen;
    double worst = 0, apart = 0, moved = 0, build = 0, buildMost = 0, stepping = 0;
    int jumps = 0, wet = 0, close = 0, built = 0, moving = 0, all = 0, settled = 0, hurried = 0;
    int riding = 0, rolling = 0, most_ = 0, nowhere = 0, back = 0, rides = 0;
    double fastest = 0, offLine = 0;
    std::string who;
    for (int first : from < 0 ? std::vector<int>{0, 9} : std::vector<int>{from}) {
    while (c.since() < first * 24) c.step();
    seen.clear();
    for (size_t i = 0; i < c.units.size(); ++i) if (watch.empty() ? int(i) % (first == from ? every : first ? every * 2 + 21 : every) == 0 && !c.units[i].gone_() : c.units[i].name.find(watch) != std::string::npos) {
        std::vector<std::string> n;
        seen.push_back({int(i), std::make_unique<deploy::Division>(chart, c.ground, deploy::unfold(layout, c, int(i), n), c.units[i]), {}});
    }
    for (const int end = c.hour + days * 24; c.hour < end;) {
        const int hour = c.hour;
        for (auto& s : seen) {
            const Unit& u = c.units[size_t(s.unit)];
            auto t0 = Clock::now();
            if (std::vector<std::string> n; true) {             // corps troops come and go: then the list is another one
                auto roll = deploy::unfold(layout, c, s.unit, n);
                const auto& old = s.live->roll().companies;
                bool same = roll.companies.size() == old.size();
                for (size_t k = 0; same && k < old.size(); ++k) same = roll.companies[k].troop == old[k].troop;
                if (!same) {
                    s.live = std::make_unique<deploy::Division>(chart, c.ground, std::move(roll), u);
                    s.live->to(hour * 60 - 1);
                    const auto& now = s.live->bodies();
                    for (size_t k = 0; k < std::min(s.was.size(), now.size()); ++k) if (s.live->roll().companies[k].troop < 0 && s.was[k].here && now[k].here) moved = std::max(moved, std::hypot(s.was[k].at.x - now[k].at.x, s.was[k].at.y - now[k].at.y));
                    s.was = now;
                }
            }
            s.live->hear(u);
            for (int m = hour * 60; m < hour * 60 + 60; ++m) {
                s.live->to(m);
                const auto& now = s.live->bodies();
                for (size_t k = 0; k < s.was.size(); ++k) if (s.was[k].here && now[k].here) {
                    const double d = std::hypot(now[k].at.x - s.was[k].at.x, now[k].at.y - s.was[k].at.y), may = s.live->roll().companies[k].pace + 1;
                    if (d > worst) worst = d, who = s.live->roll().companies[k].name;
                    hurried += d > may;
                    if (d > may * 4 + 1) { if (++jumps < 8) printf("       %s jumps %.0f m at %d %02d:%02d, %s\n", s.live->roll().companies[k].name.c_str(), d, m / 1440 + 1, m / 60 % 24, m % 60, kinds[s.live->post().kind]); }
                }
                s.was = now;
            }
            stepping += since(t0);
            for (auto& b : s.was) all += b.here, moving += b.here && b.moving, settled += b.here && b.settled;
            if (!watch.empty()) {
                const auto& p = u.been.back();
                double x = 0, y = 0; int n = 0, mv = 0;
                for (auto& b : s.was) if (b.here) x += b.at.x, y += b.at.y, ++n, mv += b.moving;
                double lon, lat;
                map::unproject(x / std::max(1, n), y / std::max(1, n), lon, lat);
                printf("%d %02d:00 %-9s cell %d next %d gone %d facing %d slot %d/%d, kept %zu; companies %d around %.3f %.3f, %d moving\n", hour / 24 + 1, hour % 24, kinds[p.kind], p.cell, p.next, p.gone, p.facing, p.slot, p.slots, u.been.size(), n, lon, lat, mv);
            }
            if ((hour + s.unit) % 7 == 0 || !watch.empty()) {                     // somebody who looks here for the first time; at times with nothing in his chart
                std::vector<std::string> n;
                t0 = Clock::now();
                deploy::Division d(built % 3 ? chart : other, c.ground, deploy::unfold(layout, c, s.unit, n), u);
                d.to(hour * 60 + 59);
                const double took = since(t0);
                build += took, buildMost = std::max(buildMost, took), ++built;
                if (took > 0.3) printf("       %.1f s for %s, %s; kept %zu from %d, now %d\n", took, u.name.c_str(), kinds[d.post().kind], u.been.size(), u.been.front().hour, hour);
                double off = 0;
                if (!watch.empty()) for (size_t k = 0; k < s.was.size(); ++k) if (const double q = std::hypot(s.was[k].at.x - d.bodies()[k].at.x, s.was[k].at.y - d.bodies()[k].at.y); q > 1) printf("         %s %.0f m, moving %d %d, column %d %d, settled %d %d\n", d.roll().companies[k].name.c_str(), q, s.was[k].moving, d.bodies()[k].moving, s.was[k].column, d.bodies()[k].column, s.was[k].settled, d.bodies()[k].settled);
                for (size_t k = 0; k < s.was.size(); ++k) if (s.was[k].here || d.bodies()[k].here) off = std::max(off, s.was[k].here != d.bodies()[k].here ? 1e6 : std::hypot(s.was[k].at.x - d.bodies()[k].at.x, s.was[k].at.y - d.bodies()[k].at.y));
                if (off > 60) printf("       %s is %.0f m from where it was seen, %d %02d:59, %s; kept %zu from %d\n", u.name.c_str(), off, hour / 24 + 1, hour % 24, kinds[d.post().kind], u.been.size(), u.been.front().hour);
                apart = std::max(apart, off);
                for (size_t k = 0; k < s.was.size(); ++k) if (s.was[k].here && s.was[k].settled) {
                    if (chart.cover(s.was[k].at.x, s.was[k].at.y) == sim::Water && wet++ % 200 == 0) printf("       %s rests in the water, %s\n", s.live->roll().companies[k].name.c_str(), kinds[s.live->post().kind]);
                    for (size_t j = 0; j < k; ++j) if (s.was[j].here && s.was[j].settled && std::hypot(s.was[k].at.x - s.was[j].at.x, s.was[k].at.y - s.was[j].at.y) < 60 && close++ % 10 == 0) printf("       %s and %s on one spot, %s\n", s.live->roll().companies[k].name.c_str(), s.live->roll().companies[j].name.c_str(), kinds[s.live->post().kind]);
                }
            }
        }
        for (auto& u : c.units) if (u.train >= Rail::Loading && !u.gone_()) {
            ++riding;
            const auto t = deploy::trains(chart, *c.ground, u, hour * 60 + 30);
            most_ = std::max(most_, int(t.size())), nowhere += t.empty();
            for (auto& q : t) {
                fastest = std::max(fastest, q.now - q.before), back += q.now < q.before;
                const deploy::Point at = q.line->point(q.now), rail = chart.station(at.x, at.y);
                offLine += std::hypot(at.x - rail.x, at.y - rail.y) > 60, ++rolling;
            }
            if (!t.empty() && u.train == Rail::Riding && (rides++ % 40) == 0) {
                const deploy::Point at = t[0].line->point(t[0].now);
                double lon, lat;
                map::unproject(at.x, at.y, lon, lat);
                printf("       %d %02d:30 %s: %zu trains, the first at %.4f:%.4f, %.0f km behind it the last\n", hour / 24 + 1, hour % 24, u.name.c_str(), t.size(), lon, lat, (t[0].now - t.back().now) / 1000);
            }
        }
        c.step();
    }
    }
    printf("       %d division-hours by rail, %d trains, at most %d of one division\n", riding, rolling, most_);
    check(fastest < 1200 && !back, "the fastest train, metres a minute", fastest);
    check(offLine * 20 <= rolling, "trains off the line, where the map has a gap in it", offLine);
    check(nowhere * 7 <= riding, "divisions on the railway without a train", nowhere);
    printf("       %zu divisions for %d days: %d company-hours, %.0f %% moving, %.0f %% in their places, %d company-minutes in a hurry; %.1f s of walking\n", seen.size(), days, all, 100.0 * moving / std::max(1, all), 100.0 * settled / std::max(1, all), hurried, stepping);
    check(!jumps, "jumps", jumps);
    printf("       the fastest: %s, %.0f m in a minute\n", who.c_str(), worst);
    check(apart <= 100, "metres between who has watched all the time and who comes now, at most", apart);
    check(moved <= 2, "metres its own companies move because others have joined it", moved);
    check(!wet, "companies resting in the water", wet);
    check(close < 20, "pairs of companies on the same spot", close);
    printf("       a division seen for the first time: %.0f ms on average, %.0f at most\n", 1000 * build / std::max(1, built), 1000 * buildMost);

    // Saved, loaded and asked again; and a battle that opens now.
    const uint64_t before = c.hash();
    Campaign d = c;
    check(d.load(c.save()) && d.hash() == before, "saved and loaded");
    int fights = 0;
    for (auto& k : battlefield::clashes(c, germany)) {
        if (++fights > 3) break;
        std::vector<int> in = k.attackers;
        in.insert(in.end(), k.defenders.begin(), k.defenders.end());
        std::vector<std::vector<deploy::Division::Body>> was;
        for (int i : in) {
            std::vector<std::string> n;
            deploy::Division a(chart, c.ground, deploy::unfold(layout, c, i, n), c.units[size_t(i)]);
            a.to(c.hour * 60), was.push_back(a.bodies());
        }
        Campaign e = c;
        auto f = battlefield::raise(world, chart, layout, e, k, error);
        if (!f.battle) { check(false, error.c_str()); continue; }
        int far = 0, out = 0, n = 0;
        double off = 0;
        const double side = f.battle->ground.w * f.battle->ground.cell - 200;
        for (auto& s : f.tie.shares) for (size_t j = 0; j < s.companies.size(); ++j) {
            const auto& m = f.battle->companies[size_t(s.companies[j])];
            const size_t who = size_t(std::find(in.begin(), in.end(), s.unit) - in.begin());
            int number = s.numbers[j];
            if (s.troop >= 0) {                                 // lent to it: behind its own in the list
                std::vector<std::string> none;
                const auto r = deploy::unfold(layout, c, s.unit, none);
                for (size_t q = 0; q < r.companies.size(); ++q) if (r.companies[q].troop == s.troop && r.companies[q].number == s.numbers[j]) number = int(q);
                if (sim::types[m.type].branch == sim::Branch::Train) continue;
            }
            const auto& b = was[who][size_t(number)];
            const double q = std::hypot(f.scene.x + m.x / 10.0 - b.at.x, f.scene.y + m.y / 10.0 - b.at.y);
            const bool in = b.at.x > f.scene.x + 200 && b.at.y > f.scene.y + 200 && b.at.x < f.scene.x + side && b.at.y < f.scene.y + side;
            out += !in, far += in && q > 40 && b.settled, ++n, off = std::max(off, q);
        }
        printf("       %s: %d companies, %d of them from beyond its ground, at most %.0f m from where they were seen\n", c.place(k.cell).c_str(), n, out, off);
        check(far * 50 <= n, "of those in their places more than 40 m", far);
        // It is fought for two hours and given back: they stay where it left them, and walk on from there.
        for (int m = 0; m < 120; ++m) f.battle->step();
        for (int h = 0; h < 2; ++h) e.step();
        deploy::leave(e, layout, f.tie, *f.battle), e.close(battlefield::settle(e, f.tie, *f.battle));
        double gap = 0, leap = 0;
        for (auto& s : f.tie.shares) if (s.troop < 0 && !e.units[size_t(s.unit)].gone_()) {
            std::vector<std::string> none;
            Campaign later = e;
            deploy::Division a(chart, later.ground, deploy::unfold(layout, later, s.unit, none), later.units[size_t(s.unit)]);
            a.to(f.battle->tick);
            for (size_t j = 0; j < s.companies.size(); ++j) if (const auto& m = f.battle->companies[size_t(s.companies[j])]; !m.gone())
                gap = std::max(gap, std::hypot(f.tie.x + m.x / 10.0 - a.bodies()[size_t(s.numbers[j])].at.x, f.tie.y + m.y / 10.0 - a.bodies()[size_t(s.numbers[j])].at.y));
            auto before_ = a.bodies();
            for (int m = f.battle->tick + 1; m < f.battle->tick + 300; ++m) {
                if (m % 60 == 0) later.step(), a.hear(later.units[size_t(s.unit)]);
                a.to(m);
                for (size_t q = 0; q < before_.size(); ++q) if (before_[q].here && a.bodies()[q].here) {
                    const double d = std::hypot(before_[q].at.x - a.bodies()[q].at.x, before_[q].at.y - a.bodies()[q].at.y);
                    if (d > 1801 && leap <= 1801) printf("       %s leaps %.0f m at %d %02d:%02d, %s\n", a.roll().companies[q].name.c_str(), d, m / 1440 + 1, m / 60 % 24, m % 60, kinds[a.post().kind]);
                    leap = std::max(leap, d);
                }
                before_ = a.bodies();
            }
        }
        check(gap < 2, "metres between where the battle left them and where they are seen after it", gap);
        check(leap <= 2001, "the longest step in the five hours after it, metres a minute", leap);
    }
    {   // The armies of 1 January 1936 have companies of their own year, and fight with them.
        Campaign w;
        battlefield::Layout then;
        std::vector<std::string> n;
        if (!readStart(files, world, ground, w, error, n, "1936-01-01") || !battlefield::readLayout(files.oob, w, then, error)) return printf("FAIL  %s\n", error.c_str()), 1;
        std::map<std::string, int> lent;
        for (size_t i = 0; i < w.units.size(); ++i) if (n.clear(), deploy::unfold(then, w, int(i), n); !n.empty()) ++lent[w.types[size_t(w.units[i].type)].id];
        int own = 0;
        for (auto& [name, k] : lent) for (auto* done : {"French", "British", "German", "Soviet", "Italian", "Spanish"}) own += name.rfind(done, 0) == 0;
        printf("       1936: stand-ins for %zu types:", lent.size());
        for (auto& [name, k] : lent) printf(" %s (%d);", name.c_str(), k);
        puts("");
        check(!own, "types of 1936 that fight with another army's companies though they have their own", own);
        uint8_t by = 0, him = 0;
        for (size_t i = 0; i < w.nations.size(); ++i) if (w.nations[i].name == "France") by = uint8_t(i); else if (w.nations[i].name == "Germany") him = uint8_t(i);
        w.cabinets = {}, w.callUp(by, 9), w.callUp(him, 9);
        Turn t;
        t.hour = w.hour + 24 * 20, t.nation = by, t.against = him, t.what = Turn::Enter, t.text = "Attacks", t.choice = 1;
        w.timeline.push_back(t);
        std::vector<battlefield::Clash> met;
        for (int h = 0; h < 24 * 40 && met.empty(); ++h) w.step(), met = battlefield::clashes(w, him);
        check(!met.empty(), "hours after 1 January 1936 when France, sent into Germany, meets somebody", w.since());
        if (!met.empty()) {
            battlefield::Fights f(world, then);
            const bool led = f.lead(w, met[0].attackers[0], w.hour * 60) > 0;
            for (int h = 0; led && h < 3; ++h) f.until(w.hour * 60 + 60, 2), w.step(), f.hour(w);
            std::map<std::string, int> there;
            if (led && !f.list.empty()) for (auto& q : f.list[0].battle->companies) ++there[sim::types[q.type].name];
            int early = 0;
            printf("       in that battle:");
            for (auto& [name, k] : there) printf(" %s (%d);", name.c_str(), k), early += name.find(", 1936") != std::string::npos ? k : 0;
            puts("");
            check(early > 5, "companies of 1936 in it", early);
        }
    }
    check(c.hash() == before, "looking changes nothing");
    puts(faults ? "FAILED" : "passed");
    return faults != 0;
}
