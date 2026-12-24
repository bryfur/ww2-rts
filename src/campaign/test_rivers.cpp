// Do the squares know the rivers of the map in use? From 21 to 24 December 2026 no square had one, because a tile had come to count its lines another way, and nothing said so.
//   test_rivers           WW2_DATA: Europe; Asia too, if asia.map lies there
// Great rivers at great towns, land without one, and how many squares have one at all. By the squares' file if it fits, else out of the tiles (15 seconds a chart).
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
using namespace campaign;

namespace {
struct Place { const char* what; double lon, lat; bool great; };
int look(int chart, const std::string& data, std::initializer_list<Place> places, int least, int most) {
    map::World world;
    std::string error;
    int wrong = 0;
    const std::string of = data + "/" + map::charts[chart].name;
    if (chart) map::openCharts(chart + 1), world.chart = chart;
    if (!world.open(of + ".map", of + ".vec", error)) return printf("FAIL  %s\n", error.c_str()), 1;
    const auto g = readGround(world, error);
    if (!g) return printf("FAIL  %s\n", error.c_str()), 1;
    for (const Place& p : places) {
        double x, y;
        map::project(p.lon, p.lat, x, y);
        const int c = g->cellAt(x, y);
        bool near = c >= 0 && g->great[size_t(c)], any = near;
        for (int d = 0; d < 8 && c >= 0; ++d) if (const int o = g->step(c, d); o >= 0) any |= g->great[size_t(o)] != 0;
        const bool ok = c >= 0 && g->land[size_t(c)] && any == p.great;
        printf("%s  %s: %s\n", ok ? "ok  " : "FAIL", p.what, c < 0 ? "off the squares" : !g->land[size_t(c)] ? "in the sea" : any ? "a great river" : "no great river"), wrong += !ok;
    }
    int land = 0, river = 0, great = 0;
    for (size_t c = 0; c < g->size(); ++c) if (g->land[c]) ++land, river += g->river[c] != 0, great += g->great[c] != 0;
    const bool ok = great >= least && great <= most && river > great;
    printf("%s  %s: of %d squares of land %d lie on a river, %d of them on a great one (%d to %d)\n", ok ? "ok  " : "FAIL", map::charts[chart].name, land, river, great, least, most);
    return wrong + !ok;
}
}  // namespace

int main() {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    int wrong = look(0, data, {{"Warsaw, the Vistula", 21.02, 52.24, true}, {"Cologne, the Rhine", 6.96, 50.94, true}, {"Kiev, the Dnieper", 30.52, 50.45, true}, {"Budapest, the Danube", 19.05, 47.50, true}, {"Stalingrad, the Volga", 44.52, 48.71, true},
                               {"Dresden, the Elbe", 13.74, 51.05, true}, {"Cairo, the Nile", 31.23, 30.05, true}, {"Luneburg heath", 9.95, 53.05, false}, {"the Sahara south of Tripoli", 14.0, 29.0, false}}, 8000, 25000);
    if (std::filesystem::exists(data + "/asia.map"))
        wrong += look(1, data, {{"Hankow, the Yangtze", 114.29, 30.58, true}, {"Ichang, the Yangtze", 111.28, 30.69, true}, {"Canton, the Pearl River", 113.25, 23.11, true}, {"Tungkwan, the Yellow River", 110.28, 34.60, true}, {"Tsinan, which it left from 1938 to 1947", 116.99, 36.72, false}, {"Mandalay, the Irrawaddy", 96.05, 21.97, true},
                                {"the Gobi", 106.0, 43.5, false}}, 16000, 45000);
    printf(wrong ? "FAILED, %d wrong\n" : "passed\n", wrong);
    return wrong;
}
