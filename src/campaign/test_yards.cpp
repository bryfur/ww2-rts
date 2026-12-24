// The yards in a real war (yards.cpp): Germany from January 1936. Untouched they change nothing; taken in hand and left alone they give every ship on her day; a ship more makes others later, one stopped hastens them; a
// class of his own is laid down, finished, and joins a fleet; the war is saved and goes on the same. Under a minute and a half.   out/test_yards
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
using namespace campaign;

static int bad = 0;
static void check(bool ok, const std::string& what) { if (!ok) ++bad, printf("NOT SO: %s\n", what.c_str()); fflush(stdout); }
static std::string date(int day) { const auto d = calendar::dateOf(day); return std::to_string(d.day) + "." + std::to_string(d.month) + "." + std::to_string(d.year); }

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-map45";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    std::vector<std::string> notes;
    Campaign c;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1936-01-01", "Germany")) return printf("%s\n", error.c_str()), 1;
    const uint8_t de = c.player;
    const auto before = c.save();
    // Every country at this start: what lies there, and that history's work fits into its yards.
    for (size_t n = 1; n < c.nations.size(); ++n) if (!c.landId(uint8_t(n)).empty()) {
        const Docks d = c.asItWas(uint8_t(n));
        int slip = 0, quay = 0, waits = 0;
        for (auto& k : d.keels) slip += k.state == Keel::OnSlip, quay += k.state == Keel::Afloat, waits += k.state == Keel::Waits;
        const auto f = c.yardsAhead(d);
        int late = 0, all = 0, worst = 0;
        for (size_t i = 0; i < d.keels.size(); ++i) if (const auto& l = c.drafting->laid[size_t(d.keels[i].row)]; l.done < arsenal::kNever) { ++all; const int off = f[i].done - l.done; if (off > 45) { ++late, worst = std::max(worst, off); if (late <= 3) printf("    %s: %s, in history %s\n", l.name.c_str(), date(f[i].done).c_str(), date(l.done).c_str()); } }
        printf("%-16s %3d on slips, %3d at the quay, %3d to come; work %lld a day; %d of %d later than in history, at worst %d days\n", c.nations[n].name.c_str(), slip, quay, waits, (long long)c.yardWork(uint8_t(n), 0), late, all, worst);
        for (size_t y = 0; y < c.drafting->yards.size(); ++y) if (const auto& q = c.drafting->yards[y]; q.nation == c.landId(uint8_t(n)) && q.id != "danzig") check(c.yardHeld(uint8_t(n), int(y)), q.name + " at " + q.town + " is in its country's hands");
        check(slip + quay > 0 && late * 12 <= all, c.nations[n].name + ": history's ships are ready about when they were");
    }
    check(c.save() == before, "to look is not to touch");
    auto on = [](Campaign& q, int days) { for (int i = 0; i < days * 24; ++i) q.step(); };
    Campaign left = c, his = c;
    // In hand, and nothing said: the same ships, on their days.
    his.repairsFirst(de, false);
    check(his.docksOf(de) && his.docks.size() == 1, "he has them in hand");
    on(left, 40), on(his, 40);
    auto ready = [&](const Campaign& q) { std::string s; for (auto& x : q.sea.ships) if (x.nation == de && x.state == navy::State::Ready && x.due >= 0) s += x.name + " "; return s; };
    const auto names = ready(left);
    printf("joined in history's war: %s\nin his: %s\n", names.c_str(), ready(his).c_str());
    // One more, a class of his own.
    Drawing a;
    a.sort = Drawing::Ship, a.nation = de, a.name = "Type 1936 test", a.waits = a.instead = 0;
    a.ship = arsenal::usual(*c.drafting, "DE", arsenal::Escort), a.floats = arsenal::vessel(*c.drafting, "DE", a.ship);
    const int arm = his.sign(a);
    check(arm >= 0, "a class is signed");
    const auto plans = his.shipPlans(de);
    const ShipPlan* mine = nullptr;
    for (auto& p : plans) if (p.arm == arm) mine = &p;
    check(mine && plans.size() > 3, "it can be laid down, and so can the others");
    const Docks& d0 = *his.docksOf(de);
    const auto was = his.yardsAhead(d0);
    const int ship = mine ? his.layDown(de, *mine, his.shipName(de, arsenal::Escort)) : -1;
    check(ship >= 0 && his.sea.ships[size_t(ship)].type == int(his.sea.book->classes.size()) - 1, "she is laid down, of his class");
    int big = -1;
    for (auto& p : plans) if (p.kind == arsenal::Battleship && big < 0) { big = his.layDown(de, p, "Hutten"); break; }
    check(big >= 0, "and a battleship");
    const auto then = his.yardsAhead(*his.docksOf(de));
    int later = 0;
    for (size_t i = 0; i < was.size(); ++i) later = std::max(later, then[i].done - was[i].done);
    printf("%s: ready on %s; the Hutten on %s; others up to %d days later\n", his.sea.ships[size_t(ship)].name.c_str(), date(then[was.size()].done).c_str(), date(then[was.size() + 1].done).c_str(), later);
    check(later > 5, "others come later for it");
    check(his.stopShip(de, big, true), "she is stopped");
    const auto again = his.yardsAhead(*his.docksOf(de));
    check(again[was.size() + 1].done < 0 && again[0].done <= then[0].done, "and the others get her hands");
    check(his.scrapShip(de, big) && his.sea.ships[size_t(big)].gone(), "and broken up");
    // Transports and landing craft in rows: they take hands from the ships, and stand there when it was foretold.
    const int before_ = his.sea.shipping(de);
    check(his.setRow(de, 1, 2, 25) && his.setRow(de, 0, 50, 10), "two transports and fifty landing craft are ordered");
    std::vector<std::pair<int, int>> rows;
    const auto rowed = his.yardsAhead(*his.docksOf(de), &rows);
    printf("transports: %s to %s; landing craft: %s to %s, after %d days of trials\n", date(rows[0].first).c_str(), date(rows[0].second).c_str(), date(rows[1].first).c_str(), date(rows[1].second).c_str(), his.rowTrials(de, 0));
    int slower = 0;
    for (size_t i = 0; i + 1 < rowed.size() && i < again.size(); ++i) slower = std::max(slower, rowed[i].done - again[i].done);
    check(slower > 5 && rows[0].second > his.hour / 24 && rows[1].second > rows[1].first, "the ships wait for them");
    // A file, and on from it.
    Campaign file = c;
    check(file.load(his.save()) && file.hash() == his.hash() && file.docks.size() == 1, "a file keeps the yards");
    Campaign none = his;
    check(none.load(before) && none.docks.empty() && none.save() == before, "an older file opens over it");
    on(his, 25), on(file, 25);
    check(file.hash() == his.hash(), "the war goes on from the file as it would have");
    // She sails.
    for (int m = 0; m < 14 && his.sea.ships[size_t(ship)].state == navy::State::Building; ++m) on(his, 30);
    const auto& s = his.sea.ships[size_t(ship)];
    printf("%s: %s on %s, squadron %s, fleet %s\n", s.name.c_str(), s.state == navy::State::Ready ? "in service" : "not ready", date(his.hour / 24).c_str(), s.squadron >= 0 ? his.sea.squadrons[size_t(s.squadron)].name.c_str() : "-", s.squadron >= 0 && his.sea.squadrons[size_t(s.squadron)].fleet >= 0 ? his.sea.fleets[size_t(his.sea.squadrons[size_t(s.squadron)].fleet)].name.c_str() : "-");
    if (his.hour / 24 < rows[0].second + 3) on(his, rows[0].second + 3 - his.hour / 24);
    const Row* t = his.rowOf(de, 1);
    check(t && t->built == 2 && !t->left && his.sea.shipping(de) == before_ + 2 * his.drafting->small[1].lift && his.hour / 24 >= rows[0].second, "the transports are there, and carry troops");
    Campaign craft = his;
    for (Docks& d : craft.docks) for (Row& r : d.rows) if (!r.kind) r.built = 40;
    craft.moored(), craft.craftLost(de, 700);
    check(craft.craftBuilt[de] == 3300 && file.load(craft.save()) && file.craftBuilt[de] == 3300 && file.sea.shipping(de) == craft.sea.shipping(de), "landing craft count, those lost do not, and a file keeps both");
    check(s.state == navy::State::Ready && s.squadron >= 0 && his.sea.squadrons[size_t(s.squadron)].fleet >= 0, "she is finished and sails with a fleet");
    if (!bad) printf("all well\n");
    return bad ? 1 : 0;
}
