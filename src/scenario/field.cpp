#include "field.hpp"
#include <algorithm>
#include <cmath>
#include <memory>

namespace scenario {
using namespace sim;

void Field::cut(double lat, double lon, int across, int up) {
    double cx, cy;
    map::project(lon, lat, cx, cy);
    const double tile = map::tileSize(10);
    auto tx = uint32_t((cx - map::kX0) / tile - (across - 1) / 2.0), ty = uint32_t((cy - map::kY0) / tile - (up - 1) / 2.0);
    scene_.x = map::kX0 + tx * tile, scene_.y = map::kY0 + ty * tile;
    // A tile is 8 km with 256 cells of 31.25 m; the battle's cells are 32 m, so 250 of them fill a tile. Each takes what lies at its middle.
    Ground& g = b.ground;
    const int per = int(tile / 32);
    g.w = across * per, g.h = up * per, g.cell = 32;
    g.height.assign(size_t(g.w) * size_t(g.h), 0), g.cover.assign(g.height.size(), Open), g.edge.assign(g.height.size(), None);
    int16_t* high = &g.height[0];
    uint8_t* cover = &g.cover[0];
    auto t = std::make_unique<map::Tile>();
    for (int j = 0; j < up; ++j) for (int i = 0; i < across; ++i) {
        world_.bare(10, tx + uint32_t(i), ty + uint32_t(j), *t);
        for (int v = 0; v < per; ++v) for (int u = 0; u < per; ++u) {
            const size_t c = g.at(i * per + u, j * per + v);
            const int x = int((u + 0.5) * 32 * map::kCells / tile), y = int((v + 0.5) * 32 * map::kCells / tile);
            high[c] = int16_t(t->height[(y + 1) * map::kHeightN + x + 1] - 5000);
            const int k = t->cover[((y + 1) * map::kCoverN + x + 1) * 2] & 15;
            cover[c] = k == map::Tree ? Wood : k == map::Built ? Buildings : k == map::Water ? Water : Open;
        }
    }
}
void Field::place(double lat, double lon, int32_t& x, int32_t& y) const {
    double u, v;
    map::project(lon, lat, u, v);
    x = int32_t(u - scene_.x), y = int32_t(v - scene_.y);
}
bool Field::railway(double westLon, double eastLon) {
    Ground& g = b.ground;
    auto seg = world_.rail(scene_.x, scene_.y, scene_.x + g.w * g.cell, scene_.y + g.h * g.cell);
    int32_t west, east, u, v;
    double lon, lat;
    map::unproject(scene_.x + g.w * g.cell / 2, scene_.y + g.h * g.cell / 2, lon, lat);
    place(lat, westLon, west, u), place(lat, eastLon, east, v);
    std::vector<std::pair<int32_t, int32_t>> line;
    for (size_t k = 0; k + 3 < seg.size(); k += 4) {
        double x0 = seg[k] - scene_.x, y0 = seg[k + 1] - scene_.y, x1 = seg[k + 2] - scene_.x, y1 = seg[k + 3] - scene_.y;
        if (std::min(x0, x1) < west || std::max(x0, x1) > east) continue;
        int n = int(std::hypot(x1 - x0, y1 - y0) / 6) + 1;
        int px = -1, py = -1;
        for (int q = 0; q <= n; ++q) {
            int x = int((x0 + (x1 - x0) * q / n) / g.cell), y = int((y0 + (y1 - y0) * q / n) / g.cell);
            if (!g.inside(x, y)) continue;
            g.edge[g.at(x, y)] = Bank;
            if (px >= 0 && px != x && py != y) g.edge[g.at(px, y)] = Bank;          // no gaps at the corners
            px = x, py = y;
        }
        line.push_back({int32_t(y0), int32_t(x0)}), line.push_back({int32_t(y1), int32_t(x1)});
    }
    if (line.size() < 2) return false;
    std::sort(line.begin(), line.end());
    b.rail.clear();
    for (auto& [y, x] : line) if (b.rail.empty() || y - b.rail.back() > 60) b.rail.push_back(x), b.rail.push_back(y);
    return true;
}
void Field::crossing(double lat, double lon) {
    Ground& g = b.ground;
    int32_t u, v;
    place(lat, lon, u, v);
    for (int j = -2; j <= 2; ++j) for (int i = -3; i <= 3; ++i) {
        const int x = u / g.cell + i, y = v / g.cell + j;
        if (g.inside(x, y) && (g.edge[g.at(x, y)] == Bank || g.cover[g.at(x, y)] == Water)) g.edge[g.at(x, y)] = Crossing;
    }
}

int Field::unit(const char* name, Side side, double rallyLat, double rallyLon, int delay) {
    Battalion n;
    n.name = name, n.side = side, n.delay = delay, n.faceX = side == Side::Germany ? 1000 : -1000;
    place(rallyLat, rallyLon, n.rallyX, n.rallyY);
    b.battalions.push_back(n);
    return int(b.battalions.size()) - 1;
}
int Field::stand(int n, const char* type, const char* name, double lat, double lon, int exp, int dug) {
    int32_t x, y;
    place(lat, lon, x, y);
    return b.add(type, name, n, x, y, exp, dug);
}
Task Field::task(int start, Mission m, double lat, double lon, double fromLat, double fromLon, int width, int end) const {
    Task k{start, m, 0, 0, 0, 0, width, end};
    place(lat, lon, k.x, k.y);
    if (fromLat != 0) place(fromLat, fromLon, k.fromX, k.fromY);
    return k;
}
void Field::strike(Side side, int tick, double lat, double lon, int aircraft) {
    Strike s{side, tick, 0, 0, aircraft};
    place(lat, lon, s.x, s.y);
    b.strikes.push_back(s);
}
int Field::headquarters(const char* name, Side side, Mission m, double lat, double lon, int start, int end, int delay, bool automatic) {
    Headquarters h;
    h.name = name, h.side = side, h.mission = m, h.start = start, h.end = end, h.delay = delay, h.automatic = automatic, h.look = b.tick;
    place(lat, lon, h.goalX, h.goalY);
    for (size_t k = 0; k < b.battalions.size(); ++k) if (b.battalions[k].side == side) h.battalions.push_back(int(k)), b.battalions[k].hq = int(b.headquarters.size());
    b.headquarters.push_back(h);
    return int(b.headquarters.size()) - 1;
}
void Field::guess(int hq, const char* type, double lat, double lon, int dug) {
    Guess g{typeByName(type), 0, 0, dug};
    place(lat, lon, g.x, g.y);
    b.headquarters[size_t(hq)].guesses.push_back(g);
}
void Field::line(int hq, double lat0, double lon0, double lat1, double lon1) {
    Line l{};
    place(lat0, lon0, l.x0, l.y0), place(lat1, lon1, l.x1, l.y1);
    b.headquarters[size_t(hq)].lines.push_back(l);
}
}  // namespace scenario
