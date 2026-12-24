// squares [--data DIR] [--chart asia] [--check]: writes DIR/europe.squares, what the campaign knows of the map's tiles (src/campaign/ground.cpp), and
// DIR/europe.sea, where ships can go (src/navy/water.cpp), so that
// neither the game nor a browser has to go through all of them at the start. A step of the map's build, after europe.map, .net and .vec.
// --chart asia: DIR/asia.squares instead, out of asia.map, .areas and .vec; there is no sea to go with it yet.
// --check: only looks whether the file there says the same as the map; 1 if not, or if there is none.
// --as DIR --blocks FILE: heights and water of DIR/europe.map have been put right in the blocks of 128 km that FILE lists ([[x, y], ...]), and in nothing else. Then this map is to
// count as that one for whoever fights on it: with the squares and the sea of DIR beside it (hard links) it writes europe.same, which World::open reads. It says how many squares
// would be others if they were made from the new tiles.
#include "campaign.hpp"
#include "map/world.hpp"
#include "navy/water.hpp"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <memory>
#include <sstream>
#include <vector>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <sys/stat.h>
#include <thread>

namespace {
// Every tile of the two terrain files: the same bytes, or in one of the blocks, or over one of them. How many differ; -1 if one does that must not.
int differing(const std::string& now, const std::string& before, const std::set<std::pair<int, int>>& blocks, uint64_t sums[2]) {
    struct File { std::unique_ptr<map::Source> f; map::Header h; std::vector<map::Entry> e; } a, b;
    int which = 0;
    for (auto [file, path] : {std::pair{&a, &now}, std::pair{&b, &before}}) {
        std::vector<uint8_t> room;
        file->f = map::openSource(*path);
        const uint8_t* p = file->f ? file->f->read(0, sizeof(map::Header), room) : nullptr;
        if (!p) return printf("cannot read %s\n", path->c_str()), -1;
        std::memcpy(&file->h, p, sizeof file->h), file->e.resize(file->h.count);
        if (!(p = file->f->read(file->h.index, file->h.count * sizeof(map::Entry), room))) return printf("%s is cut short\n", path->c_str()), -1;
        std::memcpy(file->e.data(), p, file->h.count * sizeof(map::Entry));
        uint64_t s = sums[which], v;                            // World::add(), going on from the file before
        for (size_t i = 0; i < file->e.size() * 4; ++i) std::memcpy(&v, p + i * 8, 8), s = (s ^ v) * 0x9e3779b97f4a7c15u, s ^= s >> 29;
        sums[which++] = s;
    }
    if (a.h.leaf != b.h.leaf) return puts("one is finer than the other"), -1;
    auto mine = [&](uint64_t key) {
        const int level = int(key >> 48), x = int(key & 0xffffff), y = int(key >> 24 & 0xffffff);
        if (level >= 6) return blocks.count({x >> (level - 6), y >> (level - 6)}) > 0;
        // Above the blocks the tiles are means of those below, and wear a rim of samples of the tiles beside them: such a neighbour may differ too.
        return std::any_of(blocks.begin(), blocks.end(), [&](auto& q) { return std::abs((q.first >> (6 - level)) - x) <= 1 && std::abs((q.second >> (6 - level)) - y) <= 1; });
    };
    std::atomic<int> many = 0, wrong = 0;
    auto other = [&](uint64_t key) { ++many; if (!mine(key) && wrong++ < 5) printf("tile %d %d %d differs and is in no block of the list\n", int(key >> 48), int(key & 0xffffff), int(key >> 24 & 0xffffff)); };
    size_t i = 0, k = 0;
    std::vector<std::pair<size_t, size_t>> both;
    while (i < a.e.size() || k < b.e.size()) {
        if (k == b.e.size() || (i < a.e.size() && a.e[i].key < b.e[k].key)) other(a.e[i++].key);
        else if (i == a.e.size() || b.e[k].key < a.e[i].key) other(b.e[k++].key);
        else both.push_back({i++, k++});
    }
    std::thread t[4];
    std::atomic<size_t> next = 0;
    for (auto& q : t) q = std::thread([&] {
        std::vector<uint8_t> one, two;
        for (size_t n; (n = next++) < both.size();) {
            const map::Entry &p = a.e[both[n].first], &r = b.e[both[n].second];
            const size_t bytes = size_t(p.heightSize) + p.coverSize;
            const uint8_t *u = nullptr, *v = nullptr;
            if (p.heightSize == r.heightSize && p.coverSize == r.coverSize && p.lo == r.lo && p.hi == r.hi && p.coverN == r.coverN && (u = a.f->read(p.offset, bytes, one)) && (v = b.f->read(r.offset, bytes, two)) && !std::memcmp(u, v, bytes)) continue;
            other(p.key);
        }
    });
    for (auto& q : t) q.join();
    printf("%s: %zu tiles, %d of them others, all in the %zu blocks, over them or, above them, beside: %s\n", now.substr(now.rfind('/') + 1).c_str(), a.e.size(), many.load(), blocks.size(), wrong ? "NO" : "yes");
    return wrong ? -1 : many.load();
}
bool alike(const std::string& a, const std::string& b) {
    struct stat p, q;
    if (stat(a.c_str(), &p) || stat(b.c_str(), &q)) return false;
    if (p.st_ino == q.st_ino && p.st_dev == q.st_dev) return true;
    std::ifstream f(a, std::ios::binary), g(b, std::ios::binary);
    return p.st_size == q.st_size && std::equal(std::istreambuf_iterator<char>(f), {}, std::istreambuf_iterator<char>(g));
}
int count(const std::string& data, const std::string& as, const std::string& list) {
    std::set<std::pair<int, int>> blocks;
    std::ifstream f(list);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    for (char& c : s) if (c == '[' || c == ']' || c == ',') c = ' ';
    std::istringstream in(s);
    for (int x, y; in >> x >> y;) blocks.insert({x, y});
    uint64_t sums[2] = {};
    if (blocks.empty()) return printf("no blocks in %s\n", list.c_str()), 1;
    const int n = differing(data + "/europe.map", as + "/europe.map", blocks, sums);
    if (n < 0 || differing(data + "/south.map", as + "/south.map", blocks, sums) < 0) return 1;
    for (const char* name : {"europe.squares", "europe.sea", "europe.net", "europe.vec", "europe.land", "europe.areas", "europe.depth", "europe.sky", "forts.tsv", "names-1936.tsv", "rail-odbl.lin", "rail-bysa.lin", "rail-gaps.lin", "rail-africa.lin", "rail-missing.lin", "world.globe"})
        if (!alike(data + "/" + name, as + "/" + name)) return printf("%s is not the same in both\n", name), 1;
    std::remove((data + "/europe.same").c_str());
    std::string error;
    auto old = std::make_unique<map::World>(), now = std::make_unique<map::World>();
    if (!old->open(as + "/europe.map", as + "/europe.vec", error) || !now->open(data + "/europe.map", data + "/europe.vec", error)) return puts(error.c_str()), 1;
    const auto g = campaign::readGround(*old, error), h = campaign::readGround(*now, error, true);
    if (!g || !h || g->size() != h->size()) return printf("no squares: %s\n", error.c_str()), 1;
    int land = 0, wood = 0, river = 0, any = 0, dry = 0;
    for (size_t c = 0; c < g->size(); ++c) {
        const bool l = g->land[c] != h->land[c], w = std::abs(g->wood[c] - h->wood[c]) > 5, r = g->river[c] != h->river[c] || g->great[c] != h->great[c];
        land += l, wood += w, river += r, any += l || w || r, dry += (g->home[c] != 0) != (h->home[c] != 0);
        if (l && land <= 200) printf("  %.2f E %.2f N: kind %d, by the new land %d\n", [&] { double lon, lat; map::unproject(g->mapX(int(c)), g->mapY(int(c)), lon, lat); return lon; }(), [&] { double lon, lat; map::unproject(g->mapX(int(c)), g->mapY(int(c)), lon, lat); return lat; }(), g->land[c], h->land[c]);
    }
    printf("made from the new tiles, %d squares of 8 km would be others: %d in their kind of ground, %d with 5 per cent more or less of wood, %d in the rivers on their sides; %d would be sea or land\n", any, land, wood, river, dry);
    FILE* o = fopen((data + "/europe.same").c_str(), "w");
    if (!o) return perror("europe.same"), 1;
    fprintf(o, "WW2SAME1 %016llx %016llx\nThis europe.map counts as %s's for whoever fights on it: %d tiles have been put right, in %zu blocks of 128 km. Written by squares --as.\n", (unsigned long long)sums[0], (unsigned long long)sums[1], as.substr(as.rfind('/') + 1).c_str(), n, blocks.size());
    return fclose(o) ? 1 : 0;
}
}  // namespace

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", error, as, blocks;
    bool look = false;
    int chart = 0;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--check") look = true;
        else if (a == "--data" && i + 1 < argc) data = argv[++i];
        else if (a == "--chart" && i + 1 < argc) { const std::string name = argv[++i]; for (int k = 1; k < map::kCharts; ++k) if (name == map::charts[k].name) chart = k; if (!chart) return fprintf(stderr, "no further chart %s\n", name.c_str()), 2; }
        else if (a == "--as" && i + 1 < argc) as = argv[++i];
        else if (a == "--blocks" && i + 1 < argc) blocks = argv[++i];
        else return fprintf(stderr, "squares [--data DIR] [--chart asia] [--check | --as DIR --blocks FILE]\n"), 2;
    }
    if (!as.empty()) return count(data, as, blocks);
    map::World world;
    const std::string of = data + "/" + map::charts[chart].name;
    if (chart) map::openCharts(chart + 1), world.chart = chart;
    if (!world.open(of + ".map", of + ".vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    using Clock = std::chrono::steady_clock;
    if (world.lent) {                                           // they are the other map's and never written here: they may be the same files
        const auto t = Clock::now();
        const auto g = campaign::readGround(world, error);
        const double ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count();
        navy::Water sea;
        const bool good = g && sea.read(world) && ms < 3000;
        printf("%zu squares by europe.same, those of another map: %.0f ms %s\n", g ? g->size() : 0, ms, good ? "from the file" : "WITHOUT A FILE THAT FITS");
        return !good;
    }
    auto timed = [&](bool afresh, double& ms) { const auto t = Clock::now(); auto g = campaign::readGround(world, error, afresh); ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count(); return g; };
    double slow = 0, quick = 0;
    const auto g = timed(true, slow);
    if (!g) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!look && !campaign::writeSquares(world, *g)) return fprintf(stderr, "cannot write %s.squares\n", of.c_str()), 1;
    const auto h = timed(false, quick);
    const bool same = g->land == h->land && g->wood == h->wood && g->river == h->river && g->great == h->great && g->home == h->home && g->rail == h->rail && g->landCells == h->landCells;
    const bool used = quick * 4 < slow;
    printf("%zu squares, %zu of land: %.0f ms from the tiles, %.0f ms %s; %s\n", g->size(), g->landCells.size(), slow, quick, used ? "from the file" : "WITHOUT A FILE OF THIS MAP", same ? "the same" : "DIFFERENT");
    if (chart) return !(same && used);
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
