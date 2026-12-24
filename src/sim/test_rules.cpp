// The rules of battle one by one, on small invented fields, and the promises about chance, order and copies.
#include "sim.hpp"
#include "decided.hpp"
#include <fstream>
#include <iterator>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
using namespace sim;

static int failed = 0, passed = 0;
static void check(bool ok, const char* what) { ok ? ++passed : ++failed; if (!ok) printf("OFF  %s\n", what); }

// Flat open ground, noon, one battalion a side: 0 German, 1 Polish.
static Battle field(int cells = 256) {
    Battle b;
    Ground& g = b.ground;
    g.w = g.h = cells;
    g.height.assign(size_t(cells) * size_t(cells), 0), g.cover.assign(g.height.size(), Open), g.edge.assign(g.height.size(), None);
    b.tick = 12 * 60;
    for (Side s : {Side::Germany, Side::Poland}) {
        Battalion n;
        n.name = s == Side::Germany ? "German" : "Polish", n.side = s;
        n.rallyX = s == Side::Germany ? 500 : cells * 32 - 500, n.rallyY = cells * 16;
        b.battalions.push_back(n);
    }
    return b;
}
static void paint(Battle& b, int x0, int x1, Cover c) { for (int y = 0; y < b.ground.h; ++y) for (int x = x0 / 32; x < x1 / 32; ++x) b.ground.cover[b.ground.at(x, y)] = c; }
static void bank(Battle& b, int x, int gapY) {
    for (int y = 0; y < b.ground.h; ++y) b.ground.edge[b.ground.at(x / 32, y)] = gapY >= 0 && std::abs(y * 32 - gapY) < 80 ? Crossing : Bank;
}
static void river(Battle& b, int x, int bridgeY) {              // two cells wide, over which only the bridge leads
    for (int y = 0; y < b.ground.h; ++y) for (int k = 0; k < 2; ++k) {
        const size_t c = b.ground.at(x / 32 + k, y);
        b.ground.cover[c] = Water, b.ground.edge[c] = std::abs(y * 32 - bridgeY) < 80 ? Crossing : None;
    }
}
static int tanksLost(const Battle& b, int c) { int n = 0; for (int k = 0; k < kKinds; ++k) n += b.companies[size_t(c)].broken[k] + b.companies[size_t(c)].wrecked[k]; return n; }

static void ground() {
    Battle b = field();
    check(b.ground.sight(1000, 4000, 3000, 4000) == 1, "open ground is seen across");
    paint(b, 1800, 2200, Wood);
    check(b.ground.sight(1000, 4000, 3000, 4000) == 0, "a wood blocks the view");
    check(b.ground.sight(1780, 4000, 1000, 4000) == 1, "the edge of the wood one stands in does not");
    b = field();
    for (int y = 0; y < b.ground.h; ++y) for (int x = 60; x < 66; ++x) b.ground.height[b.ground.at(x, y)] = 150;
    check(b.ground.sight(1000, 4000, 3000, 4000) == 0, "a ridge of 15 m blocks the view");
    check(b.ground.sight(2000, 4000, 3000, 4000) == 1, "from the ridge one sees");

    b = field();
    bank(b, 4000, 6000), b.ground.prepare();
    std::vector<int32_t> way;
    check(b.ground.path(3000, 2000, 5000, 2000, Mover::Light, way), "vehicles find a way");
    int32_t far = 0;
    bool overBank = false;
    for (size_t k = 0; k < way.size(); k += 2) {
        far = std::max(far, way[k + 1]);
        if (std::abs(way[k] - 4000) < 40) overBank |= std::abs(way[k + 1] - 6000) > 200;
    }
    check(far > 5800 && !overBank, "and it leads through the crossing");
    check(b.ground.path(3000, 2000, 5000, 2000, Mover::Men, way) && way.size() / 2 < 45, "men climb straight over the bank");
    bank(b, 4000, -1), b.ground.prepare();
    check(!b.ground.path(3000, 2000, 5000, 2000, Mover::Light, way) && !way.empty() && way[0] < 4000, "without a crossing vehicles stop short of the bank");

    // A river with a wooden bridge at 3 km and a strong one at 6.
    b = field();
    paint(b, 4000, 4200, Water);
    for (int y = 0; y < b.ground.h; ++y) for (int x = 4000 / 32; x < 4200 / 32; ++x) if (std::abs(y * 32 - 3000) < 40 || std::abs(y * 32 - 6000) < 40) b.ground.edge[b.ground.at(x, y)] = Crossing;
    auto over = [&](Mover who) { way.clear(); const bool all = b.ground.path(3000, 3000, 5000, 3000, who, way); int at = 0; for (size_t k = 0; k < way.size(); k += 2) if (std::abs(way[k] - 4100) < 90) at = way[k + 1]; return all ? at : -1; };
    b.ground.prepare();
    check(std::abs(over(Mover::Heavy) - 3000) < 100 && std::abs(over(Mover::Light) - 3000) < 100 && std::abs(over(Mover::Men) - 3000) < 100, "with nothing said of its load a bridge carries all");
    b.ground.loads = {{4100, 3000, Carry::Light}}, b.ground.prepare();
    check(std::abs(over(Mover::Heavy) - 6000) < 100 && std::abs(over(Mover::Light) - 3000) < 100, "heavy tanks look for a stronger bridge, light ones do not");
    b.ground.loads = {{4100, 3000, Carry::Men}, {4100, 6000, Carry::Light}}, b.ground.prepare();
    check(over(Mover::Heavy) == -1 && std::abs(over(Mover::Light) - 6000) < 100 && std::abs(over(Mover::Men) - 3000) < 100, "each goes where he is carried, or not at all");
    b.ground.loads = {{4100, 3000, Carry::None}, {4100, 6000, Carry::None}}, b.ground.prepare();
    check(over(Mover::Men) == -1 && over(Mover::Light) == -1, "over broken bridges nobody goes");
    // The same by a change on the spot; and what has been remembered of ways is forgotten.
    const size_t near = std::abs(b.ground.ways()[0].second - 3000) < 200 ? 0 : 1;
    b.ground.carry(near, Carry::All);
    check(std::abs(over(Mover::Heavy) - 3000) < 100, "mended, it carries again");
    b.ground.carry(1 - near, Carry::Light), b.ground.carry(near, Carry::None);
    check(over(Mover::Heavy) == -1 && std::abs(over(Mover::Light) - 6000) < 100, "blown, one goes round by the next that carries him");
    const uint32_t views = b.ground.stamp();
    b.ground.carry(near, Carry::Men);
    check(b.ground.stamp() == views && std::abs(over(Mover::Men) - 3000) < 100, "and what one sees has not changed by it");
}

// A river across the field with two bridges; a company of ours on its way over the near one, one of his beyond.
static void bridges() {
    Battle b = field();
    paint(b, 4000, 4200, Water);
    for (int y = 0; y < b.ground.h; ++y) for (int x = 4000 / 32; x < 4200 / 32; ++x) if (std::abs(y * 32 - 3000) < 40 || std::abs(y * 32 - 6000) < 40) b.ground.edge[b.ground.at(x, y)] = Crossing;
    const int us = b.add("motorised rifle company", "ours", 0, 3000, 3000, 550, 0), rear = b.add("motorised rifle company", "behind", 0, 1000, 3000, 550, 0), him = b.add("uhlan squadron", "his", 1, 7500, 3000, 550, 0);
    b.add(std::vector<Bridge>{{.id = 9, .x = 4100, .y = 6000, .length = 200}, {.id = 7, .x = 4100, .y = 3000, .length = 200}}), b.span();
    check(b.bridges.size() == 2 && b.bridges[0].id == 7, "bridges stand in order");
    auto over = [&](const Battle& q, int i) { for (size_t k = 0; k + 1 < q.companies[size_t(i)].path.size(); k += 2) if (std::abs(q.companies[size_t(i)].path[k] - 4100) < 90) return int(q.companies[size_t(i)].path[k + 1]); return -1; };
    b.order(rear, Order::Move, 5500, 3000, 0);
    check(std::abs(over(b, rear) - 3000) < 100, "the way leads over the near one");
    b.companies[size_t(us)].x = 40000, b.companies[size_t(us)].y = 30000;
    check(b.prepare(0, Side::Germany) && !b.blow(0, Side::Germany) && b.bridges[0].state == Bridge::Prepared, "not while our own are on it");
    b.companies[size_t(us)].x = 30000;
    const uint64_t before = b.hash();
    check(b.blow(0, Side::Germany) && b.blown.size() == 1 && b.hash() != before, "once they are over it goes");
    check(std::abs(over(b, rear) - 6000) < 100, "and who was to go over it takes the other way");
    check(b.bridgesAs(Side::Germany)[0].state == Bridge::Blown && b.bridgesAs(Side::Poland)[0].state == Bridge::Whole, "the enemy does not know it yet");
    b.companies[size_t(him)].x = 55000, b.step();
    check(b.bridgesAs(Side::Poland)[0].state == Bridge::Blown && b.blown.empty(), "until somebody has come near enough to see it");
    // Saved, and opened on a ground on which it stands.
    Battle c;
    c.ground = b.ground;
    for (size_t k = 0; k < c.ground.ways().size(); ++k) c.ground.carry(k, Carry::All);
    check(c.load(b.save()) && c.hash() == b.hash(), "a saved battle has its bridges again");
    for (int k = 0; k < 30; ++k) b.step(), c.step();
    check(c.hash() == b.hash() && over(c, rear) == over(b, rear), "and goes on the same");
    // Two side by side are one crossing: it is shut when both are gone.
    Battle d = field();
    paint(d, 4000, 4200, Water);
    for (int y = 0; y < d.ground.h; ++y) for (int x = 4000 / 32; x < 4200 / 32; ++x) if (std::abs(y * 32 - 3000) < 70) d.ground.edge[d.ground.at(x, y)] = Crossing;
    const int one = d.add("motorised rifle company", "ours", 0, 2000, 3000, 550, 0);
    d.add(std::vector<Bridge>{{.id = 1, .x = 4100, .y = 2980}, {.id = 2, .x = 4100, .y = 3020}}), d.span();
    std::vector<int32_t> way;
    check(d.blow(0, Side::Germany) && d.ground.path(3000, 3000, 5000, 3000, Mover::Men, way), "one of two side by side still carries");
    check(d.blow(1, Side::Germany) && !d.ground.path(3000, 3000, 5000, 3000, Mover::Men, way), "with both gone nobody comes over");
    (void)one;
}

static void shooting() {
    // Four Bofors guns, dug in, against twenty tanks at 500 m, front on. Then the same with anti-tank rifles at 280 m on a train's plate.
    int lost = 0, far = 0, dug = 0, open = 0;
    for (uint64_t s = 1; s <= 20; ++s) {
        for (int d : {500, 1150}) {
            Battle b = field();
            b.seed = s;
            int t = b.add("light tank company", "tanks", 0, 3000, 4000, 500, 0), g = b.add("cavalry anti-tank platoon", "guns", 1, 3000 + d, 4000, 600, 0);
            b.companies[size_t(t)].seen = 700, b.companies[size_t(t)].arms[0] = 0, b.companies[size_t(t)].ammo[0] = b.companies[size_t(t)].ammo[1] = 0, b.companies[size_t(t)].reserve = 0;
            for (int k = 0; k < 5; ++k) b.step();
            (d == 500 ? lost : far) += tanksLost(b, t);
            check(b.companies[size_t(g)].ammo[1] < 600, "guns that fire use shells");
        }
        for (int depth : {0, 850}) {
            Battle b = field();
            b.seed = s;
            int m = b.add("German machine-gun company", "guns", 0, 3000, 4000, 500, 0), r = b.add("uhlan squadron", "men", 1, 3700, 4000, 600, depth);
            b.companies[size_t(r)].seen = 900, b.companies[size_t(r)].arms[0] = b.companies[size_t(r)].arms[1] = 0;
            for (int k = 0; k < 6; ++k) b.companies[size_t(r)].seen = 900, b.changed(), b.step();
            (depth ? dug : open) += b.companies[size_t(r)].start - b.companies[size_t(r)].men;
            check(b.companies[size_t(m)].fired, "machine guns fire at men they see");
        }
    }
    check(lost >= 30 && lost <= 160, "four guns stop two to eight of twenty tanks in five minutes at 500 m");
    check(far * 2 < lost, "and far fewer at 1,150 m");
    check(dug * 2 < open, "men who have dug in lose less than half as many");
    printf("     tanks lost to four guns in five minutes: %.1f at 500 m, %.1f at 1,150 m; men lost to eight machine guns in six: %.1f open, %.1f dug in\n", lost / 20.0, far / 20.0, open / 20.0, dug / 20.0);

    // The plate decides: a 75 mm tank gun goes through a Panzer I and hardly ever through 25 mm at range; machine guns never harm tanks.
    Battle b = field();
    int t = b.add("light tank company", "tanks", 0, 3000, 4000, 500, 0);
    b.add("cavalry machine-gun squadron", "guns", 1, 3400, 4000, 700, 800);
    for (int k = 0; k < 30; ++k) b.step();
    check(tanksLost(b, t) == 0, "machine guns do not stop tanks");
}

static void suffering() {
    Battle b = field();
    b.add("uhlan squadron", "men", 1, 6000, 4000, 600, 0), b.add("motorised rifle company", "keeps it in contact", 0, 200, 4000, 500, 0);
    Company& m = b.companies[0];
    m.suppression = 900;
    b.step(), b.step();                                         // the first minute has nothing behind it yet
    check(m.suppression < 700 && m.suppression > 500, "a third of the fright goes in a minute");
    for (int k = 0; k < 15; ++k) b.step();
    check(b.companies[0].suppression == 0, "and all of it in a quarter of an hour");

    b = field();
    b.add("uhlan squadron", "men", 1, 6000, 4000, 600, 0);
    for (int k = 0; k < 181; ++k) b.step();                     // alone, it is looked after once an hour
    check(b.companies[0].dug > 350 && b.companies[0].dug < 650, "three hours dig a rifle pit, not a trench");
    b.order(0, Order::Move, 5000, 4000, 0);
    for (int k = 0; k < 4; ++k) b.step();
    b.companies[0].seen = 0;
    for (int k = 0; k < 30; ++k) b.step();
    check(b.companies[0].x < 51000 && b.companies[0].dug < 200, "who moves leaves his hole behind");

    // Down the steps: stalled in attack, withdrawing, routed; and up again with rest.
    auto at = [](int cohesion, Order o) {
        Battle b = field();
        int i = b.add("motorised rifle company", "men", 0, 4000, 4000, 500, 0);
        b.add("uhlan squadron", "far away", 1, 7900, 7900, 500, 0);
        b.companies[size_t(i)].cohesion = int16_t(cohesion), b.companies[size_t(i)].order = o;
        b.step(), b.step();
        return b.companies[size_t(i)].state;
    };
    check(at(700, Order::Assault) == State::Ready && at(560, Order::Assault) == State::Stalled && at(560, Order::Hold) == State::Ready, "an attack stalls below 600");
    check(at(350, Order::Hold) == State::Withdrawing && at(150, Order::Hold) == State::Routed, "withdraws below 400, runs below 190");
    b = field();
    b.add("motorised rifle company", "men", 0, 4000, 4000, 500, 0);
    b.companies[0].cohesion = 150;
    for (int k = 0; k < 240; ++k) b.step();
    check(b.companies[0].state == State::Ready && b.companies[0].cohesion > 800, "four quiet hours put a routed company back together");

    // Ammunition runs out, comes up when it is quiet, and is not without end.
    b = field();
    b.add("light tank company", "tanks", 0, 4000, 4000, 500, 0), b.add("uhlan squadron", "far away", 1, 7900, 7900, 500, 0);
    b.companies[0].ammo[0] = 0;
    for (int k = 0; k < 61; ++k) b.step();
    check(b.companies[0].ammo[0] == 300 && b.companies[0].reserve <= 1010, "an hour fills the tanks up from the column");
    b.companies[0].ammo[0] = 0, b.companies[0].reserve = 0, b.changed();
    for (int k = 0; k < 61; ++k) b.step();
    check(b.companies[0].ammo[0] == 0, "an empty column fills nobody");
}

