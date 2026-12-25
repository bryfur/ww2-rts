// What the words of the ship lists mean: for load.cpp and enroll.cpp.
#pragma once
#include "navy.hpp"
#include <algorithm>
#include <cstdio>
#include <map>
#include <string>

namespace navy {
inline Guns guns(const std::string& s) {                               // "9x283/40900"
    int n = 0, mm = 0, range = 0;
    std::sscanf(s.c_str(), "%dx%d/%d", &n, &mm, &range);
    // The usual reach of a calibre, for those that do not say: a fit through the guns that do.
    if (!range) range = mm >= 280 ? 24000 : mm >= 200 ? 28000 : mm >= 145 ? 21500 : mm >= 119 ? 16500 : mm >= 99 ? 15000 : mm >= 70 ? 12000 : 7000;
    return {int16_t(n), int16_t(mm), range};
}
inline Kind kindOf(const std::string& k) {
    static const std::map<std::string, Kind> names = {{"battleship", Kind::Battleship}, {"battlecruiser", Kind::Battleship}, {"aircraft carrier", Kind::Carrier}, {"escort carrier", Kind::Carrier}, {"seaplane carrier", Kind::Auxiliary},
        {"heavy cruiser", Kind::Cruiser}, {"light cruiser", Kind::Cruiser}, {"cruiser", Kind::Cruiser}, {"armoured cruiser", Kind::Cruiser}, {"minelaying cruiser", Kind::Minelayer}, {"coastal defence ship", Kind::CoastShip},
        {"destroyer", Kind::Destroyer}, {"escort destroyer", Kind::Destroyer}, {"torpedo boat", Kind::TorpedoBoat}, {"submarine", Kind::Submarine}, {"motor torpedo boat", Kind::FastBoat}, {"motor gunboat", Kind::FastBoat},
        {"escort", Kind::Escort}, {"sloop", Kind::Escort}, {"corvette", Kind::Escort}, {"patrol vessel", Kind::Escort}, {"minesweeper", Kind::Minesweeper}, {"motor minesweeper", Kind::Minesweeper}, {"minesweeping trawler", Kind::Minesweeper}, {"minelayer", Kind::Minelayer},
        {"escort ship", Kind::Escort}, {"submarine chaser", Kind::Escort}, {"anti-submarine trawler", Kind::Escort},
        {"gunboat", Kind::Gunboat}, {"river monitor", Kind::Gunboat}, {"river gunboat", Kind::Gunboat}, {"monitor", Kind::Gunboat}, {"merchant", Kind::Merchant}};
    auto it = names.find(k);
    return it == names.end() ? Kind::Auxiliary : it->second;
}
inline const char* usual(Kind k) {                                     // the row of classes.tsv for a kind
    static const char* w[] = {"battleship", "aircraft carrier", "light cruiser", "destroyer", "torpedo boat", "submarine", "motor torpedo boat", "escort", "minesweeper", "minelayer", "gunboat", "coastal defence ship", "auxiliary", "merchant"};
    return w[std::min(int(k), 13)];
}
inline uint32_t mix(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }
}  // namespace navy
