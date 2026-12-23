// Fronts on which nothing moves (quiet.cpp): what an army does with the weeks makes it another army; nothing of it is there without the switch; the save. Needs the map: WW2_DATA.
//   test_still --talk COUNTRY DAYS [dig|train|patrol|rest|usual]       the weeks of one country's armies, told
//   test_still --same [WEEKS]                          three armies' choices, then the same attack on each and out of each: a table
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-110s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
std::vector<int> armies(const Campaign& c, uint8_t n) { std::vector<int> out; for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == n && c.hqs[h].level == 2 && c.calm(int(h)).divisions) out.push_back(int(h)); return out; }
const char* const kName[] = {"usual", "dig", "train", "patrol", "rest"};
void run(Campaign& c, int days) { for (int k = 0; k < days * 24; ++k) c.step(); }
void show(const Campaign& c, uint8_t n) {
    for (int h : armies(c, n)) { const auto k = c.calm(h); if (k.faced || c.hqs[size_t(h)].duty != Duty::Usual) printf("    %-26s %-7s%s %2d div %2d in line  works %3d heart %3d skill %3d weary %3d nose %4d away %3d  opposite %2d, named %2d\n", c.hqs[size_t(h)].name.c_str(), kName[int(c.hqs[size_t(h)].duty)], k.quiet ? " " : "!", k.divisions, k.faced, k.made, k.heart, k.skill, k.weary, k.nose, k.away, k.foes, k.named); }
}
}  // namespace