static void orders() {
    Battle b = field();
    b.add("motorised rifle company", "men", 0, 2000, 4000, 500, 0);
    b.order(0, Order::Move, 5000, 4000, 7);
    for (int k = 0; k < 7; ++k) b.step();
    check(b.companies[0].x == 20000, "an order takes its time to arrive");
    b.step();
    check(b.companies[0].x > 20000, "and is then obeyed");
    // Who breaks gets away, even if the place to gather is the one he is driven from, or behind the enemy.
    for (int rally : {4000, 6500}) {
        b = field();
        b.add("Polish rifle company", "broken", 1, 4000, 4000, 500, 0);
        for (int k = 0; k < 2; ++k) b.add("German rifle company", "enemy", 0, 4400, 3800 + 400 * k, 500, 500);
        b.battalions[1].rallyX = rally, b.battalions[1].rallyY = 4000;
        for (int k = 1; k < 3; ++k) b.companies[size_t(k)].seen = 1000;
        b.companies[0].cohesion = 300;
        for (int k = 0; k < 45; ++k) b.step();
        check(b.companies[0].x < 33000 || std::abs(b.companies[0].y - 40000) > 10000, "who breaks runs from the enemy, not to him");
    }
    // Two companies that lie 1,500 m apart behind a wood know of each other after some hours, and still cannot shoot.
    int found = 0;
    for (uint32_t without : {0u, uint32_t(Battle::Patrols)}) {
        b = field();
        for (int y = 0; y < 256; ++y) for (int x = 80; x < 90; ++x) b.ground.cover[size_t(y * 256 + x)] = Wood;
        b.ground.prepare(), b.without = without;
        b.add("German rifle company", "one", 0, 2000, 4000, 500, 0), b.add("Polish rifle company", "other", 1, 3500, 4000, 500, 0);
        for (int k = 0; k < 360; ++k) b.step();
        found += b.companies[1].knownTick >= 0 ? without ? 100 : 1 : 0;
        check(b.companies[1].seen < 300 && b.companies[1].men == b.companies[1].start, "nobody shoots at what a patrol reported");
    }
    check(found == 1, "patrols find an enemy nobody can see, and only patrols do");
    // The table of weapons is read by the names of its columns, and several hands add some: here one sees if they were mixed up.
    auto gun = [](const char* n) { for (int i = 0; i < weaponCount(); ++i) if (std::string(weapons[i].name) == n) return weapons[i]; return Weapon{}; };
    check(gun("rifles").rate == 10 && gun("light machine guns").rate == 100 && gun("heavy machine guns").rate == 250 && gun("105 mm howitzers").rate == 0, "small arms have their rate of fire, and only they");
    check(gun("rifles").shell == 0 && std::abs(gun("105 mm howitzers").shell - 14.8f) < 0.01f && gun("rifles").range == 500, "and the weight of a shell is not taken for it");
    // Rounds, for whoever draws and sounds the fight: more the nearer, none from who is silent, and the beats add up to the minute.
    int fired[2] = {};
    for (int far = 0; far < 2; ++far) {
        b = field();
        b.add("German rifle company", "g", 0, 2000, 4000, 500, 0), b.add("Polish rifle company", "p", 1, far ? 2450 : 2150, 4000, 500, 0);
        b.companies[0].seen = b.companies[1].seen = 1000;
        b.step(), b.step();
        Company& g = b.companies[0];
        check(g.fired && b.rounds(0, 0) >= 0, "a company in a fight fires");
        g.suppression = 0;
        for (b.beat = 0; b.beat < b.beats; ++b.beat) fired[far] += b.rounds(0, 0);
        b.beat = 0;
        const float d = float(b.companies[1].x - g.x) / 10, want = float(g.arms[0]) * weapons[types[g.type].group[0].weapon].rate * (d < 400 ? 0.5f - 0.3f * d / 400 : 0.2f - 0.12f * (d - 400) / 800);
        check(std::abs(float(fired[far]) - want) <= 1, "the beats of a minute add up to it");
        g.fired = false;
        check(b.rounds(0, 0) == 0, "who does not fire has no rounds");
    }
    check(fired[0] > fired[1] * 3 / 2, "and at 150 m more than at 450");
    printf("     a rifle company's rifles: %d rounds a minute at 150 m, %d at 450\n", fired[0], fired[1]);
    // Who marches into an enemy goes to ground; who attacks goes in; and when the way is free the march goes on.
    for (Order o : {Order::Move, Order::Assault}) {
        b = field();
        b.add("German rifle company", "men", 0, 2000, 4000, 500, 0);
        b.add("Polish rifle company", "enemy", 1, 4000, 4000, 500, 0);        // in the open: one that has dug in and is silent is seen too late
        b.companies[1].ammo[0] = b.companies[1].ammo[1] = 0, b.companies[1].reserve = 0;
        b.order(0, o, 4000, 4000, 0);
        int nearest = 1 << 30;
        for (int k = 0; k < 90; ++k) b.step(), nearest = std::min(nearest, (b.companies[1].x - b.companies[0].x) / 10);
        if (o == Order::Assault) { check(nearest < 300, "an assault goes in"); continue; }
        printf("     a march ends %d m from an enemy\n", nearest);
        check(nearest > 400 && nearest < 550, "who only marches stops at rifle range of an enemy he sees");
        b.leave({1});
        for (int k = 0; k < 60; ++k) b.step();
        check(b.companies[0].x > 39000, "and marches on when he is gone");
    }
    b = field();
    bank(b, 4000, 4000);
    int t = b.add("light tank company", "tanks", 0, 3000, 4000, 500, 0);
    b.add("cavalry anti-tank platoon", "guns", 1, 4400, 4000, 600, 850);
    b.companies[1].ammo[1] = 0, b.companies[1].reserve = 0;     // there, but harmless
    b.order(t, Order::Move, 5000, 4000, 0);
    for (int k = 0; k < 5; ++k) b.companies[1].suppression = 0, b.step();
    check(b.companies[size_t(t)].x < 41000, "nobody drives through a covered gap");
    b.companies[1].state = State::Gone, b.changed();
    for (int k = 0; k < 20; ++k) b.step();
    check(b.companies[size_t(t)].x > 41000, "an open one lets them through");
}

static void sky() {
    Battle b = field();
    b.weather.mist = 500, b.weather.clears = 8 * 60;
    b.tick = 6 * 60;
    check(b.visibility() == 500, "mist in the morning");
    b.tick = 9 * 60;
    check(b.visibility() > 10000, "gone by nine");
    b.tick = 0;
    check(b.light() == 0, "dark at midnight");
    b.tick = 12 * 60;
    check(b.light() == 1, "light at noon");

    // Smoke between them hides tanks from guns. Batteries laying it show where.
    int seen = 0;
    for (bool smoke : {false, true}) {
        b = field();
        int t = b.add("light tank company", "tanks", 0, 3000, 4000, 500, 0);
        b.add("cavalry anti-tank platoon", "guns", 1, 3600, 4000, 600, 800);
        if (smoke) b.smokes.push_back({3300, 4000, 250, b.tick + 30, true});
        for (int k = 0; k < 10; ++k) b.step();
        (smoke ? seen -= tanksLost(b, t) * 100 : seen += tanksLost(b, t));
    }
    check(seen > 0, "smoke saves tanks");

    b = field();
    b.add("105 mm battery", "guns", 0, 1000, 4000, 500, 0), b.add("uhlan squadron", "men", 1, 7000, 4000, 600, 800);
    b.fires.push_back({Side::Germany, b.tick, b.tick + 3, 6500, 4000, true});
    b.step();
    check(b.companies[0].aimed && b.companies[0].aimSmoke && b.companies[0].aimX == 6500 && b.smokes.size() == 1 && b.companies[0].ammo[0] < 900, "a battery fires smoke as told, and shows where");
    for (int k = 0; k < 4; ++k) b.step();
    check(!b.companies[0].aimed && !b.companies[0].aimSmoke, "and stops when told");
    b = field();
    b.add("uhlan squadron", "men", 1, 5000, 4000, 600, 0), b.add("motorised rifle company", "far", 0, 1000, 4000, 500, 0);
    b.strikes.push_back({Side::Germany, b.tick + 1, 5000, 4000, 20});
    b.step();
    check(b.bombed.empty(), "no bombs before their time");
    b.step();
    check(b.bombed.size() == 1 && std::hypot(b.bombed[0].x - 5000, b.bombed[0].y - 4000) < 500, "bombs fall near where they were sent");
    b.step();
    check(b.bombed.empty(), "and only once");
}

// Guns: laid before they fire, a few minutes from a man found to the first shell, a plan that takes time, and up with the attack.
static void gunners() {
    // Minutes until a battery fires at men whom only others see: it has just halted, it has stood there for long, or the rule is off.
    int first[3] = {};
    for (int k = 0; k < 3; ++k) {
        Battle b = field(384);
        if (k == 2) b.without = Battle::Gunnery;
        for (int x = 3600; x < 4000; x += 32) paint(b, x, x + 32, Wood);
        b.add("105 mm battery", "guns", 0, 1000, 6000, 500, 500);
        for (int j = 0; j < 3; ++j) b.add("Polish rifle company", "p", 1, 7000, 5900 + 100 * j, 500, 0);
        for (Company& c : b.companies) if (c.side == Side::Poland) c.path = {7000, 1000};
        if (!k) b.companies[0].halted = b.tick;
        else b.tick += 60;
        const int began = b.tick;
        while (!b.companies[0].fired && b.tick - began < 60) { for (int j = 1; j < 4; ++j) { Company& c = b.companies[size_t(j)]; if (c.seen < 600) c.found = b.tick; c.seen = 1000; } b.step(); }
        first[k] = b.tick - began;
    }
    printf("     guns fire at what others see after %d minutes when they have just halted, %d when they stood, %d without the rule\n", first[0], first[1], first[2]);
    check(first[0] >= 15 && first[0] <= 19, "a battery is laid for a quarter of an hour before it fires at what others see");
    check(first[1] >= 6 && first[1] <= 10 && first[2] <= 4, "and finds the range for some minutes");

    // Nobody has seen the enemy on the objective: a prepared attack gets shells on it all the same, one without a plan does not.
    int blind[2] = {};
    for (int called = 0; called < 2; ++called) {
        Battle b = field(384);
        b.add("105 mm battery", "guns", 0, 1000, 6000, 500, 500);
        for (int j = 0; j < 4; ++j) b.add("German rifle company", "g", 0, 4000, 5700 + 200 * j, 500, 0);
        b.add("Polish rifle company", "p", 1, 9500, 6000, 500, 900);                 // behind the objective, and nobody has seen him
        b.battalions.push_back(b.battalions[0]);
        b.battalions[0].companies = {1, 2, 3, 4}, b.battalions[2].companies = {0};
        b.companies[0].battalion = 2;
        Task t{b.tick + 45, Mission::Attack, 8000, 6000, 4000, 6000, 1200, b.tick + 240};
        t.called = called;
        b.battalions[0].plan = {t};
        for (int k = 0; k < 70; ++k) b.step(), blind[called] += b.companies[0].aimed;
    }
    printf("     minutes of shells on an objective where nobody was seen: %d with a fire plan, %d without\n", blind[0], blind[1]);
    check(blind[0] > 5 && !blind[1], "without a fire plan no shells on ground where nobody was seen");
}

// Shelled ground is remembered, and nobody fights otherwise for it.
static void shelled() {
    Battle b = field();
    paint(b, 6200, 6900, Buildings);
    b.add("105 mm battery", "guns", 0, 1000, 4000, 700, 0), b.add("motorised rifle company", "eyes", 0, 5200, 4000, 600, 600), b.add("uhlan squadron", "men", 1, 6500, 4000, 600, 600);
    b.fires.push_back({Side::Germany, b.tick, b.tick + 40, 6500, 4000});
    b.strikes.push_back({Side::Germany, b.tick + 5, 6500, 4000, 20});
    int heavy = 0, light = 0, loads = 0, drawn = 0, wrong = 0;
    for (int k = 0; k < 60; ++k) {
        b.step();
        drawn += int(b.bursts.size());
        for (const Burst& s : b.bursts) {
            const auto t = std::find_if(b.torn.begin(), b.torn.end(), [&](const Torn& t_) { return t_.x == s.x && t_.y == s.y; });
            wrong += t == b.torn.end() || s.number >= t->count[s.kind] || s.when / 60 != b.tick - 1 || std::hypot(float(s.x) * 64 + 32 - 6500, float(s.y) * 64 + 32 - 4000) > 2000;
        }
    }
    bool lit = false, order = true;
    for (size_t i = 0; i < b.torn.size(); ++i) {
        const Torn& t = b.torn[i];
        light += t.count[Torn::Light], heavy += t.count[Torn::Heavy], loads += t.count[Torn::Load], lit |= t.lit >= 0;
        if (i) order &= b.torn[i - 1].y < t.y || (b.torn[i - 1].y == t.y && b.torn[i - 1].x < t.x);
    }
    check(heavy > 150 && heavy < 700 && !light && loads == 20, "a battery's shells and twenty loads of bombs are counted where they fell");
    check(drawn == heavy + loads && !wrong && order, "each is shown once, in the cell that counts it");
    check(lit, "bombed houses burn");
    Battle c;
    c.ground = b.ground;
    check(c.load(b.save()) && c.hash() == b.hash() && c.torn.size() == b.torn.size(), "it is saved");
    for (int k = 0; k < 30; ++k) b.step(), c.step();
    check(c.hash() == b.hash(), "    and goes on being counted alike");
    c.torn.clear();
    check(c.hash() != b.hash() && c.hash(false) == b.hash(false), "without it everything else is the same");
    for (int k = 0; k < 30; ++k) b.step(), c.step();
    check(c.hash(false) == b.hash(false), "    and stays so: it has no effect");
    check(b.believed(Side::Germany).torn.empty(), "a staff's map does not carry it");
    std::vector<Torn> a{{1, 1, {65000, 3, 0}, -1}, {5, 1, {1, 0, 0}, 90}}, o{{0, 0, {1000, 2, 1}, 70}, {4, 0, {0, 0, 2}, 100}, {9, 9, {7, 0, 0}, -1}};
    addTorn(a, o, 1, 1);
    check(a.size() == 3 && a[0].count[0] == 65535 && a[0].count[1] == 5 && a[0].lit == 70 && a[1].lit == 90 && a[1].count[2] == 2 && a[2].x == 10, "lists add up, stop at the most a cell can count, and keep the first fire");
}

