// Clashes of the first days of the war as company battles, taken apart: who loses how many men, when, and by what, beside
// what the theatre's own rules give for the same divisions and hours.
//   clash [--clashes N] [--hours H] [--seeds S] [--threads T] [--without RULE] [--log K]    K: tell the events of clash K
#include "campaign/battlefield.hpp"
#include "campaign/campaign.hpp"
#include "campaign/deploy.hpp"
#include "map/world.hpp"
#include "meter.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <thread>
using namespace campaign;

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    std::string data = getenv("WW2_DATA") ? getenv("WW2_DATA") : std::string(getenv("HOME")) + "/ww2-data";
    int wanted = 12, hours = 12, seeds = 8, threads = 8, tell = -1;
    uint32_t without = 0;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--clashes") wanted = std::max(1, atoi(value()));
        else if (a == "--hours") hours = std::max(1, atoi(value()));
        else if (a == "--seeds") seeds = std::max(1, atoi(value()));
        else if (a == "--threads") threads = std::max(1, atoi(value()));
        else if (a == "--log") tell = atoi(value());
        else if (a == "--without") without |= sim::Battle::rule(value());
        else return fprintf(stderr, "clash [--clashes N] [--hours H] [--seeds S] [--threads T] [--without RULE] [--log K]\n"), 2;
    }
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    deploy::Chart chart(world);
    if (!ground || !readStart(files, world, ground, start, error, notes) || !battlefield::readLayout(files.oob, start, layout, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    uint8_t germany = 0;
    for (size_t i = 0; i < start.nations.size(); ++i) if (start.nations[i].name == "Germany") germany = uint8_t(i);

    struct Case { battlefield::Clash k; battlefield::Field f; std::string name; double theatre[2] = {}, men[2] = {}, lost[2] = {}, taken[2] = {}; int stood = 0, attacks = 0, gained = 0; double cpu = 0; };
    std::vector<Case> cases;
    Campaign c = start;
    c.seed = 1;
    for (int d = 0; int(cases.size()) < wanted && d < 20; ++d) {
        while (c.since() < 24 * d + 6) c.step();
        auto all = battlefield::clashes(c, germany);
        for (size_t i = 0; i < all.size() && i < 3 && int(cases.size()) < wanted; ++i) {
            Campaign here = c;
            Case q;
            q.k = all[i], q.f = battlefield::raise(world, chart, layout, here, all[i], error);
            if (!q.f.battle) { printf("%s\n", error.c_str()); continue; }
            q.f.battle->without = without;
            q.name = dateOf(c.hour / 24) + ", " + c.place(all[i].cell);
            for (int s = 0; s < 4; ++s) {
                Campaign t = c;
                t.seed = uint64_t(s) + 1;
                for (int h = 0; h < hours; ++h) t.step();
                for (auto& u : q.f.tie.forces) {
                    const bool def = std::find(q.k.defenders.begin(), q.k.defenders.end(), u.unit) != q.k.defenders.end();
                    q.theatre[def] += (u.men - t.units[size_t(u.unit)].men) / 4.0;
                    if (!s) q.men[def] += u.men;
                }
            }
            cases.push_back(std::move(q));
        }
    }
    const int guns = sim::weaponCount(), slots = guns + sim::Battle::kOthers;
    struct Sum { std::vector<std::array<double, 2>> weapon; double hour[48][2] = {}, phase[6][2] = {}, spent[6][2] = {}, attacks = 0, taken = 0, stopped = 0, back = 0, broke[2] = {}, gone[2] = {}, companies[2] = {}; };
    std::vector<Sum> sums(cases.size() * size_t(seeds));
    for (auto& s : sums) s.weapon.assign(size_t(slots), {});
    std::vector<scenario::Meter> meters(sums.size());
    std::atomic<size_t> next{0};
    std::vector<std::thread> pool;
    std::vector<std::vector<double>> lost(cases.size() * size_t(seeds), std::vector<double>(4, 0)), cpu(cases.size(), std::vector<double>(size_t(seeds), 0));
    std::vector<int> stood(cases.size() * size_t(seeds), 0);
    for (int t = 0; t < threads; ++t) pool.emplace_back([&] {
        for (size_t j; (j = next++) < sums.size();) {
            const Case& q = cases[j / size_t(seeds)];
            Sum& s = sums[j];
            sim::Battle b = *q.f.battle;
            b.seed = 1000 + j % size_t(seeds);
            // Which side of the battle attacks?
            int side = 0;
            std::vector<int> of(b.companies.size(), 0);
            for (auto& h : q.f.tie.shares) {
                const bool def = std::find(q.k.defenders.begin(), q.k.defenders.end(), h.unit) != q.k.defenders.end();
                for (int i : h.companies) of[size_t(i)] = def;
                if (!def && !h.companies.empty()) side = int(b.companies[size_t(h.companies[0])].side);
            }
            const auto t0 = std::chrono::steady_clock::now();
            double last[2] = {};
            scenario::Meter& meter = meters[j];
            std::vector<int> men;
            for (auto& m : b.companies) men.push_back(m.men);
            for (int h = 0; h < hours; ++h) {
                for (int m = 0; m < 60; ++m) {
                    b.step(), meter.watch(b);
                    // Doing what were they hit?
                    for (size_t i = 0; i < b.companies.size(); ++i) {
                        auto& k = b.companies[i];
                        auto& n = b.battalions[size_t(k.battalion)];
                        const int p = n.task >= 0 && size_t(n.task) < n.plan.size() && n.plan[size_t(n.task)].mission == sim::Mission::Attack ? std::clamp(n.phase, 0, 4) : 5;
                        s.phase[p][of[i]] += men[i] - k.men, men[i] = k.men;
                        if (!k.gone()) s.spent[p][of[i]] += 1 / 240.0;      // battalion-hours
                    }
                }
                double now[2] = {};
                for (size_t i = 0; i < b.companies.size(); ++i) now[of[i]] += b.companies[i].start - b.companies[i].men;
                for (int d : {0, 1}) s.hour[std::min(h, 47)][d] += now[d] - last[d], last[d] = now[d];
            }
            cpu[j / size_t(seeds)][j % size_t(seeds)] = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            for (int w = 0; w < slots; ++w) for (int d : {0, 1}) s.weapon[size_t(w)][size_t(d)] += (w < guns ? b.tally[size_t(w)] : b.besides[w - guns]).men[d ? 1 - side : side];
            for (size_t i = 0; i < b.companies.size(); ++i) {
                auto& m = b.companies[i];
                lost[j][size_t(of[i])] += m.start - m.men, lost[j][size_t(of[i]) + 2] += m.captured;
                s.gone[of[i]] += m.gone(), ++s.companies[of[i]], s.broke[of[i]] += m.state == sim::State::Routed || m.state == sim::State::Withdrawing;
            }
            auto ends = [](const std::string& t, const char* e) { const std::string x = e; return t.size() >= x.size() && !t.compare(t.size() - x.size(), x.size(), x); };
            for (auto& e : b.events) s.attacks += ends(e.text, " attacks") || ends(e.text, "attacks again"), s.taken += ends(e.text, "takes its objective"), s.stopped += ends(e.text, "is stopped and pulls back"), s.back += ends(e.text, "breaks off");
            auto o = battlefield::settle(c, q.f.tie, b);
            for (auto& l : o.lines) for (auto& u : q.f.tie.forces) if (u.unit == l.unit && u.cell == l.cell && std::find(q.k.defenders.begin(), q.k.defenders.end(), l.unit) != q.k.defenders.end()) stood[j] = 1;
            if (tell == int(j)) {
                for (int s2 : {0, 1}) { double x[2] = {}, y[2] = {}, n = 0; const auto& z = *q.f.battle; for (size_t i = 0; i < b.companies.size() && i < z.companies.size(); ++i) if (int(z.companies[i].side) == s2 && !z.companies[i].gone()) x[0] += z.companies[i].x / 1e4, y[0] += z.companies[i].y / 1e4, x[1] += b.companies[i].x / 1e4, y[1] += b.companies[i].y / 1e4, ++n; printf("side %d: from %.1f %.1f to %.1f %.1f km\n", s2, x[0] / n, y[0] / n, x[1] / n, y[1] / n); }
                for (auto& h : b.headquarters) printf("goal %.1f %.1f, start %02d:%02d, lines %zu, guesses %zu\n", h.goalX / 1e3, h.goalY / 1e3, h.start / 60 % 24, h.start % 60, h.lines.size(), h.guesses.size());
                for (auto& e : b.events) printf("%02d:%02d  %s\n", e.tick / 60 % 24, e.tick % 60, e.text.c_str());
                for (auto& h : b.headquarters) printf("%s: %s, %d rounds, line %d\n", h.name.c_str(), h.mission == sim::Mission::Attack ? "attack" : "hold", h.rounds, h.line);
            }
        }
    });
    for (auto& t : pool) t.join();
    double total[2][2] = {}, taken[2] = {}, time = 0, people[2] = {};
    int held = 0;
    printf("%-46s %9s | %21s | %21s | %s\n", "", "companies", "attackers: men, lost, theatre", "defenders: men, lost, theatre", "stood  ms a minute");
    for (size_t i = 0; i < cases.size(); ++i) {
        double l[4] = {}, ms = 0;
        int h = 0;
        for (int s = 0; s < seeds; ++s) { for (int d = 0; d < 4; ++d) l[d] += lost[i * size_t(seeds) + size_t(s)][size_t(d)] / seeds; ms += cpu[i][size_t(s)] * 1000 / (hours * 60) / seeds, h += stood[i * size_t(seeds) + size_t(s)]; }
        printf("%2zu %-43s %9zu | %6.0f %6.0f %6.0f | %6.0f %6.0f %6.0f | %3d %%  %.2f\n", i, cases[i].name.c_str(), cases[i].f.battle->companies.size(), cases[i].men[0], l[0], cases[i].theatre[0], cases[i].men[1], l[1], cases[i].theatre[1], h * 100 / seeds, ms);
        for (int d : {0, 1}) total[d][0] += l[d], total[d][1] += cases[i].theatre[d], taken[d] += l[d + 2], people[d] += cases[i].men[d];
        time += ms, held += h;
    }
    printf("all: attackers lost %.0f men (%.1f %%, %.0f of them taken), theatre %.0f; defenders %.0f (%.1f %%, %.0f of them taken), theatre %.0f; the defence stood in %d %%; %.2f ms a minute each\n", total[0][0], total[0][0] * 100 / people[0], taken[0], total[0][1], total[1][0], total[1][0] * 100 / people[1], taken[1], total[1][1],
        held * 100 / int(cases.size() * size_t(seeds)), time / double(cases.size()));
    Sum a;
    a.weapon.assign(size_t(slots), {});
    for (auto& s : sums) {
        for (int w = 0; w < slots; ++w) for (int d : {0, 1}) a.weapon[size_t(w)][size_t(d)] += s.weapon[size_t(w)][size_t(d)] / seeds;
        for (int h = 0; h < 48; ++h) for (int d : {0, 1}) a.hour[h][d] += s.hour[h][d] / seeds;
        for (int p = 0; p < 6; ++p) for (int d : {0, 1}) a.phase[p][d] += s.phase[p][d] / seeds, a.spent[p][d] += s.spent[p][d] / seeds;
        a.attacks += s.attacks / seeds, a.taken += s.taken / seeds, a.stopped += s.stopped / seeds, a.back += s.back / seeds;
        for (int d : {0, 1}) a.gone[d] += s.gone[d] / seeds, a.broke[d] += s.broke[d] / seeds, a.companies[d] += s.companies[d] / seeds;
    }
    printf("battalion attacks %.0f: objective taken %.0f, stopped %.0f, broken off %.0f. Companies destroyed: attackers %.0f of %.0f, defenders %.0f of %.0f\n", a.attacks, a.taken, a.stopped, a.back, a.gone[0], a.companies[0], a.gone[1], a.companies[1]);
    scenario::Meter all;
    int shots = 0, over = 0, soon = 0;
    for (size_t j = 0; j < meters.size(); ++j) {
        const auto& m = meters[j];
        all.add(m), shots += m.first >= 0, over += m.decided >= 0, soon += m.first >= 0 && m.decided >= 0 && m.decided - m.first <= 120;
    }
    const char* const sides[] = {"German", "other"};
    all.print(sides);
    printf("of %zu battles an attack fired in %d, one was decided in %d, within two hours of the first shot of an attack in %d\n", meters.size(), shots, over, soon);
    puts("hour        attackers  defenders");
    for (int h = 0; h < std::min(hours, 48); ++h) printf("  %2d %14.0f %10.0f\n", h + 1, a.hour[h][0], a.hour[h][1]);
    puts("doing what                   attackers lost, battalion-hours   defenders lost, battalion-hours");
    static const char* const doing[] = {"forming up", "attacking", "pulling back", "gathering", "holding what they took", "other tasks"};
    for (int p = 0; p < 6; ++p) printf("  %-28s %8.0f %10.0f %14.0f %10.0f\n", doing[p], a.phase[p][0], a.spent[p][0], a.phase[p][1], a.spent[p][1]);
    puts("by what     attackers  defenders");
    static const char* const others[] = {"bombs", "tanks over them", "at close quarters"};
    for (int w = 0; w < slots; ++w) if (auto& q = a.weapon[size_t(w)]; q[0] + q[1] > 1) printf("  %-28s %8.0f %10.0f\n", w < guns ? sim::weapons[w].name : others[w - guns], q[0], q[1]);
    return 0;
}
