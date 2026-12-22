// Which model of the file from Blender a weapon or vehicle of the orders of battle has: data/units/looks.tsv.
// The enum Model stays what the shapes built in C++ can show; there are many more things in the pack.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace units {
// 0: none of its own. `nation`: as the map calls it; empty: any. `day`: since 1 September 1939, below 0 before it: a line may hold
// from one day until another.
uint16_t lookOf(const std::string& name, const std::string& nation, int day = 0);
int looksAge(int day);                                  // changes with every day on which another line may hold
int dayOf(const std::string& date);                     // "1940-05-01": days since 1 September 1939
const std::string& lookName(uint16_t look);             // the model's name in the pack
int looks();                                            // one more than the highest
// The names of movements asked for so far: packed.hpp, actOf().
std::vector<std::string>& actNames();

}  // namespace units