// A made-up brigade fight with everything in it.
static Battle brawl(uint64_t seed) {
    Battle b = field(384);
    b.seed = seed;
    paint(b, 6000, 7000, Wood);
    bank(b, 9000, 6000);
    for (int k = 0; k < 4; ++k) for (Side s : {Side::Germany, Side::Poland}) {
        Battalion n = b.battalions[size_t(s)];
        n.name += std::to_string(k);
        b.battalions.push_back(n);
    }
    for (int k = 0; k < 4; ++k) {
        const int g = 2 + 2 * k, p = g + 1, y = 2000 + k * 2400;
        const char* types[2][4] = {{"light tank company", "motorised rifle company", "105 mm battery", "German anti-tank company"}, {"uhlan squadron", "cavalry machine-gun squadron", "horse artillery battery", "cavalry anti-tank platoon"}};
        for (int c = 0; c < 4; ++c) b.add(types[0][c], "g", g, c == 2 ? 800 : 2000, y + c * 300, 500, 0), b.add(types[1][c], "p", p, c == 2 ? 8000 : 6200, y + c * 300, 600, 500);
        b.battalions[size_t(g)].plan = {{b.tick + 5, Mission::Attack, 6500, y, 3500, y, 1200, b.tick + 240}};
        b.battalions[size_t(p)].plan = {{b.tick, k == 3 ? Mission::Attack : Mission::Hold, k == 3 ? 3000 : 6500, y, 6500, y, 1200, b.tick + 240}};
    }
    b.strikes.push_back({Side::Germany, b.tick + 30, 6300, 4000, 12});
    return b;
}
static void promises() {
    Battle a = brawl(7), b = brawl(7), c = brawl(8);
    for (int k = 0; k < 240; ++k) a.step(), b.step(), c.step();
    check(a.hash() == b.hash(), "the same seed gives the same battle");
    check(a.hash() != c.hash(), "another seed another one");

    // A list of companies in another order, each with its own number: nothing changes.
    Battle p = brawl(7);
    const int n = int(p.companies.size());
    std::vector<int> to(size_t(n), 0);
    for (int i = 0; i < n; ++i) to[size_t(i)] = (i * 7 + 3) % n;
    std::vector<Company> moved(p.companies.size());
    for (int i = 0; i < n; ++i) moved[size_t(to[size_t(i)])] = p.companies[size_t(i)];
    p.companies = moved;
    for (Battalion& t : p.battalions) for (int& i : t.companies) i = to[size_t(i)];
    p.changed();
    for (int k = 0; k < 240; ++k) p.step();
    check(p.hash() == a.hash(), "the order of the companies in the list does not matter");

    // A copy taken in the middle goes on like the original.
    Battle first = brawl(7);
    for (int k = 0; k < 100; ++k) first.step();
    Battle copy = first;
    for (int k = 0; k < 140; ++k) first.step(), copy.step();
    check(first.hash() == a.hash() && copy.hash() == a.hash(), "a copy goes on like the original");

    bool sane = true, inside = true, ammo = true;
    int fired = 0;
    for (uint64_t s = 1; s <= 6; ++s) {
        Battle b = brawl(s), was = b;
        for (int k = 0; k < 400; ++k) {
            was = b, b.step();
            for (size_t i = 0; i < b.companies.size(); ++i) {
                const Company &c = b.companies[i], &o = was.companies[i];
                inside &= c.x >= 0 && c.y >= 0 && c.x < 384 * 320 && c.y < 384 * 320;
                sane &= c.men >= 0 && c.men <= c.start && c.suppression >= 0 && c.suppression <= 1000 && c.cohesion >= 0 && c.cohesion <= 1000 && c.fatigue >= 0 && c.reserve >= 0 && c.captured >= 0 && c.men + c.captured <= c.start;
                int fell = 0;
                for (int g = 0; g < kGroups; ++g) sane &= c.arms[g] >= 0 && c.ammo[g] >= 0, fell += c.ammo[g] < o.ammo[g];
                for (int g = 0; g < kKinds; ++g) sane &= c.running[g] >= 0 && c.broken[g] >= 0 && c.wrecked[g] >= 0 && c.running[g] + c.broken[g] + c.wrecked[g] == types[c.type].vehicles[g].count * (types[c.type].vehicles[g].vehicle >= 0);
                if (c.fired) ++fired, ammo &= fell > 0;
                else ammo &= !fell;
            }
        }
    }
    check(sane, "nothing negative, nobody lost from the books");
    check(inside, "nobody leaves the ground");
    check(ammo && fired > 1000, "ammunition falls exactly in the minutes a company fires");

    // Far from everybody: an hour at once is the same as minute by minute.
    Battle q = field(2048), w = q;
    for (Battle* x : {&q, &w}) {
        x->add("motorised rifle company", "men", 0, 3000, 3000, 450, 0);
        Company& c = x->companies[0];
        c.cohesion = 300, c.suppression = 800, c.fatigue = 500, c.ammo[0] = 200, c.updated = x->tick;
    }
    w.add("uhlan squadron", "near enough to be careful", 1, 13500, 3000, 500, 0);
    for (int k = 0; k < 180; ++k) q.step(), w.step();
    // Bring the quiet one up to date: its hour may not be full yet.
    for (int k = 0; k < 60 && q.companies[0].updated < q.tick; ++k) q.step(), w.step();
    const Company &x = q.companies[0], &y = w.companies[0];
    check(x.cohesion == y.cohesion && x.dug == y.dug && x.fatigue == y.fatigue && x.ammo[0] == y.ammo[0] && x.state == y.state && x.x == y.x, "an hour of rest at once is an hour of rest");
}

static void beats() {
    // Six short steps make a minute, and a minute of six beats comes to much the same as a minute at once.
    double men[2] = {}, tanks[2] = {}, scared[2] = {};
    constexpr int kFights = 120;
    for (uint64_t s = 1; s <= kFights; ++s) for (int six = 0; six < 2; ++six) {
        Battle b = brawl(s);
        b.beats = six ? 6 : 1;
        for (int k = 0; k < 200; ++k) {
            b.step();
            for (const Company& c : b.companies) scared[six] += c.suppression;
        }
        for (const Company& c : b.companies) { men[six] += c.start - c.men - c.captured; for (int k = 0; k < kKinds; ++k) tanks[six] += c.broken[k] + c.wrecked[k]; }
    }
    printf("     %d fights in minutes and in beats: men hit %.0f and %.0f, vehicles %.0f and %.0f, suppression %.0f and %.0f\n", kFights, men[0] / kFights, men[1] / kFights, tanks[0] / kFights, tanks[1] / kFights, scared[0] / 1e5, scared[1] / 1e5);
    check(std::fabs(men[1] / men[0] - 1) < 0.2 && std::fabs(tanks[1] / tanks[0] - 1) < 0.2, "beats change little of what a fight costs");

    Battle b = field();
    b.add("motorised rifle company", "men", 0, 2000, 4000, 500, 0), b.add("uhlan squadron", "far", 1, 7000, 7000, 500, 0);
    b.order(0, Order::Move, 6000, 4000, 0);
    int32_t last = b.companies[0].x, steps = 0;
    for (int k = 0; k < 6; ++k) b.pulse(), steps += b.companies[0].x > last + 20, last = b.companies[0].x;
    check(steps == 6 && b.beat == 0 && b.tick == 12 * 60 + 1, "it moves with every beat, and six make a minute");
    b.tell(0, Order::Hold, 2000, 4000, 0);

    // Fire lands bit by bit, and stops when who fires breaks.
    b = field();
    int g = b.add("German machine-gun company", "guns", 0, 3000, 4000, 500, 0), m = b.add("uhlan squadron", "men", 1, 3500, 4000, 600, 0);
    b.companies[size_t(m)].arms[0] = b.companies[size_t(m)].arms[1] = b.companies[size_t(m)].arms[2] = 0;
    int rises = 0, was = 0;
    for (int k = 0; k < 120; ++k) { b.pulse(); const int now = b.companies[size_t(m)].suppression; rises += now > was, was = now; }
    check(rises > 60, "suppression rises beat by beat");
    b.pulse(), b.pulse();
    bool shows = false;
    for (const Volley& v : b.volleys) shows |= v.shooter == g && v.target == m && v.left > 0;
    check(shows, "who fires at whom can be seen in the air");
    b.companies[size_t(g)].state = State::Gone, b.changed();
    b.pulse();
    check(b.volleys.empty(), "a company that is gone fires no more");
}

static void words() {
    auto near = [](Order o) {                                   // riflemen in the open, 700 m from a dug-in squadron; a wood 200 m behind them
        Battle b = field();
        paint(b, 2700, 2900, Wood);
        int i = b.add("motorised rifle company", "men", 0, 3100, 4000, 500, 0);
        b.add("uhlan squadron", "foe", 1, 3800, 4000, 600, 800);
        b.companies[1].seen = 700;
        b.order(i, o, 6000, 4000, 0);
        return b;
    };
    auto east = [](const Battle& b) { return b.companies[0].x; };
    Battle b = near(Order::Move);
    check(b.callDelay(0) == 20, "a runner needs twenty seconds");
    b.call(0, Word::Halt);
    b.pulse(), b.pulse(), b.pulse();
    int32_t x = east(b);
    for (int k = 0; k < 40; ++k) b.pulse();
    check(x > 31000 && std::abs(east(b) - x) < 100, "halt: it stops after two beats and stays");
    for (int k = 0; k < 60; ++k) b.pulse();
    check(east(b) > x + 500, "ten minutes later it goes on by itself");

    int up = 0, down = 0;
    for (uint64_t s = 1; s <= 60; ++s) for (Word w : {Word::Halt, Word::Down}) {
        b = near(Order::Move), b.seed = s;
        b.add("cavalry machine-gun squadron", "guns", 1, 3850, 4100, 600, 800);
        b.call(0, w);
        for (int k = 0; k < 9; ++k) b.step();
        (w == Word::Down ? down : up) += b.companies[0].start - b.companies[0].men;
    }
    printf("     sixty times nine minutes before machine guns: %d men hit standing, %d lying\n", up, down);
    check(down * 4 < up * 3, "men who lie down lose fewer");

    b = near(Order::Move);
    b.call(0, Word::Back);
    for (int k = 0; k < 8; ++k) b.step();
    check(b.ground.coverAt(b.companies[0].x / 10, b.companies[0].y / 10) == Wood && b.companies[0].x < 31000, "back: they find the wood behind them");
    for (int k = 0; k < 25; ++k) b.step();
    check(b.companies[0].order == Order::Move || b.companies[0].x > 31000 || b.companies[0].state != State::Ready, "and take up their old order again");

    b = near(Order::Hold);
    b.companies[0].faceX = 1000, b.companies[0].faceY = 0;
    b.call(0, Word::Smoke);
    for (int k = 0; k < 4; ++k) b.pulse();
    check(b.smokes.size() == 1 && b.smokes[0].x > 3150 && b.companies[0].candles == 1, "smoke goes up in front of them");

    b = near(Order::Hold);
    int other = b.add("uhlan squadron", "other", 1, 3700, 4300, 600, 0);
    b.companies[1].dug = 0, b.companies[1].seen = b.companies[2].seen = 900, b.changed();
    b.call(0, Word::FireAt, other);
    for (int k = 0; k < 14; ++k) b.companies[1].seen = b.companies[2].seen = 900, b.changed(), b.pulse();
    check(b.companies[0].target == other, "they fire at whom they are told to");
}

// Ships' guns outside the ground.
static void ships() {
    auto shore = [](uint64_t seed) {
        Battle b = field();
        b.seed = seed, b.tick = 9 * 60;
        for (Company& c : b.companies) c.seen = 0;
        return b;
    };
    Battle b = shore(3);
    const int t = b.add("Polish rifle company", "coast", 1, 6000, 4000, 500, 700);
    Battle quiet = b;
    const int gun = shipGun(280), small = shipGun(150);
    check(gun >= 0 && small >= 0 && gun != small && weapons[gun].shell > 200, "there are ships' guns among the weapons");
    b.outside.push_back({kOutside + 1, Side::Germany, gun, 4, 6000, -9000, 40, b.tick, b.tick + 60, 6000, 4000, 150});
    b.outside.push_back({kOutside + 2, Side::Germany, small, 10, 6000, -9000, 120, b.tick, b.tick + 60, 6000, 4000, 150});
    for (int k = 0; k < 137; ++k) b.pulse();
    const auto bytes = b.save();
    Battle c;
    c.ground = b.ground;
    check(c.load(bytes) && c.outside.size() == 2 && c.save() == bytes, "a bombardment is saved in the middle");
    int torn = 0;
    for (int k = 0; k < 300; ++k) b.pulse(), c.pulse(), torn += int(b.torn.size());
    check(b.hash() == c.hash() && b.save() == c.save(), "and goes on the same");
    for (int k = 0; k < 72; ++k) quiet.step();
    check(b.outside.empty(), "when the shells are gone the guns are out of it");
    check(torn > 0, "they leave their marks on the ground");
    const Company &hit = b.companies[size_t(t)], &whole = quiet.companies[size_t(t)];
    check(hit.men < whole.men && hit.men > whole.men / 3, "forty heavy and 120 medium shells cost a company that is dug in some of its men, not all"), printf("      %d men against %d\n", hit.men, whole.men);
    Battle far = shore(3);
    far.add("Polish rifle company", "coast", 1, 6000, 4000, 500, 700), far.add("German rifle company", "ours", 0, 6100, 4100, 500, 0);
    far.outside.push_back({kOutside + 1, Side::Germany, gun, 4, 6000, -9000, 40, far.tick, far.tick + 60, 6000, 4000, 150});
    for (int k = 0; k < 30; ++k) far.step();
    check(far.outside.size() == 1 && far.outside[0].rounds == 40, "nobody fires where his own people stand");
}

static void saving() {
    // In the middle of a fight, with a staff in the middle of its games.
    Battle b = brawl(11);
    b.scene = "brawl";
    for (Side side : {Side::Germany, Side::Poland}) {
        Headquarters h;
        h.name = "staff", h.side = side, h.mission = side == Side::Germany ? Mission::Attack : Mission::Hold, h.goalX = 9500, h.goalY = 6000, h.start = b.tick, h.end = b.tick + 600, h.delay = 15, h.plays = true;
        h.lines = {{6500, 2000, 6500, 10000}};
        for (int k = 2; k < 10; ++k) if (b.battalions[size_t(k)].side == side) h.battalions.push_back(k), b.battalions[size_t(k)].hq = int(b.headquarters.size());
        b.headquarters.push_back(h);
    }
    bool weighing = false;
    for (int k = 0; k < 400 && !weighing; ++k) b.step(), weighing = b.headquarters[0].study.map || b.headquarters[1].study.map;
    check(weighing, "a staff plays plans through");
    for (int k = 0; k < 3; ++k) {
        for (int q = 0; q < k * 2 + 1; ++q) b.pulse();             // in the middle of a minute, with fire in the air
        b.call(k, Word::Down);
        const std::vector<uint8_t> bytes = b.save();
        check(Battle::sceneOf(bytes) == "brawl", "a saved battle says where it was fought");
        Battle c;
        c.ground = b.ground;
        check(c.load(bytes) && c.hash() == b.hash() && c.save() == bytes, "loading gives back what was saved");
        for (int q = 0; q < 600; ++q) b.pulse(), c.pulse();
        check(c.hash() == b.hash() && c.save() == b.save(), "and it goes on the same");
        const uint64_t was = c.hash();
        int taken = 0;
        for (size_t i = 0; i < bytes.size(); i += 1 + bytes.size() / 300) { auto bad = bytes; bad[i] ^= 0x41, taken += c.load(bad); }
        for (size_t n : {size_t(0), size_t(7), size_t(20), bytes.size() / 2, bytes.size() - 1}) taken += c.load({bytes.begin(), bytes.begin() + long(n)});
        Battle other;
        other.ground = b.ground, other.scene = "elsewhere";
        taken += other.load(bytes);
        check(!taken && c.hash() == was, "damaged bytes and other places are refused without harm");
    }
}

