// The railways of the real map, square by square (ground.cpp): what hangs together, which town has no station, and that no two shores are joined
// which no bridge or dam joined. Needs the map: WW2_DATA.   test_rail [--nets] [--dump FILE]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()), failures += !ok; }
struct Nets { std::vector<int32_t> of; std::vector<int> size; };
// Which squares hang together by rail, without leaving a country if `home`: in peace a train stays at home.
Nets nets(const Ground& g, bool home, int x0 = 0, int y0 = 0, int x1 = 1 << 20, int y1 = 1 << 20) {
    Nets n;
    n.of.assign(g.size(), 0), n.size.push_back(0);
    auto in = [&](int c) { return g.x(c) >= x0 && g.x(c) <= x1 && g.y(c) >= y0 && g.y(c) <= y1; };
    std::vector<int32_t> queue;
    for (int c0 : g.landCells) if (g.rail[size_t(c0)] && !n.of[size_t(c0)] && in(c0)) {
        const auto id = int32_t(n.size.size());
        n.of[size_t(c0)] = id, queue.assign(1, c0);
        for (size_t i = 0; i < queue.size(); ++i) for (int d = 0; d < 8; ++d) if (g.rail[size_t(queue[i])] >> d & 1)
            if (const int q = g.step(queue[i], d); q >= 0 && !n.of[size_t(q)] && in(q) && (!home || g.home[size_t(q)] == g.home[size_t(c0)])) n.of[size_t(q)] = id, queue.push_back(q);
        n.size.push_back(int(queue.size()));
    }
    return n;
}
struct Spot { const char* name; double lon, lat; };
int cell(const Ground& g, const Spot& s) { double x, y; map::project(s.lon, s.lat, x, y); return g.cellAt(x, y); }
// The nets with a station in the town's square or one beside it.
std::vector<int32_t> at(const Ground& g, const Nets& n, int c, uint8_t home = 0) {
    std::vector<int32_t> v;
    if (c < 0) return v;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) if (const int qx = g.x(c) + x, qy = g.y(c) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h)
        if (const int q = qy * g.w + qx; n.of[size_t(q)] && (!home || g.home[size_t(q)] == home)) v.push_back(n.of[size_t(q)]);
    return v;
}
bool joined(const Ground& g, const Nets& n, const Spot& a, const Spot& b) {
    const auto u = at(g, n, cell(g, a)), v = at(g, n, cell(g, b));
    for (int32_t k : u) if (std::find(v.begin(), v.end(), k) != v.end()) return true;
    return false;
}
}  // namespace

