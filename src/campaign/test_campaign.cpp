// Checks the campaign's rules on a small invented land, without the map: a day at Mokra, a siege, trains, saving and
// loading, the hand-over of a sector, and that the same seed gives the same war.
#include "campaign.hpp"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <thread>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const char* what, double got) { printf("%s  %-66s %.0f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }

// 90 by 50 squares: country 1 in the west, 2 in the east, neutral 3 along the north. A railway runs through the middle.
Campaign land() {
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
    Turn t;
    t.nation = 1, t.against = 2, t.what = Turn::Enter, t.text = "Invades East";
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

int main() {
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
            c.order(p, Mission::Attack, 20 * 90 + 45), c.units[size_t(p)].wait = 0;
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
            for (int i : {a, b, e}) c.order(i, Mission::Attack, 20 * 90 + 45), c.units[size_t(i)].wait = 0;
            c.units[size_t(d)].mission = Mission::Hold;
            while (c.hour < 400 && c.units[size_t(d)].cell == 20 * 90 + 45 && !c.units[size_t(d)].gone_()) c.step();
            days.push_back(c.hour);
        }
        check(median(days) >= 10 && median(days) <= 72, "three divisions against one, dug in: hours until it gives way", median(days));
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
        check(c.entrain(d, 25 * 90 + 40), "a train can be ordered", 1);
        while (c.hour < 400 && !(c.units[size_t(d)].train == Rail::None && c.units[size_t(d)].cell == 25 * 90 + 40)) c.step();
        check(c.hour > 24 && c.hour < 110, "an infantry division goes 300 km by rail in (hours)", c.hour);
    }
    auto war = [] {                                             // a small war run by its own staffs
        Campaign c = land();
        for (int s = 0; s < 2; ++s) {
            Hq h;
            h.name = s ? "Army East" : "Army West", h.nation = uint8_t(s + 1), h.level = 2, h.stance = s ? Stance::Hold : Stance::Attack, h.cell = 25 * 90 + (s ? 50 : 40);
            c.hqs.push_back(h);
        }
        c.hqs[0].legs = {{"Eastfield", 25 * 90 + 52, -1}, {"Eastburg", 25 * 90 + 78, -1}};
        c.hqs[1].legs = {{"Easton", 20 * 90 + 65, 30 * 90 + 65}};
        for (int y = 14; y < 38; y += 3) c.units[size_t(add(c, y % 2 ? 1 : 0, 43, y, 0))].hq = 0;
        for (int y = 15; y < 38; y += 5) c.units[size_t(add(c, 2, 47, y, 350))].hq = 1;
        Wing w;
        w.name = "bombers", w.nation = 1, w.role = Role::Dive, w.planes = w.start = 90, w.cell = 25 * 90 + 25;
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
    printf("%d failures\n", failures);
    return failures != 0;
}
