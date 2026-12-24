// Weapons of one's own in a real war (arsenal.cpp): Germany in January 1936 draws a Panzer II with a better gun; it is developed, built, given to the troops, and stands on the field; the war is saved and read,
// and goes on the same; one that never drew anything is what it was. Under a minute.   out/test_arms [folder of the map]
#include "battlefield.hpp"
#include "campaign.hpp"
#include "deploy.hpp"
#include "map/world.hpp"
#include "nation/build.hpp"
#include "sim/sim.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

static int bad = 0;
static void check(bool ok, const std::string& what) { if (!ok) ++bad, printf("NOT SO: %s\n", what.c_str()); }
static std::string date(int hour) { const auto d = calendar::dateOf(hour / 24); return std::to_string(d.day) + "." + std::to_string(d.month) + "." + std::to_string(d.year); }

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = argc > 1 ? argv[1] : data ? data : std::string(home ? home : ".") + "/ww2-map45";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    Campaign c;
    if (!ground || !readStart(files, world, ground, c, error, notes, "1936-01-01", "Germany")) return printf("%s\n", error.c_str()), 1;
    const uint8_t de = c.player;
    check(bool(c.drafting) && !c.drafting->hulls.empty(), "there is something to draw with");
    Campaign plain = c;
    const auto before = c.save();
    // It is signed.
    Drawing a;
    a.nation = de, a.name = "Wolf", a.sort = Drawing::Tank;
    const auto& D = *c.drafting;
    const auto* h = D.hull("DE", "pz2");
    a.tank = arsenal::usual(D, *h), a.tank.gun = "kwk37", a.tank.front = 30;
    a.is = arsenal::tank(D, "DE", a.tank);
    a.base = h->design, a.vehicle = h->vehicle, a.look = h->look, a.line = "A Panzer II with a better gun.", a.needs = arsenal::needs(D, "DE", a.tank);
    const auto* g = D.gun("DE", "kwk37");
    a.range = g->range, a.minutes = g->minutes, a.noise = int(g->noise * 1000), a.shell = int(g->shell * 1000), a.velocity = g->velocity;
    const std::string no = arsenal::wrong(D, "DE", a.tank, a.is);
    arsenal::Foe foe;
    const int known = c.known_of(de, foe);
    a.worth = arsenal::worth(a.is, arsenal::tank(D, "DE", arsenal::usual(D, *h)), foe);
    printf("%s: %.1f t, %d days, risk %d, worth %d against %s %s\n", a.name.c_str(), a.is.kg / 1000.0, a.is.days, a.is.risk, a.worth, foe.name.c_str(), no.c_str());
    check(no.empty() && known >= 0, "it can be signed, and somebody has a tank");
    const int arm = c.sign(a);
    const int me = c.lab.led, p = c.programmeOf(arm);
    check(arm == 0 && p >= 0 && c.lab.run(me, p) && c.modelOf(arm) >= 0, "a team is at it from the first day, and the economy knows the model");
    const int type = sim::typeByName("light tank company, Wolf");
    check(type >= 0 && sim::vehicles[sim::types[type].vehicles[0].vehicle].front == 30, "there is a company with it");
    // Written and read on the first day.
    Campaign again = plain;
    check(again.load(c.save()) && again.hash() == c.hash() && again.arms.size() == 1 && again.modelOf(0) == c.modelOf(0), "a file keeps it");
    check(plain.save() == before, "a war without one has the bytes it had");
    Campaign none = c;
    check(none.load(before) && none.arms.empty() && none.save() == before && none.lab.data->programmes.size() == plain.lab.data->programmes.size(), "an older file opens over a war with one");
    // Until it is there.
    auto on = [&](Campaign& q, int days) { for (int i = 0; i < days * 24; ++i) q.step(); };
    int ready = -1;
    for (int m = 0; m < 26 && ready < 0; ++m) { on(c, 30); if (c.lab.has(me, p)) ready = c.lab.has(me, p)->day; else if (const auto* r = c.lab.run(me, p); r && r->asks) c.develop([&](research::Research& n) { n.answer(p, 0); }); if (const auto* r = c.lab.run(me, p)) printf("  %s: %lld of %lld, tried %d, teams %d, still %d, asks %d\n", date(c.hour).c_str(), (long long)r->work / 1000, (long long)r->need / 1000, r->tried, r->teams, r->still, r->asks); }
    check(ready > 0, "it is ready");
    printf("ready on %s, today %s\n", date(ready * 24).c_str(), date(c.hour).c_str());
    on(c, 240);
    const Country& k = c.home;
    const int m = c.modelOf(arm);
    printf("built last month %.0f, with the troops %.0f, in store %.0f; the Panzer II %.0f a month; edge of tanks %d\n", k.economy.months().back().built[m] / 1000.0, k.economy.fielded(m) / 1000.0, k.economy.depot(m) / 1000.0, k.economy.months().back().built[k.files->data->design("pz2")] / 1000.0, c.crafts(de, research::Tank));
    check(k.economy.months().back().built[m] > 5000 && k.economy.fielded(m) > 0, "it is built in the place of the Panzer II, and with the troops");
    // On the field.
    std::string e2;
    battlefield::Layout layout;
    if (!battlefield::readLayout(files.oob, c, layout, e2)) check(false, e2);
    int with = 0, all = 0;
    for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == de && c.units[i].tanks > 0 && !c.units[i].gone_()) for (auto& q : deploy::unfold(layout, c, int(i), notes).companies) if (sim::types[q.type].branch == sim::Branch::Tank) ++all, with += std::string(sim::types[q.type].name).find(", Wolf") != std::string::npos;
    printf("%d of %d tank companies have it\n", with, all);
    check(with > 0 && with < all, "some companies have it, and some have not yet");
    // In a battle it fights with its own numbers, and the diary says how it did.
    auto fight = [&](const char* ours, bool tell) {
        int left = 0, killed = 0;
        for (uint64_t seed = 1; seed <= 6; ++seed) {
            sim::Battle b;
            b.seed = seed, b.ground.w = b.ground.h = 256, b.ground.height.assign(65536, 0), b.ground.cover.assign(65536, sim::Open), b.ground.edge.assign(65536, sim::None), b.tick = 12 * 60;
            for (sim::Side s : {sim::Side::Germany, sim::Side::Poland}) { sim::Battalion n; n.name = "of tanks", n.side = s, n.rallyX = s == sim::Side::Germany ? 500 : 7600, n.rallyY = 4096; b.battalions.push_back(n); }
            for (int i = 0; i < 2; ++i) b.add(ours, "ours", 0, 3700, 3900 + 300 * i, 600, 0), b.add("T-26 tank company", "theirs", 1, 4300, 3900 + 300 * i, 600, 0);
            for (auto& m : b.companies) m.seen = 1000;
            for (int t = 0; t < 40; ++t) b.step();
            for (auto& m : b.companies) for (int q = 0; q < sim::kKinds; ++q) (m.side == sim::Side::Germany ? left : killed) += m.side == sim::Side::Germany ? m.running[q] : m.broken[q] + m.wrecked[q];
            if (tell && seed == 1) { const size_t had = c.events.size(); c.proved(de, b, 0, c.units[0].cell, "at Nancy"); if (c.events.size() > had) printf("diary: %s\n", c.events.back().text.c_str()); check(c.events.size() > had && c.arms[0].met == c.hour, "the diary has its first battle"); }
        }
        return std::pair{left, killed};
    };
    const auto with_ = fight("light tank company, Wolf", true), without = fight("light tank company", false);
    printf("six fights of 42 tanks against 34 T-26: %d left and %d of theirs out of action with it, %d and %d without\n", with_.first, with_.second, without.first, without.second);
    check(with_.first * 10 + with_.second * 10 > without.first * 10 + without.second * 10, "it does better than what it replaces");
    // And from the file it goes on the same.
    Campaign on1 = plain;
    check(on1.load(c.save()) && on1.hash() == c.hash(), "a file of that day opens");
    on(c, 10), on(on1, 10);
    check(on1.hash() == c.hash(), "and the war goes on from it as it would have");
    if (!bad) printf("all well\n");
    return bad ? 1 : 0;
}
