// The war as battles of companies, on the real map: the books balance, everybody is in one battle at a time, threads and
// saving change nothing. Needs the map: WW2_DATA or ~/ww2-data.
#include "fights.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace campaign;

static int failed = 0;
static void check(bool ok, const char* what, double got = 0) { printf("%-5s %-92s %g\n", ok ? "ok" : "FAIL", what, got), failed += !ok; }

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    if (!ground || !readStart(files, world, ground, c, error, notes) || !battlefield::readLayout(files.oob, c, layout, error)) return printf("%s\n", error.c_str()), 1;
    uint8_t germany = 0;
    for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == "Germany") germany = uint8_t(i);
    c.seed = 3000;
    for (int h = 0; h < 6; ++h) c.step();
    auto same = [&](const Unit& a, const Unit& b, int shells) { return a.men == b.men && a.tanks == b.tanks && a.broken == b.broken && a.guns == b.guns && std::abs(a.ammo - b.ammo) <= shells && a.supply == b.supply; };

    {   // One battle opened by hand and closed at once: nobody is hurt, no tank leaves the workshops, no shell the columns.
        Campaign a = c;
        auto all = battlefield::clashes(a, germany);
        check(!all.empty(), "clashes on the first morning", double(all.size()));
        if (!all.empty()) {
            for (auto* l : {&all[0].attackers, &all[0].defenders}) for (int i : *l) a.units[size_t(i)].broken = 20, a.units[size_t(i)].ammo = 500, a.units[size_t(i)].supply = 700;
            const Campaign was = a;
            deploy::Chart chart(world);
            auto f = battlefield::raise(world, chart, layout, a, all[0], error);
            check(f.battle != nullptr, "a battle opens on one of them: companies", f.battle ? double(f.battle->companies.size()) : 0);
            if (f.battle) {
                std::string none;
                check(!battlefield::raise(world, chart, layout, a, all[0], none).battle, "but not a second time with the same divisions", 1);
                a.close(battlefield::settle(a, f.tie, *f.battle));
                int off = 0;
                for (auto& q : f.tie.forces) off += !same(a.units[size_t(q.unit)], was.units[size_t(q.unit)], 1);
                check(!off && a.nations[germany].tanksLost == was.nations[germany].tanksLost, "opened and closed at once it changes nothing: divisions that differ", off);
            }
        }
    }
    {   // The same for the war's own battles, booked twice without a minute between.
        Campaign a = c;
        a.companies = true;
        for (auto& u : a.units) if (u.tanks) u.broken = 10;
        for (auto& u : a.units) if (u.nation == germany) u.ammo = 500;
        battlefield::Fights f(world, layout);
        f.hour(a);
        check(!f.list.empty(), "battles open by themselves", double(f.list.size()));
        const Campaign was = a;
        f.hour(a);
        int off = 0;
        for (size_t i = 0; i < a.units.size(); ++i) off += !same(a.units[i], was.units[i], 1);
        check(!off, "booking twice changes nothing: divisions that differ", off);
    }
    // Two days of the war, looked at every hour.
    Campaign a = c;
    a.companies = true;
    auto fights = std::make_unique<battlefield::Fights>(world, layout);
    fights->hour(a);
    int twice = 0, lost = 0, apart = 0, holes = 0, zero = 0, most = 0, hours = 40;
    double balance = 0;
    std::set<int> ids;
    savefile::File saved;
    auto hour = [&](Campaign& w, battlefield::Fights& f, int threads) { f.until(w.hour * 60 + 60, threads), w.step(), f.hour(w); };
    for (int h = 0; h < hours; ++h) {
        if (h == 25) saved.parts = {{"theatre", a.save()}}, fights->save(saved);
        std::vector<int> men(a.units.size()), troops;
        std::vector<int64_t> gone(a.nations.size());
        // Men behind the divisions go with them: `rearLeft` is what is still there.
        auto written = [&](size_t n) { return int64_t(a.nations[n].dead) + a.nations[n].prisoners + a.nations[n].scattered + a.nations[n].interned + a.nations[n].rearLeft; };
        for (size_t i = 0; i < a.units.size(); ++i) men[i] = a.units[i].men;
        for (size_t n = 0; n < gone.size(); ++n) gone[n] = written(n);
        for (auto& t : a.troops) troops.push_back(t.men);
        hour(a, *fights, 4);
        // What the countries write down as lost is what is missing in their divisions. Not at the hours when men come.
        if (a.hour % 24 != 0 && a.units.size() == men.size()) for (size_t n = 0; n < gone.size(); ++n) if (a.nations[n].name == "Germany" || a.nations[n].name == "Poland") {
            int64_t less = 0;
            for (size_t i = 0; i < men.size(); ++i) if (a.units[i].nation == n) less += men[i] - a.units[i].men;
            for (size_t i = 0; i < troops.size(); ++i) if (a.troops[i].nation == n) less += troops[i] - a.troops[i].men;
            if (std::getenv("WW2_FIGHTS") && less != written(n) - gone[n]) printf("      hour %d %s: missing %lld, written %lld\n", a.hour, a.nations[n].name.c_str(), (long long)less, (long long)(written(n) - gone[n]));
            balance = std::max(balance, double(std::abs(less - (written(n) - gone[n]))));
        }
        std::vector<int> in(a.units.size());
        for (auto& f : fights->list) {
            ids.insert(f.id), zero += f.id <= 0;
            bool side[2] = {};
            for (auto& m : f.members) if (m.here) ++in[size_t(m.unit)], side[size_t(m.side)] = true, lost += a.units[size_t(m.unit)].sector != f.id;
            holes += !side[0] || !side[1];
        }
        for (size_t i = 0; i < in.size(); ++i) twice += in[i] > 1, lost += (a.units[i].state == State::Away) != (in[i] == 1);
        for (size_t i = 0; i < a.units.size(); ++i) if (a.units[i].inField()) for (int j : a.at(a.units[i].cell)) apart += size_t(j) > i && a.enemies(a.units[i].nation, a.units[size_t(j)].nation) && !(in[i] && in[size_t(j)]);
        most = std::max(most, int(fights->list.size()));
    }
    check(most > 3, "battles at once", most);
    check(!twice, "no division is in two battles", twice);
    check(!lost, "and who is away is in the battle he is said to be in", lost);
    check(!holes, "no battle goes on with one side", holes);
    check(!zero && ids.size() > 3, "every battle has a number of its own", double(ids.size()));
    check(balance == 0, "what is written down as lost is what is missing: men, at worst in an hour", balance);
    check(!apart, "enemies on one square are in one battle: pairs that are not", apart);
    check(a.nations[germany].dead > 500, "Germans dead and wounded", a.nations[germany].dead);
    {   // Saved after 25 hours, opened, and run on with one thread instead of four.
        Campaign b = c;
        b.companies = true;
        battlefield::Fights g(world, layout);
        g.threads = 1;
        const bool there = b.load(saved.find("theatre")->bytes) && g.load(saved);
        check(there && !g.list.empty(), "it can be opened from a file: battles", double(g.list.size()));
        for (int h = 25; h < hours; ++h) hour(b, g, 1);
        check(b.hash() == a.hash() && g.hash(b) == fights->hash(a), "and goes on to the same war with one thread", 1);
    }
    printf("%d failures\n", failed);
    return failed != 0;
}
