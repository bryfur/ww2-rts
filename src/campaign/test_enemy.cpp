// An enemy worth fighting: five short wars on one front each, held against history or common sense. What a staff does when its front breaks, whether the odds see what stands there, and what
// comes of it. Needs the map with the south: WW2_DATA. Some seconds to a minute each; docs/enemy.md says what the marks are and what came out.
//   test_enemy [a|b|c|d|e|f|h|m|p|s]... [--seed S] [--days D] [--log] [--trace] [--why] [--cut] [--dry]
//     a  the west in September 1939, and a French player sends everything he has at Cologne
//     b  the west from 10 May 1940, everybody led by his staff
//     c  the desert, 9 December 1940: a small quick force against a large one in camps
//     d  Germany stands on the defence in Poland in October 1939, and Poland attacks with twice its strength
//     e  Italy against Yugoslavia, and nobody else
//     f  Finland from 30 November 1939, and nobody else
//     p  September 1939 as it was: what must not be lost over the others
//     h  what his armies ask a player in a month, who signs the first course of their staffs each time
//     m  the rivers of the squares about Warsaw, Sedan, on the Bzura and the Vuoksi, and what they cost
//     s  ten attacks, each in a war of its own: the odds on the slip and the outcome
//   --cut: every division that was without a way home for a day, how it stood then, and what became of it; --dry: as if there were no rivers, as it was from 21 to 24 December 2026
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
using namespace campaign;

namespace {
struct Args { uint64_t seed = 1; int days = 0; bool log = false, trace = false, why = false, cut = false, dry = false; } args;
map::World world;
std::shared_ptr<Ground> base;
Files files;
int off = 0;

uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
int at(const Ground& g, double lon, double lat) { double x, y; map::project(lon, lat, x, y); return g.cellAt(x, y); }
bool field(const Campaign& c, const Unit& u) { const Type& t = c.types[size_t(u.type)]; return u.inField() && u.state != State::Mobilising && !t.local && t.kind != Type::Fortress; }
void mark(const char* war, const std::string& what, const std::string& should, double low, double high, double got) {        // one line of the table
    const bool ok = got >= low && got <= high;
    off += !ok;
    printf("| %s | %-58s | %-34s | %9.0f | %s |\n", war, what.c_str(), should.c_str(), got, ok ? "ok " : "OFF"), fflush(stdout);
}

Campaign begin(const char* start, const char* country) {
    Campaign c;
    std::string error;
    std::vector<std::string> notes;
    if (!readStart(files, world, base, c, error, notes, start, country)) printf("FAIL  %s\n", error.c_str()), exit(1);
    if (args.why) for (auto& n : notes) printf("   note: %s\n", n.c_str());
    c.seed = args.seed;
    if (!*country) c.player = 0;
    if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    return c;
}
// Only these fight, and only their governments have a say: everybody else is at home, and has nobody under arms.
void only(Campaign& c, std::initializer_list<uint8_t> who) {
    for (int n = 1; n < kNations; ++n) if (std::find(who.begin(), who.end(), uint8_t(n)) == who.end()) {
        if (c.cabinets) c.cabinets.power[size_t(n)] = -1;
        for (Unit& u : c.units) if (u.nation == n) u.state = State::Disbanded;
    }
    c.timeline.clear(), c.passages.clear();
}
void war(Campaign& c, uint8_t by, uint8_t on, bool enters) {
    Turn t;
    t.hour = c.hour, t.nation = by, t.against = on, t.what = enters ? Turn::Enter : Turn::War, t.text = enters ? "attacks" : "declares war", t.choice = 1;
    c.timeline.push_back(t);
}

// Who is cut off, and what becomes of him: an episode begins with the first hour without a way home and counts when it has lasted a day.
struct Cuts {
    struct One { int unit = 0, nation = 0, from = 0, end = -1, land = 0, gap = 0, men = 0, heart = 0, went = 0, cell = 0; bool own = false, lost = false; std::string how; };
    std::vector<One> all;
    std::vector<int> open;                                      // [unit]: of all, -1
    int began = -1;
    void hour(const Campaign& c) {
        const Ground& g = *c.ground;
        if (began < 0) began = c.hour;
        open.resize(c.units.size(), -1);
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (int& k = open[i]; k >= 0) {
                One& o = all[size_t(k)];
                if (u.gone_()) o.end = c.hour, o.lost = true, o.how = u.state == State::Captured ? "gave up" : u.state == State::Interned ? "interned" : u.state == State::Destroyed ? "destroyed" : "gone", o.went = g.apart(o.cell, u.endCell >= 0 ? u.endCell : u.cell), k = -1;
                else if (u.cut == 0 && u.inField()) o.end = c.hour, o.how = "free", o.went = g.apart(o.cell, u.cell), k = -1;
                else if (u.state == State::OnShip) o.end = c.hour, o.how = "by sea", k = -1;
            } else if (u.cut >= 24 && field(c, u) && u.start >= 5000) {
                One o;
                o.unit = int(i), o.nation = u.nation, o.from = c.hour, o.men = u.men, o.heart = u.cohesion, o.cell = u.cell, o.own = c.law[size_t(u.cell)] == u.nation;
                const auto land = c.landOf(u.nation, {u.cell});
                o.gap = 99;
                for (int q : g.landCells) if (land[size_t(q)]) ++o.land; else if (c.friends(u.nation, c.owner[size_t(q)])) o.gap = std::min(o.gap, g.apart(q, u.cell));
                k = int(all.size()), all.push_back(o);
            }
        }
    }
    void tell(const Campaign& c) const {
        for (int n = 1; n < kNations; ++n) {
            int many = 0, free_ = 0, sea = 0, lost = 0, men = 0, still = 0;
            for (auto& o : all) if (o.nation == n) ++many, free_ += o.how == "free", sea += o.how == "by sea", lost += o.lost, men += o.lost ? o.men : 0, still += o.end < 0;
            if (many) printf("   cut off for a day, %s: %d times a division; free again %d, by sea %d, lost %d (%d men), still shut in %d\n", c.nations[size_t(n)].name.c_str(), many, free_, sea, lost, men, still);
        }
        if (args.cut) for (auto& o : all) printf("      day %5.1f %-34s %-22s land %5d, own side %2d squares off, %s soil, %5d men, heart %4d: %s after %.1f days, %d squares on\n", (o.from - began) / 24.0, c.units[size_t(o.unit)].name.substr(0, 34).c_str(), c.place(o.cell).substr(0, 22).c_str(), o.land, o.gap, o.own ? "own    " : "foreign", o.men, o.heart, o.end < 0 ? "shut in" : o.how.c_str(), ((o.end < 0 ? c.hour : o.end) - o.from) / 24.0, o.went);
    }
};

