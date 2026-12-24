// Germany's economy before the war. The same plants, people and rules as in nation.cpp, and what bound them then: raw materials are
// bought with what is exported, men without work can be hired and recruits come home after their service, and the state spends more
// than it takes. All of it ends with mobilisation. A start on 1 September 1939 never comes here.
#include "nation/nation.hpp"
#include <algorithm>

namespace nation {
namespace {
int64_t mul(int64_t a, int64_t b, int64_t c) { return c == 0 ? 0 : int64_t(static_cast<__int128>(a) * b / c); }
int64_t part(int64_t a, int64_t thousandths) { return mul(a, thousandths, 1000); }
int64_t sum(const int64_t* v, int n) { int64_t s = 0; for (int i = 0; i < n; ++i) s += v[i]; return s; }
}  // namespace

void Economy::peaceBegins() {
    const Data& D = *data;
    auto& p = peace_;
    p.on = 1, p.idle = D.get("idle"), p.exchange = D.get("exchange"), p.prices = 1000;
    p.reserve[Served] = D.get("reserve_served"), p.reserve[Old] = D.get("reserve"), p.labour = D.labour(monthOf(day_));
    p.fit = D.get("fit_least") + policy.spares * 13 / 10;
    p.officers = D.get("officers"), p.reserveOfficers = D.get("reserve_officers");
    std::fill(std::begin(p.cadets), std::end(p.cadets), D.get("cadets") / 12);
    rationed_ = D.get("planned", 0) != 0;                       // where a plan divides the steel there never was a market for it
    p.term[D.get("class_age")] = D.get("class_serving");
    if (const int64_t older = D.get("class_before", 0)) p.term[std::min<int64_t>(47, D.get("class_age") + 12)] = older;      // where they serve two years
    for (auto& g : p.got) g[Free] = g[Clearing] = 1000;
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
    p.idle += home;
    if (D.get("from_land", 0)) men_[Farm] += p.idle, p.idle = 0;                // whoever has no place in a town has one at home in the village
    // Those who have served, those who have learnt a little, and the soldiers of the old war, of whom each year fewer are fit.
    p.reserve[Served] += part(home, 950) - p.reserve[Served] / 1200, p.reserve[Old] -= p.reserve[Old] / 400;
    p.reserveOfficers += part(home, D.get("officers_of_class"));
    // Men too old for a class are taught for ten weeks and sent home again. They leave their work for it, or have none.
    p.reserve[Half] += part(p.course[0], 950), p.idle += p.course[0];
    p.course[0] = p.course[1], p.course[1] = p.course[2], p.course[2] = 0;
    {
        int64_t open = 0;
        auto fits = [&](size_t i) { return D.cohorts[i].born < dateOf(D.begins).year - 22; };
        for (size_t i = 0; i < cohort_.size(); ++i) if (fits(i)) open += cohort_[i];
        const int64_t n = std::min(policy.courses, open / 20), idle = std::min(n, p.idle / 4);
        for (size_t i = 0; i < cohort_.size() && open > 0; ++i) if (fits(i)) cohort_[i] -= mul(n, cohort_[i], open);
        p.idle -= idle, men_[Civil] -= n - idle, p.course[1] += n;
    }
    // Half a year of labour service before the colours: these are in no list of the labour exchanges.
    const int64_t labour = D.labour(month) - p.labour, first = std::min(labour, p.idle / 4);
    p.labour += labour, p.idle -= first, men_[Civil] -= labour - first;

    // Officers. Two years from cadet to lieutenant, whatever is wanted in a hurry; some come from the ranks, the police and the pension list.
    p.officers += p.cadets[0] + D.get("officers_other") - D.get("officers_lost");
    for (int k = 0; k < 23; ++k) p.cadets[k] = p.cadets[k + 1];
    p.cadets[23] = policy.cadets / 12;

    // Work. The branches hire what they lack, if there are men; most of those have never stood at a lathe. Where there is too little to
    // do, men are laid off.
    int64_t lack[kPools] = {}, all = 0;
    lack[Arms] = needFloor() - workers(Arms), lack[Base] = mul(needBase(), 1000, hours()) - workers(Base), lack[Transport] = part(D.get("transport_workers"), p.people) - workers(Transport);
    lack[Civil] = part(D.get("civil_workers"), p.people) - workers(Civil);
    // Frost stops the building sites, and half a million men and more are without work until March.
    static const int frost[12] = {1000, 900, 0, 0, 0, 0, 0, 0, 0, 0, 200, 600};
    const int64_t open = 1000 - part(D.get("winter_build"), frost[dateOf(day_).month - 1]);
    lack[Build] = part(use_[ForBuilding] / std::max<int64_t>(1, D.get("steel_per_builder")), open) - workers(Build);
    // Brickworks, quarries, barges and day labourers on the farms: they lose their work with the frost as well, and have it back in spring.
    static const int season[12] = {1000, 0, -1000, -900, 0, 0, 0, 0, 0, 0, 300, 600};
    const int64_t moved = std::min(part(men_[Civil], D.get("winter_other")) * season[dateOf(day_).month - 1] / 1000, men_[Civil]);
    men_[Civil] -= std::max(moved, -p.idle / 3), p.idle += std::max(moved, -p.idle / 3);
    // Builders go back to a trade they know; for all others there is one more who fits for every so many who look.
    const int64_t back = std::clamp<int64_t>(lack[Build], 0, p.idle / 4);
    men_[Build] += back, p.idle -= back, lack[Build] -= back;
    // What the state spends goes from hand to hand: shops and trades take on a few of those who are left, needed or not.
    lack[Civil] = std::max<int64_t>(0, lack[Civil]) + part(p.idle, D.get("trades_hire"));
    for (int64_t& x : lack) all += std::max<int64_t>(0, x);
    const int64_t hired = std::min(all, part(p.idle / D.get("hired_of"), 1000 - frost[dateOf(day_).month - 1]));
    for (int k = 0; k < kPools; ++k) if (lack[k] > 0) {
        const int64_t n = mul(hired, lack[k], std::max<int64_t>(1, all));
        men_[k] += n, p.idle -= n;
        if (k == Arms) green_ += n;
    } else if (k == Arms || k == Build) {
        const int64_t n = k == Build ? std::min(-lack[k] / 2, men_[k] / 3) : std::min(-lack[k] / 4, men_[k] / 20);
        men_[k] -= n, p.idle += n;
    }
    // Where nobody is left without work the villages give people to the works and the building sites, men and women as they live there, as many a month as
    // are signed on or run away from the fields (the row `from_land`).
    if (const int64_t most = std::min(D.get("from_land", 0), std::max<int64_t>(0, all - hired)); most > 0) {
        const int64_t land = std::max<int64_t>(1, men_[Farm] + women_[Farm]), n = std::min(most, land / 100);
        int64_t left = 0;
        for (int64_t x : lack) left += std::max<int64_t>(0, x);
        for (int k = 0; k < kPools; ++k) if (lack[k] > 0 && k != Farm) {
            const int64_t m = mul(n, lack[k], std::max<int64_t>(1, left)), w = k == Base || k == Transport || k == Build ? m / 4 : m / 2;
            men_[k] += m - w, women_[k] += w, men_[Farm] -= m - w, women_[Farm] -= w;
            if (k == Arms) green_ += m;
        }
    }

    // Aircraft crash and wear out without a war, and a model that is no longer built goes to the schools: of all that were made until October
    // 1938 not one in three was still with the squadrons. The two rates are ours and give that share.
    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind >= Fighter && D.designs[i].kind <= DiveBomber && day_ > D.begins) {
        const int64_t rate = D.get("aircraft_worn") + (tooled_[i] < 20 ? D.get("aircraft_retired") : 0);
        const int64_t a = part(fielded_[i], rate), b = part(depot_[i], rate);
        fielded_[i] -= a, depot_[i] -= b, now_.lost[i] += a + b;
    }

