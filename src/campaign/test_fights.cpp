// The war as battles of companies, on the real map: the books balance, everybody is in one battle at a time, threads and
// saving change nothing. Needs the map: WW2_DATA or ~/ww2-data.
#include "fights.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>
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

    {   // Tczew: its two bridges go on the first morning, together, because the enemy stands at the river; by the theatre's rules, and as well where battles are fought.
        int gone = 0, failed = 0, wrong = 0;
        for (uint64_t seed = 1; seed <= 16; ++seed) {
            Campaign w;
            std::vector<std::string> n;
            if (!readStart(files, world, ground, w, error, n)) break;
            w.seed = seed, w.companies = seed % 8 == 0;
            battlefield::Fights f(world, layout);
            if (w.companies) f.hour(w);
            while (w.since() < 20) { if (w.companies) f.until(w.hour * 60 + 60, 4); w.step(); if (w.companies) f.hour(w); }
            std::vector<int> at;
            for (auto& b : w.bridges) if (b.state == Campaign::Bridge::Blown) at.push_back(b.since % 1440);
            gone += at.size() == 2, failed += at.empty(), wrong += at.size() == 1 || (at.size() == 2 && (at[0] != at[1] || at[0] < 5 * 60 || at[0] > 9 * 60));
        }
        check(gone >= 12 && gone + failed == 16 && !wrong, "the bridges at Tczew are blown on the first morning, in wars of sixteen", gone);
    }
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
    {   // An airfield under a battle, mown and levelled: only the picture has it. The battle, the roads and the land the campaign reads are the same.
        struct Point_ { double x, y; };
        auto fought = [&](uint64_t& land) {
            Campaign a = c;
            deploy::Chart chart(world);
            auto all = battlefield::clashes(a, germany);
            auto f = battlefield::raise(world, chart, layout, a, all.at(0), error);
            if (!f.battle) return std::pair<std::string, Point_>{};
            for (int m = 0; m < 120; ++m) f.battle->step();
            const double x = f.tie.x, y = f.tie.y;
            land = 0;
            for (int k = 0; k < 4000; ++k) land = land * 1099511628211ull + uint64_t(world.height(x + k % 64 * 250, y + k / 64 * 250.0) * 1000) * 16 + world.cover(x + k % 64 * 250, y + k / 64 * 250.0);
            for (auto& l : world.roads(x, y, x + 16e3, y + 16e3)) for (double v : l.xy) land = land * 31 + uint64_t(int64_t(v * 10));
            const auto bytes = f.battle->save();
            return std::pair<std::string, Point_>{std::string(bytes.begin(), bytes.end()), {x, y}};
        };
        uint64_t before = 0, after = 0;
        const auto [bare, at] = fought(before);
        std::vector<map::Plot> fields;
        for (int j = 0; j < 12; ++j) for (int i = 0; i < 12; ++i) fields.push_back({i % 2 ? map::Plot::Yard : map::Plot::Field, at.x + 700 + i * 1300, at.y + 700 + j * 1300, 0.4f, 600, 600});
        world.setPlots(world.plan(fields, nullptr));
        const auto mown = fought(after).first;
        double moved = 0;
        for (auto& p : fields) moved = std::max(moved, std::fabs(double(world.drawnHeight(p.x + 300, p.y) - world.height(p.x + 300, p.y))));
        check(!bare.empty() && moved > 0.5, "airfields under a battle: metres the picture's ground is moved at most", moved);
        check(bare == mown && before == after, "and two hours of that battle, to the last byte the same", double(mown.size()));
        world.setPlots(nullptr);
    }
    {   // The war and a battle of its own agree about a bridge, hour by hour: his wish, and what he has heard (92, 94).
        Campaign a = c;
        a.companies = true, a.player = germany;
        battlefield::Fights f(world, layout);
        f.hour(a);
        int his = -1;
        size_t at = 0;
        for (; at < f.list.size() && his < 0; ++at) for (auto& m : f.list[at].members) if (a.units[size_t(m.unit)].nation == germany) his = int(m.side);
        check(his >= 0, "a battle of his is on", double(f.list.size()));
        if (his >= 0) {
            const int id = f.list[at - 1].id;
            uint8_t foe = 0;
            for (auto& m : f.list[at - 1].members) if (int(m.side) != his) foe = a.units[size_t(m.unit)].nation;
            sim::Battle& b = *f.find(id)->battle;
            const int due = b.tick + 200;
            const int cell = a.units[size_t(f.list[at - 1].members[0].unit)].cell;
            auto both = [&](uint64_t n, sim::Bridge::State s, int side) {
                sim::Bridge q;
                q.id = n, q.x = 3000 + int(n) * 500, q.y = 3000, q.length = 40, q.state = s, q.by = sim::Side(side), q.since = b.tick - 5, q.known = s == sim::Bridge::Blown ? uint8_t(1 << side) : uint8_t(0);
                b.add({q});
                Campaign::Bridge w;
                w.id = n, w.cell = cell, w.state = s == sim::Bridge::Blown ? Campaign::Bridge::Blown : Campaign::Bridge::Prepared, w.nation = side == his ? germany : foe, w.length = 40, w.since = q.since, w.battle = true;
                a.bridges.insert(std::lower_bound(a.bridges.begin(), a.bridges.end(), n, [](auto& x, uint64_t y) { return x.id < y; }), w);
            };
            auto war_ = [&](uint64_t n) -> Campaign::Bridge& { return *std::find_if(a.bridges.begin(), a.bridges.end(), [&](auto& x) { return x.id == n; }); };
            auto here = [&](uint64_t n) -> sim::Bridge& { auto& l = f.find(id)->battle->bridges; return *std::find_if(l.begin(), l.end(), [&](auto& x) { return x.id == n; }); };
            both(1, sim::Bridge::Blown, 1 - his), both(2, sim::Bridge::Blown, 1 - his), both(3, sim::Bridge::Prepared, his), both(4, sim::Bridge::Prepared, his);
            war_(1).told = true;
            here(3).spared = uint8_t(1 << his), war_(3).fuse = war_(4).fuse = due;
            f.hour(a);
            check(here(1).known >> his & 1, "what the war has told him his side in the battle knows (94)", here(1).known);
            check(!(here(2).known >> his & 1) && !war_(2).told, "    and what it has not, neither", here(2).known);
            check(here(3).fuse < 0 && war_(3).fuse == Campaign::kHeld, "a bridge he wants to stand gets no minute from the war (92)", here(3).fuse);
            check(here(4).fuse == due, "    another does", here(4).fuse);
            here(3).spared = 0, f.hour(a);
            check(war_(3).fuse == -1, "    and when he lets it go again it is as any other (92)", war_(3).fuse);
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
    {   // Tanks lent by a corps come as many as there are left; and what breaks down is booked by halves, however it falls into the hours.
        Campaign a = c;
        a.companies = true;
        for (auto& t : a.troops) if (a.troopTypes[size_t(t.type)].arm == TroopType::Tank) t.tanks = std::min<int16_t>(t.tanks, 3);
        // Poland's battalions stand far back that morning: each goes to a division of its own country that is about to fight.
        auto tank = [&](const Troop& t) { return a.troopTypes[size_t(t.type)].arm == TroopType::Tank; };
        for (auto& k : battlefield::clashes(a, germany)) for (auto* side : {&k.attackers, &k.defenders}) for (int d : *side) {
            if (std::any_of(a.troops.begin(), a.troops.end(), [&](auto& t) { return tank(t) && t.with == d; })) continue;
            for (auto& t : a.troops) if (tank(t) && t.nation == a.units[size_t(d)].nation && t.there != a.hour) { t.with = d, t.there = a.hour, t.cell = a.units[size_t(d)].cell; break; }
        }
        battlefield::Fights f(world, layout);
        f.hour(a);
        int seen = 0, more = 0;
        auto lentShare = [&]() -> std::pair<battlefield::Fight*, size_t> { for (auto& q : f.list) for (size_t k = 0; k < q.tie.shares.size(); ++k) if (const int t = q.tie.shares[k].troop; t >= 0 && tank(a.troops[size_t(t)])) return {&q, k}; return {nullptr, 0}; };
        for (auto& q : f.list) for (auto& s : q.tie.shares) if (s.troop >= 0 && tank(a.troops[size_t(s.troop)])) {
            int n = 0;
            for (int i : s.companies) n += q.battle->companies[size_t(i)].vehiclesRunning();
            ++seen, more += n != a.troops[size_t(s.troop)].tanks;
        }
        check(seen > 0 && !more, "lent tank battalions, worn down to three, that come with another number", more);
        printf("      of %d\n", seen);
        if (auto [q, k] = lentShare(); q) {
            const int t = q->tie.shares[k].troop;
            for (int h = 0; h < 2; ++h) {                       // one breaks down in each hour, both are still there to be mended
                auto& m = q->battle->companies[size_t(q->tie.shares[k].companies[0])];
                for (int v = 0; v < sim::kKinds; ++v) if (m.running[v] > 0) { --m.running[v], ++m.broken[v]; break; }
                q->battle->changed(), f.hour(a), std::tie(q, k) = lentShare();
                if (!q) break;
            }
            check(a.troops[size_t(t)].tanks == 2, "two of its three break down in two hours: one is booked as lost, left", a.troops[size_t(t)].tanks);
        }
    }
    {   // What comes up by road reaches the companies.
        Campaign a = c;
        a.companies = true;
        for (auto& u : a.units) if (u.nation == germany) u.ammo = 400;
        battlefield::Fights f(world, layout);
        f.hour(a);
        auto shells = [&] { long n = 0; for (auto& q : f.list) for (auto& s : q.tie.shares) if (s.troop < 0 && a.units[size_t(s.unit)].nation == germany) for (int i : s.companies) n += q.battle->companies[size_t(i)].reserve; return n; };
        const long before = shells();
        for (auto& u : a.units) if (u.nation == germany) u.ammo = 900;
        f.hour(a);
        check(before > 0 && shells() > before * 3 / 2, "shells that come up by road reach the companies: per cent of before", double(shells() * 100 / std::max(1L, before)));
    }
    {   // By the theatre's rules, with one battle led in person: saved in the middle of an hour, opened, and both go on alike.
        Campaign a = c;
        battlefield::Fights f(world, layout);
        int who = -1;
        for (auto& k : battlefield::clashes(a, germany)) if (who < 0) who = k.attackers[0];
        const int id = who >= 0 ? f.lead(a, who, a.hour * 60) : 0;
        check(id > 0 && f.lead(a, who, a.hour * 60) == id, "a battle opened for the player, and the same one when he asks again", id);
        const int start = a.hour * 3600;
        f.reach(start + 1990, 2);                               // 33 minutes and a beat
        savefile::File s;
        s.parts = {{"theatre", a.save()}}, f.save(s);
        Campaign b = c;
        battlefield::Fights g(world, layout);
        check(b.load(s.find("theatre")->bytes) && g.load(s) && g.find(id) && g.hash(b) == f.hash(a), "saved between two beats it comes back as it was", id);
        size_t most = 0;
        std::vector<sim::Torn> torn;                            // where shells fell in it
        scenario::Scene at;
        for (int h = 0; h < 7; ++h) {
            for (auto [w, q] : {std::pair<Campaign*, battlefield::Fights*>{&a, &f}, {&b, &g}}) {
                q->until(w->hour * 60 + 60, 2);
                if (q == &f && !f.list.empty()) torn = f.list[0].battle->torn, at = f.list[0].scene;
                w->step(), q->hour(*w);
            }
            most = std::max(most, f.list.size());
        }
        check(g.hash(b) == f.hash(a) && most == 1, "and goes on the same for seven hours, the only one of the war", double(most));
        a.player = b.player = uint8_t(germany);
        f.give(a, id), g.give(b, id);
        std::string word[2];
        for (auto [w, k] : {std::pair<Campaign*, int>{&a, 0}, {&b, 1}}) for (auto& e : w->events) if (e.what == Event::Fought && e.nation == germany && e.text.rfind("The battle ", 0) == 0) word[k] = e.text;
        printf("      %s\n", word[0].c_str());
        check((word[0].find("the position is ours. ") != std::string::npos || word[0].find("the enemy holds the position. ") != std::string::npos || word[0].find(battlefield::kWeStand) != std::string::npos) && word[0].back() == '.' && word[0] == word[1], "he is told whose the place is, what it cost and what decided it, the same after loading", 1);
        size_t there = 0;
        for (auto& t : torn) {
            const double x = at.x + (t.x + 0.5) * 64, y = at.y + (t.y + 0.5) * 64;
            const int square = ground->cellAt(x, y), k = int((y - ground->y0) / 64) % 125 * 125 + int((x - ground->x0) / 64) % 125;
            if (auto* s = a.shelledAt(square)) for (auto& p : *s) there += p.at == k && p.count[0] >= t.count[0] && p.count[1] >= t.count[1] && (t.lit < 0 || (p.lit >= 0 && p.lit <= t.lit));
        }
        check(!torn.empty() && there == torn.size(), "what was shelled in it is on the map now, at the same places: cells", double(there));
        check(f.list.empty() && std::none_of(a.units.begin(), a.units.end(), [](const Unit& u) { return u.state == State::Away; }), "given back, nobody is away any more", 1);
    }
    for (const int how : {1, 0, 2}) {                      // What is won on the field is won on the map: in a game with a player, and only there.
        Campaign a = c;
        const bool his = how, strong = how == 2;                // 2: he stands on it, and the other is far off but unbroken and as many
        a.player = his ? uint8_t(germany) : 0;
        battlefield::Fights f(world, layout);
        const auto all = battlefield::clashes(a, germany);
        const int who = all.empty() ? -1 : all[0].attackers[0], id = who >= 0 ? f.lead(a, who, a.hour * 60) : 0, cell = who >= 0 ? all[0].cell : -1;
        auto* q = f.find(id);
        check(q != nullptr, "a battle to win", id);
        if (!q) break;
        sim::Battle& b = *q->battle;
        int32_t x = 0, y = 0;
        for (auto& h : b.headquarters) if (h.mission == sim::Mission::Attack) x = h.goalX, y = h.goalY;
        const sim::Side side = a.nations[a.units[size_t(who)].nation].name == "Germany" ? sim::Side::Germany : sim::Side::Poland;
        for (size_t i = 0; i < b.companies.size(); ++i) { auto& k = b.companies[i]; if (k.side == side) k.x = x * 10 + int32_t(i % 10) * 500, k.y = y * 10, k.path.clear(); else k.x = 3000, k.y = 3000, k.cohesion = strong ? 1000 : 400, k.path.clear(); if (strong && k.side == side) k.cohesion = 300; if (strong && k.side != side) k.men = int16_t(k.men * 3); }
        b.changed();
        const bool before = a.friends(germany, a.owner[size_t(cell)]);
        f.give(a, id);
        const bool now = a.friends(germany, a.owner[size_t(cell)]);
        if (strong) {
            std::string word;
            for (auto& e : a.events) if (e.what == Event::Fought && e.nation == germany && e.text.rfind("The battle ", 0) == 0) word = e.text;
            printf("      %s\n", word.c_str());
            check(!now && (word.empty() || (word.find(battlefield::kWeStand) != std::string::npos && word.find("the position is ours") == std::string::npos)), "he stands there and the other is still too strong: the square stays theirs, and the diary says how it is", cell);
            continue;
        }
        check(!before && now == his, his ? "he holds the place when he gives the battle back: the square is his" : "in a war without a player nothing of that", cell);
    }
    // Two days of the war, looked at every hour.
    Campaign a = c;
    a.companies = true;
    auto fights = std::make_unique<battlefield::Fights>(world, layout);
    fights->hour(a);
    const int hours = std::getenv("WW2_WEEK") ? 170 : 40;       // a week takes some minutes
    std::map<int, std::vector<int>> falls;                      // [square]: hours at which it changed hands
    std::vector<uint8_t> owned = a.owner;
    int twice = 0, lost = 0, apart = 0, holes = 0, zero = 0, most = 0, shut = 0, leaps = 0;
    double balance = 0;
    std::set<int> ids, danzig;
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
        std::vector<int> cells(a.units.size());
        for (size_t i = 0; i < a.units.size(); ++i) cells[i] = a.units[i].state == State::Away ? a.units[i].cell : -1;
        hour(a, *fights, 4);
        for (size_t i = 0; i < cells.size(); ++i) leaps += cells[i] >= 0 && a.units[i].state == State::Away && ground->apart(cells[i], a.units[i].cell) > 1;
        for (auto& f : fights->list) {                          // every battle can be opened again from what it writes, at every hour
            sim::Battle again;
            again.ground = f.battle->ground;
            shut += !again.load(f.battle->save()) || again.hash() != f.battle->hash();
        }
        // What the countries write down as lost is what is missing in their divisions. Not at the hours when men come.
        if (a.hour % 24 != 0 && a.units.size() == men.size()) for (size_t n = 0; n < gone.size(); ++n) if (a.nations[n].name == "Germany" || a.nations[n].name == "Poland") {
            int64_t less = 0;
            for (size_t i = 0; i < men.size(); ++i) if (a.units[i].nation == n) less += men[i] - a.units[i].men;
            for (size_t i = 0; i < troops.size(); ++i) if (a.troops[i].nation == n) less += troops[i] - a.troops[i].men;
            if (std::getenv("WW2_FIGHTS") && less != written(n) - gone[n]) printf("      hour %d %s: missing %lld, written %lld\n", a.since(), a.nations[n].name.c_str(), (long long)less, (long long)(written(n) - gone[n]));
            balance = std::max(balance, double(std::abs(less - (written(n) - gone[n]))));
        }
        for (int q : ground->landCells) if (a.owner[size_t(q)] != owned[size_t(q)]) falls[q].push_back(a.since());
        owned = a.owner;
        std::vector<int> in(a.units.size());
        for (auto& f : fights->list) {
            ids.insert(f.id), zero += f.id <= 0;
            for (auto& m : f.members) if (a.units[size_t(m.unit)].name.find("Westerplatte") != std::string::npos) danzig.insert(f.id);
            bool side[2] = {};
            for (auto& m : f.members) if (m.here) ++in[size_t(m.unit)], side[size_t(m.side)] = true, lost += a.units[size_t(m.unit)].sector != f.id;
            holes += !side[0] || !side[1];
        }
        for (size_t i = 0; i < in.size(); ++i) twice += in[i] > 1, lost += (a.units[i].state == State::Away) != (in[i] == 1);
        for (size_t i = 0; i < a.units.size(); ++i) if (a.units[i].inField()) for (int j : a.at(a.units[i].cell)) apart += size_t(j) > i && a.enemies(a.units[i].nation, a.units[size_t(j)].nation) && !(in[i] && in[size_t(j)]);
        most = std::max(most, int(fights->list.size()));
    }
    check(most > 3, "battles at once", most);
    {   // Machines that a battle has seen fall are missing from the groups that flew there, and from the country's account.
        Campaign w = a;
        const uint8_t de = w.units[size_t(fights->list.front().members.front().unit)].nation;
        int zone = -1, had = 0;
        for (auto& q : w.wings) if (q.nation == de && q.sortie == Sortie::Support && q.zone >= 0 && q.planes > 5) { zone = q.zone; break; }
        for (auto& q : w.wings) had += q.nation == de ? q.planes : 0;
        const int lost_ = w.nations[de].planesLost;
        w.shotDown({zone}, w.side(de), 3);
        int has = 0;
        for (auto& q : w.wings) has += q.nation == de ? q.planes : 0;
        check(zone >= 0 && had - has == 3 && w.nations[de].planesLost - lost_ == 3, "aircraft shot down over a battle are missing afterwards", had - has);
    }
    check(!twice, "no division is in two battles", twice);
    check(!shut, "every battle can be opened again from its file, at every hour: those that cannot", shut);
    check(!leaps, "no division in a battle leaps over a square", leaps);
    check(!lost, "and who is away is in the battle he is said to be in", lost);
    check(!holes, "no battle goes on with one side", holes);
    check(danzig.size() == 1, "the Westerplatte's two hundred are not thrown out by weight alone, again and again: battles for it", double(danzig.size()));
    check(!zero && ids.size() > 3, "every battle has a number of its own", double(ids.size()));
    check(balance == 0, "what is written down as lost is what is missing: men, at worst in an hour", balance);
    int flips = 0;
    for (auto& [q, at] : falls) for (size_t k = 1; k < at.size(); ++k) if (at[k] - at[k - 1] < Campaign::kClaim) { ++flips; if (std::getenv("WW2_FIGHTS")) printf("      %s: hours %d and %d\n", a.place(q).c_str(), at[k - 1], at[k]); }
    check(!falls.empty() && !flips, "no square goes to and fro within three hours", flips);
    check(!apart, "enemies on one square are in one battle: pairs that are not", apart);
    check(a.nations[germany].dead > 500, "Germans dead and wounded", a.nations[germany].dead);
    {   // Saved after 25 hours, opened, and run on with one thread instead of four.
        Campaign b = c;
        b.companies = true;
        battlefield::Fights g(world, layout);
        g.threads = 1;
        const bool there = b.load(saved.find("theatre")->bytes) && g.load(saved);
        check(there && !g.list.empty(), "it can be opened from a file: battles", double(g.list.size()));
        for (int h = 25; h < std::min(hours, 40); ++h) {        // and watched beat by beat, as somebody would who has zoomed in
            for (auto& f : g.list) f.watched = true;
            for (int s = 10; s <= 3600; s += 10) g.reach(b.hour * 3600 + s, 1);
            b.step(), g.hour(b);
        }
        check(hours > 40 || (b.hash() == a.hash() && g.hash(b) == fights->hash(a)), "and goes on to the same war with one thread, watched beat by beat", 1);
    }
    printf("%d failures\n", failed);
    return failed != 0;
}