// What is counted in every one of them: how far the attackers have come, what it cost both, and what the defenders did about it.
struct Duel {
    Campaign& c;
    Nations in, out;                                            // the attackers', the defenders' countries, bits
    std::vector<int32_t> front;                                 // our side of the border on the day it began
    std::vector<uint8_t> was;                                   // whose each square was
    std::vector<int32_t> lost0, caught0;
    size_t told = 0;
    int began = 0;
    // depth: kilometres the foremost of the attackers' divisions stands beyond the old front.
    int deepest = 0, tip = -1, broke = -1, blows = 0, shut = 0, saved = 0;
    double near0 = 0, near4 = -1, near8 = -1;                   // the defenders' strength within 60 km of the spearhead against the attackers' there, per cent: on the day the front broke, four and eight days later
    std::set<int> struck, rode, cut, left, lostUnits;
    std::vector<int32_t> hits;
    Cuts cuts;
    Duel(Campaign& w, Nations a, Nations b) : c(w), in(a), out(b), was(w.owner), began(w.hour), hits(w.units.size(), -1) {
        const Ground& g = *c.ground;
        for (int q : g.landCells) if (in.has(was[size_t(q)])) for (int d = 0; d < 8; ++d) if (const int k = g.step(q, d); k >= 0 && g.land[size_t(k)] && !in.has(was[size_t(k)])) { front.push_back(q); break; }
        for (auto& n : c.nations) lost0.push_back(n.dead), caught0.push_back(n.prisoners + n.interned + n.scattered);
        told = c.events.size();
    }
    int km(int q) const { double m = 1e18; for (int f : front) m = std::min(m, c.ground->metres(f, q)); return int(m / 1000); }
    int dead(Nations who) const { int s = 0; for (int n = 1; n < kNations; ++n) if (who.has(n)) s += c.nations[size_t(n)].dead - lost0[size_t(n)]; return s; }
    int caught(Nations who) const { int s = 0; for (int n = 1; n < kNations; ++n) if (who.has(n)) s += c.nations[size_t(n)].prisoners + c.nations[size_t(n)].interned + c.nations[size_t(n)].scattered - caught0[size_t(n)]; return s; }
    int taken() const { int s = 0; for (int q : c.ground->landCells) s += !in.has(was[size_t(q)]) && in.has(c.owner[size_t(q)]); return s; }
    int depth() {                                               // now; and where
        int best = 0, many = 0;
        tip = -1;
        for (auto& u : c.units) many += in.has(u.nation) && field(c, u);
        for (auto& u : c.units) if (in.has(u.nation) && field(c, u) && (out.has(was[size_t(u.cell)])) && u.cut < 24) if (const int k = km(u.cell); k > best) { int others = 0; for (auto& o : c.units) others += in.has(o.nation) && field(c, o) && c.ground->apart(o.cell, u.cell) <= 4; if (others >= 3 || many < 8) best = k, tip = u.cell; }          // where three of them are, not a patrol
        return best;
    }
    double balance(int cell) const {                            // the defenders' strength there for each 100 of the attackers'
        double a = 1, b = 0, none = 0;
        for (auto& u : c.units) if (field(c, u) && c.ground->apart(u.cell, cell) <= 7) (in.has(u.nation) ? a : out.has(u.nation) ? b : none) += double(c.power(u, in.has(u.nation)));
        return 100 * b / a;
    }
    void hour() {
        c.step(), cuts.hour(c);
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (hits.size() <= i) hits.resize(i + 1, -1);
            if (out.has(u.nation)) {
                const bool ours = u.assault >= 0 && std::any_of(c.units.begin(), c.units.end(), [&](const Unit& o) { return o.cell == u.assault && in.has(o.nation) && o.inField(); });       // Germany fights in Poland too
                if (ours && hits[i] < 0) ++blows, struck.insert(int(i));
                hits[i] = ours ? u.assault : -1;
                if (u.train == Rail::Riding) rode.insert(int(i));
                if (u.cut >= 24 && u.inField()) left.insert(int(i)); 
                if (u.state == State::Captured || u.state == State::Destroyed) if (u.endHour == c.hour - 1) lostUnits.insert(int(i));
            } else if (in.has(u.nation)) if (u.cut >= 24 && field(c, u)) cut.insert(int(i));
        }
    }
    void day() {
        for (int h = 0; h < 24; ++h) hour();
        const int now = depth(), d = (c.hour - began) / 24;
        if (now > deepest) deepest = now;
        if (broke < 0 && now >= 24) broke = d, near0 = balance(tip);
        if (broke >= 0 && d == broke + 4 && tip >= 0) near4 = balance(tip);
        if (broke >= 0 && d == broke + 8 && tip >= 0) near8 = balance(tip);
        if (args.log) for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; (e.weight > 0 || e.what == Event::Lost) && ((in | out).has(e.nation))) printf("      %s %02d:00  %s\n", dateOf(e.hour / 24).substr(0, 11).c_str(), e.hour % 24, e.text.c_str());
    }
    void line() {
        const int now = depth();
        int a = 0, b = 0, shut_ = 0, shutD = 0;
        for (auto& u : c.units) if (field(c, u)) { if (in.has(u.nation)) ++a, shut_ += u.cut >= 24; else if (out.has(u.nation)) ++b, shutD += u.cut >= 24; }
        if (args.why) books();
        printf("   day %2d  %3d km deep%s, %4d squares; attackers %3d (cut off %d) lost %6d + %6d caught; defenders %3d (cut off %d) lost %6d + %7d; at the point 100:%.0f\n", (c.hour - began) / 24, now, tip >= 0 ? (" (" + c.place(tip) + ")").c_str() : "", taken(), a, shut_, dead(in), caught(in), b, shutD, dead(out), caught(out), tip >= 0 ? balance(tip) : 0), fflush(stdout);
    }
    // The books of the defenders, as the page "Fronts" has them, and the staffs that hold.
    void books() const {
        for (int n = 1; n < kNations; ++n) if (out.has(n) && c.war(uint8_t(n)) && !c.nations[size_t(n)].fallen) {
            for (auto& f : c.fronts(uint8_t(n))) printf("        %s, %s: %s\n", c.nations[size_t(n)].name.c_str(), f.head.c_str(), f.text.c_str());
            for (auto& q : c.hqs) if (q.nation == n && q.level == 2 && q.cell >= 0) {
                int many = 0, near_ = 0;
                double has = 0;
                for (auto& u : c.units) if (field(c, u)) for (int h = u.hq, k = 0; h >= 0 && k < 6; h = c.hqs[size_t(h)].parent, ++k) if (&c.hqs[size_t(h)] == &q) { ++many, near_ += c.hostileNear(u.cell, u.nation) > 0, has += double(c.power(u, false)); break; }
                if (many) printf("        %-28s %-26s stance %d plan %d, %2d divisions (%d in contact) of strength %4.0f, known before it %4.0f\n", q.name.c_str(), c.place(q.cell).c_str(), int(q.stance), int(q.plan), many, near_, has, double(c.reported(uint8_t(n), q.cell, 12)));
            }
        }
    }
    void run(int days, int every) { line(); for (int d = 1; d <= days; ++d) { day(); if (d % every == 0 || d == days) line(); } }
    void answers() const {
        cuts.tell(c);
        printf("   broken on day %d; the defenders for each 100 of the attackers within 60 km of the point: %.0f that day, %.0f four days later, %.0f after eight; %zu divisions came by rail, %zu struck back, %d times; %zu of the attackers' were cut off for a day; of the defenders' %zu, and %zu were lost\n",
               broke, near0, near4, near8, rode.size(), struck.size(), blows, cut.size(), left.size(), lostUnits.size());
    }
};

