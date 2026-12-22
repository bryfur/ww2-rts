// Which model of the file from Blender a weapon or vehicle of the orders of battle has: data/units/looks.tsv.
// The enum Model stays what the shapes built in C++ can show; there are many more things in the pack.
#pragma once
#include "calendar.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace units {
// 0: none of its own. `nation`: as the map calls it; empty: any. `day`: of the calendar: a line may hold
// from one day until another.
constexpr int kWarDay = calendar::dayOf(1939, 9, 1);
uint16_t lookOf(const std::string& name, const std::string& nation, int day = kWarDay);
// Which looks the file of models has, by number. From then on lookOf passes over lines without a model, to the next that fits.
void looksMade(std::vector<bool> there);
// A model by its own name in the pack: its look and how long it is. Set by packed.cpp; empty where nothing is drawn.
extern bool (*wagonNamed)(const std::string& name, uint16_t& look, float& length);
int looksAge(int day);                                  // changes with every day on which another line may hold
int dayOf(const std::string& date);                     // "1940-05-01": a day of the calendar; one that is no date is said, and taken for the first of the war
const std::string& lookName(uint16_t look);             // the model's name in the pack
int looks();                                            // one more than the highest
// All that the table has for one country and day, each look once, in the order of its lines; to look at them.
std::vector<uint16_t> looksOf(const std::string& nation, int day);
// The names of movements asked for so far: packed.hpp, actOf().
std::vector<std::string>& actNames();

}  // namespace units