    if (const int64_t rate = D.get("tanks_worn", 0)) for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind >= LightTank && D.designs[i].kind <= TankHunter && day_ > D.begins) {
        const int64_t a = part(fielded_[i], rate), b = part(depot_[i], rate);
        fielded_[i] -= a, depot_[i] -= b, now_.lost[i] += a + b;
    }

    // Money. What the forces cost against what taxes, loans and bills can bear without more; the rest is printed, prices creep up where they
    // are not watched, and goods from Germany become dear abroad.
    int64_t outlay = mul(service_[Army] + service_[Air] + service_[Navy], D.get("soldier_costs"), 1000);       // thousands of Reichsmark
    if (!months_.empty()) {
        const Month& m = months_.back();
        // What was delivered to others or to the country's own trades is not the forces' to pay. home_prices: where a mark's worth of arms costs more of the country's money than the rate of its foreign trade says.
        int64_t arms = 0;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop < RailShop) arms += mul(std::max<int64_t>(0, m.built[i] + std::min<int64_t>(0, m.shipped[i])), D.designs[i].price, 1000000);
        for (int64_t x : m.shells) arms += mul(x, D.get("shell_price"), 1000000);
        outlay += part(arms, D.get("home_prices", 1000));
        outlay += mul(m.steelTo[ForBuilding], D.get("fort_costs"), 1000000);
    }
    p.outlay = outlay, p.debt += mul(std::max<int64_t>(0, outlay - D.income(month)), 1000, policy.money);       // owed in the money of the day it was borrowed
    const int64_t over = std::max<int64_t>(0, outlay - D.income(month) - D.get("credit"));
    p.prices += mul(over, 1000, D.get("price_weight")) - (p.prices - 1000) / 40;

    tradeMonth(month);
    if (policy.programme) for (size_t i = 0; i < D.causes.size(); ++i) if (D.causes[i].word == "augustprogramme") learn(int(i));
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
    peace_.officers += part(trained, data->get("officers_joined"));
}

