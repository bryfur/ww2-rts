// The ground of a country's counters, 0xAABBGGRR: divisions, companies and ships alike. After the cloth its army wore, or its flag where that says nothing. [ours]
#pragma once
#include "kin.hpp"
#include <cstdint>
#include <string>

namespace app {
inline uint32_t clothOf(const std::string& country) {
    static const struct { const char* name; uint32_t colour; } known[] = {
        {"Germany", 0xff4b5548u}, {"Poland", 0xff2d24b8u}, {"Soviet Union", 0xff24247au}, {"France", 0xff8a4a2cu}, {"United Kingdom", 0xff3f6c8cu},
        {"Italy", 0xff4a6e3au}, {"Spain", 0xff2b78a8u}, {"Slovakia", 0xff7a6a50u}};
    for (auto& k : known) if (country == k.name) return k.colour;
    if (const kin::Of* o = kin::find(country)) { auto dark = [&](int s) { return (o->colour >> s & 255) * 5 / 9; }; return 0xff000000u | dark(0) << 16 | dark(8) << 8 | dark(16); }        // its colour on the map, as cloth
    return 0xff5e6468u;
}
}  // namespace app
