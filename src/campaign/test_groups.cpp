// Armies of his own (groups.cpp): formed of divisions and whole corps, in peace and in war, before and after a call-up; joined by others; a new staff is slow for five days;
// what is left without a division has no order any more; saved in the middle; dissolved, everybody is where he was. Needs the map: WW2_DATA.
//   test_groups                         the rules
//   test_groups --spear [SEEDS [FROM [ONLY]]]         Germany 1939: the fast divisions in one army of his against the armies as they were, both sent straight for Warsaw
//   test_groups --reserve [SEEDS [FROM]]       Poland 1939: every fifth division in an army of his own behind the front, against the armies as they were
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
void check(bool ok, const std::string& what, double got) { printf("%s  %-118s %.0f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
int staff(const Campaign& c, const std::string& name) { for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].name.rfind(name, 0) == 0) return int(h); return -1; }
std::vector<int> below(const Campaign& c, int h) { std::vector<int> v; for (size_t i = 0; i < c.units.size(); ++i) if (c.movable(c.units[i])) for (int k = c.units[i].hq, n = 0; k >= 0 && n < 8; k = c.hqs[size_t(k)].parent, ++n) if (k == h) { v.push_back(int(i)); break; } return v; }
std::vector<int> corpsOf(const Campaign& c, int army) { std::vector<int> v; for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].parent == army && c.hqs[h].level == 1 && below(c, int(h)).size() > 1) v.push_back(int(h)); return v; }
void hours(Campaign& c, int n) { for (int i = 0; i < n; ++i) c.step(); }
bool again(const Campaign& c, int days) {
    Campaign a = c, b = c;
    if (!b.load(a.save()) || a.hash() != b.hash()) return false;
    hours(a, days * 24), hours(b, days * 24);
    return a.hash() == b.hash();
}
// Who is under whom, of the player's country: the same before and after?
std::vector<std::pair<int, int>> tree(const Campaign& c) { std::vector<std::pair<int, int>> v; for (auto& u : c.units) if (c.movable(u)) v.push_back({int(&u - c.units.data()), u.hq}); for (auto& q : c.hqs) if (q.nation == c.player && !q.own) v.push_back({-1 - int(&q - c.hqs.data()), q.parent}); return v; }

