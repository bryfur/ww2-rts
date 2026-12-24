// Fleets and air fleets with an order: they do what they are told, an untouched war stays the same, a save in the middle changes nothing, and a fight that is decided anew keeps what has been seen.
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

static int failed = 0;
static void check(bool ok, const char* what, double n = 0) { printf("%s %-86s %g\n", ok ? "ok   " : "OFF  ", what, n), failed += !ok; }

int main() {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    std::string error;
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles("."), world, ground, start, error, notes, "", "United Kingdom")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    start.begin();
    Campaign plain = start, told = start;
    auto fleet = [](const Campaign& c, const std::string& nation, const std::string& name) { for (size_t i = 0; i < c.sea.fleets.size(); ++i) if (c.sea.fleets[i].name == name && c.nations[c.sea.fleets[i].nation].name == nation) return int(i); return -1; };
    auto area = [](const Campaign& c, const std::string& name) { for (auto& w : c.sea.book->seas) if (w.name == name) return w; return navy::Waters{}; };
    int without = 0, his = 0, ours = 0;
    for (auto& q : start.sea.squadrons) without += !q.ships.empty() && q.fleet < 0;
    for (auto& f : start.sea.fleets) ours += f.nation == start.player, his += f.base < 0;
    check(without == 0, "every squadron belongs to a fleet", without);
    check(ours >= 5 && ours <= 9, "Britain has a handful of fleets", ours);
    const int home = fleet(start, "United Kingdom", "Home Fleet"), west = fleet(start, "United Kingdom", "Western Approaches Command"), boats = fleet(start, "Germany", "U-boats");
    check(home >= 0 && west >= 0 && boats >= 0, "the great ones are there", his);
    const auto e = told.orderFleet(home, {navy::Charge::Battle, navy::Risk::Usual, area(told, "the northern North Sea")});
    check(e.ok && e.fit > 10, "the Home Fleet can be sent into the North Sea", e.fit);
    check(told.orderFleet(west, {navy::Charge::Convoys, navy::Risk::Usual, area(told, "the Western Approaches")}).ok, "and destroyers are told to guard convoys", 1);
    check(!told.orderFleet(boats, {navy::Charge::Raid, navy::Risk::Usual, area(told, "the Western Approaches")}).ok, "but not the enemy's fleet", 0);
    check(told.chargeFleet(boats, {navy::Charge::Raid, navy::Risk::Usual, area(told, "the Western Approaches")}), "whose staff can do it", 1);
    int air = -1;
    for (size_t i = 0; i < told.airHqs.size(); ++i) if (told.airHqs[i].name == "Bomber Command") air = int(i);
    AirOrder o;
    o.what = Sortie::Works, o.reach = 150, o.night = true, o.keep = 25;
    for (auto& q : ground->cities) if (q.name == "Köln" || q.name == "Hamburg") o.cell = q.cell;
    check(air >= 0 && o.cell >= 0 && told.fly(air, o) == Answer::Yes, "bombers are ordered against works, by night", o.cell);
    Campaign saved;
    int there = 0, guards = 0;
    uint64_t twin = 0;
    for (int h = 0; h < 24 * 9; ++h) {
        told.step();
        if (h < 24 * 3) plain.step();
        if (h == 24 * 6) { saved = start; check(saved.load(told.save()), "the war with orders is saved and read"); }
        if (h > 24 * 6) saved.step();
        for (auto& q : told.sea.squadrons) { there += q.fleet == home && q.sea() && told.sea.fleets[size_t(home)].order.where.has(q.path.empty() ? navy::Point{} : q.path.back()); guards += q.fleet == west && q.sea() && q.task.order == navy::Order::Escort; }
        // A fight of ours is decided anew: everything before that minute stays as it was.
        if (!twin) for (auto& c : told.sea.clashes) for (int k : c.squadrons) if (!twin && told.sea.squadrons[size_t(k)].nation == told.player && c.from < 3000) {
            Campaign other = told;
            const auto salvoes = told.sea.salvoes;
            check(other.decideSea(k, c.from + 300, true), "a fight can be broken off");
            size_t same = 0, all = 0;
            for (auto& s : salvoes) if (s.second < c.from + 240) { ++all; same += same < other.sea.salvoes.size() && other.sea.salvoes[same].second == s.second && other.sea.salvoes[same].x == s.x; }
            check(same == all, "and what was before stays", double(all));
            twin = 1;
        }
    }
    check(saved.hash() == told.hash(), "and goes on as the one that was never saved");
    check(there > 50, "hours ships of the Home Fleet were on their way there or stood there", there);
    check(guards > 20, "hours destroyers of Plymouth were with convoys", guards);
    check(!plain.sea.commanded() && !plain.aired(), "nobody commands anything in a war that nobody touched");
    // He signs every idea of the page Navy until none is left: none sends a British fleet behind the narrows of the Baltic, or where the enemy's coast is near and ours far.
    int ideas = 0, astray = 0;
    for (Campaign signs = plain; ideas < 12; ++ideas) {
        const auto all = signs.adviceAtSea(signs.player);
        if (all.empty()) break;
        const auto& w = all[0].order.where;
        const int sea = signs.sea.book->basin(w.middle());
        astray += (sea >= 0 && signs.sea.book->basins[size_t(sea)].closed == 1) || w.name == "the German Bight" || w.name == "the Kattegat" || w.name == "the Skagerrak";
        if (!signs.orderFleet(all[0].fleet, all[0].order).ok) { ++astray; break; }
    }
    check(ideas >= 3 && !astray, "ideas for British fleets, and none of them off the enemy's coast", ideas);
    int dead = 0, back = 0;
    for (auto& s : told.bombings) back += s.on == told.player || told.friends(told.player, s.on), dead += s.dead, printf("      %s: %d aircraft, %d t, harm %d claimed %d seen %d, %d dead\n", told.place(s.cell).c_str(), s.planes, s.tons, s.harm, s.claimed, s.seen, s.dead);
    check(!told.bombings.empty(), "works were bombed", double(told.bombings.size()));
    check(back > 0 && back < int(told.bombings.size()), "and the enemy has answered in kind", back);
    check(dead > 20, "people of the towns were killed, and counted", dead);
    for (auto& f : told.sea.fleets) if (f.order.what != navy::Charge::None) printf("      %s: convoys %d, missed %d, merchants %d, warships %d, lost %d, stopped %d\n", f.name.c_str(), f.count.convoys, f.count.missed, f.count.merchants, f.count.warships, f.count.lost, f.count.stopped);
    printf("%s\n", failed ? "OFF" : "all well");
    return failed != 0;
}
