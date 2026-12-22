// Fights for the Westerplatte over and over and compares with history.   westerplatte [--runs N] [--seed S] [--threads N] [--log] [--where] [--no-ship] [--without RULE]
#include "westerplatte.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <thread>
using namespace scenario;

int main(int argc, char** argv) {
    int runs = 40;
    uint64_t seed = 1;
    unsigned threads = 4;
    bool log = false, where = false, ship = true;
    uint32_t without = 0;
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--runs") && i + 1 < argc) runs = std::max(1, std::atoi(argv[++i]));
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--threads") && i + 1 < argc) threads = unsigned(std::max(1, std::atoi(argv[++i])));
        else if (!std::strcmp(argv[i], "--log")) log = true;
        else if (!std::strcmp(argv[i], "--where")) where = true;
        else if (!std::strcmp(argv[i], "--no-ship")) ship = false;
        else if (!std::strcmp(argv[i], "--without") && i + 1 < argc) without |= sim::Battle::rule(argv[++i]);
        else return std::fprintf(stderr, "westerplatte [--runs N] [--seed S] [--threads N] [--log] [--where] [--no-ship] [--without RULE]\n"), 2;
    }
    const char *d = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string data = d ? d : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return std::fprintf(stderr, "%s\n", error.c_str()), 1;
    sim::Battle first;
    Scene s;
    if (!westerplatte(world, first, s, {})) return 1;
    if (ship) battleship(world, first, s);
    first.without = without;
    const int begin = first.tick / 1440 * 1440, end = begin + 6 * 1440 + 10 * 60 + 15;       // the 7th, 10:15
    auto day = [&](int tick) { return (tick - begin) / 1440 + 1; };
    if (where) {
        int men[2] = {};
        for (auto& c : first.companies) men[c.side == sim::Side::Poland] += c.men;
        std::printf("%zu posts and companies; %d Germans, %d Poles\n", first.companies.size(), men[0], men[1]);
        for (auto& c : first.companies) {
            static const char* const covers[] = {"open", "wood", "buildings", "WATER"};
            std::printf("  %-36s %3d men, %s, %.1f m above the sea\n", c.name.c_str(), c.men, covers[first.ground.coverAt(c.x / 10, c.y / 10)], first.ground.height[first.ground.at(c.x / 320, c.y / 320)] / 10.0);
        }
        // The peninsula, a letter to every 32 m: . open, t wood, # buildings, ~ water; P and D the posts and companies.
        int32_t x0 = 1 << 30, y0 = 1 << 30, x1 = 0, y1 = 0;
        for (auto& c : first.companies) if (c.side == sim::Side::Poland) x0 = std::min(x0, c.x / 320), x1 = std::max(x1, c.x / 320), y0 = std::min(y0, c.y / 320), y1 = std::max(y1, c.y / 320);
        for (int y = y1 + 8; y >= y0 - 22; --y) {
            std::string l;
            for (int x = x0 - 6; x <= x1 + 26; ++x) {
                char k = ".t#~"[first.ground.cover[first.ground.at(x, y)]];
                for (auto& c : first.companies) if (c.x / 320 == x && c.y / 320 == y) k = c.side == sim::Side::Poland ? 'P' : 'D';
                l += k;
            }
            std::puts(l.c_str());
        }
        return 0;
    }
    if (log) {
        sim::Battle b = first;
        b.seed = seed;
        size_t told = 0;
        while (b.tick < end) {
            b.step();
            for (; told < b.events.size(); ++told) std::printf("%d Sept %02d:%02d  %s\n", day(b.events[told].tick), b.events[told].tick / 60 % 24, b.events[told].tick % 60, b.events[told].text.c_str());
            if (b.tick % 1440 == 0 || b.tick == end) { const Depot r = depot(b); std::printf("== end of day %d: Germans lost %d; Poles %d, %d prisoners; %d posts and %d men still fight\n", day(b.tick - 1), r.germans, r.poles, r.prisoners, r.posts, r.men); }
        }
        for (auto& c : b.companies) std::printf("  %-36s %3d of %3d men, cohesion %d, state %d\n", c.name.c_str(), c.men, c.start, c.cohesion, int(c.state));
        return 0;
    }
    struct Run { Depot firstDay, last; int fell = -1; };        // fell: the minute from which nobody fought any more
    std::vector<Run> all(size_t(runs), Run{});
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < threads; ++t) pool.emplace_back([&] {
        for (int k; (k = next++) < runs;) {
            sim::Battle b = first;
            b.seed = seed + uint64_t(k);
            Run& r = all[size_t(k)];
            while (b.tick < end && r.fell < 0) {
                b.step();
                if (b.tick == begin + 1440) r.firstDay = depot(b);
                if (b.tick % 10 == 0 && !depot(b).posts) r.fell = b.tick;
            }
            r.last = depot(b);
            if (r.fell >= 0 && r.fell < begin + 1440) r.firstDay = r.last;
        }
    });
    for (auto& t : pool) t.join();
    auto show = [&](const char* what, auto of, const char* history) {
        std::vector<int> v;
        for (auto& r : all) v.push_back(of(r));
        std::sort(v.begin(), v.end());
        std::printf("  %-44s %4d   (%d to %d in eight of ten)   history: %s\n", what, v[v.size() / 2], v[v.size() / 10], v[v.size() * 9 / 10], history);
    };
    int held = 0;
    for (auto& r : all) held += r.fell < 0;
    std::printf("Westerplatte, %d times: still fighting on the 7th at 10:15 in %d. The middle of all:\n", runs, held);
    show("Germans dead and wounded on the 1st", [](const Run& r) { return r.firstDay.germans; }, "81 to 160 (16 to 20 dead, 65 to 140 wounded)");
    show("Poles dead and wounded on the 1st", [](const Run& r) { return r.firstDay.poles; }, "14");
    show("Germans dead and wounded in all", [](const Run& r) { return r.last.germans; }, "136 to 200; we take 170");
    show("Poles dead and wounded in all", [](const Run& r) { return r.last.poles; }, "54 to 70");
    show("men still fighting at the end", [](const Run& r) { return r.last.men; }, "155 to 185 gave themselves up on the 7th");
    show("hours until nobody fought", [&](const Run& r) { return ((r.fell < 0 ? end : r.fell) - first.tick) / 60; }, "149");
    return 0;
}