// ---- a: a French player attacks with all he has -------------------------------------------------------------------
void west39() {
    Campaign c = begin("1939-09-01", "France");
    const uint8_t fr = id(c, "France"), de = id(c, "Germany");
    c.setCalm(true), c.setPersons(true), c.setWaits(true);
    for (int h = 0; h < 3 * 24 + 4; ++h) c.step();
    Directive d;
    d.stance = Stance::Attack, d.objective = at(*c.ground, 6.96, 50.94), d.price = Directive::Any;
    int went = 0;
    auto send = [&] { for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == fr && q.level == 2 && !q.runs && q.cell >= 0 && c.ground->metres(q.cell, d.objective) < 520e3) went += bool(c.direct(int(h), d)); };
    send();
    Duel w(c, Nations{fr, id(c, "United Kingdom")}, Nations{de});
    auto there = [&] { int n = 0; for (auto& u : c.units) if (u.nation == de && (field(c, u) || u.state == State::OnTrain) && u.start >= 9000 && c.types[size_t(u.type)].kind != Type::Fortress) { double lon, lat; const int q = u.train != Rail::None && u.target >= 0 ? u.target : u.cell; map::unproject(c.ground->mapX(q), c.ground->mapY(q), lon, lat); n += lon < 10; } return n; };         // with those on their way there
    const int before = there();
    printf("--- a: %d French armies are sent to Cologne on 4 September 1939; %d German divisions in the west\n", went, before);
    const int days = args.days ? args.days : 28;
    int at17 = 0, men17 = 0, west17 = before;
    w.line();
    for (int k = 1; k <= days; ++k) { w.day(); if (k == 17) at17 = w.deepest, men17 = w.dead(w.in), west17 = there(); if (k % 4 == 0) w.line(); }
    w.answers();
    mark("a", "French 17 days on: km into Germany", "slow, 10 to 60: works, few guns", 10, 60, at17);
    mark("a", "French dead and wounded by then", "40,000 to 150,000 against works", 40000, 150000, men17);
    mark("a", "German divisions brought west by then", "8 to 25: Poland is nearly over", 8, 25, west17 - before);
    mark("a", "French at the end: km into Germany", "held or thrown back: under 60", 0, 60, w.depth());
    mark("a", "defenders for 100 attackers at the point, 8 days after", "more than when it broke: +20", w.near0 + 20, 1e9, w.near8);
}

// ---- b: May 1940 ----------------------------------------------------------------------------------------------------
void west40() {
    Campaign c = begin("1940-05-10", "");
    const uint8_t fr = id(c, "France"), de = id(c, "Germany"), be = id(c, "Belgium"), nl = id(c, "Netherlands"), lu = id(c, "Luxembourg"), uk = id(c, "United Kingdom"), pl = id(c, "Poland"), no = id(c, "Norway");
    for (Unit& u : c.units) if (u.nation == no || u.nation == pl) u.state = State::Disbanded;        // Norway is another war
    for (int n = 1; n < kNations; ++n) if (n != fr && n != de && n != be && n != nl && n != uk && n != lu) c.cabinets.power[size_t(n)] = -1;
    for (int q : c.ground->landCells) if (c.law[size_t(q)] == pl) c.law[size_t(q)] = c.owner[size_t(q)] = c.ground->pact[size_t(q)] ? id(c, "Soviet Union") : de;
    c.nations[pl].fallen = true;
    c.declare(fr, de), c.declare(uk, de);
    for (int h = 0; h < 3 && !c.enemies(fr, de); ++h) c.step();
    for (uint8_t n : {nl, be, lu}) war(c, de, n, true);
    c.step();
    for (uint8_t n : {nl, be}) for (uint8_t o : {fr, uk, be, nl}) if (n != o) c.nations[n].friends.add(o), c.nations[o].friends.add(n);
    for (uint8_t n : {nl, be}) for (Hq& q : c.hqs) if (q.nation == n && q.stance == Stance::Stand) q.stance = Stance::Hold;
    Duel w(c, Nations{de}, Nations{fr, uk, be, nl, lu});
    struct Place { const char* name; double lon, lat; int day = -1; } towns[] = {{"Rotterdam", 4.48, 51.92}, {"Brussels", 4.35, 50.85}, {"Sedan", 4.94, 49.70}, {"Amiens", 2.30, 49.89}, {"Abbeville", 1.83, 50.10}, {"Lille", 3.06, 50.63}, {"Reims", 4.03, 49.25}, {"Paris", 2.35, 48.86}, {"Boulogne", 1.61, 50.73}, {"Calais", 1.86, 50.95}, {"Dunkirk", 2.38, 51.03}};
    const int days = args.days ? args.days : 45;
    int coast = 0, apart = 0, longest = 0, north = 0;           // days on which nobody gets from Dunkirk to Paris over the land of friends, in a row, and how many French and British divisions were on the wrong side then
    const int paris = at(*c.ground, 2.35, 48.86), dunkirk = at(*c.ground, 2.38, 51.03);
    w.line();
    for (int k = 1; k <= days; ++k) {
        w.day();
        if (c.owner[size_t(paris)] == fr) {
            const std::vector<uint8_t> land = c.landOf(fr, {paris});
            int many = 0;
            for (auto& u : c.units) many += (u.nation == fr || u.nation == uk) && field(c, u) && u.start >= 9000 && !land[size_t(u.cell)] && c.ground->metres(u.cell, paris) < 450e3 && c.law[size_t(u.cell)] != uk;
            apart = land[size_t(dunkirk)] ? 0 : apart + 1, longest = std::max(longest, apart), north = std::max(north, many);
        }
        for (auto& p : towns) if (p.day < 0 && c.owner[size_t(at(*c.ground, p.lon, p.lat))] == de) p.day = k;
        int shut = 0;
        for (auto& u : c.units) shut += w.out.has(u.nation) && field(c, u) && u.cut >= 24 && u.start >= 9000;
        coast = std::max(coast, shut);
        if (args.trace) {                                       // the quick ones and their staffs
            auto spot = [&](int q) { if (q < 0) return std::string("-"); double lon, lat; map::unproject(c.ground->mapX(q), c.ground->mapY(q), lon, lat); char t[24]; snprintf(t, sizeof t, "%.2f:%.2f", lon, lat); return std::string(t); };
            for (auto& q : c.hqs) if (q.nation == de && q.level <= 2 && q.stance == Stance::Attack && !q.legs.empty() && q.cell >= 0) printf("      day %2d HQ %-26s at %-11s plan %d to %-11s leg %d of %zu (%s) score %d best %s\n", k, q.name.c_str(), spot(q.cell).c_str(), int(q.plan), spot(q.objective).c_str(), int(q.leg), q.legs.size(), size_t(q.leg) < q.legs.size() ? q.legs[size_t(q.leg)].name.c_str() : "-", int(q.score), q.options.empty() ? "" : q.options[0].name.c_str());
            for (auto& u : c.units) if (u.nation == de && !u.gone_() && c.types[size_t(u.type)].kind == Type::Panzer) printf("      day %2d U  %-20s at %-11s -> %-11s men %5d tanks %3d heart %4d of %4d fuel %4d shells %4d tired %3d cut %3d mission %d told off %d h %s%s (%s)\n", k, u.name.c_str(), spot(u.cell).c_str(), spot(u.target).c_str(), u.men, u.tanks, u.cohesion, 1000 - u.spent / 2, u.fuel, u.ammo, u.fatigue, u.cut, int(u.mission), std::max(0, u.detached - c.hour), u.assault >= 0 ? "attacks " : "", words(u.reason), u.hq >= 0 ? c.hqs[size_t(u.hq)].name.c_str() : "");
        }
        if (args.why) for (auto& d : c.deployments) if (d.nation == de) { printf("      day %d DEPLOY against", k); for (int n = 1; n < kNations; ++n) if (d.against.has(n)) printf(" %s", c.nations[size_t(n)].name.c_str()); printf(", hour %d of %d:", d.hour, c.hour); for (size_t x = 0; x < d.hqs.size(); ++x) printf(" %s to %s;", c.hqs[size_t(d.hqs[x])].name.c_str(), c.place(d.place[x]).c_str()); puts(""); }
        if (k % 5 == 0) w.line();
        if (c.nations[fr].fallen) { printf("   France lays down its arms on day %d\n", k); break; }
    }
    w.answers();
    printf("   on day:");
    for (auto& p : towns) printf(" %s %d,", p.name, p.day);
    printf(" most cut off at once %d divisions\n   the corridor to the sea was closed for %d days in a row; French and British divisions without a way to Paris, at the most: %d\n", coast, longest, north);
    auto day = [&](int i) { return towns[i].day < 0 ? 999 : towns[i].day; };
    mark("b", "Germans over the Meuse at Sedan, day", "4 (3 to 9)", 3, 9, day(2));
    mark("b", "Germans at the mouth of the Somme, day", "11 (9 to 30)", 9, 30, day(4));
    mark("b", "Paris, day", "35; not before 20", 20, 999, day(7));
    mark("b", "most divisions cut off at once", "some 45 (12 to 60)", 12, 60, coast);
    mark("b", "German dead and wounded", "138,000 in 45 days (80 to 230,000)", 80000, 230000, w.dead(w.in));
    mark("b", "Allied dead and wounded", "300,000 (150 to 400,000)", 150000, 400000, w.dead(w.out));
}

