// Prints which cells of a box are water, as the game's own map has them, for tools/assets/build/harbour_table.py. Not part of the game's build:
//   tools/dev/run bash -c 'g++ -std=c++23 -O2 -Isrc -Isrc/map -ffp-contract=off tools/assets/build/water.cpp src/map/{world,things,bridges,parts,weather,source}.cpp src/maths/*.cpp /usr/lib/x86_64-linux-gnu/libzstd.a -o out/water'
//   out/water DATA STEP NAME WEST SOUTH EAST NORTH ...    ->   NAME columns rows x0 y0 step, then rows of 0 and 1 from the south; map metres
#include "world.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace map;
int main(int n, char** v) {
    static World w;
    std::string err, d = v[1];
    if (!w.open(d + "/europe.map", d + "/europe.vec", err)) return puts(err.c_str()), 1;
    const double step = atof(v[2]);
    for (int k = 3; k + 4 < n; k += 5) {
        double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
        for (int c = 0; c < 4; ++c) {
            double x, y;
            project(atof(v[k + (c & 1 ? 3 : 1)]), atof(v[k + (c & 2 ? 4 : 2)]), x, y);
            x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
        }
        const int W = int((x1 - x0) / step), H = int((y1 - y0) / step);
        printf("%s %d %d %.3f %.3f %g\n", v[k], W, H, x0, y0, step);
        for (int j = 0; j < H; ++j, putchar('\n')) for (int i = 0; i < W; ++i) putchar(w.cover(x0 + (i + 0.5) * step, y0 + (j + 0.5) * step) == Cover::Water ? '1' : '0');
    }
}
