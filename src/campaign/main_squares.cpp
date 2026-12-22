// squares [--data DIR] [--check]: writes DIR/europe.squares, what the campaign knows of the map's tiles (src/campaign/ground.cpp), and
// DIR/europe.sea, where ships can go (src/navy/water.cpp), so that
// neither the game nor a browser has to go through all of them at the start. A step of the map's build, after europe.map, .net and .vec.
// --check: only looks whether the file there says the same as the map; 1 if not, or if there is none.
#include "campaign.hpp"
#include "map/world.hpp"
#include "navy/water.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", error;
    bool look = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--check") look = true;
        else if (a == "--data" && i + 1 < argc) data = argv[++i];
        else return fprintf(stderr, "squares [--data DIR] [--check]\n"), 2;
    }
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    using Clock = std::chrono::steady_clock;
    auto timed = [&](bool afresh, double& ms) { const auto t = Clock::now(); auto g = campaign::readGround(world, error, afresh); ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count(); return g; };
    double slow = 0, quick = 0;
    const auto g = timed(true, slow);
    if (!g) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!look && !campaign::writeSquares(world, *g)) return fprintf(stderr, "cannot write %s/europe.squares\n", data.c_str()), 1;
    const auto h = timed(false, quick);
    const bool same = g->land == h->land && g->wood == h->wood && g->river == h->river && g->great == h->great && g->home == h->home && g->rail == h->rail && g->landCells == h->landCells;
    const bool used = quick * 4 < slow;
    printf("%zu squares, %zu of land: %.0f ms from the tiles, %.0f ms %s; %s\n", g->size(), g->landCells.size(), slow, quick, used ? "from the file" : "WITHOUT A FILE OF THIS MAP", same ? "the same" : "DIFFERENT");
    // The sea: made again from the tiles, and byte by byte the same file or not.
    navy::Water sea;
    const std::string path = data + "/europe.sea", now = std::string(std::getenv("TMPDIR") ? std::getenv("TMPDIR") : "/tmp") + "/europe.sea." + std::to_string(Clock::now().time_since_epoch().count());
    auto bytes = [](const std::string& p) { std::ifstream f(p, std::ios::binary); return std::string((std::istreambuf_iterator<char>(f)), {}); };
    if (!sea.read(world) || !sea.store(world, look ? now : path)) return fprintf(stderr, "cannot write into %s\n", data.c_str()), 1;
    const bool fits = !look || (!bytes(path).empty() && bytes(path) == bytes(now));
    if (look) std::remove(now.c_str());
    printf("the sea: %s\n", fits ? look ? "the same" : "written" : "NO FILE OF THIS MAP, OR ANOTHER ONE");
    return !(same && used && fits);
}
