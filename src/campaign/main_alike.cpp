// The same on every machine, asked in a minute and without a map: sums of our own mathematics, of invented battles and an invented war, of an economy, of
// governments and of the mixer. Every line must be the same on Linux, a Mac and Windows; the last one is the sum of all (docs/ports.md).
//   alike [EXPECTED]       fails if the last line is another
#include "invented.hpp"
#include "nation/compare.hpp"
#include "sim/sim.hpp"
#include "sound/mixer.hpp"
#include "states/rough.hpp"
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

namespace {
struct Sum {
    uint64_t h = 1469598103934665603ull;
    void put(uint64_t v) { for (int i = 0; i < 8; ++i) h = (h ^ (v >> (i * 8) & 255)) * 1099511628211ull; }
};
Sum all;
void say(const char* what, int at, uint64_t h) { printf("%-12s %6d %016llx\n", what, at, static_cast<unsigned long long>(h)), all.put(h); }

// Those of src/maths, and what every processor does exactly. Not log2 and log10 of a float: they are not ours, and nothing of the war asks for them.
template <class T> void maths() {
    auto over = [](const char* name, auto f) {
        Sum s;
        for (int i = 1; i <= 100000; ++i) s.put(std::bit_cast<uint64_t>(double(f(T(i) * T(0.000731), T(i % 977) * T(0.0127) - T(6)))));       // x: 0 to 73, y: -6 to 6.4
        say(name, int(sizeof(T)), s.h);
    };
    over("sin", [](T x, T) { return std::sin(x); }), over("cos", [](T x, T) { return std::cos(x); }), over("tan", [](T, T y) { return std::tan(y); });
    over("asin", [](T, T y) { return std::asin(y / T(7)); }), over("acos", [](T, T y) { return std::acos(y / T(7)); }), over("atan", [](T x, T) { return std::atan(x); });
    over("atan2", [](T x, T y) { return std::atan2(y, x); }), over("exp", [](T, T y) { return std::exp(y); }), over("exp2", [](T, T y) { return std::exp2(y); });
    over("log", [](T x, T) { return std::log(x); }), over("pow", [](T x, T y) { return std::pow(x, y); }), over("cbrt", [](T, T y) { return std::cbrt(y); });
    over("hypot", [](T x, T y) { return std::hypot(x, y); }), over("sqrt", [](T x, T) { return std::sqrt(x); }), over("fmod", [](T x, T) { return std::fmod(x, T(0.37)); });
    if constexpr (sizeof(T) == 8) over("log2", [](T x, T) { return std::log2(x); }), over("log10", [](T x, T) { return std::log10(x); });
}

// Two invented forces on an invented field, both led by their staffs.
void battle(uint64_t seed) {
    using namespace sim;
    Battle b;
    Ground& g = b.ground;
    g.w = g.h = 384;
    const size_t cells = size_t(g.w) * size_t(g.h);
    g.height.assign(cells, 0), g.cover.assign(cells, Open), g.edge.assign(cells, None);
    for (int y = 0; y < g.h; ++y) for (int x = 0; x < g.w; ++x) {
        const size_t c = size_t(y) * size_t(g.w) + size_t(x);
        g.height[c] = int16_t(200 + 60 * std::sin(x * 0.03 + double(seed)) * std::cos(y * 0.041));
        if (std::sin(x * 0.11 + double(seed)) + std::sin(y * 0.093) > 1.2) g.cover[c] = Wood;
    }
    b.tick = 8 * 60, b.keen = true, b.seed = seed, b.scene = "alike", b.beats = 1;
    for (const Side side : {Side::Germany, Side::Poland}) {
        const bool german = side == Side::Germany;
        Headquarters h;
        h.name = german ? "attackers" : "defenders", h.side = side, h.mission = german ? Mission::Attack : Mission::Hold, h.goalX = 8000, h.goalY = 6000, h.start = b.tick + 30, h.end = b.tick + 1440, h.delay = 20;
        if (!german) h.lines = {{7000, 2500, 7000, 9500}, {9500, 2500, 9500, 9500}};
        for (int n = 0; n < 7; ++n) {
            const bool guns = n == 6, line = !german && n < 4;
            Battalion m;
            const int x = guns ? german ? 1500 : 10800 : german ? 2500 + 700 * (n % 3) : line ? 7000 : 9000, y = guns ? 6000 : german ? 3000 + 900 * n : line ? 3000 + 1600 * n : 4500 + 1400 * (n - 4);
            m.name = (german ? "G" : "P") + std::to_string(n), m.side = side, m.hq = int(b.headquarters.size()), m.delay = 5, m.rallyX = german ? 1000 : 11000, m.rallyY = y;
            if (guns || !german) m.plan = {{b.tick, guns ? Mission::Support : line ? Mission::Hold : Mission::Reserve, x, y, 0, 0, 1000, 0}};
            h.battalions.push_back(int(b.battalions.size())), b.battalions.push_back(m);
            for (int k = 0; k < 3; ++k) b.add(guns ? "105 mm battery" : german ? "German rifle company" : "Polish rifle company", m.name + "." + std::to_string(k), h.battalions.back(), x, y - 350 + 350 * k, 550, 150);
        }
        b.headquarters.push_back(h);
    }
    for (int k = 1; k <= 12; ++k) {
        for (int m = 0; m < 60; ++m) b.step();
        say("battle", int(seed) * 100 + k, b.hash());
    }
}

// Two armies of the invented land against each other along their border, in three weeks.
void war(uint64_t seed) {
    using namespace campaign;
    Campaign c = invented::land();
    for (int y = 4; y < 44; y += 2) {
        const int a = invented::add(c, y % 8 ? 1 : 0, 44, y, 0, "west"), d = invented::add(c, y % 10 ? 2 : 3, 45, y, 200, "east");
        c.units[size_t(a)].id += std::to_string(y), c.units[size_t(d)].id += std::to_string(y);
    }
    c.seed = seed, c.begin();
    for (int day = 1; day <= 21; ++day) {
        for (int k = 0; k < 24; ++k) {
            if (k == 5) for (size_t i = day % 3; i < c.units.size(); i += 4) if (c.units[i].nation == 1 && !c.units[i].gone_()) c.order(int(i), Mission::Attack, c.units[i].cell + 2);
            c.step();
        }
        if (day % 3 == 0) say("war", int(seed) * 100 + day, c.hash());
    }
}

void economy() {
    nation::Files f;
    std::string error;
    if (!nation::load("data/nation", f, error)) return void(printf("%s\n", error.c_str()));
    for (int years = 1; years <= 3; ++years) say("economy", years, nation::run(f, f.data->begins + years * 365).hash());
}

void governments(uint64_t seed) {
    using namespace states;
    auto d = std::make_shared<Data>();
    std::string error;
    int64_t strong[kPowers] = {}, grows[kPowers] = {};
    if (!read("data/states", "1936-01-01", *d, error) || !Rough::numbers("data/states", *d, strong, grows, error)) return void(printf("%s\n", error.c_str()));
    Rough w;
    w.begin(d, 0, seed, strong, grows);
    for (int day = 1; day <= 1800; ++day) {
        w.day();
        if (day % 450 == 0) say("governments", int(seed) * 10000 + day, w.states.hash());
    }
}

// The mixer: sounds of all pitches from all sides, near and far, with their echo; as whole numbers of 24 bits, the finest a card can play. The sounds
// are made here: those of the game come out a little different from system to system (src/sound/synth.hpp asks for its tanh), which nobody hears.
void noise() {
    using namespace ::sound;
    Bank bank;
    for (int k = 0; k < 8; ++k) {
        Sound s;
        s.step = k % 2 ? 1 : 0.4, s.loop = k > 5;
        for (int i = 0; i < 24000; ++i) s.pcm.push_back(int16_t(26000 * std::sin(i * 0.004 * (k + 1) * (1 + i * 1e-5)) * std::exp(-i * (s.loop ? 0 : 2e-4))));
        bank.set(Kind(k), {s});
    }
    Mixer m(bank);
    std::vector<float> out(kRate / 10 * 2);
    m.listen({100, 200, 30, 0.6f});
    for (int k = 0; k < 40; ++k) {
        Play p{};
        p.kind = Kind(k % 8), p.x = 40.0f * float(k), p.y = 900 - 31.0f * float(k), p.gain = 0.4f, p.rate = 0.9f + 0.007f * float(k), p.after = 0.05f * float(k);
        if (k % 8 > 5) m.loop(uint64_t(k), p); else m.play(p);
        m.render(out.data(), out.size() / 2);
        if (k % 8 != 7) continue;
        Sum s;
        for (float v : out) s.put(uint64_t(int64_t(std::lround(double(v) * 8388607))));
        say("sound", k, s.h);
    }
}
}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 4096);
    std::thread([] { char room[3 << 19]; std::memset(room, 1, sizeof room); volatile char c = room[sizeof room / 3]; (void)c; }).join();        // a thread has room for 1.5 MB: tools/mac/threads.cpp
    maths<float>(), maths<double>();
    for (uint64_t s : {1, 2, 3}) battle(s);
    for (uint64_t s : {1, 2}) war(s);
    economy();
    for (uint64_t s : {1, 2}) governments(s);
    noise();
    char sum[20];
    snprintf(sum, sizeof sum, "%016llx", static_cast<unsigned long long>(all.h));
    printf("alike %s\n", sum);
    if (argc < 2) return 0;
    const bool same = std::string(argv[1]) == sum;
    printf(same ? "the same as expected\n" : "FAIL  expected %s\n", argv[1]);
    return !same;
}
