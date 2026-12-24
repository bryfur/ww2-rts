// globe DATA OUT: what Europe's chart is covered with, in squares of 2 km, for tools/map/globe.py: the earth seen from afar has to have the
// chart's own colours where the two meet. OUT: "WW2COVER", then 4096 x 4096 squares from the south-west, eight bytes each: water, wood, crop,
// town, grass, bare, snow, marsh (255: all of it); then as many pairs of Look::bits and Look::conifer.
#include "world.hpp"
#include <cstdio>
#include <memory>

int main(int argc, char** argv) {
    if (argc != 3) return fprintf(stderr, "globe DATA OUT\n"), 2;
    map::World world;
    std::string error, data = argv[1];
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    constexpr int kLevel = 4, kTiles = 1 << kLevel, kSide = kTiles * map::kCells;
    // As in shaders/terrain.frag, SHARE_A and SHARE_B.
    static constexpr int kShares[map::kCovers][8] = {{100}, {0, 100}, {0, 35, 0, 0, 65}, {0, 0, 0, 0, 100}, {0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0, 0, 100}, {0, 0, 0, 0, 0, 0, 100}, {0, 0, 0, 0, 0, 0, 0, 100}, {0, 0, 0, 0, 0, 50, 0, 50}, {0, 0, 0, 100}, {0, 0, 0, 0, 100}};
    std::vector<uint8_t> out(size_t(kSide) * kSide * 8);
    auto t = std::make_unique<map::Tile>();
    for (int ty = 0; ty < kTiles; ++ty) for (int tx = 0; tx < kTiles; ++tx) {
        world.bare(kLevel, uint32_t(tx), uint32_t(ty), *t);
        for (int y = 0; y < map::kCells; ++y) for (int x = 0; x < map::kCells; ++x) {
            const uint8_t* c = &t->cover[(size_t(y + 1) * map::kCoverN + size_t(x + 1)) * 2];
            uint8_t* o = &out[(size_t(ty * map::kCells + y) * kSide + size_t(tx * map::kCells + x)) * 8];
            for (int k = 0; k < 8; ++k) o[k] = uint8_t((kShares[c[0] & 15][k] * (510 - c[1]) + kShares[c[0] >> 4][k] * c[1]) / 200);
        }
    }
    FILE* f = fopen(argv[2], "wb");
    if (!f) return fprintf(stderr, "cannot write %s\n", argv[2]), 1;
    fwrite("WW2COVER", 1, 8, f), fwrite(out.data(), 1, out.size(), f);
    std::vector<uint8_t> land(size_t(world.landSide) * world.landSide * 2);
    for (size_t i = 0, n = world.land.size() / 2; i < n; ++i) land[2 * i] = world.land[i], land[2 * i + 1] = world.land[i + n];
    fwrite(land.data(), 1, land.size(), f), fclose(f);
    printf("%d squares a side, look %u a side\n", kSide, world.landSide);
    return 0;
}