// ---- c: the desert ----------------------------------------------------------------------------------------------------
void desert() {
    if (!map::ball::southern) return void(puts("--- c: this map has no south"));
    Campaign c = begin("1940-12-09", "");
    const Ground& g = *c.ground;
    const uint8_t it = id(c, "Italy"), uk = id(c, "United Kingdom"), egy = id(c, "Egypt"), lby = id(c, "Libya");
    for (int n = 1; n < kNations; ++n) if (n != it && n != uk && n != egy && n != lby) c.cabinets.power[size_t(n)] = -1;
    // The files put nobody on another's land: where the 10th Army stood in Egypt they are set down by hand.
    {
        std::ifstream f(files.oob + "/../world/units_1940-12-09.tsv");
        for (std::string l; std::getline(f, l);) {
            std::vector<std::string> v;
            for (std::istringstream s(l); std::getline(s, l, '\t');) v.push_back(l);
            if (v.size() < 9) continue;
            for (Unit& u : c.units) if (u.id == v[0]) u.cell = u.camp = u.target = at(g, std::atof(v[8].c_str()), std::atof(v[7].c_str())), u.dug = u.nation == it ? 600 : 0;
            for (Hq& q : c.hqs) if (q.id == v[0]) q.cell = at(g, std::atof(v[8].c_str()), std::atof(v[7].c_str()));
        }
        const int sofafi = at(g, 25.45, 31.2);
        for (int q : g.landCells) if (c.owner[size_t(q)] == egy && g.x(q) <= g.x(at(g, 26.1, 31.5)) && g.y(q) >= g.y(sofafi) - 1 && g.desert[size_t(q)]) c.owner[size_t(q)] = it;
    }
    c.declare(it, uk);
    for (int h = 0; h < 4 && !c.enemies(it, uk); ++h) c.step();
    for (Hq& q : c.hqs) if ((q.nation == it || q.nation == uk) && q.stance == Stance::Stand) q.stance = Stance::Hold;
    // The Field Supply Depots that Wavell had laid forty miles before Matruh in November, and what the 10th Army had brought up in three months. Tons: ours.
    c.dumps.push_back({at(g, 26.55, 31.30), uk, 3000, c.hour}), c.dumps.push_back({at(g, 25.93, 31.61), it, 2000, c.hour});
    printf("--- c: the desert, 9 December 1940\n");
    if (args.why) { int held = 0, by = 0; for (int q : g.landCells) held += c.law[size_t(q)] == egy && c.enemies(uk, c.owner[size_t(q)]), by += c.law[size_t(q)] == egy && c.owner[size_t(q)] == it; printf("   Egypt: %d squares in Italian hands, %d in an enemy's of Britain; Italy and Britain at war %d, bound to %s\n", by, held, c.enemies(it, uk), c.nations[c.keeper(egy)].name.c_str()); }
    if (args.why) for (auto& u : c.units) if (!u.gone_() && u.nation != egy) printf("   %-40s %-20s men %5d tanks %3d guns %3d strength %5.1f / %5.1f, bread %d, %s\n", u.name.c_str(), c.place(u.cell).c_str(), u.men, u.tanks, u.guns, double(c.power(u, true)), double(c.power(u, false) * c.shield(u)), u.supply, c.nations[c.owner[size_t(u.cell)]].name.c_str());
    int urge = -999, odds = 0;
    {   // What its staffs would do of themselves: a war of its own.
        Campaign o = c;
        for (int k = 0; k < 8; ++k) { for (int h = 0; h < 24; ++h) o.step(); const auto p = o.offensive(uk); if (p) urge = std::max(urge, int(p.u.all() / 10)), odds = std::max(odds, int(std::lround(100 * std::exp2(p.s.odds / 100.0)))); if (args.why && p) printf("   day %d: London %d points (aim %d want %d chance %d unready %d burden %d ground %d time %d), brings %d against %d by %s, fed %d: %s\n", k + 1, p.u.all() / 10, p.u.aim / 10, p.u.want / 10, p.u.chance / 10, p.u.unready / 10, p.u.burden / 10, p.u.ground / 10, p.u.time / 10, p.s.own, p.s.meets, o.place(p.s.place).c_str(), p.s.fed, o.because(p, p.u.all() >= 500).c_str()); }
    }
    // And sent, as Wavell sent them.
    for (Hq& q : c.hqs) if (q.nation == uk && q.id == "gbr_wdf") { q.stance = Stance::Attack; for (auto [n, lon, lat] : {std::tuple{"Sidi Barrani", 25.92, 31.6}, {"Sollum", 25.2, 31.55}, {"Bardia", 25.05, 31.75}, {"Tobruk", 23.96, 32.05}, {"Derna", 22.64, 32.75}, {"Benghazi", 20.07, 32.12}}) q.legs.push_back({n, at(g, lon, lat), -1}); q.until = c.hour; }
    Duel w(c, Nations{uk, egy}, Nations{it, lby});
    const int days = args.days ? args.days : 45;
    int barrani = 999, tobruk = 999, caught5 = 0, dead5 = 0;
    w.line();
    for (int k = 1; k <= days; ++k) {
        w.day();
        if (barrani > 900 && c.friends(uk, c.owner[size_t(at(g, 25.92, 31.6))])) barrani = k;
        if (tobruk > 900 && c.friends(uk, c.owner[size_t(at(g, 23.96, 32.05))])) tobruk = k;
        if (k == 5) caught5 = w.caught(w.out), dead5 = w.dead(w.in);
        if (k % 5 == 0 || k <= 4) w.line();
        if (args.log) for (static size_t told = 0; told < c.events.size(); ++told) if (const auto& e = c.events[told]; e.cell >= 0 && g.desert[size_t(e.cell)] && e.squadron < 0) printf("      %s %02d:00  %s\n", dateOf(e.hour / 24).substr(0, 11).c_str(), e.hour % 24, e.text.c_str());
        if (args.trace && k <= 12) for (auto& u : c.units) if (!u.gone_() && u.nation != egy && u.cell >= 0) printf("        %-40s %-26s men %5d heart %4d bread %4d shells %4d fuel %4d tired %d mission %d %s%s %s\n", u.name.c_str(), c.place(u.cell).c_str(), u.men, u.cohesion, u.supply, u.ammo, u.fuel, u.fatigue, int(u.mission), u.assault >= 0 ? "attacks " : "", u.cut ? "cut" : "", words(u.reason));
    }
    w.answers();
    mark("c", "London's staff: points for an attack, most in 8 days", "it goes: 50 and more", 50, 999, urge);
    mark("c", "    what it would bring, per cent of what it meets", "Compass was right: over 130", 130, 9999, odds);
    mark("c", "Sidi Barrani taken, day", "3 (2 to 6)", 2, 6, barrani);
    mark("c", "Italians caught in the first five days", "38,000 (20 to 50,000)", 20000, 50000, caught5);
    mark("c", "British dead and wounded in them", "620 (300 to 2,500)", 300, 2500, dead5);
    mark("c", "Tobruk taken, day", "45 (20 to 70)", 20, 70, tobruk);
}

