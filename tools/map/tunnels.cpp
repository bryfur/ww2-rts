// Which tunnels of today the map's railways run through:  tunnels SET [asia] TODAY.txt      writes SET/rail-tunnels.lin or SET/asia-tunnels.lin (World::openTunnels)
// TODAY.txt: tools/map/tunnels.py. Kept is each tunnel along which, within 40 m, a railway of the map runs. So a line that goes under ground there is not drawn over the streets or the mountain, and one that our
// dated lines have by mistake where only a later tunnel is (Berlin's of 2006 under the Tiergarten) is not drawn at all. Wrong where a line of the time was put under ground later in its own place.
#include "map/world.hpp"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
int main(int argc, char** argv) {
    const bool asia = argc == 4 && !std::strcmp(argv[2], "asia");
    if (argc != 3 + asia) return fprintf(stderr, "tunnels SET [asia] TODAY.txt\n"), 2;
    const std::string dir = argv[1], of = dir + (asia ? "/asia" : "/europe"), to = dir + (asia ? "/asia-tunnels.lin" : "/rail-tunnels.lin");
    std::remove(to.c_str());
    map::World w;
    std::string error;
    if (asia) map::openCharts(2), w.chart = 1;
    if (!w.open(of + ".map", of + ".vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    std::ifstream in(argv[2 + asia]);
    std::vector<std::vector<int32_t>> kept;
    double km = 0;
    size_t all = 0;
    for (std::string l, one; std::getline(in, l); ++all) {
        std::vector<int32_t> p;
        std::istringstream s(l);
        double most = 0, len = 0;
        while (std::getline(s, one, ';')) if (double lon, lat, x, y; std::sscanf(one.c_str(), "%lf %lf", &lon, &lat) == 2 && map::whose(lon, lat) == asia) map::project(asia, lon, lat, x, y), p.push_back(int32_t(std::lround(x * 10))), p.push_back(int32_t(std::lround(y * 10)));
        for (size_t i = 0; i + 3 < p.size(); i += 2) {
            const double x0 = p[i] / 10.0, y0 = p[i + 1] / 10.0, dx = p[i + 2] / 10.0 - x0, dy = p[i + 3] / 10.0 - y0, d = std::hypot(dx, dy);
            const int k = std::max(1, int(d / 50));
            len += d;
            for (int j = 0; j < k; ++j) {
                const double x = x0 + dx * (j + 0.5) / k, y = y0 + dy * (j + 0.5) / k;
                const auto r = w.rail(x - 45, y - 45, x + 45, y + 45);
                bool by = false;
                for (size_t q = 0; q + 3 < r.size() && !by; q += 4) {
                    const double tx = r[q + 2] - r[q], ty = r[q + 3] - r[q + 1], l2 = tx * tx + ty * ty + 1e-9, f = std::clamp(((x - r[q]) * tx + (y - r[q + 1]) * ty) / l2, 0.0, 1.0);
                    by = std::hypot(x - r[q] - f * tx, y - r[q + 1] - f * ty) < 40 && std::fabs(tx * dx + ty * dy) > 0.8 * std::sqrt(l2) * d;
                }
                most += by * d / k;
            }
        }
        if (most > 20) kept.push_back(p), km += len / 1000;
    }
    std::ofstream o(to, std::ios::binary);
    const uint32_t n = uint32_t(kept.size());
    o.write("WW2LIN1", 8), o.write(reinterpret_cast<const char*>(&n), 4);
    for (auto& p : kept) {
        for (size_t i = 0; i < p.size(); i += 2) p[i] -= int32_t(std::lround(map::east(asia) * 10));         // a chart's files count from its own middle
        const uint8_t head[2] = {map::Rail, 0};
        const uint32_t m = uint32_t(p.size() / 2);
        o.write(reinterpret_cast<const char*>(head), 2), o.write(reinterpret_cast<const char*>(&m), 4), o.write(reinterpret_cast<const char*>(p.data()), long(p.size() * 4));
    }
    printf("%s: %u of %zu tunnels, %.0f km\n", to.c_str(), n, all, km);
    return !o;
}
