// Who attacks in a war that nobody has written plans for. On the real map, from the start of 1936: whoever marches into another country takes land
// there within ten days, whichever country it is; whoever declares war for another's sake stays where it is. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-100s %.0f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
}

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto id = [](const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    auto taken = [](const Campaign& c, uint8_t by, uint8_t of) { int n = 0; for (int q : c.ground->landCells) n += c.law[size_t(q)] == of && c.owner[size_t(q)] == by; return n; };
    auto attacking = [](const Campaign& c, uint8_t n) { int k = 0; for (auto& q : c.hqs) k += q.nation == n && q.stance == Stance::Attack; return k; };
    auto begin = [&](const char* start) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start)) printf("FAIL  %s\n", error.c_str()), exit(1);
        return c;
    };
    const Campaign peace = begin("1936-01-01");
    {   // Works stand from the year in which they were built.
        double x, y;
        auto at_ = [&](const Campaign& c, double lon, double lat) { map::project(lon, lat, x, y); return c.fort(c.ground->cellAt(x, y)); };
        const Campaign late = begin("1939-09-01");
        const int before = at_(peace, 7.35, 49.24), then = at_(late, 7.35, 49.24);
        check(before == 0 && then == 70 && at_(peace, 6.35, 49.38) == 85, "no Westwall on the Saar in January 1936, but the Maginot Line: strength in 1939", then);
        check(at_(peace, 16.95, 50.15) < 5 && at_(late, 16.95, 50.15) == 0, "Czechoslovakia has begun with its own, and in 1939 there is nobody in them", at_(peace, 16.95, 50.15));
        Campaign c = peace;
        c.cabinets = {}, c.hour = calendar::dayOf(1938, 9, 1) * 24;
        c.step(), c.hour = calendar::dayOf(1938, 9, 28) * 24 - 1, c.step();
        check(at_(c, 16.95, 50.15) >= 50 && at_(c, 7.35, 49.24) > 15 && at_(c, 7.35, 49.24) < 50, "at the end of September 1938 those are ready and the Westwall is not: strength", at_(c, 7.35, 49.24));
        Campaign d = peace;
        d.cabinets = {};
        const bool read = d.load(c.save());
        check(read && at_(d, 7.35, 49.24) == at_(c, 7.35, 49.24), "a war read from a file has the works of its day", at_(d, 7.35, 49.24));
    }
    {   // Britain called up: the regulars within four months, the Territorials not before eight, the guns against aircraft at once.
        Campaign c = peace;
        const uint8_t uk = id(c, "United Kingdom");
        c.callUp(uk, 9);
        int regular = 0, early = 0, gunners = 0;
        for (auto& u : c.units) if (u.nation == uk && !u.gone_()) {
            const int days = (u.ready - c.hour) / 24;
            const std::string& kind = c.types[size_t(u.type)].id;
            if (kind.rfind("British territorial", 0) == 0) early += days < 240;
            else if (kind.rfind("British anti-aircraft", 0) == 0) gunners += days <= 3;
            else regular = std::max(regular, days);
        }
        check(regular <= 120 && !early && gunners == 1, "Britain called up in 1936: days until the last regulars are ready, and no Territorial division before eight months", regular);
    }
    for (auto [a, b] : {std::pair{"Germany", "Poland"}, {"Germany", "Czechoslovakia"}, {"Italy", "Yugoslavia"}, {"Soviet Union", "Poland"}, {"Hungary", "Czechoslovakia"}}) {
        Campaign c = peace;
        c.cabinets = {};                                        // only the staffs: no government gives way or comes in
        const uint8_t by = id(c, a), him = id(c, b);
        const std::string names = std::string(a) + " against " + b + ": ";
        int alone = 0;
        for (auto& u : c.units) if (u.nation == by && !u.gone_() && u.start >= 9000) { bool led = false; for (int h = u.hq; h >= 0; h = c.hqs[size_t(h)].parent) led |= c.hqs[size_t(h)].level <= 2; alone += !led; }
        c.callUp(by, 9), c.callUp(him, 9);
        Turn t;
        t.hour = (c.hour / 24 + 30) * 24, t.nation = by, t.against = him, t.what = Turn::Enter, t.text = "Attacks", t.choice = 1;        // decided, also where the player would be asked
        c.timeline.push_back(t);
        for (int h = 0; h < 30 * 24; ++h) c.step();
        const Assembly ready = c.assembly(1ull << him, c.hour + 24, by);
        for (int h = 0; h < 24 && !c.enemies(by, him); ++h) c.step();
        for (int h = 0; h < 10 * 24; ++h) c.step();
        int over = 0;
        for (auto& u : c.units) over += u.nation == by && u.inField() && c.law[size_t(u.cell)] == him;
        if (std::getenv("WW2_FIGHTS")) printf("      %sdivisions without an army %d; at the border %d of %d; %d staffs attack; dead %d and %d; back %d\n", names.c_str(), alone, ready.there, ready.wanted, attacking(c, by), c.nations[by].dead, c.nations[him].dead, taken(c, him, by));
        check(c.enemies(by, him) && taken(c, by, him) >= 10 && over > 0, names + "squares taken in ten days", taken(c, by, him));
        check(!attacking(c, him), names + "and the other defends", attacking(c, him));
    }
    {   // Out of the blue: nobody has been called up on either side. The war does it, and after some weeks the attacker is in the other's land.
        Campaign c = peace;
        c.cabinets = {};
        const uint8_t by = id(c, "Germany"), him = id(c, "Austria");
        c.declare(by, him);
        for (int h = 0; h < 40 * 24; ++h) c.step();
        int barracks = 0, all = 0;
        for (auto& u : c.units) if (u.nation == by && !u.gone_()) ++all, barracks += u.state == State::Mobilising;
        check(c.enemies(by, him) && taken(c, by, him) >= 10, "Germany against Austria without a day's preparation: squares taken in forty days", taken(c, by, him));
        check(barracks * 4 < all, "and most of its divisions have left their barracks: those that have not", barracks);
    }
    {   // For another's sake: it is war, and nobody crosses.
        Campaign c = peace;
        c.cabinets = {};
        const uint8_t fr = id(c, "France"), de = id(c, "Germany");
        c.callUp(fr, 9), c.callUp(de, 9);
        Turn t;
        t.hour = c.hour + 24 * 20, t.nation = fr, t.against = de, t.what = Turn::War, t.text = "Declares war on Germany", t.choice = 1;
        c.timeline.push_back(t);
        for (int h = 0; h < 40 * 24; ++h) c.step();
        check(c.enemies(fr, de) && !attacking(c, fr) && !attacking(c, de) && !taken(c, fr, de) && !taken(c, de, fr), "France declares war on Germany for another's sake, 1936: squares that change hands in twenty days", taken(c, fr, de) + taken(c, de, fr));
        Campaign w = begin("1939-09-01");
        const uint8_t f = id(w, "France"), g = id(w, "Germany");
        for (int h = 0; h < 20 * 24; ++h) w.step();
        check(w.enemies(f, g) && !attacking(w, f) && taken(w, f, g) <= 4, "France in 1939 goes to the Westwall and no farther: squares", taken(w, f, g));
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
