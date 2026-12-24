// What was signed, and how long it holds.
#include "peace.hpp"
#include <algorithm>

namespace peace {
Treaty signedBy(const Table& t, int32_t id) {
    Treaty r;
    r.id = id, r.day = t.view.day, r.armistice = t.view.armistice, r.chair = t.chair, r.draft = t.draft;
    const int side = t.side(t.chair);
    for (auto& p : t.view.parties) {
        if (t.away & bit(p.power)) continue;
        (p.side == side ? r.first : r.second) |= bit(p.power);
        r.cost[p.power] = int16_t(std::clamp(-t.worth(p.power, t.draft), -3000, 3000));
    }
    for (auto& a : t.draft) r.lines.push_back(t.line(a));
    return r;
}
}  // namespace peace