int differ(const Campaign& c, const std::vector<std::pair<int, int>>& was) {
    auto name = [&](int h) { return h < 0 ? std::string("nobody") : c.hqs[size_t(h)].name; };
    const auto now = tree(c);
    int wrong = 0;
    for (auto& [k, h] : was) for (auto& [m, o] : now) if (k == m && h != o) if (h < 0 || c.hqs[size_t(h)].level < 3) printf("      %s: %s, was %s\n", k < 0 ? name(-1 - k).c_str() : c.units[size_t(k)].name.c_str(), name(o).c_str(), name(h).c_str()), ++wrong;
    for (auto& u : c.units) if (u.origin >= 0) printf("      %s still has an old staff: %s, now %s\n", u.name.c_str(), name(u.origin).c_str(), name(u.hq).c_str()), ++wrong;
    return wrong;
}
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto begin = [&](const char* country, const char* start) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start, country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.waits = true;
        return c;
    };
    const std::string mode = argc > 1 ? argv[1] : "";
    const int only = argc > 4 ? atoi(argv[4]) : -1, seeds = argc > 2 ? atoi(argv[2]) : 1, base = argc > 3 ? atoi(argv[3]) : 0;
    if (mode == "--spear") {
        const Campaign first = begin("Germany", "1939-09-01");
        const uint8_t pl = id(first, "Poland");
        int warsaw = -1;
        for (auto& t : first.ground->cities) if (t.name == "Warszawa") warsaw = t.cell;
        for (int seed = base; seed < base + seeds; ++seed) for (int how = 0; how < 3; ++how) {
            // 0: every army by its staff's plan. 1: the fast divisions of the south in one army, straight for Warsaw. 2: the same divisions where they were, and 10th Army straight for Warsaw.
            Campaign c = first;
            c.seed = first.seed + uint64_t(seed);
            std::vector<int> fast;
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; c.movable(u) && u.state == State::Ready && c.types[size_t(u.type)].motorised) for (int h = u.hq, n = 0; h >= 0 && n < 8; h = c.hqs[size_t(h)].parent, ++n) if (h == staff(c, "10th Army") || h == staff(c, "8th Army") || h == staff(c, "14th Army")) fast.push_back(int(i));
            for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2) c.trust(int(h));
            int spear = how == 1 ? c.found(fast, "Panzer Group") : how == 2 ? staff(c, "10th Army") : -1;
            Directive d;
            d.stance = Stance::Attack, d.objective = warsaw;
            if (spear >= 0) c.direct(spear, d);
            int there = -1, fell = -1, end = -1, near = 999;
            std::string way;
            for (int n = 0; n < 32 * 24; ++n) {
                c.step();
                if (spear >= 0) c.goOn(spear);
                for (int i : fast) if (const Unit& u = c.units[size_t(i)]; u.inField()) near = std::min(near, c.ground->apart(u.cell, warsaw));
                if (there < 0 && near <= 2) there = n / 24 + 1;
                if (fell < 0 && c.owner[size_t(warsaw)] != pl) fell = n / 24 + 1;
                if (end < 0 && c.nations[pl].fallen) end = n / 24 + 1;
                if (n % 24 == 23 && n < 9 * 24) {               // each evening: the first of them and the middle one, km from Warsaw; how many attack, march, and are held up
                    std::vector<int> d;
                    int fights = 0, stuck = 0, moves = 0;
                    for (int i : fast) if (const Unit& u = c.units[size_t(i)]; u.inField()) d.push_back(c.ground->apart(u.cell, warsaw) * 8), fights += u.assault >= 0, stuck += u.reason != Reason::None, moves += u.next >= 0;
                    std::sort(d.begin(), d.end());
                    way += " " + (d.empty() ? std::string("-") : std::to_string(d[0]) + "/" + std::to_string(d[d.size() / 2])) + "(" + std::to_string(fights) + "a" + std::to_string(moves) + "m" + std::to_string(stuck) + "h)";
                }
            }
            int men = 0, start = 0;
            for (int i : fast) men += c.units[size_t(i)].gone_() ? 0 : c.units[size_t(i)].men, start += c.units[size_t(i)].start;
            printf("seed %d %-24s fast %zu, before Warsaw day %d, Warsaw day %d, Poland's end day %d, German dead and wounded %d, tanks %d, men left of the fast %d %%, prisoners %d; each evening, first/middle km from Warsaw (attack, move, held up):%s\n", seed, how == 0 ? "staffs' plans" : how == 1 ? "fast ones in one army" : "10th Army for Warsaw", fast.size(), there, fell, end, c.nations[c.player].dead, c.nations[c.player].tanksLost, men * 100 / std::max(1, start), c.nations[pl].prisoners, way.c_str()), fflush(stdout);
        }
        return 0;
    }

    if (mode == "--west") {                                     // France until 5 October 1940: its armies by their staffs' plans, and a reserve army of his own at Reims
        const Campaign first = begin("France", "1939-09-01");
        const uint8_t de = id(first, "Germany"), fr = first.player;
        int reims = -1, paris = -1;
        for (auto& t : first.ground->cities) { if (t.name == "Reims") reims = t.cell; if (t.name == "Paris") paris = t.cell; }
        for (int seed = base; seed < base + seeds; ++seed) for (int how = 0; how < 3; ++how) {
            if (only >= 0 && how != only) continue;
            Campaign c = first;
            c.seed = first.seed + uint64_t(seed);
            for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == fr && c.hqs[h].level == 2) c.trust(int(h));
            int army = -1, many = 0, came = -1, end = -1, city = -1, lost = 0, there = -1;
            for (int n = 0; n < 400 * 24 && end < 0 && !(came >= 0 && n > (came + 60) * 24); ++n) {
                c.step();
                if (c.pool().size()) c.give(c.pool(), -1);
                if (n == 200 * 24 && how) {                // March: of every army one division in five that has no enemy near
                    std::vector<int> mine;
                    for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == fr && c.hqs[h].level == 2) { const auto all = below(c, int(h)); int k = 0; for (int i : all) if (const Unit& u = c.units[size_t(i)]; k * 5 < int(all.size()) && u.state == State::Ready && !c.hostileNear(u.cell, fr) && u.start > 9000) mine.push_back(i), ++k; }
                    army = c.found(mine, "Reserve Army"), many = int(mine.size());
                    Directive d;
                    d.stance = Stance::Hold, d.line = {c.ground->step(c.ground->step(c.ground->step(reims, 4), 4), 4), c.ground->step(c.ground->step(c.ground->step(reims, 0), 0), 0)};
                    if (!c.direct(army, d)) printf("not told\n");
                }
                for (auto& u : c.units) if (there < 0 && u.nation == de && u.inField() && c.ground->apart(u.cell, paris) <= 2) there = n / 24;
                if (city < 0 && c.owner[size_t(paris)] == de) city = n / 24;
                if (came < 0) for (auto& u : c.units) if (u.nation == de && u.inField() && c.law[size_t(u.cell)] == fr) { came = n / 24; break; }
                if (c.nations[fr].fallen) end = n / 24;
                if (how == 2 && came >= 0 && army >= 0 && (n - came * 24) % 48 == 47) {      // led by somebody who looks: every second day a line across the way of the foremost German to Paris
                    int foremost = -1;
                    for (auto& u : c.units) if (u.nation == de && u.inField() && c.law[size_t(u.cell)] == fr && (foremost < 0 || c.ground->metres(u.cell, paris) < c.ground->metres(foremost, paris))) foremost = u.cell;
                    const Ground& g = *c.ground;
                    if (foremost >= 0 && g.apart(foremost, paris) > 4) {
                        const double dx = g.x(paris) - g.x(foremost), dy = g.y(paris) - g.y(foremost), l = std::hypot(dx, dy), mx = g.x(foremost) + dx / l * std::min(5.0, l / 2), my = g.y(foremost) + dy / l * std::min(5.0, l / 2);
                        Directive d;
                        d.stance = Stance::Hold, d.line = {int(my + dx / l * 5) * g.w + int(mx - dy / l * 5), int(my - dx / l * 5) * g.w + int(mx + dy / l * 5)};
                        c.direct(army, d);
                    }
                }
            }
            int men = 0;
            for (auto& u : c.units) if (u.nation == fr && !u.gone_()) men += u.men;
            for (int q : c.ground->landCells) lost += c.law[size_t(q)] == fr && c.owner[size_t(q)] == de;
            printf("seed %d %-26s %d divisions; Germans in France %s; days from then: before Paris %d, in it %d, France's end %d; two months later %d squares of France lost, French men left %d, German dead and wounded %d, tanks %d\n", seed, how == 1 ? "a reserve army at Reims" : how ? "and sent to the breach" : "staffs' plans", many, came < 0 ? "never" : dateOf(first.hour / 24 + came).c_str(), there < 0 ? -1 : there - came, city < 0 ? -1 : city - came, end < 0 ? -1 : end - came, lost, men, c.nations[de].dead, c.nations[de].tanksLost), fflush(stdout);
        }
        return 0;
    }
    if (mode == "--reserve") {
        const Campaign first = begin("Poland", "1939-09-01");
        const uint8_t de = id(first, "Germany");
        auto town = [&](std::initializer_list<const char*> names) { for (auto n : names) for (auto& t : first.ground->cities) if (t.name == n) return int(t.cell); printf("no such town: %s\n", *names.begin()); return -1; };
        const int warsaw = town({"Warszawa"}), from = town({"Cz\u0119stochowa", "Czestochowa"}), to = town({"Wielu\u0144", "Wielun", "Kalisz"});
        const int poznan = staff(first, "Army Pozna");
        for (int seed = base; seed < base + seeds; ++seed) for (int how = 0; how < 4; ++how) {
            // 3: that army of his own holds a line 50 km south-west of Warsaw. 0: every army by its staff's plan. 1: Army Poznan's divisions but two in an army of his own, which holds the front where 10th Army comes, Czestochowa to Wielun. 2: the same divisions stay with it, and the whole of Army Poznan is told to.
            Campaign c = first;
            c.seed = first.seed + uint64_t(seed);
            for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2) c.trust(int(h));
            auto mine = below(c, poznan);
            if (mine.size() > 3) mine.resize(mine.size() - 2);
            const int army = how == 1 || how == 3 ? c.found(mine, "Operational Group") : how == 2 ? poznan : -1;
            Directive d;
            d.stance = Stance::Hold, d.against = 1ull << de;
            double a = 1e18, b = 1e18;
            for (auto& p : c.border(c.player, d.against).pieces) for (int32_t q : p) { if (const double m = c.ground->metres(q, from); m < a) a = m, d.from = q; if (const double m = c.ground->metres(q, to); m < b) b = m, d.to = q; }
            if (how == 3) {
                d.against = 0, d.from = d.to = -1;
                auto go = [&](int q, int way, int n) { while (n-- > 0) q = c.ground->step(q, way); return q; };
                const int m = go(warsaw, 5, 6);
                d.line = {go(m, 3, 4), go(m, 7, 4)};
            }
            bool told = army < 0 || bool(c.direct(army, d));
            int fell = -1, end = -1, men14 = 0, land14 = 0, near14 = 999, there = -1;
            for (int n = 0; n < 35 * 24; ++n) {
                c.step();
                if (fell < 0 && c.owner[size_t(warsaw)] == de) fell = n / 24 + 1;
                if (end < 0 && c.nations[c.player].fallen) end = n / 24 + 1;
                int near = 999;
                for (auto& u : c.units) if (u.nation == de && u.inField() && u.state == State::Ready) near = std::min(near, c.ground->apart(u.cell, warsaw));
                if (there < 0 && near <= 2) there = n / 24 + 1;
                if (n == 14 * 24) { near14 = near; for (auto& u : c.units) if (u.nation == c.player && !u.gone_()) men14 += u.men; for (int q : c.ground->landCells) land14 += c.owner[size_t(q)] == c.player; }
            }
            printf("seed %d %-26s told %d, %zu divisions; Germans before Warsaw day %d, Warsaw falls day %d, end day %d; after 14 days %d men, %d squares, Germans %d km from Warsaw; German dead and wounded %d, tanks %d\n", seed, how == 0 ? "staffs' plans" : how == 1 ? "his own at the border" : how == 3 ? "his own before Warsaw" : "Army Poznan sent there", told, mine.size(), there, fell, end, men14, land14, near14 * 8, c.nations[de].dead, c.nations[de].tanksLost), fflush(stdout);
        }
        return 0;
    }

    // ---- Germany, the eve of the war: a whole corps and one division of another
    {
        const Campaign first = begin("Germany", "1939-09-01");
        const int tenth = staff(first, "10th Army");
        const auto corps = corpsOf(first, tenth);
        check(tenth >= 0 && corps.size() >= 2, "10th Army has corps of several divisions", double(corps.size()));
        int whole = corps[0];
        auto guns = [&](const Campaign& c, int h) { int n = 0; for (auto& t : c.troops) n += t.hq == h && t.men > 0; return n; };
        for (int h : corps) if (guns(first, h) > guns(first, whole)) whole = h;
        const int other = corps[0] == whole ? corps[1] : corps[0];
        std::vector<int> mine = below(first, whole);
        const size_t many = mine.size();
        mine.push_back(below(first, other)[0]);
        Campaign c = first;
        const auto was = tree(c);
        const auto r = c.considerGroup(mine);
        check(bool(r) && r.corps == std::vector<int>{whole} && r.whole.size() == many && r.divisions.size() == 1 && r.brings > 0, "a whole corps brings its battalions: so many", r.brings);
        check(c.hash() == first.hash(), "asking changes nothing", 1);
        check(!c.considerGroup(mine, other) && !c.join(mine, other), "nobody is put under a corps that has an army: no staff can come to stand above itself", 1);
        const int army = c.found(mine, "Group Test");
        check(army >= 0 && c.hqs[size_t(whole)].parent == army && c.units[size_t(mine.back())].hq == army && c.units[size_t(mine.back())].origin == other && below(c, army).size() == mine.size(), "the new army has them: divisions", double(below(c, army).size()));
        check(c.hqs[size_t(army)].parent == c.hqs[size_t(tenth)].parent && c.hqs[size_t(tenth)].parent >= 0, "and belongs to the army group they all come from", c.hqs[size_t(army)].parent);
        bool lent = false;
        for (auto& t : c.troops) if (t.hq == other && t.with == mine.back()) lent = true;
        check(!lent, "guns of the corps it left do not go with a single division", lent);
        Directive d;
        d.stance = Stance::Attack;
        for (auto& t : c.ground->cities) if (t.name == "Radom") d.objective = t.cell;
        const int slow = c.consider(army, d).arrives, usual = c.consider(tenth, d).arrives;
        check(slow == 2 * usual, "the order of a new staff takes twice as long: hours", slow);
        Campaign late = c;
        late.hour = late.hqs[size_t(army)].settled;
        check(late.consider(army, d).arrives == usual, "and after five days as long as any other", late.consider(army, d).arrives);
        c.direct(army, d);
        check(again(c, 6), "saved at once, read and gone on with for six days: the same war", 1);
        hours(c, 6 * 24);
        int fought = 0, own = 0;
        for (int i : mine) fought += c.owner[size_t(c.units[size_t(i)].cell)] == c.player && c.law[size_t(c.units[size_t(i)].cell)] == id(c, "Poland");
        for (auto& t : c.troops) own += t.hq == whole && t.with >= 0 && std::find(mine.begin(), mine.end(), t.with) != mine.end();
        check(fought * 2 >= int(mine.size()), "it attacks like any other army: divisions in Poland after six days", fought);
        check(own > 0, "and the battalions of its corps are with its divisions", own);
        check(again(c, 4), "saved in the middle of its attack: the same war", 1);
        const int back = c.dissolve(army);
        check(back >= int(below(c, whole).size()) + 1 && !differ(c, was) && c.empty(army), "dissolved, everybody is under the staff he came from: divisions", back);
        int marked = 0;
        for (auto& u : c.units) marked += u.origin >= 0;
        for (auto& q : c.hqs) marked += q.was != Hq::kNever || (q.own && (q.held || q.cell >= 0));
        check(!marked && again(c, 3), "and nothing is left of it but an empty line in the list", marked);
    }
    {   // Given to its staff: divisions that were to attack go on attacking, and their army has no legs of history's to go by.
        Campaign c = begin("Germany", "1939-09-01");
        const int tenth = staff(c, "10th Army");
        std::vector<int> mine;
        for (int i : below(c, tenth)) if (c.types[size_t(c.units[size_t(i)].type)].motorised) mine.push_back(i);
        const int army = c.found(mine, "Panzer Group");
        c.trust(army);
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2 && int(h) != army) c.trust(int(h));
        hours(c, 8 * 24);
        int in = 0;
        for (int i : mine) in += c.law[size_t(c.units[size_t(i)].cell)] == id(c, "Poland");
        check(mine.size() > 4 && in * 4 >= int(mine.size()) * 3 && c.hqs[size_t(army)].plan != Hq::Line, "by its staff's plan the new army of fast divisions attacks: of them in Poland after eight days", in);
    }
    {   // One division after another taken from an army until it has none: its order ends, nobody is sent to it, it asks nothing; and they come back.
        Campaign c = begin("Germany", "1939-09-01");
        const auto was = tree(c);
        const int eighth = staff(c, "8th Army"), tenth = staff(c, "10th Army");
        hours(c, 2);
        Directive d;
        d.stance = Stance::Attack;
        for (auto& t : c.ground->cities) if (t.name == "Lodz" || t.name == "\u0141\u00f3d\u017a") d.objective = t.cell;
        check(d.objective >= 0 && bool(c.direct(eighth, d)), "8th Army has an order", d.objective);
        hours(c, 30);
        auto mine = below(c, eighth);
        const int army = c.found({mine[0]}, "Group One");
        for (size_t k = 1; k + 1 < mine.size(); ++k) c.join({mine[k]}, army);
        check(c.hqs[size_t(eighth)].held, "as long as it has a division left it goes on with its order", 1);
        const auto r = c.considerGroup({mine.back()}, army);
        bool said = false;
        for (auto& k : r.left) said |= k.hq == eighth && k.has == 0;
        c.join({mine.back()}, army);
        const bool bare = c.empty(eighth);
        check(!bare || (said && !c.hqs[size_t(eighth)].held && !c.hqs[size_t(eighth)].runs && c.hqs[size_t(eighth)].wants == Hq::Nothing), "the last one gone, and its order is over", bare);
        check(int(below(c, army).size()) == int(mine.size()), "all are under the new one: divisions", double(below(c, army).size()));
        hours(c, 8 * 24);
        int strangers = 0, asked = 0;
        for (auto& u : c.units) strangers += c.movable(u) && c.ends(u.hq) == eighth;
        for (auto& e : c.events) asked += e.what == Event::Asks && e.hq == eighth && e.hour > c.hour - 8 * 24 + 1;
        check(strangers == 0 && (!bare || asked == 0), "nobody is sent to an army that is no more, and it asks nothing: in eight days", strangers + asked);
        check(again(c, 3), "saved like that: the same war", 1);
        // Some of them go to a third one, the rest is dissolved; and then these go home too.
        const auto now = below(c, army);
        c.join({now[0]}, tenth);
        c.dissolve(army), c.sendBack({now[0]});
        const int wrong = differ(c, was);
        check(!wrong, "sent back by way of a third army they are all at home: wrong ones", wrong);
        // The staff it came from is no more: another country's by now.
        Campaign e = c;
        const int g2 = e.found({now[0]}, "Group Two");
        e.hqs[size_t(e.units[size_t(now[0])].origin)].nation = id(e, "Slovakia");
        e.dissolve(g2);
        check(e.units[size_t(now[0])].hq >= 0 && e.hqs[size_t(e.units[size_t(now[0])].hq)].nation == e.player && !e.hqs[size_t(e.units[size_t(now[0])].hq)].own, "whose staff is no more goes to the nearest army of his country", e.units[size_t(now[0])].hq);
    }
    {   // One division taken out of a front in war: its post waits for it, and L (release) sends it back; and one whose front has moved on becomes a reserve there or has a new place.
        Campaign c = begin("France", "1939-09-01");
        const uint8_t de = id(c, "Germany");
        int army = -1;
        double best = 1e18;                                     // the one nearest to them
        for (auto& p : c.border(c.player, 1ull << de).pieces) if (c.owner[size_t(p[0])] == c.player) for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level == 2 && c.hqs[h].cell >= 0 && below(c, int(h)).size() > 3) if (const double m = c.ground->metres(p[p.size() / 2], c.hqs[h].cell); m < best) best = m, army = int(h);
        Directive f;
        f.stance = Stance::Hold, f.against = 1ull << de;
        double a = 1e18;
        const auto pieces = c.border(c.player, f.against).pieces;
        for (auto& p : pieces) if (c.owner[size_t(p[0])] == c.player) for (size_t k = 6; k + 6 < p.size(); ++k) if (const double m = c.ground->metres(p[k], c.hqs[size_t(army)].cell); m < a) a = m, f.from = p[k - 6], f.to = p[k + 6];
        const bool held = army >= 0 && bool(c.direct(army, f));
        hours(c, 12 * 24);
        int one = -1;
        for (int i : below(c, army)) if (const Unit& u = c.units[size_t(i)]; one < 0 && u.post >= 0 && !u.spare && u.state == State::Ready && u.cell == u.post) one = i;
        check(held && one >= 0, "a French army holds its front in war, and a division is at its post", one);
        if (one >= 0) {
            const int post = c.units[size_t(one)].post;
            int to = -1;                                        // some 40 km behind it
            for (int d = 0; d < 8 && to < 0; ++d) if (int q = post; true) { for (int k = 0; k < 5 && q >= 0; ++k) q = c.ground->step(q, d); if (q >= 0 && c.ground->land[size_t(q)] && c.owner[size_t(q)] == c.player && !c.hostileNear(q, c.player) && c.consider(one, Mission::Hold, q)) to = q; }
            c.order(one, Mission::Hold, to);
            hours(c, 24);
            const Unit& u = c.units[size_t(one)];
            bool in = false;
            for (auto& p : c.front(army).parts) in |= p.unit == one;
            check(u.held && u.post == post && !in && u.target == to, "sent elsewhere by hand its post waits, and its neighbours have its stretch", u.post == post);
            check(again(c, 2), "saved like that: the same", 1);
            c.release(one);
            hours(c, 24);
            check(!u.held && (u.post == post || u.spare || u.post >= 0) && (u.target == u.post || u.nextTarget == u.post), "let go, it is on its way to its post again, or where the front is now", u.post);
        }
    }
    {   // A division that sits in its train is put under another staff: the train goes on, and it does what the new army does when it is there.
        Campaign c = begin("Germany", "1939-09-01");
        const int tenth = staff(c, "10th Army"), first = staff(c, "1st Army");
        hours(c, 3);
        int one = -1, breslau = -1;
        for (auto& t : c.ground->cities) if (t.name == "Breslau" || t.name == "Wroc\u0142aw") breslau = t.cell;
        for (int i : below(c, first)) if (one < 0 && c.units[size_t(i)].state == State::Ready && c.byRail(i, breslau)) one = i;
        for (int n = 0; n < 60 && one >= 0 && c.units[size_t(one)].state != State::OnTrain; ++n) c.step();
        const bool rides = one >= 0 && c.units[size_t(one)].state == State::OnTrain;
        c.join({one}, tenth);
        const bool still = rides && c.units[size_t(one)].state == State::OnTrain && c.units[size_t(one)].hq == tenth;
        check(still && again(c, 2), "a division in its train goes under another army and rides on; saved there it is the same", still);
        c.trust(tenth);
        hours(c, 6 * 24);
        const Unit& u = c.units[size_t(one)];
        check(u.train == Rail::None && !u.held && u.mission == Mission::Attack && c.ground->apart(u.cell, breslau) < 25, "and attacks with it when it has got off", u.cell);
    }
    {   // A reserve army put behind a weak place 200 km away goes there by rail, and is there in some days.
        Campaign c = begin("Poland", "1939-09-01");
        const int poznan = staff(c, "Army Pozna");
        hours(c, 2);
        auto mine = below(c, poznan);
        std::erase_if(mine, [&](int i) { return c.units[size_t(i)].state != State::Ready || c.hostileNear(c.units[size_t(i)].cell, c.player); });
        const int army = c.found(mine, "Reserve Army");
        int radom = -1, there = -1, rode = 0;
        for (auto& t : c.ground->cities) if (t.name == "Radom") radom = t.cell;
        Directive d;
        d.stance = Stance::Hold, d.line = {radom, c.ground->step(c.ground->step(radom, 0), 0)};
        const bool told = bool(c.direct(army, d));
        for (int n = 1; n <= 8 * 24 && there < 0; ++n) {
            c.step();
            int near = 0;
            for (int i : mine) near += c.ground->apart(c.units[size_t(i)].cell, radom) <= 5 && c.units[size_t(i)].inField(), rode += c.units[size_t(i)].state == State::OnTrain;
            if (near * 2 >= int(mine.size())) there = n;
        }
        check(told && !mine.empty() && rode > 0 && there > 0 && there <= 6 * 24, "a reserve army sent from Poznan to Radom rides, and half of it is there after hours", there);
    }
    // ---- In peace, with a front held by the army they leave and an attack prepared; then the call-up
    for (const char* who : {"France", "Germany"}) {
        Campaign c = begin(who, "1936-01-01");
        const uint8_t foe = id(c, std::string(who) == "France" ? "Germany" : "Poland");
        hours(c, 24);
        auto pieces = c.border(c.player, 1ull << foe).pieces;
        std::erase_if(pieces, [&](auto& p) { return c.owner[size_t(p.front())] != c.player; });          // our own border, and not an ally's
        std::sort(pieces.begin(), pieces.end(), [](auto& a, auto& b) { return a.size() > b.size(); });
        int army = -1;
        size_t most = 0;
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == c.player && c.hqs[h].level <= 2 && c.ends(int(h)) == int(h)) if (const size_t n = below(c, int(h)).size(); n > most) most = n, army = int(h);
        const auto was = tree(c);
        Directive f;
        f.stance = Stance::Hold, f.against = 1ull << foe, f.from = pieces[0].front(), f.to = pieces[0].back();
        const bool held = bool(c.direct(army, f));
        Directive x;
        x.stance = Stance::Attack;
        for (auto& t : c.ground->cities) if (c.law[size_t(t.cell)] == foe && (x.objective < 0 || t.people > c.ground->cities[size_t(c.ground->city[size_t(x.objective)])].people)) x.objective = t.cell;
        const bool plans = bool(c.direct(army, x));
        hours(c, 12 * 24);
        auto all = below(c, army);
        std::stable_partition(all.begin(), all.end(), [&](int i) { return c.units[size_t(i)].post >= 0; });
        std::vector<int> mine(all.begin(), all.begin() + long(all.size() / 3 + 1));
        const auto r = c.considerGroup(mine);
        const int own = c.found(mine, "Reserve Army");
        check(held && plans && own >= 0 && c.hqs[size_t(army)].held && c.hqs[size_t(army)].prepared, std::string(who) + " 1936: a third of an army is taken out; it keeps its front and its plan: leave their places", r.lined);
        hours(c, 10 * 24);
        int posts = 0, left = 0;
        for (int i : below(c, army)) posts += c.units[size_t(i)].post >= 0;
        printf("      %s: %zu divisions, %zu taken out; of those left %d have a place\n", c.hqs[size_t(army)].name.c_str(), all.size(), mine.size(), posts);
        posts = 0;
        for (int i : mine) posts += c.units[size_t(i)].post >= 0;
        for (auto& p : c.front(army).parts) left += p.unit < 0;
        check(!posts && !left, "the line closes without them, and they have no place in it", posts + left);
        check(again(c, 10), "saved in peace: the same", 1);
        c.callUp(c.player, 9);
        hours(c, 20 * 24);
        int ready = 0;
        for (int i : mine) ready += c.units[size_t(i)].state == State::Ready && c.ends(c.units[size_t(i)].hq) == own;
        check(ready * 4 >= int(mine.size()) * 3, "called up, they have their men and are still his army's: divisions", ready);
        c.direct(own, f);
        hours(c, 10 * 24);
        posts = 0;
        for (int i : mine) posts += c.units[size_t(i)].post >= 0;
        check(posts * 4 >= int(mine.size()) * 3, "and told to, they share that front again: divisions with a place", posts);
        c.dissolve(own);
        int wrong = 0;
        const auto now = tree(c);
        for (auto& [k, h] : was) for (auto& [m, o] : now) if (k == m && h != o) ++wrong;
        check(!wrong && c.empty(own) && again(c, 5), "dissolved: everybody at home; wrong ones", wrong);
    }
    return printf("%s\n", failures ? "FAILED" : "all right"), failures ? 1 : 0;
}
