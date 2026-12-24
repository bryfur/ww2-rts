// A war in the desert: Italy and Britain between Tripoli and Suez, begun by hand on the second day. Whether it reaches Libya and Egypt, whether armies live by their ports, roads and
// wells, and whether an army sent into the sand goes hungry. Needs the map with the south: WW2_DATA. Some 20 seconds.
//   test_desert [DAYS] [SEED] [say] [june]
// italy, britain: that country is the player's, and everything it has within 400 km of the frontier goes by his order: to Mersa Matruh, or to Tobruk. How far does it get before supply stops it?
//   test_desert --save FILE.war      a war that was begun before the map had the south: does it open on the old ground, and go on?
// june: as things stood on 10 June 1940, with nobody else at war: France has fallen, and Italy's divisions have come over (ten more stand in Libya). Do the staffs strike, and how far do they get?
#include "campaign.hpp"
#include "map/world.hpp"
#include "war.hpp"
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
    bool say = false, june = false, italy = false, britain = false;
    int wait = 0;                                               // waitN: so many days for the depots before they go
    for (int i = 3; i < argc; ++i) say |= std::string(argv[i]) == "say", june |= std::string(argv[i]) == "june", italy |= std::string(argv[i]) == "italy", britain |= std::string(argv[i]) == "britain", wait = std::string(argv[i]).starts_with("wait") ? std::atoi(argv[i] + 4) : wait;
    int bad = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s %s\n", ok ? "ok   " : "FAIL ", what.c_str()), fflush(stdout), bad += !ok; };
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    if (!map::ball::southern) return puts("this map has no south: nothing to test"), 0;
    auto ground = readGround(world, error);
    if (argc > 2 && std::string(argv[1]) == "--save") {
        savefile::File f;
        if (!savefile::read(argv[2], f, error)) return printf("FAIL %s\n", error.c_str()), 1;
        const auto none = battlefield::open(world, findFiles(argv[0]), *ground, f, nullptr, error);
        printf("on the ground with the south: %s\n", none ? "it opens" : error.c_str());
        const auto north = readGround(world, error, false, true);
        const auto old = battlefield::open(world, findFiles(argv[0]), *north, f, nullptr, error);
        check(none || old, old ? "it opens on the ground of before" : "on the ground of before: " + error);
        if (!old) return 1;
        Campaign& w = *old->campaign;
        const int from = w.hour;
        int men = 0, after = 0;
        for (auto& u : w.units) men += !u.gone_();
        for (int h = 0; h < 72; ++h) w.step();
        for (auto& u : w.units) after += !u.gone_();
        check(w.hour == from + 72 && w.owner.size() == north->size() && w.bound.empty(), "and goes on for three days: " + std::to_string(men) + " divisions and brigades, then " + std::to_string(after) + "; no land in the south takes part");
        return bad > 0;
    }
    std::string file;                                           // write=FILE.war: that situation for the game, to be played on as Italy
    for (int i = 3; i < argc; ++i) if (std::string(argv[i]).starts_with("write=")) file = argv[i] + 6;
    Campaign own;
    std::unique_ptr<battlefield::War> war;
    std::vector<std::string> notes;
    if (!ground || (file.empty() ? !readStart(findFiles(argv[0]), world, ground, own, error, notes, "1939-09-01", "") : !(war = battlefield::begin(world, findFiles(argv[0]), *ground, {"1939-09-01", "Italy", 0, false}, nullptr, error)))) return printf("FAIL %s\n", error.c_str()), 1;
    Campaign& c = war ? *war->campaign : own;
    c.seed = argc > 2 ? uint64_t(std::atoi(argv[2])) : 2;
    if (!war) c.player = 0;
    if (june) c.hour = calendar::dayOf(1940, 6, 10) * 24, c.timeline.clear();
    if (june && !war) c.start = c.hour;
    if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    const Ground& g = *c.ground;
    auto id = [&](const char* n) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
    const uint8_t it = id("Italy"), uk = id("United Kingdom"), lby = id("Libya"), egy = id("Egypt"), pal = id("Palestine");
    auto where = [&](int q) { double lon, lat; map::unproject(g.mapX(q), g.mapY(q), lon, lat); char b[40]; snprintf(b, sizeof b, "%.1f E %.1f N", lon, lat); return std::string(b); };
    auto at_ = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return g.cellAt(x, y); };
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
    if (june) {
        c.nations[id("France")].fallen = true;
        int more = 0;                                           // from Italy to the 10th and the 5th Army: seven and three
        for (auto& u : c.units) if (u.nation == it && !u.gone_() && more < 10 && c.types[size_t(u.type)].men >= 9000 && c.types[size_t(u.type)].kind == Type::Infantry && !south(u) && u.cell >= 0) {
            const bool east = more < 7;
            static const double at[10][2] = {{24.95, 31.77}, {24.95, 31.77}, {23.9, 32.05}, {23.9, 32.05}, {23.2, 32.25}, {22.6, 32.72}, {20.85, 32.5}, {13.3, 32.8}, {12.8, 32.7}, {14.2, 32.55}};
            double x, y;
            map::project(at[more][0], at[more][1], x, y);
            for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].name == (east ? "XXI Corps" : "XX Corps") && c.hqs[h].nation == it) u.hq = int16_t(h);
            u.cell = u.camp = u.target = g.cellAt(x, y), u.state = State::Ready, u.ready = 0, u.men = u.start, u.path.clear(), ++more;
        }
        for (auto& u : c.units) if (south(u) && u.nation == uk) u.men = u.start = c.types[size_t(u.type)].men, u.state = State::Ready, u.ready = 0;
    }
    const std::vector<uint8_t> before = c.owner;
    for (int h = 0; h < 48; ++h) c.step();
    check(c.enemies(it, uk), "Italy and Britain are at war");
    check(c.enemies(uk, lby) && c.enemies(it, egy) && c.enemies(it, pal), "and with them Libya, Egypt and Palestine");
    if (say) list("the third day");
    double lon_ = 27.2, lat_ = 31.32;                          // goal=LON:LAT
    for (int i = 3; i < argc; ++i) if (std::string(argv[i]).starts_with("goal=")) std::sscanf(argv[i], "goal=%lf:%lf", &lon_, &lat_);
    if (const int goal_ = at_(lon_, lat_); war) {
        if (italy) {                                            // the 10th Army is sent to Mersa Matruh, and the file is written some hours before it stops by itself: what it says is then heard in the game
            Directive d;
            d.stance = Stance::Attack, d.objective = goal_, d.price = Directive::Steady;
            bool each = false;                                  // each: not the army is told, but all its divisions, one by one
            for (int i = 3; i < argc; ++i) each |= std::string(argv[i]) == "each";
            if (each) for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == it && !u.gone_() && south(u) && g.metres(u.cell, at_(25.0, 31.6)) < 400e3 && c.types[size_t(u.type)].men > 5000) c.order(int(i), Mission::Attack, goal_);
            for (size_t h = 0; h < c.hqs.size() && !each; ++h) if (c.hqs[h].name == "10th Army" && c.hqs[h].nation == it) if (const Reply r = c.direct(int(h), d); !r) printf("   the order is not taken: %s\n", words(r.answer));
            Campaign other = c;
            size_t heard = other.events.size();
            int stops = -1;
            for (int h = 0; h < 60 * 24 && stops < 0; ++h) {
                other.step();
                for (; heard < other.events.size(); ++heard) if (const Event& e = other.events[heard]; e.nation == it && e.weight >= 2 && (each ? e.what == Event::Stuck || e.what == Event::FallsBack : e.text.find("10th Army") != std::string::npos)) { if (say) printf("   %s: %s\n", calendar::words(e.hour / 24).c_str(), e.text.c_str()); if (e.text.find("has stopped") != std::string::npos || e.text.find("cannot feed") != std::string::npos || (each && e.text.find("Sidi Barrani") != std::string::npos)) stops = h; }
            }
            if (say) for (auto& u : other.units) if (u.nation == it && !u.gone_() && south(u) && g.x(u.cell) > g.x(at_(24.0, 32.0))) printf("   then %-40s %-15s bread %4d%s%s\n", u.name.c_str(), other.place(u.cell).c_str(), u.supply, u.reason == Reason::None ? "" : ", ", words(u.reason));
            check(stops >= 0, "the attack stops by itself after " + std::to_string(stops / 24) + " days");
            for (int h = 0; h < stops - 18; ++h) c.step();
        } else for (int h = 0; h < days * 24; ++h) c.step();
        war->seconds = c.hour * 3600, war->eve = false;
        savefile::File f;
        f.head.line = "Italy, " + calendar::words(c.hour / 24), f.head.minutes = int64_t(c.hour - calendar::dayOf(1939, 9, 1) * 24) * 60;
        battlefield::save(*war, f);
        check(savefile::write(file, f, error), "written: " + file + " " + error);
        return bad > 0;
    }
    std::vector<int> sent;
    const uint8_t me = italy ? it : britain ? uk : uint8_t(0);
    const int goal = italy ? at_(27.2, 31.32) : at_(23.96, 32.05);
    if (me) {
        c.player = me;
        for (int h = 0; h < wait * 24; ++h) c.step();
        if (wait) { printf("%d days later, depots:", wait); for (auto& q : c.dumps) printf(" %s %s %d,", c.nations[q.nation].name.c_str(), c.place(q.cell).c_str(), q.tons); puts(""); }
        for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && !u.gone_() && south(u) && g.metres(u.cell, at_(25.0, 31.6)) < 400e3 && c.types[size_t(u.type)].men > 2500) {
            if (const Reply r = c.order(int(i), Mission::Attack, goal)) sent.push_back(int(i)); else printf("   %s does not go: %s\n", u.name.c_str(), words(r.answer));
        }
        printf("%zu go to %s. %s\n", sent.size(), c.place(goal).c_str(), c.tells(c.living(me, goal)).c_str());
    }
    size_t told = c.events.size();
    const auto t0 = std::chrono::steady_clock::now();
    int fights = 0;
    for (int d = 0; d < days; ++d) {
        for (int h = 0; h < 24; ++h) c.step();
        if (me && d % 4 == 3) for (int i : sent) { const Unit& u = c.units[size_t(i)]; printf("   day %2d  %-42s %-15s %5.0f km from it, men %5d, bread %4d shells %4d fuel %4d, tired %3d%s%s\n", d + 3, u.name.c_str(), where(u.cell).c_str(), g.metres(u.cell, goal) / 1000, u.gone_() ? 0 : u.men, u.supply, u.ammo, u.fuel, u.fatigue, u.assault >= 0 ? ", fights" : "", u.reason != Reason::None ? (std::string(", ") + words(u.reason)).c_str() : ""); }
        if (say && d % 5 == 4) { printf("   depots:"); for (auto& q : c.dumps) printf(" %s %s %d,", c.nations[q.nation].name.c_str(), c.place(q.cell).c_str(), q.tons); puts(""); }
        for (; told < c.events.size(); ++told) if (const Event& e = c.events[told]; e.cell >= 0 && world.inSouth(g.mapX(e.cell), g.mapY(e.cell))) { ++fights; if (say) printf("   day %d, %s: %s\n", d + 3, where(e.cell).c_str(), e.text.c_str()); }
    }
    printf("%d days in %.1f s\n", days, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    if (say) list("at the end");
    if (say) for (uint8_t n : {it, uk}) {
        const auto push = c.offensive(n);
        for (auto& k : c.stretches(n)) printf("    a stretch: at %s against %s, %d divisions, odds %d, own %d, meets %d\n", where(k.place).c_str(), c.nations[k.foe].name.c_str(), k.divisions, k.odds, k.own, k.meets);
        printf("--- %s, an attack: odds %d, fed %d, ready %d, divisions %d, place %s; %s\n", c.nations[n].name.c_str(), push.s.odds, push.s.fed, push.s.ready, push.s.divisions, push.s.place >= 0 ? where(push.s.place).c_str() : "none",
               push ? (std::to_string(push.u.all()) + ": aim " + std::to_string(push.u.aim) + " want " + std::to_string(push.u.want) + " chance " + std::to_string(push.u.chance) + " unready " + std::to_string(push.u.unready) + " burden " + std::to_string(push.u.burden) + " ground " + std::to_string(push.u.ground) + " time " + std::to_string(push.u.time) + "; " + c.because(push, false)).c_str() : "none");
        for (size_t k = 0; k < c.units.size(); ++k) if (const Unit& u = c.units[k]; u.nation == n && !u.gone_() && !south(u) && u.state == State::Ready && c.types[size_t(u.type)].men >= 9000 && u.train == Rail::None) {
            for (int quay : n == it ? std::vector<int>{at_(20.1, 32.1), at_(13.2, 32.85), at_(23.96, 32.05)} : std::vector<int>{at_(29.95, 31.2)}) if (const auto r = c.considerVoyage(int(k), quay, true); true)
            printf("    %s by sea: %s, lands in %d hours, %d of a thousand lost, %d ships\n", u.name.c_str(), r.ok ? "yes" : r.no.c_str(), r.lands, r.men, r.ships);
            break;
        }
        printf("    capital of Egypt %d, of Libya %d; convoys %d\n", c.seat(egy), c.seat(lby), c.convoys(n));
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
    const int port = at_(20.1, 32.0), road = at_(20.24, 30.74), sand = at_(24.5, 28.0);
    if (say) for (auto [name, n, lon, lat] : {std::tuple{"Sidi Barrani", it, 25.92, 31.6}, {"Sidi Barrani", uk, 25.92, 31.6}, {"Matruh", it, 27.24, 31.34}, {"Bardia", uk, 25.08, 31.75}, {"Tobruk", it, 23.96, 32.05}, {"El Agheila", it, 19.2, 30.25}, {"El Agheila", uk, 19.2, 30.25}, {"Bir Hacheim", it, 23.48, 31.6}})
        if (const auto l = c.living(n, at_(lon, lat)); true) printf("   %-12s for %-14s %s [%d tons, %d a division, %d km, why %d, port %d]\n", name, c.nations[n].name.c_str(), c.tells(l).c_str(), l.tons, l.want, l.km, int(l.why), l.port);
    if (say) for (auto [name, lon, lat] : {std::tuple{"Tripoli", 13.15, 32.8}, {"Homs", 14.2, 32.55}, {"Misurata", 15.05, 32.3}, {"Buerat", 15.7, 31.35}, {"Sirte", 16.6, 31.15}, {"Nofilia", 17.8, 30.55}, {"El Agheila", 19.2, 30.2}, {"Agedabia", 20.24, 30.74}, {"Benghazi", 20.15, 32.05}, {"Derna", 22.6, 32.7}, {"Tobruk", 23.95, 31.95}, {"Bardia", 25.05, 31.7}, {"Sollum", 25.2, 31.5}, {"Sidi Barrani", 25.9, 31.55}, {"Matruh", 27.2, 31.25}, {"Alamein", 28.95, 30.75}})
        if (const int q = at_(lon, lat); q >= 0) printf("   %-12s land %d of %-14s road %3d dry %3d haul %3d flow %3d\n", name, g.land[size_t(q)], c.nations[c.owner[size_t(q)]].name.c_str(), g.road[size_t(q)], g.dry[size_t(q)], c.haul[size_t(q)], c.flow[size_t(q)]);
    check(port >= 0 && c.flow[size_t(port)] >= 90, "at Benghazi the road brings " + std::to_string(int(c.flow[size_t(port)])) + " of a hundred");
    check(road >= 0 && c.flow[size_t(road)] >= 30, "at Agedabia, 160 km down the coast road, " + std::to_string(int(c.flow[size_t(road)])));
    check(sand >= 0 && c.flow[size_t(sand)] == 0, "in the sand sea " + std::to_string(int(c.flow[size_t(sand)])));
    puts(bad ? "FAILED" : "passed");
    return bad > 0;
}
