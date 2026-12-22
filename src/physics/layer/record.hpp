// The war's record of shelled ground by the cells of physics::Mark.
#pragma once
#include "campaign/campaign.hpp"
#include "map/codec.hpp"
#include "physics/mark.hpp"
#include <array>
#include <cmath>

namespace physics {
// The square of the war a cell lies in, and which of its cells it is. -1: off the war's map.
inline int squareOf(const campaign::Campaign& c, int32_t cx, int32_t cy, int& at) {
    constexpr int n = campaign::Campaign::Shelled::kSide;
    const auto x = cx - int32_t(std::lround((c.ground->x0 - map::kX0) / kMarkCell)), y = cy - int32_t(std::lround((c.ground->y0 - map::kY0) / kMarkCell));
    if (x < 0 || y < 0 || x >= c.ground->w * n || y >= c.ground->h * n) return -1;
    return at = y % n * n + x % n, y / n * c.ground->w + x / n;
}
// How many of each kind fell there in battles that are over, and by the theatre's rules.
inline std::array<int, 4> shelledAt(const campaign::Campaign* c, int32_t cx, int32_t cy) {
    int at = 0;
    if (const int s = c ? squareOf(*c, cx, cy, at) : -1; s >= 0) if (const auto* all = c->shelledAt(s)) {
        const auto p = std::lower_bound(all->begin(), all->end(), at, [](const auto& a, int v) { return a.at < v; });
        if (p != all->end() && p->at == at) return {p->count[0], p->count[1], p->count[2], p->count[3]};
    }
    return {};
}
}  // namespace physics