// ---- d: Poland strikes back -------------------------------------------------------------------------------------------
void poland() {
    Campaign c = begin("1939-09-01", "");
    const uint8_t de = id(c, "Germany"), pl = id(c, "Poland"), sk = id(c, "Slovakia");
    for (int n = 1; n < kNations; ++n) if (n != de && n != pl && n != sk) c.cabinets.power[size_t(n)] = -1;
    for (auto& n : c.cabinets.nation) if (n != de && n != pl && n != sk) n = 0;       // nobody comes to help either of them
    for (int h = 0; h < 7 * 24; ++h) c.step();
    double ours = 0, theirs = 0;
    for (Unit& u : c.units) if (u.nation == pl && u.inField()) u.men = u.start, u.cohesion = 900, u.spent = 0, u.fatigue = 0, u.supply = u.ammo = 1000, u.guns = int16_t(c.types[size_t(u.type)].guns), u.experience = int16_t(std::max<int>(u.experience, 500)), ours += double(c.power(u, true));
    auto east = [&](const Unit& u) { double lon, lat; map::unproject(c.ground->mapX(u.cell), c.ground->mapY(u.cell), lon, lat); return lon > 13; };
    for (Unit& u : c.units) if ((u.nation == de || u.nation == sk) && u.inField() && east(u)) u.cohesion = 900, u.spent = 0, u.fatigue = 0, u.supply = u.ammo = 1000, theirs += double(c.power(u, false));
    const double f = std::min(1.0, ours / 2 / theirs);
    int k = 0;                                              // of those who stood in the west and at home one in five is there, a reserve of eight divisions or so
    for (Unit& u : c.units) if (u.nation == de && u.inField() && !east(u) && k++ % 5) u.state = State::Disbanded;
    for (Unit& u : c.units) if ((u.nation == de || u.nation == sk) && u.inField() && east(u)) u.men = int32_t(u.men * f), u.start = int32_t(u.start * f), u.tanks = int16_t(u.tanks * f), u.guns = int16_t(u.guns * f), u.dug = 500;
    c.resolves.clear(), c.deployments.clear();
    for (Hq& q : c.hqs) if ((q.nation == de || q.nation == sk || q.nation == pl) && q.level <= 2) { if (q.cell < 0) continue; q.stance = q.nation == pl ? Stance::Attack : Stance::Hold, q.legs.clear(), q.leg = 0, q.plan = Hq::None, q.objective = -1, q.options.clear(), q.until = c.hour; }
    for (Unit& u : c.units) if (u.inField() && (u.nation == de || u.nation == sk || u.nation == pl)) u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(), u.nextTarget = -1, u.cut = 0;
    Duel w(c, Nations{pl}, Nations{de, sk});
    printf("--- d: Poland attacks with twice the strength of the Germans in it, who are at %.0f per cent\n", 100 * f);
    w.run(args.days ? args.days : 30, 5);
    w.answers();
    int land = 0;
    for (int q : c.ground->landCells) land += c.law[size_t(q)] == pl && w.out.has(c.owner[size_t(q)]);
    int had = 0;
    for (int q : c.ground->landCells) had += c.law[size_t(q)] == pl && w.out.has(w.was[size_t(q)]);
    mark("d", "of the land it had lost Poland has back, per cent", "most of it, not all: 30 to 95", 30, 95, 100.0 - 100.0 * land / std::max(1, had));
    mark("d", "Polish dead and wounded", "the attacker pays: 40 to 160,000", 40000, 160000, w.dead(w.in));
    mark("d", "German dead and wounded", "20 to 120,000", 20000, 120000, w.dead(w.out));
    mark("d", "how deep into Germany at the most, km", "stopped before Berlin: under 160", 0, 160, w.deepest);
    mark("d", "defenders for 100 attackers at the point, 8 days after", "somebody is there: 60 and more", 60, 1e9, w.near8);
    mark("d", "Germans caught", "a pocket or two: under 80,000", 0, 80000, w.caught(w.out));
    mark("d", "German divisions that struck back", "a defence that is alive: 8 and more", 8, 999, double(w.struck.size()));
}

