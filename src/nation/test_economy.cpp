// Checks of the war economy. Returns 0 when all is well.
#include "nation/build.hpp"
#include "nation/compare.hpp"
#include "nation/papers.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <numeric>
#include <tuple>
#include <fstream>
#include <set>
#include <sstream>

using namespace nation;

namespace {
int failed = 0, passed = 0;
void check(bool ok, const std::string& what) { ok ? ++passed : ++failed; if (!ok) std::printf("FAILED: %s\n", what.c_str()); }
std::string say(const char* form, double a, double b = 0, double c = 0) { char s[256]; std::snprintf(s, sizeof s, form, a, b, c); return s; }

using Keys = std::vector<std::pair<std::string, int64_t>>;
Economy with(const Files& f, const Keys& c, int until, int from = 0) {
    return run(f, until, [&](Economy& e) { if (e.today() >= from) for (auto& x : c) check(set(e.policy, *f.data, x.first, x.second), "known decision " + x.first); });
}
double at(const Economy& e, const char* month, const char* series) {
    int day = 0;
    readDate(month, day);
    double v = 0;
    check(e.month(monthOf(day)) && value(e, *e.month(monthOf(day)), series, v), std::string("series ") + series);
    return v;
}
double total(const Economy& e, const char* from, const char* to, const char* series) {
    int a = 0, b = 0;
    readDate(from, a), readDate(to, b);
    double s = 0, v = 0;
    for (int m = monthOf(a); m <= monthOf(b); ++m) value(e, *e.month(m), series, v), s += v;
    return s;
}
}  // namespace

