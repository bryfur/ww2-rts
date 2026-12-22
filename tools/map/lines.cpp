// Prints the roads and railways of a map near a place, for the scripts that draw or mend them: kind class flags width town x y x y ...
//   lines FOLDER lon lat reach_in_metres [streets.tsv: read this one in place of the folder's; "-" for none]
#include "../../src/map/world.hpp"
#include <cstdio>
#include <cstdlib>

int main(int n, char** v) {
    if (n < 5) return std::fprintf(stderr, "lines FOLDER lon lat metres [streets]\n"), 2;
    map::World w;
    std::string e, d = v[1];
    if (n > 5) w.streetsFrom = v[5];
    if (!w.open(d + "/europe.map", d + "/europe.vec", e)) return std::fprintf(stderr, "%s\n", e.c_str()), 1;
    double x, y;
    const double r = std::atof(v[4]);
    map::project(std::atof(v[2]), std::atof(v[3]), x, y);
    auto print = [](const char* k, const map::Line& l) {
        std::printf("%s %d %d %.1f %d", k, l.cls, l.flags, double(l.width), l.town);
        for (double q : l.xy) std::printf(" %.1f", q);
        std::puts("");
    };
    for (auto& l : w.roads(x - r, y - r, x + r, y + r)) print("road", l);
    for (auto& l : w.railBeds(x - r, y - r, x + r, y + r)) print("rail", l);
}
