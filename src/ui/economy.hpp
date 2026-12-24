// What the four menus of the economy share: Production, Recruitment, Supply, Trade (economy.cpp).
#pragma once
#include "app/paper.hpp"
#include "ui.hpp"

namespace ui {
using Signs = std::vector<app::Paper::Sign>;
std::string about(int64_t n);                                   // as a staff would say it: 8,300; 41,000
std::string millions(int64_t n);                                // the same, from a million on "4.5 million"
std::string tonnes(int64_t kg);                                 // 1.5 million; 461,000; 6,800; 340
// The month in which less than a week of it will be left, -1: in none of them. One rule for Supply and Trade. Coal, ore and steel are used as they come, and their heaps are always small by
// spring: they count only for whoever buys them.
inline bool flows(nation::Mat m) { return m == nation::Coal || m == nation::Ore || m == nation::Steel; }        // used as it comes: its heap is never large, and it is "down to a week's worth", not gone
int runsOut(const nation::Month& last, const std::vector<nation::Month>& course, nation::Mat m);
int64_t nice(double v);                                         // 1, 2, 5, 10, 20 ...: the size of an order
Signs costs(const std::string& takes);                          // nation::takes() in small red signs
float signs(Paint&, const Signs&, float x, float y, float wide, bool draw, float mx, float my, std::string* hint);          // desk.cpp

// The sorts of what the works make, as he looks at them. shop: whose steel; whole: they are all that shop makes, so there is nothing to shift within it; aim: the line of kGains
// (economy.cpp); one: a line of its own begins above it.
struct Sort { const char* name; nation::Kind a, b; nation::Shop shop; bool whole; int aim; bool order, apart; const char* steel; };
constexpr int kShellSort = 10, kShipSort = 11;
extern const Sort kSorts[];
constexpr int kSortCount = 12;
extern const char* const kShopId[nation::kShops];
extern const char* const kShopName[nation::kShops];             // "Tank factories"
inline bool of(const Sort& s, int kind) { return kind >= s.a && kind <= s.b; }

int64_t harvest(const nation::Economy& e, const std::vector<nation::Month>& course);          // of a year, kilograms: it comes in within a few weeks
int breadAhead(const app::Game& g, const campaign::Country& k, int& year);        // how bread will stand before the next harvest is in, thousandths
}  // namespace ui
