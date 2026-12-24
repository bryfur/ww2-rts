// Who attacks in a war that nobody has written plans for. On the real map, from the start of 1936: whoever marches into another country takes land
// there within ten days, whichever country it is; whoever declares war for another's sake stays where it is. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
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
        const Assembly ready = c.assembly(Nations{him}, c.hour + 24, by);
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
        {   // The player is France. He orders three divisions against the enemy's outposts at the Saar on the morning of the 4th: his staff has its doubts, and they attack.
            Campaign p = begin("1939-09-01");
            const uint8_t me = id(p, "France"), him = id(p, "Germany");
            p.player = me;
            while (p.since() < 3 * 24 + 6) p.step();
            int mark = -1;
            double far = 1e18, x, y;
            map::project(7.05, 49.18, x, y);
            for (auto& u : p.units) if (u.nation == him && u.inField() && p.types[size_t(u.type)].kind != Type::Fortress) if (const double d = std::hypot(p.ground->mapX(u.cell) - x, p.ground->mapY(u.cell) - y); d < far) far = d, mark = u.cell;
            std::vector<std::pair<double, int>> near;
            for (size_t i = 0; i < p.units.size(); ++i) if (const Unit& u = p.units[i]; u.nation == me && u.state == State::Ready && u.start >= 9000 && p.types[size_t(u.type)].kind != Type::Fortress) near.push_back({p.ground->metres(u.cell, mark), int(i)});
            std::sort(near.begin(), near.end());
            std::vector<int> sent;
            int doubts = 0, promised = 0;
            for (auto& [d, i] : near) if (sent.size() < 3) if (const Reply r = p.order(i, Mission::Attack, mark)) sent.push_back(i), doubts += r.odds > 0 && r.odds < p.nations[me].boldness && r.lose > 0, promised = std::max(promised, r.arrives + r.contact);
            check(sent.size() == 3 && doubts == 3, "France, 1939, the player orders three divisions to attack at the Saar; the staff would not have done it: km", far / 1000);
            const int from = p.since();
            if (std::getenv("WW2_FIGHTS")) for (int i : sent) {
                const Reply r = p.consider(i, Mission::Attack, mark);
                printf("      %s, %.0f km from it: the order takes %d hours, until the enemy %d, the march %d over %zu squares; our strength %d %% of his, %d men there, %d lost in a day%s\n", p.units[size_t(i)].name.c_str(), p.ground->metres(p.units[size_t(i)].cell, mark) / 1000, r.arrives, r.contact, r.march, r.way.size(), r.odds, r.foe, r.lose, r.works ? ", works" : "");
            }
            int began = -1, fought = 0;
            for (int h = 0; h < 5 * 24; ++h) { p.step(); if (std::getenv("WW2_FIGHTS") && h % 6 == 5) for (int i : sent) { const Progress g = p.progress(i); const Unit& u = p.units[size_t(i)]; printf("      %5.2f %-28s %.0f km, %s %s, %d h; mission %d state %d heart %d men %d tired %d stores %d assault %d target %s\n", p.since() / 24.0 + 1, u.name.c_str(), p.ground->metres(u.cell, mark) / 1000, words(g.doing), words(g.reason), g.hours, int(u.mission), int(u.state), u.cohesion, u.men, u.fatigue, std::min(u.supply, u.ammo), u.assault >= 0, p.place(u.target).c_str()); } for (int i : sent) if (p.units[size_t(i)].assault >= 0) { if (began < 0) began = p.since(); fought |= 1 << (std::find(sent.begin(), sent.end(), i) - sent.begin()); } }
            check(began >= 0 && began - from <= promised + 6 && began < 5 * 24, "and they attack at the hour that was named, six hours later at the most: day of September", began / 24 + 1);
            check(fought == 7, "all three of them", fought);
            {   // In the middle of it he sends one of them elsewhere: it lets go, and goes there.
                Campaign s = begin("1939-09-01");
                s.player = me;
                while (s.since() < from) s.step();
                for (int i : sent) s.order(i, Mission::Attack, mark);
                int h = 0;
                while (h < 72 && s.units[size_t(sent[1])].assault < 0) s.step(), ++h;
                map::project(6.75, 49.15, x, y);                // back and to the west, ours
                const int there = p.ground->cellAt(x, y);
                double ex, ey;
                map::project(6.60, 49.42, ex, ey);              // another part of the front, on the other bank
                const int foe = p.ground->cellAt(ex, ey);
                const bool was = s.units[size_t(sent[1])].assault >= 0;
                const Reply r = s.order(sent[1], Mission::Attack, foe);
                const double begun = s.ground->metres(s.units[size_t(sent[1])].cell, foe);
                int late = 0;
                for (int k = 0; k < r.arrives - 1; ++k) s.step();
                const int until = s.units[size_t(sent[1])].assault;
                for (int k = 0; k < 40; ++k) { s.step(); late += k > 2 && s.units[size_t(sent[1])].assault == until && until >= 0; }
                check(was && r && until >= 0 && !late && s.ground->metres(s.units[size_t(sent[1])].cell, foe) < begun, "sent elsewhere in the middle of the attack: hours for which it goes on with the old one", late);
                (void)there;
            }
            {   // As Germany, an army with home guards beside its divisions: he sends the army, not them.
                Campaign s = begin("1939-09-01");
                s.player = him;
                for (int k = 0; k < 30; ++k) s.step();
                int h = -1;
                for (size_t k = 0; k < s.hqs.size(); ++k) if (s.hqs[k].nation == him && s.hqs[k].name == "3rd Army") h = int(k);
                Directive o;
                map::project(21.01, 52.23, x, y);
                o.stance = Stance::Attack, o.objective = p.ground->cellAt(x, y);
                const bool signed_ = h >= 0 && bool(s.direct(h, o));
                int guards = 0, divisions = 0;
                for (int k = 0; k < 72; ++k) { s.step(); divisions = 0; for (auto& u : s.units) if (u.nation == him && u.told) (s.types[size_t(u.type)].local ? guards : divisions) += 1; }
                const std::vector<int> mine = [&] { std::vector<int> v; for (size_t k = 0; k < s.units.size(); ++k) if (!s.units[k].gone_()) for (int q = s.units[k].hq; q >= 0; q = s.hqs[size_t(q)].parent) if (q == h) { v.push_back(int(k)); break; } return v; }();
                for (int k = 0; k < 24 * 20; ++k) s.step();
                int gone = 0;
                for (int k : mine) if (!s.units[size_t(k)].gone_()) { bool in = false; for (int q = s.units[size_t(k)].hq; q >= 0; q = s.hqs[size_t(q)].parent) in |= q == h; gone += !in; }
                check(mine.size() > 5 && !gone, "in twenty days nobody takes a division from the army he leads: taken", gone);
                check(signed_ && divisions > 3 && !guards, "3rd Army sent to Warsaw: its divisions go by his order, the frontier guards not: guards", guards);
            }
            int said = 0, silent = 0;
            for (auto& e : p.events) said += e.what == Event::Stuck && e.nation == me && e.unit >= 0 && std::count(sent.begin(), sent.end(), e.unit);
            for (int i : sent) if (const Progress g = p.progress(i); g.doing == Progress::Idle && g.reason == Reason::None) ++silent;
            check(said >= 1 && said <= 6 && !silent, "whoever has to stop says why, and says it once: messages in five days", said);
            // One that has nothing to fight with says so at once.
            Campaign q = begin("1939-09-01");
            q.player = me;
            while (q.since() < 3 * 24) q.step();
            q.units[size_t(sent[0])].ammo = 40;
            const Answer empty = q.order(sent[0], Mission::Attack, mark).answer;
            q.units[size_t(sent[0])].ammo = 1000, q.units[size_t(sent[0])].cohesion = 300;
            check(empty == Answer::Empty && q.order(sent[0], Mission::Attack, mark).answer == Answer::Worn, "a division without shells or heart refuses when it is asked", 1);
        }
        Campaign w = begin("1939-09-01");
        const uint8_t f = id(w, "France"), g = id(w, "Germany");
        for (int h = 0; h < 20 * 24; ++h) w.step();
        check(w.enemies(f, g) && !attacking(w, f) && taken(w, f, g) <= 4, "France in 1939 goes to the Westwall and no farther: squares", taken(w, f, g));
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
