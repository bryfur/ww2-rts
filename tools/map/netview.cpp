// Draw a piece of europe.net as a map, to check it by eye:  netview DATADIR LON LAT WIDTH_KM OUT.ppm [PIXELS]
#include "../../src/map/world.hpp"
#include <cmath>
#include <cstdio>
#include <functional>
using namespace map;
int main(int argc, char** argv) {
    if (argc < 6) return puts("netview DATADIR LON LAT WIDTH_KM OUT.ppm [PIXELS]"), 2;
    World w;
    std::string err, d = argv[1];
    if (!w.open(d + "/europe.map", d + "/europe.vec", err)) return puts(err.c_str()), 1;
    const int N = argc > 6 ? atoi(argv[6]) : 1400;
    double cx, cy, wide = atof(argv[4]) * 1000, px = wide / N;
    project(atof(argv[2]), atof(argv[3]), cx, cy);
    const double x0 = cx - wide / 2, y0 = cy - wide / 2, x1 = cx + wide / 2, y1 = cy + wide / 2;
    std::vector<uint8_t> im(size_t(N) * size_t(N) * 3);
    static const uint8_t pal[][3] = {{150, 185, 215}, {195, 215, 175}, {215, 222, 190}, {232, 236, 210}, {246, 243, 226}, {226, 205, 196}, {225, 222, 215}, {255, 255, 255}, {205, 220, 215}, {220, 225, 210}};
    for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) std::memcpy(&im[size_t((N - 1 - j) * N + i) * 3], pal[w.cover(x0 + (i + 0.5) * px, y0 + (j + 0.5) * px)], 3);
    auto dot = [&](double x, double y, double r, int R, int G, int B) {
        int a = int((x - x0) / px), b = N - 1 - int((y - y0) / px), k = int(std::ceil(r));
        for (int v = -k; v <= k; ++v) for (int u = -k; u <= k; ++u) if (u * u + v * v <= r * r + 0.3 && a + u >= 0 && b + v >= 0 && a + u < N && b + v < N) {
            uint8_t* p = &im[size_t((b + v) * N + a + u) * 3];
            p[0] = uint8_t(R), p[1] = uint8_t(G), p[2] = uint8_t(B);
        }
    };
    auto draw = [&](const Line& l, double r, int R, int G, int B) {
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            double dx = l.xy[2 * i + 2] - l.xy[2 * i], dy = l.xy[2 * i + 3] - l.xy[2 * i + 1];
            int n = int(std::hypot(dx, dy) / px * 1.5) + 1;
            for (int k = 0; k <= n; ++k) dot(l.xy[2 * i] + dx * k / n, l.xy[2 * i + 1] + dy * k / n, r, R, G, B);
        }
    };
    for (auto& l : w.rivers(x0, y0, x1, y1)) draw(l, std::max(0.0, l.width / px / 2), 90, 140, 200);
    auto roads = w.roads(x0, y0, x1, y1);
    static const int col[][3] = {{120, 0, 160}, {200, 30, 20}, {225, 130, 20}, {90, 80, 60}, {150, 140, 130}, {185, 170, 140}};
    static const double wd[] = {2, 1.6, 1, 0.5, 0, 0};
    for (int c = 5; c >= 0; --c) for (auto& l : roads) if (l.cls == c) draw(l, wd[c], col[c][0], col[c][1], col[c][2]);
    auto rail = w.rail(x0, y0, x1, y1);
    for (size_t i = 0; i + 3 < rail.size(); i += 4) { Line l; l.xy = {rail[i], rail[i + 1], rail[i + 2], rail[i + 3]}; draw(l, 0.6, 0, 0, 0); }
    static const int ck[][3] = {{0, 60, 255}, {0, 0, 0}, {0, 200, 255}, {255, 0, 255}, {255, 160, 0}, {0, 160, 0}};
    if (wide <= 30000) for (auto& o : w.crossings(x0, y0, x1, y1)) dot(o.x, o.y, 2, ck[int(o.kind)][0], ck[int(o.kind)][1], ck[int(o.kind)][2]);
    if (wide <= 30000) for (auto& s : w.sites(x0, y0, x1, y1)) if (s.kind < SiteKind::Village) dot(s.x, s.y, 2.4, 20, 20, 20);
    FILE* f = fopen(argv[5], "wb");
    fprintf(f, "P6 %d %d 255\n", N, N), fwrite(im.data(), 1, im.size(), f);
    return fclose(f);
}