// ---- e: Italy against Yugoslavia -----------------------------------------------------------------------------------------
void balkans() {
    Campaign c = begin("1939-09-01", "");
    const uint8_t it = id(c, "Italy"), yu = id(c, "Yugoslavia");
    only(c, {it, yu});
    c.callUp(it, 9), c.callUp(yu, 9);
    for (int h = 0; h < 40 * 24; ++h) c.step();
    c.hour = calendar::dayOf(1940, 5, 1) * 24;
    war(c, it, yu, true);
    c.step();
    Duel w(c, Nations{it}, Nations{yu});
    int a = 0, b = 0;
    double sa = 0, sb = 0;
    for (auto& u : c.units) if (field(c, u)) (u.nation == it ? a : b)++, (u.nation == it ? sa : sb) += double(c.power(u, u.nation == it));
    printf("--- e: Italy attacks Yugoslavia on 1 May 1940: %d divisions of strength %.0f against %d of %.0f\n", a, sa, b, sb);
    w.run(args.days ? args.days : 60, 10);
    w.answers();
    int whole = 0, had = 0;
    for (int q : c.ground->landCells) if (c.law[size_t(q)] == yu) ++whole, had += c.owner[size_t(q)] == it;
    mark("e", "Yugoslavia in Italian hands after 60 days, per cent", "mountains, few roads: 8 to 45", 8, 45, 100.0 * had / std::max(1, whole));
    mark("e", "Italian dead and wounded", "20 to 100,000", 20000, 100000, w.dead(w.in));
    mark("e", "Yugoslav dead and wounded", "15 to 100,000", 15000, 100000, w.dead(w.out));
}
// ---- f: Finland ------------------------------------------------------------------------------------------------------------------
void winter() {
    Campaign c = begin("1939-11-30", "Finland");
    const uint8_t fi = id(c, "Finland"), su = id(c, "Soviet Union");
    c.player = 0;
    war(c, su, fi, true);
    c.begin();
    for (auto& q : c.hqs) if (q.level <= 2) { if (q.nation == su) q.stance = Stance::Attack; else if (q.nation == fi) q.stance = Stance::Hold; }
    Duel w(c, Nations{su}, Nations{fi});
    const int viipuri = at(*c.ground, 28.75, 60.71);
    int fell = 999;
    printf("--- f: Finland from 30 November 1939\n");
    const int days = args.days ? args.days : 105;
    w.line();
    for (int k = 1; k <= days && !c.nations[fi].fallen; ++k) { w.day(); if (fell > 900 && c.owner[size_t(viipuri)] == su) fell = k; if (k % 15 == 0) w.line(); }
    w.answers();
    int land = 0, men = 0;
    for (int q : c.ground->landCells) land += c.law[size_t(q)] == fi && c.owner[size_t(q)] == su;
    for (auto& u : c.units) if (u.nation == fi && !u.gone_()) men += u.men;
    printf("   Viipuri fell on day %d; %d squares of Finland taken; %d Finns under arms\n", fell, land, men);
    mark("f", "Finland holds, days", "peace on day 104, unbeaten", days, 999, c.nations[fi].fallen ? (c.hour - w.began) / 24 : 999);
    mark("f", "Finnish dead and wounded", "70,000 (40 to 90,000)", 40000, 90000, w.dead(w.out));
    mark("f", "Finns caught", "under 1,000 (under 10,000)", 0, 10000, w.caught(w.out));
    mark("f", "Soviet dead, wounded and sick", "390,000 (200 to 450,000)", 200000, 450000, w.dead(w.in));
}

// ---- h: what his armies ask in a month -------------------------------------------------------------------------------------
// He signs the first course of its staff whenever an army asks him, for one that only holds if its chances are better than even: how often does each come, and with what?
void asks() {
    for (const char* country : {"Germany", "France"}) {
        Campaign c = begin("1939-09-01", country);
        c.setCalm(true), c.setPersons(true), c.setWaits(true);
        const uint8_t me = c.player;
        std::map<std::string, int> why;
        std::map<int, int> each;
        int all = 0, weeks = 0;
        size_t told = c.events.size();
        const int days = args.days ? args.days : 30;
        for (int d = 0; d < days; ++d) {
            for (int h = 0; h < 24; ++h) {
                c.step();
                for (; told < c.events.size(); ++told) if (const Event& e = c.events[told]; e.what == Event::Asks && e.nation == me && e.weight >= 2 && e.hq >= 0) {
                    static const char* const w[] = {"", "begins", "reached", "held up", "chance", "pressed", "rested"};
                    const Hq& q = c.hqs[size_t(e.hq)];
                    std::string s = w[std::min<int>(q.wants, 6)];
                    if (q.wants == Hq::HeldUp || q.wants == Hq::Rested) { for (int r = 1; r < 9; ++r) if (e.text.find(words(Reason(r))) != std::string::npos) s += std::string(": ") + words(Reason(r)); if (e.text.find("could not carry out") != std::string::npos) s += ": could not carry out its order"; }
                    ++why[s], ++each[e.hq], ++all;
                    if (args.log) printf("      %s %02d:00  %s\n", dateOf(e.hour / 24).substr(0, 11).c_str(), e.hour % 24, e.text.c_str());
                }
            }
            for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == me && q.level == 2 && q.cell >= 0 && c.reported(me, q.cell, 12) > 0 && (q.wants != Hq::Nothing || (q.leave == Hq::Unsaid && d == 0))) {
                if (q.wants == Hq::Reached || q.wants == Hq::Rested || q.leave == Hq::Unsaid) { if (const auto m = c.propose({int(h)}); m.count(int(h)) && !m.at(int(h)).empty() && m.at(int(h))[0].plan != Hq::Line && (q.stance == Stance::Attack || m.at(int(h))[0].chance >= 50)) { c.approve(int(h), m.at(int(h))[0]); continue; } }
                c.goOn(int(h));
                if (c.hqs[h].leave == Hq::Unsaid) c.stay(int(h));
            }
            if (d % 7 == 6) for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == me && q.level == 2 && q.cell >= 0 && c.reported(me, q.cell, 12) > 0) ++weeks;
        }
        printf("--- h: %s, %d days, %d questions of %zu armies, %.1f a week and army before the enemy\n", country, days, all, each.size(), double(all) / std::max(1, weeks));
        std::vector<std::pair<int, std::string>> l;
        for (auto& [s, n] : why) l.push_back({n, s});
        std::sort(l.rbegin(), l.rend());
        for (auto& [n, s] : l) printf("   %3d  %s\n", n, s.c_str());
        mark("h", std::string(country) + ": questions a week and army, x10", "one a week: 10 and less", 0, 10, 10.0 * all / std::max(1, weeks));
    }
}