int main(int argc, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string at = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(at + "/europe.map", at + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto begin = [&](const char* country) {
        Campaign c;
        std::vector<std::string> notes;
        auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", country)) printf("FAIL  %s\n", error.c_str()), exit(1);
        c.setWaits(true), c.setCalm(true);
        return c;
    };
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "--talk") {
        Campaign c = begin(argc > 2 ? argv[2] : "France");
        const int days = argc > 3 ? atoi(argv[3]) : 90;
        Duty d = Duty::Usual;
        for (int k = 0; k < 5; ++k) if (argc > 4 && std::string(argv[4]) == kName[k]) d = Duty(k);
        size_t heard = 0;
        for (int n = 0; n < days; ++n) {
            run(c, 1);
            for (int h : armies(c, c.player)) if (c.hqs[size_t(h)].wish == Hq::Idle && d != Duty::Usual) c.tell(h, d);
            for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Line) printf("  %s %02d:00 [%d] %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.weight, e.text.c_str());
            if (n % 14 == 13) { printf("%s\n", dateOf(c.hour / 24).c_str()), show(c, c.player); for (int k = 1; k < kNations; ++k) if (c.enemies(c.player, uint8_t(k))) show(c, uint8_t(k)); fflush(stdout); }
        }
        return 0;
    }
    if (mode == "--same") {
        const int weeks = argc > 2 ? atoi(argv[2]) : 8;
        Campaign base = begin("France");
        run(base, 9);
        const uint8_t fr = base.player, de = id(base, "Germany");
        printf("%-7s | works heart skill nose named | German attack on Metz and Saverne, ten days: French men, German men, squares lost | French attack on Saarbruecken and Zweibruecken: French men, German men, squares won\n", "");
        const int only = argc > 3 ? atoi(argv[3]) : -1, seeds = argc > 4 ? atoi(argv[4]) : 3;
        for (int d = 0; d < 5; ++d) if (only < 0 || d == only) {
            Campaign c = base;
            for (int n = 0; n < weeks * 7; ++n) { run(c, 1); for (int h : armies(c, fr)) if (c.hqs[size_t(h)].wish != Hq::Content) c.tell(h, Duty(d)), c.nod(h); }
            Campaign::Calm k;
            for (int h : armies(c, fr)) if (const auto q = c.calm(h); q.faced) k.divisions += q.faced, k.made += q.made * q.faced, k.heart += q.heart * q.faced, k.skill += q.skill * q.faced, k.nose += q.nose * q.faced, k.named += q.named, k.foes += q.foes;
            printf("%-7s | %5d %5d %5d %4d %2d/%2d |", kName[d], k.made / k.divisions, k.heart / k.divisions, k.skill / k.divisions, k.nose / k.divisions, k.named, k.foes);
            if (d && argc > 5) {                                // the same positions and the same Germans for all: what his men have become, laid upon the war in which they did nothing
                Campaign same = base;
                run(same, weeks * 7);
                for (size_t i = 0; i < same.units.size() && i < c.units.size(); ++i) if (Unit &u = same.units[i], &v = c.units[i]; u.nation == fr && u.id == v.id && !u.gone_() && !v.gone_()) u.experience = v.experience, u.cohesion = v.cohesion, u.weary = v.weary, u.away = v.away, u.nose = v.nose, u.men = v.men, u.ammo = v.ammo;
                std::erase_if(same.earth, [&](auto& e) { return e.nation == fr; });
                for (auto& e : c.earth) if (e.nation == fr) same.earth.push_back(e);
                std::sort(same.earth.begin(), same.earth.end(), [](auto& a, auto& b) { return a.cell < b.cell; });
                c = std::move(same);
            }
            for (int way = 0; way < 2; ++way) {
                double own = 0, his = 0, land = 0;
                std::string each;
                for (uint64_t seed = 1; seed <= uint64_t(seeds); ++seed) {
                    const double was_ = land;
                    Campaign a = c;
                    a.player = 0, a.seed = seed;                // so that he can give the Germans an order
                    const uint8_t by = way ? fr : de, of = way ? de : fr;
                    std::vector<std::pair<int, int>> near;
                    auto town = [&](const char* name) { for (auto& t : a.ground->cities) if (t.name == name) return t.cell; printf("no town %s\n", name); return -1; };
                    const int goals[2] = {town(way ? "Saarbr\u00fccken" : "Metz"), town(way ? "Kaiserslautern" : "Strasbourg")};
                    const std::vector<uint8_t> was = a.owner;
                    const int own0 = a.nations[fr].dead + a.nations[fr].prisoners, his0 = a.nations[de].dead + a.nations[de].prisoners;
                    std::vector<std::pair<int, int>> who;       // the armies of the attacker with the most divisions in the line
                    for (int h : armies(a, by)) who.push_back({-a.calm(h).faced, h});
                    std::sort(who.begin(), who.end());
                    const size_t many = argc > 6 ? size_t(atoi(argv[6])) : 3;
                    for (size_t i = 0; i < many && i < who.size(); ++i) { Directive o; o.stance = Stance::Attack, o.objective = goals[i % 2]; const Reply r = a.direct(who[i].second, o); if (seed == 1 && (!r || !d)) printf(" [%s: %s, odds %d]", a.hqs[size_t(who[i].second)].name.c_str(), words(r.answer), r.odds); }
                    const int left0 = a.hour;
                    a.player = fr;                               // the others of his armies hold what they have, as if he were not there
                    std::map<int, int> first;
                    for (int n = 0; n < 240; ++n) {
                        a.step();
                        if (seed <= 2 && std::getenv("FIGHTS")) for (auto& u : a.units) if (u.inField() && u.assault >= 0 && !first[u.assault]++) for (int j : a.at(u.assault)) { const Unit& v = a.units[size_t(j)]; if (a.enemies(u.nation, v.nation)) printf("\n      +%3d h %s against %s, made %d fort %d dug %d skill %d heart %d men %d", a.hour - left0, u.name.c_str(), v.name.c_str(), a.made(v.cell, v.nation), a.fort(v.cell), v.dug, v.experience, v.cohesion, v.men); }
                    }
                    own += a.nations[fr].dead + a.nations[fr].prisoners - own0, his += a.nations[de].dead + a.nations[de].prisoners - his0;
                    for (int q : a.ground->landCells) land += was[size_t(q)] == of && a.owner[size_t(q)] == by;
                    each += " " + std::to_string(int(land - was_));
                }
                printf(" %7.0f %7.0f %5.1f (%s) |", own / seeds, his / seeds, land / seeds, each.c_str()), fflush(stdout);
            }
            printf("\n"), fflush(stdout);
        }
        return 0;
    }
    return failures;
}
