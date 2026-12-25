// A saved war goes on with nobody playing, for a time by the clock on the wall: who is at war with whom, who is whose friend, and where the divisions of some countries stand in the end.
//   beside FILE [--seed S] [--country WHO-LED] [--seconds T] [--of NAME]...
// `--country`: who led it when it was saved, for the books that belong to it. The file has to lie where the build machine sees it.
#include "campaign.hpp"
#include "map/world.hpp"
#include "savefile.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", file, country, error, why = "it holds no theatre of this map";
    uint64_t seed = 1;
    double seconds = 90;
    std::vector<std::string> of;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return std::string(i + 1 < argc ? argv[++i] : "0"); };
        if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10); else if (a == "--seconds") seconds = std::atof(value().c_str()); else if (a == "--of") of.push_back(value()); else if (a == "--country") country = value(); else file = a;
    }
    if (file.empty()) return fprintf(stderr, "beside FILE [--seed S] [--country WHO-LED] [--seconds T] [--of NAME]...\n"), 2;
    if (of.empty()) of = {"Germany", "Italy"};
    const auto began = std::chrono::steady_clock::now();
    auto spent = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count(); };
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    savefile::File f;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "1939-09-01", country.c_str())) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!savefile::read(file, f, why) || !f.find("theatre") || !c.load(f.find("theatre")->bytes)) return fprintf(stderr, "%s: %s\n", file.c_str(), why.c_str()), 1;
    // Whoever led a country has gone: its staffs lead it, and its government decides.
    c.player = 0, c.waits = false, c.seed = seed, Campaign::playerDecides = false;
    if (c.cabinets) c.cabinets.states.player = -1;
    for (Hq& q : c.hqs) q.held = false;
    printf("seed %d from %s, %.0f s to read\n", int(seed), dateOf(c.hour / 24).c_str(), spent());
    size_t told = c.events.size();
    while (spent() < seconds) {
        c.step();
        for (; told < c.events.size(); ++told) if (const Event& e = c.events[told]; e.what == Event::War || e.what == Event::Fallen || (e.what == Event::TownFalls && e.weight >= 3)) printf("  %-18s %02d:00 %s: %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, c.nations[e.nation].name.c_str(), e.text.c_str());
    }
    printf("until %s\n", dateOf(c.hour / 24).c_str());
    for (size_t i = 1; i < c.nations.size(); ++i) if (const Nation& n = c.nations[i]; n.foes && !n.fallen) {
        std::string foes, friends;
        for (size_t o = 1; o < c.nations.size(); ++o) if (!c.nations[o].name.empty() && o != i) { if (n.foes.has(int(o))) foes += (foes.empty() ? "" : ", ") + c.nations[o].name + (c.nations[o].fallen ? " (fallen)" : ""); if (n.friends.has(int(o)) && c.nations[o].foes && !c.nations[o].fallen) friends += (friends.empty() ? "" : ", ") + c.nations[o].name; }
        printf("%s: at war with %s; beside it %s\n", n.name.c_str(), foes.c_str(), friends.empty() ? "nobody" : friends.c_str());
    }
    for (auto& name : of) for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == name) {
        std::map<std::string, int> where;
        int sea = 0;
        for (auto& u : c.units) if (u.nation == i && !u.gone_() && c.types[size_t(u.type)].men >= 9000) { if (u.state == State::OnShip || u.cell < 0) ++sea; else ++where[c.nations[c.law[size_t(u.cell)]].name + (c.ground->desert[size_t(u.cell)] ? " (desert)" : "")]; }
        printf("%s, dead %d, divisions in", name.c_str(), int(c.nations[i].dead));
        for (auto& [land, n] : where) printf(" %s %d;", land.c_str(), n);
        printf(" at sea %d\n", sea);
    }
    return 0;
}
