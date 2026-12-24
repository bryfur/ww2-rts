// Which tunnels of today the map's railways run through:  tunnels SET [asia] TODAY      writes SET/rail-tunnels.lin or SET/asia-tunnels.lin (World::openTunnels)
// TODAY: the text of tools/map/tunnels.py, or the folder that osm.cpp has picked for the net. Kept is each tunnel along which, within 40 m, a railway of the map runs. So a line that goes under ground there is not drawn over the streets or the mountain, and one that our
// dated lines have by mistake where only a later tunnel is (Berlin's of 2006 under the Tiergarten) is not drawn at all. Wrong where a line of the time was put under ground later in its own place.
#include "map/world.hpp"
#include "osm.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
// Each tunnel as text, "lon lat;lon lat": ways that meet end to end are counted together, and under 120 m it is a passage under a road.
std::string picked(const std::string& dir) {
    const osm::Mapped nodes(dir + "/nodes.bin"), file(dir + "/ways.bin");
    const auto* q = reinterpret_cast<const osm::Node*>(nodes.p);
    std::vector<std::vector<uint32_t>> ways;
    std::unordered_map<uint32_t, uint32_t> of;
    auto root = [&](uint32_t v) { while (of.try_emplace(v, v).first->second != v) v = of[v]; return v; };
    for (const uint8_t *p = file.p, *e = p + file.n; p < e;) {
        osm::Way_ w;
        std::memcpy(&w, p, sizeof w), p += sizeof w;
        if (w.kind == osm::Rail && w.flags & osm::Tunnel && w.n > 1) ways.emplace_back(w.n), std::memcpy(ways.back().data(), p, w.n * 4ull), of[root(ways.back().front())] = root(ways.back().back());
        p += w.n * 4ull + w.text;
    }
    auto size = [&](const std::vector<uint32_t>& w) { double m = 0; for (size_t i = 1; i < w.size(); ++i) m += std::hypot((q[w[i]].lon - double(q[w[i - 1]].lon)) * std::cos(q[w[i]].lat * 1.745329e-9), q[w[i]].lat - double(q[w[i - 1]].lat)) * 0.0111320; return m; };
    std::unordered_map<uint32_t, double> total;
    for (auto& w : ways) total[root(w[0])] += size(w);
    std::string out;
    char b[64];
    for (auto& w : ways) if (total[root(w[0])] >= 120) {
        for (uint32_t k : w) snprintf(b, sizeof b, "%.6f %.6f;", q[k].lon / 1e7, q[k].lat / 1e7), out += b;
        out.back() = '\n';
    }
    return out;
}
int main(int argc, char** argv) {
    const bool asia = argc == 4 && !std::strcmp(argv[2], "asia");
    if (argc != 3 + asia) return fprintf(stderr, "tunnels SET [asia] TODAY.txt\n"), 2;
    const std::string dir = argv[1], of = dir + (asia ? "/asia" : "/europe"), to = dir + (asia ? "/asia-tunnels.lin" : "/rail-tunnels.lin");
    std::remove(to.c_str());
    map::World w;
    std::string error;
    if (asia) map::openCharts(2), w.chart = 1;
    if (!w.open(of + ".map", of + ".vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    const std::string today = argv[2 + asia];
    std::ifstream text(today);
    std::stringstream in;
    if (std::filesystem::is_directory(today)) in << picked(today);
    else in << text.rdbuf();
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
