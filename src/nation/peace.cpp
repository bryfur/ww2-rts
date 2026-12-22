// Germany's economy before the war. The same plants, people and rules as in nation.cpp, and what bound them then: raw materials are
// bought with what is exported, men without work can be hired and recruits come home after their service, and the state spends more
// than it takes. All of it ends with mobilisation. A start on 1 September 1939 never comes here.
#include "nation/nation.hpp"
#include <algorithm>

namespace nation {
const char* const kAbroadName[kAbroad] = {"Ore, metals and rubber", "Oil", "Food", "Cotton, wool, hides and timber", "Everything else"};
namespace {
int64_t mul(int64_t a, int64_t b, int64_t c) { return c == 0 ? 0 : int64_t(static_cast<__int128>(a) * b / c); }
int64_t part(int64_t a, int64_t thousandths) { return mul(a, thousandths, 1000); }
Abroad classOf(Mat m) { return m == Grain ? FromFood : m >= Avgas && m <= FuelOil ? FromOil : FromMetals; }
}  // namespace

// What a month's deliveries on the open routes would cost, by class, thousands of Reichsmark; and everything the rules do not follow one by one.
void Economy::wishes(int64_t (&want)[kAbroad]) const {
    const Data& D = *data;
    const Date date = dateOf(day_);
    const int month = monthOf(day_);
    std::fill(std::begin(want), std::end(want), 0);
    for (size_t i = 0; i < D.routes.size(); ++i) if (running(int(i))) {
        auto& r = D.routes[i];
        want[classOf(r.mat)] += mul(part(r.month[date.month - 1], r.scale.at.empty() ? 1000 : r.scale(month)), r.price, 1000000);     // kg by RM a tonne: thousands
    }
    // Who has work again buys, and works that run need metals and fibres.
    const int64_t trade = peace_.people + mul(D.get("abroad_grows"), std::max<int64_t>(0, D.get("idle") - peace_.idle), std::max<int64_t>(1, D.get("idle")));
    want[FromMetals] += part(D.get("abroad_metals"), trade);
    // Fat, meat, fruit, coffee and tobacco; more when the bread at home runs short, for the shops must show something.
    want[FromFood] += part(part(D.get("abroad_food"), trade), 1000 + 2 * std::max(0, 1000 - ration_));
    want[FromFibres] = part(D.get("abroad_fibres"), trade), want[FromRest] = part(D.get("abroad_rest"), trade);
}

void Economy::peaceBegins() {
    const Data& D = *data;
    auto& p = peace_;
    p.on = 1, p.idle = D.get("idle"), p.reserve = D.get("reserve"), p.exchange = D.get("exchange"), p.prices = 1000;
    p.term[D.get("class_age")] = D.get("class_serving");
    std::fill(std::begin(p.got), std::end(p.got), 1000);
}

// The first of the month, after the recruits have gone and before anything is made.
void Economy::peaceMonth(int64_t called) {
    const Data& D = *data;
    auto& p = peace_;
    const int month = monthOf(day_);

    // Service. A class goes home when its time is over: it is trained, it can be called back, and it looks for work.
    for (int k = 47; k > 0; --k) p.term[k] = p.term[k - 1];
    p.term[0] = called;
    int64_t home = 0;
    for (int k = std::clamp(policy.term, 6, 47); k < 48; ++k) home += p.term[k], p.term[k] = 0;
    home = std::min(home, service_[Army]);
    service_[Army] -= home, field_ -= std::min(home, field_);
    p.idle += home, p.reserve += part(home, 950) - p.reserve / 400;

    // Work. The branches hire what they lack, if there are men; most of those have never stood at a lathe. Where there is too little to
    // do, men are laid off.
    int64_t lack[kPools] = {}, all = 0;
    lack[Arms] = needFloor() - workers(Arms), lack[Base] = needBase() - workers(Base), lack[Transport] = part(D.get("transport_workers"), p.people) - workers(Transport);
    lack[Civil] = part(D.get("civil_workers"), p.people) - workers(Civil);
    lack[Build] = use_[ForBuilding] / std::max<int64_t>(1, D.get("steel_per_builder")) - workers(Build);
    for (int64_t& x : lack) all += std::max<int64_t>(0, x);
    const int64_t hired = std::min(all, p.idle / 11);
    for (int k = 0; k < kPools; ++k) if (lack[k] > 0) {
        const int64_t n = mul(hired, lack[k], std::max<int64_t>(1, all));
        men_[k] += n, p.idle -= n;
        if (k == Arms) green_ += n;
    } else if (k == Arms || k == Build) {
        const int64_t n = std::min(-lack[k] / 4, men_[k] / 20);
        men_[k] -= n, p.idle += n;
    }

    // Money. What the forces cost against what taxes, loans and bills can bear without more; the rest is printed, prices creep up where they
    // are not watched, and goods from Germany become dear abroad.
    int64_t outlay = mul(service_[Army] + service_[Air] + service_[Navy], D.get("soldier_costs"), 1000);       // thousands of Reichsmark
    if (!months_.empty()) {
        const Month& m = months_.back();
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop < RailShop) outlay += mul(m.built[i], D.designs[i].price, 1000000);
        for (int64_t x : m.shells) outlay += mul(x, D.get("shell_price"), 1000000);
        outlay += mul(m.steelTo[ForBuilding], D.get("fort_costs"), 1000000);
    }
    p.outlay = outlay, p.debt += std::max<int64_t>(0, outlay - D.income(month));
    const int64_t over = std::max<int64_t>(0, outlay - D.income(month) - D.get("credit"));
    p.prices += mul(over, 1000, D.get("price_weight")) - (p.prices - 1000) / 40;

