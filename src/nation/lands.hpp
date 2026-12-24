// Books for everybody, by one rule: out of a row of data/countries/lands_economy.tsv, what stands in the tables lands_*.tsv beside it and the divisions that a country has on the chart it makes the same tables that the
// six great ones have in folders of their own, for any day. docs/accounts.md, "Everybody". Nothing here knows a country by its name.
#pragma once
#include "nation/nation.hpp"

namespace nation {
struct LandKind {                               // a kind of division as it stands on the chart (campaign::Type)
    std::string id, name;
    int men = 0, horses = 0, trucks = 0, tanks = 0, guns = 0, antiTank = 0, battalions = 0;
    int sort = 0;                               // campaign::Type::Kind: infantry, cavalry, mountain, motor, panzer, fortress
    bool local = false;                         // men of the district: nobody raises them anew
    int there = 0;                              // how many there are
};
struct LandForces {
    std::vector<LandKind> kinds;
    int planes[5] = {};                         // campaign::Role: fighters, bombers, dive bombers, reconnaissance, transport
    int64_t men = 0;                            // under arms on that day, on the chart
    std::vector<std::string> gone;              // countries of the chart that are none on that day: nobody buys there
    bool war = false;                           // it is at war on that day: its books begin mobilised
};
struct LandRegion { std::string id; std::vector<std::pair<double, double>> towns; };
struct LandBook {
    Shelf shelf;                                // the tables, for load()
    std::vector<int> kind;                      // [LandForces::kinds]: the type of the books it counts as, -1
    std::vector<LandRegion> regions;            // by its towns; none: whoever makes them takes its capital
};
bool hasLand(const std::string& countries, const std::string& nation, std::string* id = nullptr);      // is there a row for it? countries: data/countries
bool makeLand(const std::string& countries, const std::string& nation, int day, const LandForces& f, LandBook& out, std::string& error);

// What could be bought, and from whom: data/countries/lands_sellers.tsv.
struct Seller { std::string design, name, nation, note; Kind kind = Rifle; bool shells = false; double price = 0; int first = 0, month = 0, from = 0, until = 0; };       // price: thousands of Reichsmark, a piece or a tonne of shells; first: months
const std::vector<Seller>& sellers(const std::string& countries);
}  // namespace nation
