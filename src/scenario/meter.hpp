// Looks on from outside while a battle is fought and counts how its attacks go: whether they meet anybody, whether they fire, how they end. For the programs that measure; it changes nothing.
#pragma once
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace scenario {
struct Meter {
    struct Kind { int all = 0, silent = 0, nobody = 0, empty = 0, taken = 0, stopped = 0, late = 0, other = 0, begun = 0; long minutes = 0, lost = 0; } side[2];
    int first = -1, decided = -1;                               // the first minute an attack fired at somebody, and the first at which one ended with its place taken or men thrown back
    void add(const Meter& o) {
        for (int s = 0; s < 2; ++s) { Kind &a = side[s]; const Kind& b = o.side[s]; a.all += b.all, a.silent += b.silent, a.nobody += b.nobody, a.empty += b.empty, a.taken += b.taken, a.stopped += b.stopped, a.late += b.late, a.other += b.other, a.begun += b.begun, a.minutes += b.minutes, a.lost += b.lost; }
    }
    void watch(const sim::Battle& b) {                          // once a minute, after the step
        now_.resize(b.battalions.size());
        for (size_t n = 0; n < b.battalions.size(); ++n) {
            const sim::Battalion& m = b.battalions[n];
            One& o = now_[n];
            const sim::Task* t = m.task >= 0 && size_t(m.task) < m.plan.size() ? &m.plan[size_t(m.task)] : nullptr;
            const bool on = t && t->mission == sim::Mission::Attack && m.phase == 1;
            if (o.on && (!on || m.since != o.since || m.task != o.task)) {
                Kind& k = side[int(m.side)];
                ++k.all, k.silent += !o.fired, k.nobody += !o.believed, k.empty += !o.truly, k.minutes += b.tick - o.since, k.lost += o.men - men(b, m);
                const bool same = m.task == o.task;
                (same && m.phase == 4 ? k.taken : !same ? k.other : b.tick > o.end ? k.late : k.stopped) += 1;
                if (decided < 0 && o.fired && same && (m.phase == 4 || b.tick <= o.end)) decided = b.tick;
                o.on = false;
            }
            if (on && !o.on) {
                o = {true, m.since, m.task, t->end, men(b, m)}, ++side[int(m.side)].begun;
                for (const sim::Company& c : b.companies) if (c.side != m.side && !c.gone()) {
                    o.truly |= std::hypot(c.x / 10.0 - t->x, c.y / 10.0 - t->y) < 900;
                    o.believed |= c.knownTick >= 0 && std::hypot(c.knownX / 10.0 - t->x, c.knownY / 10.0 - t->y) < 900;
                }
                if (m.hq >= 0) for (auto& g : b.headquarters[size_t(m.hq)].guesses) o.believed |= !g.dropped && std::hypot(g.x - t->x, g.y - t->y) < 900.0;
            }
            if (o.on) for (int i : m.companies) o.fired |= b.companies[size_t(i)].fired;
            if (o.on && o.fired && first < 0) first = b.tick;
        }
    }
    void print(const char* const names[2]) const {
        for (int s = 0; s < 2; ++s) if (const Kind& k = side[s]; k.all) {
            auto of = [&](int n) { return 100.0 * n / k.all; };
            std::printf("  attacks, %-10s %5d: never fired %3.0f %%, at nobody believed %3.0f %% (truly nobody %3.0f %%); taken %3.0f %%, stopped %3.0f %%, out of time %3.0f %%, sent on %3.0f %%; %4.0f minutes, %5.1f men lost each\n", names[s], k.all, of(k.silent), of(k.nobody), of(k.empty), of(k.taken), of(k.stopped), of(k.late), of(k.other), double(k.minutes) / k.all, double(k.lost) / k.all);
        }
    }
private:
    struct One { bool on = false; int since = 0, task = -1, end = 0, men = 0; bool fired = false, believed = false, truly = false; };
    std::vector<One> now_;
    static int men(const sim::Battle& b, const sim::Battalion& m) { int n = 0; for (int i : m.companies) n += b.companies[size_t(i)].men; return n; }
};
}  // namespace scenario
