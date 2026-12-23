// A kind of division that the player draws up himself. It is put together out of what his country has: battalions and batteries as they stand in its own divisions
// (data/oob/company_layout.tsv, company_types.tsv), so that every company of it is one the battle knows, and every gun one that the works make.
// What comes out is a campaign::Design; Campaign::draw() makes a Type of the war, a pattern of the economy and a layout of companies of it.
#pragma once
#include "campaign.hpp"
#include <array>
#include <map>

namespace design {
enum Arm : int { Foot, Wheels, Armour, Light, Heavy, AntiTank, AntiAir, Engineers, Scouts, kArms };       // battalions; batteries of field guns and of heavy ones; companies
using Count = std::array<int, kArms>;
struct Kind { std::string branch; int men = 0, horses = 0, lorries = 0, guns = 0, mm = 0, march = 0; int need[nation::kKinds] = {}; };        // a company with all that belongs to it
struct Block { std::vector<campaign::Design::Row> rows, loose; int of = 0, type = -1; };       // so many battalions (or batteries, companies) of a division of that type of the war; loose: what its regiments have for themselves
struct Yard {                                                   // what a country can build a division of, today
    uint8_t nation = 0;
    int day = 0;
    std::map<std::string, Kind> kinds;
    std::map<std::string, std::vector<campaign::Design::Row>> rows;             // [Type::id]
    Block block[2][kArms];                                      // of divisions on foot, and of those on wheels
    explicit operator bool() const { return nation != 0; }
};
bool open(const std::string& oob, const campaign::Campaign& c, uint8_t nation, Yard& y, std::string& error);
int typeOf(const campaign::Campaign& c, const campaign::Country& k, int what, int day);           // the type of the war that a new division of the economy's kind `what` is; -1
Count count(const Yard& y, const campaign::Campaign& c, int type);              // what one of that type has
Count count(const Yard& y, const campaign::Design& d);
Count most(const Yard& y);                                      // the bounds: nothing of what the country does not have
campaign::Design draw(const Yard& y, const campaign::Campaign& c, int type, const Count& n, const std::string& name);         // from that type, with these numbers in place of its own
std::string wrong(const Count& n);                              // why it is no division; "" if it is one
}  // namespace design
