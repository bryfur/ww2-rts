// Nobody knows what he has not been told (docs/intelligence.md): enemy divisions that nobody has seen are moved, and no plan changes until a report does. And how near to the truth the pictures are.
// Seconds a part. Needs the map: WW2_DATA.   test_blind [blind|picture|service|save|all] [SEED] [DAYS]
//   test_blind alarm [SEED]          from 1936 to the summer of 1938 (half a minute): who is afraid of whom, and what a rumour of divisions at the border does to a government
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-118s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), fflush(stdout), failures += !ok; }
uint8_t id(const Campaign& c, const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return 0; }
bool field(const Campaign& c, const Unit& u) { const Type& t = c.types[size_t(u.type)]; return !u.gone_() && !t.local && t.kind != Type::Fortress; }
// Everything a staff of this country and its government would say this morning.
struct Mind { std::string of, says; bool operator==(const Mind& o) const { return says == o.says; } };
std::vector<Mind> minds(const Campaign& c, uint8_t n) {
    std::vector<Mind> all;
    std::string s;
    auto part = [&](const char* of) { all.push_back({of, s}), s.clear(); };
    auto put = [&](double v) { s += std::to_string(v) + " "; };
    for (auto& k : c.believed(n, true)) put(k.cell), put(k.nation), put(k.strength), put(k.whole);
    part("the picture");
    if (const auto p = c.offensive(n)) put(p.s.place), put(p.s.odds), put(p.s.meets), put(p.s.time), put(p.u.all()), s += c.because(p, true);
    part("the odds of an attack");
    const auto q = c.prospect(n);
    put(q.through), put(q.around), put(q.gap), put(q.gate), put(q.time);
    part("the odds through a neutral");
    for (size_t o = 1; o < c.nations.size(); ++o) if (o != n && c.friends(n, uint8_t(o))) { const auto w = c.weighAlly(n, uint8_t(o)); put(w.need), put(w.want), put(w.keep); }
    part("help for an ally");
    Campaign k = c;
    k.replan(n);
    if (const Book* b = k.bookOf(n)) for (auto& t : b->theatres) put(t.line.needs), put(t.line.wants), put(t.line.task == command::Task::Attack), put(t.cells.size());
    part("the plan");
    const auto v = c.view();
    if (c.cabinets.power[n] >= 0) for (int x : v.seen[c.cabinets.power[n]]) put(x);
    part("the government");
    return all;
}
}  // namespace

