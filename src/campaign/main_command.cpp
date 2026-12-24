// What the supreme commands have in their books on a day, and why: the same record that the player's page, the tests and the war itself read (supreme.cpp).
//   command --why COUNTRY[,COUNTRY...] DATE [--start ID] [--seed S] [--player NAME] [--raw] [--every DAYS --until DATE]
// --raw: the numbers beside the sentences. Whoever is asked about in peace answers too.
#include "campaign.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <sstream>
using namespace campaign;

int main(int argc, char** argv) {
    std::string who = "Germany,France,United Kingdom,Soviet Union", start, player;
    int day = calendar::dayOf(1939, 10, 1), until = -1, every = 7;
    uint64_t seed = 1;
    bool raw = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return std::string(i + 1 < argc ? argv[++i] : ""); };
        if (a == "--why") { who = value(); if (!calendar::read(value().c_str(), day)) return fprintf(stderr, "bad date\n"), 2; }
        else if (a == "--start") start = value(); else if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10); else if (a == "--player") player = value(); else if (a == "--raw") raw = true;
        else if (a == "--every") every = std::max(1, std::atoi(value().c_str())); else if (a == "--until") { if (!calendar::read(value().c_str(), until)) return fprintf(stderr, "bad date\n"), 2; }
        else return fprintf(stderr, "command --why COUNTRY[,COUNTRY...] DATE [--start ID] [--seed S] [--player NAME] [--raw] [--every DAYS --until DATE]\n"), 2;
    }
    map::World world;
    std::string error, data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, start, player)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    c.seed = seed;
    if (player.empty()) c.player = 0;
    if (c.cabinets) c.cabinets.states.begin(c.cabinets.data, c.start / 24, c.seed);
    std::vector<uint8_t> all;
    for (std::istringstream in(who); std::getline(in, who, ',');) for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == who) all.push_back(uint8_t(i));
    static const char* const kinds[] = {"home", "front", "gate", "watch", "shore", "abroad"};
    for (int d = day; d <= std::max(day, until); d += every) {
        while (c.hour < d * 24 + 8) c.step();
        for (uint8_t n : all) {
            const Book* b = c.bookOf(n);
            printf("%s, %s%s\n", c.nations[n].name.c_str(), dateOf(d).c_str(), b ? (", plan of " + dateOf(b->made / 24)).c_str() : ": no plan");
            if (!b) continue;
            for (auto& f : c.fronts(n)) printf("  %-44s %s\n", f.head.c_str(), f.text.c_str());
            if (raw) for (auto& t : b->theatres) {
                const auto& l = t.line;
                auto x = [&](int32_t s) { return double(s) / b->unit; };
                printf("    %2d %-6s %-16s %-20s %-18s now %5.1f here %5.1f wants %5.1f needs %5.1f  aim %3d duty %3d threat %4d worth %3d ratio %3d with %2d next %2d turns %3d since %s\n", t.id, kinds[int(t.kind)], t.foe ? c.nations[t.foe].name.c_str() : "-", c.place(t.middle()).c_str(), command::words(l.task), x(t.now), x(l.here), x(l.wants), x(l.needs), l.aim, l.duty, l.threat, l.worth, l.ratio, l.with, l.next, l.turns, dateOf(t.since / 24).c_str());
            }
            if (raw) {                                          // how free they are to go
                int state[12] = {}, stance[8] = {}, dismissed = 0, posts = 0, corps = 0;
                for (auto& u : c.units) if (u.nation == n && !u.gone_()) { ++state[int(u.state)], dismissed += u.dismissed > 0, posts += u.post >= 0; if (const int a = u.hq >= 0 ? c.ends(u.hq) : -1; a >= 0) ++stance[int(c.hqs[size_t(a)].stance)]; else ++corps; }
                printf("    mobilising %d, ready %d, on trains %d; dismissed %d, with a post %d; armies stand %d, attack %d, hold %d, none %d; at war %d, called %d\n", state[0], state[1], state[int(State::OnTrain)], dismissed, posts, stance[0], stance[1], stance[2], corps, c.war(n), c.called(n));
            }
            if (raw) for (auto& k : b->cans) printf("    can we, against %-16s odds %4d bound %3d ready %4d gather %3d days, takes %3d days, left %3d\n", c.cabinets.data->powers[size_t(k.foe)].name.c_str(), k.odds, k.bound, k.ready, k.gather, k.days, k.left);
        }
    }
    return 0;
}
