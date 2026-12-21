#include "campaign.hpp"
#include "map/world.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
int main() {
    map::World w; std::string e, d = getenv("WW2_DATA") ? getenv("WW2_DATA") : std::string(getenv("HOME")) + "/ww2-data";
    if (!w.open(d + "/europe.map", d + "/europe.vec", e)) return puts(e.c_str()), 1;
    auto t0 = std::chrono::steady_clock::now();
    auto g = campaign::readGround(w, e);
    fprintf(stderr, "%d x %d, %zu land, %zu cities, %.2f s\n", g->w, g->h, g->landCells.size(), g->cities.size(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    FILE* f = fopen("shots/ground.ppm", "wb");
    int S = 4; double x, y; map::project(20, 52, x, y); int c = g->cellAt(x, y), X0 = g->x(c) - 130, Y0 = g->y(c) - 100, W = 260, H = 200;
    fprintf(f, "P6\n%d %d\n255\n", W * S, H * S);
    for (int py = H * S - 1; py >= 0; --py) for (int px = 0; px < W * S; ++px) {
        int cx = X0 + px / S, cy = Y0 + py / S, i = cy * g->w + cx;
        static const unsigned char col[6][3] = {{120, 160, 200}, {225, 215, 170}, {90, 140, 80}, {130, 170, 150}, {200, 170, 120}, {150, 120, 100}};
        unsigned char o[3]; for (int k = 0; k < 3; ++k) o[k] = col[g->land[i]][k];
        int u = px % S, v = py % S;
        auto edge = [&](uint8_t m) { return ((m & 1) && u == S - 1) || ((m & 4) && v == S - 1); };
        if (g->rail[i] && u > 0 && u < 3 && v > 0 && v < 3) o[0] = o[1] = o[2] = 40;
        if (edge(g->river[i])) o[0] = 60, o[1] = 90, o[2] = 230;
        if (edge(g->great[i])) o[0] = 0, o[1] = 0, o[2] = 160;
        if (g->home[i] != g->home[i + 1] && u == S - 1) o[0] = 220, o[1] = o[2] = 0;
        if (g->home[i] != g->home[i + g->w] && v == S - 1) o[0] = 220, o[1] = o[2] = 0;
        fwrite(o, 1, 3, f);
    }
    fclose(f);
}