static void staffs() {
    // A division against a weak screen it cannot see: it must plan, attack and take the place; and what it imagines must
    // not hold anything it has not been told.
    Battle b = field(384);
    b.battalions[0].rallyX = 1000, b.battalions[0].rallyY = 6000;
    b.battalions.push_back(b.battalions[0]);
    for (int k = 0; k < 4; ++k) b.add("light tank company", "t", 0, 1500, 5400 + 300 * k, 500, 0), b.add("motorised rifle company", "r", 2, 1200, 5400 + 300 * k, 500, 0);
    b.add("uhlan squadron", "hidden", 1, 8000, 6000, 500, 500), b.add("uhlan squadron", "far", 1, 11000, 11000, 500, 500);
    Headquarters h;
    h.name = "division", h.side = Side::Germany, h.mission = Mission::Attack, h.goalX = 8000, h.goalY = 6000, h.start = b.tick, h.end = b.tick + 400, h.delay = 20, h.battalions = {0, 2};
    b.headquarters.push_back(h);
    b.step();
    Battle m = b.believed(Side::Germany);
    int strangers = 0;
    for (const Company& c : m.companies) strangers += c.side == Side::Poland && !c.gone();
    check(strangers == 0, "a staff does not know what nobody has reported");
    check(m.companies[8].x == 0 && m.companies[8].men == 0, "not even by accident");
    for (int k = 0; k < 360; ++k) b.step();
    int there = 0;
    for (const Company& c : b.companies) there += c.side == Side::Germany && !c.gone() && std::hypot(c.x / 10 - 8000, c.y / 10 - 6000) < 900;
    check(b.headquarters[0].decided >= 0 && there >= 3, "it plans an attack and takes the place");
    // It takes what it has seen for as many as it saw.
    {
        int taken[2] = {};
        for (int small = 0; small < 2; ++small) {
            Battle v = field(384);
            v.add("armoured car company", "eyes", 0, 7300, 6000, 500, 0), v.add("Polish rifle company", "post", 1, 8000, 6000, 500, 0);
            if (small) v.companies[1].men = v.companies[1].start = 20;
            for (Company& c : v.companies) { for (auto& a : c.ammo) a = 0; c.reserve = 0; }
            Headquarters o;
            o.name = "d", o.side = Side::Germany, o.battalions = {0}, o.goalX = 8000, o.goalY = 6000, o.automatic = false;
            v.headquarters.push_back(o);
            for (int k = 0; k < 12; ++k) v.step();
            const Battle w = v.believed(Side::Germany);
            for (const Company& c : w.companies) if (c.side == Side::Poland && !c.gone()) taken[small] += c.men;
        }
        printf("     a full company is taken for %d men, twenty men for %d\n", taken[0], taken[1]);
        check(taken[0] > 120 && taken[1] > 0 && taken[1] < 60, "twenty men are not taken for a company");
    }
    // What a loss costs in heart depends on who suffers it.
    {
        double cost[2] = {};
        for (int good = 0; good < 2; ++good) {
            double fell = 0, lost = 0;
            for (uint64_t s = 1; s <= 30; ++s) {
                Battle v = field();
                v.seed = s;
                v.add("Polish rifle company", "p", 1, 4000, 4000, good ? 700 : 400, 0), v.add("German machine-gun company, on foot", "g", 0, 3500, 4000, 500, 500);
                for (int k = 0; k < 6; ++k) { v.companies[0].seen = 1000, v.companies[0].suppression = 0; v.step(); }
                lost += v.companies[0].start - v.companies[0].men, fell += 1000 - v.companies[0].cohesion;
            }
            cost[good] = fell / std::max(1.0, lost);
        }
        printf("     each man lost costs a company of recruits %.0f in heart, one of old soldiers %.0f\n", cost[0], cost[1]);
        check(cost[1] * 1.4 < cost[0], "old soldiers bear more");
    }
    // By rule of thumb it plans at once, and takes the same place.
    b = field(384);
    for (int k = 0; k < 4; ++k) b.add("light tank company", "t", 0, 1500, 5400 + 300 * k, 500, 0);
    b.add("uhlan squadron", "hidden", 1, 8000, 6000, 500, 500);
    h.battalions = {0}, h.plays = false, h.start = b.tick, h.end = b.tick + 400;
    b.headquarters.push_back(h);
    int slowest = 0;
    for (int k = 0; k < 300; ++k) b.step(), slowest = std::max(slowest, b.headquarters[0].study.base ? 1 : 0);
    there = 0;
    for (const Company& c : b.companies) there += c.side == Side::Germany && !c.gone() && std::hypot(c.x / 10 - 8000, c.y / 10 - 6000) < 1200;
    check(there >= 2 && !slowest, "by rule of thumb too, without playing anything");
    // The war above gives it another goal; the same goal again changes nothing; some of its companies are called away.
    const int decided = b.headquarters[0].decided;
    b.direct(0, Mission::Attack, 8000, 6000, {}, 0, b.tick + 500);
    check(b.headquarters[0].decided == decided && b.headquarters[0].end == b.tick + 500, "the same task given again changes nothing but the hour");
    b.direct(0, Mission::Attack, 8000, 2000, {}, b.tick, b.tick + 500);
    check(b.headquarters[0].decided == -1 && b.headquarters[0].goalY == 2000, "a new one makes it think again");
    b.take(0, true);
    const size_t lines = b.battalions[0].plan.size();
    for (int k = 0; k < 90; ++k) b.step();
    b.direct(0, Mission::Attack, 8000, 2500, {}, b.tick, b.tick + 1800);
    check(b.battalions[0].plan.size() == lines && b.headquarters[0].goalY == 2500, "taken over by the player it plans nothing, but hears what is wanted of it");
    b.take(0, false);
    for (int k = 0; k < 60; ++k) b.step();
    check(b.battalions[0].plan.size() > lines, "given back it plans again");
    b.direct(0, Mission::Withdraw, 1500, 6000, {}, b.tick, b.tick + 500);
    for (int k = 0; k < 150; ++k) b.step();
    int back = 0;
    for (const Company& c : b.companies) back += c.side == Side::Germany && c.x < 40000;
    check(back == 4, "told to go back, all of it goes");
    // The evening of whoever holds: after a bad day he asks to go, after a quiet one not; he goes when he is told to, not before.
    for (int bad = 0; bad < 2; ++bad) {
        Battle e = field(384);
        e.tick = e.tick / 1440 * 1440 + e.weather.dawn - 30;
        for (int k = 0; k < 3; ++k) e.add("Polish rifle company", "p", 1, 6000, 5400 + 400 * k, 500, 700);
        e.add("German rifle company", "g", 0, 4900, 5800, 500, 0);
        e.companies[3].ammo[0] = e.companies[3].ammo[1] = 0, e.companies[3].reserve = 0, e.companies[3].seen = 1000;
        for (Company& c : e.companies) for (auto& a : c.ammo) a = 0, c.reserve = 0;             // nobody shoots
        e.battalions[1].plan = {Task{e.tick, Mission::Hold, 6000, 5800, 0, 0, 1200, 0}}, e.battalions[1].hq = 0;
        Headquarters q;
        q.name = "div", q.side = Side::Poland, q.battalions = {1}, q.goalX = 6500, q.goalY = 5800, q.end = e.tick + 3000;
        q.lines = {{6000, 5200, 6000, 6400}};
        e.headquarters.push_back(q);
        while (e.tick % 1440 < 12 * 60) e.step();
        if (bad) for (int k = 0; k < 3; ++k) e.companies[size_t(k)].men = int16_t(e.companies[size_t(k)].men * 8 / 10);
        while (e.tick % 1440 < e.weather.dusk - 60) e.companies[3].seen = 1000, e.step();
        check((e.headquarters[0].wish >= 0) == bool(bad), bad ? "after a bad day a staff asks to break off" : "after a quiet one it stays");
        if (!bad) continue;
        const int go = e.tick / 1440 * 1440 + e.weather.dusk;
        e.direct(0, Mission::Withdraw, 10000, 5800, {}, go, go + 600);
        check(e.headquarters[0].wish == -1 && e.headquarters[0].lines.size() == 1, "the answer ends the asking, and the line is held until then");
        while (e.tick < go - 5) e.step();
        const int stayed = e.companies[0].x;
        for (int k = 0; k < 90; ++k) e.step();
        check(std::abs(stayed - 60000) < 3000 && e.companies[0].x > 70000, "it stays until the hour and goes then");
    }
    b.leave({0, 1});
    const int men = b.companies[0].men, x = b.companies[0].x;
    for (int k = 0; k < 60; ++k) b.step();
    check(b.companies[0].state == State::Left && b.companies[0].gone() && b.companies[0].men == men && b.companies[0].x == x, "who has left is neither lost nor in the way");
    h.plays = true;
    // Nobody in the way: it marches, but not before the hour, and not where it expects an enemy whom nobody has looked for yet.
    for (int kind = 0; kind < 3; ++kind) {
        b = field(384);
        for (int k = 0; k < 4; ++k) b.add("German rifle company", "r", 0, 1500, 5400 + 300 * k, 500, 0);
        Headquarters q = h;
        q.battalions = {0}, q.plays = false, q.start = b.tick + (kind == 1 ? 240 : 0), q.end = b.tick + 700, q.delay = 20;
        if (kind == 2) { Guess g; g.x = 5000, g.y = 6000, g.type = typeByName("Polish rifle company"); q.guesses.push_back(g); }
        b.headquarters.push_back(q);
        for (int k = 0; k < 60; ++k) b.step();
        const bool goes = std::any_of(b.events.begin(), b.events.end(), [](const Event& e) { return e.text.find("follows, with no enemy") != std::string::npos; });
        check(goes == (kind == 0), kind == 0 ? "where nobody stands in the way it marches" : kind == 1 ? "but not before its hour" : "and not where it expects somebody");
    }
    // A division on wheels sends a forward detachment to the crossing on its way; the others set out when it has had time.
    {
        b = field(512);
        bank(b, 8000, 6000), b.ground.prepare();
        for (int k = 0; k < 5; ++k) { Battalion n = b.battalions[0]; n.companies.clear(), b.battalions.push_back(n); }
        for (int k = 0; k < 3; ++k) b.add("motorised rifle company", "rifles", 0, 1500, 5500 + 300 * k, 500, 0), b.add("light tank company", "tanks", 2, 1200, 5500 + 300 * k, 500, 0),
            b.add("light tank company", "tanks", 5, 900, 5500 + 300 * k, 500, 0), b.add("motorised rifle company", "rifles", 6, 700, 5500 + 300 * k, 500, 0);
        for (int k = 0; k < 2; ++k) b.add("armoured car company", "cars", 3, 1500, 6600 + 200 * k, 500, 0), b.add("German engineer company", "engineers", 4, 1300, 6600 + 200 * k, 500, 0);
        Headquarters q = h;
        q.battalions = {0, 2, 3, 4, 5, 6}, q.plays = false, q.start = b.tick, q.end = b.tick + 900, q.delay = 30, q.goalX = 14000, q.goalY = 6000;
        b.headquarters.push_back(q);
        int over[7] = {};                                       // when the first of each battalion is across, minutes
        for (int k = 1; k < 400; ++k) { b.step(); for (const Company& c : b.companies) if (!over[c.battalion] && c.x > 80500) over[c.battalion] = k; }
        printf("     over the crossing 6.5 km ahead: cars after %d minutes, motorised battalion %d, engineers %d, tanks %d\n", over[3], over[0], over[4], over[2]);
        check(over[3] && over[0] && over[2] && over[3] < over[2] && over[0] < over[2] && over[0] < over[6], "the forward detachment is over the crossing before the tanks");
    }
    // Raiders pick their mark before they are there: who moves off is missed, and nothing slides about at the last minute. And whoever has guns for it fires at them.
    {
        int hitStanding = 0, hitGone = 0, slid = 0;
        for (uint64_t s = 1; s <= 20; ++s) for (int gone = 0; gone < 2; ++gone) {
            b = field(384), b.seed = s;
            b.add("Polish rifle company", "column", 1, 4000, 6000, 500, 0);
            const int at = b.tick + 20;
            b.strikes.push_back({Side::Germany, at, 4000, 6000, 12});
            int32_t x = 0, y = 0;
            for (int k = 0; k < 24; ++k) {
                b.companies[0].seen = 1000;
                if (gone && b.tick == at - 9) b.order(0, Order::Move, 9000, 6000, 0);
                b.step();
                if (b.tick > at - Strike::kPicks && b.tick <= at && b.strikes[0].picked) { if (x || y) slid += b.strikes[0].x != x || b.strikes[0].y != y; x = b.strikes[0].x, y = b.strikes[0].y; }
            }
            (gone ? hitGone : hitStanding) += b.companies[0].start - b.companies[0].men;
        }
        printf("     twenty raids on a company: %d men lost where it stood, %d when it had left ten minutes before\n", hitStanding, hitGone);
        check(!slid && hitStanding > 20 && hitGone * 3 < hitStanding, "a raid keeps the mark it has picked");
        int lost[2] = {};
        for (uint64_t s = 1; s <= 200; ++s) for (int guns = 0; guns < 2; ++guns) {
            b = field(384), b.seed = s;
            b.add("Polish rifle company", "p", 1, 4000, 6000, 500, 500);
            if (guns) b.add("cavalry machine-gun squadron", "mg", 1, 4200, 6000, 500, 500), b.add("cavalry machine-gun squadron", "mg", 1, 4200, 6200, 500, 500);
            b.strikes.push_back({Side::Germany, b.tick + 12, 4000, 6000, 12});
            for (int k = 0; k < 14; ++k) b.companies[0].seen = 1000, b.step();
            lost[guns] += b.planes[0];
        }
        printf("     two hundred raids of 12: %d aircraft lost over a rifle company, %d with 24 heavy machine guns there\n", lost[0], lost[1]);
        check(lost[1] > lost[0] && lost[1] < 40, "machine guns bring one down now and then");
    }
    // The player does it himself: nobody but engineers can, it takes them time, and it goes when he says.
    {
        b = field(512);
        river(b, 8000, 6000), b.ground.prepare();
        Bridge br;
        br.id = 7, br.x = 8000, br.y = 6000, br.length = 40;
        b.add({br}), b.span();
        b.add("Polish rifle company", "p", 1, 9000, 6000, 500, 0);
        check(b.charge(0, Side::Poland) == -1, "riflemen lay no charges");
        b.add("Polish engineer company", "e", 1, 9500, 6300, 500, 0);
        check(b.charge(0, Side::Poland) == 1 && b.bridges[0].state == Bridge::Whole && !b.fire(0, Side::Poland), "engineers are sent, and nothing is ready yet");
        const Battle::Charging w = b.wouldCharge(0, Side::Poland);
        printf("     charges at a bridge 1.5 km off: said to take %d minutes, %.0f m of way\n", w.minutes, double(w.metres));
        check(w.company == 1 && w.metres > 1000 && w.metres < 2500 && w.minutes > 45 && w.minutes < 150, "and told beforehand how long they need");
        for (int k = 0; k < 20; ++k) b.step();
        const bool early = b.bridges[0].state != Bridge::Whole;
        for (int k = 0; k < 400 && b.bridges[0].state == Bridge::Whole; ++k) b.step();
        check(!early && b.bridges[0].state == Bridge::Prepared, "after a time the charges are laid");
        for (int k = 0; k < 60; ++k) b.step();
        check(b.bridges[0].state == Bridge::Prepared && !b.fire(0, Side::Germany), "it waits for his word, and not for the enemy's");
        {   // Another bridge as far from where they stand, and before theirs in the list: the charges go to the one he named.
            Battle two = field(512);
            river(two, 8000, 6000), two.ground.prepare();
            Bridge p, q;
            p.id = 7, p.x = 8000, p.y = 5600, p.length = 11, q.id = 9, q.x = 8000, q.y = 6000, q.length = 11;
            two.add({p, q}), two.span();
            two.add("Polish engineer company", "e", 1, 8170, 5800, 500, 0);
            const size_t named = two.bridges[0].id == 9 ? 0 : 1;
            const int sent = two.charge(named, Side::Poland);
            Battle c;
            c.ground = two.ground;
            for (int k = 0; k < 30; ++k) two.step();
            const bool saved = c.load(two.save());
            for (int k = 0; k < 500; ++k) two.step(), c.step();
            check(sent == 0 && two.bridges[named].state == Bridge::Prepared && two.bridges[1 - named].state == Bridge::Whole, "of two bridges side by side the one he named gets the charges");
            check(saved && c.bridges[named].state == Bridge::Prepared, "    also in a battle that was saved while they were on their way");
        }
        for (int gone = 0; gone < 2; ++gone) {                  // One that the enemy has charged, or blown unseen: asked about it, nothing is given away; on the spot they find out.
            Battle two = field(512), plain;
            river(two, 8000, 6000), two.ground.prepare();
            Bridge p;
            p.id = 7, p.x = 8000, p.y = 6000, p.length = 11;
            two.add({p}), two.span();
            two.add("Polish engineer company", "e", 1, 11000, 6000, 500, 0);
            const Battle::Charging before = two.wouldCharge(0, Side::Poland);
            two.prepare(0, Side::Germany);
            if (gone) two.blow(0, Side::Germany);
            const Battle::Charging after = two.wouldCharge(0, Side::Poland);
            check(two.bridgesAs(Side::Poland)[0].state == Bridge::Whole && after.company == 0 && after.minutes == before.minutes && after.metres == before.metres, gone ? "a bridge blown unseen is spoken of like a whole one" : "a bridge the enemy has charged is spoken of like a whole one");
            check(two.charge(0, Side::Poland) == 0, "    engineers can be sent there");
            for (int k = 0; k < 150; ++k) two.step();
            const Bridge q = two.bridgesAs(Side::Poland)[0];
            check(gone ? q.state == Bridge::Blown : q.state == Bridge::Prepared && q.by == Side::Germany, "    and find it as it is");
            check(two.companies[0].bridge == 0 && two.wouldCharge(0, Side::Poland).company == -1, "    after which nobody is sent there");
        }
        // Nothing he sees or says changes in the minute in which the enemy does something there that he cannot see (findings 40, 42, 43).
        {
            auto same = [](const Bridge& a, const Bridge& b) { return a.state == b.state && a.by == b.by && a.spared == b.spared && a.since == b.since && a.fuse == b.fuse; };
            auto make = [&] { Battle two = field(512); river(two, 8000, 6000), two.ground.prepare(); Bridge p; p.id = 7, p.x = 8000, p.y = 6000, p.length = 11; two.add({p}), two.span(); return two; };
            const Side me = Side::Poland, he = Side::Germany;
            Battle a = make();
            check(a.spare(0, me, true) && a.bridgeAs(a.bridges[0], me).spared && !a.bridgeAs(a.bridges[0], he).spared, "he wants a bridge to stand, and only his side knows");
            const Bridge before = a.bridgeAs(a.bridges[0], me);
            auto still = [&](const char* what) { const Bridge now = a.bridgeAs(a.bridges[0], me); check(now.state == Bridge::Whole && now.spared == before.spared && now.since == -1 && now.fuse == -1, what); };
            a.prepare(0, he), still("    the enemy charges it: for him it is as it was");
            Battle c;
            c.ground = a.ground;
            check(c.load(a.save()) && same(c.bridgeAs(c.bridges[0], me), a.bridgeAs(a.bridges[0], me)) && c.hash() == a.hash(), "    also after it was saved and opened");
            check(a.spare(0, me, false) && !a.bridgeAs(a.bridges[0], me).spared && a.spare(0, me, true) && a.bridgeAs(a.bridges[0], me).spared, "    his word is taken there as at any other bridge");
            check(a.bridges[0].by == he && !a.bridgeAs(a.bridges[0], he).spared, "    and does not touch the enemy's charges");
            a.blow(0, he), still("    the enemy blows it: he still takes it for whole");
            Battle d = make();
            d.prepare(0, he), d.bridges[0].known |= 4 << int(me);
            check(d.bridgeAs(d.bridges[0], me).state == Bridge::Prepared && d.bridgeAs(d.bridges[0], me).by == he && !d.spare(0, me, true), "charges his engineers have found he does not forget");
            d.blow(0, he), check(d.bridgeAs(d.bridges[0], me).state == Bridge::Prepared, "    not when the bridge goes and nobody is there to see it");
            Battle e = make();
            e.prepare(0, he), e.bridges[0].known |= 4 << int(me), e.bridges[0].state = Bridge::Whole;
            check(e.bridgeAs(e.bridges[0], me).state == Bridge::Prepared, "    nor when they have failed");
            e.add("Polish engineer company", "e", 1, 8300, 6000, 500, 0), e.step(), e.step();
            check(e.bridgeAs(e.bridges[0], me).state == Bridge::Whole, "    until engineers of his are there again");
            for (Battle* b : {&a, &d}) b->add("Polish rifle company", "p", 1, 8900, 6000, 500, 0), b->step(), b->step();
            check(a.bridgeAs(a.bridges[0], me).state == Bridge::Blown && d.bridgeAs(d.bridges[0], me).state == Bridge::Blown, "whoever comes near sees that it is gone");
        }
        // What it would come to, said beforehand; and a bridge that is to stand, with the enemy before it.
        b.add("Polish rifle company", "far bank", 1, 5000, 6000, 500, 0), b.add("light tank company", "tanks", 0, 7600, 6000, 500, 0);
        for (Company& c : b.companies) { for (auto& a : c.ammo) a = 0; c.reserve = 0, c.seen = 1000; }
        b.changed();
        const uint64_t asked = b.hash();
        const Battle::Firing f = b.wouldFire(0, Side::Poland);
        printf("     before it is fired: %d, %zu cut off, %zu to go round\n", int(f.why), f.cutOff.size(), f.goRound.size());
        check(f.why == Battle::Firing::Now && f.cutOff == std::vector<int>{2} && f.goRound.empty() && b.hash() == asked, "he is told who would be cut off, and asking changes nothing");
        check(b.wouldFire(0, Side::Germany).why == Battle::Firing::NoCharges, "the enemy has no charges there");
        check(b.spare(0, Side::Poland, true) && b.bridgesAs(Side::Poland)[0].spared && !b.bridgesAs(Side::Germany)[0].spared, "he has it spared, and the enemy does not learn it");
        Battle again;
        again.ground = b.ground;
        check(again.load(b.save()) && again.bridges[0].spared && again.hash() == b.hash(), "which is saved");
        for (int k = 0; k < 40; ++k) { for (Company& c : b.companies) c.seen = 1000; b.step(); }
        check(b.bridges[0].state == Bridge::Prepared, "it stands though he is before it");
        {   // A minute that somebody had set for it does not outlast his word, and his word can be taken back (92).
            Battle c = b;
            c.bridges[0].fuse = c.tick + 1, c.bridges[0].spared = 0;
            check(c.spare(0, Side::Poland, true) && c.bridgeAs(c.bridges[0], Side::Poland).fuse < 0, "a fuse that was set is put out by his word (92)");
            c.companies[3].state = State::Gone;
            for (int k = 0; k < 5; ++k) c.step();
            check(c.bridges[0].state == Bridge::Prepared && c.spare(0, Side::Poland, false) && c.wouldFire(0, Side::Poland).why == Battle::Firing::Now && c.fire(0, Side::Poland), "    it stands, and can still be let go or fired (92)");
        }
        {   // A file of version 13: one wish for both, and a side's own bit where its engineers had found the other's charges (96).
            Battle old = b;
            old.bridges[0].by = Side::Germany, old.bridges[0].spared = 1, old.bridges[0].known = 1 << int(Side::Poland);
            Battle c;
            c.ground = b.ground;
            const bool read = c.load(old.save(13));
            check(read && c.bridgeAs(c.bridges[0], Side::Poland).state == Bridge::Prepared && c.bridgeAs(c.bridges[0], Side::Poland).by == Side::Germany, "from an older file: charges once found are still known (96)");
            check(read && c.bridgeAs(c.bridges[0], Side::Germany).spared && !c.bridgeAs(c.bridges[0], Side::Poland).spared, "    and the wish is of the side whose charges they are");
            old.bridges[0].state = Bridge::Blown, old.bridges[0].known = 1 << int(Side::Germany);
            check(c.load(old.save(13)) && c.bridgeAs(c.bridges[0], Side::Germany).state == Bridge::Blown && c.bridgeAs(c.bridges[0], Side::Poland).state == Bridge::Whole, "    and who had seen that it was gone");
        }
        b.companies[3].state = State::Gone;
        const bool lit = b.fire(0, Side::Poland);
        b.step(), b.step();
        check(lit && b.bridges[0].state == Bridge::Blown, "and goes when he says so");
    }
    // A division goes back over a bridge with tanks behind it. With engineers the bridge goes when they come, and not under our own feet; without them it stays, and an
    // attacker leaves his bridges alone.
    for (int kind = 0; kind < 3; ++kind) {
        int gone = 0, cutOff = 0, across = 0;
        for (uint64_t s = 1; s <= 10; ++s) {
            b = field(512), b.seed = s;
            bank(b, 8000, 6000), b.ground.prepare();
            Bridge br;
            br.id = 7, br.x = 8000, br.y = 6000, br.length = 40;
            b.add({br}), b.span();
            for (int k = 0; k < 3; ++k) b.add("Polish rifle company", "p", 1, 5500, 5700 + 300 * k, 500, 300);
            b.add(kind == 1 ? "Polish rifle company" : "Polish engineer company", "e", 1, 6000, 6300, 500, 0);
            for (int k = 0; k < 2; ++k) b.add("light tank company", "g", 0, 900, 5800 + 400 * k, 500, 0);
            for (Company& c : b.companies) { for (auto& a : c.ammo) a = 0; c.reserve = 0; }                 // it is about the bridge
            Headquarters q;
            q.name = "div", q.side = Side::Poland, q.battalions = {1}, q.delay = 10, q.end = b.tick + 2000;
            q.mission = kind == 2 ? Mission::Attack : Mission::Withdraw, q.goalX = kind == 2 ? 1000 : 14000, q.goalY = 6000, q.start = b.tick + 60;
            b.headquarters.push_back(q);
            for (int k = 0; k < 330; ++k) {
                for (Company& c : b.companies) c.seen = 1000;
                if (k == 150) for (int i : {4, 5}) b.order(i, Order::Assault, 14000, 6000, 0);
                b.step();
            }
            gone += b.bridges[0].state == Bridge::Blown;
            for (int i = 0; i < 4; ++i) cutOff += kind != 2 && b.companies[size_t(i)].x < 80000;
            for (int i : {4, 5}) across += b.companies[size_t(i)].x > 80500;
        }
        const char* who[] = {"with engineers", "without", "attacking"};
        printf("     a bridge behind us, %s: blown in %d of 10, %d companies of ours cut off, %d of 20 tank companies across\n", who[kind], gone, cutOff, across);
        if (kind == 0) check(gone >= 7 && cutOff == 0 && across <= (10 - gone) * 2, "engineers blow the bridge behind the division, when all are over");
        if (kind == 1) check(!gone && across > 10, "without engineers it stays, and he comes over it");
        if (kind == 2) check(!gone, "who attacks keeps his bridges");
    }
    // A battalion the player holds is left alone.
    b = field(384);
    for (int k = 0; k < 4; ++k) b.add("light tank company", "t", 0, 1500, 5400 + 300 * k, 500, 0);
    b.battalions[0].held = true, h.battalions = {0}, b.headquarters.push_back(h);
    b.headquarters[0].start = b.tick, b.headquarters[0].end = b.tick + 400;
    for (int k = 0; k < 120; ++k) b.step();
    check(b.battalions[0].plan.empty() && b.companies[0].x == 15000, "what the player holds, the staff does not touch");
}

