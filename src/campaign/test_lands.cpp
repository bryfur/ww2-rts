// Books for everybody by one rule (src/nation/lands.cpp, lands.cpp): every country of the chart at both starts, a year of its economy alone, set beside its row. Seconds.
//   out/test_lands                         both starts, every country: do its tables hold together, does it stand on its feet for a year
//   out/test_lands show Poland 1939-09-01 [DIR]     one of them month by month; DIR: its tables are written there, for out/economy --data DIR
//   out/test_lands war 1939-09-01 24 [SEED]         a war that nobody plays, day by day: who has books, what they cost, how the others stand; a day that takes twenty seconds says where it is
//   out/test_lands week Poland 1939-09-01 30        a war or a peace on the map, led by the player: so many days, an order abroad, saved and opened
//   out/test_lands lead FILE OUT Romania 30 [transylvania]     a saved war goes on, led from now on by another country, until somebody asks something of it in a crisis (or just of that one; what else comes is left without an answer) or so many days are over; written as a save of that country
//   out/test_lands lose FILE OUT 1939-09-01 50      a saved war of the game goes on, the player's staffs left to themselves, until his army is beaten or so many days are over, and then so many more (a sixth argument); written as a save, to look at what comes then
#include "battlefield.hpp"
#include "campaign.hpp"
#include "chancellery.hpp"
#include "diplomacy.hpp"
#include "map/world.hpp"
#include "nation/compare.hpp"
#include "nation/lands.hpp"
#include "savefile.hpp"
#include "war.hpp"
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#if __has_include(<execinfo.h>)
#include <csignal>
#include <execinfo.h>
#include <unistd.h>
static void stuck(int) { void* at[40]; backtrace_symbols_fd(at, backtrace(at, 40), 1); _exit(3); }
#else
static unsigned alarm(unsigned) { return 0; }
#endif
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got = 0) { if (!ok) printf("FAIL  %-90s %.1f\n", what.c_str(), got), ++failures; }
using Clock = std::chrono::steady_clock;
double ms(Clock::time_point a) { return std::chrono::duration<double, std::milli>(Clock::now() - a).count(); }
}  // namespace

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "", country = argc > 2 ? argv[2] : "", data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    setenv("WW2_CHECK", "1", 1);                                // a figure that the rules ask for and the rule does not make is an error here
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    if (!ground) return printf("FAIL  %s\n", error.c_str()), 1;
    if (what == "lead") {
        savefile::File f;
        if (argc < 5 || !savefile::read(argv[2], f, error) || !f.find("theatre")) return printf("FAIL  %s\n", error.c_str()), 1;
        auto war = battlefield::open(world, findFiles(argv[0]), *ground, f, nullptr, error);
        if (!war) return printf("FAIL  %s\n", error.c_str()), 1;
        Campaign& c = *war->campaign;
        for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == argv[4]) c.player = uint8_t(i);
        const int p = c.cabinets.power[c.player], until = c.hour + 24 * (argc > 5 ? std::atoi(argv[5]) : 30);
        std::erase_if(c.lands, [&](auto& k) { return !k.rule && k.nation != c.player; });         // whoever led before keeps no books of his own any more
        Campaign::playerDecides = true, c.cabinets.states.player = p;
        size_t told = c.events.size();
        const auto asked = [&] { for (auto& m : memos(c)) if (!m.answers.empty() && !m.id.starts_with("letter") && !m.id.starts_with("matter") && (argc < 7 || m.id.find(argv[6]) != m.id.npos)) return m.id + ": " + m.title; return std::string(); };
        std::string was = asked(), now = was;
        while (c.hour < until && (now.empty() || now == was)) { c.step(); if (c.hour % 24 == 5) now = asked(); }
        for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; e.nation == c.player && e.weight > 0) printf("%s  %s\n", dateOf(e.hour / 24).c_str(), e.text.c_str());
        printf("%s leads %s on %s: %s; %s governs\n", argv[4], c.nations[c.player].name.c_str(), dateOf(c.hour / 24).c_str(), now.empty() ? "nobody asks anything" : now.c_str(), c.cabinets.states.leader(p).c_str());
        for (auto& q : f.parts) if (q.name == "theatre") q.bytes = c.save(); else if (q.name == "country") { const std::string n = argv[4]; q.bytes.assign(n.begin(), n.end()); } else if (q.name == "desk") { char t[80]; const int n = std::snprintf(t, sizeof t, "camera %.0f %.0f 1100000\nmorning 6\n", c.ground->mapX(c.seat(c.player)), c.ground->mapY(c.seat(c.player))); q.bytes.assign(t, t + n); } else if (q.name == "broken") q.bytes.clear(); else if (q.name == "clock") { const auto at = uint32_t((c.hour - 1) * 3600 + 60); for (int b = 0; b < 4; ++b) q.bytes[size_t(b)] = uint8_t(at >> 8 * b); }
        f.head.minutes = int64_t(c.hour) * 60, f.head.written += 60, f.head.line = std::string(argv[4]) + ", " + dateOf(c.hour / 24);
        if (!savefile::write(argv[3], f, error)) return printf("FAIL  %s\n", error.c_str()), 1;
        return 0;
    }
    if (what == "lose") {
        savefile::File f;
        Campaign c;
        std::vector<std::string> notes;
        if (argc < 5 || !savefile::read(argv[2], f, error) || !f.find("theatre") || !readStart(findFiles(argv[0]), world, ground, c, error, notes, argv[4]) || !c.load(f.find("theatre")->bytes)) return printf("FAIL  %s %s\n", error.c_str(), c.unfit.c_str()), 1;
        const int until = c.hour + 24 * (argc > 5 ? std::atoi(argv[5]) : 50);
        while (c.hour < until && !c.nations[c.player].fallen) c.step();
        for (int h = 0; h < 30; ++h) if (c.exileOf(c.player)) break; else c.step();         // the government goes on the next morning
        int lies = -1;                                          // and so many days more, with what is written to whoever got out
        for (int h = 0; h < 24 * (argc > 6 ? std::atoi(argv[6]) : 0); ++h) if (c.step(); c.cabinets.states.before().matter != lies) if ((lies = c.cabinets.states.before().matter) >= 0) printf("%s  %s\n", dateOf(c.hour / 24).c_str(), c.cabinets.data->matters[size_t(lies)].topic.c_str());
        const auto* e = c.exileOf(c.player);
        printf("%s: %s on %s, %s; %d men and %d thousand tons follow it\n", c.nations[c.player].name.c_str(), c.nations[c.player].fallen ? "lost" : "still fights", dateOf(c.hour / 24).c_str(), e ? "a government abroad" : "no government abroad", e ? e->men : 0, e ? e->ships : 0);
        for (auto& p : f.parts) if (p.name == "theatre") p.bytes = c.save(); else if (p.name == "clock") { const auto at = uint32_t((c.hour - 1) * 3600 + 60); for (int b = 0; b < 4; ++b) p.bytes[size_t(b)] = uint8_t(at >> 8 * b); }
        f.head.minutes = int64_t(c.hour) * 60, f.head.written += 60;
        if (!savefile::write(argv[3], f, error)) return printf("FAIL  %s\n", error.c_str()), 1;
        return 0;
    }
    if (what == "war") {
        Campaign c;
        std::vector<std::string> notes;
        if (!readStart(findFiles(argv[0]), world, ground, c, error, notes, country.empty() ? "1939-09-01" : country)) return printf("FAIL  %s\n", error.c_str()), 1;
        if (argc > 4) c.seed = std::strtoull(argv[4], nullptr, 10);
        if (country == "1939-11-30") {                          // that start has no war in it: test_sky does the same
            Turn t;
            t.hour = c.midnight(), t.what = Turn::Enter, t.text = "The Soviet Union attacks Finland";
            for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == "Soviet Union") t.nation = uint8_t(i); else if (c.nations[i].name == "Finland") t.against = uint8_t(i);
            c.timeline.push_back(t), c.begin();
            for (auto& q : c.hqs) if (q.nation == t.nation && q.level <= 2) q.stance = Stance::Attack; else if (q.nation == t.against && q.level <= 2) q.stance = Stance::Hold;
        }
