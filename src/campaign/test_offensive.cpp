// Everybody may attack (offensive.cpp): small prepared positions, and what the governments make of them. Needs the map: WW2_DATA. Each takes some seconds; none is more than some weeks of war.
//   test_offensive [weak|paris|italy|poland|ask|all] [DAYS] [SEED]
//   test_offensive winter|west [DAYS] [SEED]      not in `all`: the first ninety days with nobody at the table, half a minute; the attack in the west, begun by hand in May 1940 with the armies of October
#include "campaign.hpp"
#include "chancellery.hpp"
#include "diplomacy.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-118s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
bool field(const Campaign& c, const Unit& u) { const Type& t = c.types[size_t(u.type)]; return !u.gone_() && u.inField() && u.state != State::Mobilising && !t.local && t.kind != Type::Fortress; }
void show(const Campaign& c, uint8_t n) {
    if (const auto l = c.stretches(n); !l.empty()) { const auto& s = l[0]; printf("      %s %s: %s %s: brings %d, meets %d, odds %d (window %d), ready %d, fed %d, time %d, stormed %d, lasts %d of %d days, works %d%s, %d divisions\n", dateOf(c.hour / 24).c_str(), c.nations[n].name.c_str(), c.nations[s.foe].name.c_str(), c.beside(s.place).c_str(), s.own, s.meets, s.odds, s.window, s.ready, s.fed, s.time, s.stormed, s.lasts, s.needs, s.works, s.wet ? ", river" : "", s.divisions); }
    for (auto& r : c.resolves) printf("      resolved: %s on %s, %s, %s%s\n", c.nations[r.nation].name.c_str(), c.nations[r.foe].name.c_str(), c.place(r.place).c_str(), dateOf(r.hour / 24).c_str(), r.begun >= 0 ? ", begun" : "");
    if (const auto p = c.offensive(n)) printf("      urge %d = aim %d want %d chance %d unready %d burden %d ground %d time %d: %s\n", p.u.all() / 10, p.u.aim / 10, p.u.want / 10, p.u.chance / 10, p.u.unready / 10, p.u.burden / 10, p.u.ground / 10, p.u.time / 10, c.because(p, p.u.all() >= 500).c_str());
}
int taken(const Campaign& c, uint8_t by, uint8_t of) { int n = 0; for (int q : c.ground->landCells) n += c.law[size_t(q)] == of && (c.owner[size_t(q)] == by || c.friends(by, c.owner[size_t(q)])); return n; }
struct Told { size_t at = 0; void operator()(const Campaign& c) { for (; at < c.events.size(); ++at) { const Event& e = c.events[at]; if (e.what == Event::Word || e.text.find("over to the attack") != std::string::npos || e.text.find("stops its attack") != std::string::npos || e.text.find("gives up its attack") != std::string::npos || e.what == Event::Fallen) printf("      %s: %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str()); } } };
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data", what = argc > 1 ? argv[1] : "all";
    const int days = argc > 2 ? atoi(argv[2]) : 0, seed = argc > 3 ? atoi(argv[3]) : 2;
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    auto begin = [&](const char* country, int run) {
        Campaign c;
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.seed = uint64_t(seed);
        if (!*country) c.player = 0;                            // nobody plays
        if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
        for (int h = 0; h < run * 24; ++h) c.step();
        return c;
    };
    auto run = [&](Campaign& c, int d, Told& h, uint8_t look, int every = 7) { for (int k = 0; k < d; ++k) { if (k % every == 0) show(c, look); for (int i = 0; i < 24; ++i) c.step(); h(c); } };
    auto resolved = [](const Campaign& c, uint8_t n, uint8_t foe) { return std::any_of(c.resolves.begin(), c.resolves.end(), [&](auto& r) { return r.nation == n && r.foe == foe; }); };
    const Ground& g = *ground;
    auto lonlat = [&](int c, double& lon, double& lat) { map::unproject(g.mapX(c), g.mapY(c), lon, lat); };

    // The army is in Poland, and the west is thin: as it was, and with a third of what stood there.
    if (what == "all" || what == "weak") for (const bool weak : {false, true}) {
        Campaign c = begin("", 5);
        const uint8_t de = id(c, "Germany"), fr = id(c, "France");
        printf("--- %s\n", weak ? "a weak German west" : "the German west as it was");
        const auto before = c.offensive(fr);
        if (weak) for (auto& u : c.units) if (u.nation == de && u.inField()) { double lon, lat; lonlat(u.cell, lon, lat); if (lon < 9) u.men /= 3, u.guns = int16_t(u.guns / 3); }
        const auto now = c.offensive(fr);
        if (weak) check(now.u.all() >= before.u.all() + 50 && now.u.all() >= 450, "France weighs it seriously: points", now.u.all() / 10.0);
        Told h{c.events.size()};
        run(c, days ? days : 21, h, fr);
        printf("      squares of Germany in French hands: %d; French dead and wounded %d\n", taken(c, fr, de), c.nations[fr].dead);
    }
    // Germany is beaten in Poland: its armies there are at a quarter, and worn.
    if (what == "all" || what == "poland") {
        Campaign c = begin("", 6);
        const uint8_t de = id(c, "Germany"), pl = id(c, "Poland"), sk = id(c, "Slovakia"), su = id(c, "Soviet Union");
        printf("--- a Germany beaten in Poland\n");
        c.cabinets.power[su] = -1;                              // it does not come in against a winner here
        for (auto& u : c.units) if ((u.nation == de || u.nation == sk) && u.inField()) { double lon, lat; lonlat(u.cell, lon, lat); if (lon > 13) u.men /= 5, u.tanks /= 5, u.guns = int16_t(u.guns / 5), u.cohesion = 300, u.spent = 800, u.dug = 0; }
        for (auto& u : c.units) if (u.nation == pl && u.inField()) u.men = u.start, u.cohesion = 900, u.spent = 0, u.fatigue = 0, u.supply = u.ammo = 1000;
        Told h{c.events.size()};
        bool ever = false;
        for (int k = 0; k < (days ? days : 28); k += 7) run(c, 7, h, pl), ever |= resolved(c, pl, de);
        check(ever, "Poland goes over to the attack", ever);
        check(taken(c, pl, de) > 0, "over the border: squares of Germany in Polish hands", taken(c, pl, de));
    }
    if (what == "winter") {
        Campaign c = begin("", 0);
        const uint8_t de = id(c, "Germany"), fr = id(c, "France"), pl = id(c, "Poland"), gb = id(c, "United Kingdom");
        Told h{c.events.size()};
        int warsaw = -1, end = -1, cell = -1, most = 0;
        for (auto& t : g.cities) if (t.name == "Warszawa" || t.name == "Warsaw") cell = t.cell;
        for (int d = 0; d < (days ? days : 91); ++d) {
            if (d % 7 == 0) show(c, fr), show(c, gb), show(c, de);
            for (int i = 0; i < 24; ++i) c.step();
            h(c);
            if (warsaw < 0 && cell >= 0 && c.owner[size_t(cell)] != pl) warsaw = d;
            if (end < 0 && c.nations[pl].fallen) end = d;
            most = std::max(most, taken(c, fr, de));
            if (d == 29 || d == 60 || d == 90) printf("   %s: squares of Germany in French hands %d (most %d), of France in German hands %d; dead and wounded: French %d, British %d, German %d, Polish %d\n", dateOf(c.hour / 24).c_str(), taken(c, fr, de), most, taken(c, de, fr), c.nations[fr].dead, c.nations[gb].dead, c.nations[de].dead, c.nations[pl].dead);
        }
        printf("   Warsaw on day %d, Poland's end on day %d\n", warsaw, end);
    }
    if (what == "west") {
        Campaign c = begin("", 45);
        const uint8_t de = id(c, "Germany"), fr = id(c, "France"), be = id(c, "Belgium"), nl = id(c, "Netherlands"), lu = id(c, "Luxembourg");
        c.hour = calendar::dayOf(1940, 5, 10) * 24;
        for (uint8_t n : {be, nl}) c.callUp(n, 9);
        Resolve r;
        const auto p = c.prospect(de);
        r.nation = de, r.foe = fr, r.around = true, r.against = 1ull << be | 1ull << nl | 1ull << lu, r.row = c.cabinets.data->row("west"), r.hour = c.hour + 10 * 24, r.place = p.gap;
        c.resolves.push_back(r);
        for (int h = 0; h < 10 * 24; ++h) c.resolves[0].hour = std::max(r.hour, c.hour + 1), c.step();
        for (uint8_t n : {be, nl, lu}) c.declare(de, n);
        Told h{c.events.size()};
        for (int k = 0; k < (days ? days : 35); k += 7) {
            run(c, 7, h, fr);
            show(c, de);
            printf("      squares of France in German hands %d, of Germany in French hands %d; dead and wounded: French %d, German %d\n", taken(c, de, fr), taken(c, fr, de), c.nations[fr].dead, c.nations[de].dead);
        }
    }
    // Italy is at war with Yugoslavia, and nobody has marched.
    if (what == "all" || what == "italy") {
        Campaign c = begin("", 1);
        const uint8_t it = id(c, "Italy"), yu = id(c, "Yugoslavia");
        printf("--- Italy against Yugoslavia\n");
        c.callUp(it, 9), c.callUp(yu, 9);
        for (int h = 0; h < 30 * 24; ++h) c.step();
        c.hour = calendar::dayOf(1940, 5, 1) * 24;
        Turn t;                                                 // war in words only: nobody marches by that, as whoever joins a war for somebody else's sake
        t.hour = c.hour + 24, t.nation = it, t.against = yu, t.what = Turn::War, t.text = "Declares war", t.choice = 1, c.timeline.push_back(t);
        for (int h = 0; h < 48; ++h) c.step();
        Told h{c.events.size()};
        { int f = 0, a = 0, w = 0; for (auto& u : c.units) if (u.nation == it) f += field(c, u), w += u.state == State::Mobilising; for (auto& q : c.hqs) if (q.nation == it && q.level == 2) printf("      %s stance %d at %s\n", q.name.c_str(), int(q.stance), q.cell >= 0 ? c.place(q.cell).c_str() : "-"), ++a; printf("      war %d, field %d, mobilising %d, armies %d\n", c.war(it), f, w, a); }
        bool ever = false;
        for (int k = 0; k < (days ? days : 28); k += 7) run(c, 7, h, it), ever |= resolved(c, it, yu);
        printf("      Italy attacks: %d; squares of Yugoslavia in Italian hands %d, of Italy in Yugoslav hands %d; dead and wounded %d and %d\n", ever, taken(c, it, yu), taken(c, yu, it), c.nations[it].dead, c.nations[yu].dead);
    }
    // Before Paris stands a German army that has fought for weeks.
    if (what == "all" || what == "paris" || what == "ask") {
        const bool ask = what == "ask";
        Campaign c = begin(ask ? "United Kingdom" : "", 14);
        const uint8_t de = id(c, "Germany"), fr = id(c, "France"), pl = id(c, "Poland"), be = id(c, "Belgium"), lu = id(c, "Luxembourg");
        printf("--- a worn-out attacker before Paris%s\n", ask ? ", and the player asks" : "");
        c.declare(de, be), c.declare(de, lu);
        for (auto& u : c.units) if (u.nation == be || u.nation == lu || u.nation == pl) { u.state = State::Captured, u.men = 0; }
        for (uint8_t n : {be, lu, pl}) c.nations[n].fallen = true;
        std::vector<int> his, ours;
        for (int q : g.landCells) {
            double lon, lat;
            lonlat(q, lon, lat);
            const bool wedge = c.law[size_t(q)] == fr && lat > 49.25 && lon > 1 && lon < 6;
            if (wedge || c.law[size_t(q)] == be || c.law[size_t(q)] == lu || c.law[size_t(q)] == pl) c.owner[size_t(q)] = de;
            if (wedge && lat < 49.6) his.push_back(q);
            if (c.law[size_t(q)] == fr && lat <= 49.25 && lat > 49.0 && lon > 0.5 && lon < 5.5) ours.push_back(q);
        }
        auto west = [&](int a, int b) { return g.x(a) != g.x(b) ? g.x(a) < g.x(b) : a < b; };
        std::sort(his.begin(), his.end(), west), std::sort(ours.begin(), ours.end(), west);
        auto line = [&](uint8_t n, const std::vector<int>& to, size_t most, auto&& make) {      // army by army, so that they stand together
            std::vector<int> all;
            for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == n && field(c, c.units[i]) && c.units[i].train == Rail::None && c.units[i].start >= 9000 && c.expedition(c.units[i].hq) < 0) all.push_back(int(i));
            std::stable_sort(all.begin(), all.end(), [&](int a, int b) { return c.ends(c.units[size_t(a)].hq) < c.ends(c.units[size_t(b)].hq); });
            if (all.size() > most) all.resize(most);
            for (size_t k = 0; k < all.size(); ++k) { Unit& u = c.units[size_t(all[k])]; u.cell = u.target = to[k * to.size() / all.size()], u.next = -1, u.path.clear(), u.assault = -1, u.nextTarget = -1, u.mission = Mission::Hold, make(u); if (const int a = c.ends(u.hq); a >= 0) c.hqs[size_t(a)].cell = u.cell; }
            return int(all.size());
        };
        for (auto& u : c.units) if (u.nation == de && field(c, u)) u.men = u.men * 7 / 10, u.cohesion = 500, u.spent = 700, u.fatigue = 600, u.supply = u.ammo = 400;
        const int d = line(de, his, 60, [](Unit& u) { u.men = u.men * 6 / 10, u.tanks /= 3, u.cohesion = 450, u.spent = 750, u.fatigue = 600, u.supply = u.ammo = 350, u.dug = 0; });
        const int f = line(fr, ours, 55, [](Unit& u) { u.men = u.start * 85 / 100, u.cohesion = 850, u.dug = 300, u.supply = u.ammo = 900; });
        for (size_t h = 0; h < c.hqs.size(); ++h) if (auto& q = c.hqs[h]; q.nation == de && q.level <= 2) q.stance = std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.spent >= 750 && u.hq >= 0 && (u.hq == int(h) || c.hqs[size_t(u.hq)].parent == int(h) || c.ends(u.hq) == c.ends(int(h))); }) ? Stance::Attack : Stance::Hold, q.legs.clear(), q.leg = 0;
        for (auto& q : c.hqs) if (q.nation == fr && q.level <= 2) q.stance = Stance::Hold, q.legs.clear(), q.leg = 0, q.plan = Hq::Line;
        c.hour = calendar::dayOf(1940, 6, 20) * 24 + 3;
        for (auto& u : c.units) if (u.state == State::Mobilising) u.ready = std::max(u.ready, c.hour + 24 * 60);
        printf("      %d German and %d French divisions\n", d, f);
        for (int i = 0; i < 24; ++i) c.step();
        Told h{c.events.size()};
        const int lost = taken(c, de, fr);
        if (ask) {
            std::string why;
            for (auto& k : could(c)) if (k.id.starts_with("attack:")) printf("      %s | %s | %s\n", k.id.c_str(), k.title.c_str(), k.text.c_str());
            for (auto& k : deeds(c, fr)) if (k.id.starts_with("attack:")) printf("      on the page of France: %s\n", k.title.c_str());
            check(undertake(c, "attack:" + std::to_string(int(fr)) + ":21", &why), "the player asks France to attack " + why, 1);
            check(!undertake(c, "attack:" + std::to_string(int(fr)) + ":21", &why), "and cannot ask twice: " + why, 1);
        }
        bool ever = false;
        for (int k = 0; k < (days ? days : 28); k += 7) {
            run(c, 7, h, fr), ever |= resolved(c, fr, de);
            Campaign b = c;
            if (!k) check(b.load(c.save()) && b.save() == c.save(), "saved and read: the same", 1);
        }
        if (ask) for (auto& part : country(c, fr).parts) for (auto& l : part.lines) if (part.head == "An attack") printf("      page: %s\n", l.text.c_str());
        check(ever, "France strikes back", ever);
        printf("      squares of France in German hands: %d before, %d after\n", lost, taken(c, de, fr));
    }
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
