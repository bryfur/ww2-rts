// Checks the campaign's rules on a small invented land, without the map: a day at Mokra, a siege, trains, saving and
// loading, the hand-over of a sector, and that the same seed gives the same war.
#include "sim/sim.hpp"
#include "nation/build.hpp"
#include "campaign.hpp"
#include "savefile.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <thread>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-66s %.0f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }

// 90 by 50 squares: country 1 in the west, 2 in the east, neutral 3 along the north. A railway runs through the middle.
// `day` of the calendar: when its war begins. Nothing but dates may hang on that.
Campaign land(int day = 0) {
    auto g = std::make_shared<Ground>();
    g->w = 90, g->h = 50;
    const size_t n = 90 * 50;
    g->land.assign(n, uint8_t(Land::Plain)), g->wood.assign(n, 0), g->river.assign(n, 0), g->great.assign(n, 0), g->rail.assign(n, 0), g->fort.assign(n, 0), g->road.assign(n, 100), g->pact.assign(n, 0), g->city.assign(n, -1), g->home.assign(n, 0);
    for (int c = 0; c < int(n); ++c) {
        int x = g->x(c), y = g->y(c);
        g->home[size_t(c)] = y >= 44 ? 3 : x < 45 ? 1 : 2;
        g->landCells.push_back(c);
        if (y == 25) g->rail[size_t(c)] = uint8_t((x < 89 ? 1 : 0) | (x > 0 ? 16 : 0));
    }
    auto city = [&](const char* name, int x, int y, int people, uint8_t country, bool capital) { int c = y * 90 + x; g->city[size_t(c)] = int16_t(g->cities.size()), g->cities.push_back({name, c, people, country, capital}); };
    city("Westburg", 10, 25, 900, 1, true), city("Weston", 25, 25, 120, 1, false), city("Westfield", 38, 25, 90, 1, false);
    city("Eastburg", 78, 25, 900, 2, true), city("Easton", 65, 25, 120, 2, false), city("Eastfield", 52, 25, 90, 2, false);
    Campaign c;
    c.ground = g;
    c.nations.assign(kNations, {});
    c.nations[1].name = "West", c.nations[2].name = "East", c.nations[3].name = "North";
    c.nations[1].skill = 20, c.nations[1].planHours = 6, c.nations[1].boldness = 115, c.nations[1].replace = 90;
    c.nations[2].planHours = 18, c.nations[2].boldness = 170;
    auto type = [&](const char* name, uint8_t nation, int men, int tanks, int guns, int at, int speed, bool motor, bool armour, Type::Kind k) { Type t; t.name = name, t.nation = nation, t.men = men, t.tanks = tanks, t.guns = guns, t.antiTank = at, t.speed = speed, t.motorised = motor, t.armoured = armour, t.kind = k, c.types.push_back(t); };
    type("panzer division", 1, 11800, 341, 24, 48, 120, true, true, Type::Panzer);
    type("infantry division", 1, 17700, 0, 48, 75, 28, false, false, Type::Infantry);
    type("infantry division", 2, 16500, 0, 48, 27, 30, false, false, Type::Infantry);
    type("cavalry brigade", 2, 7184, 21, 16, 18, 50, false, false, Type::Cavalry);
    c.stock.assign(g->cities.size(), 240);
    c.start = day * 24 + 4;
    Turn t;
    t.hour = day * 24, t.nation = 1, t.against = 2, t.what = Turn::Enter, t.text = "Invades East";
    c.timeline.push_back(t);
    return c;
}
int add(Campaign& c, int type, int x, int y, int dug, const char* name = "unit") {
    Unit u;
    const Type& t = c.types[size_t(type)];
    u.id = u.name = name, u.type = int16_t(type), u.nation = t.nation, u.cell = y * c.ground->w + x, u.men = u.start = t.men, u.tanks = int16_t(t.tanks), u.guns = int16_t(t.guns), u.dug = int16_t(dug), u.experience = 540;
    c.units.push_back(u);
    return int(c.units.size()) - 1;
}
int median(std::vector<int> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; }
}  // namespace

