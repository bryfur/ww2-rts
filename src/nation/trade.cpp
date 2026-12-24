// What Germany buys abroad before the war, and with what. Two purses: free currency, which buys anywhere and is always short, and clearing,
// where goods are paid with goods, land by land. What stood in the way of armament until the war was the first more than money or men.
// How large the first is, is known only as "6 to 7 per cent of the trade" (FRUS35); how the wants divide between the two is ours.
#include "nation/nation.hpp"
#include <algorithm>
#include <numeric>

namespace nation {
const char* const kAbroadName[kAbroad] = {"Food and fodder", "Cotton, wool, hides and timber", "Iron ore", "Oil", "Copper and other metals", "Rubber", "Everything else", "Weapons"};
namespace {
int64_t mul(int64_t a, int64_t b, int64_t c) { return c == 0 ? 0 : int64_t(static_cast<__int128>(a) * b / c); }
int64_t part(int64_t a, int64_t thousandths) { return mul(a, thousandths, 1000); }
Abroad classOf(Mat m) { return m == Grain ? FromFood : m >= Avgas && m <= FuelOil ? FromOil : m == Ore ? FromOre : m == Rubber ? FromRubber : FromMetals; }

// A purse is spent by the plan's shares; what one want does not take goes round again. Returns what is left.
int64_t spend(int64_t pot, const int64_t (&want)[kAbroad], const int (&share)[kAbroad], int64_t (&got)[kAbroad]) {
    std::fill(std::begin(got), std::end(got), 0);
    for (int round = 0; round < 8 && pot > 0; ++round) {
        int64_t w = 0;
        const int64_t have = pot;
        for (int k = 0; k < kAbroad; ++k) if (got[k] < want[k]) w += std::max(1, share[k]);
        if (w == 0) break;
        for (int k = 0; k < kAbroad; ++k) if (got[k] < want[k]) {
            const int64_t n = std::min(want[k] - got[k], mul(have, std::max(1, share[k]), w));
            got[k] += n, pot -= n;
        }
    }
    return pot;
}
}  // namespace

// What a month's deliveries on the open routes would cost, by want and purse, thousands of Reichsmark; and everything the rules do not follow one by one.
void Economy::wishes(int64_t (&want)[kAbroad][kPurses]) const {
    const Data& D = *data;
    const Date date = dateOf(day_);
    const int month = monthOf(day_);
    for (auto& w : want) w[Free] = w[Clearing] = 0;
    auto add = [&](Abroad k, int64_t n, int64_t free) { want[k][Free] += part(n, free), want[k][Clearing] += n - part(n, free); };
    for (size_t i = 0; i < D.routes.size(); ++i) if (running(int(i))) {
        auto& r = D.routes[i];
        if (r.month[date.month - 1] < 0) continue;              // that is sold: tradeMonth()
        if (r.design >= 0) { add(FromArms, mul(part(r.month[date.month - 1], r.scale.at.empty() ? 1000 : r.scale(month)), r.price, 1000000), r.free); continue; }      // thousandths of a piece
        add(classOf(r.mat), mul(part(part(r.month[date.month - 1], ordered(r.mat)), r.scale.at.empty() ? 1000 : r.scale(month)), r.price, 1000000), r.free);     // kg by RM a tonne: thousands
    }
    // Who has work again buys, and works that run need metals and fibres.
    const int64_t trade = peace_.people + mul(D.get("abroad_grows"), std::max<int64_t>(0, D.get("idle") - peace_.idle), std::max<int64_t>(1, D.get("idle")));
    add(FromMetals, part(D.get("abroad_metals"), trade), D.get("free_metals"));
    // Fat, meat, fruit, coffee and tobacco; more when the bread at home runs short, for the shops must show something.
    add(FromFood, part(part(D.get("abroad_food"), trade), 1000 + 2 * std::max(0, 1000 - ration_)), D.get("free_food"));
    add(FromFibres, part(D.get("abroad_fibres"), trade), D.get("free_fibres")), add(FromRest, part(D.get("abroad_rest"), trade), D.get("free_rest"));
}

void Economy::tradeMonth(int month) {
    const Data& D = *data;
    auto& p = peace_;
    // Exports follow the markets of the world, the steel given to them, what was brought in to make them of, and prices.
    int64_t earned = part(part(D.exports(month), paid_), 700 + met(FromFibres) * 2 / 10 + met(FromRest) / 10);
    earned = part(earned, std::clamp<int64_t>(1000 - (p.prices - 1000) / 2, 500, 1050));
    // A money that is dearer than history's sells less abroad, and whoever has it takes it out of the country before it falls; a cheaper one brings
    // both back, and at home everything from abroad costs more. The measures are ours.
    const int64_t dearer1 = dear() - 1000, flight = dearer1 ? mul(D.get("flight"), std::clamp<int64_t>(dearer1, -500, 500), 1000) : 0;
    earned = part(earned, 1000 - std::clamp<int64_t>(dearer1, -500, 500) / 2);
    if (dearer1 < 0) p.prices -= dearer1 / 40;
    // Free currency is paid in few countries, and most of them have goods enough of their own: whoever wants more of it sells below his cost.
    const int64_t usual = D.get("export_free"), lost = part(part(earned, std::max<int64_t>(0, policy.dollars - usual)), D.get("export_dumped"));
    int64_t free = part(earned, policy.dollars);
    earned -= std::min(lost, earned - free);
    // What is sold by contract, piece by piece out of the stores, on top of the goods that no book here follows.
    for (size_t i = 0; i < D.routes.size(); ++i) if (const Route& r = D.routes[i]; running(int(i)) && r.price > 0) if (const int64_t n = sold(i); n > 0) {
        const int64_t rm = mul(n, r.price, 1000000);
        earned += rm, free += part(rm, r.free);
    }

    wishes(p.want);
    int64_t want[kAbroad], got[kAbroad], more[kAbroad] = {};
    // First free currency for what cannot be had without it.
    for (int k = 0; k < kAbroad; ++k) want[k] = p.want[k][Free];
    int64_t pot = std::max<int64_t>(0, free + D.invisiblesFree(month) + p.exchange - D.get("exchange_kept"));
    int64_t left = spend(pot, want, policy.abroad, got);
    for (int k = 0; k < kAbroad; ++k) p.spent[k][Free] = got[k];
    // Then goods against goods: what these lands sell, and in place of what was not to be had elsewhere, dearer and not of the same kind (the
    // New Plan of 1934: Balkan wheat and Turkish tobacco for American). Ours, by want.
    static const char* const swap[kAbroad] = {"swap_food", "swap_fibres", "swap_ore", "swap_oil", "swap_metals", "swap_rubber", "swap_rest", "swap_rest"};
    const int64_t dearer = D.get("swap_dearer");
    for (int k = 0; k < kAbroad; ++k) more[k] = part(p.want[k][Free] - p.spent[k][Free], D.get(swap[k])), want[k] = p.want[k][Clearing] + part(more[k], dearer);
    pot = std::max<int64_t>(0, earned - free + D.invisibles(month) + p.clearing);
    int64_t rest = spend(pot, want, policy.abroad, got), sent = pot - rest;
    if (left > 0 && rest == 0) {                                // gold buys everywhere
        int64_t open[kAbroad], extra[kAbroad];
        for (int k = 0; k < kAbroad; ++k) open[k] = want[k] - got[k];
        const int64_t after = spend(left, open, policy.abroad, extra);
        for (int k = 0; k < kAbroad; ++k) got[k] += extra[k];
        left = after;
    }
    // What is still left buys for the stores: up to half as much again (or what the row stores_bought says) of what cannot be had in clearing.
    int64_t store[kAbroad] = {}, stored[kAbroad];
    for (int k : {FromOre, FromOil, FromMetals, FromRubber}) store[k] = left > 0 ? part(p.want[k][Free], D.get("stores_bought", 500)) : 0;
    left = spend(left, store, policy.abroad, stored);
    for (int k = 0; k < kAbroad; ++k) {
        p.spent[k][Clearing] = got[k];
        const int64_t filled = want[k] ? mul(1000, got[k], want[k]) : 1000;
        p.got[k][Clearing] = filled;
        p.got[k][Free] = p.want[k][Free] ? mul(1000, p.spent[k][Free] + part(more[k], filled), p.want[k][Free]) : 1000;
    }
    for (int k = 0; k < kAbroad; ++k) if (stored[k]) p.spent[k][Free] += stored[k], p.got[k][Free] += mul(1000, stored[k], p.want[k][Free]);
    p.earned = earned, p.freeEarned = free;
    p.exchange = std::max<int64_t>(0, std::min(p.exchange + free + D.invisiblesFree(month), D.get("exchange_kept")) + left - flight);
    p.clearing = p.clearing + earned - free + D.invisibles(month) - sent;
}

// What a country sells it has: of every contract as much as the stores hold two months of. Ours.
int64_t Economy::sold(size_t i) const {
    const Route& r = data->routes[i];
    const int64_t want = -part(r.month[dateOf(day_).month - 1], r.scale.at.empty() ? 1000 : r.scale(monthOf(day_)));
    if (want <= 0) return 0;
    const int64_t n = part(want, flow_[i] >= 0 ? flow_[i] : 1000);
    return std::min(n, std::max<int64_t>(0, r.design >= 0 ? depot_[size_t(r.design)] : stock_[r.mat]) / 2);
}

int64_t Economy::met(Abroad k) const {
    const auto& p = peace_;
    const int64_t all = p.want[k][Free] + p.want[k][Clearing];
    return all ? mul(p.got[k][Free], p.want[k][Free], all) + mul(p.got[k][Clearing], p.want[k][Clearing], all) : 1000;
}
int64_t Economy::dear() const { return data->money.at.empty() ? 1000 : mul(1000, policy.money, std::max<int64_t>(1, data->money(monthOf(day_)))); }
// What of a route's goods is paid for this month.
int64_t Economy::bought(const Route& r) const {
    if (!trades()) return 1000;
    const auto& g = peace_.got[r.design >= 0 ? FromArms : classOf(r.mat)];
    if (r.design >= 0) return part(g[Free], r.free) + part(g[Clearing], 1000 - r.free);
    return part(part(g[Free], r.free) + part(g[Clearing], 1000 - r.free), ordered(r.mat));
}
// Half a year of use in store is prudence; nobody spends the last of his currency on a second year. Ours.
int64_t Economy::ordered(Mat m) const {
    if (months_.empty()) return 1000;
    const int64_t half = months_.back().used[m] * 6;
    return half > 0 ? std::clamp<int64_t>(2000 - mul(1000, stock_[m], half), 0, 1000) : 1000;
}
int Economy::currency() const {
    if (!trades() || months_.empty()) return 99;
    const Month& m = months_.back();
    const int64_t gap = std::accumulate(std::begin(m.freeWanted), std::end(m.freeWanted), int64_t(0)) - m.freeEarned - data->invisiblesFree(m.month);
    return gap <= 0 ? 99 : int(std::clamp<int64_t>(std::max<int64_t>(0, m.exchange - data->get("exchange_kept")) / gap, 0, 99));
}
}  // namespace nation
