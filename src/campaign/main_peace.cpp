// A start before the war on the real map, run without a window: what the files say that the program cannot use, how the army and the economy go on
// month by month, who goes to war, how long a day takes, and whether a saved peace goes on the same. Germany's staff decides; nobody plays.
//   peace [--start 1936-01-01] [--until 1936-07-01] [--seed S] [--notes N] [--events] [--units]
#include "campaign.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", start = "1936-01-01";
    int until = calendar::dayOf(1936, 7, 1), notes = 12;
    uint64_t seed = 1;
    bool events = false, list = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return std::string(i + 1 < argc ? argv[++i] : ""); };
        if (a == "--start") start = value();
        else if (a == "--until") { if (!calendar::read(value().c_str(), until)) return fprintf(stderr, "bad date\n"), 2; }
        else if (a == "--seed") seed = std::strtoull(value().c_str(), nullptr, 10);
        else if (a == "--notes") notes = std::atoi(value().c_str());
        else if (a == "--events") events = true;
        else if (a == "--units") list = true;
        else return fprintf(stderr, "peace [--start ID] [--until DATE] [--seed S] [--notes N] [--events] [--units]\n"), 2;
    }
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign c;
    c.seed = seed;
    std::vector<std::string> said;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, said, start)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    std::map<std::string, int> kinds;                           // by their first words
    for (auto& n : said) ++kinds[n.substr(0, n.find(' ', n.find(':') == std::string::npos ? 0 : n.find(':') + 2))];
    printf("%s: %zu divisions and brigades of %d countries, %zu headquarters, %zu air groups; economy %s, governments %s; %zu notes\n", dateOf(c.start / 24).c_str(), c.units.size(),
        int(std::count_if(c.nations.begin(), c.nations.end(), [&](auto& n) { return n.start > 0; })), c.hqs.size(), c.wings.size(), c.home ? "yes" : "NO", c.cabinets ? "yes" : "NO", said.size());
    for (int i = 0; i < notes && size_t(i) < said.size(); ++i) printf("  note: %s\n", said[size_t(i)].c_str());
    auto one = [&](const Campaign& x) {
        std::map<int, int> state;
        int64_t men = 0, full = 0;
        int linked = 0, all = 0;
        for (auto& u : x.units) if (u.nation == x.player) { ++state[int(u.state)]; if (!u.gone_()) ++all, men += u.men, full += u.start, linked += u.formation >= 0; }
        int wars = 0;
        for (auto& n : x.nations) wars += n.foes != 0;
        const auto& e = x.home.economy;
        printf("%-18s %d of Germany's on the map (%d in the economy, which has %d), %lld of %lld men; states", dateOf(x.hour / 24).c_str(), all, linked, x.home ? e.now().divisions : 0, static_cast<long long>(men), static_cast<long long>(full));
        static const char* const name[] = {"mobilising", "ready", "withdrawing", "routed", "away", "on a train", "destroyed", "captured", "interned", "disbanded"};
        for (auto& [s, n] : state) printf(" %s %d", name[s], n);
        printf("; at war %d countries; %s\n", wars, x.home ? e.peace() ? "peace" : "MOBILISED" : "");
    };
    one(c);
    if (list) for (auto& u : c.units) if (u.nation == c.player) printf("  %-10s %-45s %6d/%d men %3d tanks, formation %d, %s\n", u.id.c_str(), u.name.c_str(), u.men, u.start, u.tanks, u.formation, c.types[size_t(u.type)].id.c_str());
    size_t told = 0;
    Campaign half;
    const int mid = (c.start / 24 + until) / 2;
    auto begun = std::chrono::steady_clock::now();
    int days = 0;
    while (c.hour < until * 24) {
        c.step();
        if (c.hour == mid * 24) { if (!half.ground) half = c; }
        for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; events || e.weight >= 3 || e.what == Event::War) printf("  %s %02d:00  %s: %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, c.nations[e.nation].name.c_str(), e.text.c_str());
        if (c.hour % 24 == 0) if (++days; calendar::dateOf(c.hour / 24).day == 1) one(c);
    }
    const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - begun).count();
    printf("%d days in %.1f s: %.0f ms a day\n", days, took, took * 1000 / std::max(1, days));
    // The same from the middle on, out of a file.
    Campaign again = half;
    const bool read = again.load(half.save());
    while (read && again.hour < until * 24) again.step();
    const bool same = read && again.hash() == c.hash();
    printf("%s\n", same ? "ok    saved in the middle it goes on the same" : read ? "FAIL  saved in the middle it goes another way" : "FAIL  a saved peace is not read");
    return !same;
}
