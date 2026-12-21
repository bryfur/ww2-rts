// Checks the map file against itself: neighbours agree along their edges, generated tiles sit on stored ones,
// known places are at the right height, and the projection inverts. Prints the cost of loading a tile.
#include "world.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
using namespace map;

int failures = 0;
void check(bool ok, const char* what, double got) {
    printf("%s  %-52s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    failures += !ok;
}
int main(int argc, char** argv) {
    if (argc < 3) return puts("maptest TERRAIN VECTORS"), 2;
    World w;
    std::string err;
    if (!w.open(argv[1], argv[2], err)) return puts(err.c_str()), 1;
    double worst = 0;
    for (double lo = -24; lo < 60; lo += 7)
        for (double la = 34; la < 72; la += 3) {
            double x, y, a, b;
            project(lo, la, x, y), unproject(x, y, a, b);
            worst = std::max(worst, std::hypot(a - lo, b - la));
        }
    check(worst < 1e-9, "projection round trip, worst error in degrees", worst);

    auto a = std::make_unique<Tile>(), b = std::make_unique<Tile>();
    const double spots[][2] = {{18.96, 50.98}, {10.5, 46.8}, {21, 52.2}, {30.3, 59.9}, {-3.2, 56.7}, {42.4, 43.35}, {5.5, 52.5}, {44.5, 48.7}};
    for (int level = 3; level <= kFinest; ++level) {
        double edge = 0, child = 0;
        for (auto& s : spots) {
            double x, y;
            project(s[0], s[1], x, y);
            uint32_t tx = uint32_t((x - kX0) / tileSize(level)), ty = uint32_t((y - kY0) / tileSize(level));
            w.load(level, tx, ty, *a), w.load(level, tx + 1, ty, *b);
            for (int j = 1; j < kHeightN - 1; ++j)              // our east corner column is the neighbour's west one
                edge = std::max(edge, std::fabs(double(a->height[j * kHeightN + kCells + 1]) - b->height[j * kHeightN + 1]) * kHeightScale);
            if (level < kFinest) {
                w.load(level + 1, tx * 2, ty * 2, *b);
                double sum = 0;
                for (int j = 0; j < 128; j += 4) for (int i = 0; i < 128; i += 4)
                    sum += std::fabs(double(a->height[(j + 1) * kHeightN + i + 1]) - b->height[(2 * j + 1) * kHeightN + 2 * i + 1]) * kHeightScale;
                child = std::max(child, sum / 1024);
            }
        }
        char n[80];
        snprintf(n, sizeof n, "level %2d: worst step between neighbours, m", level);
        check(edge < std::max(0.11, level < w.leaf() ? tileSize(level) / kCells * 0.002 : 0.0), n, edge);
        snprintf(n, sizeof n, "level %2d: mean difference from the next level, m", level);
        check(child < (level < w.leaf() ? 60 : 14), n, child);
    }
    struct { const char* n; double lon, lat, lo, hi; } peaks[] = {
        {"Warsaw", 21.0122, 52.2297, 80, 125}, {"Mont Blanc", 6.8652, 45.8326, 4300, 4850}, {"Elbrus", 42.4392, 43.3499, 5000, 5700},
        {"Mokra", 18.905, 50.975, 220, 290}, {"Caspian Sea", 51, 42, -31, -26}, {"North Sea", 3, 56, -0.1, 0.1}, {"Flevoland (still water)", 5.5, 52.45, -0.6, 0.1}};
    for (auto& p : peaks) {
        double x, y;
        project(p.lon, p.lat, x, y);
        int l = w.leaf();
        double u = (x - kX0) / tileSize(l), v = (y - kY0) / tileSize(l);
        w.load(l, uint32_t(u), uint32_t(v), *a);
        float h = a->height[(int((v - floor(v)) * kCells) + 1) * kHeightN + int((u - floor(u)) * kCells) + 1] * kHeightScale + kHeightBase;
        check(h >= p.lo && h <= p.hi, p.n, h);
    }
    for (int level : {4, 7, w.leaf(), 11, 13, 14}) {
        double x, y;
        project(19.5, 50.8, x, y);
        auto t0 = std::chrono::steady_clock::now();
        int n = 24;
        for (int i = 0; i < n; ++i)
            w.load(level, uint32_t((x - kX0) / tileSize(level)) + i % 6, uint32_t((y - kY0) / tileSize(level)) + i / 6, *a);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / n;
        printf("      level %2d loads in %.2f ms, %zu things in the last\n", level, ms, a->things.size());
    }
    printf("%zu countries, %zu places, %d failures\n", w.countries.size(), w.places.size(), failures);
    return failures != 0;
}
