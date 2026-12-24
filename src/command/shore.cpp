// The sum for a shore: what an attack over the sea has beside one over land. The sizes are ours, and set by what staffs of 1940 to 1944 resolved and what they gave up (test_shores): none of them
// belongs to a country or a year.
#include "command.hpp"
#include <algorithm>

namespace command {
Landing shore(const Coast& c) {
    Landing l;
    l.aim = int16_t(c.aim + c.duty);
    // The first three days decide whether one stays, the month whether it was worth it.
    const int first = std::clamp(2 * log2of(c.ours, c.theirs), -400, 250), later = std::clamp(2 * log2of(c.oursLater, c.theirsLater), -400, 200);
    l.chance = int16_t((first * 2 + later) / 3);
    const int need = std::min(100, c.ships + c.air / 2), craft = std::min(100, c.craft + c.air);
    l.ships = int16_t(-(100 - need) * 4 - (100 - craft) * 25 / 10);
    // Whoever does not rule the sea is found on the way: the longer it is, the surer; whoever comes by air is not. Ruling it is worth less than not ruling it costs.
    const int way = std::clamp(40 + int(c.hours), 50, 110);
    l.sea = int16_t(c.sea >= 0 ? std::min(100, c.sea / 2) : std::max(-420, c.sea * 16 / 10 * way / 60) * (100 - c.air * 9 / 10) / 100 * (c.surprise ? 45 : 100) / 100);
    l.sky = int16_t(c.sky >= 0 ? std::min(150, c.sky / 2) : std::max(-350, int(c.sky)));
    l.food = int16_t(c.fed >= 80 ? (c.fed - 80) * 2 : -(80 - c.fed) * 4);
    l.surprise = int16_t(c.surprise ? 100 : 0);
    l.price = int16_t(-c.bare - std::max(0, c.lost - 20) / 2);
    return l;
}
Landing::What Landing::lacks() const {
    const int v[] = {chance, ships, sea, sky, food};
    int worst = 0;
    for (int i = 1; i < 5; ++i) if (v[i] < v[worst]) worst = i;
    return v[worst] >= 0 ? Worth : What(worst);
}
}  // namespace command