// Works, the men in them, and the wire before them: works.cpp.
static void works() {
    auto weapon = [](const char* n) { for (int i = 0; i < weaponCount(); ++i) if (!std::string(n).compare(weapons[i].name)) return punch(weapons[i]); return -1.0f; };
    // The bands of the Polish table, single hits: 45 cm of concrete stands mortars and no field gun; class B a light howitzer; no field piece breaks D.
    check(weapon("rifles") == 0 && weapon("heavy machine guns") == 0, "bullets do not break walls");
    check(weapon("81 mm mortars") < 40 && weapon("75 mm field guns") > 57, "a mortar does not break a guardhouse, a field gun can");
    check(weapon("105 mm howitzers") > 57 && weapon("105 mm howitzers") < 155, "a light howitzer breaks half a metre of concrete, not class B");

    // A dozen men, dug in as deep as can be, under fire for ten minutes: without walls and with them. Losses, and how much their heads are kept down.
    auto fire = [](const char* type, int far, int stands, int minutes, int& lost, int& down, int& left, uint32_t without = 0) {
        lost = down = left = 0;
        for (uint64_t s = 1; s <= 40; ++s) {
            Battle b = field();
            b.seed = s, b.without = without;
            b.add(type, "fire", 0, 4000 - far, 4000, 500, 0), b.add("Polish fortress company", "post", 1, 4000, 4000, 600, 900);
            Company& c = b.companies[1];
            c.men = c.start = 12, c.arms[0] = c.arms[1] = c.arms[2] = c.arms[3] = 0;
            if (stands) shelter(c, stands, 1);
            b.fires.push_back({Side::Germany, b.tick, b.tick + minutes, 4000, 4000});
            for (int k = 0; k < minutes; ++k) b.companies[1].seen = 900, b.companies[1].cohesion = 1000, b.changed(), b.step();
            lost += 12 - b.companies[1].men, down += b.companies[1].suppression, left += b.companies[1].posts;
        }
    };
    int lost[2], down[2], left[2];
    fire("German machine-gun company", 600, 0, 20, lost[0], down[0], left[0]), fire("German machine-gun company", 600, 57, 20, lost[1], down[1], left[1]);
    printf("     a dozen men under eight machine guns for twenty minutes: %.2f lost in a trench, %.2f behind walls; heads down %d and %d\n", lost[0] / 40.0, lost[1] / 40.0, down[0] / 40, down[1] / 40);
    check(lost[1] * 2 < lost[0] && lost[1] > 0, "bullets come through the loopholes only, but some do");
    check(down[1] < down[0] && left[1] == 40, "behind walls heads are up sooner, and the walls stand");
    fire("German machine-gun company", 600, 57, 20, lost[1], down[1], left[1], Battle::Works);
    check(lost[1] == lost[0], "without the rule walls are a trench");
    int thin, stout, close, a, d;
    fire("105 mm battery", 3500, 57, 20, a, d, thin), fire("105 mm battery", 3500, 250, 60, a, d, stout), fire("105 mm battery", 800, 57, 20, a, d, close);
    printf("     four light howitzers on call: of 40 works with 45 cm %d stand after twenty minutes, %d where the guns see them; with two metres %d after an hour\n", thin, close, stout);
    check(stout == 40 && thin < 36 && thin > 8, "in twenty minutes a battery finds some thin walls, and in an hour does nothing to two metres of concrete");
    check(close < thin / 2, "and most of those it can see");

    // Little heart left. In the field they run; in works they stay, until storming riflemen are at the door.
    auto worn = [](int stands, bool door, int wire) {
        Battle b = field();
        b.add("Polish fortress company", "post", 1, 4000, 4000, 500, 900), b.add("German rifle company", "door", 0, door ? 3900 : 2500, 4000, 500, 0);
        Company& c = b.companies[0];
        c.men = c.start = 12, c.cohesion = 100, c.arms[0] = c.arms[1] = c.arms[2] = c.arms[3] = 0, c.wire = int16_t(wire);
        if (stands) shelter(c, stands);
        b.order(1, Order::Assault, door ? 3905 : 2505, 4000, 0);
        b.step(), b.step();
        return b.companies[0];
    };
    check(worn(0, false, 0).state == State::Routed, "worn out in the field, men run");
    check(worn(57, false, 0).state == State::Ready && worn(57, false, 0).x == 40000, "in works they stay");
    const Company gave = worn(57, true, 0);
    check(gave.state == State::Gone && gave.men == 0 && gave.captured > 6, "with the enemy at the door they give up, all together");
    check(worn(57, true, 1000).state == State::Ready, "not while there is wire between them");

    // Wire: the same assault, without it, with it, and engineers before it. Minutes until somebody is within 60 m.
    auto assault = [](const char* type, int wire, int mines, int& dead) {
        Battle b = field();
        b.add(type, "assault", 0, 3700, 4000, 500, 0), b.add("Polish fortress company", "post", 1, 4000, 4000, 500, 850);
        Company& c = b.companies[1];
        c.arms[0] = c.arms[1] = c.arms[2] = c.arms[3] = 0, c.wire = int16_t(wire), c.mines = int16_t(mines);
        b.order(0, Order::Assault, 4000, 4000, 0);
        int k = 0;
        for (; k < 120 && b.companies[1].x - b.companies[0].x > 600 && !b.companies[1].gone(); ++k) b.companies[1].suppression = 0, b.companies[1].cohesion = 1000, b.companies[1].path.clear(), b.companies[1].x = 40000, b.changed(), b.step();
        dead = b.companies[0].start - b.companies[0].men;
        return k;
    };
    int free = 0, held = 0, mined = 0, sapped = 0;
    const int t0 = assault("German rifle company", 0, 0, free), t1 = assault("German rifle company", 1000, 0, held), t2 = assault("German rifle company", 0, 1000, mined), t3 = assault("German engineer company, on foot", 1000, 0, sapped);
    printf("     an assault over 300 m: %d minutes, %d through wire, %d for engineers; %d men lost in the last bounds without mines, %d with\n", t0, t1, t3, free, mined);
    check(t1 >= t0 + 5 && t1 < 60, "wire holds an assault up for minutes, not for ever");
    check(t3 < t1 && t3 >= t0, "engineers are through it sooner");
    check(mined > free, "mines cost men"), (void)t2;

    // Who marches off leaves works and wire behind; a battle with works comes back from a save as it was; what days have dug has wire.
    Battle b = field();
    b.add("Polish fortress company", "post", 1, 4000, 4000, 500, 1000), b.add("German rifle company", "far", 0, 2000, 4000, 500, 0);
    check(b.companies[0].wire == 1000 && b.companies[1].wire == 0, "whoever has dug for days has wire before him");
    shelter(b.companies[0], 155);
    check(b.companies[0].posts > 3, "a company needs several works");
    for (int k = 0; k < 5; ++k) b.step();
    Battle c = field();
    check(c.load(b.save()) && c.hash() == b.hash() && c.companies[0].works == 155 && c.companies[0].posts == b.companies[0].posts, "works are saved");
    c.companies[0].works = 100;
    check(c.hash() != b.hash(), "and count in the hash");
    b.order(0, Order::Move, 5000, 4000, 0);
    for (int k = 0; k < 5; ++k) b.step();
    check(b.companies[0].works == 0 && b.companies[0].posts == 0 && b.companies[0].wire == 0, "nobody carries a bunker with him");
}