int main(int, char** argv) {
    {   // One day of Mokra: 4th Panzer Division against the Volhynian Cavalry Brigade in the woods by the railway.
        std::vector<int> men, tanks, lost;
        int held = 0;
        for (uint64_t s = 1; s <= 100; ++s) {
            Campaign c = land();
            const_cast<Ground&>(*c.ground).land[size_t(20 * 90 + 45)] = uint8_t(Land::Wood);
            int p = add(c, 0, 44, 20, 0), b = add(c, 3, 45, 20, 350);
            c.seed = s;
            c.begin();
            c.nations[2].warSince = 0;
            c.order(p, Mission::Attack, 20 * 90 + 45), c.units[size_t(p)].nextIn = 0;
            c.units[size_t(b)].mission = Mission::Hold;
            while (c.hour < 19) c.step();
            held += c.units[size_t(b)].cell == 20 * 90 + 45;
            men.push_back(7184 - c.units[size_t(b)].men), lost.push_back(11800 - c.units[size_t(p)].men);
            tanks.push_back(341 - c.units[size_t(p)].tanks);
        }
        // The same marks as the company battle's (docs/design.md, section 7).
        check(held >= 60, "Mokra: brigade still there at dusk, of 100 days", held);
        check(median(men) >= 350 && median(men) <= 750, "Mokra: Polish men lost (about 500-530)", median(men));
        check(median(lost) >= 250 && median(lost) <= 1200, "Mokra: German men lost (a few hundred to 1,200)", median(lost));
        check(median(tanks) >= 40 && median(tanks) <= 120, "Mokra: German tanks out of action (50 to over 100)", median(tanks));
    }
    {   // Three to one breaks a division in days, not hours and not weeks.
        std::vector<int> days;
        for (uint64_t s = 1; s <= 40; ++s) {
            Campaign c = land();
            int a = add(c, 1, 44, 19, 0), b = add(c, 1, 44, 20, 0), e = add(c, 1, 44, 21, 0), d = add(c, 2, 45, 20, 350);
            c.seed = s, c.begin();
            for (int i : {a, b, e}) c.order(i, Mission::Attack, 20 * 90 + 45), c.units[size_t(i)].nextIn = 0;
            c.units[size_t(d)].mission = Mission::Hold;
            while (c.hour < 400 && c.units[size_t(d)].cell == 20 * 90 + 45 && !c.units[size_t(d)].gone_()) c.step();
            days.push_back(c.hour);
        }
        check(median(days) >= 10 && median(days) <= 72, "three divisions against one, dug in: hours until it gives way", median(days));
    }
    {   // What weeks of battle take a night does not give back; and men from the depots come to whoever lies out of the line by a railway.
        Campaign c = land();
        const int a = add(c, 1, 44, 20, 0), d = add(c, 2, 45, 20, 350), near = add(c, 1, 30, 26, 0), far = add(c, 1, 30, 43, 0);
        c.seed = 5, c.begin();
        for (int i : {near, far}) c.units[size_t(i)].men -= 3000, c.units[size_t(i)].held = true, c.units[size_t(i)].mission = Mission::Hold;
        c.units[size_t(d)].mission = Mission::Hold;
        const int fresh = c.heart(c.units[size_t(a)]);
        int fought = 0;
        while (c.hour < 24 * 10) { if (c.hour % 6 == 0 && fought < 60) c.order(a, Mission::Attack, 20 * 90 + 45), c.units[size_t(a)].nextIn = 0; c.step(); fought += c.units[size_t(a)].assault >= 0; if (fought >= 60) break; }
        Unit& u = c.units[size_t(a)];
        const int after = u.spent, men = u.men;
        check(fought >= 40 && after >= fought * 3, "hours of attack leave something in a division: thousandths", after);
        check(c.heart(u) <= fresh - after / 2 + 1, "and that much less is the most it can come back to", c.heart(u));
        check(c.units[size_t(near)].men > 17700 - 3000 || c.hour < 72, "men from the depots come to one that lies by the railway", c.units[size_t(near)].men);
        // Two days and a night in reach of the enemy: rested, and not whole.
        for (int k = 0; k < 48; ++k) u.assault = -1, u.mission = Mission::Hold, u.held = true, c.step();
        check(u.spent >= after - 24 && u.men <= men, "beside the enemy it stays as it is, and nobody joins it", u.spent);
        // Taken out, thirty squares back.
        u.cell = 26 * 90 + 20, u.path.clear(), u.next = u.target = -1;
        const int skill = u.experience;
        for (int k = 0; k < 24 * 14; ++k) c.step();
        check(u.spent < std::max(1, after - 200), "two weeks out of the line give it back", u.spent);
        check(u.men > men, "and its gaps are filled there", u.men - men);
        check(u.experience < skill + 1, "by men who know less than those they replace", skill - u.experience);
        check(c.units[size_t(far)].men <= 17700 - 3000, "nobody finds one that lies 140 km from any railway", c.units[size_t(far)].men);
    }
    {   // Surrounded without stores: supply runs out and the division lays down its arms.
        Campaign c = land();
        int d = add(c, 2, 60, 12, 0);
        for (int k = 0; k < 8; ++k) add(c, 1, 60 + kDx[k], 12 + kDy[k], 0);
        c.begin();
        for (int q : c.ground->landCells) if (c.ground->apart(q, 12 * 90 + 60) <= 4 && c.ground->apart(q, 12 * 90 + 60) > 0) c.owner[size_t(q)] = 1;
        for (int i = 1; i <= 8; ++i) c.units[size_t(i)].held = true, c.units[size_t(i)].mission = Mission::Hold;
        while (c.hour < 24 * 5) c.step();
        check(c.units[size_t(d)].cut > 72 || c.units[size_t(d)].gone_(), "a surrounded division knows it: hours cut off", c.units[size_t(d)].cut);
        for (int i = 1; i <= 8; ++i) c.order(i, Mission::Attack, 12 * 90 + 60);
        while (c.hour < 24 * 25 && !c.units[size_t(d)].gone_()) c.step();
        check(c.units[size_t(d)].gone_(), "and is gone after (hours)", c.hour);
        check(c.nations[2].prisoners > 5000, "most of it into captivity: prisoners", c.nations[2].prisoners);
    }
    {   // By rail 40 squares, 320 km, faster than a week's march; not in an hour either.
        Campaign c = land();
        int d = add(c, 1, 3, 25, 0);
        c.begin(), c.step();
        check(bool(c.entrain(d, 25 * 90 + 40)), "a train can be ordered", 1);
        while (c.hour < 400 && !(c.units[size_t(d)].train == Rail::None && c.units[size_t(d)].cell == 25 * 90 + 40)) c.step();
        check(c.hour > 24 && c.hour < 110, "an infantry division goes 300 km by rail in (hours)", c.hour);
    }
    auto war = [](int day = 0) {                                        // a small war run by its own staffs
        Campaign c = land(day);
        for (int s = 0; s < 2; ++s) {
            Hq h;
            h.name = s ? "Army East" : "Army West", h.nation = uint8_t(s + 1), h.level = 2, h.stance = s ? Stance::Hold : Stance::Attack, h.cell = 25 * 90 + (s ? 50 : 40);
            c.hqs.push_back(h), c.nations[h.nation].plans = true;
        }
        c.hqs[0].legs = {{"Eastfield", 25 * 90 + 52, -1}, {"Eastburg", 25 * 90 + 78, -1}};
        c.hqs[1].legs = {{"Easton", 20 * 90 + 65, 30 * 90 + 65}};
        for (int y = 14; y < 38; y += 3) c.units[size_t(add(c, y % 2 ? 1 : 0, 43, y, 0))].hq = 0;
        for (int y = 15; y < 38; y += 5) c.units[size_t(add(c, 2, 47, y, 350))].hq = 1;
        Wing w;
        w.name = "bombers", w.nation = 1, w.role = Role::Dive, w.planes = w.start = w.ready = 90, w.cell = 25 * 90 + 25;
        c.wings.push_back(w);
        c.begin();
        return c;
    };
    {   // The same seed, alone and beside others.
        Campaign a = war();
        for (int i = 0; i < 24 * 12; ++i) a.step();
        std::vector<uint64_t> h(6);
        std::vector<std::thread> pool;
        for (size_t t = 0; t < h.size(); ++t) pool.emplace_back([&, t] { Campaign b = war(); for (int i = 0; i < 24 * 12; ++i) b.step(); h[t] = b.hash(); });
        for (auto& t : pool) t.join();
        check(std::all_of(h.begin(), h.end(), [&](uint64_t v) { return v == a.hash(); }), "the same war on one thread and on six: equal hashes", double(h.size()));
        Campaign b = war();
        b.seed = 2;
        for (int i = 0; i < 24 * 12; ++i) b.step();
        check(a.hash() != b.hash(), "another seed gives another war", 1);
        int taken = 0;
        for (int c : a.ground->landCells) taken += a.ground->home[size_t(c)] == 2 && a.owner[size_t(c)] == 1;
        check(taken > 60, "the stronger army gains ground in twelve days: squares", taken);
    }
    {   // Whenever it is dated: chance and rhythms count from its first day. 1339 is 1 September 1939; 17 divides by nothing.
        auto told = [](const Campaign& c) {
            std::vector<int64_t> v;
            for (auto& u : c.units) v.insert(v.end(), {u.cell, u.men, u.tanks, u.guns, u.cohesion, u.supply, u.ammo, u.fatigue, u.dug, u.cut, int64_t(u.state), int64_t(u.mission), u.endHour < 0 ? -1 : u.endHour - c.midnight()});
            for (auto& w : c.wings) v.insert(v.end(), {w.planes, w.cell, w.zone});
            for (auto& e : c.events) v.push_back(e.hour - c.midnight()), v.push_back(int64_t(e.text.size()));
            for (uint8_t o : c.owner) v.push_back(o);
            return v;
        };
        Campaign a = war(0), b = war(1339), d = war(17);
        for (int i = 0; i < 24 * 12; ++i) a.step(), b.step(), d.step();
        check(told(a) == told(b) && told(a) == told(d), "the same war whenever it is dated: numbers compared", double(told(a).size()));
        check(b.hour == 1339 * 24 + 4 + 24 * 12 && dateOf(b.hour / 24) == "13 September 1939", "twelve days after 1 September 1939 it is the 13th", b.hour / 24);
    }
    {   // A bridge on the frontier stands prepared: it goes when the enemy is there, not before, and is mended by whoever holds it in peace and quiet.
        Campaign c = war();
        int cell = -1;
        for (int q : c.ground->landCells) for (int d = 0; d < 8 && cell < 0; ++d) if (const int o = c.ground->step(q, d); o >= 0 && c.owner[size_t(q)] == 2 && c.owner[size_t(o)] == 1) cell = q;
        Campaign::Charge k{{}, c.start, "the bridge"};
        k.bridge.id = 5, k.bridge.cell = cell, k.bridge.nation = 2, k.bridge.length = 50, k.bridge.sure = 1000, k.bridge.delay = 90;
        c.charges = {k};
        Campaign idle = c;
        idle.charges[0].bridge.nation = 3;                      // whose land it is not
        c.step();
        check(cell >= 0 && c.bridges.size() == 1 && c.bridges[0].state == Campaign::Bridge::Prepared && c.bridges[0].fuse > c.start * 60 + 45, "a bridge stands prepared, and its fuse burns when the enemy is there: minutes", c.bridges[0].fuse - c.start * 60);
        const int fuse = c.bridges[0].fuse;
        for (int i = 0; i < 5; ++i) c.step(), idle.step();
        check(c.bridges.size() == 1 && c.bridges[0].state == Campaign::Bridge::Blown && c.bridges[0].since == fuse && idle.bridges.empty(), "it goes at its minute", fuse);
        Campaign d = war();
        d.charges = c.charges;
        check(d.load(c.save()) && d.hash() == c.hash() && d.bridges.size() == 1, "and is saved", 1);
        Campaign e = war();                                     // in a battle the charges failed: the war hears of it, and does not put them back at the next hour
        Campaign::Bridge kept = k.bridge;
        kept.state = Campaign::Bridge::Prepared, kept.since = 100, e.bridges = {kept};
        sim::Bridge there;
        there.id = 5, there.state = sim::Bridge::Whole, there.since = 100;
        e.giveBack({there}, 0, 0, 1, 2, false);
        const bool stands = e.bridges[0].state == Campaign::Bridge::Prepared;
        there.since = 160, e.giveBack({there}, 0, 0, 1, 2, false);
        check(stands && e.bridges[0].state == Campaign::Bridge::Spent, "charges that failed in a battle are gone in the war too", e.bridges[0].state);
    }
    {   // The enemy blows a bridge: the player hears of it when somebody of his is there, and not before (findings 41, 44).
        Campaign c = war();
        c.player = 1, c.step(), c.step();                       // the war has begun
        int far = -1, near = -1;
        for (int q : c.ground->landCells) if (c.owner[size_t(q)] == 2) {
            bool close = false, free = c.at(q).empty();
            for (int d = 0; d < 8; ++d) if (const int o = c.ground->step(q, d); o >= 0) {
                close |= c.owner[size_t(o)] == 1;
                for (int i : c.at(o)) close |= c.friends(1, c.units[size_t(i)].nation);
            }
            if (free && !close && far < 0) far = q;
            if (close && near < 0) near = q;
        }
        for (int where = 0; where < 2; ++where) {
            Campaign w = c;
            Campaign::Bridge b;
            b.id = 5, b.cell = where ? near : far, b.nation = 2, b.length = 50, b.battle = true;
            w.bridges = {b};
            const size_t had = w.events.size();
            sim::Bridge there;
            there.id = 5, there.state = sim::Bridge::Blown, there.since = w.hour * 60 + 5, there.by = sim::Side::Poland, there.known = 2;
            w.giveBack({there}, 0, 0, 1, 2, false);
            int heard = 0;
            for (size_t i = had; i < w.events.size(); ++i) heard += w.hears(1, w.events[i]);
            check(far >= 0 && near >= 0 && w.bridges[0].state == Campaign::Bridge::Blown && w.knows(w.bridges[0], 1) == bool(where) && heard == where, where ? "    next to his troops he hears of it at once, and once" : "a bridge the enemy blows far from everybody of his: he hears nothing", heard);
            if (!where) {
                there.known = 3, w.giveBack({there}, 0, 0, 1, 2, false);
                for (size_t i = had; i < w.events.size(); ++i) heard += w.hears(1, w.events[i]);
                check(w.knows(w.bridges[0], 1) && heard == 1, "    until somebody in the battle has seen it", heard);
            }
        }
    }
    {   // What he has seen in peace is not whole again when he goes to war with whoever blew it (95).
        Campaign c = war();
        int far = -1;                                           // a square of country 2 with nobody of country 3 near
        for (int q : c.ground->landCells) if (far < 0 && c.owner[size_t(q)] == 2) {
            bool close = c.friends(3, 2);
            for (int d = 0; d < 8; ++d) if (const int o = c.ground->step(q, d); o >= 0) { close |= c.friends(3, c.owner[size_t(o)]); for (int i : c.at(o)) close |= c.friends(3, c.units[size_t(i)].nation); }
            if (!close && c.at(q).empty()) far = q;
        }
        auto down = [&](Campaign& w) { Campaign::Bridge b; b.id = 5, b.cell = far, b.nation = 2, b.length = 1000, b.state = Campaign::Bridge::Blown, b.since = w.hour * 60, w.bridges = {b}, w.player = 3; };
        const auto was2 = c.nations[2].foes, was3 = c.nations[3].foes;
        c.nations[3].foes = {}, c.nations[2].foes.drop(3);
        down(c);
        const size_t had = c.events.size();
        c.hearOf(c.bridges[0]);
        const bool seen = c.knows(c.bridges[0], 3), quiet = c.events.size() == had;
        c.nations[3].foes.add(2), c.nations[2].foes.add(3);
        check(far >= 0 && seen && quiet && c.knows(c.bridges[0], 3), "a bridge blown in a war that is not his: no word of it, and it stays down when he goes to war (95)", far);
        down(c), c.hearOf(c.bridges[0]);
        check(!c.knows(c.bridges[0], 3), "    but in his own war he hears of it only when somebody is there", 1);
        // And a battle on that ground begins with what each side knows (94).
        const std::vector<uint8_t> camp = [&] { std::vector<uint8_t> v(c.nations.size(), 0); v[2] = 1; return v; }();
        std::vector<sim::Bridge> to(1);
        to[0].id = 5, c.lend(to, camp);
        check(to[0].state == sim::Bridge::Blown && to[0].by == sim::Side::Poland && to[0].known == 2, "a battle begins there: his side does not know what the war has not told him (94)", to[0].known);
        c.bridges[0].told = true, to[0] = {}, to[0].id = 5, c.lend(to, camp);
        check(to[0].known == 3, "    and knows what it has", to[0].known);
        c.nations[2].foes = was2, c.nations[3].foes = was3;
    }
    {   // He wants his bridge to stand: the war sets no minute for it, not while the battle goes on and not after it, until he lets it go again (92).
        Campaign c = war();
        int cell = -1;
        for (int q : c.ground->landCells) for (int d = 0; d < 8 && cell < 0; ++d) if (const int o = c.ground->step(q, d); o >= 0 && c.owner[size_t(q)] == 2 && c.owner[size_t(o)] == 1) cell = q;
        Campaign::Bridge b;
        b.id = 5, b.cell = cell, b.nation = 2, b.length = 50, b.state = Campaign::Bridge::Prepared, b.since = c.start * 60 - 60, b.sure = 1000;
        c.bridges = {b}, c.player = 2;
        const std::vector<uint8_t> camp = [&] { std::vector<uint8_t> v(c.nations.size(), 0); v[2] = 1; return v; }();
        sim::Bridge there;
        there.id = 5, there.state = sim::Bridge::Prepared, there.by = sim::Side::Poland, there.since = b.since, there.spared = 2;
        Campaign free = c;
        c.giveBack({there}, 0, 0, 1, 2, false);
        std::vector<sim::Bridge> to(1);
        to[0].id = 5, c.lend(to, camp);
        const bool lent = to[0].state == sim::Bridge::Prepared && to[0].fuse < 0 && to[0].spared == 2;
        c.giveBack({there}, 0, 0, 1, 2, true);
        for (int i = 0; i < 30 && c.bridges.size() == 1 && c.bridges[0].state == Campaign::Bridge::Prepared; ++i) c.step(), free.step();
        check(lent && c.bridges.size() == 1 && c.bridges[0].state != Campaign::Bridge::Blown && free.bridges[0].state == Campaign::Bridge::Blown, "a bridge he wants to stand is not blown by the war, as the same one is without his word (92)", c.bridges.empty() ? -1 : c.bridges[0].state);
        Campaign d = war();
        d.bridges = {b}, d.giveBack({there}, 0, 0, 1, 2, false);
        const int held = d.bridges[0].fuse;
        there.spared = 0, d.giveBack({there}, 0, 0, 1, 2, false);
        check(held == Campaign::kHeld && d.bridges[0].fuse == -1, "    and is as any other when he takes that back (92)", d.bridges[0].fuse);
    }
    {   // Saved, loaded, and run on: no difference, at any hour.
        Campaign a = war();
        bool same = true, on = true;
        for (int i = 0; i < 24 * 9; ++i) {
            if (i % 17 == 3) {
                Campaign b = war();
                same &= b.load(a.save()) && b.hash() == a.hash();
                Campaign c = a;
                for (int k = 0; k < 30; ++k) b.step(), c.step();
                on &= b.hash() == c.hash();
            }
            a.step();
        }
        check(same, "saving and loading gives the same state", 1);
        check(on, "and the same thirty hours after it", 1);
        auto bytes = a.save();
        uint64_t before = a.hash();
        bytes.resize(bytes.size() / 2);
        check(!a.load(bytes) && a.hash() == before, "half a file is refused and changes nothing", double(bytes.size()));
        bool caught = true;
        bytes = a.save();
        for (size_t i = 0; i < bytes.size(); i += bytes.size() / 97) { auto bad = bytes; bad[i] ^= 0x7f; caught &= !a.load(bad) && a.hash() == before; }
        check(caught, "so is one with a single byte changed, wherever it is", 97);
    }
    {   // The file: several parts, a header by itself, damage found wherever it is.
        savefile::File f, g;
        std::string why;
        f.head.commit = "abc", f.head.minutes = 23400, f.head.line = "17 September 1939";
        Campaign a = war();
        f.parts = {{"theatre", a.save()}, {"economy", {1, 2, 3}}, {"battle:Mokra", {}}};
        const char* path = "/tmp/test_campaign.save";
        savefile::Header h;
        check(savefile::write(path, f, why) && savefile::read(path, g, why) && g.parts.size() == 3 && g.parts[0].bytes == f.parts[0].bytes && g.find("economy"), "a file of three parts comes back whole", double(savefile::pack(f).size()));
        check(savefile::peek(path, h, why) && h.line == f.head.line && h.minutes == 23400 && h.parts.size() == 3, "its header can be read alone", double(h.minutes));
        auto b = savefile::pack(f);
        bool caught = true;
        for (size_t i = 0; i < b.size(); i += 1 + b.size() / 211) { auto bad = b; bad[i] ^= 0x10; savefile::File x; caught &= !savefile::unpack(bad, x, why) && x.parts.empty(); }
        for (size_t n = 0; n < b.size(); n += 1 + b.size() / 53) { savefile::File x; caught &= !savefile::unpack({b.begin(), b.begin() + ptrdiff_t(n)}, x, why); }
        check(caught, "changed or cut short, it is refused", 264);
        std::remove(path);
    }
    {   // Orders: asked about first, on their way for hours, then carried out; refused with a reason.
        Campaign a = war();
        a.step();
        const int d = 0, there = 20 * 90 + 35;                  // a panzer division sent back to the west
        const Mission had = a.units[0].mission;
        const int32_t was = a.units[0].target;
        uint64_t before = a.hash();
        Reply r = a.consider(d, Mission::Withdraw, there);
        check(r && r.arrives == 3 && r.march > 0 && !r.way.empty() && a.hash() == before, "asking what an order would do changes nothing; hours on the way", r.arrives);
        check(a.consider(d, Mission::Attack, 46 * 90 + 30).answer == Answer::Neutral, "neutral ground is refused", 1);
        check(a.consider(999, Mission::Hold, 0).answer == Answer::Gone, "so is a unit that does not exist", 1);
        a.order(d, Mission::Withdraw, there);
        bool kept = true;
        for (int i = 0; i < 2; ++i) { a.step(); kept &= a.units[0].mission == had && a.units[0].target == was && a.progress(d).arrives > 0; }
        check(kept, "until it arrives the division goes on with the old order", a.progress(d).arrives);
        for (int i = 0; i < 2; ++i) a.step();
        check(a.units[0].mission == Mission::Withdraw && a.units[0].target == there, "then it obeys", 1);
        for (int i = 0; i < 72 && a.units[0].cell != there; ++i) a.step();
        for (int i = 0; i < 4; ++i) a.step();
        check(a.units[0].cell == there && a.progress(d).doing == Progress::Arrived, "and gets there (hour)", a.hour);
        for (int i = 0; i < 48; ++i) a.step();
        check(a.units[0].cell == there, "its staff leaves it alone until it is released", 1);
        a.release(d);
        for (int i = 0; i < 40; ++i) a.step();
        check(a.units[0].cell != there || a.units[0].target != there, "and takes it back then", 1);
    }
    {   // The enemy has fallen and another country is to be attacked in three weeks: the armies go to its border and wait there for the day.
        Campaign a = war();
        for (int i = 0; i < 6; ++i) a.step();
        for (auto& u : a.units) if (u.nation == 2) u.men = 0, u.state = State::Destroyed;
        a.nations[2].fallen = true;
        for (int i = 0; i < 72; ++i) a.step();                  // until the last reports of him are old
        Turn t;
        t.hour = a.midnight() + 24 * 25, t.nation = 1, t.against = 3, t.what = Turn::Enter, t.text = "Invades North";
        a.timeline.push_back(t);
        const Assembly before = a.assembly(Nations{3}, t.hour, 1);
        const uint64_t was = a.hash();
        check(before.wanted > 3 && before.there < before.wanted && before.byThen > before.there && a.hash() == was, "a general staff knows how many divisions can be at a border by a day, of " + std::to_string(before.wanted) + " and " + std::to_string(before.there) + " there", before.byThen);
        for (int i = 0; i < 24 * 18; ++i) a.step();
        const Assembly after = a.assembly(Nations{3}, t.hour, 1);
        int over = 0;
        for (auto& u : a.units) if (u.nation == 1 && !u.gone_()) over += a.ground->y(u.cell) >= 44;
        check(after.there * 10 >= after.wanted * 8 && !over && !a.deployments.empty(), "they are there before it, and nobody has crossed: of " + std::to_string(after.wanted) + " divisions, " + std::to_string(over) + " over it", after.there);
        Campaign b = war();
        check(b.load(a.save()) && b.hash() == a.hash() && b.deployments.size() == a.deployments.size(), "saved and loaded on the way", 1);
        for (int i = 0; i < 24 * 6; ++i) a.step();
        check(a.enemies(1, 3) && a.hqs[0].stance == Stance::Attack && a.deployments.empty(), "then it is war, and the army is let go", 1);
    }
    {   // On the eve of an attack a staff already weighs its courses, and what is approved then is what it does in the morning.
        Campaign a = war();
        const uint64_t before = a.hash();
        const auto o = a.weigh(0);
        check(!a.war(1) && o.size() >= 3 && a.hash() == before, "courses on the eve of an attack, and asking changes nothing", double(o.size()));
        size_t k = 0;
        while (k + 1 < o.size() && (o[k].objective < 0 || o[k].objective == o[0].objective)) ++k;
        const bool taken = !o.empty() && bool(a.approve(0, o[k]));
        for (int i = 0; i < 12; ++i) a.step();
        check(taken && a.war(1) && a.hqs[0].plan == o[k].plan && a.hqs[0].objective == o[k].objective, "one of them approved before the war is what the army does in it", double(k));
    }
    {   // The staff's options, approved, changed, and an army under orders of the player.
        Campaign a = war();
        for (int i = 0; i < 20; ++i) a.step();
        auto o = a.weigh(0);
        check(o.size() >= 3 && !o[0].name.empty() && !o[0].arrows.empty(), "a staff weighs several courses", double(o.size()));
        a.ask(0, true);
        for (auto& k : o) if (k.plan == Hq::Halt) a.approve(0, k);
        for (int i = 0; i < 14; ++i) a.step();
        int stopped = 0, all = 0;
        for (auto& u : a.units) if (u.nation == 1) ++all, stopped += u.mission == Mission::Hold;
        check(a.hqs[0].plan == Hq::Halt && stopped == all, "it does the one approved: divisions halted", stopped);
        Hq::Option mine = o[0];
        mine.plan = Hq::Drive, mine.objective = 25 * 90 + 52;
        for (auto& w : mine.arrows) w.to = 15 * 90 + 52;        // the player bends the arrow to the south
        a.approve(0, mine);
        for (int i = 0; i < 14; ++i) a.step();
        int south = 0;
        for (auto& u : a.units) if (u.nation == 1 && u.target >= 0) south += u.mission == Mission::Attack && a.ground->y(u.target) < 24;
        check(south * 2 > all, "and one he has changed: divisions going his way", south);
        Directive d;
        d.stance = Stance::Attack, d.objective = 35 * 90 + 60, d.axis = {35 * 90 + 50}, d.left = {44 * 90 + 40, 44 * 90 + 70}, d.right = {28 * 90 + 40, 28 * 90 + 70};
        check(bool(a.direct(0, d)), "a directive is accepted", a.consider(0, d).odds);
        for (int i = 0; i < 24; ++i) a.step();
        int inside = 0, given = 0;
        for (auto& u : a.units) if (u.nation == 1 && !u.gone_() && u.mission == Mission::Attack) ++given, inside += a.ground->y(u.target) >= 27;
        check(a.hqs[0].held && given > 0 && inside == given, "its divisions are given targets between the boundaries", inside);
        d = {}, d.stance = Stance::Withdraw, d.line = {10 * 90 + 36, 40 * 90 + 36};
        a.direct(0, d);
        for (int i = 0; i < 96; ++i) a.step();
        int back = 0;
        for (auto& u : a.units) if (u.nation == 1 && !u.gone_()) back += a.ground->x(u.cell) <= 38;
        check(back * 3 >= all * 2, "and go back to a line when told", back);
        a.releaseHq(0);
        for (int i = 0; i < 48; ++i) a.step();
        check(!a.hqs[0].held && a.hqs[0].stance == Stance::Attack, "released, the staff attacks again", 1);
    }
    {   // A place inside a front is taken when he has stood on it for a day, though the enemy lies in the next square: it was told as "held up before" it for weeks.
        for (const bool course : {true, false}) {
            Campaign a = war();
            a.player = 1, a.setWaits(true);
            for (auto& u : a.units) if (u.nation == 2) u.cell = u.cell / 90 * 90 + 49, u.held = true, u.mission = Mission::Hold, u.dug = 1000;        // four squares behind the border, and they stay
            for (int k = 0; k < 2; ++k) { const int i = add(a, 2, 49, 25, 1000); a.units[size_t(i)].hq = 1, a.units[size_t(i)].held = true, a.units[size_t(i)].mission = Mission::Hold; }
            const int goal = 25 * 90 + 48;
            for (int i = 0; i < 12; ++i) a.step();
            bool went = false;
            if (course) { for (Hq::Option o : a.weigh(0)) if (!went && o.plan == Hq::Drive) { o.objective = goal; for (auto& w : o.arrows) w.to = goal; a.approve(0, o), went = true; } }
            else { Directive d; d.stance = Stance::Attack, d.objective = goal, went = bool(a.direct(0, d)); }
            int first = -1, told = -1, stuck = 0, about = 0;
            for (int i = 0; i < 24 * 8 && told < 0; ++i) {
                a.step();
                if (first < 0) { for (auto& u : a.units) if (u.nation == 1 && u.cell == goal) first = a.hour; if (first >= 0) for (auto& u : a.units) about += u.nation == 2 && !u.gone_() && a.ground->apart(u.cell, goal) == 1; }        // on the day he comes to stand there: some days later they may have been beaten
                stuck += a.hqs[0].wants == Hq::HeldUp;
                if (a.hqs[0].wants == Hq::Reached) told = a.hour;
            }
            check(about > 0, "the enemy lies in the next square: divisions", about);
            check(went && first >= 0 && told >= 0 && told <= first + 60, std::string(course ? "a course" : "an order") == "a course" ? "a course into a front: hours from standing there to being told so" : "an order into a front: hours from standing there to being told so", told - first);
            check(!stuck, "and never that it is held up before it", stuck);
        }
    }
    {   // What is known: never the whole, never live.
        Campaign a = war();
        a.player = 1, a.begin();
        auto s = a.sightings(1);
        int there = 0;
        for (auto& u : a.units) there += u.nation == 2;
        check(s.size() < size_t(there) || there < 3, "before the war the files do not hold every division: known", double(s.size()));
        bool own = false, exact = false;
        for (int i = 0; i < 100; ++i) {
            a.step();
            for (auto& k : a.sightings(1)) own |= k.nation == 1, exact |= k.hour > a.hour || (k.men && k.men % 1000);
        }
        check(!own && !exact, "sightings are of others, dated, and in round numbers", double(a.sightings(1).size()));
    }
    {   // Troops of a corps: lent, on the road, adding their weight, lost with the division.
        Campaign a = war();
        TroopType y;
        y.id = "howitzers", y.men = 500, y.guns = 12, y.calibre = 150;
        a.troopTypes.push_back(y);
        y = {}, y.id = "sappers", y.arm = TroopType::Engineer, y.men = 650, a.troopTypes.push_back(y);
        for (int i = 0; i < 2; ++i) { Troop t; t.id = t.name = y.id, t.type = int16_t(i), t.nation = 1, t.hq = 0, t.men = a.troopTypes[size_t(i)].men, t.guns = int16_t(a.troopTypes[size_t(i)].guns), t.cell = 25 * 90 + 40, a.troops.push_back(t); }
        a.begin();
        for (int i = 0; i < 3; ++i) a.step();
        check(a.troops[0].with >= 0 && a.aid(a.troops[0].with).guns > 20, "on the first morning the staff has lent its heavy guns to a division", a.aid(a.troops[0].with).guns);
        for (int i = 0; i < 10; ++i) a.step();                  // the first moves were prepared; from now on the road takes time
        int other = a.troops[0].with == 0 ? 1 : 0;
        const float alone = a.power(a.units[size_t(other)], true);
        check(a.lendTo(0, other) && a.aid(other).guns == 0, "sent to another, they are on the road first: hours", a.troops[0].there - a.hour);
        a.hour = a.troops[0].there, a.lendTo(1, other);
        a.step();
        check(a.aid(other).guns > 20 && a.power(a.units[size_t(other)], true) > alone + 1, "then they add to its strength, per cent", 100 * a.power(a.units[size_t(other)], true) / alone - 100);
        Campaign b = war();
        b.troopTypes = a.troopTypes, b.troops = a.troops;
        check(b.load(a.save()) && b.hash() == a.hash(), "and are saved with the rest", 1);
        const int was = a.troops[0].men;
        for (int i = 0; i < 3 && !a.units[size_t(other)].gone_(); ++i) {                     // the division is shut in and at its end
            a.units[size_t(other)].men = 100, a.units[size_t(other)].cohesion = 0, a.units[size_t(other)].cut = 200, a.units[size_t(other)].supply = 0;
            a.step();
        }
        check(a.units[size_t(other)].gone_() && a.troops[0].men < was / 2, "when it lays down its arms, so do they: men left", a.troops[0].men);
    }
    {   // Formations change: one becomes another, one goes home, one is lost before its day.
        Campaign a = war();
        a.units[0].id = "light", a.units[1].id = "guards", a.units[2].id = "gone";
        Unit u;
        u.id = "panzer", u.name = "6th Panzer Division", u.nation = 1, u.men = u.start = 11800, u.tanks = 200, u.cell = 25 * 90 + 20, u.ready = 24 * 4;
        a.later = {u};
        u.id = "abroad", u.name = "raised in the east", u.cell = 25 * 90 + 85;            // an address the enemy holds
        a.later.push_back(u);
        Change c;
        c.hour = 24 * 2, c.id = "light", c.what = Change::Into, c.into = {"panzer"}, a.changes.push_back(c);
        c = {}, c.hour = 24 * 2, c.id = "guards", c.what = Change::Furlough, c.ready = 24 * 60, a.changes.push_back(c);
        c = {}, c.hour = 24 * 2, c.id = "gone", c.what = Change::Rename, c.name = "Nobody", a.changes.push_back(c);
        for (size_t i = 0; i < 3; ++i) a.units[i].cell = a.units[i].target = int(20 + i) * 90 + 5, a.units[i].hq = -1;                // in the rear
        a.step();
        a.units[2].state = State::Destroyed, a.units[2].men = 0;
        bool both = false;
        for (int i = 0; i < 24 * 8; ++i) {
            a.step();
            bool fresh = false;
            for (auto& k : a.units) fresh |= k.id == "panzer" && !k.gone_();
            both |= fresh && !a.units[0].gone_();
        }
        int found = 0;
        for (auto& k : a.units) if (k.id == "panzer" || k.id == "abroad") found += a.friends(1, a.owner[size_t(k.cell)]);
        check(!both && a.units[0].state == State::Disbanded, "a division that becomes another is never there twice", 1);
        check(found == 2, "new divisions stand on their own side's land, wherever their depot was", found);
        check(a.units[1].state == State::Mobilising && a.units[1].men * 5 < a.units[1].start, "one on furlough leaves a cadre: men", a.units[1].men);
        check(a.units[2].name != "Nobody", "one that was lost does not change", 1);
        Campaign b = war();
        b.changes = a.changes, b.later = a.later;
        check(b.load(a.save()) && b.hash() == a.hash(), "and all this survives saving", 1);
    }
    {   // Leaving history: a war called off, a war declared, and who comes to help.
        Campaign a = war();
        a.player = 1;
        Turn t;
        t.nation = 3, t.against = 1, t.hour = 48, t.what = Turn::War, t.text = "Declares war on West", t.condition = "West has invaded East";
        a.timeline.push_back(t);
        a.answers.push_back({2, 3, 0, 2, true, ""});
        Campaign b = a;
        check(a.decisions().size() == 1 && a.decide(a.decisions()[0].turn, false), "the first step is the player's to refuse", 1);
        for (int i = 0; i < 80; ++i) a.step();
        check(!a.war(1) && !a.war(3), "then there is no war, and nobody declares one over it", 1);
        for (int i = 0; i < 80; ++i) b.step();
        check(b.enemies(1, 2) && b.enemies(1, 3), "otherwise both come as history had them", 1);
        check(a.declare(1, 3) == Answer::Yes, "the player attacks another country", 1);
        for (int i = 0; i < 100; ++i) a.step();
        check(a.enemies(1, 3) && a.enemies(1, 2), "and its guarantor comes to its help", 1);
        Campaign d = b;                                         // the guarantor is at war with its equal already: a second one attacks
        d.nations[4].name = "North", d.nations[4].start = d.nations[2].start * 2, d.nations[1].start = std::max(d.nations[1].start, d.nations[2].start);
        t.nation = 4, t.against = 3, t.hour = d.hour, t.what = Turn::Enter, t.choice = 1, t.text = "Enters East", t.condition = "";
        d.timeline.push_back(t);
        for (int i = 0; i < 100; ++i) d.step();
        check(d.enemies(4, 3) && !d.enemies(2, 4), "who fights one great power does not take on a second for a third country", 1);
    }
    {   // Peace with one of two enemies, the other of which has fallen long ago: whoever stands on the first one's land goes home all the same.
        Campaign a = war();
        const int there = add(a, 1, 30, 46, 0, "in the north");
        a.begin(), a.step();
        a.nations[1].foes.add(3), a.nations[3].foes.add(1), a.nations[3].warSince = a.hour;
        a.nations[2].fallen = true;
        a.owner[46 * 90 + 30] = 1;
        for (int i = 0; i < 6; ++i) a.step();
        a.peace(1, 3);
        check(a.enemies(1, 2) && !a.enemies(1, 3), "peace with one of two enemies", 1);
        for (int i = 0; i < 24 * 12; ++i) a.step();
        check(!a.units[size_t(there)].gone_() && a.law[size_t(a.units[size_t(there)].cell)] == 1, "its divisions leave the land of the one it made peace with, whatever other war it has", a.ground->y(a.units[size_t(there)].cell));
        check(a.hostileNear(a.units[size_t(there)].cell, 3) == 0, "and nobody there fears it any more", 1);
        // Nothing the peace has worked out may be lacking in a war read from a file.
        Campaign b = war();
        b.units = a.units;
        check(b.load(a.save()) && b.hash() == a.hash(), "saved in that peace", 1);
        for (int i = 0; i < 48; ++i) a.step(), b.step();
        check(b.hash() == a.hash(), "and it goes on the same", 1);
    }
    {   // An armistice while a division is in a battle of companies: it comes out of it, and goes home like the others.
        Campaign a = war();
        for (int i = 0; i < 6; ++i) a.step();
        int in = -1;
        for (size_t i = 0; i < a.units.size(); ++i) if (a.units[i].nation == 2 && !a.units[i].gone_()) in = int(i);
        a.units[size_t(in)].state = State::Away;
        const int taken = a.nations[2].prisoners;
        a.stops(2, true, true, "East signs an armistice");
        a.units[size_t(in)].state = State::Ready;
        for (int i = 0; i < 3; ++i) a.step();
        check(a.units[size_t(in)].state == State::Disbanded && a.nations[2].prisoners == taken, "whoever comes out of a battle after the armistice goes home: prisoners more", a.nations[2].prisoners - taken);
    }
    {   // Railways at peace: trains clear the line, and what a war has cut is put back.
        Campaign a = land();
        a.timeline.clear();
        std::vector<int> who;
        for (int k = 0; k < 5; ++k) who.push_back(add(a, 1, 3, 25, 0));
        a.begin(), a.step();
        int went = 0, there = 0;
        for (int i : who) went += bool(a.entrain(i, 25 * 90 + 40));
        for (int x = 14; x < 18; ++x) a.track[size_t(10 * 90 + x)] = 100;
        for (int i = 0; i < 24 * 14; ++i) a.step();
        for (int i : who) there += a.units[size_t(i)].train == Rail::None && a.ground->apart(a.units[size_t(i)].cell, 25 * 90 + 40) <= 2;
        check(went == 5 && there == 5, "five divisions by one line in peace: all arrive", there);
        for (int x = 28; x < 33; ++x) a.track[size_t(25 * 90 + x)] = uint8_t(x * 3 % 40);
        int days = 0, down = 1;
        for (; days < 60 && down; ++days) { for (int i = 0; i < 24; ++i) a.step(); down = 0; for (int x = 28; x < 33; ++x) down += a.track[size_t(25 * 90 + x)] < 100; }
        check(!down, "a line that the war has cut is whole again in peace: days", days);
    }
    {   // Men under arms, for shares: those who will be called up count from the start, as they do in the losses.
        Campaign a = land();
        a.timeline.clear();
        const int i = add(a, 2, 60, 25, 0);
        a.units[size_t(i)].men = a.units[size_t(i)].peace = 5000;
        a.begin();
        check(a.nations[2].start == a.units[size_t(i)].start, "an army in peace is reckoned by what it will be: men", a.nations[2].start);
    }
    {   // Whose order it is. A directive counts when it has arrived at the division and not before; given back to its staff, an army is given back.
        Campaign a = war();
        a.player = 1;
        for (int i = 0; i < 24; ++i) a.step();
        Hq group;
        group.name = "Army Group", group.nation = 1, group.level = 3, group.cell = a.hqs[0].cell;
        a.hqs.push_back(group), a.hqs[0].parent = 2;
        for (int i = 0; i < 2; ++i) a.step();
        auto told = [&] { int n = 0; for (auto& u : a.units) n += u.nation == 1 && u.told; return n; };
        const bool attacking = std::any_of(a.units.begin(), a.units.end(), [](const Unit& u) { return u.nation == 1 && u.mission == Mission::Attack; });
        Directive d;
        d.stance = Stance::Attack, d.objective = 35 * 90 + 60;
        const Reply r = a.direct(2, d);
        int early = 0;
        for (int i = 0; i < r.arrives; ++i) { a.step(); if (i + 1 < r.arrives) early += told(); }
        check(r && attacking && !early && a.hqs[0].held, "a directive to the army group: until it arrives nobody attacks by the player's order", early);
        for (int i = 0; i < 24; ++i) a.step();
        check(told() > 3, "then its divisions do", told());
        int other = 0;
        for (auto& u : a.units) other += u.nation == 1 && u.told && u.mission == Mission::Attack && a.ground->apart(u.target, d.objective) > 40;
        a.releaseHq(0);
        check(!told() && a.hqs[2].held, "one army of it is given back to its staff: divisions that still go by his order", told());
        for (int i = 0; i < 24; ++i) a.step();
        check(!told(), "a day later too, though the group is still his", told());
        {   // A new attack signed when the old goal has been taken is not reported as reached, and does not end before it has begun.
            Campaign c = war();
            c.player = 1;
            for (int i = 0; i < 24; ++i) c.step();
            Directive one = d, two = d;
            one.objective = 25 * 90 + 47, two.objective = 25 * 90 + 65;
            c.direct(0, one);
            for (int i = 0; i < 24 * 8 && c.enemies(1, c.owner[size_t(one.objective)]); ++i) c.step();
            const bool ours = !c.enemies(1, c.owner[size_t(one.objective)]);
            for (int i = 0; i < 24; ++i) c.step();
            const size_t before = c.events.size();
            const Reply n = c.direct(0, two);
            for (int i = 0; i < n.arrives + 2; ++i) c.step();
            int wrong = 0;
            for (size_t i = before; i < c.events.size(); ++i) wrong += c.events[i].what == Event::Done && c.events[i].hq == 0;
            check(ours && n && !wrong && c.hqs[0].runs && c.hqs[0].stance == Stance::Attack && c.hqs[0].running.objective == two.objective, "a new attack after the old goal was taken: reported as reached before it begins", wrong);
            // While a second order travels the first one runs.
            Directive back = two;
            back.objective = 30 * 90 + 60;
            const Reply m = c.direct(0, back);
            c.step();
            check(m && c.hqs[0].running.objective == two.objective && c.hqs[0].order.objective == back.objective, "until the next one arrives it goes by the one before", 1);
        }
        // The same with a halt: it does not call off what is under way before it has arrived.
        Campaign b = war();
        b.player = 1;
        for (int i = 0; i < 24; ++i) b.step();
        b.direct(0, d);
        for (int i = 0; i < 30; ++i) b.step();
        Directive h;
        h.stance = Stance::Halt;
        const Reply k = b.direct(0, h);
        int left = 0;
        for (auto& u : b.units) left += u.nation == 1 && u.told;
        b.step();
        int still = 0;
        for (auto& u : b.units) still += u.nation == 1 && u.told;
        check(k && k.arrives > 1 && left > 3 && still == left, "a halt that is on its way changes nothing yet: divisions under the old order", still);
    }
    {   // Sent against the same place, they go together: the one that has stood before the enemy for weeks waits for the other, for half a day at most.
        for (const bool comes : {true, false}) {
            Campaign a = land();
            a.player = 1;
            const int front = add(a, 1, 44, 25, 900), behind = add(a, 1, comes ? 42 : 39, 25, 900), foe = add(a, 2, 45, 25, 300);
            a.units[size_t(foe)].mission = Mission::Hold;
            a.begin();
            for (int i = 0; i < 3; ++i) a.step();
            a.units[size_t(front)].mission = a.units[size_t(behind)].mission = Mission::Hold;
            const Reply r = a.order(front, Mission::Attack, 25 * 90 + 45);
            a.order(behind, Mission::Attack, 25 * 90 + 45);
            int first = -1, together = -1, had = 0;
            for (int i = 0; i < 24 * 4 && first < 0; ++i) { a.step(); if (!had && a.units[size_t(front)].told) had = a.hour; if (a.units[size_t(front)].assault >= 0) first = a.hour, together = a.ground->apart(a.units[size_t(behind)].cell, 25 * 90 + 45); }
            check(r && first >= 0 && (comes ? first > had + 2 && first <= had + 15 : first <= had + 15), comes ? "a division at the front waits for the other sent with it: hours" : "but not for days for one that is far off: hours", first - had);
            (void)together;
        }
    }
    {   // It stops once and says so once; and it says what is lacking.
        Campaign a = land();
        a.player = 1;
        const int one = add(a, 1, 44, 25, 0), foe = add(a, 2, 45, 25, 900);
        a.units[size_t(foe)].mission = Mission::Hold;
        a.begin();
        for (int i = 0; i < 3; ++i) a.step();
        a.order(one, Mission::Attack, 25 * 90 + 45);
        for (int i = 0; i < 12; ++i) a.step();
        auto said = [&] { int n = 0; for (auto& e : a.events) n += e.what == Event::Stuck && e.unit == one; return n; };
        const bool began = a.units[size_t(one)].assault >= 0;
        a.units[size_t(one)].cohesion = 650, a.units[size_t(one)].ammo = 40;
        for (int i = 0; i < 4; ++i) a.units[size_t(one)].ammo = 40, a.step();
        const std::string text = a.events.empty() ? "" : [&] { std::string t; for (auto& e : a.events) if (e.what == Event::Stuck && e.unit == one) t = e.text; return t; }();
        const int once = said();
        for (int i = 0; i < 9; ++i) a.units[size_t(one)].ammo = 900, a.units[size_t(one)].cohesion = std::min<int>(a.units[size_t(one)].cohesion, 650), a.step();
        check(began && once == 1 && said() <= 2 && text.find("shells") != std::string::npos && text.find("bread") == std::string::npos, "out of shells it stops, says so once, and says shells: messages", once);
        Unit dry = a.units[size_t(one)];
        dry.supply = dry.ammo = 900, dry.fuel = 30, dry.type = 0;
        const std::string fuel = a.dry(dry);
        dry.fuel = 900, dry.supply = 20;
        check(fuel == "petrol" && std::string(a.dry(dry)) == "bread", "a motorised division without petrol says petrol", 1);
    }
    {   // Attacked from two sides while its army is still being called up: nobody has been lost, so nobody runs for a neutral border.
        Campaign a = land();
        a.timeline.clear();
        a.nations[4].name = "South";
        for (int s = 0; s < 2; ++s) { Hq h; h.name = s ? "Second Army" : "First Army", h.nation = 1, h.level = 2, h.stance = Stance::Hold, h.cell = (20 + 10 * s) * 90 + 40; a.hqs.push_back(h); }
        for (int k = 0; k < 10; ++k) {
            Unit& u = a.units[size_t(add(a, 1, 40, 12 + 3 * k, 0))];
            u.hq = int16_t(k / 5);
            if (k % 5 > 1) u.peace = u.men = u.start * 3 / 10, u.home = true, u.ready = 24 * 30;
        }
        a.units[size_t(add(a, 2, 47, 20, 0))].mission = Mission::Hold;
        a.units[size_t(add(a, 2, 47, 30, 0))].nation = 4;
        a.begin();
        for (int o : {2, 4}) { Turn t; t.hour = 0, t.nation = uint8_t(o), t.against = 1, t.what = Turn::Enter, t.text = "Attacks West", t.choice = 1; a.timeline.push_back(t); }
        int fled = 0;
        for (int i = 0; i < 24 * 6; ++i) { a.step(); for (auto& q : a.hqs) fled += q.plan == Hq::Flee; for (auto& u : a.units) fled += u.nation == 1 && u.mission == Mission::Refuge; }
        check(a.enemies(1, 2) && a.enemies(1, 4) && !fled, "two enemies while the reserve is still coming: nobody flees over a neutral border", fled);
    }
    {   // Another order of battle: the file is refused, not read askew.
        Campaign a = war(), b = war();
        Unit u;
        u.id = "raised", u.name = "raised later", u.nation = 1, u.men = u.start = 1000, u.cell = 25 * 90 + 5, u.ready = 24 * 900;
        a.later = {u}, u.id = "another", b.later = {u};
        a.step(), b.step();
        const uint64_t was = b.hash();
        check(!b.load(a.save()) && b.hash() == was, "a save of other data files is refused and changes nothing", 1);
    }
    {   // The air: groups on fields under commands, fit machines, orders, railways, fields that are lost, supply from above.
        auto sky = [&] {
            Campaign c = war();
            c.wings.clear();
            c.player = 1;                                       // who gives orders to these commands: those of everybody else get theirs from their own staffs each morning, purposes.cpp
            c.airHqs = {{"fleet", "Fleet", "", 1, -1, false, {}}, {"division", "Division", "", 1, 0, false, {}}};
            auto wing = [&](const char* name, uint8_t n, Role r, int planes, int ready, int x, int air) { Wing w; w.name = name, w.nation = n, w.role = r, w.planes = w.start = int16_t(planes), w.ready = int16_t(ready), w.cell = 25 * 90 + x, w.air = int16_t(air), w.reach = 500; c.wings.push_back(w); };
            wing("bombers", 1, Role::Bomber, 120, 90, 25, 1), wing("dive bombers", 1, Role::Dive, 60, 50, 25, 1), wing("fighters", 1, Role::Fighter, 40, 40, 25, 0), wing("transports", 1, Role::Transport, 60, 60, 25, 0), wing("theirs", 2, Role::Fighter, 30, 25, 65, -1);
            c.begin();
            return c;
        };
        Campaign a = sky();
        for (int i = 0; i < 24 * 5; ++i) a.step();
        const Wing& b = a.wings[0];
        check(b.zone >= 0 && b.ready < b.planes && b.planes < b.start && b.ready > b.planes / 3, "of the bombers some are lost and more stand in the hangar: fit", b.ready);
        // An order to the fleet holds for the division below it.
        const int easton = 25 * 90 + 65;
        check(a.fly(0, {Sortie::Rails, -1, easton}) == Answer::Yes && a.airOrder(a.wings[1]) == &a.airHqs[0], "a command is told to break a railway", 1);
        int cut_ = 0, obeyed = 0;
        for (int i = 0; i < 24 * 6; ++i) { a.step(); cut_ += a.track[size_t(easton)] < 100; if (a.hour % 24 == 6) obeyed += a.wings[0].sortie == Sortie::Rails && a.wings[0].zone == a.zoneOf(easton); }
        check(obeyed >= 5 && cut_ > 6, "and does nothing else; hours the junction is out of use", cut_);
        const AirToll &one = a.wings[0].total, &now = a.wings[0].today;
        const auto [can, fit] = a.reach(1, {Sortie::Rails, -1, easton});
        check(one.flown > 300 && one.lost + now.lost > 0 && one.lost + now.lost <= a.wings[0].start - a.wings[0].planes, "what a group has done is written down: machines sent out", one.flown);
        a.wings[1].reach = 100;
        const auto less = a.reach(1, {Sortie::Rails, -1, 25 * 90 + 89});
        check(fit == a.wings[0].ready + a.wings[1].ready && can == fit && less.first == a.wings[0].ready && less.second == fit, "and how many could fly somewhere now", less.first);
        Campaign r = sky();                                     // before anybody has blown it up in leaving
        r.fly(0, {Sortie::Rails, -1, easton});
        for (int i = 0; i < 24 * 3; ++i) r.step();
        int cuts = 0, told = 0;
        for (auto& w : r.wings) cuts += w.total.cuts + w.today.cuts;
        for (auto& e : r.events) told += e.what == Event::Raid && e.cell == easton;
        check(cuts > 0 && told == cuts, "a junction put out of use is told, and counted for the group that did it", cuts);
        a.fly(1, {Sortie::Rest, -1, -1});
        for (int i = 0; i < 24 * 5; ++i) a.step();
        check(a.wings[0].sortie == Sortie::Rest && a.wings[0].ready > a.wings[0].planes * 3 / 4, "a division left on the ground gets its machines back: fit", a.wings[0].ready);
        Campaign d = sky();
        d.fly(0, {Sortie::Rest, -1, -1});
        check(d.load(a.save()) && d.hash() == a.hash() && d.airHqs[1].held, "orders and hangars are saved", 1);

        Campaign f = sky();                                     // bombs on an airfield, and the field itself lost
        f.fly(1, {Sortie::Airfields, -1, easton});
        f.fly(0, {Sortie::Rest, -1, -1}), f.fly(1, {Sortie::Airfields, -1, easton});
        const int before = f.wings[4].planes;
        for (int i = 0; i < 24 * 3; ++i) f.step();
        check(f.wings[4].planes < before, "aircraft are caught on their field: left", f.wings[4].planes);
        const int left = f.wings[4].planes, where = f.wings[4].cell;
        for (int c : f.ground->landCells) if (f.ground->x(c) < 70 && f.ground->y(c) < 44) f.owner[size_t(c)] = 1;
        for (int i = 0; i < 24; ++i) f.step();
        check(f.wings[4].cell != where && f.wings[4].planes < left && f.friends(2, f.owner[size_t(f.wings[4].cell)]), "a lost field: the rest flies out, what cannot fly stays", f.wings[4].planes);

        Campaign s = sky();                                     // a division far ahead, without a road, petrol or shells
        const int p = add(s, 0, 60, 8, 0, "spearhead");
        s.begin();
        for (int k = 0; k < 24; ++k) { Unit& u = s.units[size_t(p)]; u.fuel = 0, u.held = true, u.mission = Mission::Hold, u.target = u.cell; s.step(); }
        const bool dry = s.units[size_t(p)].fuel == 0;
        for (int k = 0; k < 24 * 3; ++k) s.step();
        check(dry && s.units[size_t(p)].fuel > 100 && s.wings[3].planes < 60 + 1, "transport aircraft bring petrol to a spearhead nobody else reaches: thousandths", s.units[size_t(p)].fuel);
    }
    {   // A division put together from what others left of theirs comes only when they are lost, and an army goes home only from a war that is over.
        Campaign a = war();
        Unit r = a.units[size_t(add(a, 2, 80, 20, 0, "remains"))];
        a.units.pop_back(), r.ready = 24, a.later = {r};
        const int lost = add(a, 2, 80, 40, 0, "lost");
        a.rebuilt = {{"remains", false, {"lost"}}, {"never", false, {"nobody"}}};
        r.id = "never", a.later.push_back(r);
        Change over;
        over.hour = 24, over.what = Change::Disband, over.id = "third", over.needs = "fallen West";
        a.begin();
        for (Unit& u : a.units) if (u.nation == 1) u.held = true, u.mission = Mission::Hold, u.target = u.cell;      // three weeks, and the land it is to be formed in must still be there
        auto there = [&] { return std::any_of(a.units.begin(), a.units.end(), [](const Unit& u) { return u.id == "remains"; }); };
        auto days = [&](int n) { for (int i = 0; i < 24 * n; ++i) { a.nations[2].fallen = false; a.step(); } };
        days(4);
        const bool early = there();
        a.units[size_t(lost)].men = 1000;
        days(7);
        const bool soon = there();
        days(10);
        check(!early && !soon && there(), "what was made of a lost division comes when it is lost, and needs its time", there());
        check(std::none_of(a.units.begin(), a.units.end(), [](const Unit& u) { return u.id == "never"; }), "and what was made of one that nobody has raised does not come", 0);
        Campaign b = land();
        b.timeline.clear();
        add(b, 2, 82, 20, 0, "third"), b.changes = {over}, b.begin();
        for (int i = 0; i < 24 * 9; ++i) b.step();
        const bool kept = !b.units[0].gone_();
        b.nations[1].fallen = true;
        for (int i = 0; i < 26; ++i) b.step();
        check(kept && b.units[0].state == State::Disbanded, "and what an armistice did waits for it", kept);
    }
    {   // Treaties. The border strip of East is area 1, its middle area 2, the rest of it area 3.
        auto world = [&](bool peace) {
            Campaign c = land();
            auto& g = const_cast<Ground&>(*c.ground);
            g.area.assign(g.size(), 0);
            for (int q : g.landCells) if (g.home[size_t(q)] == 2) g.area[size_t(q)] = uint8_t(g.x(q) < 50 ? 1 : g.x(q) < 60 ? 2 : 3);
            if (peace) c.timeline.clear();
            add(c, 1, 44, 20, 0, "west"), add(c, 2, 46, 20, 0, "border"), add(c, 2, 70, 25, 0, "inland");
            c.begin();
            return c;
        };
        auto strip = [](const Campaign& c, int area, int owner) { int n = 0; for (int q : c.ground->landCells) n += c.ground->area[size_t(q)] == area && (c.owner[size_t(q)] != owner || c.law[size_t(q)] != owner); return n; };
        Campaign a = world(true);
        a.settle({{1, 2}, 2, 1, 6, Terms::Keeps});
        for (int i = 0; i < 24 * 4; ++i) a.step();
        check(!strip(a, 1, 1) && !strip(a, 2, 2), "a border strip changes hands in peace, the first zone first", strip(a, 1, 1));
        Campaign b = world(true);
        const bool read = b.load(a.save());
        check(read && b.hash() == a.hash() && b.law == a.law, "saved in the middle of it", read);
        for (int i = 0; i < 24 * 12; ++i) a.step(), b.step();
        check(!strip(a, 2, 1) && !strip(a, 3, 2) && !a.war(1) && !a.war(2), "then the second, and nobody is at war", strip(a, 2, 1));
        check(a.law[size_t(a.units[1].cell)] == 2 && a.units[1].men == a.units[1].start, "the garrison has marched home, all of it", a.units[1].men);
        check(b.hash() == a.hash(), "as it does after loading", 1);

        Campaign j = world(true);
        const int all = j.nations[1].start + j.nations[2].start;
        j.settle({{1, 2, 3}, 2, 1, 0, Terms::Joins});
        for (int i = 0; i < 30; ++i) j.step();
        check(!strip(j, 3, 1) && j.nations[2].fallen && j.units[2].nation == 1 && j.units[2].men > 0, "a country joins another with its army", j.units[2].men);
        check(j.nations[1].start == all && j.country(j.ground->cities[3]) == 1, "its men and its towns count with the other's", j.nations[1].start);

        Campaign m = world(true);
        const int north = 46 * 90 + 40;
        check(m.consider(0, Mission::Withdraw, north).answer == Answer::Neutral, "nobody marches over a neutral border", 1);
        m.allow(3, 1, true);
        m.order(0, Mission::Withdraw, north);
        for (int i = 0; i < 24 * 15 && m.units[0].cell != north; ++i) m.step();
        check(m.units[0].cell == north && m.owner[size_t(north)] == 3 && !m.war(3), "unless the country lets him, and it stays its own", m.ground->y(m.units[0].cell));
        m.allow(3, 1, false), m.declare(3, 1);
        for (int i = 0; i < 6; ++i) m.step();
        check(m.enemies(3, 1) && m.units[0].cell == north && m.owner[size_t(north)] == 1, "if it resists after all, it is war where everybody stands", 1);

        Campaign w = world(false);
        for (int i = 0; i < 24 * 6; ++i) w.step();
        const bool fought = w.enemies(1, 2);
        w.settle({{1}, 2, 1, 0, Terms::Keeps});
        for (int i = 0; i < 24 * 20; ++i) w.step();
        check(fought && !w.war(1) && !w.war(2) && !strip(w, 1, 1) && !strip(w, 2, 2) && !strip(w, 3, 2), "a small war ends with the strip, and what else was taken goes back", strip(w, 2, 2));
        int astray = 0;
        for (auto& u : w.units) astray += !u.gone_() && w.law[size_t(u.cell)] != u.nation;
        check(!astray, "and with everybody at home: divisions that are not", astray);
    }
    {   // Mobilisation: from an order, by waves; and home again.
        Campaign a = land();
        a.timeline.clear();
        for (int i = 0; i < 6; ++i) { const int u = add(a, 2, 60 + i, 20, 0); a.units[size_t(u)].experience = int16_t(i < 2 ? 600 : 400), a.units[size_t(u)].men = 6000; }
        a.waves = {{2, 4, 8, 2, "standing"}, {2, 20, 30, 4, "reserve"}};
        Campaign old = a;                                       // an army that stood ready before the war began stays under arms
        for (auto& u : old.units) u.ready = -100, u.men = u.start;
        old.assignWaves(2, true), old.begin();
        for (int i = 0; i < 24 * 30; ++i) old.step();
        check(std::all_of(old.units.begin(), old.units.end(), [](const Unit& u) { return u.state == State::Ready; }), "who is mobilised when it begins stays so", 1);
        a.assignWaves(2, false), a.begin();
        auto ready = [&] { int n = 0; for (auto& u : a.units) n += u.state == State::Ready && u.men == u.start; return n; };
        for (int i = 0; i < 24 * 40; ++i) a.step();
        check(!ready() && a.called(2) == -1, "nobody mobilises because a day has come", ready());
        a.callUp(2, 0);
        for (int i = 0; i < 24 * 5; ++i) a.step();
        check(ready() == 2 && a.called(2) == 0, "the first wave stands days after the order: divisions", ready());
        a.callUp(2, 1);
        for (int i = 0; i < 24 * 12; ++i) a.step();
        const int some = ready();
        for (int i = 0; i < 24 * 5; ++i) a.step();
        check(some > 2 && some < 6 && ready() == 6, "the second follows, one after another", some);
        a.order(3, Mission::Hold, 20 * 90 + 50);
        for (int i = 0; i < 24 * 8; ++i) a.step();
        const bool away = a.units[3].cell == 20 * 90 + 50;
        a.standDown(2);
        for (int i = 0; i < 24 * 30; ++i) a.step();
        check(away && !ready() && a.units[3].cell == a.units[3].camp && a.units[3].men == 6000 && a.called(2) == -1, "and all go home to their barracks and their men to their farms", a.units[3].men);
    }
    {   // A sector handed to the company battle and back.
        Campaign a = war();
        for (int i = 0; i < 30; ++i) a.step();
        int cell = a.units[0].cell;
        Sector s = a.open(cell, 6);
        check(!s.forces.empty(), "a sector lists its divisions", double(s.forces.size()));
        int32_t men = a.units[size_t(s.forces[0].unit)].men;
        for (int i = 0; i < 12; ++i) a.step();
        check(a.units[size_t(s.forces[0].unit)].men == men && a.units[size_t(s.forces[0].unit)].state == State::Away, "they wait while it is fought", men);
        Outcome o;
        o.hours = 12;
        for (auto& f : s.forces) o.lines.push_back({f.unit, f.men - 400, f.tanks, 0, f.guns, 500, 600, 300, f.cell});
        a.close(o);
        check(a.units[size_t(s.forces[0].unit)].men == men - 400 && a.units[size_t(s.forces[0].unit)].cohesion == 500, "and come back as the battle left them", men - 400);
        for (int i = 0; i < 48; ++i) a.step();
        check(true, "the war goes on: hour", a.hour);
    }
    // ---- With a war economy behind the West: src/campaign/economy.cpp --------------------------------------------
    nation::Files files;
    std::string why;
    if (!nation::load(nation::findData(argv[0]), files, why)) check(false, ("the war economy's files: " + why).c_str(), 0);
    else {
        auto backed = [&](std::shared_ptr<const nation::Files> f, bool strong = false) {
            Campaign c = war(f->data->begins);                  // the economy begins on the same morning
            for (int y = 14; strong && y < 38; y += 3) c.units[size_t(add(c, 2, 48, y, 350))].hq = 1;
            c.types[0].trucks = 1400, c.types[1].trucks = 600;
            c.home.files = std::move(f), c.home.nation = 1;
            const auto& d = *c.home.files->data;
            c.home.kinds = {{int16_t(d.type("panzer"))}, {int16_t(d.type("infantry"))}, {}, {}};
            c.home.regions.resize(d.regions.size());
            c.home.regions[size_t(d.region("kattowitz"))] = {25 * 90 + 52};              // Eastfield stands for the pits of Upper Silesia
            c.home.regions[size_t(d.region("ruhr"))] = {25 * 90 + 10};
            c.begin();
            return c;
        };
        auto shared = std::make_shared<const nation::Files>(files);
        auto run = [](Campaign& c, int days) { while (c.since() < days * 24) c.step(); };
        Campaign a = backed(shared);
        run(a, 35);
        const auto& m = a.home.economy.months();
        check(m.size() == 1 && m[0].dead + m[0].hurt > 2000, "what the front loses is in the economy's books: men", m.empty() ? 0 : double(m[0].dead + m[0].hurt));
        check(m.size() == 1 && m[0].replaced > 1000, "and is made good from the depots: men", m.empty() ? 0 : double(m[0].replaced));
        int64_t fired = 0;
        for (int64_t v : m[0].fired) fired += v;
        check(fired > 1000000, "shells sent, tonnes", double(fired) / 1000);
        const int pits = files.data->region("kattowitz");
        check((a.home.economy.held(pits) == 1000) == (a.owner[25 * 90 + 52] == 1), "a region belongs to who holds its towns", a.home.economy.held(pits));
        auto ours = [](const Campaign& c) { int n = 0; for (int q : c.ground->landCells) n += c.owner[size_t(q)] == 1; return n; };
        {   // Nothing in store: the columns are not refilled, and the offensive dies.
            auto bare = std::make_shared<nation::Files>(files);
            bare->data = std::make_shared<nation::Data>(*files.data);
            for (auto& v : bare->data->shells) v = 0;
            for (int k : {nation::Petrol, nation::Diesel}) bare->data->stock[k] = 0;
            for (auto& v : bare->data->floor) v /= 1000;
            // Against an enemy who stands. Forty wars: chance moves the sum of six by 6 per cent up or down, and that of forty by 2; it was 79 then, with the limit at 80.
            int full = 0, empty = 0, full2 = 0, empty2 = 0;
            for (uint64_t seed = 1; seed <= 40; ++seed) {
                Campaign a = backed(shared, true), b = backed(bare, true);
                a.seed = b.seed = seed;
                for (auto& q : b.home.depot) q = {};
                run(a, 14), run(b, 14);
                for (auto& u : a.units) if (u.nation == 1 && !u.gone_()) full += std::min(u.ammo, u.fuel);
                for (auto& u : b.units) if (u.nation == 1 && !u.gone_()) empty += std::min(u.ammo, u.fuel);
                full2 += a.nations[2].dead, empty2 += b.nations[2].dead;
                if (std::getenv("WW2_FIGHTS")) printf("      seed %d: %d and %d dead, %d and %d squares\n", int(seed), a.nations[2].dead, b.nations[2].dead, ours(a), ours(b));
            }
            check(empty * 2 < full, "an economy without shells and fuel leaves the columns empty: per cent of the other's", 100.0 * empty / std::max(1, full));
            check(empty2 * 5 < full2 * 4, "and the army hits less, though it began with full columns: per cent of the enemy's killed and wounded", 100.0 * empty2 / std::max(1, full2));
        }
        {   // Saved and loaded with its economy; the same on another thread.
            Campaign b = backed(shared), c = backed(shared);
            b.seed = 9;
            check(b.load(a.save()) && b.hash() == a.hash(), "a war is saved with its economy: kilobytes", double(a.save().size()) / 1024);
            Campaign x = a;
            for (int i = 0; i < 60; ++i) b.step(), x.step();
            check(b.hash() == x.hash(), "and goes on the same", 1);
            std::thread t2([&] { run(c, 35); });
            t2.join();
            check(c.hash() == a.hash(), "and is the same on another thread", 1);
            Campaign plain = war();
            check(!plain.load(a.save()), "a war without an economy does not take it", 1);
        }
        {   // Peace on the map: a division disbanded and one sent on leave lose nothing, and nobody is sent to replace those at home.
            Campaign b = backed(shared);
            b.timeline.clear();
            b.units[0].id = "goes", b.units[1].id = "leave";
            Change go, leave;
            go.hour = b.midnight() + 24 * 10, go.what = Change::Disband, go.id = "goes";
            leave.hour = b.midnight() + 24 * 10, leave.what = Change::Furlough, leave.id = "leave", leave.ready = b.midnight() + 24 * 80;
            b.changes = {go, leave};
            run(b, 9);
            const int64_t field = b.home.economy.field();
            run(b, 13);
            check(b.units[0].state == State::Disbanded && b.units[1].home && b.home.onLeave > 9000, "one division is disbanded, one on leave: men at home", double(b.home.onLeave));
            check(b.home.economy.field() < field - 2 * 9000, "neither is with the field army: men fewer", double(field - b.home.economy.field()));
            run(b, 62);
            int64_t guns = 0, sent = 0;
            for (auto& q : b.home.economy.months()) { sent += q.replaced; for (size_t i = 0; i < files.data->designs.size(); ++i) if (files.data->designs[i].kind == nation::FieldGun || files.data->designs[i].kind == nation::HeavyHowitzer) guns += q.lost[i]; }
            check(guns == 0 && sent == 0, "no gun is written off and no replacement sent: pieces, men", double(guns + sent));
            run(b, 90);
            check(!b.units[1].home && b.units[1].men == b.units[1].start && b.home.onLeave == 0, "and the men on leave come back: men away", double(b.home.onLeave));
        }
        {   // A worn division is made up again behind the front, by the establishment of the day; what is new in it has seen nothing.
            Campaign b = backed(shared);
            b.timeline.clear(), b.changes.clear(), b.home.following = 0;
            run(b, 2);
            int one = -1;
            for (size_t i = 0; i < b.units.size() && one < 0; ++i) if (b.units[i].nation == 1 && b.units[i].formation >= 0 && b.considerRest(int(i))) one = int(i);
            check(one >= 0, "a division stands where it can rest", one);
            if (one >= 0) {
                auto& u = b.units[size_t(one)];
                const int formation = u.formation, full = u.start;
                u.men /= 2, u.guns /= 2, u.experience = 700;
                b.home.countedGuns -= u.guns;                   // lost some time ago, and booked
                const Reply r = b.rest(one);
                check(r && b.resting(one) && !b.considerRest(one), "it goes to rest: days", r.march / 24.0);
                check(b.home.economy.formations()[size_t(formation)].stage == nation::Formation::Refit, "and the economy has it", 1);
                int days = 2;
                while (b.resting(one) && days < 140) run(b, ++days);
                const auto& v = b.units[size_t(one)];
                check(v.state != State::Mobilising && v.men > full * 9 / 10 && days > 20 && days < 90, "it is back, filled up: days", days - 2);
                check(v.experience < 640 && v.experience > 400, "and knows less than it did: experience", v.experience);
            }
        }
        {   // Divisions raised arrive; one given up leaves, and is not counted as lost.
            Campaign b = backed(shared);
            b.home.following = 0;
            const int kind = files.data->type("infantry");
            b.home.economy.policy.raise[kind] = 2;
            const size_t before = b.units.size();
            run(b, 100);
            check(b.units.size() == before, "divisions are not there a hundred days after the order", double(b.units.size() - before));
            run(b, 200);
            check(b.units.size() == before + 2 && b.units.back().men > 10000, "but in time: men of the last", b.units.back().men);
            b.home.economy.policy.disband[kind] = 1;
            const int64_t lost = b.nations[1].dead + b.nations[1].prisoners;
            run(b, 280);
            int gone = 0;
            for (auto& u : b.units) gone += u.state == State::Disbanded;
            check(gone >= 1 && b.nations[1].dead + b.nations[1].prisoners >= lost, "a division given up leaves the map", gone);
        }
        {   // His own programmes: a division with a number and a town of its own takes nobody's place, and one that stands far from the front becomes another kind, under another name.
            Campaign b = backed(shared), c = backed(shared);
            b.timeline.clear(), b.changes.clear(), c.timeline.clear(), c.changes.clear();
            run(b, 3), run(c, 3);
            nation::Work w;
            w.kind = nation::Work::Raise, w.what = files.data->type("infantry");
            const int id = b.build(1, w);
            check(id > 0 && b.home.economy.running() == 1, "he raises a division: programmes", b.home.economy.running());
            const nation::Work mine = b.home.economy.works().back();
            const std::string name = nation::unitName(*files.data, mine.what, mine.number);
            check(std::none_of(b.units.begin(), b.units.end(), [&](auto& u) { return u.nation == 1 && u.name == name; }) && std::none_of(b.later.begin(), b.later.end(), [&](auto& u) { return u.nation == 1 && u.name == name; }), "with a number nobody has or will have", mine.number);
            const auto turns = b.turnable(1);
            const nation::Outlook o = nation::foresee(files, b.home.economy, true, 300, b.home.asked);
            check(o.day(id) > 0, "and a day: days from now", o.day(id) - o.from);
            const size_t had = b.units.size();
            const bool turned = !turns.empty() && b.build(1, turns[0]) > 0;
            run(b, 200), run(c, 200);
            const Unit* own = nullptr;
            int plan = 0;
            for (auto& u : b.units) if (u.name == name && u.nation == 1) own = &u;
            for (auto& u : b.units) plan += u.nation == 1 && !u.gone_();
            for (auto& u : c.units) plan -= u.nation == 1 && !u.gone_();
            check(own && own->men > 10000 && own->hq < 0 && b.units.size() > had, "it stands on the map, and no staff has it: men", own ? own->men : 0);
            check(plan == 1, "one division more than without his word", plan);
            if (turned) {
                const nation::Work& t = b.home.economy.works()[1];
                bool there = false;
                for (auto& u : b.units) there |= u.nation == 1 && u.formation == t.formation && u.name == nation::unitName(*files.data, t.what, t.number) && u.state == State::Ready;
                check(there == (t.done >= 0) && t.done > 0, "a division has become another kind, and is called so: days", t.done - t.begun);
            } else check(false, "a division stands where it can be turned into another kind", double(turns.size()));
            // The one he raised, turned when it is there: it is the new kind on the map as well, with no more men and guns than that has. And turned once more.
            const int formation = mine.formation;
            for (const char* kind : {"motor", "panzer"}) {
                nation::Work again;
                again.kind = nation::Work::Turn, again.what = files.data->type(kind), again.formation = formation;
                const int turn = b.build(1, again);
                check(turn > 0, "a division he raised is turned: programme", turn);
                const nation::Work asked = *b.home.economy.workOf(formation);
                const int from = b.since() / 24;
                for (int day = from; day < from + 160 && b.home.economy.workOf(formation)->done < 0; day += 5) run(b, day);
                run(b, b.since() / 24 + 2);
                const Unit* now = nullptr;
                for (auto& u : b.units) if (u.nation == 1 && u.formation == formation) now = &u;
                const std::string called = nation::unitName(*files.data, asked.what, asked.number);
                check(now && now->name == called && now->state == State::Ready, ("it is called " + called + " on the map: men").c_str(), now ? now->men : 0);
                check(now && now->men <= now->start && now->men > now->start * 7 / 10 && now->guns <= b.types[size_t(now->type)].guns, "with the men and guns of its new kind: guns", now ? now->guns : 0);
                if (again.what == files.data->type("panzer")) check(now && now->tanks > 50, "and with tanks", now ? now->tanks : 0);
            }
            Campaign d = b;
            check(d.build(1, w) > 0 && d.home.economy.works().back().number != mine.number, "the next one has another number", d.home.economy.works().back().number);
        }
        nation::Files early;
        if (!nation::load(nation::findData(argv[0]), early, why, "1936-01-01")) check(false, ("the economy of 1936: " + why).c_str(), 0);
        else {   // A war that comes to a Germany at peace: the reserve is called up on the day it comes, by the war and not by the calendar.
            auto files36 = std::make_shared<const nation::Files>(early);
            auto from = [&](int day) {
                Campaign c = land(0);
                add(c, 1, 30, 25, 0), add(c, 1, 30, 20, 0), add(c, 2, 60, 25, 0);
                c.timeline[0].hour = day * 24;
                c.home.files = files36, c.home.nation = 1, c.home.planHours = c.nations[1].planHours;
                const auto& d = *files36->data;
                c.home.kinds = {{int16_t(d.type("panzer"))}, {int16_t(d.type("infantry"))}, {}, {}}, c.home.regions.resize(d.regions.size());
                c.begin();
                return c;
            };
            Campaign a = from(60), b = from(5000);
            run(a, 59), run(b, 59);
            check(a.home.economy.peace() && b.home.economy.peace(), "peace in January 1936, and the books are kept", a.home.economy.today());
            check(a.nations[1].planHours > 6 && a.nations[1].planHours <= 9, "half the officers it needs: hours from an order to the troops, not 6", a.nations[1].planHours);
            const int64_t before = a.home.economy.trained(), listed = a.home.economy.reserve();
            const Campaign saved = a;
            run(a, 63), run(b, 63);
            check(!a.home.economy.peace() && b.home.economy.peace(), "the reserve is called up when the war comes, not before", 1);
            check(listed > 0 && a.home.economy.trained() - before > listed / 2, "and its men are with the depots: per cent of the lists", 100.0 * double(a.home.economy.trained() - before) / double(std::max<int64_t>(1, listed)));
            Campaign c = from(60);
            check(c.load(saved.save()) && c.hash() == saved.hash(), "peace is saved with the war", 1);
            run(c, 63);
            check(c.hash() == a.hash(), "and goes the same way", 1);
            run(b, 1200);
            check(b.home.economy.peace(), "nobody goes to war because it is April 1939", b.home.economy.today());
        }
    }
    // No start has a division twice: neither in its files of units nor among those the economy raises by its plan.
    const Files from = findFiles(argv[0]);
    for (auto& s : readStarts(from)) {
        std::map<std::string, int> seen;
        for (auto [part, usual] : {std::pair{"units", "units.tsv"}, {"later", "units_later.tsv"}}) {
            std::istringstream names(s.file(part, usual));       // several files, one after the other: units.tsv+../world/units_1939-09-01.tsv
          for (std::string name; std::getline(names, name, '+');) {
            std::ifstream in(from.oob + "/" + name);
            std::vector<std::string> head;
            std::map<std::string, int> here;                    // one that stands in two files is taken once by whoever reads them (load.cpp, known): in one file twice is a mistake
            for (std::string l; !name.empty() && std::getline(in, l);) {
                if (l.empty() || l[0] == '#') continue;
                std::vector<std::string> v;
                std::istringstream row(l + "\t");
                for (std::string x; std::getline(row, x, '\t');) v.push_back(x);
                if (head.empty()) { head = v; continue; }
                ++here[v[size_t(std::find(head.begin(), head.end(), "id") - head.begin())]];
            }
            for (auto& [id, n] : here) seen[id] = std::max(seen[id], n);
          }
        }
        nation::Files books;
        if (!nation::load(nation::findData(argv[0]), books, why, s.id)) check(false, ("the economy of " + s.id + ": " + why).c_str(), 0);
        for (auto& p : books.data->plan) if (!p.there && !p.turns) ++seen[p.id];
        int twice = 0;
        for (auto& [id, n] : seen) if (n > 1) ++twice, printf("      twice: %s\n", id.c_str());
        check(seen.size() > (s.title == "-" ? 50u : 300u) && !twice, ("no division is twice in the start of " + s.id + ": of").c_str(), double(seen.size()));
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
