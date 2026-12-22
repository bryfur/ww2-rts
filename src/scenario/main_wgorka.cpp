// Fights for the four works of Węgierska Górka over and over.   wgorka [--runs N] [--seed S] [--threads N] [--without RULE] [--log] [--watch N]
#include "westerplatte.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
using namespace scenario;

int main(int argc, char** argv) {
    int runs = 40;
    uint64_t seed = 1;
    unsigned threads = 4;
    uint32_t without = 0;
    bool log = false;
    int watch = -1;                                             // a company, minute by minute
    for (int i = 1; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--runs") && i + 1 < argc) runs = std::max(1, std::atoi(argv[++i]));
        else if (!std::strcmp(argv[i], "--seed") && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 10);
        else if (!std::strcmp(argv[i], "--threads") && i + 1 < argc) threads = unsigned(std::max(1, std::atoi(argv[++i])));
        else if (!std::strcmp(argv[i], "--without") && i + 1 < argc) without |= sim::Battle::rule(argv[++i]);
        else if (!std::strcmp(argv[i], "--log")) log = true;
        else if (!std::strcmp(argv[i], "--watch") && i + 1 < argc) watch = std::atoi(argv[++i]), log = true;
        else return std::fprintf(stderr, "wgorka [--runs N] [--seed S] [--threads N] [--without RULE] [--log] [--watch N]\n"), 2;
    }
    const char *d = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string data = d ? d : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return std::fprintf(stderr, "%s\n", error.c_str()), 1;
    sim::Battle first;
    Scene s;
    if (!wgorka(world, first, s, {})) return 1;
    first.without = without;
    const int end = first.tick + 27 * 60, zero = first.tick / 1440 * 1440;      // the 3rd, 19:30; midnight before the 2nd
    auto clock = [&](int t) { char o[32]; std::snprintf(o, sizeof o, "%d Sept %02d:%02d", t / 1440 + 2, t / 60 % 24, t % 60); return std::string(o); };
    if (log) {
        sim::Battle b = first;
        b.seed = seed;
        size_t told = 0;
        while (b.tick < end) {
            for (b.step(); told < b.events.size(); ++told) std::printf("%s  %s\n", clock(b.events[told].tick - zero).c_str(), b.events[told].text.c_str());
            if (watch < 0 || size_t(watch) >= b.companies.size() || b.companies[size_t(watch)].gone()) continue;
            const auto& c = b.companies[size_t(watch)];
            int near = 0, storm = 1 << 30;
            for (auto& o : b.companies) if (o.side != c.side && !o.gone()) { const int d = int(std::hypot(o.x - c.x, o.y - c.y)) / 10; near += d < 600, storm = std::min(storm, d); }
            if (near || c.lost) std::printf("%s    %s: %d men, suppression %d, cohesion %d, wire %d, works %d in %d, ammunition %d %d %d; %d companies within 600 m, the nearest at %d\n", clock(b.tick - zero).c_str(), c.name.c_str(), c.men, c.suppression, c.cohesion, c.wire, c.works, c.posts, c.ammo[0], c.ammo[1], c.ammo[2], near, storm);
        }
        for (auto& c : b.companies) std::printf("  %-26s %3d of %3d men, %3d prisoners, cohesion %4d, state %d, works %d in %d, ammunition %d %d %d and %d\n", c.name.c_str(), c.men, c.start, c.captured, c.cohesion, int(c.state), c.works, c.posts, c.ammo[0], c.ammo[1], c.ammo[2], c.reserve);
        return 0;
    }
    struct Run { int fell[4] = {-1, -1, -1, -1}, germans = 0, poles = 0, crews = 0; };
    std::vector<Run> all(size_t(runs), Run{});
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < threads; ++t) pool.emplace_back([&] {
        for (int k; (k = next++) < runs;) {
            sim::Battle b = first;
            b.seed = seed + uint64_t(k);
            Run& r = all[size_t(k)];
            while (b.tick < end) {
                b.step();
                for (size_t q = 0; q < 4; ++q) if (r.fell[q] < 0 && (b.companies[q].gone() || b.companies[q].state == sim::State::Routed || b.companies[q].state == sim::State::Withdrawing)) r.fell[q] = b.tick - zero;
            }
            for (size_t q = 0; q < b.companies.size(); ++q) { const auto& c = b.companies[q]; (c.side == sim::Side::Germany ? r.germans : q < 4 ? r.crews : r.poles) += c.start - c.men - c.captured; }
        }
    });
    for (auto& t : pool) t.join();
    auto middle = [&](auto of) { std::vector<int> v; for (auto& r : all) v.push_back(of(r)); std::sort(v.begin(), v.end()); return std::array{v[v.size() / 2], v[v.size() / 10], v[v.size() * 9 / 10]}; };
    static const char* const names[] = {"Waligora", "Wloczega", "Wedrowiec", "Wawoz"};
    static const char* const history[] = {"left about 01:00 on the 3rd, no ammunition", "gave up on the 3rd at 08:30", "gave up on the 3rd at 17:00", "left in the night"};
    std::printf("Wegierska Gorka, %d times, from the 2nd at 16:30 to the 3rd at 19:30:\n", runs);
    for (size_t q = 0; q < 4; ++q) {
        const auto m = middle([&](const Run& r) { return r.fell[q] < 0 ? end - zero : r.fell[q]; });
        int held = 0;
        for (auto& r : all) held += r.fell[q] < 0;
        std::printf("  %-10s falls %s  (%s to %s in eight of ten), holds to the end in %d   history: %s\n", names[q], clock(m[0]).c_str(), clock(m[1]).c_str(), clock(m[2]).c_str(), held, history[q]);
    }
    const auto g = middle([](const Run& r) { return r.germans; }), c = middle([](const Run& r) { return r.crews; }), p = middle([](const Run& r) { return r.poles; });
    std::printf("  Germans dead and wounded %d (%d to %d)   history: 90 to 230 by our estimate\n  crews dead and wounded %d (%d to %d), the companies beside them %d (%d to %d)   history: 31 in all\n", g[0], g[1], g[2], c[0], c[1], c[2], p[0], p[1], p[2]);
    return 0;
}
