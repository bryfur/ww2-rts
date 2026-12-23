// A kind of division that a player draws up: what comes out for each country, that it is in the war and in a battle what was drawn, and that a saved war has it. Some seconds. Needs the map.
#include "deploy.hpp"
#include "design.hpp"
#include "map/world.hpp"
#include "nation/build.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using namespace campaign;

namespace {
int faults = 0;
void check(bool ok, const std::string& what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what.c_str(), got), faults += !ok; }
const char* const kArm[] = {"foot", "wheels", "tanks", "light", "heavy", "anti-tank", "flak", "engineers", "scouts"};
}  // namespace

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    const auto ground = readGround(world, error);
    const Files files = findFiles(argv[0]);
    struct Case { const char *country, *start; };
    for (const Case& k : {Case{"Germany", "1936-01-01"}, {"France", "1939-09-01"}, {"United Kingdom", "1939-09-01"}}) {
        Campaign c;
        std::vector<std::string> notes;
        auto own = std::make_shared<Ground>(*ground);
        if (!readStart(files, world, own, c, error, notes, k.start, k.country)) return printf("%s\n", error.c_str()), 1;
        design::Yard y;
        printf("%s, %s\n", k.country, k.start);
        if (!design::open(files.oob, c, c.player, y, error)) { check(false, error); continue; }
        const Country& b = *c.books(c.player);
        const auto& d = *b.files->data;
        auto show = [&](const Design& q) { printf("    %-34s %6d men %5d horses %5d lorries %4d tanks %3d guns %3d at, %2d battalions, %3d km\n", q.name.c_str(), q.men, q.horses, q.trucks, q.tanks, q.guns, q.antiTank, q.battalions, q.speed); };
        int first = -1;
        for (auto& w : nation::wants(b.economy)) for (auto& o : w.of) if (o.kind == nation::Work::Raise) {
            const int t = design::typeOf(c, b, o.what, c.hour / 24);
            if (t < 0) { check(false, "no type for " + d.types[size_t(o.what)].id); continue; }
            const design::Count n = design::count(y, c, t);
            const Design same = design::draw(y, c, t, n, c.types[size_t(t)].id);
            show(same);
            printf("      ");
            for (int a = 0; a < design::kArms; ++a) if (n[size_t(a)]) printf(" %s %d", kArm[a], n[size_t(a)]);
            printf("\n");
            check(same.men == c.types[size_t(t)].men && same.guns == c.types[size_t(t)].guns && same.tanks == c.types[size_t(t)].tanks && same.speed == c.types[size_t(t)].speed, "nothing changed is the same division");
            if (first < 0 && !c.types[size_t(t)].motorised) first = t;
        }
        if (first < 0) for (auto& w : nation::wants(b.economy)) for (auto& o : w.of) if (o.kind == nation::Work::Raise && first < 0) first = design::typeOf(c, b, o.what, c.hour / 24);
        design::Count n = design::count(y, c, first);
        n[design::AntiTank] += 3, n[design::Heavy] += design::most(y)[design::Heavy] ? 3 : 0, n[design::Light] += 1, n[design::Armour] += 1;
        Design one = design::draw(y, c, first, n, "Assault Division");
        show(one);
        check(one.tanks > c.types[size_t(first)].tanks && one.antiTank > c.types[size_t(first)].antiTank && one.guns >= c.types[size_t(first)].guns + 4, "more guns, anti-tank guns and tanks");
        // As many of everything as was asked for, whatever one starts from.
        int odd = 0, tried = 0;
        const design::Count most = design::most(y);
        for (size_t t = 0; t < c.types.size(); ++t) if (c.types[t].nation == c.player && !b.kinds[t].empty() && c.types[t].kind != Type::Fortress) for (int a = 0; a < design::kArms; ++a) for (int by : {-2, -1, 1, 3}) {
            design::Count q = design::count(y, c, int(t));
            if (q == design::Count{} || !most[size_t(a)]) continue;
            q[size_t(a)] = std::clamp(q[size_t(a)] + by, 0, most[size_t(a)]);
            if (!design::wrong(q).empty()) continue;
            const Design made = design::draw(y, c, int(t), q, "x");
            const design::Count is = design::count(y, made);
            ++tried;
            if (is == q) continue;
            if (++odd < 6) { printf("    %s, %s %+d:", c.types[t].id.c_str(), kArm[a], by); for (int i = 0; i < design::kArms; ++i) printf(" %d/%d", is[size_t(i)], q[size_t(i)]); printf("\n"); }
        }
        check(odd * 50 <= tried, "it has what was asked for, but for so many of " + std::to_string(tried), odd);
        design::Count m = design::count(y, c, first);
        m[design::Wheels] += m[design::Foot], m[design::Foot] = 0;
        const Design two = design::draw(y, c, first, m, "Division on Wheels");
        show(two);
        check(two.horses == 0 && two.speed >= 80 && two.trucks >= c.types[size_t(first)].trucks, "on wheels: no horses, more lorries, quicker");
        for (const Design* q : {(const Design*)&one, &two}) { printf("     "); for (auto& r : q->rows) printf(" %d %s;", r.count, r.company.c_str()); printf("\n"); }
        const uint64_t before = c.hash();
        {   // More of something by his word, on top of what holds without him: the plan goes on under it, and taken back nothing is left of it.
            nation::Economy e = b.economy, plain = b.economy;
            const auto at0 = e.dial("steel.tanks");
            e.lean("steel.tanks", 4, 133), e.lean("floor.tanks", 5, 0, 77), e.lean("steel.tanks", 5, 200);
            check(e.dial("steel.tanks").first == at0.first * 2 && e.dial("steel.tanks").second == at0.first && e.dial("floor.tanks").first == 77 && e.leaning("steel.tanks") == 5, "twice the steel for tanks, by his word", double(e.dial("steel.tanks").first));
            e.rule("steel.tanks", at0.first + 10);
            check(e.dial("steel.tanks").first == (at0.first + 10) * 2, "and twice of what the staff changes later");
            e.rule("steel.tanks", at0.first), e.lean("steel.tanks", 0, 0), e.lean("floor.tanks", 0, 0);
            check(e.hash() == plain.hash(), "taken back, nothing is left of it");
        }
        const int at = c.draw(one);
        check(at == 0 && c.draw(one) == -1 && c.draw(two) == 1, "drawn once each");
        nation::Work w;
        w.kind = nation::Work::Raise, w.what = one.what, w.amount = 1 + c.patternOf(at);
        const int id = c.build(c.player, w);
        check(id >= 0, "begun");
        for (auto& q : c.books(c.player)->economy.works()) if (q.id == id) check(nation::title(*c.books(c.player)->files->data, q).find("Assault Division") != std::string::npos, "by its name: " + nation::title(*c.books(c.player)->files->data, q));
        const auto bytes = c.save();
        Campaign other;
        readStart(files, world, std::make_shared<Ground>(*ground), other, error, notes, k.start, k.country);
        check(other.load(bytes) && other.hash() == c.hash() && other.designs.size() == 2 && other.types.size() == c.types.size(), "a saved war has it");
        Campaign fresh;
        readStart(files, world, std::make_shared<Ground>(*ground), fresh, error, notes, k.start, k.country);
        const auto plain = fresh.save();
        check(other.load(plain) && other.designs.empty() && other.hash() == fresh.hash(), "and one without it, opened after it, has not"), check(fresh.hash() == before, "a war without designs is what it was");
        if (std::string(k.country) != "Germany") continue;
        // In the war and in a battle: it is raised in peace, and stands there as it was drawn.
        int unit = -1;
        for (int h = 0; h < 24 * 330 && unit < 0; ++h) { c.step(); if (h % 24 == 0) for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == c.player && c.types[size_t(c.units[i].type)].own == at) unit = int(i); }
        check(unit >= 0, "it stands in its garrison, days after", c.since() / 24);
        if (unit < 0) continue;
        const Unit& u = c.units[size_t(unit)];
        printf("    %s: %d of %d men, %d guns, %d tanks\n", u.name.c_str(), u.men, u.start, u.guns, u.tanks);
        check(u.start == one.men && u.guns > c.types[size_t(first)].guns, "with its men and guns", u.guns);
        battlefield::Layout layout;
        check(battlefield::readLayout(files.oob, c, layout, error), "layout");
        std::vector<std::string> none;
        const auto roll = deploy::unfold(layout, c, unit, none);
        int companies = 0, guns = 0, fights = 0;
        for (auto& r : one.rows) companies += r.count;
        for (auto& g : roll.groups) for (int i : g.companies) if (roll.companies[size_t(i)].troop < 0) { const bool serves = g.job == deploy::Group::Services; fights += !serves, guns += g.job == deploy::Group::Guns; }
        check(fights == companies && roll.tanks > 0 && none.empty(), "in a battle every company of it is there", fights);
        check(roll.companies.size() > size_t(fights), "with staffs and columns", double(roll.companies.size()));
        // One that is there is turned into it, and keeps its number.
        const auto may = c.turnable(c.player, at);
        check(!may.empty(), "divisions that can become it", double(may.size()));
        if (!may.empty()) {
            int who = -1;
            for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].nation == c.player && c.units[i].formation == may[0].formation) who = int(i);
            const std::string was = c.units[size_t(who)].name;
            check(c.build(c.player, may[0]) >= 0, "begun: " + was);
            for (int h = 0; h < 24 * 200 && c.types[size_t(c.units[size_t(who)].type)].own != at; ++h) c.step();
            check(c.types[size_t(c.units[size_t(who)].type)].own == at, was + " is the " + c.units[size_t(who)].name + " now", c.units[size_t(who)].guns);
        }
        const auto late = c.save();
        check(other.load(late) && other.hash() == c.hash(), "and saved again with the division");
    }
    return faults ? 1 : 0;
}