// In peace the measure is what the General Staff reckoned that it needed, 33,950 for 763,000 men; in war the 99,000 of the mobilisation plan.
int64_t Economy::led() const {
    const auto& p = peace_;
    const int64_t men = p.on ? service_[Army] + sum(p.course, 3) : service_[Army];
    return p.officers ? mul(1000, p.officers * 1000, std::max<int64_t>(1, men * data->get(p.on ? "officers_peace" : "officers_war"))) : 1000;
}

// War, or the order to be ready for it: the reserve is called to the colours, and trade by exchange ends.
// Who has served comes first. They are taken from everywhere, from the mines and works too: a secret call-up asks nobody who can be spared, and lasts
// weeks. Nobody can be recalled who is not in the reserve. That one in ten was without work when there were many of those is ours.
void Economy::recall(int64_t men) {
    auto& p = peace_;
    if (!p.on) return;
    const bool withTroops = data->get("recall_ready", 0) != 0;
    int64_t more = std::max<int64_t>(0, men) - recalled();
    if (more > 0) {
        more = std::min(more, reserve() - p.reserve[Old]);      // the soldiers of the old war are for a real one
        int64_t want = more, all = p.idle;
        for (int k : {Served, Half}) { const int64_t n = std::min(want, p.reserve[k]); p.reserve[k] -= n, p.back[k] += n, want -= n; }
        const int64_t idle = std::min(more / 10, p.idle / 2);
        all = 0;
        for (int64_t x : men_) all += x;
        int64_t left = more - idle;
        p.idle -= idle, p.from[kPools] += idle;
        for (int k = 0; k < kPools; ++k) { const int64_t n = k + 1 == kPools ? std::min(left, men_[k]) : std::min({left, men_[k], mul(more - idle, men_[k], std::max<int64_t>(1, all))}); men_[k] -= n, p.from[k] += n, left -= n; }
        service_[Army] += more - left;
        if (withTroops) ready_ += more - left;                     // they go to the troops, who are short of them; elsewhere their divisions have them already
        for (int k : {Half, Served}) { const int64_t n = std::min(left, p.back[k]); p.back[k] -= n, p.reserve[k] += n, left -= n; }         // nobody left to take
    } else if (more < 0) {
        const int64_t had = recalled(), go = -more;
        int64_t sent = 0;
        for (int k = 0; k <= kPools; ++k) { const int64_t n = go == had ? p.from[k] : mul(p.from[k], go, had); p.from[k] -= n, (k < kPools ? men_[k] : p.idle) += n, sent += n; }
        int64_t home = sent;
        service_[Army] -= std::min(service_[Army], sent);
        if (withTroops) { const int64_t n = std::min(ready_, sent); ready_ -= n, field_ -= std::min(field_, sent - n); }
        for (int k : {Half, Served}) { const int64_t n = std::min(home, p.back[k]); p.back[k] -= n, p.reserve[k] += n, home -= n; }
    }
}

void Economy::draft(int64_t men) { men = std::clamp<int64_t>(men, 0, ready_), ready_ -= men, field_ += men; }

void Economy::officers(int64_t men) { if (peace_.officers) peace_.officers = std::max<int64_t>(1, peace_.officers + men); }

