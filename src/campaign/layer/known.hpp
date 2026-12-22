// What the player may know of the war, for everything that draws or tells it.
#pragma once
#include "campaign/campaign.hpp"
#include <algorithm>
#include <string>

namespace campaign {
// An enemy, or a country whose declaration of war against us is still to come: its army is not ours to count.
inline bool hostile(const Campaign& c, uint8_t me, uint8_t n) {
    if (c.enemies(me, n)) return true;
    for (auto& t : c.timeline) if (!t.done && (t.what == Turn::War || t.what == Turn::Enter) && ((t.nation == n && t.against == me) || (t.nation == me && t.against == n))) return true;
    return false;
}
// Our report of a hostile division, or null.
inline const Report* reportOf(const Campaign& c, uint8_t me, int unit) {
    auto& k = c.known[me];
    return size_t(unit) < k.size() && k[size_t(unit)].cell >= 0 ? &k[size_t(unit)] : nullptr;
}
constexpr int kFresh = 3, kStale = 9;                          // hours: how long a report tells what a division is doing, and where it is
inline float sizeReported(const Report& r) { return std::clamp(float(r.power) / 280, 0.1f, 1.0f); }      // against a full German infantry division
}  // namespace campaign
