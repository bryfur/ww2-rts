// The monthly report in plain words: what was made, what held it back, what it cost, and whose work and property it
// rested on.
#include "nation/nation.hpp"
#include <algorithm>
#include <cstdio>
#include <map>

namespace nation {
namespace {
const char* const kMonth[13] = {"", "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
std::string number(int64_t v) {                 // 1234567 as 1,234,567
    std::string s = std::to_string(v < 0 ? -v : v);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return v < 0 ? "-" + s : s;
}
std::string kt(int64_t kg, int digits = 0) {
    char b[48];
    if (digits) { std::snprintf(b, sizeof b, "%.*f", digits, double(kg) / 1e6); return b; }
    return number((kg + 500000) / 1000000);
}
std::string percent(int64_t thousandths) { return std::to_string((thousandths + 5) / 10) + " per cent"; }
std::string million(int64_t n) { char b[32]; std::snprintf(b, sizeof b, "%.1f million", double(n) / 1e6); return b; }
template <class T> int64_t total(const T* v, int n) { int64_t s = 0; for (int i = 0; i < n; ++i) s += v[i]; return s; }
}  // namespace

std::vector<std::string> Economy::report(const Month& m) const {
    const Data& D = *data;
    std::vector<std::string> out;
    auto say = [&](std::string s) { out.push_back(std::move(s)); };
    const int year = 1939 + (m.month + 8) / 12, mon = (m.month + 8) % 12 + 1;
    const Month* before = m.month > 0 && size_t(m.month) <= months_.size() ? &months_[size_t(m.month) - 1] : nullptr;
    auto change = [&](int64_t now, int64_t then) -> std::string {
        if (!before || then <= 0) return "";
        int64_t c = (now - then) * 100 / then;
        return c == 0 ? " (as last month)" : " (" + std::string(c > 0 ? "+" : "") + std::to_string(c) + " per cent)";
    };

    say(std::string(kMonth[mon]) + " " + std::to_string(year));
    say("Steel: " + kt(m.made[Steel]) + " thousand tonnes" + change(m.made[Steel], before ? before->made[Steel] : 0) + ". Held back by " + kLimitName[m.tightestPlant(Steelworks)]
        + ". Coal " + kt(m.made[Coal]) + ", ore in stock for " + std::to_string(m.used[Ore] ? m.stock[Ore] * m.days / m.used[Ore] : 0) + " days.");
    {
        std::string s = "It went to:";
        for (int u = 0; u < kUses; ++u) s += std::string(u ? ", " : " ") + kUseName[u] + " " + kt(m.steelTo[u]);
        say(s + ".");
    }
    say("Ammunition: " + kt(total(m.shells, kShells)) + " thousand tonnes made, " + kt(total(m.fired, kShells)) + " sent to the fronts, " + kt(total(m.shellStock, kShells)) + " in store. Held back by " + kLimitName[m.tightest(AmmoShop)] + ".");

    {                                                           // a store full of the wrong shells helps nobody
        std::string s;
        for (int c = 0; c < kShells; ++c) if (m.shellsAsked[c] > 0 && m.fired[c] * 100 < m.shellsAsked[c] * 95)
            s += (s.empty() ? "" : "; ") + std::string(kShellName[c]) + ": asked " + kt(m.shellsAsked[c], 1) + ", sent " + kt(m.fired[c], 1) + ", in store " + kt(m.shellStock[c], 1);
        if (!s.empty()) say("The fronts are short of shells, in thousand tonnes. " + s + ".");
    }

    std::map<int, std::pair<int64_t, int64_t>> kinds;           // built and lost, by kind
    for (size_t i = 0; i < D.designs.size(); ++i) kinds[D.designs[i].kind].first += m.built[i], kinds[D.designs[i].kind].second += m.lost[i];
    auto group = [&](int a, int b) { int64_t n = 0, l = 0; for (int k = a; k <= b; ++k) n += kinds[k].first, l += kinds[k].second; return std::pair{n / 1000, l / 1000}; };
    auto tanks = group(LightTank, TankHunter), planes = group(Fighter, OtherPlane), lorries = group(Truck, Truck), guns = group(InfantryGun, SiegeGun), flak = group(FlakLight, FlakHeavy);
    say("Built (lost): tanks and assault guns " + number(tanks.first) + " (" + number(tanks.second) + "), guns " + number(guns.first) + " (" + number(guns.second) + "), anti-aircraft guns " + number(flak.first)
        + ", lorries " + number(lorries.first) + " (" + number(lorries.second) + "), aircraft " + number(planes.first) + " (" + number(planes.second) + "), U-boats " + number((kinds[Submarine].first + 500) / 1000)
        + ", locomotives " + number(kinds[Locomotive].first / 1000) + ", goods wagons " + number(kinds[Wagon].first / 1000) + ".");
    {
        std::string s;
        for (int h : {GunShop, TankShop, TruckShop, PlaneShop, Shipyard, RailShop}) if (m.tightest(Shop(h)) != ByFloor && m.tightest(Shop(h)) != ByOrders)
            s += (s.empty() ? "" : "; ") + std::string(kShopName[h]) + " by " + kLimitName[m.tightest(Shop(h))];
        if (!s.empty()) say("Held back by more than factory floor: " + s + ".");
    }
    {
        std::string s = "Fuel, thousand tonnes made, bought or taken, used, left:";
        for (int k = Avgas; k <= FuelOil; ++k) s += std::string(k > Avgas ? "; " : " ") + kMatName[k] + " " + kt(m.made[k]) + ", " + kt(m.imported[k]) + ", " + kt(m.used[k]) + ", " + kt(m.stock[k]);
        say(s + ".");
        int64_t asked = m.fuelAsked[1][ClaimArmy], got = m.fuel[1][ClaimArmy];
        if (asked > 0 && got * 100 < asked * 95) say("The army asked for " + kt(asked) + " thousand tonnes of petrol and got " + kt(got) + ".");
        if (int64_t a = m.fuelAsked[0][ClaimAir], g = m.fuel[0][ClaimAir]; a > 0 && g * 100 < a * 95) say("The air force asked for " + kt(a) + " thousand tonnes of aviation spirit and got " + kt(g) + ".");
    }
    say("Copper in store " + kt(m.stock[Copper], 1) + " thousand tonnes, rubber " + kt(m.stock[Rubber], 1) + ", aluminium " + kt(m.stock[Aluminium], 1) + ".");
    say("Railway: " + number(m.railDone) + " thousand wagon loads carried of " + number(m.railWant) + " wanted.");
    say("Army " + million(m.service[Army]) + ", air force " + million(m.service[Air]) + ", navy " + million(m.service[Navy]) + "; " + number(m.divisions) + " divisions, " + number(m.forming) + " forming. Called up "
        + number(m.called) + (m.weak ? " (" + number(m.weak) + " of them under 19 or over 40, half of whom cannot go to the front)" : "") + ", killed or missing " + number(m.dead) + ", wounded " + number(m.hurt) + ".");
    say("The field army has " + percent(m.manned) + " of its men and " + percent(m.armed) + " of its weapons and vehicles, and got " + percent(m.supplied) + " of the shells and fuel it asked for. It is worth "
        + number(m.power) + " full divisions." + (m.waiting ? " " + number(m.waiting) + " divisions are trained and wait for weapons." : ""));
    if (m.lacking > 0) say(number(m.replaced) + " replacements went to the fronts; the field army is still " + number(m.lacking) + " men short.");
    if (m.machines < 900) say("Industry got " + percent(m.machines) + " of the machines, tools and repairs it needs: the works are wearing out.");
    if (m.stores < 900) say("The forces and the weapon works got " + percent(m.stores) + " of the radios, optics, bearings, clothing and spare parts they need.");
    // Rations of a normal consumer in the first two years of the war: DHM. Later cuts follow the grain in this run.
    say("A normal consumer's weekly ration: about " + number(2250 * m.ration / 1000 / 50 * 50) + " g of bread and " + number(500 * m.ration / 1000 / 25 * 25) + " g of meat. Civilian life stands at " + percent(m.comfort) + " of 1938.");
    const int64_t german = total(m.men, kPools) + total(m.women, kPools), foreign = total(m.foreign, kPools);
    say("At work: " + million(german) + " Germans and " + million(foreign) + " foreign workers and prisoners of war, most of the foreigners by force. Of every hundred workers in the metal industries "
        + std::to_string(m.foreign[Arms] * 100 / std::max<int64_t>(1, m.men[Arms] + m.women[Arms] + m.foreign[Arms])) + " were foreign, on farms " + std::to_string(m.foreign[Farm] * 100 / std::max<int64_t>(1, m.men[Farm] + m.women[Farm] + m.foreign[Farm]))
        + ". The total follows the historical figures; how they divide between trades is our estimate.");
    // What was done is told by the calendar of the real war, whatever this one has become.
    bool told = false;
    for (auto& f : D.facts) if (f.month == m.month && f.month < monthOf(day_)) {
        if (!told) told = true, say("From the record of the war as it was:");
        say(f.text + " [" + f.source + "]");
    }
    return out;
}

}  // namespace nation