// Works stay where they are, whoever goes and comes: works.cpp.
static void places() {
    auto work = [](int k, int x, int y, Side side = Side::Poland, int stands = 155) {
        Bunker b;
        b.id = placeId(x, y) + uint64_t(k), b.x = x, b.y = y, b.faceX = -1000, b.stands = b.built = int16_t(stands), b.wire = 1000, b.side = side;       // they look west
        return b;
    };
    auto minutes = [](Battle& b, int n) { for (int k = 0; k < n; ++k) b.step(); };
    auto silent = [](Company& c) { for (auto& a : c.arms) a = 0; };
    // Three works in a line; a company of 48 beside them, and later another.
    auto line = [&] { Battle b = field(); b.add({work(0, 4000, 3900), work(0, 4000, 4000), work(0, 4000, 4100)}); return b; };
    {
        Battle b = line();
        b.add("Polish fortress company", "crew", 1, 4030, 4000, 500, 900);
        b.companies[0].men = b.companies[0].start = 40;
        b.garrison(true);
        check(b.companies[0].posts == 3 && b.companies[0].works == 155 && b.companies[0].wire == 1000, "whoever stands beside works is in them, sixteen men each");
        b.companies[0].men = 20, b.order(0, Order::Move, 5200, 4000, 0);
        minutes(b, 3);
        check(b.companies[0].posts == 0 && b.companies[0].works == 0 && std::all_of(b.bunkers.begin(), b.bunkers.end(), [](auto& q) { return q.holder < 0 && !q.gone(); }), "they march off, and the works stay");
        minutes(b, 40), b.order(0, Order::Move, 4030, 4000, 0), minutes(b, 60);
        check(b.companies[0].posts == 2 && b.companies[0].wire == 1000, "they come back and go into as many as they can fill");
        check(b.bunkers[0].wire == 1000 && b.bunkers[2].wire == 1000, "the wire is still there");
    }
    {   // The enemy before an empty work, and before one whose crew is pinned.
        Battle b = line();
        b.add("Polish fortress company", "crew", 1, 4030, 4000, 500, 900), b.add("German rifle company", "taker", 0, 2600, 4000, 500, 0), b.add("Polish fortress company", "near", 1, 4150, 4000, 500, 900);
        for (int i : {0, 1, 2}) silent(b.companies[size_t(i)]);
        b.companies[0].men = b.companies[0].start = 40, b.garrison(true);
        // Put down beside them, as if he had come through.
        b.companies[1].x = 40600, b.companies[1].goalX = 40600;
        for (int k = 0; k < 12; ++k) b.companies[0].suppression = 1000, b.companies[0].cohesion = 1000, b.companies[1].cohesion = b.companies[2].cohesion = 1000, b.changed(), b.step();
        check(b.companies[1].posts == 0 && b.companies[0].posts == 3, "a crew that is pinned is still in its works");
        b.companies[0].state = State::Gone, b.changed(), minutes(b, 12);
        check(b.companies[1].posts == 0, "while others of theirs are about nobody takes them");
        for (auto& q : b.bunkers) q.left = b.tick;              // and now those have gone too
        b.companies[2].state = State::Gone, b.changed();
        minutes(b, 4);
        const int early = b.companies[1].posts;
        minutes(b, 4);
        check(early == 0 && b.companies[1].posts == 3 && b.bunkers[0].side == Side::Germany, "empty for five minutes, they are his");
        Battle c = field();
        check(c.load(b.save()) && c.hash() == b.hash() && c.bunkers.size() == 3 && c.bunkers[1].holder == 1, "and that is saved");
        const auto map = b.believed(Side::Poland);
        check(map.bunkers.empty(), "whose works the enemy sits in does not stand on a staff's map as empty");
    }
    {   // From the front and from behind, machine guns on a dozen men in one work.
        int lost[2] = {};
        for (int back : {0, 1}) for (uint64_t s = 1; s <= 40; ++s) {
            Battle b = field();
            b.seed = s, b.add({work(0, 4000, 4000)});
            b.add("Polish fortress company", "crew", 1, 4000, 4000, 600, 900), b.add("German machine-gun company", "fire", 0, back ? 4600 : 3400, 4000, 500, 0);
            b.companies[0].men = b.companies[0].start = 12, silent(b.companies[0]), b.garrison(true);
            for (int k = 0; k < 20; ++k) b.companies[0].seen = 900, b.companies[0].cohesion = 1000, b.changed(), b.step();
            lost[back] += 12 - b.companies[0].men;
        }
        printf("     a dozen men in a work under machine guns for twenty minutes: %.2f lost from the front, %.2f from behind\n", lost[0] / 40.0, lost[1] / 40.0);
        check(lost[1] > lost[0] * 3 / 2, "from behind a work is worth less");
    }
    {   // Shells find empty works too, and what is broken nobody can use again.
        int down = 0, used = 0;
        for (uint64_t s = 1; s <= 20; ++s) {
            Battle b = field();
            b.seed = s;
            std::vector<Bunker> all;
            for (int k = 0; k < 16; ++k) all.push_back(work(k, 3960 + k % 4 * 25, 3960 + k / 4 * 25, Side::Poland, 57));
            b.add(all);
            b.add("105 mm battery", "guns", 0, 500, 4000, 500, 0), b.add("Polish fortress company", "bait", 1, 4000, 4000, 500, 900);
            b.companies[1].men = b.companies[1].start = 8, silent(b.companies[1]);
            b.fires.push_back({Side::Germany, b.tick, b.tick + 40, 4000, 4000});
            for (int k = 0; k < 40; ++k) if (!b.companies[1].gone()) b.companies[1].seen = 900, b.companies[1].cohesion = 1000, b.companies[1].men = 8, b.changed(), b.step();
            for (auto& q : b.bunkers) down += q.state == Bunker::Broken;
            b.garrison(true);
            for (auto& q : b.bunkers) used += q.gone() && q.holder >= 0;
        }
        printf("     sixteen thin works close together, one of them manned, under a battery for forty minutes: %.1f broken\n", down / 20.0);
        check(down > 20 && down < 320 && !used, "empty works break as well, and are lost for good");
    }
    {   // Blown up by order: engineers go there and lay their charges; not while the enemy sits in it; and if it is to stand it stands.
        Battle b = line();
        b.add("German engineer company, on foot", "engineers", 1, 5000, 4000, 500, 0);
        const auto would = b.wouldChargeWork(1, Side::Poland);
        check(would.company == 0 && would.minutes > 30 && would.minutes < 90 && b.chargeWork(1, Side::Poland) == 0, "engineers are sent to a work");
        int laid = -1;
        for (int k = 0; k < 120 && laid < 0; ++k) { b.step(); if (b.bunkers[1].state == Bunker::Prepared) laid = k; }
        check(laid > 20 && b.bunkers[1].by == Side::Poland, "after a while the charges are laid");
        {   // The enemy's wish is his own affair: it does not hold our charges back, and he learns nothing by it.
            Battle c = b;
            check(c.spareWork(1, Side::Germany, true) && !c.bunkersAs(Side::Poland)[1].spared && c.bunkersAs(Side::Germany)[1].spared && c.bunkersAs(Side::Germany)[1].state == Bunker::Whole, "the enemy may want it to stand, and does not hear of charges");
            c.order(0, Order::Move, 4400, 4000, 0), minutes(c, 5);
            check(c.fireWork(1, Side::Poland) && (minutes(c, 30), c.bunkers[1].state == Bunker::Blown), "    it goes all the same when we say so");
        }
        check(b.spareWork(1, Side::Poland, true) && b.fireWork(1, Side::Poland) && !b.bunkers[1].spared, "he can let it stand, and think again");
        minutes(b, 3);
        check(b.bunkers[1].state == Bunker::Prepared, "not while our own are at it");
        b.order(0, Order::Move, 4400, 4000, 0), minutes(b, 30);
        check(b.bunkers[1].state == Bunker::Blown && b.bunkers[0].state == Bunker::Whole, "then it goes, and the others stand");
        check(b.bunkersAs(Side::Germany)[1].state == Bunker::Whole && b.bunkersAs(Side::Poland)[1].gone(), "the enemy does not know it before he has seen it");
        b.companies[0].state = State::Gone, b.changed();         // else they would stop before him
        b.bunkers[1].known = 2, b.add("German engineer company, on foot", "theirs", 0, 2700, 4000, 500, 0);
        check(b.chargeWork(1, Side::Poland) < 0 && b.chargeWork(1, Side::Germany) == 1, "so his engineers can be sent there");
        minutes(b, 60);
        check(b.bunkersAs(Side::Germany)[1].gone() && !b.companies[1].work && b.bunkers[1].by == Side::Poland, "and find it in ruins");
    }
    {   // One of three works is to go while their company is in them: not before it has left, and nothing is wrong with it afterwards.
        Battle b = line();
        b.add("Polish fortress company", "crew", 1, 4110, 4000, 500, 900), b.add("German engineer company, on foot", "engineers", 1, 4500, 4000, 500, 0);
        b.companies[0].men = b.companies[0].start = 40, b.garrison(true);
        b.chargeWork(1, Side::Poland);
        for (int k = 0; k < 120 && b.bunkers[1].state == Bunker::Whole; ++k) b.step();
        b.fireWork(1, Side::Poland), b.order(1, Order::Move, 4450, 4300, 0), minutes(b, 15);
        check(b.bunkers[1].state == Bunker::Prepared && b.companies[0].posts == 3, "a work with our own in it does not go");
        b.order(0, Order::Move, 5200, 4400, 0), minutes(b, 30);
        Battle c = field();
        check(b.bunkers[1].state == Bunker::Blown && b.companies[0].posts == 0 && c.load(b.save()) && c.hash() == b.hash(), "it goes when they have left, and the battle can be saved");
    }
    {   // Whoever comes from behind finds neither wire nor mines.
        int lost[2] = {}, wire[2] = {};
        for (int back : {0, 1}) for (uint64_t s = 1; s <= 20; ++s) {
            Battle b = field();
            b.seed = s;
            auto w = work(0, 4000, 4000);
            w.mines = 1000, b.add({w});
            b.add("Polish fortress company", "crew", 1, 4000, 4000, 600, 900), b.add("German rifle company", "storm", 0, back ? 4300 : 3700, 4000, 500, 0);
            b.companies[0].men = b.companies[0].start = 12, silent(b.companies[0]), b.garrison(true);
            b.order(1, Order::Assault, back ? 4060 : 3940, 4000, 0);
            for (int k = 0; k < 12 && !b.companies[0].gone(); ++k) b.companies[0].suppression = 0, b.companies[0].cohesion = 1000, b.changed(), b.step();
            lost[back] += b.companies[1].start - b.companies[1].men, wire[back] += b.bunkers[0].wire;
        }
        printf("     a storm on a mined and wired work: %.1f men lost and %d of the wire left from the front, %.1f and %d from behind\n", lost[0] / 20.0, wire[0] / 20, lost[1] / 20.0, wire[1] / 20);
        check(wire[1] == 20000 && wire[0] < 20000 && lost[0] > lost[1], "wire and mines lie on the side a work looks to");
    }
    {   // The order of the lists is nobody's advantage; and two battles that meet have each work once.
        auto fight = [&](bool turned) {
            Battle b = field();
            std::vector<Bunker> all = {work(0, 4000, 3900), work(0, 4000, 4000), work(0, 4000, 4100), work(0, 4010, 4040)};
            if (turned) std::reverse(all.begin(), all.end());
            b.add(all);
            const int at[3] = {3950, 4050, 4010};
            for (int k = 0; k < 3; ++k) { const int i = turned ? 2 - k : k; b.add("Polish fortress company", "crew", 1, 4030, at[i], 500, 900), b.companies.back().id = uint32_t(i), b.companies.back().men = b.companies.back().start = 30; }
            for (int k = 0; k < 2; ++k) { const int i = turned ? 1 - k : k; b.add("German rifle company", "foe", 0, 3300, 3950 + 100 * i, 500, 0), b.companies.back().id = uint32_t(10 + i); }
            for (int k = 0; k < 60; ++k) b.step();
            return b.hash(false);
        };
        check(fight(false) == fight(true), "works go to the same companies whatever the order of the lists");
        Battle a = line(), o = line();
        a.add("Polish fortress company", "one", 1, 4030, 3950, 500, 900), o.add("Polish fortress company", "two", 1, 4030, 4050, 500, 900);
        for (Battle* b : {&a, &o}) b->companies[0].men = b->companies[0].start = 30, b->garrison(true);
        o.bunkers[2].state = Bunker::Broken, o.bunkers[2].holder = -1, o.bunkers[2].since = o.tick;
        o.garrison(true);
        const bool joined = a.absorb(std::move(o));
        int held = 0, doubled = 0;
        for (auto& q : a.bunkers) held += q.holder >= 0;
        for (size_t i = 0; i < 2; ++i) { int n = 0; for (auto& q : a.bunkers) n += q.holder == int(i); doubled += n != a.companies[i].posts; }
        check(joined && a.bunkers.size() == 3 && !doubled && held <= 2, "two battles that meet have each work once");
        minutes(a, 3);
        for (auto& c : a.companies) check(c.posts <= 2, "and none is made up");
        check(a.move(field().ground, 100, 0) && a.bunkers[0].x == 4100, "and they move with the ground");
    }
}

