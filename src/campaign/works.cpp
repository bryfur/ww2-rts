// Works of the war that are not as they were built: broken by shells, blown up, worn, or with their wire cut. A battle by companies has those on its ground, Battle::bunkers, and gives
// them back when it is over; the next one there begins with them as they are. Nobody repairs them yet, and a fight that the theatre decides by itself does not know of them.
// Which there are is data/map/forts.tsv, by the year they were built: battlefield.cpp.
#include "campaign.hpp"
#include "sim/sim.hpp"
#include <algorithm>

namespace campaign {
const Campaign::Worn* Campaign::wornAt(uint64_t id) const {
    const auto it = std::lower_bound(worn.begin(), worn.end(), id, [](const Worn& a, uint64_t b) { return a.id < b; });
    return it != worn.end() && it->id == id ? &*it : nullptr;
}

// From a battle. What was built there by hand, for that battle alone, is not the war's. Where a work stands is in its number: a crew among forts may have had it elsewhere, casemates().
void Campaign::wear(const std::vector<sim::Bunker>& from) {
    for (const sim::Bunker& b : from) {
        if (sim::byHand(b.id) || (!b.gone() && b.stands >= b.built && b.wire >= 1000 && !b.mines)) continue;
        Worn n{b.id, int32_t(uint32_t(b.id >> 32)), int32_t(uint32_t(b.id)), b.since, b.stands, b.wire, b.mines, uint8_t(!b.gone() ? Worn::Used : b.state == sim::Bunker::Blown ? Worn::Blown : Worn::Broken)};
        const auto it = std::lower_bound(worn.begin(), worn.end(), b.id, [](const Worn& a, uint64_t i) { return a.id < i; });
        if (it == worn.end() || it->id != b.id) worn.insert(it, n);
        else if (!it->gone()) *it = n;
    }
}
}  // namespace campaign