int main(int argc, char** argv) {
    bool talk = false;
    std::string dump;
    for (int i = 1; i < argc; ++i) if (std::string(argv[i]) == "--nets") talk = true; else if (std::string(argv[i]) == "--dump" && i + 1 < argc) dump = argv[++i];
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    const auto ground = readGround(world, error);
    if (!ground) return printf("FAIL  %s\n", error.c_str()), 1;
    const Ground& g = *ground;
    const Nets own = nets(g, true), all = nets(g, false);
    std::map<uint8_t, std::string> name;
    for (auto& c : world.countries) name[c.id] = c.name;

    bool whole = true;                                          // a line leads both ways and stays on land
    for (int c = 0; c < int(g.size()); ++c) for (int d = 0; d < 8; ++d) if (g.rail[size_t(c)] >> d & 1) { const int q = g.step(c, d); whole &= g.land[size_t(c)] && q >= 0 && g.land[size_t(q)] && g.rail[size_t(q)] >> (d ^ 4) & 1; }
    check(whole, "every line leads from land to land, and back");

    std::map<uint8_t, int32_t> main;                            // the greatest net of each country
    for (int c : g.landCells) if (const int32_t n = own.of[size_t(c)]) if (int32_t& m = main[g.home[size_t(c)]]; own.size[size_t(n)] > own.size[size_t(m)]) m = n;
    if (!dump.empty()) if (FILE* f = fopen(dump.c_str(), "w")) {
        fprintf(f, "x\ty\tlon\tlat\thome\tland\trail\tnet\tmain\n");
        for (int c = 0; c < int(g.size()); ++c) if (g.home[size_t(c)] || g.rail[size_t(c)]) { double lon, lat; map::unproject(g.mapX(c), g.mapY(c), lon, lat); fprintf(f, "%d\t%d\t%.3f\t%.3f\t%d\t%d\t%d\t%d\t%d\n", g.x(c), g.y(c), lon, lat, g.home[size_t(c)], g.land[size_t(c)], g.rail[size_t(c)], own.of[size_t(c)], main[g.home[size_t(c)]] == own.of[size_t(c)]); }
        fclose(f);
    }
    if (talk) {
        std::map<int32_t, int> first;
        for (int c : g.landCells) if (own.of[size_t(c)]) first.try_emplace(own.of[size_t(c)], c);
        std::vector<std::pair<int, int>> list;
        for (auto& [n, c] : first) if (own.size[size_t(n)] >= 4) list.push_back({-own.size[size_t(n)], c});
        std::sort(list.begin(), list.end(), [&](auto& a, auto& b) { return std::pair(g.home[size_t(a.second)], a.first) < std::pair(g.home[size_t(b.second)], b.first); });
        for (auto& [k, c] : list) {
            std::string towns;
            int count = 0;
            for (auto& t : g.cities) if (own.of[size_t(t.cell)] == own.of[size_t(c)] && ++count <= 5) towns += " " + t.name;
            double lon, lat;
            map::unproject(g.mapX(c), g.mapY(c), lon, lat);
            printf("net   %-16s %5d squares, from %.2f %.2f:%s\n", name[g.home[size_t(c)]].c_str(), -k, lon, lat, towns.c_str());
        }
    }

    const std::pair<Spot, Spot> kJoined[] = {
        {{"Paris", 2.35, 48.86}, {"Marseille", 5.38, 43.30}}, {{"Paris", 2.35, 48.86}, {"Nice", 7.26, 43.70}}, {{"Paris", 2.35, 48.86}, {"Lyon", 4.85, 45.75}}, {{"Paris", 2.35, 48.86}, {"Dijon", 5.03, 47.32}},
        {{"Madrid", -3.70, 40.42}, {"Barcelona", 2.17, 41.39}}, {{"Madrid", -3.70, 40.42}, {"Seville", -5.99, 37.39}}, {{"Rome", 12.50, 41.90}, {"Reggio", 15.65, 38.11}}, {{"Rome", 12.50, 41.90}, {"Turin", 7.68, 45.07}},
        {{"London", -0.12, 51.51}, {"Aberdeen", -2.10, 57.15}}, {{"Moscow", 37.62, 55.75}, {"Baku", 49.87, 40.38}}, {{"Moscow", 37.62, 55.75}, {"Sevastopol", 33.53, 44.60}}, {{"Moscow", 37.62, 55.75}, {"Leningrad", 30.32, 59.94}}};
    for (auto& [a, b] : kJoined) check(joined(g, own, a, b), std::string(a.name) + " and " + b.name + " hang together by rail, without leaving the country");

    // Shores with trains on both sides and nothing but ships between them in 1936 to 1939. Where the whole continent joins them by land: only the squares round the water.
    struct Strait { const char* name; Spot a, b; bool round; };
    const Strait kStraits[] = {{"the strait of Messina", {"", 15.56, 38.19}, {"", 15.64, 38.22}, false}, {"the Great Belt", {"", 11.14, 55.33}, {"", 10.79, 55.31}, false}, {"the Bosporus", {"", 28.98, 41.01}, {"", 29.02, 41.00}, false},
        {"the Sound at Copenhagen", {"", 12.57, 55.68}, {"", 13.00, 55.61}, true}, {"the Sound at Helsingör", {"", 12.61, 56.03}, {"", 12.69, 56.04}, true}, {"the strait of Kerch", {"", 36.47, 45.35}, {"", 37.0, 45.2}, true},
        {"the Channel", {"", 1.31, 51.12}, {"", 1.85, 50.95}, false}, {"the Irish Sea", {"", -4.63, 53.31}, {"", -6.13, 53.29}, false}, {"the North Channel", {"", -5.03, 54.90}, {"", -5.81, 54.85}, false}, {"the Solent", {"", -1.10, 50.80}, {"", -1.16, 50.73}, false},
        {"the strait of Gibraltar", {"", -5.45, 36.13}, {"", -5.32, 35.89}, false}, {"the Fehmarn Belt", {"", 11.23, 54.50}, {"", 11.35, 54.66}, true}, {"the sea to Gedser", {"", 12.10, 54.17}, {"", 11.93, 54.57}, true}, {"the sea between Trelleborg and Sassnitz", {"", 13.16, 55.37}, {"", 13.64, 54.51}, true}};
    for (auto& s : kStraits) {
        const int a = cell(g, s.a), b = cell(g, s.b), r = 6;
        const Nets near = s.round ? nets(g, false, std::min(g.x(a), g.x(b)) - r, std::min(g.y(a), g.y(b)) - r, std::max(g.x(a), g.x(b)) + r, std::max(g.y(a), g.y(b)) + r) : Nets{};
        const Nets& n = s.round ? near : all;
        // The squares themselves, not those beside them: the other shore is one of those.
        auto own = [&](int c, int other) { std::vector<int32_t> v; int best = 99; for (int y = -2; y <= 2; ++y) for (int x = -2; x <= 2; ++x) { const int q = c + y * g.w + x; if (!n.of[size_t(q)]) continue; const int d = x * x + y * y, e = (g.x(q) - g.x(other)) * (g.x(q) - g.x(other)) + (g.y(q) - g.y(other)) * (g.y(q) - g.y(other)); if (d <= e && d < best) best = d, v.assign(1, n.of[size_t(q)]); } return v; };
        const auto u = own(a, b), v = own(b, a);
        check(u.empty() || v.empty() || u[0] != v[0], std::string("no train crosses ") + s.name + (u.empty() || v.empty() ? " (no line at one of its shores)" : ""));
    }

    // Every town of more than 100,000 people has a station of its country's main net in its square or beside it.
    struct Except { const char *town, *why; };                  // each with its reason; whoever is joined after all is a fault here too, so that the list stays true
    const Except kExcept[] = {{"København", "Zealand: trains cross the Great Belt by ferry"}, {"Palermo", "Sicily: by ferry from Villa San Giovanni"}, {"Catania", "Sicily"}, {"Messina", "Sicily"}, {"Cagliari", "Sardinia"}, {"Belfast", "Ireland"},
        {"Palma de Mallorca", "an island"}, {"Son Rapinya", "an island"}, {"Königsberg", "East Prussia: through the Corridor, over Polish land"}, {"Danzig", "the Free City: every line out of it crosses Polish land"},
        {"Esenyurt", "European Turkey: over the Bosporus by ferry"}, {"Ashkhabad", "the Transcaspian line: over the Caspian by ferry, or by Tashkent, off the map"}, {"Guryev", "its line to Kandagach was being built from 1936 on"},
        {"Gaziantep", "its railway came in 1953 and later"}, {"Şahinbey", "Gaziantep"}, {"Antalya", "never had a railway"}, {"Kepez", "Antalya"}, {"Tangier", "a zone of its own"}, {"Tetuán", "Spanish Morocco: a narrow line to Ceuta, on no map we have"}, {"Villa Alhucemas", "Spanish Morocco: no railway"}};
    // Whole countries. The people there are of today's figures, halved, and most of these lines lie beyond the map's edge.
    const Except kLands[] = {{"Iran", "in January 1936 only Tabriz had a railway that led out; the Transiranian ran from 1938 on"}, {"Iraq", "its lines begin south of the map but for the one to Kirkuk"}, {"Syria", "its lines end at Homs, Tripoli and Nusaybin"}};
    const double kAfrica = 37.6;                                // France's Algeria: a net of its own, over the sea; no town of France itself lies so far south
    std::vector<uint8_t> met(sizeof kExcept / sizeof *kExcept);
    int towns = 0, without = 0, named = 0;
    for (auto& t : g.cities) if (t.people >= 100) {
        ++towns;
        double lon, lat;
        map::unproject(g.mapX(t.cell), g.mapY(t.cell), lon, lat);
        const auto v = at(g, own, t.cell, t.country);
        const std::string& land = name[t.country];
        const Except* e = nullptr;
        for (size_t k = 0; k < met.size(); ++k) if (t.name == kExcept[k].town) e = &kExcept[k], met[k] = 1;
        for (auto& k : kLands) if (land == k.town) e = &k;
        const char* why = e ? e->why : land == "France" && lat < kAfrica ? "Algeria: over the sea" : nullptr;
        if (std::find(v.begin(), v.end(), main[t.country]) != v.end()) {
            // Beside Messina's square lies one of Calabria's.
            if (e && e >= kExcept && e < kExcept + met.size() && std::string(why) != "Sicily") printf("      %s (%s) is joined and named as an exception\n", t.name.c_str(), land.c_str()), ++without;
            continue;
        }
        if (why) { if (talk) printf("      %s (%s), %d,000 people: %s\n", t.name.c_str(), land.c_str(), t.people, why); ++named; continue; }
        ++without;
        int net = 0;
        for (int32_t k : v) net = std::max(net, own.size[size_t(k)]);
        printf("      %s (%s), %d,000 people, %.2f %.2f: %s\n", t.name.c_str(), name[t.country].c_str(), t.people, lon, lat, net ? ("its net has only " + std::to_string(net) + " squares").c_str() : "no station");
    }
    check(!without, "all " + std::to_string(towns) + " towns of more than 100,000 people have a station of their country's main net, but " + std::to_string(named) + " named with their reason: " + std::to_string(without) + " others have not");
    for (size_t k = 0; k < met.size(); ++k) if (!met[k]) check(false, std::string(kExcept[k].town) + " is named as an exception and is no town of the map");
    printf(failures ? "%d FAILED\n" : "all is well\n", failures);
    return failures != 0;
}
