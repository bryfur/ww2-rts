// Guns that lie outside the battle: ships before the coast. Their shells fall on the ground like any battery's, but nobody here can answer.
#include "sim.hpp"
#include <cmath>
#include <cstring>

namespace sim {
namespace { enum { pWhen = 200, pX, pY, pPart }; }              // well behind the purposes of others, below 256: Battle::unit() gives them eight bits and k twenty-four

int shipGun(int calibre) {
    int best = -1;
    float off = 1e9f;
    for (int i = 0; i < weaponCount(); ++i) if (std::strstr(weapons[i].name, "ship guns")) if (const float d = std::fabs(float(std::atoi(weapons[i].name) - calibre)); d < off) off = d, best = i;
    return best;
}

void Battle::offshore() {
    std::erase_if(outside, [&](const Outside& g) { return g.rounds <= 0 || g.end <= tick; });
    for (Outside& g : outside) {
        if (tick < g.start) continue;
        // So many rounds a beat that they last to the end, whole salvoes of half the guns at a time where there are few.
        const int salvo = std::max(1, g.guns / 2), left = (g.end - tick) * beats - beat;
        const float want = float(g.rounds) / float(salvo) / float(std::max(1, left));
        int n = salvo * (int(want) + (unit(g.id, pWhen, 0) < want - float(int(want))));
        n = std::min({n, g.rounds, 40});
        if (!n) continue;
        // At whom: enemies its side has seen near the place it was given, or anywhere; those in works and houses first, for that is what it is there for.
        int32_t x = g.aimX, y = g.aimY;
        const bool given = x || y;
        float best = 0;
        uint32_t whom = 0;
        for (const Company& c : companies) {
            if (c.side == g.side || c.gone() || c.seen < 600) continue;
            const float d = given ? std::hypot(float(c.x / 10 - g.aimX), float(c.y / 10 - g.aimY)) : std::hypot(float(c.x / 10 - g.x), float(c.y / 10 - g.y));
            if ((given && d > 1200) || (!given && d > float(weapons[g.weapon].range))) continue;
            const float v = (1 + float(c.dug) / 500) * float(c.men) / (given ? 400 + d : 6000 + d);
            if (v > best || (v == best && c.id < whom)) best = v, whom = c.id, x = c.x / 10, y = c.y / 10;
        }
        if (!given && best <= 0) continue;                      // nothing to fire at, and the shells stay in the magazine
        bool ours = false;                                      // nor where its own side stands
        for (const Company& c : companies) ours |= c.side == g.side && !c.gone() && std::abs(c.x / 10 - x) < 300 && std::abs(c.y / 10 - y) < 300;
        if (ours) continue;
        g.rounds -= n;
        const Weapon& w = weapons[g.weapon];
        const Torn::Kind kind = w.shell <= 10 ? Torn::Light : w.shell <= 100 ? Torn::Heavy : Torn::Huge;
        // What one round does to men in the open near it: the rule of weapons.tsv for guns, by the weight of the shell.
        const float one = 0.08f * std::pow(w.shell / 6.2f, 0.8f), wide = 95 + 6 * std::cbrt(w.shell);
        for (int k = 0; k < n; ++k) {
            auto off = [&](int purpose) { return (unit(g.id, purpose, k) + unit(g.id, purpose, k + 64) - 1) * float(g.spread); };
            const int32_t fx = x + int32_t(off(pX)), fy = y + int32_t(off(pY));
            if (beats > 1) tear(-1, g.weapon, kind, fx, fy);    // on a staff's map nothing is torn
            nearby(fx * 10, fy * 10, 4000, 4000, [&](int j, const Quick& q) {
                if (q.flags & fGone) return false;
                const Company& c = companies[size_t(j)];
                const float dx = float(q.x) / 10 - float(fx), dy = float(q.y) / 10 - float(fy), near = std::exp(-(dx * dx + dy * dy) / (wide * wide));
                if (near < 0.04f) return false;
                const float open = (c.moving ? 1.25f : 0.5f - 0.43f * float(c.dug) / 1000) * near * one * std::min(1.0f, float(c.men) / 120);      // a post of ten men is not a company
                const float in = open * through(c, w);          // works: works.cpp
                if (c.works) shellAt(j, w, std::sqrt(dx * dx + dy * dy), g.id, k);
                Harm& h = harm(j);
                h.noise += int32_t(near * one * 3.8f * dulled(c, w) * kPart);
                if (!(q.flags & fHard)) h.men += int32_t(in * kPart), g.heavy += int(in * kBlood * 1000), tally[size_t(g.weapon)].men[int(c.side)] += double(in * kBlood);
                else if (unit(c.id, pPart, int(g.id % 4096) * 256 + k) < near * 0.02f * std::min(4.0f, w.shell / 45)) h.broken[0]++;
                return false;
            });
            if (beats > 1 && ground.coverAt(fx, fy) == Buildings && w.shell > 100 && unit(g.id, pPart, k) < 0.05f) burn(fx, fy);
        }
    }
}
}  // namespace sim
