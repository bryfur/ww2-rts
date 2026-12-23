// Whole years, with a player who signs nothing: France, Germany, the United Kingdom and the Soviet Union, from January 1936 and from September 1939. At every month's end: what a
// government has resolved has its armies and a day to come, no paper lies on the desk past its day, no army is in a stance whose reason is gone, and nobody wants to go
// where only ships go. Needs the map: WW2_DATA.   test_years [--talk] [COUNTRY START]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
using namespace campaign;

namespace {
struct Way { const char *country, *start; int until; };
struct Came { std::string log, wrong; int resolved = 0, attacks = 0, months = 0; };

void month(const Campaign& c, const Way& w, Came& r, std::string& last) {
    auto bad = [&](const std::string& what) { if (what == last) return; last = what; r.wrong += "      " + std::string(w.country) + " from " + w.start + ", " + dateOf(c.hour / 24) + ": " + what + "\n"; };
    ++r.months;
    for (auto& x : c.resolves) {
        const std::string who = c.nations[x.nation].name + "'s " + (x.row < 0 ? "attack on " + c.nations[x.foe].name : "\"" + c.cabinets.data->acts[size_t(x.row)].text + "\"");
        const Deployment* d = nullptr;
        for (auto& e : c.deployments) if (e.nation == x.nation && e.hour == x.hour && e.against == x.against) d = &e;
        bool land = false;
        for (int q : c.ground->landCells) if (!land && c.friends(x.nation, c.owner[size_t(q)])) for (int e = 0; e < 8; ++e) if (const int o = c.ground->step(q, e); o >= 0) land |= x.against >> c.owner[size_t(o)] & 1;
        if (x.begun < 0 && land && std::none_of(c.overseas.begin(), c.overseas.end(), [&](auto& f) { return f.nation == x.nation; }) && x.hour - c.hour < 25 * 24 && !d) bad(who + " is resolved for " + dateOf(x.hour / 24) + ", and no army is told off for it");
        if (x.begun < 0 && x.hour < c.hour - (x.onlyWith ? 11 * 24 : 48)) bad(who + " was to begin on " + dateOf(x.hour / 24));
        if (x.begun >= 0 && d) bad(who + " has begun, and its armies still wait for the day");
        if (x.nation == c.player) bad("a resolve of the player's own country");
    }
    for (auto& d : c.deployments) {
        if (d.hour >= 0 && d.hour < c.hour - 48) bad(c.nations[d.nation].name + " still assembles for " + dateOf(d.hour / 24));
        if (d.nation != c.player && d.hour > c.hour && c.war(d.nation) && std::none_of(c.resolves.begin(), c.resolves.end(), [&](auto& x) { return x.nation == d.nation && x.hour == d.hour; }) && !d.against) bad("a deployment against nobody");
    }
    for (auto& f : c.overseas) if (f.nation == c.player && f.wants > 0 && c.hour > f.until + 6) bad("the paper by which " + c.city(f.host) + " asks for divisions has lain there since " + dateOf(f.until / 24));
    if (c.cabinets) for (auto& a : c.cabinets.states.asks()) if (a.due < c.hour / 24 - 1) bad("the paper \"" + c.cabinets.data->acts[size_t(a.row)].text + "\" has lain there since " + dateOf(a.due));
    for (auto& h : c.hqs) if (h.level == 2 && c.war(h.nation) && h.cell >= 0 && !c.nations[h.nation].fallen) {
        if (h.stance == Stance::Demonstrate && c.hour > c.nations[h.nation].warSince + 40 * 24) {
            bool ally = false;
            for (int n = 1; n < kNations; ++n) ally |= n != h.nation && c.friends(h.nation, uint8_t(n)) && c.war(uint8_t(n)) && !c.nations[size_t(n)].fallen && c.nations[size_t(n)].warSince < c.nations[h.nation].warSince
                && std::any_of(c.ground->landCells.begin(), c.ground->landCells.end(), [&](int q) { return c.law[size_t(q)] == n && c.enemies(uint8_t(n), c.owner[size_t(q)]); });
            if (!ally) bad(h.name + " (" + c.nations[h.nation].name + ") still demonstrates for nobody");
        }
        if (h.stance == Stance::Attack && h.objective >= 0 && h.nation != c.player && !c.ground->byLand(h.cell, h.objective)) bad(h.name + " (" + c.nations[h.nation].name + ") is on its way over the sea to " + c.place(h.objective));
    }
}
}  // namespace