// ---- p: September 1939 as it was, nobody at the table: what must not be lost ----------------------------------------------
void september() {
    Campaign c = begin("1939-09-01", "");
    const uint8_t de = id(c, "Germany"), pl = id(c, "Poland"), fr = id(c, "France");
    const int warsaw = at(*c.ground, 21.01, 52.23);
    int before = -1, taken = -1, end = -1, other = -1;
    Cuts cuts;
    printf("--- p: September 1939, everybody led by his staff\n");
    const int days = args.days ? args.days : 38;
    for (int k = 1; k <= days && end < 0; ++k) {
        for (int h = 0; h < 24; ++h) c.step(), cuts.hour(c);
        if (before < 0) for (auto& u : c.units) if (u.nation == de && u.inField() && c.ground->apart(u.cell, warsaw) <= 1) before = k;
        if (taken < 0 && c.owner[size_t(warsaw)] != pl) taken = k;
        if (c.nations[pl].fallen) end = k;
        if (k == 9) {                                           // in the middle of it: a file goes the way of the war it was saved from
            Campaign on = c, read = begin("1939-09-01", "");
            other = read.load(c.save()) ? 24 : 0;
            for (int h = 0; h < 24 && other == 24; ++h) if (on.step(), read.step(); on.hash() != read.hash()) other = h;
        }
        if (args.log) for (static size_t told = 0; told < c.events.size(); ++told) if (const auto& e = c.events[told]; (e.weight > 0 || e.what == Event::Lost) && (e.nation == de || e.nation == pl) && e.squadron < 0) printf("      %s %02d:00  %s\n", dateOf(e.hour / 24).substr(0, 11).c_str(), e.hour % 24, e.text.c_str());
        if (args.trace && k >= 12 && k % 2 == 0) for (auto& u : c.units) if (!u.gone_() && u.cell >= 0 && u.inField() && c.ground->apart(u.cell, warsaw) <= 2 && (u.nation == de || u.nation == pl)) printf("      day %2d %-34s %-20s men %5d heart %4d of %4d shells %4d tired %3d siege %3d mission %d -> %-20s %s%s\n", k, u.name.c_str(), c.place(u.cell).c_str(), u.men, u.cohesion, 1000 - u.spent / 2, u.ammo, u.fatigue, u.siege, int(u.mission), u.target >= 0 ? c.place(u.target).c_str() : "-", u.assault >= 0 ? "attacks " : "", words(u.reason));
        if (args.trace) {                                       // the town, and those on wheels nearest to it
            printf("   -- day %d: stores in Warsaw %d; there:", k, c.stock[size_t(c.ground->city[size_t(warsaw)])]);
            for (int j : c.at(warsaw)) { const Unit& u = c.units[size_t(j)]; printf(" %s bread %d heart %d cut %d siege %d;", u.name.c_str(), u.supply, u.cohesion, u.cut, u.siege); }
            printf("\n");
            std::vector<std::pair<double, int>> wheels;
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == de && field(c, u) && c.types[size_t(u.type)].motorised) wheels.push_back({c.ground->metres(u.cell, warsaw) / 1000, int(i)});
            std::sort(wheels.begin(), wheels.end());
            if (k < 24) for (size_t i = 0; i < 6 && i < wheels.size(); ++i) {
                const Unit& u = c.units[size_t(wheels[i].second)];
                double with = 0;
                for (auto& o : c.units) if (o.nation == de && field(c, o) && c.ground->apart(o.cell, u.cell) <= 3) with += double(c.power(o, true));
                printf("      %4.0f km %-28s %-28s heart %4d fuel %4d, known about it %3.0f against %3.0f, mission %d -> %s%s %s\n", wheels[i].first, u.name.c_str(), c.place(u.cell).c_str(), u.cohesion, u.fuel, double(c.reported(de, u.cell, 3)), with,
                       int(u.mission), u.target >= 0 ? c.place(u.target).c_str() : "-", u.assault >= 0 ? ", attacks" : "", words(u.reason));
            }
        }
        if (k % 7 == 0) printf("   day %2d  Germans dead and wounded %6d, Poles %6d, taken %6d\n", k, c.nations[de].dead, c.nations[pl].dead, c.nations[pl].prisoners), fflush(stdout);
    }
    cuts.tell(c);
    mark("p", "saved on day 9 and read: the same war for, hours", "24, for as long as it is held", 24, 24, other);
    mark("p", "first Germans before Warsaw, day", "8 (7 to 12)", 7, 12, before);
    mark("p", "Warsaw taken, day", "28 (20 to 34)", 20, 34, taken < 0 ? 99 : taken);
    mark("p", "Poland's end, day", "36 (28 to 42)", 28, 42, end < 0 ? 99 : end);
    mark("p", "German dead and wounded", "45,000 (30 to 65,000)", 30000, 65000, c.nations[de].dead);
    mark("p", "Polish dead and wounded", "200,000 (150 to 260,000)", 150000, 260000, c.nations[pl].dead);
    mark("p", "French dead and wounded, all of it", "2,000 (under 10,000)", 0, 10000, c.nations[fr].dead);
}

// ---- m: the rivers about some places in letters, by the squares: = and # a great one between two of them, - and | another; what it costs to come over
void rivers() {
    const Ground& g = *base;
    struct Spot { const char* name; double lon, lat; } spots[] = {{"Warsaw", 21.01, 52.23}, {"Sedan", 4.94, 49.70}, {"Lowicz (Bzura)", 19.95, 52.1}, {"Taipale (Vuoksi)", 30.3, 60.75}};
    for (auto& s : spots) {
        const int c = at(g, s.lon, s.lat);
        printf("%s\n", s.name);
        for (int y = g.y(c) + 5; y >= g.y(c) - 5; --y) {
            std::string l = "   ", b = "   ";
            for (int x = g.x(c) - 8; x <= g.x(c) + 8; ++x) {
                const int q = y * g.w + x;
                l += !g.land[size_t(q)] ? "~~" : q == c ? "@@" : g.city[size_t(q)] >= 0 ? "oo" : ". ";
                l += g.great[size_t(q)] & 1 ? "#" : g.river[size_t(q)] & 1 ? "|" : " ";          // to the east
                int down = -1; for (int d = 0; d < 8; ++d) if (g.step(q, d) == q - g.w) down = d;
                b += down >= 0 && g.great[size_t(q)] >> down & 1 ? "== " : down >= 0 && g.river[size_t(q)] >> down & 1 ? "-- " : "   ";
            }
            printf("%s\n%s\n", l.c_str(), b.c_str());
        }
    }
    // Hours over each kind of edge out of the town's square: for a division on foot and one on wheels, against an enemy known on the other bank, on another's land where nobody is known, and at home. And what is left of an attack.
    for (auto [start, name, lon, lat, days] : {std::tuple{"1939-09-01", "Warsaw", 21.01, 52.23, 9}, {"1940-05-10", "Sedan", 4.94, 49.70, 4}, {"1939-11-30", "Taipale", 30.3, 60.75, 0}, {"1939-11-30", "Taipale", 30.3, 60.75, 46}}) {
        Campaign c = begin(start, "");
        c.player = 0;
        if (std::string(start) == "1939-11-30") war(c, id(c, "Soviet Union"), id(c, "Finland"), true), c.begin();
        for (int h = 0; h < days * 24 + 1; ++h) c.step();
        const int q = at(g, lon, lat);
        printf("%s, %s:\n", name, dateOf(c.hour / 24).c_str());
        for (const bool wheels : {false, true}) {
            const Unit* u = nullptr;
            for (auto& v : c.units) if (!u && v.nation == id(c, std::string(start) == "1939-11-30" ? "Soviet Union" : "Germany") && field(c, v) && c.types[size_t(v.type)].motorised == wheels && v.start >= 8000) u = &v;
            if (!u) continue;
            for (int d = 0; d < 8; ++d) if (const int to = g.step(q, d); to >= 0 && ((g.great[size_t(q)] | g.river[size_t(q)]) >> d & 1)) {
                const bool great = g.great[size_t(q)] >> d & 1;
                printf("   %-34s %s river, %s: %5.1f h to the next square; an attack keeps %.2f where nobody has dug, %.2f where he has%s\n", u->name.substr(0, 34).c_str(), great ? "great" : "small", c.enemies(u->nation, c.owner[size_t(to)]) ? "his bank" : "no enemy's", double(c.stepHours(*u, q, d)), double(Campaign::across(great, false, 0)), double(Campaign::across(great, false, 1000)), c.frozenOver(*u, q, great) ? "; frozen over: no obstacle" : "");
            }
        }
    }
}

