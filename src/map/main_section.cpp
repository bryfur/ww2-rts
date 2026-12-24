// A cut through the land, for whoever mends it: out/section --data DIR LON LAT LON LAT [STEP]: the ground as it is stored and as it is drawn, what covers it, and the bridges near by.
#include "world.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
using namespace map;
int main(int argc, char** argv) {
    if (argc < 7 || std::string(argv[1]) != "--data") return fprintf(stderr, "section --data DIR LON LAT LON LAT [STEP]\n"), 2;
    World w;
    std::string error;
    if (!w.open(std::string(argv[2]) + "/europe.map", std::string(argv[2]) + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    double x0, y0, x1, y1;
    project(std::atof(argv[3]), std::atof(argv[4]), x0, y0), project(std::atof(argv[5]), std::atof(argv[6]), x1, y1);
    const double step = argc > 7 ? std::atof(argv[7]) : 8, len = std::hypot(x1 - x0, y1 - y0), size = tileSize(kFinest);
    auto t = std::make_unique<Tile>();
    uint64_t have = ~0ull;
    static const char* names[16] = {"water", "tree", "shrub", "grass", "crop", "built", "bare", "snow", "wetland", "moss", "CITY", "turf"};
    for (double s = 0; s <= len; s += step) {
        const double x = x0 + (x1 - x0) * s / len, y = y0 + (y1 - y0) * s / len, u = (x - w.left) / size, v = (y - kY0) / size;
        const uint64_t k = key(kFinest, uint32_t(u), uint32_t(v));
        if (k != have) w.drawn(kFinest, uint32_t(u), uint32_t(v), *t), have = k;
        const int i = int((u - std::floor(u)) * kCells) + 1, j = int((v - std::floor(v)) * kCells) + 1;
        const size_t c = size_t(j) * kCoverN + size_t(i);
        printf("%6.0f m  stored %6.2f %-7s drawn %6.2f %-7s river %4.0f road %4.0f\n", s, double(w.height(x, y)), names[int(w.cover(x, y)) & 15] ? names[int(w.cover(x, y)) & 15] : "?", t->height[size_t(j) * kHeightN + size_t(i)] * kHeightScale + kHeightBase,
               names[t->cover[2 * c] & 15] ? names[t->cover[2 * c] & 15] : "?", (t->lines[4 * c + River] * 12.0 / 255 - 4) * size / kCells, (t->lines[4 * c + Road] * 12.0 / 255 - 4) * size / kCells);
    }
    for (auto& b : w.bridges(std::min(x0, x1) - 150, std::min(y0, y1) - 150, std::max(x0, x1) + 150, std::max(y0, y1) + 150, 20)) printf("bridge at %.0f %.0f: %.0f m long, deck %.2f, water %.2f\n", b.x, b.y, double(b.length), double(b.deck), double(b.below));
    for (auto& r : w.rivers(std::min(x0, x1), std::min(y0, y1), std::max(x0, x1), std::max(y0, y1), 10)) printf("river %u: %.0f m wide\n", r.id, double(r.width));
}