int main(int argc, char** argv) {
    bool talk = false;
    std::vector<std::string> only;
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--talk") talk = true; else only.push_back(argv[i]);
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    std::vector<Way> ways;
    for (const char* start : {"1936-01-01", "1939-09-01"}) for (const char* who : {"France", "Germany", "United Kingdom", "Soviet Union"}) if (only.empty() || (only[0] == who && (only.size() < 2 || only[1] == start))) ways.push_back({who, start, start[3] == '6' ? 1990 : 660});
    std::vector<Campaign> begin(ways.size());
    for (size_t k = 0; k < ways.size(); ++k) {
        std::vector<std::string> notes;
        const auto ground = readGround(world, error);
        if (!ground || !readStart(findFiles(argv[0]), world, ground, begin[k], error, notes, ways[k].start, ways[k].country)) return printf("FAIL  %s\n", error.c_str()), 1;
        begin[k].seed = 3 + k;
        if (begin[k].cabinets) begin[k].cabinets.states.begin(begin[k].cabinets.data, begin[k].start / 24, begin[k].seed);
    }
    std::vector<Came> came(ways.size());
    std::atomic<size_t> next{0};
    std::vector<std::thread> crew;
    for (int t = 0; t < 6; ++t) crew.emplace_back([&] {
        for (size_t k; (k = next++) < ways.size();) {
            Campaign c = std::move(begin[k]);
            Came& r = came[k];
            std::string last;
            std::vector<uint64_t> was(kNations);
            std::vector<int> seen;
            auto say = [&](const std::string& s) { r.log += "      " + dateOf(c.hour / 24) + "  " + s + "\n"; };
            for (int day = 0; day < ways[k].until && !c.nations[c.player].fallen; ++day) {
                for (int i = 0; i < 24; ++i) c.step();
                for (auto& x : c.resolves) if (x.begun < 0 && std::find(seen.begin(), seen.end(), x.hour * 100 + x.row) == seen.end()) { say(c.nations[x.nation].name + " resolves: " + (x.row < 0 ? "an attack on " + c.nations[x.foe].name : c.cabinets.data->acts[size_t(x.row)].text) + ", " + dateOf(x.hour / 24) + (x.place >= 0 ? ", by " + c.place(x.place) : "")); seen.push_back(x.hour * 100 + x.row), ++r.resolved; }
                for (int n = 1; n < kNations; ++n) { const uint64_t f = c.nations[size_t(n)].foes; for (int o = 1; o < n; ++o) if ((f & ~was[size_t(n)]) >> o & 1) say("war: " + c.nations[size_t(o)].name + " - " + c.nations[size_t(n)].name), ++r.attacks; was[size_t(n)] = f; }
                if (calendar::dateOf(c.hour / 24).day == 1) month(c, ways[k], r, last);
            }
            if (c.nations[c.player].fallen) say(c.nations[c.player].name + " has fallen");
        }
    });
    for (auto& t : crew) t.join();
    int failures = 0, resolved = 0;
    for (size_t k = 0; k < ways.size(); ++k) {
        const Came& r = came[k];
        if (talk) printf("---- %s from %s\n%s", ways[k].country, ways[k].start, r.log.c_str());
        printf("%s  %s from %s: %d months, %d attacks resolved, %d wars begun\n%s", r.wrong.empty() ? "ok  " : "FAIL", ways[k].country, ways[k].start, r.months, r.resolved, r.attacks, r.wrong.c_str());
        failures += !r.wrong.empty(), resolved += r.resolved;
    }
    if (only.empty() && !resolved) printf("FAIL  nobody has resolved anything in all these years\n"), ++failures;
    printf(failures ? "%d failed\n" : "all good\n", failures);
    return failures != 0;
}
