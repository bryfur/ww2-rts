// The attack in the west comes out of what the German staff sees (resolve.cpp, States::urge): what stands at the thinnest place either way, works, waters, its own divisions,
// the summer. No date. And whoever leads France changes it by what he does; its divisions roll to the border weeks before. Needs the map: WW2_DATA.   test_resolve [--talk]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-118s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
}  // namespace

int main(int argc, char** argv) {
    const bool talk = argc > 1 && std::string(argv[1]) == "--talk";
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    const auto ground = readGround(world, error);
    const Ground& g = *ground;
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "", "France")) return printf("FAIL  %s\n", error.c_str()), 1;
    c.seed = 2;
    if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    const uint8_t de = id(c, "Germany"), fr = id(c, "France"), be = id(c, "Belgium");
    int rows = 0;
    for (auto& t : c.timeline) rows += t.nation == de && t.hour > c.hour + 48 && (t.what == Turn::Enter || t.what == Turn::War);
    check(!rows, "with a player of France no row of the calendar sends Germany to war after the first days", rows);
    check(!c.prospect(de).foe, "on the first day its staff has nothing to say of France: it is not at war with it", c.prospect(de).foe);
    while (c.since() < 60 * 24) c.step();
    const Campaign early = c;                                   // Poland has fallen, and the winter is quiet
    std::unique_ptr<Campaign> preparing;                        // some days after the attack in the west was resolved
    while (c.since() < 150 * 24) c.step();

    auto said = [&](const char* what, const Campaign::Prospect& p) { if (talk) printf("      %s: round %d by %s (%d), straight %d by %s (%d), ready %d, time %d\n", what, p.around, p.gap >= 0 ? c.place(p.gap).c_str() : "-", p.atGap, p.through, p.gate >= 0 ? c.place(p.gate).c_str() : "-", p.atGate, p.ready, p.time); };
    const Campaign::Prospect was = c.prospect(de);
    said("as it is", was);
    check(was.foe == fr && !was.on && (was.neutrals >> be & 1) && was.around > was.through, "in the winter it weighs both ways, and the one through Belgium is better: tenths of points", was.around - was.through);
    // The field divisions of France, put where he likes.
    std::vector<int> field;
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == fr && u.inField() && u.train == Rail::None && u.state == State::Ready && c.types[size_t(u.type)].kind != Type::Fortress && !c.types[size_t(u.type)].local && c.law[size_t(u.cell)] == fr) field.push_back(int(i));
    auto move = [&](Campaign& a, size_t from, size_t n, int to) { for (size_t k = from; k < from + n && k < field.size(); ++k) a.units[size_t(field[k])].cell = a.units[size_t(field[k])].target = to; };
    std::sort(field.begin(), field.end(), [&](int a, int b) { return g.apart(c.units[size_t(a)].cell, was.gap) > g.apart(c.units[size_t(b)].cell, was.gap); });        // those farthest from the gap first
    {
        Campaign a = c;
        move(a, 0, 14, was.gap);
        const auto p = a.prospect(de);
        said("fourteen divisions into the gap", p);
        check(p.around < was.around - 10 && p.gap != was.gap, "fourteen divisions where it was thinnest: the odds fall and the place is another: tenths of points", was.around - p.around);
    }
    {
        Campaign a = c;
        for (Unit& u : a.units) if (c.friends(fr, u.nation)) u.dug = 0;
        const auto p = a.prospect(de);
        said("without a trench", p);
        check(p.around > was.around, "an army that has not dug in invites it: tenths of points", p.around - was.around);
        a = c;
        for (int i : field) a.units[size_t(i)].experience = int16_t(std::min(1000, a.units[size_t(i)].experience + 250));
        check(a.prospect(de).around < was.around, "and one that has trained puts it off: tenths of points", was.around - a.prospect(de).around);
    }
    {   // The works without anybody in them: straight on becomes the better way.
        Campaign a = c;
        const int far = field.empty() ? 0 : [&] { int best = was.gap; double m = -1; for (int q : g.landCells) if (c.law[size_t(q)] == fr) if (const double d = g.metres(q, was.gate); d > m && g.home[size_t(q)] == fr && g.metres(q, was.gap) < 900e3) m = d, best = q; return best; }();
        for (Unit& u : a.units) if (c.friends(fr, u.nation) && u.inField() && g.apart(u.cell, was.gate) <= 25 && g.apart(u.cell, was.gap) > 12) u.cell = u.target = far;
        const auto p = a.prospect(de);
        said("nobody in the east", p);
        check(p.through > was.through + 20, "a line that nobody holds invites him straight on: tenths of points", p.through - was.through);
    }

    {   // A second great enemy, on land: the same winter with the Soviet Union at war with Germany. Finding 363.
        Campaign a = c;
        const uint8_t su = id(a, "Soviet Union");
        a.declare(su, de);
        for (int i = 0; i < 72; ++i) a.step();
        const auto p = a.prospect(de);
        said("with a war in the east", p);
        check(a.enemies(de, su) && p.around < was.around - 10, "a war in the east leaves it less for the west: tenths of points", was.around - p.around);
    }

    // It resolves by itself, its divisions roll, and the day in the plan is the day of the attack.
    int planned = -1, day = -1, came = -1, there = 0;
    bool same = true, stripped = false;
    while (c.since() < 400 * 24 && came < 0) {
        c.step();
        for (auto& d : c.deployments) if (d.nation == de && d.hour > c.hour && (d.against >> be & 1)) {
            if (planned < 0) { planned = c.hour; Campaign a = c, b = c; same = b.load(a.save()) && a.hash() == b.hash(); for (int i = 0; i < 48; ++i) a.step(), b.step(); same &= a.hash() == b.hash(); }
            day = d.hour;
            if (!preparing && c.hour > planned + 3 * 24) preparing = std::make_unique<Campaign>(c);
            if (!stripped && c.hour > planned + 10 * 24) {      // the east is emptied while it prepares: it keeps its way. Finding 368
                stripped = true;
                for (Unit& u : c.units) if (c.friends(fr, u.nation) && u.inField() && g.apart(u.cell, was.gate) <= 25 && g.apart(u.cell, was.gap) > 12 && c.types[size_t(u.type)].kind != Type::Fortress) u.cell = u.target = was.gap, u.next = -1, u.path.clear();
            }
            there = 0;
            for (int32_t h : d.hqs) for (auto& u : c.units) if (!u.gone_() && u.nation == de) for (int k = u.hq; k >= 0; k = c.hqs[size_t(k)].parent) if (k == h) { ++there; break; }
        }
        if (c.enemies(de, be)) came = c.hour;
    }
    if (talk) printf("      resolved %s, planned for %s, came %s\n", planned < 0 ? "never" : dateOf(planned / 24).c_str(), day < 0 ? "-" : dateOf(day / 24).c_str(), came < 0 ? "never" : dateOf(came / 24).c_str());
    check(came > 0 && planned > 0 && came - planned >= 14 * 24, "played as France Germany attacks by itself in this war, and its armies gather weeks before: days", (came - planned) / 24.0);
    check(came > 0 && std::abs(came - day) <= 36, "on the day that stands in the plan: hours off", came - day);
    check(there >= 20, "divisions in it", there);
    check(same, "saved while it is being prepared and gone on with: the same", 1);
    if (came > 0) {
        for (int i = 0; i < 36; ++i) c.step();
        int legs = 0, off = 0;
        for (auto& h : c.hqs) if (h.nation == de && h.level == 2 && h.stance == Stance::Attack && !h.legs.empty()) ++legs, off += c.resolves.empty() || (h.legs[0].cell != c.resolves[0].place && g.apart(h.legs[0].cell, was.gate) < 12);
        check(!off && stripped, "the way it has resolved is the way it goes, though the other looks better by then: armies that turn", off);
        check(legs > 0, "its fast armies have set out for the thinnest place and the capital: armies", legs);
        int over = 0, looked = 0;                               // whole army groups once stood at Calais on their way to London
        for (int i = 0; i < 30 * 24; ++i) { c.step(); if (c.hour % 24 == 12) for (auto& h : c.hqs) if (h.nation == de && h.level == 2 && h.stance == Stance::Attack && h.cell >= 0 && h.objective >= 0) ++looked, over += !g.byLand(h.cell, h.objective); }
        check(looked > 50 && !over, "and none of its armies wants to go where only ships go: army-days", over);
    }
    // An attack on nobody but those it goes against: it ends when they have fallen, it stops when they are too strong and goes on when they are not, and no count of days ends it (finding 376).
    // From 1936, where outbreak() lets the armies go, as from 1939 (finding 387).
    for (const bool planned : {true, false}) {
        Campaign a = early;
        const uint8_t su = id(a, "Soviet Union");
        a.nations[de].plans = planned;
        Resolve r;
        r.nation = de, r.against = 1ull << su, r.row = a.cabinets.data->row("soviet"), r.hour = a.hour + 24;
        a.resolves.push_back(r);
        for (int h = 0; h < 25; ++h) a.step();
        a.declare(de, su);
        auto look = [&](int& all, int& on) { all = on = 0; for (auto& q : a.hqs) if (q.nation == de && q.level == 2 && q.only == r.against) ++all, on += q.stance == Stance::Attack; };
        for (int h = 0; h < 48; ++h) a.step();
        int all = 0, on = 0;
        look(all, on);
        const std::string whence = planned ? "" : ", without plans of peace";
        check(all > 0, "an attack on the Soviet Union alone" + whence + ": armies that have set out for nobody else", all);
        if (!all) continue;
        for (auto& u : a.units) if (u.nation == su) u.men /= 6, u.tanks /= 6, u.guns = int16_t(u.guns / 6);
        for (int h = 0; h < 45 * 24; ++h) a.step();
        look(all, on);
        const bool stands = !a.nations[su].fallen;
        check(!stands || (on == all && all > 0), "after seven weeks, the enemy weak and unbeaten, they still attack: armies of " + std::to_string(all), on);
        if (!planned || !stands) continue;
        for (auto& u : a.units) if (u.nation == su) u.men = u.start, u.cohesion = 1000; else if (u.nation == de) u.men /= 20, u.guns = 0, u.tanks = 0;
        for (int h = 0; h < 72; ++h) a.step();
        look(all, on);
        check(all > 0 && !on, "against one that is much too strong they stop: armies that go on", on);
        for (auto& u : a.units) if (u.nation == su) u.men /= 20, u.guns = 0, u.tanks = 0; else if (u.nation == de) u.men = u.start;
        for (int h = 0; h < 72; ++h) a.step();
        look(all, on);
        check(all > 0 && on == all, "and go on when he is not: armies of " + std::to_string(all), on);
    }
    // Somebody else stands in its own house while it prepares: the attack rests, once and not every morning, and the war on the neutral does not come. Finding 377.
    if (preparing) {
        Campaign a = *preparing;
        const uint8_t su = id(a, "Soviet Union");
        a.declare(su, de);
        std::vector<std::pair<double, int>> east;
        for (int q : g.landCells) if (a.law[size_t(q)] == de && a.owner[size_t(q)] == de) { double lon, lat; map::unproject(g.mapX(q), g.mapY(q), lon, lat); east.push_back({-lon, q}); }
        std::sort(east.begin(), east.end());
        for (size_t k = 0; k < 60 && k < east.size(); ++k) a.owner[size_t(east[k].second)] = su;
        const size_t heard = a.events.size();
        for (int h = 0; h < 40 * 24; ++h) { a.step(); if (h < 10 * 24) for (size_t k = 0; k < 60 && k < east.size(); ++k) a.owner[size_t(east[k].second)] = su; }
        int trains = 0, left = 0;
        for (size_t k = heard; k < a.events.size(); ++k) trains += a.events[k].nation == de && a.events[k].text.find("goes by rail to the border of Belgium") != std::string::npos;
        for (auto& r : a.resolves) left += r.nation == de && r.foe == fr && r.begun < 0;
        check(!left, "with the Soviet Union in East Prussia the attack in the west is not prepared any more: resolves", left);
        check(trains <= 3, "and armies are not told every morning to go to the border of Belgium: times", trains);
        check(!a.enemies(de, be), "and Belgium is not attacked in the forty days after it", a.enemies(de, be));
    } else check(false, "an attack in the west was prepared", 0);
    printf(failures ? "%d failed\n" : "all good\n", failures);
    return failures != 0;
}
