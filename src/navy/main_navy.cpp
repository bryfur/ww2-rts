// navy [--days N] [--seed N] [--runs N] [--log] [--squadron NAME] [--routes]: the war at sea by itself, with the land war as history had it for a
// background (who is at war, who holds Gdynia and Hel): for looking at the rules. With the whole war: out/campaign.
#include "calendar.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace navy;

constexpr int kFirst = calendar::dayOf(1939, 9, 1), kHour = kFirst * 24;
struct Land : Shore {
    const map::World& world;
    std::vector<uint8_t> near;                                  // who holds the nearest land, by 2 km
    int side = 0;
    explicit Land(const map::World& w) : world(w) {
        side = int(w.ownerSide) / 2, near.assign(size_t(side) * size_t(side), 0);
        std::vector<int> queue;
        for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) { const uint8_t o = w.owner[size_t(y * 2) * w.ownerSide + size_t(x * 2)]; if (o && o != 255) near[size_t(y * side + x)] = o, queue.push_back(y * side + x); }
        for (size_t k = 0, round = 0, end = queue.size(); round < 6; ++round, end = queue.size()) for (; k < end; ++k) for (int d : {1, -1, side, -side}) if (const int o = queue[k] + d; o >= 0 && size_t(o) < near.size() && !near[size_t(o)]) near[size_t(o)] = near[size_t(queue[k])], queue.push_back(o);
    }
    uint8_t germany = 0, poland = 0;
    Point gdynia, hel;
    int fallsGdynia = kHour + 13 * 24, fallsHel = kHour + 31 * 24;
    uint8_t owner(Point p) const override {
        const int x = int((p.x + 4096000.0) / 4000 * 1), y = int((p.y + 3686400.0) / 4000 * 1);
        (void)x, (void)y;
        const int cx = int((p.x + 4096000.0) / (double(8192000) / side)), cy = int((p.y + 3686400.0) / (double(8192000) / side));
        uint8_t o = cx < 0 || cy < 0 || cx >= side || cy >= side ? uint8_t(0) : near[size_t(cy * side + cx)];
        if (o < kNations && names[o] == "Danzig") o = germany;
        if (o == poland && apart(p, gdynia) < 12000 && hour >= fallsGdynia) o = germany;
        if (o == poland && apart(p, hel) < 30000 && hour >= fallsHel) o = germany;
        return o;
    }
    bool stands(const std::string&, uint8_t nation, Point p) const override { return !fallen[nation] && owner(p) == nation; }
    std::vector<std::string> names;
};

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", error, watch;
    int days = 35, runs = 1;
    uint64_t seed = 1;
    bool log = false, routes = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--days" && i + 1 < argc) days = std::atoi(argv[++i]);
        else if (a == "--runs" && i + 1 < argc) runs = std::atoi(argv[++i]);
        else if (a == "--seed" && i + 1 < argc) seed = strtoull(argv[++i], nullptr, 10);
        else if (a == "--log") log = true;
        else if (a == "--routes") routes = true;
        else if (a == "--squadron" && i + 1 < argc) watch = argv[++i];
        else return fprintf(stderr, "navy [--days N] [--seed N] [--runs N] [--log] [--squadron NAME] [--routes]\n"), 2;
    }
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    using Clock = std::chrono::steady_clock;
    auto t = Clock::now();
    auto since = [&] { const double ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count(); t = Clock::now(); return ms; };
    Navy start;
    std::vector<std::string> notes;
    Files files = findFiles();
    if (const char* oob = std::getenv("WW2_OOB")) files.oob = oob;
    if (!read(files, world, calendar::dayOf(1939, 9, 1), start, error, notes)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    printf("read in %.0f ms: %zu ships in %zu squadrons, %zu ports, %zu batteries\n", since(), start.ships.size(), start.squadrons.size(), start.book->ports.size(), start.batteries.size());
    for (auto& n : notes) printf("  %s\n", n.c_str());
    auto at = [](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return Point{int32_t(x), int32_t(y)}; };
    if (routes) {
        struct { const char *a, *b; int draught, length; } all[] = {{"Gdynia", "Leith", 35, 110}, {"Kiel", "Wilhelmshaven", 45, 120}, {"Kiel", "Wilhelmshaven", 99, 251}, {"Pillau", "Brest", 95, 200}, {"Sevastopol", "Taranto", 60, 150}, {"Leningrad", "Murmansk", 60, 150}, {"Peiraiás", "Brindisi", 40, 100}, {"Narvik", "Emden", 80, 150}, {"Luleå", "Stettin", 70, 150}, {"Hel", "Kronstadt", 30, 80}, {"Genova", "Alexandria", 90, 190}, {"Archangel", "Liverpool", 90, 190}, {"Danzig", "Hel", 82, 128}, {"Gdynia", "Kiel", 50, 100}};
        for (auto& r : all) {
            Water::Ship s; s.draught = r.draught, s.length = r.length;
            std::vector<int> used;
            since();
            const auto w = start.book->water.way(at(0, 0), at(0, 0), s);
            const Port &a = start.book->ports[size_t(start.book->port(r.a))], &b = start.book->ports[size_t(start.book->port(r.b))];
            const auto way = start.book->water.way(a.lane.front(), b.lane.front(), s, &used);
            double l = 0;
            for (size_t i = 0; i + 1 < way.size(); ++i) l += apart(way[i], way[i + 1]);
            printf("%s to %s: %.0f sea miles, %zu points, %.0f ms", r.a, r.b, l / 1852, way.size(), since());
            for (int u : used) printf(", %s", start.book->water.passages[size_t(u)].name.c_str());
            printf("\n");
        }
        return 0;
    }
    Land land(world);
    land.names = start.book->nations;
    auto id = [&](const char* n) { for (int i = 1; i < kNations; ++i) if (land.names[size_t(i)] == n) return uint8_t(i); return uint8_t(0); };
    land.germany = id("Germany"), land.poland = id("Poland"), land.gdynia = at(18.54, 54.53), land.hel = at(18.79, 54.62), land.start = kHour * 60 + 285, land.player = land.germany;
    const uint8_t uk = id("United Kingdom"), fr = id("France");
    std::map<std::string, int> fates;
    std::map<std::string, std::map<std::string, int>> of;
    double total = 0;
    for (int run = 0; run < runs; ++run) {
        Navy n = start;
        land.seed = seed + uint64_t(run), land.foes = {}, land.friends = {}, land.fallen = {}, land.hour = kHour + 4;
        auto war = [&](uint8_t a, uint8_t b) { land.foes[a] |= 1ull << b, land.foes[b] |= 1ull << a; };
        auto pact = [&](uint8_t a, uint8_t b) { land.friends[a] |= 1ull << b, land.friends[b] |= 1ull << a; };
        war(land.germany, land.poland), pact(uk, fr);
        land.pledged[uk] = land.pledged[fr] = 1ull << land.poland;
        // The dive bombers of the first days, near the coast: some thirty from Pomerania [air_units.tsv has them; here by hand].
        land.planes = {{1, land.germany, at(16.0, 54.2), 250, 33, 75, true, false}, {2, land.germany, at(18.9, 54.3), 150, 12, 85, true, false}, {3, land.germany, at(19.9, 54.6), 300, 12, 60, false, true}};
        n.begin(land);
        since();
        size_t heard = 0;
        uint64_t h = 0;
        for (land.hour = kHour + 4; land.hour < kHour + days * 24; ++land.hour) {
            if (land.hour == kHour + 59) war(uk, land.germany), pact(uk, land.poland), pact(fr, land.poland);
            if (land.hour == kHour + 65) war(fr, land.germany);
            land.fallen[land.poland] = land.hour > kHour + 36 * 24;
            land.needs.clear();
            if (land.hour < land.fallsHel) { if (land.hour < kHour + 6 * 24 + 6) land.needs.push_back({land.germany, at(18.670, 54.408), 400}); else if (land.hour < land.fallsGdynia) land.needs.push_back({land.germany, at(18.52, 54.55), 800}); land.needs.push_back({land.germany, at(18.72, 54.66), 200}); }
            n.plan(land);
            if (log) for (auto& c : n.clashes) printf("%2d Sep %02d:%02d  %s\n", land.hour / 24 - kFirst + 1, land.hour % 24, c.from / 60, c.name.c_str());
            if (!watch.empty()) for (size_t k = 0; k < n.squadrons.size(); ++k) if (n.squadrons[k].name.rfind(watch, 0) == 0 && !n.squadrons[k].ships.empty()) { const Pose p = n.lead(int(k), 0); double lon, lat; map::unproject(p.x, p.y, lon, lat); const Ship& s = n.ships[size_t(n.squadrons[k].ships[0])]; printf("  %d/%02d %s: %.3f %.3f, %s%s, %d knots, port %d, path %zu, hull %d, fuel %d, %s\n", land.hour / 24 - kFirst + 1, land.hour % 24, n.squadrons[k].name.c_str(), lon, lat, words(n.squadrons[k].task.order), p.moored ? " moored" : "", n.squadrons[k].knots, n.squadrons[k].port, n.squadrons[k].path.size(), s.hull, s.miles, words(Why(n.squadrons[k].why))); }
            n.settle(land);
            for (; heard < n.news.size(); ++heard) if (const News& e = n.news[heard]; log) printf("%2d Sep %02d:%02d  %s[%s] %s\n", e.hour / 24 - kFirst + 1, e.hour % 24, e.second / 60, e.weight > 1 ? "** " : "", land.names[e.nation].c_str(), e.text.c_str());
        }
        total += since(), h = n.hash();
        Navy again = start;
        if (!again.load(n.save()) || again.hash() != h) printf("A SAVE THAT DOES NOT COME BACK\n");
        if (runs == 1) printf("%d days in %.0f ms, state %zu bytes, hash %016llx\n", days, total, n.save().size(), static_cast<unsigned long long>(h));
        std::map<std::string, int> sunk;
        for (auto& s : n.ships) if (s.nation == land.poland || (s.gone() && runs == 1)) {
            std::string f = s.gone() ? s.fate : s.squadron >= 0 && n.squadrons[size_t(s.squadron)].port >= 0 ? "at " + n.book->ports[size_t(n.squadrons[size_t(s.squadron)].port)].name : "at sea";
            const std::string when = s.gone() ? " on day " + std::to_string(s.endHour / 24 - kFirst + 1) : "";
            if (runs == 1) printf("  %-28s %s%s\n", s.name.c_str(), f.c_str(), when.c_str());
            if (s.nation == land.poland) ++of[s.name][s.gone() ? (s.state == State::Sunk ? f.substr(0, f.find(',')) : f) : f];
        }
        for (auto& l : n.losses) if (l.nation == land.germany) ++fates[n.ships[size_t(l.ship)].name + " " + words(Cause(l.cause))];
    }
    if (runs > 1) {
        printf("%d runs of %d days, %.0f ms each\n", runs, days, total / runs);
        for (auto& [name, f] : of) { printf("  %-20s", name.c_str()); for (auto& [w, k] : f) printf("  %s %d", w.c_str(), k); printf("\n"); }
        for (auto& [w, k] : fates) printf("  lost by Germany: %s %d\n", w.c_str(), k);
    }
    return 0;
}
