// sealanes OUT: the bends of every way of data/navy/oceans.tsv whose straight line over the ball would go ashore, found on the shores of the globe (WW2_DATA/world.globe, twenty kilometres fine): data/navy/ocean_lanes.tsv.
// To be run again whenever a row of oceans.tsv changes. Some seconds.
#include "map/globe.hpp"
#include "navy.hpp"
#include "net.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <queue>
#include <unordered_map>

namespace {
constexpr int kWide = 2048, kHigh = 1024;
constexpr double kEnd = 25;                                     // miles from a harbour or a strait within which the picture is too coarse to be asked
using map::ball::Dir;
struct Shores {
    map::Globe g;
    bool open(const std::string& file) {
        if (!g.open(file)) return false;
        g.shore.resize(size_t(kWide) * kHigh);
        for (auto& c : g.chunks) if (const auto& p = g.pictures[c.picture]; p.name == "coast" && p.width >> c.level == kWide) if (std::vector<uint8_t> b; g.read(c, b)) std::memcpy(g.shore.data() + size_t(c.row) * kWide, b.data(), b.size());
        return true;
    }
    bool dry(int x, int y) const { return g.shore[size_t(std::clamp(y, 0, kHigh - 1)) * kWide + size_t(x & (kWide - 1))] > 100; }
    static Dir at(int x, int y) { return map::ball::at((x + 0.5) / kWide * 360 - 180, (y + 0.5) / kHigh * 180 - 90); }
    static int cell(Dir d) { double lon, lat; map::ball::lonLat(d, lon, lat); return std::clamp(int((lat + 90) / 180 * kHigh), 0, kHigh - 1) * kWide + (int(std::floor((lon + 180) / 360 * kWide)) & (kWide - 1)); }
    // Miles of a straight way that lie ashore, but for those near its ends a and b.
    double ashore(Dir from, Dir to, Dir a, Dir b) const {
        const double l = navy::seaMiles(from, to), angle = std::acos(std::clamp(map::ball::dot(from, to), -1.0, 1.0));
        double out = 0;
        if (angle > 1e-6) for (double m = 0; m <= l; m += 5) {
            const double t = m / l;
            const Dir p = map::ball::unit(from * (std::sin((1 - t) * angle)) + to * std::sin(t * angle));
            const int c = cell(p);
            if (dry(c % kWide, c / kWide) && navy::seaMiles(p, a) > kEnd && navy::seaMiles(p, b) > kEnd) out += 5;
        }
        return out;
    }
    std::vector<Dir> way(Dir a, Dir b) const {
        const int from = cell(a), to = cell(b);
        std::unordered_map<int, std::pair<float, int>> best;
        std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<>> open;
        best[from] = {0, -1}, open.push({0, from});
        while (!open.empty()) {
            const int c = open.top().second;
            const float guess = open.top().first;
            open.pop();
            if (c == to) break;
            const int x = c % kWide, y = c / kWide;
            const Dir here = at(x, y);
            const float g = best[c].first;
            if (guess > g + float(navy::seaMiles(here, b)) * 1.001f + 0.1f) continue;
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) if ((dx || dy) && y + dy >= 0 && y + dy < kHigh) {
                const int nx = (x + dx) & (kWide - 1), ny = y + dy, n = ny * kWide + nx;
                const Dir p = at(nx, ny);
                bool near = false;
                for (int v = -1; v <= 1; ++v) for (int u = -1; u <= 1; ++u) near |= dry(nx + u, ny + v);
                const bool end = navy::seaMiles(p, a) < kEnd || navy::seaMiles(p, b) < kEnd;
                const float cost = g + float(navy::seaMiles(here, p)) * (dry(nx, ny) && !end ? 30.0f : near ? 1.25f : 1.0f);
                if (auto [it, fresh] = best.try_emplace(n, cost, c); !fresh) { if (cost >= it->second.first) continue; it->second = {cost, c}; }
                open.push({cost + float(navy::seaMiles(p, b)), n});
            }
        }
        std::vector<Dir> all{b};
        if (best.count(to)) for (int c = best[to].second; c >= 0 && c != from; c = best[c].second) all.push_back(at(c % kWide, c / kWide));
        all.push_back(a), std::reverse(all.begin(), all.end());
        // Pulled tight: from each bend as far on as one can sail straight.
        std::vector<Dir> out{a};
        for (size_t i = 0; i + 1 < all.size();) {
            size_t k = i + 1;
            for (size_t j = i + 2; j < all.size(); ++j) if (ashore(all[i], all[j], a, b) <= 0) k = j;
            out.push_back(all[i = k]);
        }
        return out;
    }
};
}  // namespace

int main(int argc, char** argv) {
    navy::Net net;
    std::string error;
    if (argc != 2) return fprintf(stderr, "sealanes OUT\n"), 2;
    Shores s;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!net.read(navy::findFiles().navy, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!s.open(data + "/world.globe")) return fprintf(stderr, "no globe in %s\n", data.c_str()), 1;
    FILE* f = fopen(argv[1], "w");
    if (!f) return fprintf(stderr, "cannot write %s\n", argv[1]), 1;
    fputs("# Where the ways of oceans.tsv bend, so that none of them goes ashore: made by out/sealanes out of the shores of the globe. by: degrees east and north, from `from` to `to`.\nfrom\tto\tby\n", f);
    int bent = 0;
    for (size_t i = 0; i < net.points.size(); ++i) for (auto& l : net.points[i].links) if (l.to > int(i)) {
        const Dir a = net.points[i].at, b = net.points[size_t(l.to)].at;
        if (s.ashore(a, b, a, b) <= 0) continue;
        const auto way = s.way(a, b);
        std::string by;
        double left = 0;
        for (size_t k = 0; k + 1 < way.size(); ++k) left += s.ashore(way[k], way[k + 1], a, b);
        for (size_t k = 1; k + 1 < way.size(); ++k) { double lon, lat; map::ball::lonLat(way[k], lon, lat); char t[40]; std::snprintf(t, sizeof t, "%s%.2f %.2f", by.empty() ? "" : ";", lon, lat), by += t; }
        if (left > 0) printf("%s - %s: %.0f miles still go over land\n", net.points[i].name.c_str(), net.points[size_t(l.to)].name.c_str(), left);
        if (!by.empty()) fprintf(f, "%s\t%s\t%s\n", net.points[i].name.c_str(), net.points[size_t(l.to)].name.c_str(), by.c_str()), ++bent;
    }
    fclose(f), printf("%d ways bend\n", bent);
}
