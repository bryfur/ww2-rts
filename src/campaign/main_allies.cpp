// Divisions in the land of an ally over the sea, day by day, beside history; and whether they matter.
//   allies [--runs N] [--seed S] [--days D] [--threads T] [--start ID] [--country NAME] [--from NAME] [--to NAME] [--war NAME] [--without] [--log] [--why DAYS]
// --country: whose player it is, led by his staffs (as France the attack in the west comes). --war NAME: the two are allies and declare war on that country on the third day. --without: nobody sends anybody. --log: one war told. --why N: what is weighed, every N days.
#include "campaign.hpp"
#include "map/world.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", start, country = "France", from = "United Kingdom", to = "France", against;
    int runs = 1, days = 60, threads = 4, why = 0;
    uint64_t seed = 1;
    bool log = false, without = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return std::string(i + 1 < argc ? argv[++i] : "0"); };
        if (a == "--runs") runs = std::atoi(value().c_str()); else if (a == "--days") days = std::atoi(value().c_str()); else if (a == "--threads") threads = std::max(1, std::atoi(value().c_str()));
        else if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10); else if (a == "--start") start = value(); else if (a == "--country") country = value(); else if (a == "--from") from = value(); else if (a == "--to") to = value(); else if (a == "--war") against = value();
        else if (a == "--log") log = true; else if (a == "--without") without = true; else if (a == "--why") why = std::atoi(value().c_str());
        else return fprintf(stderr, "allies [--runs N] [--seed S] [--days D] [--threads T] [--start ID] [--country NAME] [--from NAME] [--to NAME] [--without] [--log] [--why DAYS]\n"), 2;
    }
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign first;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, first, error, notes, start, country)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    first.sends = !without;
    auto find = [&](const std::string& name) { for (size_t i = 0; i < first.nations.size(); ++i) if (first.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    const uint8_t us = find(from), him = find(to), ger = find(against.empty() ? "Germany" : against), pol = find("Poland");
    if (!us || !him) return fprintf(stderr, "no such country\n"), 1;
    struct Day { int there = 0, sea = 0, fighting = 0, planes = 0; };
    std::vector<std::vector<Day>> table(size_t(runs), std::vector<Day>(size_t(days) + 1));
    std::vector<std::string> said(static_cast<size_t>(runs));
    std::mutex mutex;
    std::atomic<int> next{0};
    std::vector<std::thread> crew;
    for (int t = 0; t < threads; ++t) crew.emplace_back([&] {
        for (int r; (r = next++) < runs;) {
            Campaign c = first;
            c.seed = seed + uint64_t(r);
            if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
            size_t told = 0;
            int drowned = 0, sunk = 0, warsaw = -1, west = -1, paris = -1, poland = -1, hostFell = -1, war = -1, home_ = 0;
            const int capital = c.seat(him), warsaw_ = c.seat(pol);
            std::vector<uint8_t> land;
            for (int d = 0; d <= days; ++d) {
                if (d == 3 && !against.empty()) { c.nations[us].friends |= 1ull << him, c.nations[him].friends |= 1ull << us; for (uint8_t n : {us, him}) c.declare(n, ger); }
                while (c.since() < d * 24) {
                    c.step();
                    if (war < 0 && c.enemies(us, ger)) war = d;
                    if (warsaw < 0 && warsaw_ >= 0 && c.enemies(pol, c.owner[size_t(warsaw_)])) warsaw = d;
                    if (paris < 0 && capital >= 0 && c.enemies(him, c.owner[size_t(capital)])) paris = d;
                    if (poland < 0 && c.nations[pol].fallen) poland = d;
                    if (hostFell < 0 && c.nations[him].fallen) hostFell = d;
                    if (c.since() % 24 == 12 && west < 0 && c.enemies(ger, him)) for (const char* n : {"Belgium", "Netherlands", "Luxembourg"}) if (c.enemies(ger, find(n))) west = d;
                    for (; told < c.events.size(); ++told) {
                        const Event& e = c.events[told];
                        if (e.nation != us) { if (log && e.weight >= 3) printf("%-18s %02d:00 %d            %s: %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.weight, c.nations[e.nation].name.c_str(), e.text.c_str()); continue; }
                        if (const auto k = e.text.find(" men lost at sea"); k != std::string::npos) { size_t b = k; while (b > 0 && (std::isdigit(static_cast<unsigned char>(e.text[b - 1])))) --b; drowned += std::atoi(e.text.c_str() + b); }
                        sunk += e.text.find(" is lost at sea") != std::string::npos;
                        if (log && (e.what == Event::Arrives || e.what == Event::Sea || e.what == Event::Strikes || e.what == Event::Front || e.what == Event::Lost || e.what == Event::Interned || e.weight >= 3) && e.text.find(" attack") == std::string::npos && (e.what != Event::Sea || e.text.find("Division") != std::string::npos || e.text.find("Brigade") != std::string::npos)) printf("%-18s %02d:00 %d %-10s %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.weight, e.cell >= 0 ? c.place(e.cell).c_str() : "", e.text.c_str());
                    }
                }
                Day& x = table[size_t(r)][size_t(d)];
                if (capital >= 0) land = c.landOf(him, {capital});
                for (auto& u : c.units) if (u.nation == us && !u.gone_() && c.types[size_t(u.type)].men >= 9000) {
                    if (u.state == State::OnShip) ++x.sea; else if (land[size_t(u.cell)] && !land.empty() && c.law[size_t(u.cell)] != us) { ++x.there; if (c.hostileNear(u.cell, us)) ++x.fighting; }
                }
                for (auto& w : c.wings) if (w.nation == us && w.planes > 0 && !land.empty() && land[size_t(w.cell)]) x.planes += w.planes;
                if (why && d % why == 0) {
                    const auto w = c.weighAlly(us, him);
                    printf("%-18s word %d need %d want %.1f there %.1f coming %.1f home %.1f keep %.1f raw %.1f harbours %.1f base %.1f more %d%s%s: %s\n", dateOf(c.hour / 24).c_str(), w.word, w.need, w.want / 10.0, w.there / 10.0, w.coming / 10.0, w.home / 10.0, w.keep / 10.0, w.raw / 10.0, w.harbours / 10.0, w.base / 10.0, w.more, w.pressed ? ", pressed" : "", w.lost ? ", lost" : "", words(w.why));
                    for (auto& f : c.overseas) { printf("      %s to %s, staff %s at %s, stretch %s to %s, %zu bound%s:", c.nations[f.nation].name.c_str(), c.nations[f.host].name.c_str(), f.hq >= 0 ? c.hqs[size_t(f.hq)].name.c_str() : "none", f.hq >= 0 && c.hqs[size_t(f.hq)].cell >= 0 ? c.place(c.hqs[size_t(f.hq)].cell).c_str() : "-", f.from >= 0 ? c.place(f.from).c_str() : "-", f.to >= 0 ? c.place(f.to).c_str() : "-", f.bound.size(), f.leaves ? ", goes home" : ""); for (size_t i = 0; i < c.units.size(); ++i) if (c.expedition(c.units[i].hq) >= 0 && !c.units[i].gone_()) printf(" %s (%s, %d men, cohesion %d, supply %d, cut %d%s);", c.units[i].name.substr(0, 5).c_str(), c.place(c.units[i].cell).c_str(), c.units[i].men, c.units[i].cohesion, c.units[i].supply, c.units[i].cut, c.units[i].post >= 0 ? ", post" : c.units[i].spare ? ", reserve" : ""); puts(""); }
                }
            }
            for (auto& u : c.units) home_ += u.nation == us && !u.gone_() && c.types[size_t(u.type)].men >= 9000;
            const auto& n = c.nations[us];
            char line[400];
            auto day = [&](int d) { return d < 0 ? std::string("-") : std::to_string(d); };
            snprintf(line, sizeof line, "seed %-3llu war %-4s Warsaw %-4s Poland ends %-4s west %-4s %s in %s days, falls in %s; ours at sea: %d divisions, %d men; dead %d, prisoners %d; %d divisions left; Germany %d", static_cast<unsigned long long>(c.seed), day(war).c_str(), day(warsaw).c_str(), day(poland).c_str(), day(west).c_str(), "capital", west >= 0 && paris >= 0 ? day(paris - west).c_str() : "-", west >= 0 && hostFell >= 0 ? day(hostFell - west).c_str() : "-", sunk, drowned, n.dead, n.prisoners, home_, c.nations[ger].dead);
            std::lock_guard l(mutex);
            said[size_t(r)] = line;
        }
    });
    for (auto& t : crew) t.join();
    for (auto& s : said) puts(s.c_str());
    if (log) return 0;
    static const std::pair<int, int> history[] = {{0, 0}, {32, 2}, {41, 4}, {45, 4}, {119, 5}, {122, 5}, {146, 6}, {149, 7}, {151, 8}, {227, 9}, {232, 10}, {252, 10}, {264, 11}, {286, 12}};
    printf("%-18s", "divisions there");
    for (int r = 0; r < runs; ++r) printf(" %5llu", static_cast<unsigned long long>(seed + uint64_t(r)));
    printf("   mean  at sea  aircraft  history (from 1 September 1939)\n");
    for (int d = 0; d <= days; d += days > 400 ? 30 : days > 120 ? 10 : 5) {
        double sum = 0, sea = 0, planes = 0;
        printf("%-18s", dateOf(first.midnight() / 24 + d).c_str());
        for (int r = 0; r < runs; ++r) { const Day& x = table[size_t(r)][size_t(d)]; sum += x.there, sea += x.sea, planes += x.planes; printf(" %5d", x.there); }
        int was = 0;
        for (auto& [k, v] : history) if (d >= k) was = v;
        printf("  %5.1f  %5.1f  %8.0f  %s\n", sum / runs, sea / runs, planes / runs, start.empty() || start.rfind("1939", 0) == 0 ? std::to_string(was).c_str() : "");
    }
    return 0;
}
