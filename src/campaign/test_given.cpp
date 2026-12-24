// What becomes of what a player gives away: divisions promised to an ally without having been asked are ashore, all of them, and about on the day his page named (maySend, sendTo, dispatch);
// new divisions given to the general staff do not heap up in one army (give); heavy guns called to an attack come from quiet fronts, are with its divisions some days later, and none is lost or
// counted twice (heavies, bring). Three situations on the real map, a minute together. Needs the map: WW2_DATA.   test_given [twice|sent|new|guns]
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-126s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
}  // namespace

int main(int argc, char** argv) {
    const std::string only = argc > 1 ? argv[1] : "";
    map::World world;
    std::string error, data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    auto begin = [&](Campaign& c, const char* who) {
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", who)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.seed = 1, c.waits = true;
        if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    };
    if (only.empty() || only == "twice") {                      // the same war twice in one program, another one between them: nothing may pass from one to the next
        uint64_t was[2] = {};
        for (int go = 0; go < 2; ++go) {
            if (go) { Campaign o; begin(o, "Soviet Union"); while (o.hour < o.start + 24) o.step(); }
            Campaign c;
            begin(c, "Germany"), c.waits = false;
            while (c.hour < c.start + 4 * 24) c.step();
            was[go] = c.hash();
        }
        check(was[0] == was[1], "a war begun after another in the same program is the same war", double(was[0] == was[1]));
    }
    if (only.empty() || only == "sent") {
        Campaign c;
        begin(c, "United Kingdom");
        const uint8_t me = c.player, fr = id(c, "France");
        while ((!c.war(me) || !c.war(fr)) && c.hour < c.start + 10 * 24) c.step();         // London at eleven, Paris at five
        c.step();
        const int could = c.maySend(fr);
        check(c.maySend(id(c, "Poland")) == 0, "and none to Poland, behind the Sound", c.maySend(id(c, "Poland")));
        check(could >= 4, "Britain in the hour after France has declared war too: so many divisions can be promised to it", could);
        const Dispatch d = dispatch(c, fr, 4);
        check(c.sendTo(fr, 4) && !c.sendTo(fr, 1), "four are promised, and not a fifth while they wait", 4);
        std::vector<int> days;                                  // on which one more was ashore
        const int until = c.hour + 60 * 24;
        while (c.hour < until && days.size() < 4) {
            c.step();
            size_t there = 0;
            for (auto& u : c.units) if (u.nation == me && !u.gone_() && u.state != State::OnShip && c.types[size_t(u.type)].men >= 9000) if (const int k = c.guest(u); k >= 0 && c.overseas[size_t(k)].host == fr) ++there;
            while (days.size() < there) days.push_back(c.hour / 24), printf("      ashore on %s, the page said about %s\n", dateOf(c.hour / 24).c_str(), days.size() <= d.ashore.size() ? dateOf(d.ashore[days.size() - 1]).c_str() : "nothing");
        }
        check(days.size() == 4, "all four are ashore within two months", double(days.size()));
        if (!days.empty() && !d.ashore.empty()) check(std::abs(days[0] - d.ashore[0]) <= 4, "the first within four days of the day on the page; days late", days[0] - d.ashore[0]);
    }
    if (only.empty() || only == "new") {
        Campaign c;
        begin(c, "Soviet Union");
        int given = 0;
        while (c.hour < c.start + 45 * 24) { c.step(); if (const auto pool = c.pool(); !pool.empty()) given += c.give(pool, -1); }
        std::map<int, int> armies;
        for (auto& u : c.units) if (u.nation == c.player && !u.gone_() && u.hq >= 0) { int h = u.hq; while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent; if (h >= 0 && c.hqs[size_t(h)].level == 2) ++armies[h]; }
        int most = 0;
        for (auto& [h, n] : armies) printf("      %-44s %d\n", c.hqs[size_t(h)].name.c_str(), n), most = std::max(most, n);
        check(given > 8, "the Soviet Union in six weeks: new divisions given to the general staff", given);
        check(most <= 24, "and no army is made of more than two dozen; the greatest", most);
    }
    if (only.empty() || only == "guns") for (const char* who : {"Germany", "France"}) {
        Campaign c;
        begin(c, who);
        c.waits = false;
        while (c.hour < c.start + 50 * 24) c.step();
        int best = -1;
        Heavies most;
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2) if (const auto k = c.heavies(int(h)); k.guns > most.guns) most = k, best = int(h);
        check(best >= 0 && most.guns >= 12, std::string(who) + " in late October: heavy guns that could come to " + (best >= 0 ? c.hqs[size_t(best)].name : "nobody") + ", the last in " + std::to_string(most.days) + " days", most.guns);
        if (best < 0) continue;
        size_t all = 0, guns = 0;
        for (auto& t : c.troops) all += t.nation == c.player, guns += t.nation == c.player ? size_t(t.guns) : 0;
        c.bring(best, most);
        const auto again = c.heavies(best);
        check(std::none_of(again.troops.begin(), again.troops.end(), [&](int k) { return std::find(most.troops.begin(), most.troops.end(), k) != most.troops.end(); }), "none of them can be called a second time", double(again.troops.size()));
        for (int i = 0; i < (most.days + 3) * 24; ++i) c.step();
        int with = 0;
        for (int k : most.troops) if (const Troop& t = c.troops[size_t(k)]; t.with >= 0 && c.hour >= t.there) { int h = c.units[size_t(t.with)].hq; while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent; with += h == best; }
        // An army whose front is quiet keeps some of them back with its staff: allot() lends them where something is to be done.
        const bool busy = std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { int h = u.inField() ? u.hq : -1; while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent; return h == best && u.mission == Mission::Attack; });
        check(busy ? with * 3 >= int(most.troops.size()) * 2 : with > 0, std::string(busy ? "two thirds of the batteries at least are" : "its front is quiet, and some battery is") + " with its divisions three days after that, of " + std::to_string(most.troops.size()), with);
        size_t now = 0, left = 0;
        for (auto& t : c.troops) now += t.nation == c.player, left += t.nation == c.player ? size_t(t.guns) : 0;
        check(now == all && left <= guns, "and there are as many batteries as before", double(now));
    }
    printf(failures ? "%d failures\n" : "all good\n", failures);
    return failures != 0;
}