int main(int, char** argv) {
    Files f;
    std::string error;
    const std::string folder = findData(argv[0]);
    if (!load(folder, f, error)) { std::printf("%s\n", error.c_str()); return 1; }
    const Data& D = *f.data;
    const int end = dayOf({1945, 5, 8}), first = D.begins, base0 = monthOf(first);          // the first day and month

    // The calendar.
    check(dayOf({1936, 1, 1}) == 0 && dayOf({1939, 9, 1}) == 1339 && dayOf({1940, 3, 1}) == first + 182 && dateOf(first + 182).month == 3, "calendar");
    check(end - first == 2076, "the war lasts 2,076 days to 8 May 1945");

    // The pieces of the model mix are those of the sources, and not fewer: the fit works towards them. Later than 1941, since new
    // models weigh more than their price before.
    {
        Policy p = f.start;
        std::vector<Policy> mix;
        size_t c = 0;
        for (int m = base0; m < base0 + 68; ++m) { for (; c < f.choices.size() && monthOf(f.choices[c].day) <= m; ++c) set(p, D, f.choices[c].key, f.choices[c].value); mix.push_back(p); }
        for (auto& h : f.history) if ((h.id == "tanks" || h.id == "aircraft") && h.from >= monthOf(dayOf({1942, 1, 1}))) {
            double pieces = 0;
            for (int m = h.from; m <= h.to; ++m) for (size_t i = 0; i < D.designs.size(); ++i) {
                const int k = D.designs[i].kind;
                if (h.id == "tanks" ? k >= LightTank && k <= TankHunter : k >= Fighter && k <= OtherPlane) pieces += double(mix[size_t(m - base0)].mix[i]) * 1000 / double(D.designs[i].price) / (h.to - h.from + 1);
            }
            check(std::fabs(pieces / h.value - 1) < .05, "the mix of " + h.id + " in " + monthName(h.from) + say(" stands for %.0f pieces, the source has %.0f", pieces, h.value));
        }
    }

    // The same decisions give the same economy; looking ahead does not touch it.
    const Economy base = run(f, end), again = run(f, end);
    check(base.hash() == again.hash(), "two runs are the same");
    {
        Economy e = run(f, D.begins + 200);
        const uint64_t h = e.hash();
        Policy p = e.policy;
        set(p, D, "floor.tanks", 400);
        Economy ahead = project(e, p, 180, {});
        check(e.hash() == h && ahead.today() == first + 380, "a projection leaves the economy alone");
    }

    // Shares are shares: the same proportions in larger numbers are the same plan.
    {
        auto times = [&](int k) { return run(f, D.begins + 400, [&](Economy& e) {
            Policy p = f.start;
            for (auto& x : list(p, D)) for (const char* group : {"steel.", "floor.", "mix.", "invest.", "shells.", "fuel.", "front.", "rail.", "air."}) if (x.first.rfind(group, 0) == 0) set(p, D, x.first, x.second * k);
            e.policy = p; }); };
        Economy one = times(1), ten = times(10);
        for (const char* series : {"steel", "ammo", "tanks", "aircraft", "stock.copper", "stock.petrol", "comfort"}) {
            double a = at(one, "1940-09", series), b = at(ten, "1940-09", series);
            check(std::fabs(a - b) <= std::fabs(a) * .02 + .5, std::string("ten times every share changes ") + series + say(": %.2f and %.2f", a, b));
        }
    }

    // Nothing comes from nowhere: stock at the end of a month is what was there, made and brought in, less what was used.
    for (int m : {Coal, Ore, Copper, Aluminium, Rubber, Explosive, Avgas, Petrol, Diesel, FuelOil}) {
        int64_t before = D.stock[m];
        for (auto& x : base.months()) {
            if (std::llabs(before + x.made[m] + x.imported[m] - x.used[m] - x.stock[m]) > 1000) { check(false, std::string("the books of ") + kMatName[m] + " in " + monthName(x.month)); break; }
            check(x.stock[m] >= 0, std::string("no negative ") + kMatName[m]);
            before = x.stock[m];
        }
    }
    {
        int i = D.design("pz4");
        int64_t held = (D.designs[size_t(i)].stock + D.designs[size_t(i)].fielded) * 1000;
        for (auto& x : base.months()) {                         // tanks in the workshops for two months are missing from the count
            held += x.built[i] - x.lost[i];
            check(x.held[i] <= held + 1000, "Panzer IVs in " + monthName(x.month));
        }
    }

    // The historical decisions follow history. Main series: a year (four months of 1939) within 20 %, later ones looser.
    Comparison c = compare(base, f);
    const std::set<std::string> main = {"steel", "ammo", "tanks", "aircraft"};
    const std::set<std::string> other = {"kind.truck", "kind.medium_tank", "kind.support_tank", "kind.fighter", "kind.bomber", "kind.locomotive", "kind.wagon", "made.avgas", "made.petrol", "made.diesel", "made.rubber", "used.petrol", "used.avgas", "used.diesel",
        "people.german", "service.army", "comfort", "held.pz2", "held.pz3", "held.pz4", "held.pz38t"};
    int seen = 0;
    for (auto& r : c.rows) {
        const double off = std::fabs(r.run / r.history - 1);
        const bool early = r.from < monthOf(dayOf({1942, 1, 1}));
        if (main.count(r.series)) ++seen, check(off <= (early ? .20 : .30), r.series + " " + monthName(r.from) + say(": %.0f, history has %.0f", r.run, r.history));
        else if (other.count(r.series) && r.to < monthOf(dayOf({1944, 6, 1}))) check(off <= .30, r.series + " " + monthName(r.from) + say(": %.1f, history has %.1f", r.run, r.history));
    }
    check(seen > 20, "the main series were compared");
    // Weapons month by month jump about more than any plan; over a year they must fit.
    for (const char* k : {"kind.rifle", "kind.mg", "kind.field_gun", "kind.at_gun", "kind.flak_heavy"})
        for (int year : {1940, 1941}) {
            double h = 0, got = 0;
            for (auto& r : c.rows) if (r.series == k && r.from >= monthOf(dayOf({year, 1, 1})) && r.to <= monthOf(dayOf({year, 12, 1}))) h += r.history * (r.to - r.from + 1), got += r.run * (r.to - r.from + 1);
            check(h > 0 && std::fabs(got / h - 1) < .25, std::string(k) + say(" in %.0f: %.0f, history has %.0f", year, got, h));
        }

    // More tanks from September 1939: a different army in May 1940, and a bill.
    {
        const int may = dayOf({1940, 5, 10});
        Economy a = run(f, may), b = with(f, {{"floor.tanks", 120}, {"steel.tanks", 30}}, may);
        auto medium = [&](const Economy& e) { return at(e, "1940-04", "held.pz3") + at(e, "1940-04", "held.pz4") + at(e, "1940-04", "held.pz38t"); };
        const double more = medium(b) - medium(a);
        check(more > 200, say("medium tanks in May 1940: %.0f more than %.0f", more, medium(a)));
        auto paid = [&](const char* what) { return total(a, "1939-09", "1940-04", what) - total(b, "1939-09", "1940-04", what); };
        const double rifles = paid("kind.rifle"), guns = paid("kind.field_gun") + paid("kind.at_gun") + paid("kind.heavy_howitzer"), shells = paid("ammo");
        check(rifles > 30000 && guns > 100 && shells > 0, say("paid with %.0f rifles, %.0f guns and %.0f kt of ammunition", rifles, guns, shells));
        std::printf("More tanks from September 1939: %.0f medium tanks instead of %.0f at the end of April 1940, for %.0f rifles, %.0f guns and %.0f kt of ammunition.\n", medium(b), medium(a), rifles, guns, shells);
    }

    // Every kind of decision does something, and costs something else. One change held from a date, two figures.
    struct Trial { const char* what; Keys change; const char* from; const char* until; const char* gain; int better; const char* price; int worse; };
    const Trial trials[] = {
        {"call up more men", {{"callup.army", 260000}, {"protect", 300}}, "1939-10-01", "1940-06-01", "service.army", 1, "made.coal", -1},
        {"steel for ammunition alone", {{"steel.ammo", 700}, {"floor.ammo", 600}}, "1939-10-01", "1940-10-01", "ammo", 1, "aircraft", -1},
        {"steel into building", {{"steel.building", 600}, {"invest.synthetic", 900}}, "1939-10-01", "1942-06-01", "made.avgas", 1, "kind.wagon", -1},
        {"no steel for building", {{"steel.building", 0}}, "1940-01-01", "1942-06-01", "comfort", 0, "made.petrol", -1},
        {"no exports", {{"steel.export", 0}}, "1939-10-01", "1940-10-01", "used.steel", 0, "stock.ore", -1},
        {"petrol for the army before civilians", {{"fuel.petrol.civil", 0}, {"fuel.petrol.army", 900}}, "1941-06-01", "1941-10-01", "stock.petrol", 1, "comfort", -1},
        {"aviation spirit before petrol", {{"avgas", 550}}, "1940-10-01", "1941-06-01", "stock.avgas", 1, "stock.petrol", -1},
        {"U-boats first", {{"floor.ships", 300}, {"steel.ships", 200}, {"mix.uboat", 9000000}}, "1939-10-01", "1941-06-01", "kind.submarine", 1, "tanks", -1},
        // It costs shells for a year and a half; from May 1941 the wagons bring so much more ore and coal that the shells catch up.
        {"wagons and locomotives first", {{"floor.rail", 200}, {"steel.rail", 200}}, "1939-10-01", "1941-04-01", "kind.wagon", 1, "ammo", -1},
        {"no coal on the railway", {{"rail.coal", 1}, {"rail.industry", 1}, {"rail.army", 1000}}, "1941-09-01", "1942-03-01", "used.steel", 0, "steel", -1},
        {"move workers to the arms works", {{"comb", 160000}}, "1939-10-01", "1941-01-01", "people.german", 0, "comfort", -1},
        {"railway troops", {{"railtroops", 500}}, "1940-01-01", "1942-10-01", "steel", 0, "made.petrol", -1},
    };
    for (auto& t : trials) {
        int from = 0, until = 0;
        readDate(t.from, from), readDate(t.until, until);
        Economy a = run(f, until), b = with(f, t.change, until, from);
        double ga = 0, gb = 0, pa = 0, pb = 0;
        value(a, a.months().back(), t.gain, ga), value(b, b.months().back(), t.gain, gb), value(a, a.months().back(), t.price, pa), value(b, b.months().back(), t.price, pb);
        if (t.better) check((gb - ga) * t.better > 0, std::string(t.what) + " should change " + t.gain + say(": %.2f, was %.2f", gb, ga));
        if (t.worse) check((pb - pa) * t.worse > 0, std::string(t.what) + " should cost " + t.price + say(": %.2f, was %.2f", pb, pa));
        std::printf("%-38s %s %.2f (was %.2f), %s %.2f (was %.2f)\n", t.what, t.gain, gb, ga, t.price, pb, pa);
    }
    // ---- The decisions of docs/design.md, section 8 ---------------------------------------------------------------
    // Held from the first day to the end of 1944. What counts in the end: the field army and the air force averaged over
    // the war, U-boats, and how people live.
    struct Score { double army, air, tanks, planes, ammo, boats, life; };
    const int late = dayOf({1945, 1, 1});
    auto score = [&](const Keys& c1) {
        const Economy e = c1.empty() ? run(f, late) : with(f, c1, late);
        auto mean = [&](const char* id) { return total(e, "1939-09", "1944-12", id) / 64; };
        return Score{mean("power"), mean("airpower"), mean("tanks"), mean("aircraft"), mean("ammo"), mean("kind.submarine"), mean("comfort")};
    };
    const Score was = score({});
    struct Extreme { const char* what; Keys change; double army; };     // army: at most this part of history's; 0: something else is lost
    const Extreme extremes[] = {
        // manpower
        {"nobody called up", {{"callup.army", 0}, {"callup.air", 0}, {"callup.navy", 0}}, .6},
        {"everybody called up", {{"callup.army", 250000}, {"protect", 0}}, .6},
        {"skilled men taken like any other", {{"protect", 0}}, .85},
        {"no women or men moved to the works", {{"comb", 0}}, .98},
        // steel and floor
        {"nothing for civilians", {{"steel.civil", 0}, {"floor.civil", 0}, {"fuel.petrol.civil", 0}, {"fuel.diesel.civil", 0}, {"rail.food", 0}}, .5},
        {"no civilian works", {{"floor.civil", 0}}, .97},
        {"tanks alone", {{"steel.tanks", 5000}, {"floor.tanks", 5000}}, .65},
        {"aircraft alone", {{"steel.planes", 1000}, {"floor.planes", 5000}}, .75},
        {"ships alone", {{"steel.ships", 5000}, {"floor.ships", 5000}}, .6},
        {"neither guns nor tanks", {{"steel.guns", 0}, {"floor.guns", 0}, {"steel.tanks", 0}, {"floor.tanks", 0}}, .8},
        {"no exports", {{"steel.export", 0}}, .97}, {"no building", {{"steel.building", 0}}, .95}, {"no locomotives or wagons", {{"steel.rail", 0}, {"floor.rail", 0}}, .95},
        // fuel, ammunition, railway, divisions
        {"no fuel for civilians", {{"fuel.petrol.civil", 0}, {"fuel.diesel.civil", 0}}, .85},
        {"flak shells alone", {{"shells.flak", 10000}}, .9}, {"no flak shells or bombs", {{"shells.flak", 0}, {"shells.bombs", 0}}, .99},
        {"army trains last", {{"rail.army", 0}}, .98},
        {"twenty Panzer divisions every month", {{"raise.panzer41", 20}}, .65}, {"divisions sent half trained", {{"raise.infantry", 6}, {"half", 1}}, .95},
        {"six divisions more every month", {{"raise.infantry", 6}}, .97},
        {"no aviation spirit", {{"avgas", 0}}, 0},
    };
    for (auto& x : extremes) {
        const Score q = score(x.change);
        std::printf("%-40s army %3.0f (%3.0f)  air %4.0f (%4.0f)  life %3.0f (%3.0f)\n", x.what, q.army, was.army, q.air, was.air, q.life, was.life);
        if (x.army > 0) check(q.army <= was.army * x.army, std::string(x.what) + say(": the army is worth %.0f divisions, %.0f in history", q.army, was.army));
        else check(q.air < was.air * .5, std::string(x.what) + " grounds the air force");
    }
    // Quite different plans hold together, each is best at what it is for, and none is better than another in everything.
    struct Sensible { const char* what; Keys change; double Score::* aim; double least; };
    const Sensible plans[] = {
        {"as history went", {}, nullptr, 0},
        {"tanks", {{"floor.tanks", 200}, {"steel.tanks", 70}}, &Score::tanks, 1.8},
        {"aircraft", {{"floor.planes", 420}, {"steel.planes", 40}, {"avgas", 480}}, &Score::planes, 1.4},
        {"U-boats", {{"floor.ships", 300}, {"steel.ships", 200}}, &Score::boats, 1.8},
        {"guns and shells", {{"floor.guns", 110}, {"steel.guns", 45}, {"floor.ammo", 420}, {"steel.ammo", 300}}, &Score::ammo, 1.08},
        {"a calm home", {{"floor.civil", 600}, {"steel.civil", 350}, {"fuel.petrol.civil", 350}}, &Score::life, 1.05},
    };
    std::vector<Score> got;
    for (auto& x : plans) {
        const Score q = score(x.change);
        got.push_back(q);
        std::printf("%-20s army %3.0f  air %4.0f  tanks %4.0f  aircraft %4.0f  ammunition %3.0f  U-boats %4.1f  life %3.0f\n", x.what, q.army, q.air, q.tanks, q.planes, q.ammo, q.boats, q.life);
        check(q.army > was.army * .9 && q.air > was.air * .9 && q.life > was.life * .93, std::string("a sensible plan holds together: ") + x.what);
        if (x.aim) check(q.*x.aim > was.*x.aim * x.least, std::string("the plan reaches its aim: ") + x.what);
    }
    for (size_t i = 0; i < got.size(); ++i) for (size_t k = 0; k < got.size(); ++k) if (i != k) {
        bool all = true;
        for (auto m : {&Score::army, &Score::air, &Score::tanks, &Score::planes, &Score::ammo, &Score::boats, &Score::life}) all &= got[i].*m >= got[k].*m;
        check(!all, std::string(plans[i].what) + " beats " + plans[k].what + " in everything");
    }

    // Shares between fronts, classes of shell and missions of the air force show in what is delivered.
    {
        auto sent = [&](const Keys& c1, auto&& read) {
            Economy e = run(f, dayOf({1941, 9, 1}));
            for (auto& x : c1) set(e.policy, D, x.first, x.second);
            Demand d;
            for (int fr : {East, South}) d.front[fr].fuel[1] = 9000000, d.front[fr].fuel[0] = 3000000, d.front[fr].want[MediumTank] = 900000;
            int64_t n = 0;
            for (int i = 0; i < 40; ++i) { Supply s = e.day(d); if (i > 20) n += read(s); }
            return n;
        };
        auto east = [](const Supply& s) { return s.front[East].fuel[1]; };
        auto south = [](const Supply& s) { return s.front[South].fuel[1]; };
        const Keys first = {{"front.east", 900}, {"front.south", 100}}, second = {{"front.east", 100}, {"front.south", 900}};
        check(sent(first, east) > sent(second, east) && sent(first, south) < sent(second, south), "petrol goes to the front that has priority");
        auto support = [](const Supply& s) { return s.front[East].sorties[Support]; };
        check(sent({{"air.east.support", 900}}, support) > sent({{"air.east.support", 0}}, support), "sorties follow the missions");
        Economy flak = with(f, {{"shells.flak", 900}}, dayOf({1941, 1, 1}));
        check(flak.shells(Flak) > run(f, dayOf({1941, 1, 1})).shells(Flak) && flak.shells(LightGun) < run(f, dayOf({1941, 1, 1})).shells(LightGun), "shells by class");
        Economy rails = with(f, {{"railtroops", 300}}, dayOf({1941, 7, 1}));
        check(rails.day({}).railMetres > 50000, "railway troops lay track");
    }

    // The war closes routes and takes regions.
    {
        const int until = dayOf({1941, 1, 1});
        Economy a = run(f, until);
        auto shut = [&](const char* id) { return run(f, until, [&](Economy& e) { e.route(D.route(id), false); }); };
        Economy sweden = run(f, until, [&](Economy& e) { for (const char* r : {"lulea", "narvik", "oxelosund"}) e.route(D.route(r), false); });
        check(at(sweden, "1940-12", "steel") < .8 * at(a, "1940-12", "steel"), "without Swedish ore steel falls");
        check(at(shut("romania_petrol"), "1940-12", "stock.petrol") < at(a, "1940-12", "stock.petrol"), "without Romania petrol runs down");
        Economy open = run(f, until, [&](Economy& e) { e.route(D.route("overseas_rubber"), true); });
        check(at(open, "1940-12", "stock.rubber") > 3 * at(a, "1940-12", "stock.rubber"), "without the blockade there is rubber");
        Economy ruhr = run(f, until, [&](Economy& e) { if (e.today() > first + 100) e.hold(D.region("ruhr"), 0); });
        check(at(ruhr, "1940-12", "steel") < .65 * at(a, "1940-12", "steel"), "losing the Ruhr is losing the war");
    }

    // Foreign workers and prisoners: history's figures, whatever is decided or conquered.
    {
        Economy wild = run(f, dayOf({1943, 1, 1}), [&](Economy& e) { set(e.policy, D, "callup.army", 400000), set(e.policy, D, "comb", 200000), set(e.policy, D, "urgent", 5); });
        // Where Germany never came nobody was taken; and no conquest brings more than history had.
        const Economy never = run(f, dayOf({1943, 1, 1}), [&](Economy& e) { for (const char* r : {"belgium", "krivoirog"}) e.hold(D.region(r), 0); });
        int64_t few = 0, many = 0;
        for (int p = 0; p < kPools; ++p) few += never.months().back().foreign[p], many += base.months().back().foreign[p];
        check(few < many / 2 && few > many / 10, say("without France and the Soviet Union: foreign workers, million: %.1f, not %.1f", double(few) / 1e6, double(many) / 1e6));
        for (size_t m = 0; m < wild.months().size(); ++m) for (int p = 0; p < kPools; ++p)
            if (wild.months()[m].foreign[p] != base.months()[m].foreign[p]) { check(false, "the number of foreign workers does not follow from decisions"); m = wild.months().size() - 1; break; }
        for (auto& k : list(f.start, D)) check(k.first.find("foreign") == std::string::npos && k.first.find("prison") == std::string::npos && k.first.find("labour") == std::string::npos, "no such decision: " + k.first);
        int told = 0;
        for (auto& m : base.months()) for (auto& s : base.report(m)) told += s.find("HERBERT") != std::string::npos;
        check(told >= 10, "the monthly reports say whose labour it was");
    }

    // Divisions: raised, trained, equipped, sent, brought home, given up.
    {
        Economy e = run(f, D.begins + 400);
        const int type = D.type("infantry"), before = e.divisions(type);
        e.policy.raise[type] = 2;
        int ready = 0, first = 0;
        Demand none;
        for (int i = 0; i < 260; ++i) { Supply s = e.day(none); for (auto& r : s.ready) if (r.type == type) { ++ready; if (!first) first = i; } }
        check(ready >= 2 && first > 100, say("two infantry divisions take months: %.0f ready, the first after %.0f days", ready, first));
        check(e.divisions(type) >= before + 2, "they join the field army");
        int back = -1;
        for (size_t i = 0; i < e.formations().size(); ++i) if (e.formations()[i].type == type && e.formations()[i].stage == Formation::Field) back = int(i);
        e.refit(back, 400);
        bool again1 = false;
        for (int i = 0; i < 200 && !again1; ++i) { Supply s = e.day(none); for (auto& r : s.ready) again1 |= r.formation == back; }
        check(again1, "a worn division comes back from refitting");
        const int64_t men = e.trained();
        e.policy.disband[type] = 5;
        for (int i = 0; i < 31; ++i) e.day(none);
        check(e.trained() > men + 30000, "disbanding gives soldiers back");
    }

    // Saved and loaded in the middle of the war it goes on as if nothing had happened, and a damaged file is refused.
    {
        Economy e = run(f, D.begins + 700), l;
        const auto bytes = e.save();
        check(l.load(bytes, f.data) && l.hash() == e.hash() && l.months().size() == e.months().size(), "an economy survives saving");
        Demand d;
        d.front[East].fuel[1] = 5000000, d.front[East].shells[HeavyGun] = 400000, d.front[East].want[Truck] = 90000, d.front[East].men = 3000;
        for (int i = 0; i < 90; ++i) e.day(d), l.day(d);
        check(l.hash() == e.hash() && l.months().back().power == e.months().back().power, "and goes on the same");
        auto cut = bytes;
        cut.resize(cut.size() / 2);
        check(!l.load(cut, f.data) && l.hash() == e.hash(), "half a file is refused and changes nothing");
        // The hash sees what a day changes: a region held, a decision, a shop bombed.
        Economy a = e, b = e, c1 = e;
        a.hold(0, 500), set(b.policy, D, "release", 77), c1.bomb(RailShop, 100);
        check(a.hash() != e.hash() && b.hash() != e.hash() && c1.hash() != e.hash(), "the hash covers the whole state");
    }
    // Orders out of bounds, bad dates, idle shops, slow floors.
    {
        Policy p = f.start;
        set(p, D, "petrol", 3000), set(p, D, "callup.army", -5), set(p, D, "steel.export", -900);
        check(p.petrol == 1000 && p.callup[Army] == 0 && p.steel[ForExport] == 0, "decisions are brought into bounds");
        int day = 0;
        check(!readDate("1944-08-9", day) && !readDate("1945-02-31", day) && !readDate("1945-13", day) && readDate("1944-02-29", day), "dates are read strictly");
        Keys none;
        for (auto& x : D.designs) if (x.shop == TankShop) none.push_back({"mix." + x.id, 0});
        check(at(with(f, none, dayOf({1941, 1, 1})), "1940-12", "tanks") == 0, "tank works without a model build nothing");
        const Economy moved = with(f, {{"floor.tanks", 5000}}, dayOf({1940, 9, 1}), dayOf({1939, 11, 1}));
        const auto& m = moved.months();
        check(m[5].floor[TankShop] < m[2].floor[TankShop] + 2000 && m[6].floor[TankShop] > m[5].floor[TankShop] + 2000, "floor moved in November works from March");
        int64_t all = 0;
        for (int64_t x : m[11].floor) all += x;
        check(m[11].floor[TankShop] < all / 4, "tank works are not made out of nothing in a year");
    }
    // At the start there is an army, and there are stocks.
    {
        Economy e;
        e.policy = f.start, e.begin(f.data);
        const Month m = e.now();
        check(m.divisions > 90 && m.stock[Petrol] > 100000000 && m.service[Army] > 3000000 && m.power > 50 && m.held[D.design("pz2")] > 1000000, "the books of the first morning show what is there");
        for (auto& l : e.report(m)) check(!l.empty(), "a report on the first morning");
    }
    // Nobody under seventeen is called up, whatever is asked for.
    {
        Economy e = with(f, {{"youngest", 1930}, {"callup.army", 400000}}, dayOf({1941, 1, 1}));
        check(e.civilians(1924) > 0 && e.civilians(1924) == run(f, D.begins + 1).civilians(1924), "nobody is called up before he is seventeen");
    }
    // The murder of the Jews of Europe and the other crimes are told, dated, with their source, and are nobody's order.
    {
        std::string all;
        for (auto& m : base.months()) for (auto& l : base.report(m)) all += l + "\n";
        for (const char* w : {"Leningrad", "Hunger Plan", "political commissar", "yellow star", "the Jews of Germany", "Kragujevac", "Lidice", "Oradour", "Kalavryta", "Wola", "Italian soldiers", "13.5 million", "Soviet civilians who were not Jews", "836,000", "security divisions", "Treblinka", "Belzec", "Sobibor", "Chelmno", "Auschwitz-Birkenau", "Majdanek", "Babyn Yar", "Einsatzgruppen", "Selbstschutz", "Piaśnica", "Przemyśl", "Kocborowo", "Owińska", "six million", "Roma", "Soviet prisoners", "Warsaw", "with disabilities"}) check(all.find(w) != std::string::npos, std::string("the reports tell of ") + w);
        check(all.find("let die") == std::string::npos, "murder is called murder");
        // No month of the war is silent, on the crimes or on what the output rests on.
        for (auto& m : base.months()) {
            std::string month;
            for (auto& l : base.report(m)) month += l + "\n";
            check(m.month > monthOf(dayOf({1945, 4, 1})) || !record(D, m.month).empty(), "the record of " + monthName(m.month));
            check(month.find("This record is not complete.") != std::string::npos && month.find("Forced labour: Germany makes foreigners") != std::string::npos, "the report of " + monthName(m.month) + " says on whom the output rests");
            check((month.find("Plunder: this month") != std::string::npos) == (m.robbed != 0), "what is taken in " + monthName(m.month) + " is said to be taken");
        }
        const Month& june = base.months()[size_t(monthOf(dayOf({1941, 6, 1})) - base0)];
        check(june.lootedWagons >= 100000 && june.lootedLocomotives >= 3000 && june.occupied[Steelworks] > 200, "wagons and works taken are in the books");
        // Nothing is seized without its owner being named, but what was collected inside Germany.
        for (auto& c : f.events) if (c.key.rfind("seize.", 0) == 0 && c.key != "seize.copper") check(c.from >= 0, "whose it was: " + c.key);
        for (auto& k : list(f.start, D)) for (const char* w : {"jew", "camp", "deport", "ghetto", "hunger", "plunder"}) check(k.first.find(w) == std::string::npos, "no such decision: " + k.first);
    }

    // A division given up hands back men and weapons; men on leave work and come back; a light division becomes a Panzer division
    // with what it has, in weeks and not in half a year.
    {
        Economy e = run(f, D.begins + 20);
        const int light = D.type("light"), panzer = D.type("panzer");
        int one = -1;
        for (size_t i = 0; i < e.formations().size(); ++i) if (e.formations()[i].type == D.type("landwehr") && e.formations()[i].stage == Formation::Field) one = int(i);
        const int64_t field = e.field(), ready = e.trained();
        int64_t depots = 0, after = 0;
        for (size_t i = 0; i < D.designs.size(); ++i) depots += e.depot(int(i));
        e.disband(one);
        for (size_t i = 0; i < D.designs.size(); ++i) after += e.depot(int(i));
        check(e.field() < field - 10000 && e.trained() > ready + 10000 && after > depots, "a division given up is not lost");
        const int64_t army = e.strength(Army), there = e.field();
        e.furlough(50000);
        check(e.strength(Army) == army - 50000 && e.field() == there - 50000, "men on leave are not with the army");
        e.furlough(-90000);
        check(e.strength(Army) == army && e.field() == there, "and no more come back than went");
        const int before = e.divisions(panzer);
        e.policy.convert[light] = 4;
        int weeks = 0;
        while (e.divisions(panzer) < before + 4 && weeks < 40) { for (int i = 0; i < 7; ++i) e.day({}); ++weeks; }
        check(weeks >= 5 && weeks <= 16 && e.divisions(light) == 0, say("four light divisions become Panzer divisions in %.0f weeks", weeks));
    }

    // The steel conference: more is asked than there is, what is granted is what is given, and an urgent programme goes first.
    {
        const Data& D = *f.data;
        Economy at;
        run(f, dayOf({1944, 12, 31}), [&](Economy& x) {
            if (x.today() == dayOf({1940, 7, 1})) at = x;
            if (!quarterBegins(x.today())) return;
            const Conference q = conference(x, x.policy);
            int64_t asks = 0, gets = 0;
            for (auto& o : q.office) asks += o.asks, gets += o.gets, check(!o.without.empty(), "an office says nothing");
            check(asks * 100 >= q.steel * 110 && std::llabs(gets - q.steel) < 1000000, "the steel conference of " + monthName(monthOf(x.today())));
        });
        const Conference q = conference(at, at.policy);
        int64_t same[kOffices], less[kOffices];
        for (int o = 0; o < kOffices; ++o) same[o] = q.office[o].gets;
        const Conference again = conference(at, allot(at, at.policy, same));
        for (int o = 0; o < kOffices; ++o) check(std::llabs(again.office[o].gets - same[o]) < q.steel / 500, std::string("the same allotment changes nothing: ") + kOfficeName[o]);
        auto after = [&](const Policy& p, const char* id) { Economy e = at; e.policy = p; for (int i = 0; i < 182; ++i) e.day({}); double v = 0; value(e, e.months().back(), id, v); return v; };
        for (int o = 0; o < kOffices; ++o) less[o] = o == OfRailway ? same[o] / 3 : o == OfArmy ? same[o] + same[OfRailway] - same[OfRailway] / 3 : same[o];
        const Policy cut = allot(at, at.policy, less);
        const double wagons = after(at.policy, "kind.wagon"), fewer = after(cut, "kind.wagon");
        check(fewer < wagons * .7 && after(cut, "ammo") > after(at.policy, "ammo"), say("the railway cut to a third: %.0f wagons a month, not %.0f", fewer, wagons));
        Policy one = at.policy, two = at.policy, tanks = at.policy;
        one.urgent = 1 << UrgentShells, tanks.urgent = 1 << UrgentTanks, two.urgent = one.urgent | tanks.urgent;
        const double a0 = after(at.policy, "ammo"), a1 = after(one, "ammo"), a2 = after(two, "ammo"), t0 = after(at.policy, "tanks"), t1 = after(tanks, "tanks"), t2 = after(two, "tanks");
        std::printf("Urgent, half a year on: ammunition %.0f, alone %.0f, beside tanks %.0f; tanks %.0f, alone %.0f, beside ammunition %.0f; wagons %.0f, with ammunition urgent %.0f.\n", a0, a1, a2, t0, t1, t2, wagons, after(one, "kind.wagon"));
        check(a1 > a0 * 1.08 && a2 < a1, "ammunition called urgent"), check(t1 > t0 * 1.08 && t2 < t1, "tanks called urgent");
        check(after(one, "kind.wagon") < wagons && after(one, "tanks") < t0, "what is not urgent slips");
        Policy back;
        for (auto& x : list(two, D)) set(back, D, x.first, x.second);
        check(back.urgent == two.urgent, "what is urgent is kept with the plan");
    }

    // Food taken from others: the whole of it near the sourced 25 million tonnes; it ends where the land is lost; and without it Germans eat less.
    {
        const Economy all = run(f, dayOf({1945, 5, 8}));
        double taken = 0, east = 0;
        for (auto& m : all.months()) for (int64_t x : m.food) taken += double(x) / 1e9;
        for (auto& m : all.months()) if (m.month >= monthOf(dayOf({1943, 8, 1})) && m.month < monthOf(dayOf({1944, 8, 1}))) east += double(m.food[0] + m.food[2]) / 1e9;
        check(taken > 22 && taken < 28, say("food taken in the war, million tonnes: %.1f", taken));
        check(east > 4 && east < 5.5, say("of the harvest of 1943 from the east: %.1f", east));
        const Economy lost = run(f, dayOf({1944, 3, 1}), [&](Economy& e) { if (e.today() == dayOf({1942, 10, 1})) for (const char* r : {"kattowitz", "belgium", "krivoirog"}) e.hold(f.data->region(r), 0); });
        double a = 0, b = 0;
        value(all, all.months()[size_t(monthOf(dayOf({1944, 2, 1})) - base0)], "ration", a), value(lost, lost.months().back(), "ration", b);
        std::printf("Rations of February 1944: %.0f, without what was taken from others %.0f. Taken in all %.1f million tonnes, from the east of the harvest of 1943 %.1f.\n", a, b, taken, east);
        check(b < a * .85, "Germans ate what was taken from others");
        // The closing reckoning: the murdered first, then what this economy took, and the others on a leaf of their own.
        const auto own = reckoning(all, false), other = reckoning(all, true);
        std::string text, rest;
        for (auto& l : own) text += l + "\n";
        for (auto& l : other) rest += l + "\n";
        for (const char* w : {"six million Jews", "Soviet prisoners of war", "Roma", "Foreign workers and prisoners of war", "goods wagons", "million tonnes of grain"}) check(text.find(w) != std::string::npos, std::string("the reckoning does not say: ") + w);
        for (const char* w : {"Katyn", "Odessa", "Jasenovac", "Volhynia", "Treblinka"}) check(rest.find(w) != std::string::npos, std::string("the reckoning does not say what others did: ") + w);
    }

    // New divisions from the cadres of old ones are ready sooner, and the field army pays for them; old ones first means later new ones.
    {
        const Data& D = *f.data;
        const int infantry = D.type("infantry");
        auto days = [&](bool cadre, int olds, int64_t& field) {
            Economy e = run(f, dayOf({1939, 12, 1}));
            const int have = e.divisions(infantry);
            e.policy.cadre = cadre, e.policy.olds = olds, e.policy.raise[infantry] = 3;
            int n = 0;
            for (; n < 400 && e.divisions(infantry) < have + 3; ++n) { e.day({}); if (n == 35) field = e.field(); }
            return n;
        };
        int64_t plain = 0, less = 0, x = 0;
        const int a = days(false, 0, plain), b = days(true, 0, less);
        std::printf("Three infantry divisions ordered in December 1939 take %d days, with cadres %d.\n", a, b);
        check(b < a - 10 && less < plain, "cadres save time and cost men");
        check(days(false, 1000, x) >= a, "old ones first does not make new ones faster");
        // The real establishments, added up as tools/oob/structure.py adds them.
        const Pattern& w = D.patterns[size_t(D.pattern(infantry, first))];
        check(w.name == "German infantry division, 1st wave" && std::abs(w.need[Rifle] - 12528) < 10 && w.need[FieldGun] == 36 && w.need[HeavyHowitzer] == 12 && w.need[MachineGun] == 487, "the first wave by its companies");
        check(D.patterns[size_t(D.pattern(D.type("landwehr"), first + 5))].name == "German infantry division, 5th and 6th wave", "a later pattern from its day on");
        for (auto& q : D.patterns) check(q.men > 0, "a pattern without men");
    }

    // A start in peace. History's decisions of 1936 to 1939 lead, by the rules, to something like the Germany of 1 September 1939; other
    // decisions lead elsewhere; and the same economy goes on into the war.
    {
        Files p;
        std::string why;
        check(load(folder, p, why, "1936-01-01"), "the files of 1936: " + why);
        const Data& D = *p.data;
        const int war = dayOf({1939, 9, 2});
        const Economy e = run(p, war), start = run(f, 1);
        // Imports of 1938 fall short by what was squeezed out of people in Austria and Germany, Jews above all: it is in no sum of ours.
        check(e.month(monthOf(D.begins)) && e.months().size() == 44, "44 months of peace");
        auto sum = [&](const Economy& x, const char* id, int year) { double v = 0, s = 0; for (int m = 1; m <= 12; ++m) value(x, *x.month(monthOf(dayOf({year, m, 1}))), id, v), s += v; return s; };
        for (auto& [id, year, what, off] : std::vector<std::tuple<const char*, int, double, double>>{{"steel", 1936, 18756, .10}, {"steel", 1937, 19356, .10}, {"steel", 1938, 22660, .10}, {"exports", 1936, 4768, .10}, {"exports", 1937, 5911, .10}, {"exports", 1938, 5257, .10},
            {"imports", 1936, 4218, .10}, {"imports", 1937, 5468, .10}, {"imports", 1938, 5449, .20}, {"outlay", 1936, 9000, .20}, {"outlay", 1937, 10850, .20}, {"outlay", 1938, 15500, .20}, {"aircraft", 1936, 5112, .20}, {"aircraft", 1937, 5606, .20}, {"imported.ore", 1938, 10365, .15}})
            check(std::fabs(sum(e, id, year) / what - 1) < off, std::string(id) + say(" of %.0f", year) + say(": %.0f, was %.0f", sum(e, id, year), what));
        auto at = [&](const Economy& x, const char* id) { double v = 0; value(x, x.months().back(), id, v); return v; };
        const Month then = start.now(), now = e.now();
        std::printf("September 1939 out of 1936, beside the start of the war: army %.2f and %.2f million, divisions %d and %d, steel %.0f and %.0f kt a month, shells %.0f and %.0f kt.\n", double(now.service[Army]) / 1e6, double(then.service[Army]) / 1e6, now.divisions, then.divisions,
            at(e, "steel"), double(start.data->capacity[Steelworks]) / 1e6, at(e, "shells"), double(std::accumulate(std::begin(then.shellStock), std::end(then.shellStock), int64_t(0))) / 1e6);
        check(!e.peace() && std::fabs(double(now.service[Army]) / double(then.service[Army]) - 1) < .2 && std::abs(now.divisions - then.divisions) < 15, "the army that mobilises is about that of history");
        // Whatever raises a figure and was somebody else's stands in the report with its owner: arms and gold as well as goods.
        for (auto& [year, m, what, whose] : std::vector<std::tuple<int, int, const char*, const char*>>{{1939, 3, "1,090,000 rifles", "from Czechoslovakia"}, {1939, 4, "gold and foreign currency worth 107 million", "from Czechoslovakia"}, {1938, 4, "gold and foreign currency worth 43 million", "from Austria"}}) {
            std::string line;
            for (auto& l : e.report(*e.month(monthOf(dayOf({year, m, 1}))))) if (l.rfind("Plunder:", 0) == 0) line = l;
            check(line.find(what) != std::string::npos && line.find(whose) != std::string::npos, "the report names what was taken: " + line);
        }
        for (auto& m : e.months()) for (auto& l : e.report(m)) check(l.find("took  ") == std::string::npos && l.find("took :") == std::string::npos && l.find("from :") == std::string::npos && l.find(": .") == std::string::npos, "nothing is taken without a name in " + monthName(m.month));
        double debt = 0, idle = 0;
        value(e, *e.month(monthOf(dayOf({1938, 3, 1}))), "debt", debt), value(e, *e.month(monthOf(dayOf({1936, 1, 1}))), "idle", idle);
        check(debt > 7 && debt < 14, say("owed by March 1938, thousand million: %.1f; bills of Mefo for 12 were out", debt));
        check(idle > 2 && at(e, "idle") < .1, "work for all by the war");
        // No exports, no imports. Metals alone, and people feel it. No army, no divisions.
        auto other = [&](Keys keys, int until) { return run(p, until, [&](Economy& x) { for (auto& k : keys) set(x.policy, D, k.first, k.second); }); };
        const int late = dayOf({1938, 1, 2});
        const Economy base = run(p, late), none = other({{"steel.export", 0}}, late), metals = other({{"abroad.ore", 900}, {"abroad.metals", 900}, {"abroad.oil", 1}, {"abroad.food", 1}, {"abroad.fibres", 1}, {"abroad.rest", 900}}, late), few = other({{"callup.army", 1000}}, late);
        check(sum(none, "imports", 1937) < sum(base, "imports", 1937) * .7, say("without exports: imports %.0f, not %.0f", sum(none, "imports", 1937), sum(base, "imports", 1937)));
        check(sum(metals, "comfort", 1936) < sum(base, "comfort", 1936) - 12 * 8, say("metals and machines first: life %.0f, not %.0f", sum(metals, "comfort", 1936) / 12, sum(base, "comfort", 1936) / 12));
        check(few.strength(Army) < base.strength(Army) - 200000, "who calls up nobody has a small army");
        // Free currency can be had, at a loss. Officers cannot be had in a hurry. Short courses make the reserve.
        const Economy dumped = other({{"freeexport", 250}}, late);
        check(sum(dumped, "free", 1937) > sum(base, "free", 1937) * 1.8 && sum(dumped, "exports", 1937) < sum(base, "exports", 1937) * .92, say("sold for free currency: %.0f million, not %.0f", sum(dumped, "free", 1937), sum(base, "free", 1937)));
        const Economy parts = other({{"spares", 300}}, late), none3 = other({{"spares", 0}}, late);
        check(parts.fit() > base.fit() + 150 && base.fit() > none3.fit() + 80 && sum(parts, "aircraft", 1937) < sum(base, "aircraft", 1937) * .85, say("aircraft that can fly, of a thousand: %.0f with many spares, %.0f as it was", parts.fit(), base.fit()));
        const int two = dayOf({1938, 3, 2});
        const Economy school = other({{"cadets", 5000}}, two), usual = run(p, two), untaught = other({{"courses", 0}}, war);
        check(school.month(monthOf(late) - 2)->officers < usual.month(monthOf(late) - 2)->officers + 100 && school.officers() > usual.officers() + 500, "more cadets are officers two years later, and not before");
        check(double(e.strength(Army) - untaught.strength(Army)) > 500000, say("without short courses the army that mobilises is smaller by %.0f thousand", double(e.strength(Army) - untaught.strength(Army)) / 1000));
        // Steel is rationed when there are more orders than steel, whenever that is; and what was promised and did not come is owed.
        auto rationed = [&](const Economy& x) { for (auto& m : x.months()) if (m.rationed) return m.month; return 999; };
        Files poor = p;
        poor.data = std::make_shared<Data>(D), poor.data->capacity[Steelworks] = D.capacity[Steelworks] * 8 / 10;
        Files rich = p;
        rich.data = std::make_shared<Data>(D), rich.data->capacity[Steelworks] = D.capacity[Steelworks] * 14 / 10, rich.data->stock[Ore] *= 10;
        const int a1 = rationed(run(poor, late)), a2 = rationed(base), a3 = rationed(run(rich, late));
        std::printf("Steel is rationed from %s; with four fifths of the works from %s, with more works and ore from %s.\n", monthName(a2).c_str(), monthName(a1).c_str(), a3 == 999 ? "no month until 1938" : monthName(a3).c_str());
        check(a1 <= a2 && a2 < a3 && a2 > 4 && a2 < 20, "the rationing of steel follows the orders, not the calendar");
        const Economy cut = run(p, dayOf({1937, 6, 2}), [&](Economy& x) { if (x.today() > dayOf({1937, 1, 1})) x.route(D.route("lulea"), false), x.route(D.route("narvik"), false); }), whole = run(p, dayOf({1937, 6, 2}));
        double owed = 0, usually = 0;
        for (int u = 0; u < kUses; ++u) owed += double(cut.arrears(u)) / 1e6, usually += double(whole.arrears(u)) / 1e6;
        check(owed > usually, say("Swedish ore stays away: owed in steel, thousand tonnes, %.0f, not %.0f", owed, usually));
        // The army grows by its plan: each division out of its causes and its parents.
        auto stands = [&](const Economy& x, const char* id) { for (auto& q : x.formations()) if (q.plan >= 0 && D.plan[size_t(q.plan)].id == id && q.stage == Formation::Field) return q.since; return -1; };
        const int end38 = dayOf({1938, 12, 31});
        const Economy by38 = run(p, end38);
        check(std::abs(stands(by38, "ger_pz4") - dayOf({1938, 11, 10})) < 90 && std::abs(stands(by38, "ger_d27") - dayOf({1936, 10, 1})) < 90, "the 27th Infantry and the 4th Panzer Division stand about when they stood");
        check(D.plan.size() > 80 && by38.month(monthOf(dayOf({1938, 9, 1})))->divisions >= 42 && by38.month(monthOf(dayOf({1938, 9, 1})))->divisions <= 50, "forty-six active divisions in the autumn of 1938");
        auto without = [&](std::vector<std::string> keys) { Files q = p; std::erase_if(q.events, [&](auto& c) { return std::find(keys.begin(), keys.end(), c.key) != keys.end(); }); return run(q, end38); };
        const Economy alone = without({"cause.held:austria", "region.austria"});
        check(stands(alone, "ger_d44") < 0 && stands(alone, "ger_le4") < 0 && stands(alone, "ger_pz4") > 0, "without Austria no Austrian divisions");
        Files late36 = p;
        for (auto& c : late36.events) if (c.key == "cause.held:rhineland") c.day += 200;
        std::stable_sort(late36.events.begin(), late36.events.end(), [](auto& a, auto& b) { return a.day < b.day; });
        const Economy zone = run(late36, end38);
        check(stands(zone, "ger_d26") > stands(by38, "ger_d26") + 120 && stands(zone, "ger_d27") <= stands(by38, "ger_d27"), "the Rhineland entered later: its divisions come later, the others do not");
        const Economy few3 = run(p, end38, [&](Economy& x) { x.policy.most = 3; }), law = run(p, end38, [&](Economy& x) { x.policy.programme = false; });
        check(few3.now().divisions < by38.now().divisions - 6 && stands(few3, "ger_d32") > stands(by38, "ger_d32"), say("three new divisions a year and no more: %.0f, not %.0f", few3.now().divisions, by38.now().divisions));
        check(stands(law, "ger_pz4") < 0 && stands(law, "ger_d36") > 0, "without the August programme only what was law");
        // What he is asked: few questions, each with a standing answer that changes nothing and others that do.
        std::map<int, int> asked;
        const Economy plain = run(p, late, [&](Economy& x) { for (auto& q : open(x)) ++asked[q.code]; });
        check(asked.size() >= 6 && asked.size() <= 16, say("questions in two years: %.0f", double(asked.size())));
        check(plain.hash() == base.hash(), "looking at them changes nothing");
        int put = 0, silent = 0;
        for (int which : {0, 1}) {
            Economy x = run(p, late, [&](Economy& y) { for (auto& q : open(y)) if (q.came == y.today()) { write(q, y, nation::usual(y, {})); if (q.answers.size() < 2) { ++silent; continue; } ++put; for (auto& a : q.answers) check(!a.word.empty() && !a.price.empty(), "an answer without a price: " + q.title); answer(y, q, which); } });
            if (which == 0) check(x.strength(Army) == base.strength(Army) && x.now().divisions == base.now().divisions && std::fabs(sum(x, "steel", 1937) / sum(base, "steel", 1937) - 1) < .02, "the standing answers lead where nobody was asked");
            else check(x.strength(Army) < base.strength(Army) - 100000 && !x.policy.programme && x.policy.term == 12, "his answers hold against history's decisions of a later day");
            Economy y;
            check(y.load(x.save(), p.data) && y.hash() == x.hash(), "his answers are saved");
        }
        check(put > 8, say("papers put: %.0f", put) + say(", not put for want of a difference: %.0f", silent));
        check(e.month(monthOf(dayOf({1937, 1, 1})))->idle > e.month(monthOf(dayOf({1936, 9, 1})))->idle, "frost puts builders out of work");
        // A call-up in part, in the summer of 1937: men leave their work for the army and go back to it; with a war on top of it nobody is counted twice.
        const int summer = dayOf({1937, 7, 1});
        auto hands = [](const Economy& x) { const Month m = x.now(); return std::accumulate(std::begin(m.men), std::end(m.men), int64_t(0)); };
        const Economy quiet = run(p, summer + 40);
        Economy up = run(p, summer);
        const int64_t reserve = up.reserve(), army = up.strength(Army);
        up.recall(200000);
        check(up.recalled() == 200000 && up.reserve() == reserve - 200000 && up.strength(Army) == army + 200000, say("called up for exercises: %.0f", double(up.recalled())));
        for (int i = 0; i < 40; ++i) up.recall(200000), up.day({});
        check(hands(up) < hands(quiet) - 150000, say("and missing at work: %.0f thousand", double(hands(quiet) - hands(up)) / 1000));
        Economy at_war = up, home = up;
        home.recall(0), home.day({});
        check(home.recalled() == 0 && std::llabs(home.reserve() - quiet.reserve()) < 20000, "sent home they are the reserve again");
        Economy other_war = quiet;
        check(std::llabs(at_war.mobilise() - other_war.mobilise()) < 60000 && at_war.recalled() == 0, "and a war after it calls up as many as without it");
        // What the navies say of the trade: half the ore ships come, and overseas a twentieth through the blockade, whatever the calendar has.
        const int oil = D.route("overseas_oil"), narvik = D.route("narvik");
        const auto yearOf = [&](Economy x, int half, int through) { for (int i = 0; i < 365; ++i) { if (half >= 0) x.flow(narvik, half), x.flow(oil, through); x.day({}); } return x; };
        const Economy all = yearOf(quiet, -1, -1), same = yearOf(quiet, 1000, 1000), hunted = yearOf(quiet, 500, 50);
        check(same.months().back().stock[Ore] == all.months().back().stock[Ore], "ships that all arrive change nothing");
        check(hunted.months().back().imported[Petrol] < all.months().back().imported[Petrol] * 7 / 10 && hunted.months().back().imported[Ore] < all.months().back().imported[Ore], "ships that are sunk or held up are missing");
        Economy shut = quiet;
        shut.route(oil, false);
        check(!shut.running(oil), "shut by an event"), shut.flow(oil, 50);
        check(shut.running(oil) && shut.sailed(oil) && D.routes[size_t(oil)].blockade && !D.routes[size_t(narvik)].blockade, "but the navies know better");
        // What he settled for one autumn ends with it, though history has no line for it.
        const auto once = [&](Economy& x) { if (x.today() == dayOf({1936, 10, 2})) decree(x, "plan.most", 3, dayOf({1937, 1, 1})); };
        const Economy cut36 = run(p, dayOf({1936, 12, 20}), once), after = run(p, dayOf({1937, 1, 20}), once);
        check(cut36.policy.most == 3 && after.policy.most == p.start.most, say("half an autumn's divisions, and the next year as planned: %.0f", after.policy.most));
        Economy signed_ = quiet;                                // and with it for one who follows no history any more
        signed_.policy.most = 7, decree(signed_, "plan.most", 2, signed_.today() + 30), decree(signed_, "plan.most", 1, signed_.today() + 40);
        for (int i = 0; i < 45; ++i) { lapse(p, signed_); if (i == 35) check(signed_.policy.most == 1, "his second answer takes the place of the first"); signed_.day({}); }
        check(signed_.policy.most == 7, say("then it is what it was in his own plan: %.0f", signed_.policy.most));
        // The page of a year.
        const auto page = yearly(base, p, 1937), none37 = yearly(base, p, 1940);
        for (auto& r : page) if (r.name == "Raw steel") check(std::fabs(r.now - sum(base, "steel", 1937) / 1000) < .01 && std::fabs(r.before - sum(base, "steel", 1936) / 1000) < .01 && std::fabs(r.history - 19.356) < .01, say("steel of 1937 on the year's page: %.1f, in history %.1f", r.now, r.history));
        check(page.size() == 18 && std::all_of(page.begin(), page.end(), [](auto& r) { return r.now >= 0; }) && std::all_of(none37.begin(), none37.end(), [](auto& r) { return r.now < 0; }), "every line has a figure, and a year to come has none");
        check(recordOf(D, 1937).size() >= 12, "and it has its record");
        // Every month has its record, and the reckoning of a war that began here knows them.
        std::set<int> told;
        for (auto& x : D.facts) if (x.by.empty()) told.insert(x.month);
        for (int m = monthOf(D.begins); m < kBase; ++m) check(told.count(m), "nothing is told of " + monthName(m));
        for (auto& x : f.data->facts) check(x.month >= kBase, "the war's record begins with the war");
        // Saved in peace and after mobilisation.
        for (const Economy* x : {&base, &e}) {
            Economy l;
            check(l.load(x->save(), p.data) && l.hash() == x->hash(), "an economy of 1936 is saved");
            Economy a = *x;
            for (int i = 0; i < 40; ++i) a.day({}), l.day({});
            check(a.hash() == l.hash(), "and goes on the same");
        }
        // The war after it. Not fitted: the shares are those that were found for the other start.
        const Economy on = run(p, dayOf({1943, 1, 1})), old = run(f, dayOf({1943, 1, 1}));
        for (const char* id : {"steel", "ammo", "tanks", "aircraft"}) std::printf("%s of 1940 and 1942 out of 1936, against the war's own start: %.0f and %.0f per cent.\n", id, 100 * sum(on, id, 1940) / sum(old, id, 1940), 100 * sum(on, id, 1942) / sum(old, id, 1942));
        check(sum(on, "steel", 1942) > sum(old, "steel", 1942) * .6, "the works go on in the war");
        // Begun in 1936, its war is told as a war: whose hands do the work, and by what force.
        std::string war42;
        for (auto& l : on.report(*on.month(monthOf(dayOf({1942, 3, 1}))))) war42 += l + "\n";
        check(war42.find("Forced labour") != std::string::npos && war42.find("came for wages") == std::string::npos && war42.find("labour exchanges") == std::string::npos, "Germany out of 1936: forced labour is called so in the reports of its war");
    }

    // Other countries on the same engine (docs/accounts.md). That they make what history made is fitted: shares of steel and floor, and the men of the first
    // day. What counts is what they do when the war leaves history.
    for (const char* id : {"FR", "GB"}) {
        Files c;
        std::string why;
        const std::string at = folder + "/../countries/" + id + "/economy";
        check(load(at, c, why), std::string(id) + ": " + why);
        if (!why.empty()) continue;
        const Data& D = *c.data;
        const int may = dayOf({1940, 6, 1});
        const Economy e = run(c, may);
        const auto sum = [&](const Economy& x, const char* series, int from, int to) { double v = 0, all = 0; for (int m = from; m <= to; ++m) if (auto* q = x.month(m)) value(x, *q, series, v), all += v; return all; };
        const int first = monthOf(D.begins), last = monthOf(may) - 1;
        for (const char* series : {"steel", "ammo", "tanks", "aircraft"}) {
            double was = 0;
            for (int m = first; m <= last; ++m) for (auto& h : c.history) if (h.id == series && m >= h.from && m <= h.to) { was += h.value; break; }
            const double is = sum(e, series, first, last);
            check(std::fabs(is / was - 1) < .25, std::string(id) + ", fitted: " + series + say(" to May 1940 %.0f, in history %.0f", is, was));
        }
        check(e.trades() && !e.peace() && e.now().exchange < D.get("exchange") && e.currency() < 99, std::string(id) + say(" buys abroad while it is at war, and its gold goes: months left %.0f", e.currency()));
        const auto other = [&](auto&& what) { return run(c, may, what); };
        const Economy shut = other([&](Economy& x) { for (size_t i = 0; i < D.routes.size(); ++i) if (D.routes[i].mat == Petrol || D.routes[i].design >= 0) x.flow(int(i), 100); });
        check(shut.stock(Petrol) < e.stock(Petrol) / 2, std::string(id) + say(" with its tankers sunk: petrol in store %.0f, not %.0f thousand tonnes", double(shut.stock(Petrol)) / 1e6, double(e.stock(Petrol)) / 1e6));
        int64_t came = 0, come = 0;
        for (int m = first; m <= last; ++m) for (size_t i = 0; i < D.designs.size(); ++i) came += e.month(m)->shipped[i], come += shut.month(m)->shipped[i];
        check(came > 20000 && come * 4 < came, std::string(id) + say(" and hardly an aircraft from America: %.0f, not %.0f", double(come) / 1000, double(came) / 1000));
        int64_t least = 1000;
        for (int m = first; m <= last; ++m) least = std::min<int64_t>(least, e.month(m)->ration);
        check(least > 850, std::string(id) + ": what comes in every month is eaten and not kept for the last day before the harvest: rations of the worst month, thousandths " + std::to_string(least));
        size_t worst = 0;
        for (size_t i = 0; i < D.regions.size(); ++i) if (D.regions[i].share[Steelworks] > D.regions[worst].share[Steelworks]) worst = i;
        const Economy lost = other([&](Economy& x) { if (x.today() > dayOf({1939, 12, 1})) x.hold(int(worst), 0); });
        check(sum(lost, "steel", last - 3, last) < sum(e, "steel", last - 3, last) * (1100 - D.regions[worst].share[Steelworks]) / 1000, std::string(id) + " without " + D.regions[worst].name + say(": steel of four months %.0f, not %.0f", sum(lost, "steel", last - 3, last), sum(e, "steel", last - 3, last)));
        const Economy tanks = other([&](Economy& x) { x.policy.urgent = 1 << UrgentTanks; });
        check(sum(tanks, "tanks", first, last) > sum(e, "tanks", first, last) * 1.1, std::string(id) + say(" tanks before all else: %.0f, not %.0f", sum(tanks, "tanks", first, last), sum(e, "tanks", first, last)));
        Economy copy;
        check(copy.load(e.save(), c.data) && copy.hash() == e.hash(), std::string(id) + ": saved");
        // What an answer had settled for a time does not come back over a plan that was signed after it.
        Economy later = e;
        decree(later, "steel.tanks", 222, later.today() + 20);
        Policy plan = later.policy;
        set(plan, D, "steel.tanks", 333), set(plan, D, "steel.guns", 44), later.sign(plan);
        for (int i = 0; i < 40; ++i) lapse(c, later), later.day({});
        check(later.policy.steel[ForTanks] == 333 && later.policy.steel[ForGuns] == 44, std::string(id) + ": what he signs after an answer stays");
        int named = 0, own = 0;
        for (auto& x : D.facts) named += !x.by.empty(), own += x.own && !x.by.empty();
        check(own >= 5 && own < named, std::string(id) + say(": %.0f entries of the record are its own though others are named beside it", own));
        for (auto& l : conference(e, e.policy).office) check(l.without.find("U-boat") == std::string::npos && l.without.find("neutral") == std::string::npos, std::string(id) + ": the conference speaks of its own ships and trade");
        std::string all;
        for (auto& l : e.report(*e.month(last))) { if (l == D.names.weak) continue; if (l.rfind("From the record", 0) == 0) break; all += l + "\n"; }
        check(all.find("German") == std::string::npos && all.find("Reichsmark") == std::string::npos && all.find("U-boat") == std::string::npos, std::string(id) + ": its report speaks of itself");
    }

    // Countries whose books begin in peace and whose small wars do not end it (docs/accounts.md): what history made comes out of history's decisions from both starts; other decisions
    // lead elsewhere; and nobody's word moves the number of those who are made to work by force.
    struct Land { const char* id; const char* start; const char* until; const char* foe; std::vector<const char*> marks; };
    for (const Land& l : std::vector<Land>{{"SU", "1936-01-01", "1941-06-01", "Germany", {"steel", "made.coal", "tanks", "aircraft", "ammo", "kind.truck", "kind.heavy_howitzer"}}, {"SU", "1939-09-01", "1941-06-01", "Germany", {"steel", "made.coal", "tanks", "aircraft", "ammo", "kind.truck", "kind.heavy_howitzer"}},
            {"GB", "1936-01-01", "1939-09-01", "Germany", {"steel", "made.coal", "exports", "kind.truck"}},
            {"IT", "1936-01-01", "1940-06-01", "United Kingdom", {"steel", "imported.coal", "made.aluminium", "aircraft", "ammo", "kind.truck", "kind.field_gun"}}, {"ES", "1939-09-01", "1941-12-31", "United Kingdom", {"made.coal", "steel", "exports", "imported.petrol", "ammo"}},
            {"IT", "1939-09-01", "1940-06-01", "United Kingdom", {"steel", "imported.coal", "made.aluminium", "aircraft", "ammo", "kind.truck", "kind.field_gun"}},
            {"JP", "1936-01-01", "1941-12-01", "United Kingdom", {"steel", "made.coal", "imported.coal", "tanks", "aircraft", "ammo", "kind.truck"}}, {"JP", "1939-09-01", "1941-12-01", "United Kingdom", {"steel", "imported.coal", "aircraft", "ammo", "kind.truck"}},
            {"CN", "1936-01-01", "1937-07-01", "Japan", {"steel", "made.coal", "exports", "ammo"}}}) {
        Files c;
        std::string why;
        const std::string id = std::string(l.id) + " " + std::string(l.start, 4);
        check(load(folder + "/../countries/" + l.id + "/economy", c, why, l.start), id + ": " + why);
        if (!why.empty()) continue;
        const Data& D = *c.data;
        int until = 0;
        readDate(l.until, until);
        const Economy e = run(c, until);
        const int first = monthOf(D.begins), last = monthOf(until) - 1;
        const auto sum = [&](const Economy& x, const char* series, int from, int to) { double all = 0; for (int m = from; m <= to; ++m) if (auto* q = x.month(m)) { double v = 0; value(x, *q, series, v), all += v; } return all; };
        check(e.peace() && e.trades(), id + ": its small wars have not ended its peace");
        std::printf("%s:", id.c_str());
        for (const char* k : l.marks) {
            double was = 0, is = 0;
            for (int m = first; m <= last; ++m) for (auto& h : c.history) if (h.id == k && m >= h.from && m <= h.to) { double v = 0; value(e, *e.month(m), k, v), was += h.value, is += v; break; }
            check(was > 0 && std::fabs(is / was - 1) < .10, id + ", fitted: " + k + say(" over the whole span %.0f, in history %.0f", is, was));
            std::printf(" %s %+.0f %%", k, 100 * (is / was - 1));
        }
        std::printf("\n");
        for (auto& h : c.history) if (h.id == "service.army" && h.to <= last) { double v = 0; value(e, *e.month(h.to), h.id, v), check(std::fabs(v / h.value - 1) < .06, id + ": men under arms in " + monthName(h.to) + say(" %.2f million, in history %.2f", v, h.value)); }
        int64_t least = 1000;
        for (auto& m : e.months()) least = std::min<int64_t>(least, m.ration);
        std::printf("%s: bread of the worst month %lld thousandths\n", id.c_str(), static_cast<long long>(least));
        // What he orders is made.
        const Economy tanks = run(c, until, [&](Economy& x) { x.policy.urgent = 1 << UrgentTanks; }), air = run(c, until, [&](Economy& x) { x.policy.urgent = 1 << UrgentPlanes; });
        if (sum(e, "tanks", first, last) > 100) check(sum(tanks, "tanks", first, last) > sum(e, "tanks", first, last) * (sum(e, "tanks", first, last) > 1000 ? 1.1 : 1.02) && sum(tanks, "aircraft", first, last) < sum(e, "aircraft", first, last) && sum(air, "aircraft", first, last) > sum(e, "aircraft", first, last) * 1.08,
            id + say(": tanks before all else %.0f, not %.0f", sum(tanks, "tanks", first, last), sum(e, "tanks", first, last)) + say("; aircraft first %.0f, not %.0f", sum(air, "aircraft", first, last), sum(e, "aircraft", first, last)));
        // Those who are made to work by force: their number is the record's, whatever he decides, and no key sets it.
        for (auto& [key, v] : list(e.policy, D)) check(key.find("foreign") == std::string::npos && key.find("camp") == std::string::npos && key.find("forced") == std::string::npos, id + ": nobody's hand is on forced labour: " + key);
        for (int m = first; m <= last; ++m) {
            int64_t a = 0, b = 0, had = D.foreign(m), parts = 0;
            for (int p = 0; p < kPools; ++p) a += e.month(m)->foreign[p], b += tanks.month(m)->foreign[p], parts += D.foreignShare[p];
            check(a == b && std::llabs(a - had * parts / 1000) < 10, id + say(": the count of the forced is the record's: %.0f thousand", double(a) / 1000));
        }
        if (D.foreign(first) > 0) { std::string all; for (auto& x : e.report(*e.month(last))) all += x + "\n"; check(!D.names.forced.empty() && all.find(D.names.forced) != std::string::npos && all.find("Forced labour: ") != std::string::npos, id + ": and its report says who they are and who makes them work"); }
        // What it sells goes out of the stores; nobody sells what he has not got.
        size_t sale = D.routes.size();
        for (size_t i = 0; i < D.routes.size(); ++i) if (D.routes[i].design < 0 && D.routes[i].month[0] < 0 && e.running(int(i)) && D.routes[i].price > 0) sale = i;
        if (sale < D.routes.size()) {
            const Economy kept = run(c, until, [&](Economy& x) { if (x.today() > until - 200) x.route(int(sale), false); });
            check(kept.stock(D.routes[sale].mat) > e.stock(D.routes[sale].mat) && double(kept.now().clearing + kept.now().exchange) / 1000 + sum(kept, "imports", last - 6, last) < double(e.now().clearing + e.now().exchange) / 1000 + sum(e, "imports", last - 6, last), id + ": " + D.routes[sale].name + say(" kept at home: %.0f in store, not %.0f thousand tonnes, and less to pay with", double(kept.stock(D.routes[sale].mat)) / 1e6, double(e.stock(D.routes[sale].mat)) / 1e6));
        }
        // Its great war: the reserve comes, its own decisions for the war hold, and works that are taken down in time work again elsewhere.
        const int war = until + 21;
        const Economy fights = run(c, war + 330);
        int moves = 0;
        for (auto& r : D.regions) moves += r.moves;
        if (std::any_of(c.events.begin(), c.events.end(), [&](auto& x) { return x.key == "war" && x.war == l.foe && x.day <= war + 30; })) {
            check(!fights.peace() && fights.strength(Army) > e.strength(Army) * 5 / 4 && (c.called.empty() || fights.policy.week != e.policy.week), id + say(": in its war %.1f million under arms, not %.1f", double(fights.strength(Army)) / 1e6, double(e.strength(Army)) / 1e6));
            if (moves) {
                Files stay = c;
                auto d = std::make_shared<Data>(D), w = std::make_shared<Data>(*D.war);
                for (auto& r : d->regions) r.moves = 0;
                for (auto& r : w->regions) r.moves = 0;
                d->war = w, stay.data = d;
                const Economy lost = run(stay, war + 330);
                const int end = monthOf(war + 330) - 1;
                check(sum(fights, "tanks", end - 2, end) > sum(lost, "tanks", end - 2, end) * 1.1, id + say(": works that were sent away in time: %.0f tanks in three months a year later, %.0f without them", sum(fights, "tanks", end - 2, end), sum(lost, "tanks", end - 2, end)));
            }
        }
        Economy copy;
        check(copy.load(e.save(), c.data) && copy.hash() == e.hash(), id + ": saved");
        std::string all;
        for (auto& x : e.report(*e.month(last))) { if (x == D.names.weak) continue; if (x.rfind("From the record", 0) == 0) break; all += x + "\n"; }
        check(all.find("Reichsmark") == std::string::npos && all.find("U-boat") == std::string::npos && all.find("Reichsbank") == std::string::npos && all.find("The Reich") == std::string::npos, id + ": its report speaks of itself");
    }

    // The other powers.
    {
        int64_t planes = 0, half = 0, armoured = 0;
        for (int d = dayOf({1940, 1, 1}); d <= dayOf({1940, 12, 31}); ++d) {
            for (auto& a : f.others.on("United Kingdom", d, 1000)) if (a.what == "aircraft") planes += a.amount;
            for (auto& a : f.others.on("United Kingdom", d, 500)) if (a.what == "aircraft") half += a.amount;
            for (auto& a : f.others.on("France", d, 1000)) if (a.what == "division:armoured") armoured += a.amount;
        }
        check(planes == 1254 * 12 && std::llabs(half * 2 - planes) < 30, "British aircraft of 1940");
        check(armoured == 4, "four French armoured divisions in 1940");
        for (const char* n : {"Poland", "France", "United Kingdom", "Soviet Union"}) check(!f.others.on(n, first + 5, 1000).empty(), std::string(n) + " has a calendar");
    }

    // What governments look at.
    {
        const Powers& w = f.powers;
        check(std::fabs(w.at("United Kingdom", "steel", monthOf(dayOf({1936, 7, 1}))) - 12210 / 12.0) < 1 && w.at("Atlantis", "steel", 0) < 0, "British steel of 1936");
        check(w.at("France", "steel", monthOf(dayOf({1937, 1, 1}))) > 6708 / 12.0 && w.at("France", "steel", monthOf(dayOf({1937, 1, 1}))) < 7920 / 12.0, "a year's end lies between two years");
        const Might m = might(run(f, first + 40));
        check(m.divisions > 90 && m.steel > 1200000000 && m.men > 4000000 && m.armour > 2500 && m.squadrons > 2500 && m.reserve == 0, say("Germany as others see it: %.0f divisions, %.0f tanks", m.divisions, double(m.armour)));
    }

    // France in peace, 1936. Its steel and its gold are put in (the market of the steelworks, the invisibles); what counts is what other answers do.
    {
        Files c;
        std::string why;
        check(load(folder + "/../countries/FR/economy", c, why, "1936-01-01"), "FR 1936: " + why);
        const int war = dayOf({1939, 9, 1});
        auto other = [&](const std::string& key, int64_t v, int from = 0) { return run(c, war, [&](Economy& x) { if (!key.empty() && x.today() >= from) set(x.policy, *c.data, key, v); }); };
        auto sum = [&](const Economy& x, const char* series, int from, int to) { double all = 0; for (int m = from; m <= to; ++m) if (auto* q = x.month(m)) { double v = 0; value(x, *q, series, v), all += v; } return all; };
        auto month = [](int y, int m) { return monthOf(dayOf({y, m, 1})); };
        const Economy e = other("", 0), franc = other("money", 1000), work = other("week", 48), rest = other("week", 40, dayOf({1938, 9, 1}));
        check(e.peace() && e.trades() && c.data->names.rate < 7, "France of 1936 is at peace and buys abroad, and counts in francs of that year");
        check(franc.now().exchange < e.now().exchange - 2000000 && sum(franc, "exports", month(1937, 1), month(1938, 12)) < sum(e, "exports", month(1937, 1), month(1938, 12)) * .9,
            say("a franc that is not devalued: gold left %.0f, not %.0f million Reichsmark", double(franc.now().exchange) / 1000, double(e.now().exchange) / 1000));
        check(sum(rest, "aircraft", month(1939, 1), month(1939, 8)) < sum(e, "aircraft", month(1939, 1), month(1939, 8)) * .97, say("forty hours to the end: aircraft of 1939 %.0f, not %.0f", sum(rest, "aircraft", month(1939, 1), month(1939, 8)), sum(e, "aircraft", month(1939, 1), month(1939, 8))));
        check(sum(work, "comfort", month(1937, 3), month(1938, 8)) < sum(e, "comfort", month(1937, 3), month(1938, 8)), "and those who went on for forty-eight live worse");
        const Economy arms = run(c, war, [&](Economy& x) { if (x.today() >= dayOf({1936, 9, 7})) for (auto& [k, v] : {std::pair{"steel.tanks", 60}, {"floor.tanks", 90}, {"steel.building", 380}, {"invest.floor", 900}}) set(x.policy, *c.data, k, v); });
        check(sum(arms, "tanks", month(1937, 1), month(1939, 8)) > sum(e, "tanks", month(1937, 1), month(1939, 8)) * 1.5 && sum(arms, "steel", month(1938, 1), month(1938, 12)) > sum(e, "steel", month(1938, 1), month(1938, 12)),
            say("credits for tanks in 1936: %.0f until the war, not %.0f, and the works of 1938 have more to do", sum(arms, "tanks", month(1937, 1), month(1939, 8)), sum(e, "tanks", month(1937, 1), month(1939, 8))));
        std::printf("France 1936 to 1939: tanks %.0f, with credits %.0f; aircraft of 1939 %.0f, at forty hours %.0f, at 48 throughout %.0f; gold %.0f, without devaluation %.0f; steel of 1938 %.0f, with credits %.0f.\n", sum(e, "tanks", month(1936, 1), month(1939, 8)), sum(arms, "tanks", month(1936, 1), month(1939, 8)),
            sum(e, "aircraft", month(1939, 1), month(1939, 8)), sum(rest, "aircraft", month(1939, 1), month(1939, 8)), sum(work, "aircraft", month(1939, 1), month(1939, 8)), double(e.now().exchange) / 1000, double(franc.now().exchange) / 1000, sum(e, "steel", month(1938, 1), month(1938, 12)), sum(arms, "steel", month(1938, 1), month(1938, 12)));
        // The war of 1939, begun out of 1936 and begun on its own first day: the same works, men and money within what we know. Named, not hidden:
        // steel a tenth more (the works keep their men at the call-up), aircraft up to 40 per cent more in winter (more floor stands), shells a third less at first (the filling works begin smaller).
        const int june = dayOf({1940, 6, 1});
        Files own;
        check(load(folder + "/../countries/FR/economy", own, why), "FR: " + why);
        const Economy out = run(c, june), it = run(own, june);
        for (const char* k : {"steel", "made.coal", "ammo", "tanks", "aircraft", "kind.truck", "service.army", "exchange", "stock.copper", "comfort"}) {
            const double x = sum(out, k, month(1939, 11), month(1940, 5)), y = sum(it, k, month(1939, 11), month(1940, 5));
            check(x > y * .65 && x < y * 1.4, std::string("France's war out of 1936 beside its own start, ") + k + say(": %.0f and %.0f", x, y));
        }
        check(!out.peace() && out.warSince() == dayOf({1939, 9, 3}) && out.policy.floor[AmmoShop] == it.policy.floor[AmmoShop] && out.policy.youngest == it.policy.youngest && out.policy.week == 48, "and it takes the decisions of the war");
        const Economy early = run(c, dayOf({1938, 12, 1}), [&](Economy& x) { if (x.today() == dayOf({1938, 3, 14}) && x.peace()) x.mobilise(); });
        check(early.policy.floor[AmmoShop] > 100 && early.policy.week == 48 && early.policy.money == 420, "a war that comes earlier is led like one: floor for shells, the week, and the franc goes its way");
        { std::string war; for (auto& l : out.report(*out.month(month(1940, 1)))) war += l + "\n"; check(war.find("The field army has") != std::string::npos && war.find("labour exchanges") == std::string::npos && war.find("The forces cost") == std::string::npos, "and its report speaks of a war"); }
        // What an answer makes of a dial: by so many per cent of what holds without it, day by day.
        {
            Economy x;
            x.policy = c.start, x.begin(c.data);
            Economy quiet = x, plan = x;
            const int until = dayOf({1938, 7, 1});
            auto to = [&](Economy& q, int day, bool follow) { while (q.today() < day) { if (follow) decide(c, q); else lapse(c, q); q.day({}); } };
            to(x, dayOf({1936, 7, 1}), true), tilt(x, "floor.planes", 140, until);
            to(quiet, dayOf({1938, 3, 5}), true), to(x, dayOf({1938, 3, 5}), true);
            const auto [with, without] = dial(x, "floor.planes");
            check(without == quiet.policy.floor[PlaneShop] && with == (without * 14 + 5) / 10, say("forty parts in a hundred more, of history's %.0f of that day: %.0f", double(without), double(with)));
            tilt(x, "floor.planes", 50, until + 60);
            check(dial(x, "floor.planes").first == (without * 7 + 5) / 10, "two answers, one on top of the other");
            Economy back;
            check(back.load(x.save(), c.data) && dial(back, "floor.planes") == dial(x, "floor.planes"), "saved with his answers");
            to(x, until + 90, true), to(quiet, until + 90, true);
            check(x.policy.floor[PlaneShop] == quiet.policy.floor[PlaneShop], "and when their time is over nothing is left of them");
            tilt(x, "steel.tanks", 80, x.today() + 30);
            check(dial(x, "steel.tanks").first < dial(x, "steel.tanks").second && dial(x, "steel.tanks").first > 0, "a small share moves as well");
            // His own plan: the week and the franc go on as the government has them, all else stays his.
            to(plan, dayOf({1936, 2, 1}), true);
            Policy p2 = plan.policy;
            set(p2, *c.data, "steel.tanks", 77), plan.sign(p2);
            to(plan, dayOf({1937, 9, 1}), false);
            check(plan.policy.week == 40 && plan.policy.money == 575 && plan.policy.steel[ForTanks] == 77, "whoever has his own plan has the forty hours and the devaluation too");
            decree(plan, "week", 46, plan.today() + 100), to(plan, plan.today() + 50, false);
            const bool held = plan.policy.week == 46;
            to(plan, plan.today() + 60, false);
            check(held && plan.policy.week == 40, "unless he has signed another week, for its time");
        }
        Economy copy;
        check(copy.load(e.save(), c.data) && copy.hash() == e.hash(), "FR 1936: saved");
        std::string all;
        for (auto& m : e.months()) for (auto& l : e.report(m)) { if (l.rfind("From the record", 0) == 0) break; if (l != c.data->names.weak) all += l + "\n"; }
        check(all.find("German") == std::string::npos && all.find("Reichsmark") == std::string::npos && all.find("Jew") == std::string::npos && all.find("Reichsbank") == std::string::npos, "FR 1936: its report speaks of itself");
    }

    // Every figure names a source that is listed.
    {
        std::set<std::string> keys;
        auto rows = [&](const std::string& name, auto&& each) {
            std::ifstream in(folder + "/" + name);
            std::vector<std::string> head;
            for (std::string s; std::getline(in, s);) {
                if (s.empty() || s[0] == '#') continue;
                std::vector<std::string> cells;
                std::istringstream l(s + "\t");
                for (std::string x; std::getline(l, x, '\t');) cells.push_back(x);
                if (head.empty()) { head = cells; continue; }
                for (size_t i = 0; i < head.size() && i < cells.size(); ++i) each(head[i], cells[i], s);
            }
        };
        rows("sources.tsv", [&](const std::string& h, const std::string& v, const std::string&) { if (h == "key") keys.insert(v); });
        int figures = 0;
        for (const char* n : {"start.tsv", "designs.tsv", "regions.tsv", "routes.tsv", "types.tsv", "curves.tsv", "pipeline.tsv", "cohorts.tsv", "history.tsv", "nations.tsv", "powers.tsv", "events_history.tsv", "choices_history.tsv"})
            rows(n, [&](const std::string& h, const std::string& v, const std::string& s) { if (h == "source") ++figures, check(v == "fit" || v == "history.tsv" || keys.count(v), std::string(n) + " names no known source: " + s); });
        std::printf("%d figures, each with a source or marked as ours.\n", figures);
    }

    // China builds no tank and no gun, and has books all the same: what it can want is short, and what is promised comes.
    for (const char* start : {"1936-01-01", "1939-09-01"}) {
        Files g;
        const std::string id = std::string("CN ") + start;
        check(load(folder + "/../countries/CN/economy", g, error, start), id + ": " + error);
        Economy e;
        e.policy = g.start, e.begin(g.data);
        Replay replay(g);
        Demand last;
        int day = 0;
        for (readDate(start, day), day += 90; e.today() < day;) last = replay.day(e), e.day(last);
        const auto all = wants(e);
        check(all.size() >= 5 && std::none_of(all.begin(), all.end(), [](auto& w) { return std::string(w.group) == "Tanks"; }), id + ": there is something to want, and no tanks");
        for (auto& w : all) if (std::string(w.group) == "Shell reserves" || std::string(w.group) == "Infantry division") check(e.start(w.of[0]) > 0, id + ": " + title(*g.data, w.of[0]) + " is begun");
        const Outlook o = foresee(g, e, true, 365, last);
        for (int i = 0; i < 365; ++i) decide(g, e), e.day(usual(e, last));
        for (auto& w : e.works()) check(w.done == o.day(w.id), id + ": " + title(*g.data, w) + " comes on the day it was promised for");
    }

    // Programmes of the player: the day they are promised for is the day they are finished, the order counts, nothing comes from nowhere, and without one nothing is different.
    for (const char* land : {"DE", "FR", "GB", "SU", "IT", "ES", "DE36", "FR36", "GB36", "SU36", "IT36", "JP", "JP36"}) {
        const std::string id = land;
        const bool early = id.size() > 2;
        Files g;
        check(load(id.starts_with("DE") ? folder : folder + "/../countries/" + id.substr(0, 2) + "/economy", g, error, early ? "1936-01-01" : "1939-09-01"), id + ": files for the programmes");
        Economy e;
        e.policy = g.start, e.begin(g.data);
        Replay replay(g);
        Demand last;
        const int day = early ? dayOf({1936, 10, 3}) : dayOf({1939, 10, 3});
        while (e.today() < day) last = replay.day(e), e.day(last);
        const auto all = wants(e);
        check(all.size() >= 7, id + ": there is something to want");
        for (auto& w : all) for (auto& k : w.of) {
            const std::string t = title(*g.data, k);
            check(!t.empty() && (k.kind > Work::Turn || (g.data->types[size_t(k.what)].id != "garrison" && g.data->types[size_t(k.what)].id != "static")), id + ": " + t + " may be asked for");
        }
        auto pick = [&](const char* group) { for (auto& w : all) if (w.group == group) return w.of[0]; check(false, id + " has " + group); return Work{}; };
        // What is foreseen is what comes, as long as the fronts ask for what they asked for.
        Economy a = e;
        const int tanks = a.start(pick("Tanks")), division = a.start(pick("Armoured division")), shells = a.start(pick("Shell reserves"));
        check(tanks > 0 && division > 0 && shells > 0 && a.running() == 3, id + ": three programmes run");
        const Outlook o = foresee(g, a, true, 365, last);
        const bool poor = id == "GB36" || id == "ES" || id == "JP36";           // three tanks a month, none at all, a dozen tankettes: an armoured division is not to be had in a year
        check((o.day(tanks) > day || poor) && (o.day(division) > day || poor) && (early || poor || o.day(shells) > day), id + say(": each has its day: %.0f, %.0f, %.0f", o.day(tanks), o.day(division), o.day(shells)));
        Economy run = a, half;
        for (int i = 0; i < 365; ++i) {
            decide(g, run), run.day(usual(run, last));
            if (i == 40) { check(half.load(run.save(), run.data) && half.hash() == run.hash() && half.works().size() == run.works().size(), id + ": programmes are saved"); run = half; }
        }
        for (auto& w : run.works()) check(w.done == o.day(w.id), id + ": " + title(*g.data, w) + " comes on the day it was promised for");
        for (auto& w : run.works()) if (w.kind == Work::Raise && !poor) check(run.formations()[size_t(w.formation)].stage == Formation::Field && run.formations()[size_t(w.formation)].men > 0, id + ": the division stands");
        // The first is served first. With steel in short supply each pays for the other.
        Economy b = e;
        Work first = pick("Tanks"), second = pick("Aircraft");
        first.amount *= 2, second.amount *= 2;
        const int one = b.start(first), two = b.start(second);
        const Outlook before = foresee(g, b, true, 365, last);
        b.rank(two, -1);
        const Outlook after = foresee(g, b, true, 365, last);
        check(b.works()[0].id == two && (after.day(two) >= 0 || poor) && (before.day(two) < 0 || after.day(two) <= before.day(two)) && (after.day(one) < 0 || after.day(one) >= before.day(one) - 3 || poor), id + say(": who is first is not later: %.0f and %.0f days", after.day(two) - day, before.day(two) - day) + say(", the other %.0f and %.0f", after.day(one) - day, before.day(one) - day));
        const Outlook none = foresee(g, e, true, 365, last);
        const int alone = itself(e, none, first);
        check(alone < 0 || (before.day(one) >= 0 && before.day(one) <= alone + (early ? 15 : 2)), id + say(": put first it is not later than by itself: %.0f and %.0f days", before.day(one) - day, alone - day));
        // Stopped, all is as if it had never been begun, but for what was moved.
        Economy c2 = e;
        const int64_t men = c2.trained() + c2.field();
        const int x = c2.start(pick("Infantry division"));
        c2.stop(x);
        check(c2.works().empty() && c2.trained() + c2.field() == men, id + ": a division stopped at once costs nobody");
        // Stopped after three weeks the weapons are in the depots again, as many as if it had never been begun. But of what is sold: a lorry with the division is none that trade could have had.
        auto sells = [&](int i) { return std::any_of(g.data->routes.begin(), g.data->routes.end(), [&](auto& r) { return r.design == i && *std::min_element(std::begin(r.month), std::end(r.month)) < 0; }); };
        Economy with = e, without = e;
        const int gone = with.start(pick("Armoured division"));
        for (int i = 0; i < 21; ++i) with.day(last), without.day(last);
        with.stop(gone);
        int64_t depot = 0, plain = 0, all2 = 0, plain2 = 0;
        for (int i = 0; i < int(g.data->designs.size()); ++i) if (const Kind k = g.data->designs[size_t(i)].kind; k >= FieldGun && k <= Truck && !sells(i)) depot += with.depot(i), plain += without.depot(i), all2 += with.depot(i) + with.fielded(i), plain2 += without.depot(i) + without.fielded(i);
        check(std::llabs(depot - plain) <= 40000 + plain / 50 && std::llabs(all2 - plain2) < 20000 + plain2 / 100, id + say(": weapons in the depots after a division was stopped: %.0f, without it %.0f", double(depot) / 1000, double(plain) / 1000));
        // Shells are not laid by twice.
        Economy s2 = e;
        const Work lay = pick("Shell reserves");
        const int s1 = s2.start(lay);
        check(s2.start(lay) == s1 && s2.running() == 1 && s2.works()[0].amount == lay.amount * 2, id + ": a second order of shells makes the first longer");
        // What is turned into something smaller hands back what is over.
        for (size_t i = 0; i < e.formations().size(); ++i) if (const auto into = turnsInto(*g.data, e.formations()[i].type, day); e.formations()[i].stage == Formation::Field && !into.empty()) {
            Economy t = e;
            t.refit(int(i), 1000);
            auto count = [&](const Economy& x) { int64_t n = 0; for (int k = 0; k < int(g.data->designs.size()); ++k) n += x.depot(k) + x.fielded(k); return n; };
            const int64_t people = t.trained() + t.formations()[i].men, pieces = count(t);
            Work w;
            w.kind = Work::Turn, w.what = into[0], w.formation = int(i);
            const Work& r2 = (t.start(w), t.works().back());
            const Formation& now2 = t.formations()[i];
            const Pattern& to = g.data->patterns[size_t(now2.pattern)];
            bool over = false;
            for (int k = 0; k < kKinds; ++k) over |= now2.have[k] > int64_t(to.need[k]) * 1000;
            check(r2.kind == Work::Turn && now2.men <= t.full(to) && !over && t.trained() + now2.men == people && count(t) == pieces, id + ": a " + noun(*g.data, e.formations()[i].type) + " turned into a " + noun(*g.data, into[0]) + " keeps no more than it needs, and nothing is lost");
        }
        // Struck off, new workshops free the place, and what goes first is nothing any more; nor does an old plan bring it back.
        Economy f2 = e;
        const int shop = f2.start(pick("Factory space"));
        const Policy old = f2.policy;
        for (int i = 0; i < 45; ++i) f2.day(last);
        f2.stop(shop);
        check(f2.running() == 0 && f2.start(pick("Tanks")) > 0, id + ": struck off, the works free his place");
        f2.stop(f2.works().back().id), f2.sign(old);
        check(std::all_of(std::begin(f2.policy.first), std::end(f2.policy.first), [](int v) { return v == 0; }), id + ": and nothing goes first any more");
        Economy d2 = e;
        for (int i = 0; i < kPlaces; ++i) check(d2.start(pick("Infantry division")) > 0, id + ": five at a time");
        check(d2.start(pick("Shell reserves")) < 0, id + ": and no sixth");
        const Outlook five = foresee(g, d2, true, 365, last);
        check(five.day(1) > 0 && (five.day(2) < 0 || five.day(2) >= five.day(1) + 14) && (five.day(5) < 0 || five.day(5) >= five.day(1) + 60), id + say(": five divisions are not taught in the time of one: %.0f, %.0f, %.0f", five.day(1) - day, five.day(2) - day, five.day(5) - day));
        // None begun: byte for byte what it was.
        Economy q = e, r = e;
        for (int i = 0; i < 60; ++i) q.day(last), r.day(last);
        check(q.hash() == r.hash() && q.save() == r.save(), id + ": without programmes nothing changes");
    }

    // On the first day nobody has asked for anything yet. What is reckoned with then is history's demand, and nearer to what comes than nothing at all.
    for (const char* land : {"DE", "FR", "GB"}) {
        const std::string id = land;
        Files g;
        check(load(id == "DE" ? folder : folder + "/../countries/" + id + "/economy", g, error), id + ": files for the first day");
        Economy e;
        e.policy = g.start, e.begin(g.data);
        for (auto& w : wants(e)) for (auto& k : w.of) if (k.kind == Work::Store) {
            const int one = e.start(k);
            const int reckoned = foresee(g, e, true, 365, soon(g, e, {}, 0)).day(one), nothing = foresee(g, e, true, 365, Demand{}).day(one);
            Economy real = e;
            Replay replay(g);
            while (real.today() < e.today() + 365 && real.works()[0].done < 0) { const Demand d = replay.day(real); real.day(d); }
            const int day = real.works()[0].done < 0 ? e.today() + 365 : real.works()[0].done, a = std::abs((reckoned < 0 ? e.today() + 365 : reckoned) - day), b = std::abs((nothing < 0 ? e.today() + 365 : nothing) - day);
            std::printf("%s, first day: %s after %d days; reckoned %d, with fronts that ask for nothing %d\n", land, title(*g.data, k).c_str(), day - e.today(), reckoned < 0 ? -1 : reckoned - e.today(), nothing < 0 ? -1 : nothing - e.today());
            check(a <= b, id + ": on the first day the fronts are reckoned with");
        }
        const auto all = soon(g, e, {}, 0), none = soon(g, e, {}, 60);
        int64_t x = 0, y = 0;
        for (auto& f2 : all.front().front) for (int64_t s : f2.shells) x += s;
        for (auto& f2 : none.front().front) for (int64_t s : f2.shells) y += s;
        check((x > 0 || id != "DE") && y == 0 && none.size() == 1, id + ": later what the fronts ask for themselves is all there is");
    }

    // The quiet months: every question has a price for every answer that is offered, the standing one changes nothing, the others do, and what came of them is told once their day has come.
    for (const char* land : {"DE", "FR", "GB"}) {
        const std::string id = land;
        Files g;
        check(load(id == "DE" ? folder : folder + "/../countries/" + id + "/economy", g, error), id + ": files for the winter");
        const int spring = dayOf({1940, 6, 20});
        Economy silent, spoken;
        int put = 0;
        for (Economy* e : {&silent, &spoken}) {
            e->policy = g.start, e->begin(g.data);
            Replay replay(g);
            while (e->today() < spring) {
                const Demand asks = replay.day(*e);
                e->day(asks);
                for (auto q : winter(*e)) {
                    write(q, *e, asks);
                    if (q.answers.size() < 2) { e->settle(q.code); continue; }
                    std::string all = q.title + q.text;
                    for (auto& a : q.answers) check(!a.price.empty() && (&a == &q.answers[0] || (a.price.find("More: ") != std::string::npos && a.price.find("Less: ") != std::string::npos)), id + ": " + q.title + ": " + a.word + " has a gain and a price"), all += a.word + a.price;
                    check(all.find("oreign") == std::string::npos && all.find("risoner") == std::string::npos && all.find("Jew") == std::string::npos, id + ": a question about what nobody may choose");
                    const auto before = list(e->policy, *g.data);
                    answer(*e, q, e == &silent ? 0 : 1), ++put;
                    check((list(e->policy, *g.data) == before) == (e == &silent), id + ": the standing answer changes nothing, the others do");
                }
            }
        }
        Economy as = silent;                                    // the same without any question
        as = run(g, spring);
        check(as.now().stock[Steel] == silent.now().stock[Steel] && as.now().shellStock[0] == silent.now().shellStock[0], id + ": silence is history");
        int came = 0;
        for (auto& k : spoken.echoes()) if (k.came >= 0) ++came, check(!echoWords(*g.data, k).empty() && !echoTitle(k.code).empty() && k.day <= spring, id + ": what came of it is said");
        check(put >= 12 && came >= 1, id + say(": questions put from October to June: %.0f, told what came of them: %.0f", put / 2, came));
        Economy back;
        check(back.load(spoken.save(), spoken.data) && back.hash() == spoken.hash() && back.echoes().size() == spoken.echoes().size(), id + ": his answers and what was reckoned are saved");
        std::printf("%s: %d questions of the quiet months to June 1940, %d echoes.\n", land, put / 2, came);
    }

    int far = 0;
    for (auto& r : c.rows) if (std::fabs(r.run / r.history - 1) > .20) { if (!far++) std::printf("More than 20 %% off the sources:"); std::printf(" %s %s %+.0f %%;", r.series.c_str(), monthName(r.from).c_str(), 100 * (r.run / r.history - 1)); }
    std::printf("\n%d checks passed, %d failed\n", passed, failed);
    return failed != 0;
}