#if __has_include(<execinfo.h>)
        std::signal(SIGALRM, stuck);
#endif
        for (int day = 0, days = argc > 3 ? std::atoi(argv[3]) : 24; day < days; ++day) {
            alarm(20);
            const auto from = Clock::now();
            for (int h = 0; h < 24; ++h) c.step();
            const double all = ms(from);
            double one = 0;
            std::string who;
            for (auto& k : c.lands) if (k.rule) { nation::Economy e = k.economy; const auto t = Clock::now(); for (int i = 0; i < 20; ++i) e.day({}); one += ms(t) / 20; if (!c.nations[k.nation].fallen) who += " " + k.id; }
            printf("day %2d  %5.0f ms, books %.2f:%s", day + 1, all, one, who.c_str());
            for (auto& k : c.lands) if (k.rule && !c.nations[k.nation].fallen && c.nations[k.nation].foes) {
                int64_t men = 0, ammo = 0, n = 0, shells = 0;
                for (auto& u : c.units) if (u.nation == k.nation && !u.gone_()) men += u.men, ammo += u.ammo, ++n;
                for (auto& q : k.depot) for (int64_t x : q.shells) shells += x;
                int held = 0;
                for (size_t r = 0; r < k.regions.size(); ++r) held += k.economy.held(int(r));
                printf(" | %s %lld th men, shells %lld in store %lld at the front, with the troops %lld, regions %d", k.id.c_str(), (long long)(men / 1000), [&] { long long s = 0; for (int i = 0; i < nation::kShells; ++i) s += k.economy.shells(nation::Shell(i)) / 1000; return s; }(), (long long)(shells / 1000), (long long)(ammo / std::max<int64_t>(1, n)), k.regions.empty() ? 0 : held / int(k.regions.size()));
            }
            printf("\n");
            // How the troops of the two who fight hardest are, with books or without: to be laid beside the same war without them.
            for (size_t n = 1; n < size_t(kFar); ++n) if (c.nations[n].foes && c.nations[n].dead > 1000 && !c.nations[n].fallen) {
                int64_t k = 0, men = 0, heart = 0, bread = 0, ammo = 0, dug = 0, moves = 0, lost = 0;
                for (auto& u : c.units) if (u.nation == n && u.inField()) ++k, men += u.men, heart += u.cohesion, bread += u.supply, ammo += u.ammo, dug += u.dug, moves += u.next >= 0;
                for (int q : c.ground->landCells) lost += c.law[size_t(q)] == n && c.owner[size_t(q)] != n && c.enemies(uint8_t(n), c.owner[size_t(q)]);
                printf("        %-14s %3lld in the field, %6lld men, heart %4lld bread %4lld shells %4lld dug %4lld, %3lld on the move, %5lld squares lost, %d dead %d prisoners\n", c.nations[n].name.c_str(), (long long)k, (long long)men, (long long)(heart / std::max<int64_t>(1, k)), (long long)(bread / std::max<int64_t>(1, k)), (long long)(ammo / std::max<int64_t>(1, k)), (long long)(dug / std::max<int64_t>(1, k)), (long long)moves, (long long)lost, c.nations[n].dead, c.nations[n].prisoners);
            }
            if (std::getenv("WW2_UNITS")) for (auto& u : c.units) if (c.nations[u.nation].name == std::getenv("WW2_UNITS")) printf("    unit %s state %d men %d start %d guns %d tanks %d ammo %d supply %d cell %d ready %d\n", u.name.c_str(), int(u.state), u.men, u.start, int(u.guns), int(u.tanks), int(u.ammo), int(u.supply), u.cell, u.ready);
            fflush(stdout);
        }
        // How they stand at the end, with books or without: the same words, to be laid side by side.
        for (size_t n = 1; n < size_t(kFar); ++n) if (c.nations[n].foes) {
            int64_t men = 0, land = 0, lost = 0, tanks = 0, guns = 0, planes = 0;
            for (auto& u : c.units) if (u.nation == n && !u.gone_()) men += u.men, tanks += u.tanks, guns += u.guns;
            for (auto& w : c.wings) if (w.nation == n) planes += w.planes;
            for (int q : c.ground->landCells) if (c.law[size_t(q)] == n) ++land, lost += c.owner[size_t(q)] != n && c.enemies(uint8_t(n), c.owner[size_t(q)]);
            printf("%-16s %s %5lld th men, %4lld tanks, %5lld guns, %4lld aircraft, %2lld %% of its land lost, %d dead, %d prisoners\n", c.nations[n].name.c_str(), c.nations[n].fallen ? "fallen  " : "standing", (long long)(men / 1000), (long long)tanks, (long long)guns, (long long)planes, (long long)(lost * 100 / std::max<int64_t>(1, land)), c.nations[n].dead, c.nations[n].prisoners);
        }
        for (auto& o : c.orders) printf("%s orders %d %s in %s: %d came\n", c.nations[o.to].name.c_str(), o.pieces, o.name.c_str(), c.nations[o.from].name.c_str(), o.came);
        return 0;
    }
    for (const std::string start : {"1936-01-01", "1939-09-01"}) {
        if (argc > 3 && start != argv[3]) continue;
        Campaign c;
        std::vector<std::string> notes;
        if (!readStart(findFiles(argv[0]), world, ground, c, error, notes, start, what == "week" ? country : "")) return printf("FAIL  %s\n", error.c_str()), 1;
        for (auto& l : notes) if (l.find("econom") != l.npos || l.find("lands") != l.npos) printf("      %s\n", l.c_str());
        auto id = [&](const std::string& name) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
        if (what == "week") {
            const uint8_t n = id(country);
            Campaign::playerDecides = true;
            c.affairs.on = true;
            check(c.books(n) && c.books(n)->rule, country + " has its books on the first morning");
            if (!c.books(n)) return 1;
            const auto& all = nation::sellers(c.countries);
            int signed_ = 0;
            for (size_t i = 0; i < all.size(); ++i) if (const uint8_t from = c.sellerOf(int(i)); from && signed_ < 2) {
                int sum = 0;
                for (auto& t : c.wouldArm(from, n)) sum += t.weight;
                std::string why;
                const std::string deed = "arms:" + std::to_string(i) + ":" + std::to_string(all[i].month);
                const bool ok = undertake(c, from, deed, &why);
                printf("%-28s %-14s %6.1f kRM  sum %4d  %s\n", all[i].name.c_str(), all[i].nation.c_str(), all[i].price, sum, ok ? "ordered" : why.c_str()), signed_ += ok;
            }
            const int days = argc > 4 ? std::atoi(argv[4]) : 30;
            double books = 0;
            const auto from = Clock::now();
            for (int h = 0; h < days * 24; ++h) c.step();
            const double war = ms(from);
            for (auto& k : c.lands) if (k.rule) { nation::Economy e = k.economy; const auto t = Clock::now(); for (int i = 0; i < 100; ++i) e.day({}); books += ms(t) / 100; }
            printf("%d days in %.0f ms, %zu books by the rule, one of their days %.3f ms\n", days, war, c.lands.size(), books);
            const auto bytes = c.save();
            Campaign d;
            if (!readStart(findFiles(argv[0]), world, ground, d, error, notes, start, country)) return 1;
            const bool opens = d.load(bytes);
            check(opens, "the saved war opens: " + d.unfit), check(opens && d.hash() == c.hash(), "and is the same war");
            for (int h = 0; h < 72; ++h) c.step(), d.step();
            check(d.hash() == c.hash(), "three days later as well");
            printf("%zu bytes; ", bytes.size());
            for (auto& o : c.orders) printf("%d %s from %s, %d sent, %d came; ", o.pieces, o.name.c_str(), c.nations[o.from].name.c_str(), o.sent, o.came);
            printf("\n");
        }
        for (int n = 1; n < kFar; ++n) {
            const std::string& name = c.nations[size_t(n)].name;
            if (name.empty() || (!country.empty() && name != country) || (what != "show" && what != "")) continue;
            std::string id, why;
            if (std::none_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == n; })) continue;           // not on the chart that day
            if (!nation::hasLand(c.countries, name, &id)) { int men = 0; for (auto& u : c.units) men += u.nation == n ? u.men : 0; if (men && !c.books(uint8_t(n))) printf("      %s: %d men, no row\n", name.c_str(), men); continue; }
            const auto from = Clock::now();
            if (!c.books(uint8_t(n)) && !c.keepBooks(uint8_t(n), &why)) { check(false, start + " " + name + ": " + (why.empty() ? "may keep none" : why)); continue; }
            const double took = ms(from);
            const Country& k = *c.books(uint8_t(n));
            for (size_t r = 0; r < k.regions.size(); ++r) check(!k.regions[r].empty(), name + ": no town of region " + k.files->data->regions[r].id);
            if (argc > 4 && what == "show") { std::filesystem::create_directories(argv[4]); for (auto& t : *k.rule) if (t.first.find(':') == t.first.npos) std::ofstream(std::string(argv[4]) + "/" + t.first) << t.second; }
            nation::Replay r(*k.files);
            nation::Economy e;
            e.policy = r.files.start, e.begin(r.files.data);
            const int64_t gold = e.gold();
            for (int i = 0; i < 366; ++i) { const auto q = r.day(e); e.day(q); }
            const auto& d = *k.files->data;
            if (what == "show") {
                printf("month    coal steel  ammo  petrol stock  ration comfort rail  gold  idle  tanks planes guns lorries  divisions | earned, free; wanted and spent by purse; prices outlay | stores machines  lacking: coal copper\n");
                for (auto& m : e.months()) {
                    auto v = [&](const char* key) { double x = 0; nation::value(e, m, key, x); return x; };
                    printf("%-8s %5.0f %5.1f %5.2f %6.1f %5.1f %6d %6d %5d %6.1f %5.0f %5.1f %5.1f %5.0f %6.0f  %d\n", nation::monthName(m.month).c_str(), v("made.coal"), v("steel"), v("ammo"), double(m.used[nation::Petrol]) / 1e6, v("stock.petrol"), m.ration, m.comfort, m.railWant ? int(int64_t(1000) * m.railDone / m.railWant) : 0, double(m.exchange) / 1e3, double(m.idle) / 1e3, v("tanks"), v("aircraft"), v("kind.field_gun"), v("kind.truck"), m.divisions);
                    double want = 0, spent = 0, wantFree = 0, spentFree = 0;
                    for (int i = 0; i < nation::kAbroad; ++i) want += double(m.wanted[i]) / 1e3, spent += double(m.spent[i]) / 1e3, wantFree += double(m.freeWanted[i]) / 1e3, spentFree += double(m.freeSpent[i]) / 1e3;
                    printf("         | %.1f %.1f; %.1f %.1f, %.1f %.1f; %.2f %.1f | %d %d | %.0f %.2f %.2f\n", double(m.earned) / 1e3, double(m.freeEarned) / 1e3, want, spent, wantFree, spentFree, double(m.prices) / 1e3, double(m.outlay) / 1e3, m.stores, m.machines, double(m.stock[nation::Coal]) / 1e6, double(m.stock[nation::Copper]) / 1e6, double(m.stock[nation::Steel]) / 1e6);
                }
            } else {
                const auto& m = e.months().back();
                auto v = [&](const char* key) { double x = 0; nation::value(e, m, key, x); return x; };
                printf("%s %s  %2zu models %2zu kinds %2zu ways  steel %6.1f  ration %4d comfort %4d rail %4d gold %6.0f from %6.0f  ammo %5.2f tanks %4.1f planes %5.1f lorries %4.0f  petrol %5.1f in store  %4.1f ms\n", start.substr(0, 4).c_str(), id.c_str(), d.designs.size(), d.types.size(), d.routes.size(), v("steel"), m.ration, m.comfort,
                    m.railWant ? int(int64_t(1000) * m.railDone / m.railWant) : 0, double(m.exchange) / 1e3, double(gold) / 1e3, v("ammo"), v("tanks"), v("aircraft"), v("kind.truck"), v("stock.petrol"), took);
                check(m.ration > 850, name + ": bread", m.ration), check(m.comfort > 700, name + ": comfort", m.comfort);
            }
        }
    }
    printf(failures ? "%d failures\n" : "all of it holds\n", failures);
    return failures != 0;
}