// Faults that a review of 22 December 2026 found: each check failed before its cure.
static void mended() {
    // A battle that was saved and loaded plans to the last metre what the other plans, in whatever order its enemies were found.
    int apart = 0, told = 0;
    for (uint64_t s = 1; s <= 60; ++s) {
        Battle a = field(512);
        a.seed = s;
        // Behind a wood, so that patrols find them one after another and not in the order of the list.
        for (int y = 236; y < 246; ++y) for (int x = 0; x < 512; ++x) a.ground.cover[size_t(y * 512 + x)] = Wood;
        a.ground.prepare();
        for (int k = 0; k < 7; ++k) a.add("German rifle company", "eyes", 0, 2500 + 1500 * k, 7000, 500, 0);
        for (int k = 0; k < 24; ++k) a.add("Polish rifle company", "p", 1, 2500 + int((s * 977 + uint64_t(k) * 7919) % 9000), 8100 + int((s * 613 + uint64_t(k) * 104729) % 700), 500, 0);
        for (Company& c : a.companies) { for (auto& m : c.ammo) m = 0; c.reserve = 0; }
        Headquarters h;
        h.name = "d", h.side = Side::Germany, h.battalions = {0}, h.goalX = 8000, h.goalY = 12000, h.automatic = false;
        a.headquarters.push_back(h);
        for (int k = 0; k < 95; ++k) a.step();
        Battle b;
        b.ground = a.ground;
        if (!b.load(a.save())) { ++apart; continue; }
        a.step(), b.step();
        const Battle x = a.believed(Side::Germany), y = b.believed(Side::Germany);
        for (const Company& c : x.companies) told += c.side == Side::Poland && !c.gone();
        apart += x.hash() != y.hash();
    }
    printf("     staffs of 60 battles and of the same ones loaded: %d enemies on their maps, %d maps differ\n", told, apart);
    check(told > 300 && !apart, "a loaded battle has the same picture of the enemy");

    // An enemy nobody has recognised is taken for a man of the army one is at war with, whoever stands on which side.
    static const struct { Side side; const char *mine, *his; } wars[] = {{Side::Germany, "French rifle company", "Italian rifle company"}, {Side::Poland, "French rifle company", "German rifle company"},
        {Side::Poland, "Soviet rifle company", "Finnish rifle company"}, {Side::Germany, "German rifle company", "Polish rifle company"}};
    for (auto& w : wars) {
        Battle b = field(384);
        const int mine = w.side == Side::Germany ? 0 : 1;
        b.add(w.mine, "eyes", mine, 6000, 3000, 500, 0);
        for (int k = 0; k < 6; ++k) { const int i = b.add(w.his, "h", 1 - mine, 3000 + 1000 * k, 6000, 500, 0); Company& c = b.companies[size_t(i)]; c.knownX = c.x, c.knownY = c.y, c.knownTick = b.tick, c.knownAs = -1, c.seen = 400; }
        Headquarters h;
        h.name = "d", h.side = w.side, h.battalions = {mine}, h.goalX = 6000, h.goalY = 9000;
        b.headquarters.push_back(h), b.changed(), b.step();
        const Battle m = b.believed(w.side);
        const char* army = types[typeByName(w.his)].nation;
        for (const Battalion& n : m.battalions) if (n.name == "enemy") check(n.faceY < -900, "    and on the staff's map he looks towards us, from wherever he comes");
        int right = 0, wrong = 0, guns = 0;
        for (const Company& c : m.companies) if (c.side != w.side && !c.gone()) ++(std::strcmp(types[c.type].nation, army) ? wrong : right), guns += types[c.type].branch == Branch::Artillery;
        check(right >= 6 && !wrong && guns, (std::string("an unknown enemy of the ") + w.mine + " is taken for a soldier of " + army).c_str());
    }

    // Who was pinned down gets up again when nobody is left who pins him.
    {
        Battle b = field(512);
        b.add("German rifle company", "g", 0, 2000, 4000, 500, 0);
        b.step(), b.order(0, Order::Assault, 6000, 4000, 0), b.step();
        b.companies[0].state = State::Stalled, b.companies[0].suppression = 800, b.companies[0].cohesion = 550, b.changed();
        for (int k = 0; k < 180; ++k) b.step();
        check(b.companies[0].state == State::Ready && b.companies[0].x > 40000, "a pinned company goes on when the enemy has gone");
    }
    // The enemy's wish to have a bridge spared does not bind whoever lays the charges.
    for (int own = 0; own < 2; ++own) {
        Battle b = field(512);
        bank(b, 8000, 6000), b.ground.prepare();
        Bridge br;
        br.id = 7, br.x = 8000, br.y = 6000, br.length = 40;
        b.add({br}), b.span();
        b.spare(0, own ? Side::Poland : Side::Germany, true), b.prepare(0, Side::Poland);
        b.fire(0, Side::Poland), b.bridges[0].fuse = b.tick, b.step(), b.step();
        check((b.bridges[0].state == Bridge::Prepared) == bool(own), own ? "its own holds" : "one side's wish to spare a bridge does not bind the other's charges");
    }
    // The same battle a year later is the same battle.
    {
        Battle b = brawl(3), c = brawl(3);
        const int year = 365 * 1440;
        c.tick += year, c.begins += year;
        for (Company& k : c.companies) if (k.updated > 0) k.updated += year;
        for (Battalion& n : c.battalions) for (Task& t : n.plan) t.start += year, t.end += t.end ? year : 0;
        int differ = 0;
        for (int k = 0; k < 300; ++k) { b.step(), c.step(); for (size_t i = 0; i < b.companies.size(); ++i) differ += b.companies[i].x != c.companies[i].x || b.companies[i].men != c.companies[i].men || b.companies[i].knownX != c.companies[i].knownX; }
        check(!differ, "the date changes nothing in a battle");
    }
    // Tables grow, and not always at the end: a battle saved before that has the same companies and guns after it.
    {
        auto file = [](const char* n) { std::ifstream f(std::string("data/oob/") + n); return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()); };
        const std::string w = file("weapons.tsv"), v = file("vehicles.tsv"), t = file("company_types.tsv");
        auto grown = [](const std::string& s, const char* of, const char* as) {        // a copy of one row, under another name, before all others
            const size_t at = s.find(std::string("\n") + of + "\t") + 1, end = s.find('\n', at), first = s.find('\n', std::min(s.find("\nname\t"), s.find("\ncompany_type\t")) + 1) + 1;
            return s.substr(0, first) + as + s.substr(at + std::string(of).size(), end + 1 - at - std::string(of).size()) + s.substr(first);
        };
        Battle b = brawl(5);
        for (int k = 0; k < 90; ++k) b.step();
        const std::vector<uint8_t> kept = b.save();
        std::vector<std::string> were;
        for (const Company& c : b.companies) were.push_back(types[c.type].name);
        const int row = b.companies[0].type;
        for (int k = 0; k < 60; ++k) b.step();
        std::string error;
        const bool other = !w.empty() && define(grown(w, "rifles", "blunderbusses"), v, grown(t, "German rifle company", "landsknechts"), error);
        check(other && typeByName("landsknechts") == 0, "tables with a row before all others can be read");
        Battle c = brawl(5);
        const bool loaded = other && c.load(kept);
        bool same = loaded && c.companies[0].type != row;
        for (size_t i = 0; loaded && i < c.companies.size(); ++i) same &= were[i] == types[c.companies[i].type].name;
        check(same, "a battle saved before finds its companies again");
        for (int k = 0; loaded && k < 60; ++k) c.step();
        int differ = loaded ? 0 : 1;
        for (size_t i = 0; loaded && i < c.companies.size(); ++i) differ += c.companies[i].men != b.companies[i].men || c.companies[i].x != b.companies[i].x;
        check(!differ, "and goes on as it would have");
        check(w.empty() || define(w, v, t, error), "and the tables are as they were");
    }
    // What bombs did is written down once.
    {
        double written = 0, lost = 0;
        for (uint64_t s = 1; s <= 60; ++s) {
            Battle b = field(384);
            b.seed = s;
            b.add("Polish rifle company", "p", 1, 4000, 6000, 500, 0);
            b.strikes.push_back({Side::Germany, b.tick + 12, 4000, 6000, 20});
            for (int k = 0; k < 14; ++k) b.companies[0].seen = 1000, b.step();
            written += b.besides[Battle::byBombs].men[1], lost += b.companies[0].start - b.companies[0].men;
        }
        printf("     sixty raids: %.0f men lost, %.0f written down\n", lost, written);
        check(lost > 100 && std::abs(written / lost - 1) < 0.15, "as many men are written down for the bombs as were lost by them");
    }
}

// Attacks go at somebody; a place where nobody is believed to be is marched to; and one that was begun is finished before the next line of the plan.
static void meetings() {
    auto division = [](bool enemy, bool reported) {
        Battle b = field(384);
        b.battalions.push_back(b.battalions[0]), b.battalions.push_back(b.battalions[0]);
        for (int n : {0, 2, 3}) { b.battalions[size_t(n)].name = "b" + std::to_string(n); for (int k = 0; k < 3; ++k) b.add("motorised rifle company", "r", n, 1200 - n * 100, 4800 + 400 * k + 300 * n, 600, 0); }
        if (enemy) for (int k = 0; k < 2; ++k) b.add("Polish rifle company", "p", 1, 5500, 5800 + 400 * k, 500, 500);
        if (reported) for (Company& c : b.companies) if (c.side == Side::Poland) c.knownX = c.x, c.knownY = c.y, c.knownTick = b.tick, c.knownAs = c.type;
        Headquarters h;
        h.name = "division", h.side = Side::Germany, h.mission = Mission::Attack, h.goalX = 9000, h.goalY = 6000, h.start = b.tick, h.end = b.tick + 400, h.delay = 20, h.battalions = {0, 2, 3};
        b.headquarters.push_back(h);
        return b;
    };
    auto attacks = [](const Battle& b, float& off) { int n = 0; off = 1e9f; for (auto& m : b.battalions) for (auto& t : m.plan) if (m.side == Side::Germany && t.mission == Mission::Attack) { ++n; for (auto& c : b.companies) if (c.side == Side::Poland) off = std::min(off, float(std::hypot(c.x / 10.0 - t.x, c.y / 10.0 - t.y))); } return n; };
    float off = 0;
    Battle b = division(false, false);
    int most = 0, there = 0;
    for (int k = 0; k < 300; ++k) b.step(), most = std::max(most, attacks(b, off));
    for (auto& c : b.companies) there += std::hypot(c.x / 10.0 - 9000, c.y / 10.0 - 6000) < 1200;
    check(!most, "nobody is there and nobody believes it: no attack is laid on");
    check(there >= 3, "they march there all the same");
    b = division(true, true), most = 0;
    float near = 1e9f;
    int shot = 0;
    for (int k = 0; k < 300; ++k) { b.step(); if (const int n = attacks(b, off)) most = std::max(most, n), near = std::min(near, off); for (auto& c : b.companies) shot += c.fired && c.side == Side::Germany; }
    check(most > 0 && near < 900, "somebody is reported on the way: the attack goes at him");
    check(shot > 20, "and there is a fight");
    // Told to hold a line eight kilometres off, it marches into it.
    b = division(false, false);
    b.headquarters[0].mission = Mission::Hold, b.headquarters[0].lines = {{8000, 4500, 8000, 7500}, {9500, 4500, 9500, 7500}};
    for (int k = 0; k < 200; ++k) b.step();
    int in = 0;
    for (auto& c : b.companies) in += std::abs(c.x / 10 - 8000) < 700 || std::hypot(c.x / 10.0 - 9000, c.y / 10.0 - 6000) < 1200;
    check(in >= 7, "a division told to hold a line it does not stand in goes there");

    // What decided it is read from what happened.
    b = division(true, true);
    for (int k = 0; k < 3; ++k) b.add("horse artillery battery", "guns", 1, 7000, 5000 + 500 * k, 500, 0);
    for (int k : {0, 1, 2}) { auto& c = b.companies[b.companies.size() - 3 + size_t(k)]; c.arms[0] = 0, c.men = 5; b.events.push_back({b.tick - 200 + k * 30, c.name + " breaks and runs", 1, int(b.companies.size()) - 3 + k}); }
    check(decided(b, Side::Germany, true).say == "Their guns were silenced by 09:10.", "guns that fell silent are named, with the hour");
    check(decided(b, Side::Poland, false).say == "Our guns were silenced by 09:10.", "and by the other side as its own");
    check(decided(b, Side::Germany, false).say == "None of our battalions attacked.", "who did not go in cannot win");
    {   // Who leads the attack himself is not told that nobody went in, neither while he leads nor when he has let go.
        Battle h = b;
        h.tell(0, Order::Assault, 5500, 6000, 1);
        check(decided(h, Side::Germany, false).say.find(" attacked") == std::string::npos, "whom he leads himself has gone in");
        h.release({0});
        h.battalions[0].held = false;
        check(!h.companies[0].held && decided(h, Side::Germany, false).say.find(" attacked") == std::string::npos, "and it is remembered when he has given them back");
    }
    b.events.push_back({b.tick - 5, "x: fall back to the next line", -1, -1, int(Side::Poland)});
    const Decided d = standing(b, Side::Germany, b.tick - 10);
    check(d.turns == Decided::Line && d.lineTheirs && d.lineAt == b.tick - 5 && !d.placeOurs, "a line given up is said while the battle goes on");
    {   // One rule for who has the place: who stands on it against one still strong has not won it.
        Battle h = division(true, true);
        for (auto& c : h.companies) if (c.side == Side::Germany) c.x = 90000, c.y = 60000;
        for (int k = 0; k < 9; ++k) h.add("Polish rifle company", "far", 1, 2000, 2000 + 300 * k, 500, 0);
        Decided at = standing(h, Side::Germany, h.tick - 1, 0);
        check(stands(h, Side::Germany) && !won(h, h.headquarters[0]) && at.stands && !at.placeOurs && at.turns & Decided::Stand && !(at.turns & Decided::Place), "on the place, and he is still too strong: it is not said to be ours");
        for (auto& c : h.companies) if (c.side == Side::Poland) c.cohesion = 200;
        at = standing(h, Side::Germany, h.tick - 1, 0);
        check(won(h, h.headquarters[0]) && at.placeOurs && at.his && !(at.turns & Decided::Stand), "he is broken: now it is");
        // Two divisions, each its own place.
        Headquarters o = h.headquarters[0];
        o.name = "other", o.goalX = 2000, o.goalY = 9000, o.battalions = {};
        h.headquarters.push_back(o);
        check(!(standing(h, Side::Germany, h.tick - 1, 1).turns & (Decided::Place | Decided::Stand)), "the place of one division is not the other's");
    }
    check(!(standing(b, Side::Germany, b.tick - 1).turns & Decided::Line), "but not one from before he came");
}