    // Trade. Exports follow the markets of the world, the steel given to them, what was brought in to make them of, and prices.
    int64_t earned = part(part(D.exports(month), paid_), 700 + p.got[FromFibres] * 2 / 10 + p.got[FromRest] / 10);
    earned = part(earned, std::clamp<int64_t>(1000 - (p.prices - 1000) / 2, 500, 1050));
    int64_t want[kAbroad], weight[kAbroad], left = std::max<int64_t>(0, earned + D.invisibles(month) + std::max<int64_t>(0, p.exchange - D.get("exchange_kept"))), sum = 0;
    wishes(want);
    for (int k = 0; k < kAbroad; ++k) weight[k] = std::max(1, policy.abroad[k]), p.want[k] = want[k], p.spent[k] = 0;
    for (int round = 0; round < 6 && left > 0; ++round) {       // by the plan's shares; what one does not need goes round again
        int64_t w = 0;
        const int64_t pool = left;
        for (int k = 0; k < kAbroad; ++k) if (p.spent[k] < want[k]) w += weight[k];
        if (w == 0) break;
        for (int k = 0; k < kAbroad; ++k) if (p.spent[k] < want[k]) {
            const int64_t n = std::min(want[k] - p.spent[k], mul(pool, weight[k], w));
            p.spent[k] += n, left -= n;
        }
    }
    for (int k = 0; k < kAbroad; ++k) p.got[k] = want[k] ? mul(1000, p.spent[k], want[k]) : 1000, sum += p.spent[k];
    p.earned = earned, p.exchange += earned + D.invisibles(month) - sum;
    if (p.exchange < 0) p.exchange = 0;
}

// The people of a country that becomes a part of the Reich. They work at what those before them work at; its young men can be called up.
void Economy::join(int64_t workers, int64_t idle, int64_t trained) {
    int64_t all = 0;
    for (int k = 0; k < kPools; ++k) all += men_[k] + women_[k];
    for (auto& c : cohort_) c += mul(c, workers, std::max<int64_t>(1, all));
    for (int k = 0; k < kPools; ++k) {
        const int64_t m = mul(men_[k], workers, std::max<int64_t>(1, all)), w = mul(women_[k], workers, std::max<int64_t>(1, all));
        men_[k] += m, women_[k] += w;
    }
    peace_.people += mul(peace_.people, workers, std::max<int64_t>(1, all));
    peace_.idle += idle, service_[Army] += trained, ready_ += trained;
}

// What of a route's goods is paid for this month.
int64_t Economy::bought(Mat m) const { return peace_.on ? peace_.got[classOf(m)] : 1000; }

// War, or the order to be ready for it: the reserve is called to the colours, and trade by exchange ends.
int64_t Economy::mobilise() {
    if (!peace_.on) return 0;
    auto& p = peace_;
    int64_t men = p.reserve, all = p.idle;
    for (int64_t x : men_) all += x;
    men = std::min(men, all / 3);
    p.on = 0, p.reserve -= men;
    const int64_t idle = std::min(p.idle, men / 3);
    p.idle -= idle;
    // Miners, founders, fitters and railwaymen are kept back as far as can be, and half of the farmers.
    int64_t give[kPools], from = 0;
    for (int k = 0; k < kPools; ++k) from += give[k] = part(men_[k], k == Civil || k == Build ? 1000 : k == Farm ? 500 : 250);
    for (int k = 0; k < kPools; ++k) men_[k] -= std::min(men_[k], mul(men - idle, give[k], std::max<int64_t>(1, from)));
    men_[Civil] += p.idle, p.idle = 0;                          // whoever was still without work finds it now
    service_[Army] += men, ready_ += men;
    if (data->war) data = data->war;
    // The waves: divisions that were a store of weapons and a list of names. The older men fill them within days; they knew their trade once.
    for (size_t n = 0; n < formations_.size(); ++n) {
        Formation& f = formations_[n];
        const Type& t = data->types[size_t(f.type)];
        if (f.stage != Formation::Forming || !t.wave) continue;
        const Pattern& w = data->patterns[size_t(f.pattern)];
        f.men = int32_t(std::min<int64_t>(w.men, ready_));
        if (f.men * 10 < w.men * 8) { ready_ -= f.men; continue; }          // it waits for the next recruits
        ready_ -= f.men, field_ += f.men, f.trained = t.weeks * 5, f.since = day_;
        f.stage = Formation::Field, f.quality = int32_t(700 * (400 + part(std::min(1000, f.quality), 600)) / 1000);
    }
    return men;
}
}  // namespace nation
