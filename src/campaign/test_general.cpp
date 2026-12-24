// The general staffs (general.cpp): the border with neutral countries is covered, nobody is sent to and fro, no front is emptied, nobody goes who has the player's word, what it says to him
// and his one answer, the save; walks with orders at random. And the towns on borders. Needs the map: WW2_DATA.
//   test_general [WALKS] [DAYS] [winter|player|east|walks]     only that part: all of them together take some minutes
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>
#include <set>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-120s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
bool field(const Campaign& c, const Unit& u) { const Type& t = c.types[size_t(u.type)]; return !u.gone_() && u.state != State::Mobilising && !t.local && t.kind != Type::Fortress && u.start >= 9000; }
int where(const Unit& u) { return u.train != Rail::None || (u.mission == Mission::Withdraw && u.target >= 0) ? u.target : u.cell; }
// Divisions within 40 km of the thinnest place of a border with those countries that a railway leads to.
int thinnest(const Campaign& c, uint8_t n, const std::set<uint8_t>& with, int* cell = nullptr) {
    const Ground& g = *c.ground;
    int least = 999;
    for (int q : g.landCells) if (c.law[size_t(q)] == n) {
        bool edge = false, rail = false;
        for (int d = 0; d < 8; ++d) if (const int k = g.step(q, d); k >= 0 && g.land[size_t(k)]) edge |= with.count(c.law[size_t(k)]) > 0;
        for (int y = -3; y <= 3 && edge; ++y) for (int x = -3; x <= 3; ++x) if (const int a = g.x(q) + x, b = g.y(q) + y; a >= 0 && b >= 0 && a < g.w && b < g.h) rail |= g.rail[size_t(b * g.w + a)] && c.law[size_t(b * g.w + a)] == n;
        if (!edge || !rail) continue;
        int k = 0;
        for (auto& u : c.units) k += field(c, u) && c.friends(n, u.nation) && where(u) >= 0 && g.apart(where(u), q) <= 5;
        if (k < least) { least = k; if (cell) *cell = q; }
    }
    return least;
}
// Divisions within 40 km of any place of that border.
int along(const Campaign& c, uint8_t n, const std::set<uint8_t>& with) {
    const Ground& g = *c.ground;
    std::vector<int> edge;
    for (int q : g.landCells) if (c.law[size_t(q)] == n) for (int d = 0; d < 8; ++d) if (const int k = g.step(q, d); k >= 0 && g.land[size_t(k)] && with.count(c.law[size_t(k)])) { edge.push_back(q); break; }
    int out = 0;
    for (auto& u : c.units) if (field(c, u) && c.friends(n, u.nation) && where(u) >= 0) out += std::any_of(edge.begin(), edge.end(), [&](int q) { return g.apart(q, where(u)) <= 5; });
    return out;
}
// What the general staff of a country has done in an hour: divisions that were sent, by what it says of them.
struct Watch {
    size_t heard = 0;
    std::map<int, std::vector<int>> trips;                      // [unit]: hours
    std::vector<uint8_t> trains;
    std::vector<int32_t> hq;
    void before(const Campaign& c) { heard = c.events.size(); trains.clear(), hq.clear(); for (auto& u : c.units) trains.push_back(u.train != Rail::None || u.mission == Mission::Withdraw), hq.push_back(u.hq); }
    std::vector<int> after(const Campaign& c, uint8_t n) {
        std::vector<int> out;
        std::set<std::string> named;
        for (size_t k = heard; k < c.events.size(); ++k) { const Event& e = c.events[k]; if (e.nation != n || e.what != Event::Note) continue; for (const char* w : {" goes by rail to ", " is sent to "}) if (const auto p = e.text.find(w); p != std::string::npos) named.insert(e.text.substr(0, p)); }
        if (named.empty()) return out;
        for (size_t i = 0; i < trains.size() && i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == n && !trains[i] && (u.train != Rail::None || u.nextMission == Mission::Withdraw || u.mission == Mission::Withdraw))
            if (named.count(u.name) || (u.hq >= 0 && named.count(c.hqs[size_t(u.hq)].name))) out.push_back(int(i)), trips[int(i)].push_back(c.hour);
        return out;
    }
    int most() const { int m = 0; for (auto& [i, t] : trips) m = std::max(m, int(t.size())); return m; }
    int fro(int days = 21) const { int n = 0; for (auto& [i, t] : trips) for (size_t k = 1; k < t.size(); ++k) n += t[k] - t[k - 1] < days * 24; return n; }      // again within three weeks
};
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    auto begin = [&](const char* country, bool waits) {
        Campaign c;
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.setCalm(true), c.setWaits(waits);
        return c;
    };
    const int walks = argc > 1 ? atoi(argv[1]) : 4, days = argc > 2 ? atoi(argv[2]) : 150;
    const std::string part = argc > 3 ? argv[3] : "";
    auto on = [&](const char* p) { return part.empty() || part == p; };

    // A town lies in its own country. Tangier is an international zone smaller than a square.
    int wrong = 0;
    for (auto& t : ground->cities) if (t.country && t.name != "Tangier" && ground->home[size_t(t.cell)] != t.country) ++wrong, printf("      %s stands on a square of another country\n", t.name.c_str());
    check(!wrong, "towns whose square is another country's", wrong);
    {
        const Campaign c = begin("France", false);
        const uint8_t ch = id(c, "Switzerland");
        int basel = -1;
        for (auto& t : ground->cities) if (t.name == "Basel") basel = t.cell;
        check(basel >= 0 && c.law[size_t(basel)] == ch, "Basel is Swiss", basel);
    }

    // France led by its staffs, in the winter: somebody stands on the border with Belgium, and the works are not empty.
    if (on("winter")) {
        Campaign c = begin("France", false);
        const uint8_t fr = c.player;
        const std::set<uint8_t> low{id(c, "Belgium"), id(c, "Luxembourg")}, foe{id(c, "Germany")};
        const int first = thinnest(c, fr, low), began = along(c, fr, low);
        Watch w;
        for (int h = 0; h < 120 * 24; ++h) { w.before(c), c.step(), w.after(c, fr); }
        int cell = -1;
        const int now = thinnest(c, fr, low, &cell), works = thinnest(c, fr, foe);
        printf("      thinnest %s; %zu divisions moved\n", c.place(cell).c_str(), w.trips.size());
        const auto thin = c.thin(fr);
        printf("      thin:"); for (size_t k = 0; k < thin.size() && k < 5; ++k) printf(" %s (%d divisions, %.0f)", c.place(thin[k].cell).c_str(), thin[k].divisions, thin[k].holds); printf("\n");
        check(thin.size() >= 4 && thin[0].holds <= thin[1].holds, "thin(): stretches of the border, the thinnest first", double(thin.size()));
        const int stand = along(c, fr, low);
        check(now >= 2, "after four months divisions on the thinnest 90 km of the border with Belgium and Luxembourg, " + std::to_string(first) + " at the beginning", now);
        check(stand >= began + 15, "and along all of it, " + std::to_string(began) + " at the beginning", stand);
        check(works >= 2, "and on that with Germany", works);
        check(w.fro() == 0, "sent again within three weeks", w.fro());
        check(w.most() <= 3, "the most journeys of one division in four months", w.most());
    }

    // As a player. It moves nobody, says what it sees and whom it would send; his yes is for those, once; and any other word of his, before it or after, counts more.
    if (on("player")) {
        Campaign c = begin("France", true);
        const uint8_t fr = c.player;
        auto of = [&](const Campaign& w, int hq) { std::set<int> out; for (size_t i = 0; i < w.units.size(); ++i) for (int k = w.units[i].hq; k >= 0; k = w.hqs[size_t(k)].parent) if (k == hq) { out.insert(int(i)); break; } return out; };
        int own = 0, said = 0;
        Watch w;
        for (int h = 0; h < 60 * 24 && !said; ++h) { w.before(c), c.step(), own += int(w.after(c, fr).size()); said += c.asksLeave(); }
        check(!own, "without a word of his the general staff moves: divisions", own);
        check(said, "it says that the border is thin, and whom it would send", said);
        for (auto& e : c.events) if (e.hour == c.counsel.said && e.text.find("The General Staff") == 0) printf("      %s: %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str());
        std::set<int> named;
        std::map<int, int> armies;                              // [army]: how many of those it has named
        for (auto& m : c.counsel.moves) for (int32_t i : m.units) named.insert(i), ++armies[c.ends(c.units[size_t(i)].hq)];
        Campaign back = begin("France", false);
        back.load(c.save());
        check(back.save() == c.save() && back.asksLeave(), "saved and read it still waits for an answer", double(c.save().size()));

        // Yes: those it has named, each once.
        auto after = [&](Campaign a, int days, auto&& word, std::map<int, int>& went) { Watch v; for (int h = 0; h < days * 24; ++h) { v.before(a); word(a, h); a.step(); for (int i : v.after(a, fr)) ++went[i]; } return a; };
        const double thin = c.thin(fr)[0].holds;
        std::map<int, int> went, same;
        Campaign yes = c;
        { Watch v; v.before(yes); yes.heed(); for (int i : v.after(yes, fr)) ++went[i]; }
        back.heed(), same = went;
        yes = after(yes, 40, [](Campaign&, int) {}, went), back = after(back, 40, [](Campaign&, int) {}, same);
        int others = 0, twice = 0;
        for (auto& [i, n] : went) others += !named.count(i), twice += n > 1;
        check(int(went.size()) >= int(named.size()) / 2 && int(went.size()) >= 5, "yes: divisions that went, of " + std::to_string(named.size()) + " named", double(went.size()));
        check(!others, "and others than those named, in forty days", others);
        check(!twice, "and one of them twice", twice);
        check(yes.thin(fr)[0].holds > thin, "the thinnest place holds more than " + std::to_string(int(thin)), yes.thin(fr)[0].holds);
        check(yes.save() == back.save(), "read from the file it goes the same way", double(went.size()));

        // A word after the yes: the army that gives most is told to wait the next hour, or is given an order. Finding 378.
        const int most = std::max_element(armies.begin(), armies.end(), [](auto& a, auto& b) { return a.second < b.second; })->first;
        for (int what = 0; what < 2; ++what) {
            Campaign a = c;
            a.heed();
            const std::set<int> his = of(a, most);
            std::map<int, int> then;
            after(a, 40, [&](Campaign& k, int h) { if (h == 1) { if (what) { Directive d; d.stance = Stance::Hold; k.direct(most, d); } else k.stay(most); } }, then);
            int moved = 0, rest = 0;
            for (auto& [i, n] : then) his.count(i) ? ++moved : ++rest;
            check(!moved, std::string("an army ") + (what ? "given an order" : "told to wait") + " after his yes, " + std::to_string(armies[most]) + " of it named: divisions sent all the same", moved);
            if (armies.size() > 1) check(rest > 0, "      while those of other armies go", rest);
        }
        // Before the yes: an army that waited when he said it goes, for it was named.
        { Campaign a = c; a.stay(most); a.step(); a.heed(); std::map<int, int> then; const std::set<int> his = of(a, most); after(a, 40, [](Campaign&, int) {}, then); int moved = 0; for (auto& [i, n] : then) moved += his.count(i); check(moved > 0, "told to wait before his yes it goes with the others: divisions", moved); }

        // A corps with a word of its own under an army that is left to its staff. Finding 379.
        {
            Campaign a = c;
            int army = -1, corps = -1;
            for (size_t h = 0; h < a.hqs.size() && corps < 0; ++h) if (a.hqs[h].nation == fr && a.hqs[h].level == 1 && a.ends(int(h)) != int(h) && armies.count(a.ends(int(h))) && of(a, int(h)).size() >= 2) corps = int(h), army = a.ends(int(h));
            check(corps >= 0, "a corps of an army that is named", corps);
            const std::set<int> his = of(a, corps);
            a.trust(army);
            Directive d;
            d.stance = Stance::Hold, d.line = {a.units[size_t(*his.begin())].cell};
            a.direct(corps, d);
            std::map<int, int> then;
            after(a, 45, [&](Campaign& k, int h) { if (h == 5 * 24) k.stay(corps); }, then);
            int moved = 0, rest = 0;
            for (auto& [i, n] : then) his.count(i) ? ++moved : ++rest;
            check(!moved, "a corps he leads, and then tells to wait, its army left to its staff: divisions sent", moved);
            check(rest > 0, "      while the rest of its army is", rest);
        }
        // An enemy alone behind the front, beside an army on a course of his, and beside the same one left to its staff. Finding 380.
        for (int what = 0; what < 2; ++what) {
            Campaign a = c;
            const uint8_t de = id(a, "Germany");
            const std::set<int> his = of(a, most);
            if (what) a.trust(most); else { Hq::Option o; o.plan = Hq::Halt, o.name = "Rest and bring up supplies"; a.approve(most, o); }
            int foe = -1, cell = -1;
            for (size_t i = 0; i < a.units.size() && foe < 0; ++i) if (a.units[i].nation == de && field(a, a.units[i]) && a.units[i].state == State::Ready) foe = int(i);
            const Ground& g = *a.ground;
            // Two squares from a division of that army that is fit, with our land all round.
            for (int i : his) for (int k = 0; k < 8 && cell < 0; ++k) {
                const Unit& v = a.units[size_t(i)];
                if (!field(a, v) || v.state != State::Ready || v.train != Rail::None || v.cohesion < 750) continue;
                const int x = g.x(v.cell) + 2 * kDx[k], y = g.y(v.cell) + 2 * kDy[k], q = y * g.w + x;
                bool ok = g.land[size_t(q)] && a.law[size_t(q)] == fr && a.at(q).empty();
                for (int e = 0; e < 8 && ok; ++e) ok &= a.law[size_t((y + 5 * kDy[e]) * g.w + x + 5 * kDx[e])] == fr;
                if (ok) cell = q;
            }
            check(cell >= 0, "a place behind the front beside that army", cell);
            Unit& u = a.units[size_t(foe)];
            u.cell = u.target = cell, u.mission = Mission::Hold, u.hq = -1, u.next = -1, u.path.clear(), u.assault = -1, u.held = true, u.men /= 3;
            int told = 0;
            for (int h = 0; h < 48; ++h) { a.step(); for (int i : his) told += (a.units[size_t(i)].mission == Mission::Attack || a.units[size_t(i)].nextMission == Mission::Attack) && a.hour < a.units[size_t(i)].detached; }
            if (what) check(told > 0, "one alone behind the front: an army left to its staff deals with him, division-hours", told);
            else check(!told, "one alone behind the front, beside an army that halts by his word: division-hours of it sent at him", told);
        }
        // His next order reaches whoever has just come. Finding 381.
        {
            Campaign a = c;
            a.heed();
            int army = -1, there = 0, deaf = 0;
            for (int h = 0; h < 6 * 24 && army < 0; ++h) { a.step(); for (int i : named) if (const Unit& u = a.units[size_t(i)]; u.sent >= 0 && u.train == Rail::None && a.hour > u.sent + 24 && a.hour < u.sent + 5 * 24 && a.ends(u.hq) >= 0) army = a.ends(u.hq); }
            check(army >= 0, "a division has got there within a week", army);
            Directive d;
            d.stance = Stance::Hold;
            if (army >= 0) a.direct(army, d);
            for (int i : named) if (const Unit& u = a.units[size_t(i)]; army >= 0 && a.ends(u.hq) == army && u.sent >= 0 && u.train == Rail::None) ++there, deaf += a.hour < u.detached;
            check(there > 0 && !deaf, "an order to the army there, of " + std::to_string(there) + " that have come: divisions that do not hear it", deaf);
        }
        int again = 0;
        for (int h = 0; h < 20 * 24; ++h) { const int was = c.counsel.said; c.step(); again += c.counsel.said != was && c.counsel.said - was < 21 * 24 && !c.counsel.relief; }
        check(!again, "who does not answer is not asked again within three weeks: times", again);
    }

    // A war that never was: the Soviet Union goes to war with Germany in March 1940, with a hundred divisions in the west. Those who can be missed there go east.
    if (on("east")) {
        Campaign c = begin("France", false);
        const uint8_t de = id(c, "Germany"), su = id(c, "Soviet Union");
        for (int h = 0; h < 180 * 24; ++h) c.step();
        auto east = [&] { int k = 0; for (auto& u : c.units) if (u.nation == de && field(c, u) && where(u) >= 0) { double lon, lat; map::unproject(c.ground->mapX(where(u)), c.ground->mapY(where(u)), lon, lat); k += lon > 14; } return k; };
        const int before = east();
        c.declare(su, de);
        Watch w;
        int went = 0;
        for (int h = 0; h < 45 * 24; ++h) { w.before(c), c.step(); for (int i : w.after(c, de)) { double lon, lat; const int to = where(c.units[size_t(i)]); map::unproject(c.ground->mapX(to), c.ground->mapY(to), lon, lat); went += lon > 14; } }
        printf("      divisions in the east: %d on the first day, %d after six weeks\n", before, east());
        check(went >= 25, "the Soviet Union attacks Germany: journeys east its general staff has ordered in six weeks", went);
        check(east() >= before + 5, "divisions that stand there after them, " + std::to_string(before) + " on the first day", east());
    }

    // Walks: a player who does anything at any time. Nobody of an army with his word is sent, nobody to and fro, and a file in the middle changes nothing.
    int his = 0, fro = 0, empty = 0, differs = 0, sent = 0, most = 0;
    for (int walk = 0; walk < (on("walks") ? walks : 0); ++walk) {
        const char* const who[] = {"France", "United Kingdom", "Germany", "Poland"};
        Campaign c = begin(who[walk % 4], walk % 3 != 2);
        c.seed = uint64_t(100 + walk);
        if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
        const uint8_t me = c.player;
        std::mt19937 dice{unsigned(7 + walk)};
        auto roll = [&](int n) { return int(dice() % unsigned(n)); };
        std::map<uint8_t, Watch> eyes;
        std::vector<uint8_t> all;
        for (const char* n : {"France", "Germany", "Poland", "United Kingdom", "Soviet Union", "Italy", "Belgium"}) all.push_back(id(c, n));
        for (int h = 0; h < days * 24; ++h) {
            if (c.hour % 24 == 9 && !roll(3)) {
                std::vector<int> armies;
                for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].nation == me && (c.hqs[k].level == 2 || (c.hqs[k].level == 1 && !roll(4))) && !c.empty(int(k))) armies.push_back(int(k));
                if (!armies.empty()) {
                    const int a = armies[size_t(roll(int(armies.size())))];
                    switch (roll(7)) {
                        case 0: c.stay(a); break;
                        case 1: c.trust(a); break;
                        case 2: { Directive d; d.stance = Stance::Hold; c.direct(a, d); break; }
                        case 3: c.releaseHq(a); break;
                        case 4: { std::vector<int> some; for (size_t i = 0; i < c.units.size(); ++i) if (c.movable(c.units[i]) && !roll(12)) some.push_back(int(i)); c.found(some, "Reserve"); break; }
                        case 5: c.heed(); break;
                        default: if (c.asksLeave()) c.heed(); break;
                    }
                }
            }
            for (uint8_t n : all) eyes[n].before(c);
            // Whose word each division of his went by, before the hour: its own, or that of the staff that leads it; and whom he has said yes to.
            std::vector<uint8_t> word(c.units.size());
            std::set<int> yes;
            if (c.sends()) for (auto& m : c.counsel.moves) yes.insert(m.units.begin(), m.units.end());
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && u.hq >= 0) {
                bool led = u.held;
                for (int k = u.hq; k >= 0; k = c.hqs[size_t(k)].parent) led |= c.hqs[size_t(k)].held || c.hqs[size_t(k)].runs || c.hqs[size_t(k)].own;
                if (const int a = c.leads(u.hq); c.waits && a >= 0) { const Hq& q = c.hqs[size_t(a)]; led |= q.leave == Hq::ByCourse || (q.leave == Hq::Stays && !(yes.count(int(i)) && q.since <= c.counsel.agreed)) || (q.leave == Hq::Unsaid && !yes.count(int(i))); }
                word[i] = led;
            }
            c.step();
            for (uint8_t n : all) for (int i : eyes[n].after(c, n)) { ++sent; if (n == me && size_t(i) < word.size() && word[size_t(i)]) ++his, printf("      walk %d: %s has his word and was sent on %s\n", walk, c.units[size_t(i)].name.c_str(), dateOf(c.hour / 24).c_str()); }
            if (h == days * 12) { Campaign d = begin(who[walk % 4], false); if (!d.load(c.save())) ++differs; else { const auto x = d.save(); differs += x != c.save(); for (int k = 0; k < 48; ++k) d.step(); Campaign e = c; for (int k = 0; k < 48; ++k) e.step(); differs += d.save() != e.save(); } }
        }
        for (auto& [n, w] : eyes) fro += w.fro(), most = std::max(most, w.most());
        // Nobody has emptied a front on which an enemy lies: an army of field divisions before works that faced him at the beginning.
        const uint8_t fr = id(c, "France"), de = id(c, "Germany");
        if (me != fr && c.enemies(fr, de) && !c.nations[fr].fallen && c.resolves.empty()) empty += thinnest(c, fr, {de}) == 0;
    }
    check(sent > 0 || !on("walks") || !walks, "walks: divisions the general staffs have sent", sent);
    check(!his, "of them with his word", his);
    check(fro * 50 <= sent, "sent again within three weeks, one in fifty at most: only to a front that is broken, when nobody else can go", fro);
    check(most <= 5, "the most journeys of one division", most);
    check(!empty, "fronts that were emptied", empty);
    check(!differs, "files that were not the same war", differs);
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
