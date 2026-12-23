// A front that armies hold while the enemy attacks it, front.cpp: the gate of docs/orders.md, step 3, in war. Two armies of Poland against Germany on 1 September 1939, and
// two of France against Germany, with three German armies sent at them. Whatever happens: every square of the front has one who answers for it or the staff says where the hole
// is, a post changes for the reasons of section 4 only, nobody crosses his neighbours, and a war saved in the middle goes on the same. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
bool talk = false;
void check(bool ok, const std::string& what, double got) { printf("%s  %-120s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }

struct Watch {
    int allowed = 0, wrong = 0, in = 0, crossed = 0, holes = 0, silent = 0, unowned = 0, looks = 0, sideways = 0;
    double posts = 0, manned = 0, squares = 0, thin = 0, marched = 0, left = 0, days = 0;                  // left: marched by those who stood at their posts when it began
};
double share(const Watch& w) { return 100 * w.manned / std::max(1.0, w.squares); }
std::vector<int> under(const Campaign& a, int h) { std::vector<int> v; for (size_t i = 0; i < a.units.size(); ++i) if (!a.units[i].gone_()) for (int k = a.units[i].hq; k >= 0; k = a.hqs[size_t(k)].parent) if (k == h) { v.push_back(int(i)); break; } return v; }
bool moves(const Campaign& c, int i) { const Type& t = c.types[size_t(c.units[size_t(i)].type)]; return t.kind != Type::Fortress && !t.local; }

// The squares round the front, for whoever wants to see it: `.` ours, `#` theirs, `*` the front, a figure our divisions there, a letter theirs, `r` a reserve.
void sketch(const Campaign& c, const FrontView& v, uint8_t me, int more) {
    const Ground& g = *c.ground;
    int x0 = 1 << 30, y0 = x0, x1 = 0, y1 = 0;
    std::set<int32_t> on;
    for (auto& p : v.pieces) for (int32_t q : p) on.insert(q), x0 = std::min(x0, g.x(q)), x1 = std::max(x1, g.x(q)), y0 = std::min(y0, g.y(q)), y1 = std::max(y1, g.y(q));
    for (int y = std::min(g.h - 1, y1 + more); y >= std::max(0, y0 - more); --y) {
        std::string s;
        for (int x = std::max(0, x0 - more); x <= std::min(g.w - 1, x1 + more); ++x) {
            const int q = y * g.w + x;
            int ours = 0, theirs = 0;
            for (int i : c.at(q)) if (const Unit& u = c.units[size_t(i)]; c.friends(me, u.nation)) ours += u.inField(); else theirs += c.enemies(me, u.nation);
            s += theirs ? char('A' + std::min(theirs, 26) - 1) : ours ? char('0' + std::min(ours, 9)) : !g.land[size_t(q)] ? '~' : on.count(q) ? '*' : c.friends(me, c.owner[size_t(q)]) ? '.' : c.enemies(me, c.owner[size_t(q)]) ? '#' : ' ';
        }
        printf("        %s\n", s.c_str());
    }
}

// Runs on for so many days and looks at every step.
Watch watch(Campaign& c, const std::vector<int>& armies, int days, const Directive* staffs = nullptr) {
    const Ground& g = *c.ground;
    Watch w;
    std::map<int, std::pair<int32_t, bool>> was;
    std::map<int, int32_t> cell;
    auto note = [&](std::map<int, std::pair<int32_t, bool>>& m) { m.clear(); for (int h : armies) for (int i : under(c, h)) if (moves(c, i)) m[i] = {c.units[size_t(i)].post, c.units[size_t(i)].spare}; };
    note(was);
    std::set<int> stood;
    for (auto& [i, p] : was) { cell[i] = c.units[size_t(i)].cell; if (cell[i] == p.first) stood.insert(i); }
    for (int hour = 0; hour < days * 24; ++hour) {
        const size_t said = c.events.size();
        const std::vector<uint8_t> held = c.owner;              // the staff looks at the front as the hour before has left it
        std::vector<int32_t> old;
        for (auto& p : c.front(armies[0]).pieces) old.insert(old.end(), p.begin(), p.end());
        c.step();
        for (auto& [i, q] : cell) if (const Unit& u = c.units[size_t(i)]; !u.gone_() && u.cell != q) { const double km = g.metres(q, u.cell) / 1000; w.marched += km, w.left += stood.count(i) ? km : 0, q = u.cell; }
        std::map<int, std::pair<int32_t, bool>> now;
        note(now);
        for (auto& [i, p] : now) if (!cell.count(i)) cell[i] = c.units[size_t(i)].cell;
        FrontView v = c.front(armies[0]);
        if (staffs) v.pieces = c.stretch(c.hqs[size_t(armies[0])].nation, *staffs);           // nobody has painted anything: the same border under their own staffs
        std::vector<int32_t> line;
        for (auto& p : v.pieces) line.insert(line.end(), p.begin(), p.end());
        if (line.empty()) { was = now; continue; }
        auto nearest = [&](const std::vector<int32_t>& l, int32_t q) { double m = 1e18; size_t at = 0; for (size_t k = 0; k < l.size(); ++k) if (const double d = g.metres(l[k], q); d < m) m = d, at = k; return at; };
        auto near = [&](int32_t q) { return nearest(line, q); };
        auto before = [&](int32_t q) { return nearest(old, q); };
        for (auto& [i, p] : now) {
            const auto o = was.find(i);
            if (o == was.end() || o->second.first == p.first || o->second.first < 0) continue;
            const Unit& u = c.units[size_t(i)];
            const auto [q, spare] = o->second;
            if (spare) { p.second ? void() : void(++w.in); continue; }
            if (p.first < 0) { ++w.allowed; continue; }
            // Out of the line, or the front has gone from there: more than a square, or the enemy has it.
            const int off = g.apart(q, line[near(q)]);
            int then = 99;
            for (int32_t k : old) then = std::min(then, g.apart(k, q));
            const bool may = !c.friends(u.nation, c.owner[size_t(q)]) || !c.friends(u.nation, held[size_t(q)]) || off > 1 || then > 1;
            may ? ++w.allowed : ++w.wrong;
            if (!p.second && g.apart(q, p.first) > std::min(off, then) + 7) ++w.sideways;
            if (talk && (!may || g.apart(q, p.first) > 6)) printf("      day %d hour %d %s: post moved %d squares, was %d off, state %d, men %d of %d, %s to %s\n", hour / 24 + 1, c.hour % 24, u.name.c_str(), g.apart(q, p.first), off, int(u.state), u.men, u.start, c.place(q).c_str(), c.place(p.first).c_str());
        }
        // Who stood left of whom still does, where both had a post before and have one now: then along the front of that hour, now along this one. A post that was lost has no
        // place on the front that has folded round it since; the nearest square of it may be on the other side of a wedge.
        if (!old.empty()) {
            std::vector<std::pair<size_t, size_t>> order;
            for (auto& [i, p] : now) if (const auto o = was.find(i); o != was.end() && o->second != p && p.first >= 0 && !p.second && o->second.first >= 0 && !o->second.second) for (auto& [j, r] : now) if (const auto s = was.find(j); j != i && s != was.end() && r.first >= 0 && !r.second && s->second.first >= 0 && !s->second.second) {
                if (g.apart(o->second.first, p.first) <= 3) continue;           // where the front has bent a step to the side is a long way along it, and he has passed nobody
                const long a = long(before(o->second.first)) - long(before(s->second.first)), b = long(near(p.first)) - long(near(r.first));
                if ((a > 1 && b < -1) || (a < -1 && b > 1)) { ++w.crossed; if (talk) printf("      day %d hour %d crossed: %s %zu to %zu (%d squares), %s %zu to %zu (%d squares)\n", hour / 24 + 1, c.hour % 24, c.units[size_t(i)].name.c_str(), before(o->second.first), near(p.first), g.apart(o->second.first, p.first), c.units[size_t(j)].name.c_str(), before(s->second.first), near(r.first), g.apart(s->second.first, r.first)); }
            }
        }
        if (c.hour % 6 == 4) {
            ++w.looks;
            for (size_t p = 0; p < v.pieces.size(); ++p) {
                std::vector<int> by(v.pieces[p].size());
                for (auto& q : v.parts) if (q.piece == int(p)) { for (int k = q.first; k <= q.last; ++k) ++by[size_t(k)]; if (q.unit < 0 && q.last >= q.first) { ++w.holes; bool told = false; for (int h : armies) told |= c.hqs[size_t(h)].objective >= 0; w.silent += !told; } else w.thin = std::max(w.thin, double(q.load)); }
                for (int n : by) w.unowned += n != 1;
            }
            for (int32_t q : line) {
                bool there = false;
                for (int y = -2; y <= 2 && !there; ++y) for (int x = -2; x <= 2 && !there; ++x) { const int a = g.x(q) + x, b = g.y(q) + y; if (a >= 0 && b >= 0 && a < g.w && b < g.h) for (int j : c.at(b * g.w + a)) there |= c.friends(c.hqs[size_t(armies[0])].nation, c.units[size_t(j)].nation) && c.units[size_t(j)].inField(); }
                w.manned += there, ++w.squares;
            }
            for (auto& [i, p] : now) if ((staffs || p.first >= 0) && c.units[size_t(i)].inField()) ++w.days, w.posts += p.first >= 0 && g.apart(c.units[size_t(i)].cell, p.first) <= 1;
        }
        if (talk && std::getenv("WW2_ONE") && c.hour % 6 == 4) for (auto& [i, p] : now) if (const Unit& u = c.units[size_t(i)]; u.name.find(std::getenv("WW2_ONE")) != std::string::npos) printf("      %3d h %s: at %d,%d post %d,%d%s target %d,%d mission %d state %d cohesion %d fatigue %d cut %d %s\n", hour, u.name.c_str(), g.x(u.cell), g.y(u.cell), u.post < 0 ? 0 : g.x(u.post), u.post < 0 ? 0 : g.y(u.post), u.spare ? " reserve" : "", u.target < 0 ? 0 : g.x(u.target), u.target < 0 ? 0 : g.y(u.target), int(u.mission), int(u.state), u.cohesion, u.fatigue, u.cut, words(u.reason));
        if (talk && std::getenv("WW2_FIGHTS") && c.hour % 24 == 4) {
            for (auto& p : v.parts) if (p.load > 6) printf("      thin: %s, squares %d to %d of piece %d, %.1f km a battalion, %.1f battalions, cohesion %d, %s\n", p.unit < 0 ? "nobody" : c.units[size_t(p.unit)].name.c_str(), p.first, p.last, p.piece, p.load, p.men, p.unit < 0 ? 0 : c.units[size_t(p.unit)].cohesion, c.place(v.pieces[size_t(p.piece)][size_t(p.first)]).c_str());
            for (auto& [i, p] : now) if (const Unit& u = c.units[size_t(i)]; p.second || u.cell != p.first) printf("      %s%s: %d squares from its post, target %d, mission %d, state %d, train %d, held %d, told %d, at %s, %s, cohesion %d\n", u.name.c_str(), p.second ? " (reserve)" : "", p.first < 0 ? -1 : g.apart(u.cell, p.first), u.target == p.first, int(u.mission), int(u.state), int(u.train), u.held, u.told, c.place(u.cell).c_str(), words(u.reason), u.cohesion);
        }
        if (talk && c.hour % 24 == 4) {
            int left = 0, spare = 0; double men = 0;
            for (auto& [i, p] : now) ++left, spare += p.second, men += c.units[size_t(i)].men;
            size_t longest = 0; for (auto& p : v.pieces) longest = std::max(longest, p.size());
            printf("      day %2d: %2d divisions, %2d in reserve, %6.0f men; front %3zu squares in %zu pieces, %.1f km a battalion; posts moved %d, wrong %d, crossed %d, reserve in %d, holes %d, manned %.0f %%\n", hour / 24 + 1, left, spare, men, line.size(), v.pieces.size(), v.need / std::max(1.0f, v.men), w.allowed, w.wrong, w.crossed, w.in, w.holes, 100 * w.manned / std::max(1.0, w.squares));
        }
        if (talk && std::getenv("WW2_SKETCH") && c.hour % 12 == 4) printf("      hour %d\n", hour), sketch(c, v, c.hqs[size_t(armies[0])].nation, 6);
        for (size_t k = said; k < c.events.size(); ++k) if (talk && c.events[k].what == Event::Front) printf("      %s\n", c.events[k].text.c_str());
        was = now;
    }
    return w;
}
void judge(const std::string& who, const Watch& w, double least = 85) {
    check(!w.unowned, who + ": squares of the front that nobody or two answer for", w.unowned);
    check(!w.wrong, who + ": posts that changed though the front was still there", w.wrong);
    check(!w.sideways, who + ": divisions sent off along the front when theirs was gone", w.sideways);
    check(!w.crossed, who + ": neighbours that changed places", w.crossed);
    check(!w.silent, who + ": holes of which nobody spoke", w.silent);
    check(share(w) >= least, who + ": of a hundred squares of the front have troops within 16 km, not fewer than " + std::to_string(int(least)), share(w));
    printf("      posts moved with the front %d, from the reserve %d; at their posts %.0f %%; thinnest %.1f km a battalion; %.0f km marched a division and day\n", w.allowed, w.in, 100 * w.posts / std::max(1.0, w.days), w.thin, w.marched / std::max(1.0, w.days / 4));
}
}

int main(int argc, char** argv) {
    std::string only;
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--talk") talk = true; else only = argv[i];
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    const Ground& g = *ground;
    auto begin = [&](const char* country) {
        Campaign c;
        std::vector<std::string> notes;
        const auto own = readGround(world, error);              // its own each time: readStart() writes the towns of its start into it
        if (!own || !readStart(findFiles(argv[0]), world, own, c, error, notes, "", country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        return c;
    };
    auto id = [](const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    auto army = [](const Campaign& c, const char* name) { for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].level == 2 && c.hqs[h].name.find(name) != std::string::npos) return int(h); printf("FAIL  no army %s\n", name), ++failures; return 0; };
    auto at = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return int32_t(g.cellAt(x, y)); };
    auto line = [&](Campaign& c, const std::vector<int>& armies, const Directive& d) { bool yes = true; for (int h : armies) { const Reply r = c.direct(h, d); yes &= bool(r); if (!r) printf("      %s: %s\n", c.hqs[size_t(h)].name.c_str(), words(r.answer)); } return yes; };
    auto twice = [&](const std::string& who, const Campaign& c, int days) {         // saved and read, and on
        Campaign a = c, b = c;
        const bool read = b.load(a.save());
        for (int i = 0; i < days * 24; ++i) a.step(), b.step();
        check(read && a.hash() == b.hash(), who + ": saved in the middle, read and gone on with: the same", 1);
    };
    if (talk) { const Campaign c = begin("Poland"); for (auto& h : c.hqs) if (h.level == 2 && (h.nation == id(c, "Poland") || h.nation == id(c, "France") || h.nation == id(c, "Germany"))) printf("      army %s (%s) at %s\n", h.name.c_str(), c.nations[h.nation].name.c_str(), c.place(h.cell).c_str()); }

    if (only == "again") {                                      // the same war twice in one process, with another one between them
        auto run = [&](const char* who) { Campaign c = begin(who); for (int d = 0; d < 6; ++d) { printf("      %s day %d %016llx\n", who, d, (unsigned long long)c.hash()); for (int i = 0; i < 24; ++i) c.step(); } return c.hash(); };
        const uint64_t a = run("Poland"), a2 = run("Poland");
        run("France");
        const uint64_t b = run("Poland");
        return check(a == a2, "twice the same", 0), check(a == b, "and after another war", 0), failures;
    }
    if (only.empty() || only == "poland") {
        Campaign c = begin("Poland");
        const std::vector<int> armies{army(c, "Kraków"), army(c, "Łódź")};
        Directive d;
        d.stance = Stance::Hold, d.against = 1ull << id(c, "Germany"), d.from = at(18.0, 51.6), d.to = at(19.2, 49.45);
        check(line(c, armies, d), "Poland: two armies take over the border from Kalisz to the Beskids", 1);
        const Watch w = watch(c, armies, 5);
        Campaign half = c;
        const Watch w2 = watch(c, armies, 5);
        Campaign own = begin("Poland");
        const Watch s = watch(own, armies, 5, &d), s2 = watch(own, armies, 5, &d);
        judge("Poland, five days", w, share(s) - 5), judge("Poland, the next five", w2, share(s2) - 5);      // about as well as their own staffs do it: one war is not a measurement
        twice("Poland", half, 5);
        printf("      under their own staffs %.0f and %.0f %% manned, %.0f and %.0f km marched\n", share(s), share(s2), s.marched / std::max(1.0, s.days / 4), s2.marched / std::max(1.0, s2.days / 4));
        int with = 0, without = 0; double men = 0, men2 = 0;
        for (int q : g.landCells) with += c.owner[size_t(q)] == id(c, "Poland"), without += own.owner[size_t(q)] == id(c, "Poland");
        for (int h : armies) { for (int i : under(c, h)) men += c.units[size_t(i)].inField() ? c.units[size_t(i)].men : 0; for (int i : under(own, h)) men2 += own.units[size_t(i)].inField() ? own.units[size_t(i)].men : 0; }
        printf("      after ten days Poland has %d squares (own staffs: %d), the two armies %.0f men (%.0f); Germans dead %lld (%lld)\n", with, without, men, men2, (long long)c.nations[id(c, "Germany")].dead, (long long)own.nations[id(c, "Germany")].dead);
    }
    if (only.empty() || only == "france") {
        Campaign c = begin("France");
        for (int i = 0; i < 30 * 24; ++i) c.step();
        const uint8_t fr = id(c, "France"), de = id(c, "Germany");
        // Two armies on the border with Germany, from the Moselle to the Rhine; then three of the enemy's are sent at them.
        std::vector<std::pair<double, int>> near;
        const int32_t saar = at(7.0, 49.2);
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == fr && c.hqs[h].level == 2) { int n = 0; double x = 0; for (int i : under(c, int(h))) if (moves(c, i)) ++n, x += g.metres(c.units[size_t(i)].cell, saar); if (n >= 5) near.push_back({x / n, int(h)}); }
        std::sort(near.begin(), near.end());
        if (near.size() < 2) return printf("FAIL  no two armies there\n"), 1;
        const std::vector<int> armies{near[0].second, near[1].second};
        printf("      %s and %s\n", c.hqs[size_t(armies[0])].name.c_str(), c.hqs[size_t(armies[1])].name.c_str());
        Campaign own = c;
        Directive d;
        d.stance = Stance::Hold, d.against = 1ull << de, d.from = at(6.4, 49.45), d.to = at(7.62, 48.1);
        check(line(c, armies, d), "France: two armies take over the border from the Moselle to Colmar on the Rhine", 1);
        for (int i = 0; i < 8 * 24; ++i) c.step();
        const Watch quiet = watch(c, armies, 12);
        judge("France, twelve quiet days at war", quiet);
        check(quiet.left < 1, "France, twelve quiet days at war: nobody who stands at his post marches, km", quiet.left);
        // The enemy: his nearest armies, by order.
        std::vector<std::pair<double, int>> foe;
        for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == de && c.hqs[h].level == 2) if (const auto v = under(c, int(h)); v.size() >= 3) { double x = 0; for (int i : v) x += g.metres(c.units[size_t(i)].cell, saar); foe.push_back({x / double(v.size()), int(h)}); }
        std::sort(foe.begin(), foe.end());
        for (int i = 0; i < 20 * 24; ++i) own.step();
        const uint8_t player = c.player;
        c.player = own.player = 0;
        const int32_t goals[3] = {at(6.18, 49.12), at(6.9, 48.75), at(7.36, 48.74)};           // Metz, Sarrebourg, Saverne
        for (size_t k = 0; k < 3 && k < foe.size(); ++k) { Directive a; a.stance = Stance::Attack, a.objective = goals[k]; own.direct(foe[k].second, a); const Reply r = c.direct(foe[k].second, a); printf("      %s attacks towards %s: %s\n", c.hqs[size_t(foe[k].second)].name.c_str(), c.place(goals[k]).c_str(), words(r.answer)); }
        c.player = own.player = player;
        const Watch w = watch(c, armies, 8), s = watch(own, armies, 8, &d), s2 = watch(own, armies, 12, &d);
        Campaign half = c;
        const Watch w2 = watch(c, armies, 12);
        judge("France attacked, eight days", w, share(s) - 5), judge("France, the next twelve", w2, share(s2) - 5);       // as in Poland: about as well
        double men = 0, men2 = 0;
        for (int h : armies) { for (int i : under(c, h)) men += c.units[size_t(i)].inField() ? c.units[size_t(i)].men : 0; for (int i : under(own, h)) men2 += own.units[size_t(i)].inField() ? own.units[size_t(i)].men : 0; }
        int with = 0, without = 0;
        for (int q : g.landCells) with += c.owner[size_t(q)] == fr, without += own.owner[size_t(q)] == fr;
        printf("      under their own staffs %.0f and %.0f %% manned; France has %d squares (own staffs: %d), the two armies %.0f men (%.0f); Germans dead %lld (%lld)\n", share(s), share(s2), with, without, men, men2, (long long)c.nations[de].dead, (long long)own.nations[de].dead);
        twice("France", half, 6);
    }
    if (only.empty() || only == "gone") {                       // Findings 125, 127 and 135.
        Campaign c = begin("Germany");
        const uint8_t de = id(c, "Germany"), pl = id(c, "Poland");
        const std::vector<int> armies{army(c, "10th"), army(c, "8th")};
        Directive d;
        d.stance = Stance::Hold, d.against = 1ull << pl, d.from = at(17.9, 51.5), d.to = at(18.6, 50.6);
        for (auto& p : c.stretch(de, d)) d.from = p.front(), d.to = p.back();
        line(c, armies, d);
        for (int i = 0; i < 48; ++i) c.step();
        std::map<int, int32_t> was;
        for (int h : armies) for (int i : under(c, h)) if (moves(c, i) && c.units[size_t(i)].inField() && c.units[size_t(i)].train == Rail::None && c.units[size_t(i)].state != State::Mobilising) was[i] = c.units[size_t(i)].cell;
        for (int q : g.landCells) if (c.owner[size_t(q)] == pl) c.owner[size_t(q)] = de;                 // France is still an enemy, 800 km away
        const size_t said = c.events.size();
        for (int i = 0; i < 6 * 24; ++i) c.step();
        int times = 0, far = 0;
        for (size_t k = said; k < c.events.size(); ++k) times += c.events[k].what == Event::Front && c.events[k].text.find("no front any more") != std::string::npos;
        for (auto [i, q] : was) if (!c.units[size_t(i)].gone_()) far = std::max(far, g.apart(c.units[size_t(i)].cell, q));
        check(times == 1 && far <= 8, "Poland is gone: they are told once, and nobody marches to the Rhine: squares", far);

        c = begin("Germany"), c.setWaits(true);                 // and where his armies wait for him, they ask
        line(c, armies, d);
        for (int i = 0; i < 48; ++i) c.step();
        const bool holds = c.hqs[size_t(armies[0])].runs;
        for (int q : g.landCells) if (c.owner[size_t(q)] == pl) c.owner[size_t(q)] = de;
        for (int i = 0; i < 24; ++i) c.step();
        int ask = 0;
        for (int h : armies) ask += c.idles(h) && c.hqs[size_t(h)].said.find("no front any more") != std::string::npos;
        check(holds && ask == 2, "where his armies wait for his orders, they ask for new ones: armies", ask);

        c = begin("Poland");                                    // an army joins a front that falls back while its order is under way
        const int a = army(c, "Łódź"), b = army(c, "Kraków");
        d = {};
        d.stance = Stance::Hold, d.against = 1ull << id(c, "Germany"), d.from = at(18.1, 51.6), d.to = at(18.8, 50.4);
        line(c, {a}, d);
        for (int i = 0; i < 30; ++i) c.step();
        int apart = 0, moved = 0;
        for (int day = 0; day < 4; ++day) {
            const Directive then = c.hqs[size_t(a)].order;
            c.direct(b, then);
            for (int i = 0; i < 24; ++i) {
                c.step();
                const Directive &x = c.hqs[size_t(a)].running, &y = c.hqs[size_t(b)].running, &z = c.hqs[size_t(b)].order;
                moved += x.from != then.from || x.to != then.to, apart += x.from != z.from || x.to != z.to || (c.hqs[size_t(b)].orderIn < 0 && (x.from != y.from || x.to != y.to));
            }
        }
        std::set<int> who;
        for (auto& p : c.front(a).parts) if (p.unit >= 0) { const auto v = under(c, b); who.insert(std::find(v.begin(), v.end(), p.unit) != v.end() ? b : a); }
        check(moved > 0 && !apart && who.size() == 2, "who joins a front has the front as it is when his order arrives: hours in which they held two", apart);
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
