// What shells and bombs do to the ground, as far as a battle remembers it: how many fell in each cell of 64 m, and when houses
// there caught fire. The count has no effect on the fighting; a single shell may break an empty work where it falls, stray().
#include "sim.hpp"

namespace sim {
namespace {
bool before(const Torn& a, const Torn& b) { return a.y != b.y ? a.y < b.y : a.x < b.x; }
int down(int32_t v) { return v >= 0 ? v / Torn::kCell : -((-v + Torn::kCell - 1) / Torn::kCell); }
}  // namespace

Torn& Battle::cell(int32_t x, int32_t y) {
    Torn t;
    t.x = down(x), t.y = down(y);
    const auto at = std::lower_bound(torn.begin(), torn.end(), t, before);
    return at != torn.end() && at->x == t.x && at->y == t.y ? *at : *torn.insert(at, t);
}
void Battle::tear(int shooter, int weapon, Torn::Kind k, int32_t x, int32_t y) {
    if (!bunkers.empty()) stray(weapon < 0 ? nullptr : &weapons[weapon], x, y);
    Torn& t = cell(x, y);
    if (t.count[k] == 65535) return;
    bursts.push_back({shooter, weapon, k, t.x, t.y, t.count[k]++, seconds()});
}
void Battle::kindle(int32_t x, int32_t y) {
    if (Torn& t = cell(x, y); t.lit < 0) t.lit = tick;
}

void addTorn(std::vector<Torn>& to, const std::vector<Torn>& from, int dx, int dy) {
    if (from.empty()) return;
    std::vector<Torn> all;
    all.reserve(to.size() + from.size());
    size_t i = 0;
    for (Torn t : from) {
        t.x += dx, t.y += dy;
        while (i < to.size() && before(to[i], t)) all.push_back(to[i++]);
        if (i < to.size() && to[i].x == t.x && to[i].y == t.y) {
            const Torn& o = to[i++];
            for (int k = 0; k < Torn::kKinds; ++k) t.count[k] = uint16_t(std::min(int(t.count[k]) + int(o.count[k]), 65535));
            t.lit = t.lit < 0 ? o.lit : o.lit < 0 ? t.lit : std::min(t.lit, o.lit);
        }
        all.push_back(t);
    }
    all.insert(all.end(), to.begin() + long(i), to.end());
    to = std::move(all);
}
}  // namespace sim