// What he answers goes where the answer said.
static void answers() {
    Battle b = field(384);
    b.tick = 9 * 60;
    for (int n = 2; n < 5; ++n) { b.battalions.push_back(b.battalions[0]); for (int k = 0; k < 3; ++k) b.add("motorised rifle company", "r", n, 1500, 3000 + 1500 * (n - 2) + 300 * k, 600, 0); }
    b.add("Polish rifle company", "p", 1, 5000, 4000, 500, 500), b.add("Polish rifle company", "q", 1, 5000, 7500, 500, 500);
    for (Company& c : b.companies) if (c.side == Side::Poland) c.knownX = c.x, c.knownY = c.y, c.knownTick = b.tick, c.knownAs = c.type;
    Headquarters h;
    h.name = "division", h.side = Side::Germany, h.mission = Mission::Attack, h.goalX = 9000, h.goalY = 6000, h.start = b.tick, h.end = b.tick + 400, h.battalions = {2, 3, 4};
    b.headquarters.push_back(h);
    int32_t at[2] = {}, other[2] = {};
    const Option one = b.everybody(0, 0, at), two = b.everybody(0, 1, other);
    check(one.tasks.size() == 3 && two.tasks.size() == 3 && std::hypot(at[0] - other[0], at[1] - other[1]) > 1800, "three battalions, and two places to choose from");
    for (Company& c : b.companies) if (c.side == Side::Poland) c.knownTick = -1;       // meanwhile the reports are gone
    b.battalions[2].held = true;
    const auto go = b.throwIn(0, other[0], other[1], {2, 3});
    check(go == std::vector<int>{3} && !b.battalions[3].plan.empty() && std::hypot(b.battalions[3].plan.back().x - other[0], b.battalions[3].plan.back().y - other[1]) < 600, "who is still free goes to the place that was named, and nobody else goes");
    b.battalions[3].held = true;
    check(b.throwIn(0, other[0], other[1], {2, 3}).empty(), "and if nobody is, it says so");
}

// What stands behind the line (reserve.cpp), and what the player says to a staff. Three Polish battalions: 1 in the line at 6 km, 2 in the line beside it, 3 behind it; and Germans before it.
static void hands() {
    auto held = [](bool keen, bool spare) {
        Battle b = field(384);
        b.tick = 9 * 60, b.keen = keen;
        b.battalions[1].name = "line";
        for (const char* n : {"beside", "behind"}) { b.battalions.push_back(b.battalions[1]); b.battalions.back().name = n; }
        for (int k = 0; k < 3; ++k) b.add("Polish rifle company", "l", 1, 6000, 5200 + 400 * k, 500, 700), b.add("Polish rifle company", "s", 2, 6000, 9000 + 400 * k, 500, 700), b.add("Polish rifle company", "r", 3, 8000, 5200 + 400 * k, 500, 0);
        for (int k = 0; k < 2; ++k) b.add("German rifle company", "g", 0, 5400, 5400 + 300 * k, 500, 0);
        for (int n : {1, 2}) b.battalions[size_t(n)].plan = {{b.tick, Mission::Hold, 6000, n == 1 ? 5600 : 9400, 0, 0, 1200, 0}};
        b.battalions[3].plan = {{b.tick, spare ? Mission::Reserve : Mission::Hold, 8000, 5600, 0, 0, 1200, 0}};
        Headquarters h;
        h.name = "division", h.side = Side::Poland, h.mission = Mission::Hold, h.goalX = 9000, h.goalY = 5600, h.lines = {{6000, 4000, 6000, 10500}, {8500, 4000, 8500, 10500}}, h.battalions = {1, 2, 3}, h.look = b.tick + 5000;
        for (int n : h.battalions) b.battalions[size_t(n)].hq = 0, b.battalions[size_t(n)].delay = 5;
        b.headquarters.push_back(h);
        b.step();
        return b;
    };
    auto shake = [](Battle& b) {                                // they lie stopped before the line, seen by everybody
        for (Company& c : b.companies) if (c.side == Side::Germany) c.seen = 900, c.knownX = c.x, c.knownY = c.y, c.knownTick = b.tick, c.knownAs = c.type, c.state = State::Stalled, c.suppression = 600, c.cohesion = 560, c.men = 70;
        b.changed();
    };
    auto says = [](const Battle& b, const char* end) { int n = 0; for (auto& e : b.events) n += e.text.ends_with(end); return n; };
    Battle b = held(true, true);
    check(b.inHand(0) == std::vector<int>({3, 2}) || b.inHand(0) == std::vector<int>({3}), "in hand is who stands behind; of the line at most one of three");
    b.headquarters[0].quick = b.tick + 3, shake(b), b.step(), shake(b), b.step();
    const Chance c = b.chance(0, {3});
    check(c.kind == Chance::Spent && c.who == std::vector<int>{3} && c.x < 6000, "they lie stopped: the battalion behind the line can use it");
    for (int k = 0; k < 6; ++k) shake(b), b.step();
    check(says(b, " lie stopped") == 1 && b.battalions[3].plan.size() > 1 && b.battalions[3].plan[1].mission == Mission::Attack, "and goes by itself, without a plan of the staff's");
    check(b.callBack(0, 3) && b.headquarters[0].kept == std::vector<int>{3} && (b.step(), b.battalions[3].plan[size_t(b.battalions[3].task)].mission != Mission::Attack), "called back it stays in hand");
    for (int k = 0; k < 40; ++k) shake(b), b.step();
    check(says(b, " lie stopped") == 1, "and is not used again without a word");
    const Sent s = b.sendIn(0, 5400, 5500, 3);
    check(s.battalion == 3 && s.attacks && s.at > b.tick && b.headquarters[0].kept.empty(), "he sends it in: it attacks where they are known");
    b = held(false, true);
    for (int k = 0; k < 20; ++k) shake(b), b.step();
    check(!says(b, " lie stopped"), "in a war without a player nobody does");
    b = held(true, false), b.battalions[2].companies.clear(), b.battalions[3].companies.clear();
    for (int k = 0; k < 20; ++k) shake(b), b.step();
    check(!says(b, " lie stopped"), "and nobody can who has nobody behind him");

    // Where one has run and he is near.
    b = held(true, true);
    for (int i : b.battalions[1].companies) b.companies[size_t(i)].cohesion = 60, b.companies[size_t(i)].state = State::Routed;
    for (int k = 0; k < 8; ++k) { for (Company& q : b.companies) if (q.side == Side::Germany) q.seen = 900, q.knownX = q.x, q.knownY = q.y, q.knownTick = b.tick, q.knownAs = q.type; b.changed(), b.step(); }
    check(says(b, " goes into the gap") + says(b, " closes the gap") + says(b, " lie stopped") == 1, "where a company has run somebody from behind the line goes into the gap");

    // At any cost.
    for (const bool stands : {false, true}) {
        b = held(false, true);
        b.stand(0, stands);
        Company& q = b.companies[size_t(b.battalions[1].companies[0])];
        q.cohesion = 270, q.dug = 700, b.changed(), b.step();
        check((q.state == State::Withdrawing) == !stands, stands ? "told to hold at any cost a company lies where others slip back" : "a company with little heart slips back");
        check(b.nextLine(0).tasks.size() == 2, "there is a line behind for the two in front");
    }
    // Back a line while the staff has other orders on their way down: his count, and nothing is left of the others.
    b = held(true, true);
    b.headquarters[0].options = {b.nextLine(0)}, b.headquarters[0].step = Headquarters::Telling, b.headquarters[0].look = b.tick + 1;
    b.adopt(0, b.nextLine(0));
    for (int k = 0; k < 40; ++k) b.step();
    check(b.headquarters[0].line == 1, "back a line, once, whatever the staff was about to say");
    // At any cost, while the staff weighs whether to go back: it does not, and what of the last step back has not begun is called off.
    b = held(true, true);
    b.headquarters[0].options = {b.nextLine(0)}, b.headquarters[0].options[0].score = 900, b.headquarters[0].step = Headquarters::Weighing, b.headquarters[0].look = b.tick + 3;
    b.stand(0, true);
    for (int k = 0; k < 90; ++k) b.step();
    check(!b.headquarters[0].line && std::none_of(b.battalions.begin(), b.battalions.end(), [](const Battalion& m) { return !m.plan.empty() && m.plan.back().mission == Mission::Withdraw && !m.plan.back().home; }), "no step back that was being weighed when he said so");
    b = held(true, true), b.adopt(0, b.nextLine(0)), b.stand(0, true);
    check(!b.headquarters[0].line && b.battalions[1].plan.size() == 1, "nor one that was ordered and has not begun");
    // His word stands against a plan of the staff's that is on its way down, and against his neighbour's fires.
    b = held(true, true), shake(b);
    Option other;
    other.name = "behind counter-attacks", other.tasks = {{3, Task{b.tick + 30, Mission::Attack, 5400, 7000, 6500, 7000, 900, b.tick + 130, false, 0}}};
    b.headquarters[0].options = {other}, b.headquarters[0].step = Headquarters::Telling, b.headquarters[0].look = b.tick + 2;
    b.fires.push_back({Side::Poland, b.tick + 10, b.tick + 30, 5000, 8000, false, -1, true}), b.fires.push_back({Side::Poland, b.tick + 10, b.tick + 30, 5000, 9000, false, 0});
    check(b.sendIn(0, 9000, 9000, 3).battalion == 3, "sent to a place where nobody is");
    for (int k = 0; k < 5; ++k) b.step();
    check(b.told(3) && std::none_of(b.battalions[3].plan.begin(), b.battalions[3].plan.end(), [](const Task& t) { return t.mission == Mission::Attack; }), "it goes there, and not where its staff was about to send it");
    b.breakOff(0, 60), check(b.fires.size() == 1 && b.fires[0].his, "broken off: the fire he asked for falls all the same, the staff's does not");
    // Broken off, and put off.
    b = held(false, true);
    Headquarters g = b.headquarters[0];
    g.name = "attackers", g.side = Side::Germany, g.mission = Mission::Attack, g.battalions = {0}, g.start = b.tick, g.end = b.tick + 600, g.lines.clear();
    b.battalions[0].hq = 1, b.headquarters.push_back(g);
    const int start = b.tick + 60;
    b.battalions[0].plan = {{start, Mission::Attack, 6000, 5600, 4500, 5600, 900, start + 100, false, 1}};
    const size_t fires = b.fires.size();
    check(b.postpone(1, 40, {0}) == start + 40 && b.battalions[0].plan[0].start == start + 40 && b.fires.size() > fires && b.fires.back().end == start + 40, "put off by forty minutes, and the guns fire until then");
    check(b.breakOff(1, 180) && b.headquarters[1].calm == b.tick + 180, "broken off");
    int attacks = 0;
    for (int k = 0; k < 170; ++k) { b.step(); for (auto& t : b.battalions[0].plan) attacks += t.mission == Mission::Attack && t.start > b.tick; }
    check(!attacks, "nobody attacks before the hour that was said");
    b = held(true, true), b.headquarters[0].quick = b.tick + 500, b.headquarters[0].calm = b.tick + 200, shake(b), b.step(), shake(b), b.step();
    check(b.chance(0, {3}).kind == Chance::None, "nor goes at them while they lie stopped, once it is broken off");

    // A crowd is a mark for every gun.
    b = held(true, true);
    b.battalions.push_back(b.battalions[1]), b.battalions.back().name = "guns", b.battalions.back().companies.clear(), b.battalions.back().plan = {{b.tick, Mission::Support, 9500, 6000, 0, 0, 900, 0}};
    b.add("105 mm battery", "guns", 4, 9500, 6000, 500, 0);
    b.headquarters[0].battalions.push_back(4);
    for (int k = 0; k < 6; ++k) b.add("German rifle company", "m", 0, 4600 + 60 * k, 7600, 500, 0);
    for (int k = 0; k < 25; ++k) { for (Company& q : b.companies) if (q.side == Side::Germany) q.seen = 900, q.knownX = q.x, q.knownY = q.y, q.knownTick = b.tick, q.knownAs = q.type; b.changed(), b.step(); }
    check(says(b, " thickest mass") >= 1 && !b.fires.empty() && std::hypot(b.fires[0].x - 4750, b.fires[0].y - 7600) < 500, "five companies in one place draw every gun in reach");
    // Who fires on from one place is found by their guns; a few minutes tell nobody anything.
    b = held(true, true);
    for (int n : {0, 1}) { b.battalions.push_back(b.battalions[size_t(n)]), b.battalions.back().companies.clear(), b.battalions.back().plan = {{b.tick, Mission::Support, n ? 10500 : 1500, 9000, 0, 0, 900, 0}}, b.battalions.back().triggers.clear(); }
    b.add("105 mm battery", "theirs", 4, 1500, 9000, 500, 0);
    const int loud = b.add("horse artillery battery", "ours", 5, 7500, 9000, 500, 0);
    int early = 0, most = 0;
    for (int k = 0; k < 60; ++k) {
        if (k == 20) b.fires.push_back({Side::Poland, b.tick, b.tick + 40, 2500, 7000});
        b.step();
        (k < 30 ? early : most) = std::max<int>(k < 30 ? early : most, b.companies[size_t(loud)].seen);
    }
    check(early < 600 && most >= 600, "a battery that fires for half an hour from one place is found, one that has just begun is not");
    // And all of it is saved.
    b.stand(0, true), b.keep(0, {3}), b.headquarters[0].calm = 700;
    Battle o;
    o.ground = b.ground;
    check(o.load(b.save()) && o.keen && o.headquarters[0].stands && o.headquarters[0].kept == std::vector<int>{3} && o.headquarters[0].calm == 700 && o.save() == b.save(), "what he said is in the save");
    check(o.load(b.save(16)) && !o.keen && !o.headquarters[0].stands && o.headquarters[0].kept.empty(), "a save from before has none of it");
}

int main() {
    hands(), answers(), meetings(), ground(), bridges(), shooting(), suffering(), orders(), sky(), ships(), promises(), beats(), words(), gunners(), shelled(), saving(), staffs(), works(), places(), mended();
    printf("%d checks passed, %d failed\n", passed, failed);
    return failed != 0;
}
