// The general staffs (general.cpp): the border with neutral countries is covered, nobody is sent to and fro, no front is emptied, nobody goes who has the player's word, what it says to him
// and his one answer, the save; walks with orders at random. And the towns on borders. Needs the map: WW2_DATA.
//   test_general [WALKS] [DAYS]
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
        for (size_t k = heard; k < c.events.size(); ++k) { const Event& e = c.events[k]; if (e.nation != n || e.what != Event::Note) continue; for (const char* w : {" goes by rail to the border ", " is sent to "}) if (const auto p = e.text.find(w); p != std::string::npos) named.insert(e.text.substr(0, p)); }
        if (named.empty()) return out;
        for (size_t i = 0; i < trains.size() && i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == n && !trains[i] && (u.train != Rail::None || u.nextMission == Mission::Withdraw || u.mission == Mission::Withdraw))
            if (named.count(u.name) || (u.hq >= 0 && named.count(c.hqs[size_t(u.hq)].name))) out.push_back(int(i)), trips[int(i)].push_back(c.hour);
        return out;
    }
    int most() const { int m = 0; for (auto& [i, t] : trips) m = std::max(m, int(t.size())); return m; }
    int fro() const { int n = 0; for (auto& [i, t] : trips) for (size_t k = 1; k < t.size(); ++k) n += t[k] - t[k - 1] < 10 * 24; return n; }      // again within ten days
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
    {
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
        check(now > first && stand >= 15, "after four months field divisions along the border with Belgium and Luxembourg, " + std::to_string(began) + " at the beginning; none of its 90 km without one", stand);
        check(works >= 2, "and on that with Germany", works);
        check(w.fro() == 0, "sent again within ten days", w.fro());
        check(w.most() <= 3, "the most journeys of one division in four months", w.most());
    }

    // As a player: it moves nobody, says what it sees, and one answer sends them.
    {
        Campaign c = begin("France", true);
        const uint8_t fr = c.player;
        int kept = -1, own = 0, said = 0;
        for (int h = 0; h < 20 * 24; ++h) c.step();
        for (size_t h = 0; h < c.hqs.size() && kept < 0; ++h) if (c.hqs[h].nation == fr && c.hqs[h].name == "4th Army") { Directive d; d.stance = Stance::Hold; c.direct(kept = int(h), d); }
        Watch w;
        for (int h = 0; h < 30 * 24 && !said; ++h) { w.before(c), c.step(), own += int(w.after(c, fr).size()); said += c.asksLeave(); }
        check(!own, "without a word of his the general staff moves: divisions", own);
        check(said, "it says that the border is thin", said);
        if (said) for (auto& e : c.events) if (e.hour == c.counsel.said && e.text.find("The general staff") == 0) printf("      %s: %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str());
        Campaign deaf = c, back = begin("France", false);
        back.load(c.save());
        check(back.save() == c.save() && back.asksLeave(), "saved and read it still waits for an answer", double(c.save().size()));
        const double before = c.thin(fr)[0].holds;
        c.heed(), back.heed();
        int his = 0, went = 0;
        for (int h = 0; h < 40 * 24; ++h) { w.before(c), c.step(), back.step(); for (int i : w.after(c, fr)) { ++went; for (int k = c.units[size_t(i)].hq; k >= 0; k = c.hqs[size_t(k)].parent) his += k == kept && h; } }
        check(went >= 5, "send them: divisions that went", went);
        const double after = c.thin(fr)[0].holds;
        check(after > before, "and the thinnest place holds more than " + std::to_string(int(before)), after);
        check(c.save() == back.save(), "read from the file it goes the same way", went);
        int stays = 0; for (size_t i = 0; i < deaf.units.size(); ++i) for (int k = deaf.units[i].hq; k >= 0; k = deaf.hqs[size_t(k)].parent) if (k == kept) { bool still = false; for (int m = c.units[i].hq; m >= 0; m = c.hqs[size_t(m)].parent) still |= m == kept; stays += !still && c.units[i].origin < 0 && !c.units[i].gone_(); break; }
        check(!stays, "an army that has an order of his has given up: divisions", stays);
        int again = 0;
        for (int h = 0; h < 20 * 24; ++h) { const int was = deaf.counsel.said; deaf.step(); again += deaf.counsel.said != was && deaf.counsel.said - was < 21 * 24 && !deaf.counsel.relief; }
        check(!again, "who does not answer is not asked again within three weeks: times", again);
    }

    // A war that never was: the Soviet Union goes to war with Germany in March 1940, with a hundred divisions in the west. Those who can be missed there go east.
    {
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
        check(went >= 25, "the Soviet Union attacks Germany: divisions its general staff has sent east in six weeks", went);
        check(east() > before, "and more stand there than before, for all that has been lost", east());
    }

    // Walks: a player who does anything at any time. Nobody of an army with his word is sent, nobody to and fro, and a file in the middle changes nothing.
    int his = 0, fro = 0, empty = 0, differs = 0, sent = 0, most = 0;
    for (int walk = 0; walk < walks; ++walk) {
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
                for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].nation == me && c.hqs[k].level == 2 && !c.empty(int(k))) armies.push_back(int(k));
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
            // Whose word each division of his went by, before the hour.
            std::vector<uint8_t> word(c.units.size());
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && u.hq >= 0) { const int a = c.ends(u.hq); if (a >= 0) { const Hq& q = c.hqs[size_t(a)]; word[i] = u.held || q.runs || q.own || q.leave == Hq::ByCourse || (c.waits && (q.leave == Hq::Unsaid || q.leave == Hq::Stays) && !c.heeds()); } }
            c.step();
            for (uint8_t n : all) for (int i : eyes[n].after(c, n)) { ++sent; if (n == me && size_t(i) < word.size() && word[size_t(i)]) ++his, printf("      walk %d: %s has his word and was sent on %s\n", walk, c.units[size_t(i)].name.c_str(), dateOf(c.hour / 24).c_str()); }
            if (h == days * 12) { Campaign d = begin(who[walk % 4], false); if (!d.load(c.save())) ++differs; else { const auto x = d.save(); differs += x != c.save(); for (int k = 0; k < 48; ++k) d.step(); Campaign e = c; for (int k = 0; k < 48; ++k) e.step(); differs += d.save() != e.save(); } }
        }
        for (auto& [n, w] : eyes) fro += w.fro(), most = std::max(most, w.most());
        // Nobody has emptied a front on which an enemy lies: an army of field divisions before works that faced him at the beginning.
        const uint8_t fr = id(c, "France"), de = id(c, "Germany");
        if (me != fr && c.enemies(fr, de) && !c.nations[fr].fallen && c.resolves.empty()) empty += thinnest(c, fr, {de}) == 0;
    }
    check(sent > 0, "walks: divisions the general staffs have sent", sent);
    check(!his, "of them with his word", his);
    check(fro * 50 <= sent, "sent again within ten days, one in fifty at most", fro);
    check(most <= 7, "the most journeys of one division in five months: one in three weeks is the rule", most);
    check(!empty, "fronts that were emptied", empty);
    check(!differs, "files that were not the same war", differs);
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
