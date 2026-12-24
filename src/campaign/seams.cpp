// Where the lands meet. Staffs, governments and generals ask many times an hour which squares lie at somebody else's, and how much of whose land who holds; most hours nothing of it changes.
// So it is worked out once and mended by the row. Whoever goes over `cells` sees them in the order in which he would have met them going over all land.
#include "campaign.hpp"
#include <cstring>

namespace campaign {
const Campaign::Seams& Campaign::seams() const {
    Seams& s = seams_;
    const Ground& g = *ground;
    const size_t w = size_t(g.w), n = g.size();
    const bool fresh = s.of != &g || s.owner.size() != n;
    if (fresh) {
        s = {}, s.of = &g, s.owner.assign(n, 0), s.law.assign(n, 0), s.row.resize(size_t(g.h)), s.count.assign(size_t(kHolders) * kHolders, 0), s.steep.assign(kHolders, 0);
        for (int c : g.landCells) {
            ++s.count[0], s.steep[0] += g.land[size_t(c)] == uint8_t(Land::Mountain);
            for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && !g.land[size_t(q)]) { s.shores.push_back(c); break; }
        }
    }
    std::vector<int> changed;
    for (int r = 0; r < g.h; ++r) {
        const size_t from = size_t(r) * w;
        const bool other = std::memcmp(&owner[from], &s.owner[from], w) != 0;
        if (!other && !std::memcmp(&law[from], &s.law[from], w)) continue;
        if (other) changed.push_back(r);
        for (size_t c = from; c < from + w; ++c) if (g.land[c] && (owner[c] != s.owner[c] || law[c] != s.law[c])) {
            --s.count[size_t(s.law[c]) * kHolders + s.owner[c]], ++s.count[size_t(law[c]) * kHolders + owner[c]];
            if (g.land[c] == uint8_t(Land::Mountain)) --s.steep[s.owner[c]], ++s.steep[owner[c]];
        }
        std::memcpy(&s.owner[from], &owner[from], w), std::memcpy(&s.law[from], &law[from], w);
    }
    if (changed.empty()) return s;
    int done = -1;
    for (int r : changed) for (int y = std::max({0, r - 1, done + 1}); y <= std::min(g.h - 1, r + 1); ++y) {
        done = y;
        auto& l = s.row[size_t(y)];
        l.clear();
        for (int c = y * g.w; c < (y + 1) * g.w; ++c) if (g.land[size_t(c)]) for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && owner[size_t(q)] != owner[size_t(c)]) { l.push_back(c); break; }
    }
    s.cells.clear();
    for (auto& l : s.row) s.cells.insert(s.cells.end(), l.begin(), l.end());
    return s;
}
}  // namespace campaign