int main(int argc, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    const std::string what = argc > 1 ? argv[1] : "all";
    const uint64_t seed = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 1;
    const int days = argc > 3 ? std::atoi(argv[3]) : 12;
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, what == "alarm" ? "1936-01-01" : "1939-09-01")) return printf("FAIL  %s\n", error.c_str()), 1;
    c.player = 0, c.seed = seed, c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    if (what == "alarm") {
        const uint8_t us = id(c, "Czechoslovakia"), him = id(c, "Germany");
        auto alarm = [&](uint8_t a, uint8_t b) { return c.cabinets.states.alarm(c.cabinets.power[a], c.cabinets.power[b]); };
        const auto& Q = c.cabinets.data->questions;
        bool open = false;                                      // Germany can ask for the border land any day
        for (int h = 0; h < 950 * 24 && !open; ++h) { c.step(); if (h % 24 == 6) for (size_t q = 0; q < Q.size(); ++q) if (Q[q].claimant == c.cabinets.power[him] && Q[q].target == c.cabinets.power[id(c, "Austria")]) open = c.cabinets.states.crisis(int(q)).stage >= states::States::Settled; }
        for (int h = 0; h < 21 * 24; ++h) c.step();
        printf("      %s:", dateOf(c.hour / 24).c_str());
        for (size_t a = 1; a < c.nations.size(); ++a) for (size_t b = 1; b < c.nations.size(); ++b) if (a != b && c.cabinets.power[a] >= 0 && c.cabinets.power[b] >= 0 && alarm(uint8_t(a), uint8_t(b)) >= 110) printf(" %s of %s %d;", c.nations[a].name.c_str(), c.nations[b].name.c_str(), alarm(uint8_t(a), uint8_t(b)) / 10);
        puts("");
        int32_t cell = -1;
        for (int k : ground->landCells) if (c.owner[size_t(k)] == him && (c.rim_of(k) >> us & 1)) cell = k;
        check(cell >= 0 && c.deceive(him, us, cell, Ruse::Hearsay, 8), "somebody speaks of German divisions " + (cell >= 0 ? c.place(cell) : std::string("nowhere")), cell >= 0 && !c.ruses.empty() ? double(c.ruses.back().units.size()) : 0);
        const size_t heard = c.events.size();
        for (int h = 0; h < 45 * 24; ++h) c.step();
        int up = 0, home = 0;
        for (size_t i = heard; i < c.events.size(); ++i) if (c.events[i].nation == us) { up += c.events[i].text.find("border troops: it has reports") != std::string::npos, home += c.events[i].text.find("were not there") != std::string::npos; if (c.events[i].weight >= 2) printf("      %s: %s\n", dateOf(c.events[i].hour / 24).c_str(), c.events[i].text.c_str()); }
        check(up > 0, "its government calls up its border troops", up), check(home > 0, "and sends them home when nobody was there", home);
        return puts(failures ? "FAILED" : "all good"), failures != 0;
    }
    const uint8_t de = id(c, "Germany"), fr = id(c, "France"), gb = id(c, "United Kingdom"), su = id(c, "Soviet Union"), pl = id(c, "Poland"), it = id(c, "Italy");
    const auto then = std::chrono::steady_clock::now();
    auto table = [&] {
        struct Zone { const char* name; uint8_t by, of; int beside, reach; };        // divisions of `of` within so many squares of the land of `beside`
        for (const Zone& z : {Zone{"France of the German west", fr, de, fr, 12}, {"France of Germany", fr, de, 0, 0}, {"Germany of the French front", de, fr, de, 12}, {"Germany of the French north", de, fr, id(c, "Belgium"), 12}, {"Germany of France", de, fr, 0, 0}, {"Germany of Poland", de, pl, 0, 0}, {"Germany of the Soviet Union", de, su, 0, 0}, {"Soviet Union of Germany", su, de, 0, 0}, {"Italy of France", it, fr, 0, 0}, {"Britain of Germany", gb, de, 0, 0}}) {
            std::vector<uint8_t> in(ground->size(), z.beside ? 0 : 1);
            if (z.beside) for (int k : ground->landCells) if (c.law[size_t(k)] == z.beside && ground->x(k) % 2 == 0) for (int y = -z.reach; y <= z.reach; ++y) for (int x = -z.reach; x <= z.reach; ++x) if (const int qx = ground->x(k) + x, qy = ground->y(k) + y; qx >= 0 && qy >= 0 && qx < ground->w && qy < ground->h) in[size_t(qy * ground->w + qx)] = 1;
            double thought = 0, seen = 0, were = 0, strong = 0, power = 0;
            for (auto& s : c.believed(z.by)) if (s.nation == z.of && in[size_t(s.cell)]) thought += s.size, seen += s.unit >= 0 ? s.size : 0, strong += s.strength / 10.0;
            c.reports = false;
            for (auto& s : c.believed(z.by)) if (s.nation == z.of && in[size_t(s.cell)]) were += s.size, power += s.strength / 10.0;
            c.reports = true;
            printf("      %-32s thought %5.1f divisions, %5.1f of them by reports; there were %5.1f; strength %6.0f for %6.0f\n", z.name, thought / 10, seen / 10, were / 10, strong, power);
        }
    };
    if (what == "picture" || what == "all") printf("      %s\n", dateOf(c.hour / 24).c_str()), table();
    for (int h = 0; h < days * 24 + 7; ++h) c.step();
    printf("      %s, %.2f s a day\n", dateOf(c.hour / 24).c_str(), std::chrono::duration<double>(std::chrono::steady_clock::now() - then).count() / days);
    if (what == "picture" || what == "all") table();

    if (what == "blind" || what == "all") {
        for (uint8_t n : {fr, de, gb, su}) {
            // Everybody of his enemies and of his neighbours whom he has no fresh report of goes somewhere else in his own country.
            Campaign w = c;
            std::vector<std::vector<int32_t>> own(w.nations.size());
            for (int k : ground->landCells) if (!(w.rim_of(k) >> n & 1)) own[w.law[size_t(k)]].push_back(k);
            int moved = 0, far = 0;
            for (size_t i = 0; i < w.units.size(); ++i) if (Unit& u = w.units[i]; field(w, u) && u.inField() && u.train == Rail::None && !w.friends(n, u.nation) && !w.known[n][i].fresh() && own[u.nation].size() > 50) {
                const int to = own[u.nation][(i * 7919) % own[u.nation].size()];
                far += ground->apart(u.cell, to) > 12, u.cell = to, ++moved;
            }
            check(moved > 20 && w.load(w.save()), w.nations[n].name + ": divisions nobody there has seen stand elsewhere now, so many of them more than 100 km away", far);
            Campaign same = c;                                  // read from a file as the other
            same.load(same.save());
            const auto a = minds(same, n), b = minds(w, n);
            for (size_t k = 0; k < a.size(); ++k) if (a[k] != b[k]) { size_t at = 0; while (at < a[k].says.size() && a[k].says[at] == b[k].says[at]) ++at; at = at > 60 ? at - 60 : 0; printf("      %s: %s | %s\n", a[k].of.c_str(), a[k].says.substr(at, 140).c_str(), b[k].says.substr(at, 140).c_str()); }
            check(a == b, "and what it believes, its odds, its plan, its help and what its government counts with are the same", moved);
            w.reports = false;
            Campaign t = c;
            t.reports = false;
            check(minds(t, n) != minds(w, n), "with everybody's eyes everywhere they were not", 0);
        }
    }
    if (what == "service" || what == "all") {
        // France photographs the place where it reckons with most and has seen nobody: then it knows, and its picture is another one.
        Campaign w = c;
        int32_t cell = -1;
        double most = 0;
        for (auto& s : w.believed(fr)) if (s.unit < 0 && s.nation == de && s.strength > most && w.mayPhotograph(fr, s.cell)) most = s.strength, cell = s.cell;
        const auto before = [&] { double n = 0; for (auto& s : w.believed(fr)) if (s.unit < 0 && s.nation == de && ground->apart(s.cell, cell) <= 4) n += s.strength; return n / 10; };
        const double reckoned = before();
        check(cell >= 0 && w.orderPhotograph(fr, cell), "France photographs " + (cell >= 0 ? w.place(cell) : std::string("nothing")), most / 10);
        auto flown = [&] { return std::any_of(w.flights.begin(), w.flights.end(), [&](auto& f) { return f.by == fr && f.cell == cell && f.done >= 0; }); };
        for (int h = 0; h < 12 * 24 && !flown(); ++h) { if (h % 24 == 0 && std::none_of(w.flights.begin(), w.flights.end(), [&](auto& f) { return f.by == fr && f.cell == cell; })) w.orderPhotograph(fr, cell); w.step(); }          // the first may not come back
        check(before() < reckoned / 2, "and no longer reckons with divisions there that nobody has seen: strength", before());
        // It puts up tents for eight divisions in the south: Germany believes in some of them, counts no more divisions in all, and sees through it when it photographs the place.
        int32_t south = -1;
        for (int k : ground->landCells) if (w.owner[size_t(k)] == fr && !(w.rim_of(k) >> de & 1) && ground->byLand(k, w.seat(fr))) { bool near = false; for (int d = 0; d < 8 && !near; ++d) if (const int x = ground->x(k) + kDx[d] * 5, y = ground->y(k) + kDy[d] * 5; x >= 0 && y >= 0 && x < ground->w && y < ground->h) near = w.owner[size_t(y * ground->w + x)] == de; if (near) south = k; }
        std::string why;
        auto there = [&](const Campaign& k) { double n = 0; for (auto& s : k.believed(de)) if (s.nation == fr && ground->apart(s.cell, south) <= 9) n += s.size; return n / 10; };
        auto whole = [&](const Campaign& k) { double n = 0; for (auto& s : k.believed(de)) if (s.nation == fr) n += s.size; return n / 10; };
        const double was = there(w), all = whole(w);
        const bool up = south >= 0 && w.deceive(fr, de, south, Ruse::Camp, 8, -1, &why);
        check(up, "tents for eight divisions near " + (south >= 0 ? w.place(south) : std::string("nowhere")) + " " + why, up ? double(w.ruses.back().units.size()) : 0);
        for (int h = 0; h < 9 * 24; ++h) w.step();
        const double now = there(w);
        check(now > was + 2 || (up && w.ruses.back().seen >= 0), "Germany believes in more divisions there after nine days, or has seen through it", now - was);
        check(std::abs(whole(w) - all) < all * 0.25, "and in no more in all: France has as many as before", whole(w));
        if (up && w.ruses.back().seen < 0) { for (int k = 0; k < 6 && w.ruses.back().seen < 0; ++k) w.photograph(de, south, 6), w.hour += 24; check(w.ruses.back().seen >= 0 && there(w) < now - 1, "photographed again and again it falls down", there(w)); }
        // Agents, ciphers.
        printf("      afraid, points:"); for (size_t a = 1; a < c.nations.size(); ++a) for (size_t b = 1; b < c.nations.size(); ++b) if (a != b && c.cabinets.power[a] >= 0 && c.cabinets.power[b] >= 0) if (const int v = c.cabinets.states.alarm(c.cabinets.power[a], c.cabinets.power[b]); v >= 150) printf(" %s of %s %d;", c.nations[a].name.c_str(), c.nations[b].name.c_str(), v / 10); puts("");
        printf("      agents:"); for (auto& a : c.agents) printf(" %s in %s", c.nations[a.by].name.c_str(), c.place(a.cell).c_str()); puts("");
        printf("      ciphers:"); for (auto& k : c.keys) if (k.reads) printf(" %s reads %d of %s", c.nations[k.by].name.c_str(), k.reads, c.nations[k.of].name.c_str()); puts("");
        printf("      gatherings:"); for (auto& q : c.massings) if (q.now - q.usual / 10 >= 20) printf(" %s of %s %d for %d", c.nations[q.by].name.c_str(), c.nations[q.of].name.c_str(), q.now, q.usual / 10); puts("");
        printf("      deceptions:"); for (auto& q : c.ruses) printf(" %s against %s near %s, most %d, seen %d", c.nations[q.by].name.c_str(), c.nations[q.on].name.c_str(), c.place(q.cell).c_str(), q.most, q.seen >= 0); puts("");
    }
    if (what == "save" || what == "all") {
        int bad = 0;
        for (int h = 0; h < 24; h += 3, c.step(), c.step(), c.step()) {
            Campaign a = c, b = c;
            if (!b.load(c.save()) || b.save() != c.save()) { ++bad; continue; }
            for (int k = 0; k < 26; ++k) a.step(), b.step();
            bad += a.hash() != b.hash();
        }
        check(!bad, "saved at eight hours of a day, read and gone on with: another war", bad);
        printf("      a saved war has %.1f MB\n", double(c.save().size()) / 1e6);
        // Land changes hands while the clock stands, as by a treaty that is signed; and he orders something in the same hour. Out of a file it goes on the same.
        Campaign signed_ = c, read = c;
        const uint8_t fi = id(c, "Finland");
        int given = 0;
        for (int k : ground->landCells) if (signed_.owner[size_t(k)] == su && given < 120 && (signed_.rim_of(k) >> fi & 1)) signed_.owner[size_t(k)] = fi, ++given;
        check(given > 20 && read.load(signed_.save()), "land changes hands while the clock stands: squares", given);
        int32_t cell = -1;
        for (int k : ground->landCells) if (signed_.owner[size_t(k)] == su && ground->apart(k, signed_.seat(fi)) < 60 && !(read.rim_of(k) >> fi & 1)) cell = k;
        signed_.deceive(su, fi, cell, Ruse::Camp, 6), read.deceive(su, fi, cell, Ruse::Camp, 6);
        int off = 0;
        for (int h = 0; h < 48; ++h) signed_.step(), read.step(), off += signed_.hash() != read.hash();
        check(!off && !signed_.ruses.empty(), "read and gone on with for 48 hours: hours in which it was another war", off);
        // A war from before there was any of this: only those at war had cards, and nobody an estimate.
        Campaign old = c, now = c;
        old.estimates.clear(), old.haunts.clear(), old.letters.clear(), old.agents.clear(), old.keys.clear(), old.ruses.clear(), old.massings.clear(), old.flights.clear(), old.envoys.clear(), old.truths.clear();
        for (size_t n = 0; n < old.known.size(); ++n) if (!old.war(uint8_t(n)) && n != old.player) old.known[n].clear();
        const auto bytes = old.save();
        check(bytes.size() < c.save().size() && now.load(bytes) && now.estimates.empty(), "a war from before there were estimates opens: MB", double(bytes.size()) / 1e6);
        for (int h = 0; h < 30; ++h) now.step();
        check(now.reckoned(fr, de).divisions > 500 && !now.keys.empty(), "and on its first morning everybody has them", now.reckoned(fr, de).divisions / 10.0);
    }
    puts(failures ? "FAILED" : "all good");
    return failures != 0;
}
