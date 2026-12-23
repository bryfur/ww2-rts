// A front on which nobody means to conquer anything stays quiet (restraint.cpp, demonstrate() and defend() in command.cpp): who marched in to relieve an ally goes home when
// the ally has fallen, a blow that is over is over for every division, an army that has bled for nothing asks for better odds, and forgets it. Needs the map: WW2_DATA.
//   test_restraint [--talk]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <string>
#include <thread>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-118s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
struct War { int fell = -1, most = 0, left = 0, after = 0, astray = 0, bled = 0, shows = 0, given = 0, won = 0; bool same = true; };
}  // namespace

int main(int argc, char** argv) {
    const bool talk = argc > 1 && std::string(argv[1]) == "--talk";
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    const auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, start, error, notes)) return printf("FAIL  %s\n", error.c_str()), 1;
    const uint8_t de = id(start, "Germany"), pl = id(start, "Poland"), fr = id(start, "France");

    std::vector<War> wars(4);
    std::vector<std::thread> crew;
    for (size_t k = 0; k < wars.size(); ++k) crew.emplace_back([&, k] {
        Campaign c = start;
        War& w = wars[k];
        c.seed = k * 3 + 2;
        int32_t dead = 0;
        std::set<std::string> was;
        auto over = [&] { int n = 0; for (auto& u : c.units) n += u.nation == fr && u.inField() && c.law[size_t(u.cell)] == de; return n; };
        while (c.since() < 60 * 24) {
            c.step();
            w.most = std::max(w.most, over());
            for (auto& h : c.hqs) w.bled += h.bled > 0;
            if (w.fell < 0 && c.nations[pl].fallen) w.fell = c.since();
            if (w.fell > 0 && c.since() == w.fell + 5 * 24) w.left = over(), dead = c.nations[fr].dead + c.nations[de].dead;
            // A staff that holds its line has nobody on the attack, but who breaks out of a pocket, or is under the player's order; or who has come to it today from one that does, and hears within hours: so at two looks a day apart.
            if (std::set<std::string> now; c.hour % 24 == 4 && c.since() > 48) { for (auto& u : c.units) if (u.mission == Mission::Attack && u.inField() && !u.told && !u.held && u.cut < 24 && c.hour >= u.detached + 6 && u.state == State::Ready && u.hq >= 0 && c.war(u.nation) && c.hqs[size_t(u.hq)].level == 2 && c.hqs[size_t(u.hq)].stance == Stance::Hold && c.hqs[size_t(u.hq)].plan == Hq::Line && c.hour > c.hqs[size_t(u.hq)].hold + 96) now.insert(u.id), w.astray += was.count(u.id); was = std::move(now); }
            if (c.since() == 20 * 24) { Campaign a = c, b = c; w.same = b.load(a.save()) && a.hash() == b.hash(); for (int i = 0; i < 48; ++i) a.step(), b.step(); w.same &= a.hash() == b.hash(); }
        }
        w.after = c.nations[fr].dead + c.nations[de].dead - dead;
        // When it is over those armies hold like any other, and ground that somebody takes there later is his. Findings 370 and 371.
        for (auto& h : c.hqs) w.shows += h.nation == fr && h.stance == Stance::Demonstrate;
        std::vector<int> won;
        int saar = -1;
        for (auto& t : c.ground->cities) if (t.name == "Saarbrücken") saar = t.cell;
        for (int q : c.ground->landCells) if (saar >= 0 && c.ground->apart(q, saar) <= 3 && c.law[size_t(q)] == de && c.at(q).empty()) c.owner[size_t(q)] = fr, won.push_back(q);
        for (int i = 0; i < 30; ++i) c.step();
        w.won = int(won.size());
        for (int q : won) if (c.owner[size_t(q)] == de && std::none_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == de && u.inField() && c.ground->apart(u.cell, q) <= 2; })) ++w.given;
    });
    for (auto& t : crew) t.join();
    int most = 99, left = 0, after = 0, astray = 0, bled = 0; bool same = true, fell = true;
    for (auto& w : wars) {
        if (talk) printf("      Poland falls after %d h; %d French divisions on German land at most, %d five days later; %d men lost by both from then to 31 October; %d division-days astray\n", w.fell, w.most, w.left, w.after, w.astray);
        most = std::min(most, w.most), left += w.left, after = std::max(after, w.after), astray += w.astray, bled += w.bled, same &= w.same, fell &= w.fell > 0;
    }
    check(fell && most >= 3, "France marches into the Saar while Poland fights: divisions at most, in the war with the fewest of four", most);
    check(!left, "and is at home again five days after Poland's end: divisions still there", left);
    check(after < 6000, "then the west is quiet: men lost by both sides to the end of October, in the worst of four", after);
    int shows = 0, given = 0, won = 0;
    for (auto& w : wars) shows += w.shows, given += w.given, won += w.won;
    check(!shows, "when the ally has fallen nobody demonstrates any more: staffs", shows);
    check(won > 20 && given * 5 < won, "and nobody hands back what others take there later, but for a square now and then that nobody holds: of a hundred", given * 100.0 / std::max(1, won));
    check(!astray, "where a staff holds its line nobody goes on attacking: division-days", astray);
    check(bled > 0 && same, "what armies remember is saved: the same war", bled);
    printf(failures ? "%d failed\n" : "all good\n", failures);
    return failures != 0;
}
