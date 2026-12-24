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
    for (auto& [i, p] : was) { cell[i] = c.units[size_t(i)].cell; if (const Unit& u = c.units[size_t(i)]; cell[i] == p.first && u.state == State::Ready && u.cohesion >= 600) stood.insert(i); }
    for (int hour = 0; hour < days * 24; ++hour) {
        const size_t said = c.events.size();
        const std::vector<uint8_t> held = c.owner;              // the staff looks at the front as the hour before has left it
        std::vector<int32_t> old;
        for (auto& p : c.front(armies[0]).pieces) old.insert(old.end(), p.begin(), p.end());
        c.step();
        std::erase_if(stood, [&](int i) { const Unit& u = c.units[size_t(i)]; return u.state != State::Ready || u.cohesion < 600; });         // thrown out of it: he gathers himself a march behind and comes again
        for (auto& [i, q] : cell) if (const Unit& u = c.units[size_t(i)]; !u.gone_() && u.cell != q) { const double km = g.metres(q, u.cell) / 1000; w.marched += km, w.left += stood.count(i) ? km : 0; q = u.cell; }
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
                if (g.apart(old[before(o->second.first)], o->second.first) > 1 || g.apart(old[before(s->second.first)], s->second.first) > 1) continue;          // it had been lost already: it lies at no place of that front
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
        d.stance = Stance::Hold, d.against = Nations{id(c, "Germany")}, d.from = at(18.0, 51.6), d.to = at(19.2, 49.45);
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
        d.stance = Stance::Hold, d.against = Nations{de}, d.from = at(6.4, 49.45), d.to = at(7.62, 48.1);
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
        d.stance = Stance::Hold, d.against = Nations{pl}, d.from = at(17.9, 51.5), d.to = at(18.6, 50.6);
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
        d.stance = Stance::Hold, d.against = Nations{id(c, "Germany")}, d.from = at(18.1, 51.6), d.to = at(18.8, 50.4);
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
    // ---- An attack out of a front, strike.cpp ----------------------------------------------------------------------------
    // Two armies of a country hold a stretch for two days, then the first of them attacks.
    struct Place { const char *country, *first, *second, *goal; double x0, y0, x1, y1, x, y; int wait; };
    static const Place places[] = {{"Germany", "10th", "8th", "Kielce", 17.9, 51.5, 18.6, 50.6, 20.63, 50.87, 1}, {"France", "4th", "3rd", "Kaiserslautern", 6.4, 49.45, 7.9, 49.0, 7.77, 49.44, 8}, {"Poland", "Poznań", "Pomorze", "", 16.2, 52.3, 17.5, 53.4, 15.6, 52.4, 1}};
    auto hold = [&](const Place& p, std::vector<int>& armies) {
        Campaign c = begin(p.country);
        const uint8_t me = id(c, p.country);
        for (int i = 0; i < p.wait * 24; ++i) c.step();
        auto own = [&](const char* name) { for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].level == 2 && c.hqs[h].nation == me && c.hqs[h].name.find(name) != std::string::npos) return int(h); return 0; };
        armies = {own(p.first), own(p.second)};
        Directive d;
        d.stance = Stance::Hold, d.against = c.nations[me].foes, d.from = at(p.x0, p.y0), d.to = at(p.x1, p.y1);
        for (auto& k : c.stretch(me, d)) d.from = k.front(), d.to = k.back();
        check(line(c, armies, d), std::string(p.country) + ": two armies hold the front", 1);
        for (int i = 0; i < 48; ++i) c.step();
        return c;
    };
    auto attack = [&](Campaign& c, int h, const Place& p, Directive::Price price, int begins) {
        Directive a = c.hqs[size_t(h)].order;
        a.stance = Stance::Attack, a.objective = at(p.x, p.y), a.price = price, a.begins = begins;
        return c.direct(h, a);
    };
    auto squares = [&](const Campaign& c, uint8_t n) { int k = 0; for (int q : g.landCells) k += c.owner[size_t(q)] == n; return k; };
    static const char* const prices[] = {"careful", "steady", "at any price"};
    static const char* const ends[] = {"goes on", "goal reached", "price paid", "nothing to shoot with", "held up", "alone", "cut off", "nobody there"};
    if (only == "hours") {                                      // the same attack at once, at dawn, and three dawns later
        std::vector<int> armies;
        const Place& p = places[0];
        const Campaign first = hold(p, armies);
        const uint8_t me = id(first, p.country);
        for (const int late : {-1, 0, 3}) {
            Campaign c = first;
            for (int i = 0; i < 15; ++i) c.step();              // it is the afternoon
            const int h = armies[0], then = c.hour, begins = late < 0 ? -1 : (c.hour / 24 + 1 + late) * 24 + 5;
            attack(c, h, p, Directive::Steady, begins);
            int64_t theirs = 0;
            std::vector<int> went;
            for (int i = 0; i < 15 * 24 && !c.hqs[size_t(h)].ended; ++i) {
                if (went.empty()) went = c.goers(h);
                std::vector<std::pair<size_t, int>> faced;
                for (size_t e = 0; e < c.units.size(); ++e) if (const Unit& u = c.units[e]; u.inField() && c.enemies(me, u.nation)) for (int w : went) if (g.apart(c.units[size_t(w)].cell, u.cell) <= 2) { faced.push_back({e, u.men}); break; }
                c.step();
                for (auto [e, m] : faced) theirs += std::max(0, m - c.units[e].men);
            }
            const Hq& q = c.hqs[size_t(h)];
            printf("      %-18s %-14s %.1f days after the order, %.1f after the first shot, %d men lost, enemies near them %lld\n", late < 0 ? "at once, at 15:00" : late ? "in four days" : "at dawn", ends[q.ended], (c.hour - then) / 24.0, (c.hour - q.began) / 24.0, q.total, (long long)theirs);
        }
    }
    if (only == "prices") for (auto& p : places) {              // the same attack at each price: for the table in docs/campaign.md
        std::vector<int> armies;
        const Campaign first = hold(p, armies);
        const uint8_t me = id(first, p.country);
        for (int k = -1; k < 3; ++k) {
            Campaign c = first;
            const int h = armies[0], before = squares(c, me), then = c.hour;
            int64_t theirs = 0;                                 // men lost by enemies within 16 km of those who go: everywhere else there is a war as well
            std::vector<int> went;
            if (k >= 0) {
                Directive a = c.hqs[size_t(h)].order;
                a.stance = Stance::Attack, a.objective = at(p.x, p.y), a.price = Directive::Price(k);
                const auto s = c.sending({h}, {a})[h];
                const auto r = c.reckon(h, a, s.go);
                printf("      %zu go, %zu stay; %.0f km, %.1f km a battalion and then %.1f; reckoned %d days, %d men, %d divisions known, %.0f km to go\n", s.go.size(), s.stay.size(), s.km, s.before, s.after, r.days, r.men, r.foe, r.km);
                attack(c, h, p, Directive::Price(k), -1);
            }
            int ended = 0, at_ = 0, spent = 0, near = 999;
            for (int i = 0; i < 12 * 24; ++i) {
                if (went.empty()) went = c.goers(h);
                std::vector<std::pair<size_t, int>> faced;
                for (size_t e = 0; e < c.units.size(); ++e) if (const Unit& u = c.units[e]; u.inField() && c.enemies(me, u.nation)) for (int w : went) if (g.apart(c.units[size_t(w)].cell, u.cell) <= 2) { faced.push_back({e, u.men}); break; }
                c.step();
                for (auto [e, m] : faced) theirs += std::max(0, m - c.units[e].men);
                for (int w : went) if (c.units[size_t(w)].inField() && !ended) near = std::min(near, g.apart(c.units[size_t(w)].cell, at(p.x, p.y)));
                const Hq& q = c.hqs[size_t(h)];
                if (talk && k >= 0 && i % 12 == 11 && !q.ended) { int near = 999; std::string s; for (int u : c.goers(h)) { const Unit& v = c.units[size_t(u)]; near = std::min(near, g.apart(v.cell, at(p.x, p.y))); s += " " + std::to_string(v.cohesion / 10) + (v.assault >= 0 ? "!" : v.reason != Reason::None ? std::string("(") + words(v.reason) + ")" : ""); } printf("        %3d h, nearest %d, lost %d:%s\n", i + 1, near, q.total, s.c_str()); }
                if (q.ended && !ended) { ended = q.ended, at_ = c.hour - then, spent = q.total; if (talk) printf("        %s\n", c.events.back().text.c_str()); }
            }
            int cost = 0, men = 0;
            for (int w : went) men += c.units[size_t(w)].men;
            cost = c.hqs[size_t(h)].total;
            printf("      %-8s %-13s %-22s after %4.1f days, %3d km from it, they had lost %5d (12 days: %5d, %6d left), enemies near them in 12 days %6lld; the country's squares %+5d\n", p.country, k < 0 ? "only holds" : prices[k], k < 0 ? "" : ends[ended], at_ / 24.0, near * 8, spent, cost, men, (long long)theirs, squares(c, me) - before);
        }
    }
    if (only == "way") {                                        // what he is asked on the way: the same moment with each answer, six days more
        static const Place far[] = {{"Germany", "10th", "8th", "Radom", 17.9, 51.5, 18.6, 50.6, 21.15, 51.4, 1}, {"Germany", "14th", "10th", "Tarnów", 18.6, 50.6, 19.4, 49.4, 20.98, 50.01, 1}, {"Germany", "3rd", "4th", "Warszawa", 19.6, 53.6, 21.6, 53.5, 21.0, 52.23, 1}, {"Poland", "Łódź", "Kraków", "Oels", 18.2, 51.7, 18.8, 50.9, 17.4, 51.2, 1}};
        for (auto& p : far) {
            std::vector<int> armies;
            Campaign c = hold(p, armies);
            c.setWaits(true);
            const int h = armies[0], goal = at(p.x, p.y);
            attack(c, h, p, Directive::Steady, -1);
            int asked = 0;
            for (int i = 0; i < 14 * 24 && (c.hqs[size_t(h)].phase || c.hqs[size_t(h)].orderIn >= 0); ++i) {
                c.step();
                if (c.hqs[size_t(h)].phase != Hq::Goes || c.hqs[size_t(h)].wants == Hq::Nothing) continue;
                ++asked;
                const bool open = c.hqs[size_t(h)].wants == Hq::Chance;
                printf("      after %d h: %s\n", i, c.hqs[size_t(h)].said.c_str());
                for (const auto what : {open ? Campaign::After::Through : Campaign::After::Cover, Campaign::After::Leave}) {
                    Campaign b = c;
                    b.answer(h, what);
                    const int had = b.hqs[size_t(h)].total, before = squares(b, b.player);
                    int near = 999, hours = 0, cut = 0, broken = 0, stay = 0;
                    std::vector<int> all = under(b, h);
                    int64_t men = 0, left = 0;
                    for (int u : all) men += b.units[size_t(u)].men;
                    for (; hours < 6 * 24; ++hours) {
                        b.step();
                        if (b.hqs[size_t(h)].phase == Hq::Goes && b.hqs[size_t(h)].wants != Hq::Nothing) b.answer(h, Campaign::After::Leave);
                        for (int u : b.goers(h)) near = std::min(near, g.apart(b.units[size_t(u)].cell, goal)), cut += b.units[size_t(u)].cut >= 24;
                        if (b.hqs[size_t(h)].phase != Hq::Goes) break;
                    }
                    for (int u : all) left += b.units[size_t(u)].men, broken += b.units[size_t(u)].cohesion < 600, stay += b.units[size_t(u)].post >= 0;
                    printf("        %-22s %-13s after %4.1f days, nearest %3d km, lost by those who go %5d, by the whole army %5lld, hours cut off %3d, shaken %d, squares %+d\n", what == Campaign::After::Through ? "the fast ones through" : what == Campaign::After::Cover ? "cover it" : "as before", b.hqs[size_t(h)].phase == Hq::Goes ? "goes on" : ends[b.hqs[size_t(h)].ended], hours / 24.0, near * 8, b.hqs[size_t(h)].total - had, (long long)(men - left), cut, broken, squares(b, b.player) - before);
                }
                c.answer(h, Campaign::After::Leave);
            }
            printf("      %s to %s: asked %d times, then %s\n", p.first, p.goal, asked, ends[c.hqs[size_t(h)].ended]);
        }
    }
    if (only == "answers") for (auto& p : places) {             // it has stopped, or been stopped by the price: the same moment with each answer
        std::vector<int> armies;
        Campaign first = hold(p, armies);
        const int h = armies[0], goal = at(p.x, p.y);
        const uint8_t me = id(first, p.country);
        attack(first, h, p, Directive::Careful, -1);
        for (int i = 0; i < 20 * 24 && !first.hqs[size_t(h)].ended; ++i) first.step();
        printf("      %s\n", first.events.back().text.c_str());
        if (first.hqs[size_t(h)].ended == Hq::AtGoal || !first.hqs[size_t(h)].ended) continue;
        static const char* const words_[] = {"hold this line", "go on at any price", "rest two days", "more divisions"};
        for (int k = 0; k < 4; ++k) {
            Campaign c = first;
            const int with = int(c.more(h).size()), had = c.hqs[size_t(h)].total, squares0 = squares(c, me), then = c.hour;
            int64_t theirs = 0;
            c.answer(h, Campaign::After(k));
            const auto went = first.goers(h);
            int ended = 0, at_ = 0, near = 999;
            for (int i = 0; i < 8 * 24; ++i) {
                std::vector<std::pair<size_t, int>> faced;
                for (size_t e = 0; e < c.units.size(); ++e) if (const Unit& u = c.units[e]; u.inField() && c.enemies(me, u.nation)) for (int w : went) if (g.apart(c.units[size_t(w)].cell, u.cell) <= 2) { faced.push_back({e, u.men}); break; }
                c.step();
                for (auto [e, m] : faced) theirs += std::max(0, m - c.units[e].men);
                for (int w : went) if (c.units[size_t(w)].inField()) near = std::min(near, g.apart(c.units[size_t(w)].cell, goal));
                if (c.hqs[size_t(h)].ended && !ended) ended = c.hqs[size_t(h)].ended, at_ = c.hour - then;
            }
            int shaken = 0;
            for (int w : went) shaken += c.units[size_t(w)].cohesion;
            printf("      %-8s %-20s %-22s after %4.1f days, nearest %3d km; lost since %5d, enemies near them %5lld, the country's squares %+5d, order of those who went %d %%%s\n", p.country, words_[k], k ? ends[ended] : "", at_ / 24.0, near * 8, c.hqs[size_t(h)].total - had, (long long)theirs, squares(c, me) - squares0, shaken / std::max(1, int(went.size())) / 10, k == 3 ? (", with " + std::to_string(with) + " more").c_str() : "");
        }
    }
    if (only.empty() || only == "strike") {
        std::vector<int> armies;
        const Place& p = places[0];
        const Campaign first = hold(p, armies);
        const int h = armies[0], goal = at(p.x, p.y);
        const uint8_t me = id(first, p.country);
        Campaign c = first;
        Directive wish = c.hqs[size_t(h)].order;
        wish.stance = Stance::Attack, wish.objective = goal, wish.price = Directive::Steady;
        const auto plan = c.sending({h}, {wish})[h];
        check(!plan.go.empty() && !plan.stay.empty() && plan.after > plan.before, "who would go is said beforehand, and how thin it gets: km a battalion", plan.after);
        check(bool(attack(c, h, p, Directive::Steady, -1)), "one of them is sent to Kielce", 1);
        for (int i = 0; i < 18; ++i) c.step();
        auto went = c.goers(h);
        auto said = plan.go;
        std::sort(said.begin(), said.end()), std::sort(went.begin(), went.end());
        int posts = 0;
        for (int i : plan.stay) posts += c.units[size_t(i)].post >= 0;
        check(went == said && posts * 10 >= int(plan.stay.size()) * 9, "and those go, the others have their posts", posts);
        twice("an attack out of a front", c, 5);
        int day = 0, unowned = 0, any = 0;
        for (; day < 20 && !c.hqs[size_t(h)].ended; ++day) { unowned += watch(c, armies, 1).unowned; for (int i : went) any += c.units[size_t(i)].assault >= 0; }
        check(!unowned, "nobody's squares on the front meanwhile", unowned);
        check(c.hqs[size_t(h)].ended == Hq::AtGoal && c.painted(c.hqs[size_t(h)]) && !c.enemies(me, c.owner[size_t(goal)]), "Kielce is taken, and the army holds its front again: days", day);
        double far = 1e18;
        for (auto& k : c.front(armies[0]).pieces) for (int32_t q : k) far = std::min(far, g.metres(q, goal) / 1000);
        check(far < 80, "the front has come with it: km from Kielce", far);
        for (int i = 0; i < 48; ++i) c.step();
        int none = 0;
        for (int i : went) if (const Unit& u = c.units[size_t(i)]; u.inField() && u.train == Rail::None && u.cut < 24) none += u.post < 0 && !u.spare;
        check(!none, "and those who went have posts there: without one", none);

        c = first;                                              // the hour
        const int begins = (c.hour / 24 + 2) * 24 + 5;
        attack(c, h, p, Directive::Careful, begins);
        bool early = false;
        while (c.hour < begins) { c.step(); early |= c.hqs[size_t(h)].began >= 0 && c.hour <= begins; }
        for (int i = 0; i < 4; ++i) c.step();
        check(!early && c.hqs[size_t(h)].began == begins, "nobody attacks before the hour he has set, and then they do", c.hqs[size_t(h)].began - begins);
        for (int i = 0; i < 24; ++i) c.step();                  // Stop, and Start
        const auto where = c.goers(h);
        c.pause(h);
        for (int i = 0; i < 12; ++i) c.step();
        std::map<int, int32_t> cell;
        for (int i : where) cell[i] = c.units[size_t(i)].cell;
        twice("stopped by him", c, 2);
        for (int i = 0; i < 48; ++i) c.step();
        int moved = 0;
        for (int i : where) moved += c.units[size_t(i)].inField() && g.metres(c.units[size_t(i)].cell, goal) + 9000 < g.metres(cell[i], goal);
        check(!moved && c.hqs[size_t(h)].running.objective == goal, "stopped, they stay where they are and keep the plan: divisions that went on", moved);
        c.resume(h);
        for (int i = 0; i < 60; ++i) c.step();
        moved = 0;
        for (int i : where) moved += c.units[size_t(i)].inField() && g.metres(c.units[size_t(i)].cell, goal) + 9000 < g.metres(cell[i], goal);
        check(moved > 0 || c.hqs[size_t(h)].ended, "and started again, they go on", moved);
        {   // He lets them rest, and changes the price meanwhile: they rest all the same. Findings 261 and 268.
            Campaign b = first;
            attack(b, h, p, Directive::Careful, -1);
            for (int i = 0; i < 30 * 24 && b.hqs[size_t(h)].phase != Hq::Stands; ++i) b.step();
            b.answer(h, Campaign::After::Rest);
            const int then = b.hour;
            b.step();
            Directive o = b.hqs[size_t(h)].order;
            o.price = Directive::Any, b.direct(h, o);
            int soon = 0;
            for (int i = 0; i < 44; ++i) { b.step(); if (b.hour > then + 12) for (int k : b.goers(h)) soon += b.units[size_t(k)].mission == Mission::Attack; }
            check(!soon && b.hqs[size_t(h)].running.price == Directive::Any, "another price while they rest: they rest all the same", soon);
            for (int i = 0; i < 10; ++i) b.step();
            check(b.hqs[size_t(h)].phase == Hq::Goes, "and go on when the two days are over", b.hqs[size_t(h)].phase);
        }
        {   // Z and X signed together while the whole army is on its way. Finding 255.
            Campaign b = begin(p.country);
            b.setWaits(true);
            const int k = armies[0];
            for (int i = 0; i < 24; ++i) b.step();
            Directive o;
            o.stance = Stance::Attack, o.objective = goal, b.direct(k, o);
            for (int i = 0; i < 24; ++i) b.step();
            const size_t before = b.goers(k).size();
            Directive z = first.hqs[size_t(k)].order;
            b.direct(k, z), b.direct(k, o);
            for (int i = 0; i < 12; ++i) b.step();
            int stay = 0;
            for (int i : under(b, k)) stay += b.units[size_t(i)].post >= 0;
            check(before > 0 && b.toldOff(b.hqs[size_t(k)]) && stay > 0 && b.goers(k).size() < before, "a front and an attack out of it, signed by an army that was attacking as a whole: divisions that stay", stay);
        }
        {   // A whole army on its way, and what happens to it. Findings 345 to 348, 350 and 354.
            Campaign b = begin(p.country);
            b.setWaits(true);
            const int k = armies[0], far = at(21.0, 52.23);
            for (int i = 0; i < 24; ++i) b.step();
            Directive o;
            o.stance = Stance::Attack, o.objective = far, o.price = Directive::Steady;
            Campaign later = b;
            b.direct(k, o);
            for (int i = 0; i < 4 * 24; ++i) b.step();
            const int before = b.togo(k);
            // Two divisions from far behind come after it: they do not end it, and get off where it is.
            std::vector<std::pair<double, int>> rear;
            for (size_t i = 0; i < b.units.size(); ++i) if (const Unit& u = b.units[i]; b.movable(u) && u.inField() && u.state == State::Ready && u.train == Rail::None && !u.goes && u.men > 9000) if (const double m = g.metres(u.cell, b.hqs[size_t(k)].cell); m > 120e3 && m < 500e3) rear.push_back({m, int(i)});
            std::sort(rear.begin(), rear.end());
            std::vector<int> two;
            for (auto& [m, i] : rear) if (two.size() < 2) two.push_back(i);
            Campaign c2 = b;
            const int came = c2.join(two, k);
            int stood = -1;
            for (int i = 0; i < 3 * 24 && stood < 0; ++i) { c2.step(); if (c2.hqs[size_t(k)].phase == Hq::Stands && c2.hqs[size_t(k)].ended == Hq::Held) stood = i; }
            int with = 0;
            for (int i : two) with += c2.units[size_t(i)].goes || c2.units[size_t(i)].train != Rail::None;
            check(before > 0 && came == 2 && stood < 0 && c2.togo(k) < before && with == 2, "two divisions from the rear come after an army on its way: it goes on, squares to go", c2.togo(k));
            int nearest = 999;
            for (int i : c2.goers(k)) nearest = std::min(nearest, g.apart(c2.units[size_t(i)].cell, c2.hqs[size_t(k)].cell));
            check(nearest <= 5, "and its staff is with them: squares", nearest);
            // A corps with an order of its own takes its losses along.
            std::map<int, int> corps;
            for (int i : b.goers(k)) if (b.units[size_t(i)].hq != k) ++corps[b.units[size_t(i)].hq];
            int most = -1;
            for (auto& [h2, n] : corps) if (most < 0 || n > corps[most]) most = h2;
            Campaign c3 = b;
            c3.stay(most), c3.step();
            int64_t men = 0, lost = 0;
            for (int i : c3.goers(k)) men += c3.units[size_t(i)].men, lost += c3.units[size_t(i)].paid;
            check(most >= 0 && men > 0 && std::llabs(c3.limit(k) - c3.hqs[size_t(k)].total - (men + lost) / 10 + lost) < 50 + c3.hqs[size_t(k)].fallen, "a corps told to wait takes its losses along: those who go may still lose", c3.limit(k) - c3.hqs[size_t(k)].total);
            // Another price changes nothing else, also if he had said how many; and an answer given on the way is not for the next attack.
            b.answer(k, Campaign::After::Through);
            const int had = b.hqs[size_t(k)].total;
            Directive n = b.hqs[size_t(k)].order;
            n.price = Directive::Careful, n.many = 3, b.direct(k, n);
            for (int i = 0; i < 6; ++i) b.step();
            check(b.hqs[size_t(k)].total >= had && b.hqs[size_t(k)].through && b.hqs[size_t(k)].began < b.hour - 48, "at another price it is the same attack, with the same losses", b.hqs[size_t(k)].total);
            n.objective = goal, b.direct(k, n);
            for (int i = 0; i < 8; ++i) b.step();
            check(b.striking(b.hqs[size_t(k)]) && !b.hqs[size_t(k)].through && b.hqs[size_t(k)].total < std::max(1, had), "another goal is another attack: nothing of the old one is left", b.hqs[size_t(k)].total);
            // Others take the town before it has set out.
            o.begins = later.hour + 80, later.direct(k, o);
            for (int i = 0; i < 10; ++i) later.step();
            later.owner[size_t(far)] = me;
            for (int i = 0; i < 3; ++i) later.step();
            check(!later.hqs[size_t(k)].phase && later.hqs[size_t(k)].said.find("before") != std::string::npos && later.hqs[size_t(k)].said.find("has reached") == std::string::npos, "others have taken the town: it does not say that it has reached it", 0);
        }
        {   // Signed for later, and stopped before its hour; then peace. Finding 260.
            for (const bool stop : {false, true}) {
                Campaign b = first;
                attack(b, h, p, Directive::Steady, b.hour + 80);
                for (int i = 0; i < 10; ++i) b.step();
                if (stop) b.pause(h), b.step();
                for (auto& n : b.nations) n.foes = {};
                for (int i = 0; i < 5; ++i) b.step();
                const Hq& q = b.hqs[size_t(h)];
                check(!q.phase && q.running.stance == Stance::Hold && b.painted(q), stop ? "stopped before its hour, then peace: it holds its front" : "signed for later, then peace: it holds its front", q.phase);
            }
        }
        {   // An older war read into this one. Finding 264.
            Campaign b = first;
            const auto bytes = first.save();
            attack(b, h, p, Directive::Steady, -1);
            for (int i = 0; i < 60; ++i) b.step();
            check(b.hqs[size_t(h)].total > 0 && b.load(bytes) && b.hash() == first.hash(), "a war from before the attack, read into the one that has it, is that war", 1);
        }
        // Stopped, and the goal is taken by others: that is no question any more. And when there is nobody left to fight, no attack is left over.
        for (const bool peace : {false, true}) {
            Campaign b = first;
            attack(b, h, p, Directive::Steady, -1);
            for (int i = 0; i < 30; ++i) b.step();
            b.pause(h);
            for (int i = 0; i < 6; ++i) b.step();
            if (peace) { for (auto& n : b.nations) n.foes = {}; } else b.owner[size_t(goal)] = me;
            for (int i = 0; i < 12; ++i) b.step();
            const Hq& q = b.hqs[size_t(h)];
            int left = 0;
            for (auto& u : b.units) left += u.goes;
            check(q.running.stance == Stance::Hold && !q.phase && !left && (peace || (q.ended == Hq::AtGoal && b.events.size())), peace ? "peace, and no attack is left over: divisions that still go" : "the goal is taken by others while they stand: they hold their front", left);
        }
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