int64_t Economy::mobilise() {
    if (!peace_.on) return 0;
    recall(0);                                                  // they are counted with all the others
    for (size_t i = 0; i < data->causes.size(); ++i) if (data->causes[i].word == "level:DE-3") learn(int(i));
    auto& p = peace_;
    // Who is in a course goes with the others; the labour service becomes the army's builders.
    p.reserve[Half] += sum(p.course, 3), service_[Army] += p.labour;
    const int64_t most = data->get("called_most", int64_t(1) << 40);          // where a war calls up one class after the other
    int64_t all = p.idle + sum(p.course, 3), men = reserve();
    for (int64_t x : men_) all += x;
    men = std::min({men, all / 3, most});
    int64_t left[kReserves];
    for (int k = 0; k < kReserves; ++k) left[k] = mul(men, p.reserve[k], std::max<int64_t>(1, reserve()));
    for (int k = 0; k < kReserves; ++k) p.reserve[k] -= left[k];
    p.on = 0, rationed_ = 1;
    const int64_t learning = std::min(men, sum(p.course, 3));   // not at work
    p.idle += learning, ready_ += p.labour, p.labour = 0;
    std::fill(std::begin(p.course), std::end(p.course), 0);
    p.officers += p.reserveOfficers, p.reserveOfficers = 0;
    const int64_t idle = std::min(p.idle, men / 3);
    p.idle -= idle;
    // Miners, founders, fitters and railwaymen are kept back as far as can be, and half of the farmers.
    int64_t give[kPools], from = 0;
    for (int k = 0; k < kPools; ++k) from += give[k] = part(men_[k], k == Civil || k == Build ? 1000 : k == Farm ? 500 : 250);
    for (int k = 0; k < kPools; ++k) men_[k] -= std::min(men_[k], mul(men - idle, give[k], std::max<int64_t>(1, from)));
    men_[Civil] += p.idle, p.idle = 0;                          // whoever was still without work finds it now
    service_[Army] += men, ready_ += men;
    if (data->war) data = data->war;
    p.over = day_, p.outlay = 0;                                // the report speaks of the forces' cost and of men without work only in peace
    // Where the works of peace ran one shift, war brings the second: the same benches count for more, if there are hands for them.
    for (int64_t& f : floor_) f = mul(f, data->get("war_shifts", 1000), 1000);
    if (!data->buys) for (int k = 0; k < kAbroad; ++k) for (int q = 0; q < kPurses; ++q) p.want[k][q] = p.spent[k][q] = 0;
    const int64_t led1 = std::min<int64_t>(1000, led());
    // The waves: divisions that were a store of weapons and a list of names. They fill within days, the first with men who have served, the
    // later ones with the half-trained and the soldiers of the old war, who knew their trade once. What each sort is worth is ours.
    static const int order[2][kReserves] = {{Served, Half, Old}, {Old, Half, Served}}, worth[kReserves] = {1000, 700, 750};
    for (int wave = 1; wave <= 2; ++wave) for (size_t n = 0; n < formations_.size(); ++n) {
        Formation& f = formations_[n];
        const Type& t = data->types[size_t(f.type)];
        if (f.stage != Formation::Forming || t.wave != wave) continue;
        const Pattern& w = data->patterns[size_t(f.pattern)];
        f.men = int32_t(std::min<int64_t>(w.men, ready_));
        if (f.men * 10 < w.men * 8) { ready_ -= f.men; continue; }          // it waits for the next recruits
        int64_t want = f.men, good = 0;
        for (int k : order[wave - 1]) { const int64_t m = std::min(want, left[k]); left[k] -= m, want -= m, good += m * worth[k]; }
        good = (good + want * 700) / std::max(1, f.men);
        ready_ -= f.men, field_ += f.men, f.trained = int32_t(part(t.weeks * 7, good)), f.since = day_;
        f.stage = Formation::Field, f.quality = int32_t(part(part(good, 700 + part(led1, 300)), 400 + part(std::min(1000, f.quality), 600)));
        called_.push_back({int(n), f.type, f.quality});
    }
    // The standing divisions had two thirds of their men in peace: their reservists are the first who come.
    const int64_t lack = std::min(ready_, std::max<int64_t>(0, establishment() - field_));
    ready_ -= lack, field_ += lack;
    return men;
}

// In a war: men of the reserve whom the first call-up left at work. The month's call-up takes them before anybody who has never served; they need no training.
int64_t Economy::fromReserve(int64_t men) {
    auto& p = peace_;
    const int64_t n = data->get("called_most", 0) ? std::min(men, reserve()) : 0;
    if (n <= 0) return 0;
    int64_t want = n, all = 0;
    for (int k : {Served, Half, Old}) { const int64_t m = std::min(want, p.reserve[k]); p.reserve[k] -= m, want -= m; }
    for (int k = 0; k < kPools; ++k) if (k != Base) all += men_[k];
    int64_t left = n;
    for (int k = 0; k < kPools; ++k) if (k != Base) { const int64_t m = std::min(men_[k], mul(n, men_[k], std::max<int64_t>(1, all))); men_[k] -= m, left -= m; }
    service_[Army] += n - left, ready_ += n - left;
    return n - left;
}

// Works of a region that is being lost, on their way to where the enemy is not: what could be taken down stands on wagons and in fields for months, then it works again.
void Economy::evacuate(int region, int thousandths) {
    const Region& r = data->regions[size_t(region)];
    const int64_t lead = std::clamp<int64_t>(data->get("move_months", 6), 2, kAhead) - 1;
    const int64_t rest = std::max<int64_t>(100, this->region(kPlants) - int64_t(r.share[kPlants]) * thousandths / 1000);      // all floor is counted by what of the country still works
    for (int s = 0; s < kShops; ++s) {
        const int64_t n = part(part(mul(floor_[s], r.share[kPlants], rest), thousandths), r.moves);
        floorComing_[lead - 1][s] += n / 2, floorComing_[lead][s] += n - n / 2;
    }
}
}  // namespace nation
