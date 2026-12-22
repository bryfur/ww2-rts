// Which model of the file from Blender a weapon or vehicle of the orders of battle has: data/units/looks.tsv.
// The enum Model stays what the shapes built in C++ can show; there are many more things in the pack.
#pragma once
#include <cstdint>
#include <string>

namespace units {
// 0: none of its own. `nation`: as the map calls it; empty: any.
uint16_t lookOf(const std::string& name, const std::string& nation);
const std::string& lookName(uint16_t look);             // the model's name in the pack
int looks();                                            // one more than the highest
}  // namespace units
