// The same war everywhere: prints the state's hash hour by hour, for Mokra with its staffs, for battles cut from the war, and for the
// theatre. Run natively and in WebAssembly, the lines that begin with a letter must be the same (tools/webgpu/same-war).
//   hashes [--data DIR] [--days N] [--seed S] [--clashes N]
#include "campaign/battlefield.hpp"
#include "campaign/campaign.hpp"
#include "campaign/deploy.hpp"
#include "scenario/mokra.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    int days = 5, wanted = 3;
    uint64_t seed = 1;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string a = argv[i];
        if (a == "--data") data = argv[i + 1];
        else if (a == "--days") days = std::atoi(argv[i + 1]);
        else if (a == "--seed") seed = std::strtoull(argv[i + 1], nullptr, 10);
        else if (a == "--clashes") wanted = std::atoi(argv[i + 1]);
    }
    setvbuf(stdout, nullptr, _IOLBF, 0);
    using Clock = std::chrono::steady_clock;
    auto t0 = Clock::now();
    auto took = [&](const char* what) { const auto t = Clock::now(); printf("  (%s: %.2f s)\n", what, std::chrono::duration<double>(t - t0).count()), t0 = Clock::now(); };
    auto say = [](const char* what, int at, uint64_t h) { printf("%s %d %016llx\n", what, at, static_cast<unsigned long long>(h)); };

    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    took("map opened");
    sim::Battle b;
    scenario::Scene scene;
    scenario::Options o;
    o.germanStaff = o.polishStaff = true;
    if (!scenario::mokra(world, b, scene, o)) return fprintf(stderr, "no railway at Mokra\n"), 1;
    b.seed = seed;
    say("mokra", b.tick, b.hash());
    while (b.tick < scenario::kEnd) {
        b.step();
        if (b.tick % 30 == 0) say("mokra", b.tick, b.hash());
    }
    took("Mokra fought");

    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    deploy::Chart chart(world);
    if (!ground || !readStart(files, world, ground, c, error, notes) || !battlefield::readLayout(files.oob, c, layout, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    c.seed = seed;
    say("war", 0, c.hash());
    took("war read");
    uint8_t germany = 0;
    for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == "Germany") germany = uint8_t(i);
    while (c.hour < 6) c.step(), say("war", c.hour, c.hash());
    auto all = battlefield::clashes(c, germany);
    for (int k = 0; k < std::min(wanted, int(all.size())); ++k) {
        Campaign here = c;
        auto f = battlefield::raise(world, chart, layout, here, all[size_t(k)], error);
        if (!f.battle) { printf("no battle %d: %s\n", k, error.c_str()); continue; }
        f.battle->seed = seed;
        say("clash", k * 100, f.battle->hash());
        for (int h = 1; h <= 12; ++h) {
            for (int m = 0; m < 60; ++m) f.battle->step();
            say("clash", k * 100 + h, f.battle->hash());
        }
    }
    took("battles of the war");
    while (c.hour < days * 24) c.step(), say("war", c.hour, c.hash());
    took("theatre");
}
