// A land under foreign troops. Resistance grows out of what this occupier did there and out of hope, and falls when hope does; nothing an occupier orders lowers it at once, and no reprisal ever does.
// docs/peace.md, section 4
#include "peace.hpp"
#include <algorithm>

namespace peace {
int outrage(const Data& d, int by, int of, int days) {
    int s = 0;
    bool any = false;
    for (auto& x : d.deeds) if (x.by == by && x.of == of) { any = true; if (x.after <= days) s += x.points; }
    return any ? std::min(s, 700) : 60;
}
void day(Hold& h, const Around& a, const Data& d, int today) {
    const int days = today - h.since;
    static const int rules[] = {0, 40, -60, 60};                // a commissioner of the enemy's; its own mayors and police, who know everybody; men who are taken for traitors
    const int near = a.front < 150 ? 200 : a.front < 400 ? 120 : a.front < 800 ? 60 : 0;
    h.hope = int16_t(std::clamp(near + std::clamp<int>(a.odds, -150, 150) / 2 + (a.voice ? 40 : 0), 0, 300));
    const int to = std::clamp(outrage(d, h.by, h.of, days) + rules[int(h.rule)] + h.hope, 0, 1000);
    // It takes weeks until people have found each other, and months until they have weapons.
    const int step = (to - h.anger) / 80;
    h.anger = int16_t(std::clamp(h.anger + (step ? step : to > h.anger ? 1 : to < h.anger ? -1 : 0), 0, 1000));
    // Quiet, one division for eight million; in revolt, one for every million.
    h.need = int16_t(std::min<int64_t>(3000, int64_t(a.people) * 10 / (8000 - 7 * h.anger)));
    h.there = a.there;
    const int enough = h.need ? std::min(1000, a.there * 1000 / h.need) : 1000;
    h.order = int16_t(h.order + (enough - h.order) / 6 + (enough > h.order ? 1 : enough < h.order ? -1 : 0));
    h.order = std::clamp<int16_t>(h.order, 0, 1000);
    h.trains = int16_t(1000 - h.anger * (1400 - h.order) / 1400 * 6 / 10);
    h.works = int16_t(1000 - h.anger / 2 - (h.rule == Hold::Army ? 60 : h.rule == Hold::Offices ? 0 : 40));
}
int blows(const Hold& h) { return h.anger * (1300 - h.order) / 6; }
const char* words(Hold::Rule r) { static const char* const w[] = {"a military administration", "a civil commissioner", "its own offices, watched by us", "a government of our choice"}; return w[int(r)]; }
const char* mood(const Hold& h) { const int bad = h.anger * (1500 - h.order) / 1000; return bad < 60 ? "quiet" : bad < 170 ? "uneasy" : bad < 420 ? "unsafe" : "in revolt"; }
}  // namespace peace
