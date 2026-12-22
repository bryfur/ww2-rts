// The same war everywhere: prints the state's hash hour by hour, for Mokra with its staffs, for battles cut from the war, and for the
// theatre. Run natively and in WebAssembly, the lines that begin with a letter must be the same (tools/webgpu/same-war).
//   hashes [--data DIR] [--days N] [--seed S] [--clashes N] [--companies DAYS] [--threads N] [--plots 1]
// --companies: so many days of the war with every fight fought by companies, on N threads.
// --plots 1: with airfields mown and levelled all over the field at Mokra and across Poland. They belong to the picture: every hash must be the same.
#include "campaign/battlefield.hpp"
#include "campaign/campaign.hpp"
#include "campaign/deploy.hpp"
#include "map/memory.hpp"
#if __has_include("campaign/fights.hpp")
#include "campaign/fights.hpp"
#define FIGHTS
#endif
#include "scenario/mokra.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#ifdef __EMSCRIPTEN__
#include <emscripten/heap.h>
#endif
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    int days = 5, wanted = 3, companies = 0, threads = 4, plots = 0;
    uint64_t seed = 1;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string a = argv[i];
        if (a == "--data") data = argv[i + 1];
        else if (a == "--days") days = std::atoi(argv[i + 1]);
        else if (a == "--seed") seed = std::strtoull(argv[i + 1], nullptr, 10);
        else if (a == "--companies") companies = std::atoi(argv[i + 1]);
        else if (a == "--threads") threads = std::atoi(argv[i + 1]);
        else if (a == "--plots") plots = std::atoi(argv[i + 1]);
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
    if (plots) {
        std::vector<map::Plot> all;
        double x, y;
        map::project(18.905, 50.975, x, y);
        for (int j = -4; j <= 4; ++j) for (int i = -4; i <= 4; ++i) all.push_back({map::Plot::Field, x + i * 1500, y + j * 1500, 0.3f, 700, 700});
        map::project(19.5, 52, x, y);
        for (int j = -20; j <= 20; ++j) for (int i = -20; i <= 20; ++i) all.push_back({map::Plot::Yard, x + i * 12e3 + 400, y + j * 12e3 + 400, 0.7f, 900, 900});
        world.setPlots(world.plan(all, nullptr));
        took("plots laid");
    }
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
    const Campaign start = c;
    uint8_t germany = 0;
    for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == "Germany") germany = uint8_t(i);
    while (c.since() < 6) c.step(), say("war", c.since(), c.hash());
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
    while (c.since() < days * 24) c.step(), say("war", c.since(), c.hash());
    took("theatre");
#ifdef FIGHTS
    if (companies) {
        c = start, c.seed = seed, c.companies = true;
        battlefield::Fights fights(world, layout);
        fights.threads = threads;
        size_t most = 0, men = 0;
        while (c.since() < companies * 24) {
            c.step(), fights.until(c.hour * 60, threads), fights.hour(c);
            say("companies", c.since(), fights.hash(c));
            size_t n = 0;
            for (auto& f : fights.list) n += f.battle->companies.size();
            most = std::max(most, fights.list.size()), men = std::max(men, n);
            if (c.hour % 24 == 0) printf("  day %d: %zu battles, %zu companies, %.0f MB in use\n", c.since() / 24, fights.list.size(), n, memoryInUse()), took("a day by companies");
        }
        printf("  at most %zu battles at once, %zu companies in them\n", most, men);
    }
#else
    (void)companies, (void)threads, (void)start;
#endif
#ifdef __EMSCRIPTEN__
    printf("  memory: %.0f MB\n", double(emscripten_get_heap_size()) / 1048576);
#else
    { long pages = 0; if (FILE* f = fopen("/proc/self/statm", "r")) { if (fscanf(f, "%*d %ld", &pages) != 1) pages = 0; fclose(f); } printf("  memory: %.0f MB resident, the touched part of the map file with it\n", double(pages) * 4096 / 1048576); }
#endif
}