// ---- slips: what the pointer says of an attack, and what comes of it ------------------------------------------------------
// Ten attacks by two to four divisions on somebody who stands next to them, each in a war of its own: the odds on the slip, whether the place was theirs within three days, and what they lost
// on the first against what the slip had said.
void slips() {
    puts("--- slips: the odds he reads and the outcome");
    printf("   %-52s %6s %8s %12s %12s\n", "", "odds", "taken", "loss said", "loss of a day");
    int cases = 0, right = 0, fought = 0;
    double wrong = 0;
    auto world_ = [&](Campaign& c, uint8_t me, int many) {
        const Ground& g = *c.ground;
        c.player = me;
        struct Try { int cell; std::vector<int> who; int odds, lose; };
        std::vector<Try> all;
        std::set<int> seen;
        for (auto& s : c.sightings(me)) if (!s.old && s.cell >= 0 && c.enemies(me, s.nation) && seen.insert(s.cell).second && std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.cell == s.cell && c.enemies(me, u.nation) && u.inField(); })) {
            Try t{s.cell, {}, 0, 0};
            for (size_t i = 0; i < c.units.size() && t.who.size() < 4; ++i) if (const Unit& u = c.units[i]; u.nation == me && field(c, u) && u.state == State::Ready && u.start >= 9000 && g.apart(u.cell, s.cell) <= 2 && u.cohesion > 700 && c.consider(int(i), Mission::Attack, s.cell)) t.who.push_back(int(i));
            if (t.who.empty()) continue;
            Campaign o = c;
            for (int i : t.who) o.units[size_t(i)].mission = Mission::Attack;
            const Reply r = o.consider(t.who[0], Mission::Attack, s.cell);
            double men = 0;
            for (int i : t.who) { const Reply q = o.consider(i, Mission::Attack, s.cell); men += q.lose; }
            t.odds = r.odds, t.lose = int(men);
            if (r.odds > 0) all.push_back(std::move(t));
        }
        std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.odds < b.odds; });
        std::set<size_t> tried;
        for (int k = 0; k < many && !all.empty(); ++k) {
            const size_t at_ = size_t((2 * k + 1) * int(all.size()) / (2 * many));
            if (!tried.insert(at_).second) continue;
            const Try& t = all[at_];
            Campaign o = c;
            for (int i : t.who) o.order(i, Mission::Attack, t.cell);
            int32_t before = 0, first = -1, loss = 0;
            for (int i : t.who) before += o.units[size_t(i)].men;
            bool taken = false;
            for (int h = 0; h < 96 && !(taken && first >= 0 && h > first + 24); ++h) {
                o.step();
                bool fights = false, foe = false;
                for (int i : t.who) fights |= o.units[size_t(i)].assault == t.cell;
                if (first < 0 && fights) first = h;
                if (first >= 0 && h == first + 24) { loss = before; for (int i : t.who) loss -= o.units[size_t(i)].men; }
                for (auto& u : o.units) foe |= u.cell == t.cell && u.inField() && o.enemies(me, u.nation);
                if (first >= 0 && h <= first + 72) taken |= !foe;
            }
            ++cases;
            // Three to two and better should be won, two to three and worse lost; between them either is right.
            const bool good = t.odds >= 150 ? taken : t.odds <= 67 ? !taken : true;
            right += good, fought += first >= 0, wrong += first < 0 ? 0 : std::fabs(std::log2(std::max(1.0, double(loss)) / std::max(1, t.lose)));
            printf("   %-52s %5d%% %8s %12d %12d %s\n", (c.nations[me].name + ", " + std::to_string(t.who.size()) + (t.who.size() == 1 ? " division, " : " divisions, ") + c.place(t.cell)).substr(0, 52).c_str(), t.odds, taken ? "yes" : "no", t.lose, loss, good ? "" : " <- not as said"), fflush(stdout);
        }
    };
    {
        Campaign c = begin("1939-09-01", "France");
        for (int h = 0; h < 6 * 24 + 8; ++h) c.step();
        world_(c, id(c, "France"), 4), world_(c, id(c, "Germany"), 3), world_(c, id(c, "Poland"), 3);
    }
    mark("s", "of ten slips the outcome was as said", "9 or 10", 9, 10, 10.0 * right / std::max(1, cases));
    mark("s", "losses of a day against the slip: off by a factor, x100", "under 1.6", 100, 160, 100 * std::exp2(wrong / std::max(1, fought)));
}
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    std::string which, error;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--seed" && i + 1 < argc) args.seed = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--days" && i + 1 < argc) args.days = std::atoi(argv[++i]);
        else if (a == "--log") args.log = true; else if (a == "--trace") args.trace = true; else if (a == "--why") args.why = true; else if (a == "--cut") args.cut = true; else if (a == "--dry") args.dry = true;
        else which += a;
    }
    if (which.empty()) which = "c";
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    base = readGround(world, error);
    if (!base) return printf("FAIL  %s\n", error.c_str()), 1;
    if (args.dry) std::fill(base->river.begin(), base->river.end(), uint8_t(0)), std::fill(base->great.begin(), base->great.end(), uint8_t(0));
    files = findFiles(argv[0]);
    for (char k : which) {
        const auto t = std::chrono::steady_clock::now();
        if (k == 'a') west39(); else if (k == 'b') west40(); else if (k == 'c') desert(); else if (k == 'd') poland(); else if (k == 'e') balkans(); else if (k == 'f') winter(); else if (k == 'm') rivers(); else if (k == 's') slips(); else if (k == 'p') september(); else if (k == 'h') asks();
        printf("   %.0f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count()), fflush(stdout);
    }
    printf("%d off the mark\n", off);
    return 0;                                                   // a measure, not a gate
}
