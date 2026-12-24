// The economy itself. One day: railway, materials, shops, fronts, troops; decisions and slow changes on the first of
// each month. The rules in words, and which numbers are ours: docs/economy.md.
#include "nation/nation.hpp"
#include <algorithm>
#include <utility>
#include <cstring>

namespace nation {

const char* const kMatName[kMats] = {"Coal", "Iron ore", "Steel", "Copper", "Aluminium", "Rubber", "Powder and explosives", "Aviation spirit", "Petrol", "Diesel oil", "Fuel oil", "Grain"};
const char* const kPlantName[kPlants] = {"Coal mines", "Ore mines", "Steelworks", "Synthetic oil", "Refineries", "Synthetic rubber", "Aluminium", "Powder works"};
const char* const kShopName[kShops] = {"Ammunition", "Weapons", "Armour", "Vehicles", "Aircraft", "Shipyards", "Railway works", "Civilian goods"};
const char* const kUseName[kUses] = {"Ammunition", "Weapons", "Armour", "Vehicles", "Aircraft", "Shipyards", "Railway works", "Civilian goods", "Building", "Exports"};
const char* const kShellName[kShells] = {"Small arms and mortars", "Light artillery", "Heavy artillery", "Tank and anti-tank", "Anti-aircraft", "Bombs"};
const char* const kPoolName[kPools] = {"Farms", "Mines, steel, chemicals", "Metal industries", "Building", "Railways and transport", "Other trades"};
const char* const kFrontName[kFronts] = {"East", "West", "North", "South", "Home"};
const char* const kLoadName[kLoads] = {"Army", "Coal", "Industry", "Food and civilians"};
const char* const kMissionName[kMissions] = {"Air superiority", "Support of the army", "Interdiction", "Strategic"};
const char* const kKindName[kKinds] = {"Rifles", "Machine guns", "Mortars", "Infantry guns", "Anti-tank guns", "Field howitzers", "Heavy field howitzers", "Heavier guns",
    "Light anti-aircraft guns", "Heavy anti-aircraft guns", "Light tanks", "Medium tanks", "Support tanks", "Heavy tanks", "Assault guns", "Tank destroyers", "Armoured carriers", "Tractors", "Lorries",
    "Fighters", "Heavy fighters", "Bombers", "Dive bombers", "Transport aircraft", "Other aircraft", "U-boats", "Destroyers", "Locomotives", "Goods wagons", "Civilian goods"};
const char* const kOfficeName[kOffices] = {"Army", "Air force", "Navy", "Railway", "Exports", "Building", "Civilians"};
const char* const kProgrammeName[kProgrammes] = {"Ammunition", "Tanks", "Aircraft", "U-boats", "Railway"};
const char* const kLimitName[kLimits] = {"factory floor", "steel", "copper", "aluminium", "rubber", "powder and explosives", "coal", "workers", "iron ore", "the railway", "nothing on order"};

namespace {
int64_t mul(int64_t a, int64_t b, int64_t c) { return c == 0 ? 0 : int64_t(static_cast<__int128>(a) * b / c); }
int64_t part(int64_t a, int64_t thousandths) { return mul(a, thousandths, 1000); }
template <class T> int64_t sum(const T* v, int n) { int64_t s = 0; for (int i = 0; i < n; ++i) s += v[i]; return s; }

// Give out `have` among claims: everyone gets what he asks if it is enough; otherwise by weight, and what one does
// not need goes round again.
void divide(const int64_t* want, const int* weight, int n, int64_t have, int64_t* got) {
    std::fill(got, got + n, 0);
    for (int round = 0; round < 6 && have > 0; ++round) {
        int64_t w = 0, pool = have;
        for (int i = 0; i < n; ++i) if (got[i] < want[i]) w += std::max(1, weight[i]);
        if (w == 0) return;
        for (int i = 0; i < n; ++i) if (got[i] < want[i]) {
            int64_t g = std::min(want[i] - got[i], mul(pool, std::max(1, weight[i]), w));
            got[i] += g, have -= g;
        }
    }
}
}  // namespace

bool readDate(std::string_view t, int& day) {
    auto num = [&](size_t at, size_t n) { int v = 0; for (size_t i = at; i < at + n && i < t.size(); ++i) { if (t[i] < '0' || t[i] > '9') return -1; v = v * 10 + t[i] - '0'; } return v; };
    if ((t.size() != 7 && (t.size() != 10 || t[7] != '-')) || t[4] != '-') return false;
    Date d{num(0, 4), num(5, 2), t.size() == 10 ? num(8, 2) : 1};
    if (d.year < 1900 || d.month < 1 || d.month > 12 || d.day < 1 || d.day > daysIn(d.year, d.month)) return false;
    day = dayOf(d);
    return true;
}
int64_t Curve::operator()(int m) const {
    if (at.empty()) return 0;
    if (m <= at.front().first) return at.front().second;
    for (size_t i = 1; i < at.size(); ++i)
        if (m <= at[i].first) return at[i - 1].second + mul(at[i].second - at[i - 1].second, m - at[i - 1].first, at[i].first - at[i - 1].first);
    return at.back().second;
}
int64_t Data::get(std::string_view name) const {
    for (auto& t : tune) if (t.first == name) return t.second;
    if (std::find(missing.begin(), missing.end(), name) == missing.end()) missing.emplace_back(name);
    return 0;
}
namespace {
template <class V> int find(const V& v, std::string_view id) { for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return int(i); return -1; }
}
int Data::design(std::string_view id) const { return find(designs, id); }
int Data::type(std::string_view id) const { return find(types, id); }
int Data::pattern(int type, int day) const {
    int best = type;
    for (size_t i = 0; i < patterns.size(); ++i) if (patterns[i].type == type && patterns[i].from <= day && patterns[i].from > patterns[size_t(best)].from) best = int(i);
    return best;
}
int Data::region(std::string_view id) const { return find(regions, id); }
int Data::route(std::string_view id) const { return find(routes, id); }

namespace {
Limit most(const int32_t* v) { return Limit(std::max_element(v, v + kLimits) - v); }
}
Limit Month::tightest(Shop s) const { return most(limit[s]); }
Limit Month::tightestPlant(Plant p) const { return most(limitPlant[p]); }

// ---- Beginning ------------------------------------------------------------------------------------------------
void Economy::begin(std::shared_ptr<const Data> d) {
    Policy keep = policy;
    *this = Economy();
    policy = keep, data = std::move(d);
    const Data& D = *data;
    day_ = D.begins, now_.month = monthOf(day_);
    std::copy(D.stock, D.stock + kMats, stock_);
    std::copy(D.shells, D.shells + kShells, shells_);
    std::copy(D.capacity, D.capacity + kPlants, capacity_);
    std::copy(D.floor, D.floor + kShops, floor_);
    std::copy(D.men, D.men + kPools, men_), std::copy(D.women, D.women + kPools, women_);
    std::copy(D.service, D.service + kServices, service_);
    for (auto& p : D.pipeline) if (const int m = p.month - monthOf(D.begins); m >= 1 && m < kAhead) coming_[m][p.plant] += p.amount;
    for (auto& r : D.regions) held_.push_back(r.held), work_.push_back(r.work);
    for (auto& r : D.routes) route_.push_back(r.open);
    flow_.assign(D.routes.size(), -1);
    for (auto& c : D.cohorts) cohort_.push_back(c.men);
    for (int s = 0; s < kShops; ++s) {                          // each shop laid out as the first plan asks
        int64_t w = 0;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && D.designs[i].from <= D.begins) w += policy.mix[i];
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && D.designs[i].from <= D.begins) tooled_[i] = int32_t(mul(1000, policy.mix[i], w));
    }
    int64_t yards = D.get("ships_under_construction");          // months of today's output already on the slips
    for (size_t i = 0; i < D.designs.size(); ++i) {
        auto& g = D.designs[i];
        depot_[i] = g.stock * 1000, fielded_[i] = g.fielded * 1000, made_[i] = (g.stock + g.fielded) * 1000;
        for (int m = 0; m <= g.build && g.build > 0; ++m) building_[i][m] = yards * mul(mul(floor_[Shipyard], tooled_[i], 1000), 1000000, std::max<int64_t>(1, g.price)) / 1000;
    }
    wagons_ = D.get("wagons"), locomotives_ = D.get("locomotives");
    ready_ = D.get("trained_reserve");
    for (int i = 0; i < 3; ++i) training_[i] = D.get("recruits_in_training") / 3;
    for (int u = 0; u < kUses; ++u) use_[u] = mul(part(D.capacity[Steelworks], 500), policy.steel[u], std::max<int64_t>(1, sum(policy.steel, kUses)));
    for (auto& a : D.army) for (int i = 0; i < a.second; ++i) {
        Formation f;
        const Pattern& w = D.patterns[size_t(a.first)];
        f.type = int16_t(w.type), f.pattern = int16_t(a.first), f.number = int16_t(++raised_[w.type]), f.stage = Formation::Field, f.quality = 1000, f.men = D.peace ? int32_t(part(w.men, D.get("peace_strength"))) : w.men, f.trained = D.types[size_t(w.type)].weeks * 7;
        for (int k = 0; k < kKinds; ++k) f.have[k] = w.need[k] * 1000;
        if (!D.types[size_t(w.type)].air) field_ += f.men;
        formations_.push_back(f);
    }
    for (int p = 0; p < kPools; ++p) foreign_[p] = part(taken(monthOf(D.begins)), D.foreignShare[p]);
    // Who of the plan stands on the first day: they are among the formations just made.
    known_.assign(D.causes.size(), -1), begun_.assign(D.plan.size(), -1);
    for (size_t i = 0; i < D.plan.size(); ++i) if (D.plan[i].there) for (auto& f : formations_) if (f.plan < 0 && f.type == D.plan[i].type) { f.plan = int32_t(i), begun_[i] = day_; break; }
    if (D.peace) peaceBegins();
    else if (D.buys) {                                          // at war from the first day, and with a purse
        peace_.exchange = D.get("exchange"), peace_.idle = D.get("idle");
        for (auto& g : peace_.got) g[Free] = g[Clearing] = 1000;
    }
}

// ---- The plan ------------------------------------------------------------------------------------------------
void Economy::learn(int cause) { if (size_t(cause) < known_.size() && known_[size_t(cause)] < 0) known_[size_t(cause)] = day_; }
int Economy::due(int i, bool byPlan) const {
    const Planned& p = data->plan[size_t(i)];
    int from = data->begins;
    for (int c : p.causes) { if (known_[size_t(c)] < 0) return -1; from = std::max(from, known_[size_t(c)]); }
    return from + std::max(0, p.after - (byPlan ? 0 : policy.ahead * 30));
}
int Economy::formationOf(int planned) const {
    for (size_t i = 0; i < formations_.size(); ++i) if (formations_[i].plan == planned && formations_[i].stage != Formation::Gone) return int(i);
    return -1;
}
// The first of the month: what is due is begun, as many as a year is to have. Half of a new division's officers and sergeants come from its parents:
// they lose a part of what they had learnt, and in an autumn of many divisions they lose it more than once.
void Economy::plan(int year) {
    const Data& D = *data;
    int left = policy.most;
    for (size_t i = 0; i < D.plan.size(); ++i) if (!D.plan[i].there && !D.types[size_t(D.plan[i].type)].wave && begun_[i] >= 0 && dateOf(begun_[i]).year == year) --left;
    for (size_t i = 0; i < D.plan.size(); ++i) {
        const Planned& p = D.plan[i];
        if (begun_[i] >= 0) continue;
        const int day = due(int(i), false);
        const Type& t = D.types[size_t(p.type)];
        if (day < 0 || day > day_ || (!t.wave && left <= 0)) continue;
        if (p.turns) {                                          // the row before it with the same id is the division itself
            int own = -1;
            for (size_t k = 0; k < i && own < 0; ++k) if (D.plan[k].id == p.id) own = formationOf(int(k));
            if (own < 0 || formations_[size_t(own)].stage != Formation::Field) continue;
            refit(own, int(establishment() > 0 ? std::min<int64_t>(1000, mul(1000, field_, establishment())) : 1000));
            Formation& f = formations_[size_t(own)];
            f.type = int16_t(p.type), f.pattern = int16_t(D.pattern(p.type, day_)), f.number = int16_t(++raised_[p.type]);
            begun_[i] = day_;
            continue;
        }
        Formation f;
        f.type = int16_t(p.type), f.pattern = int16_t(D.pattern(p.type, day_)), f.number = int16_t(++raised_[p.type]), f.since = day_, f.plan = int32_t(i);
        std::vector<int> parents;
        if (!t.wave) for (int k : p.parents) if (const int q = formationOf(k); q >= 0 && formations_[size_t(q)].stage == Formation::Field) parents.push_back(q);
        if (!parents.empty()) {
            const int64_t men = std::min<int64_t>(D.patterns[size_t(f.pattern)].men / 10, field_ / 20);
            for (int q : parents) formations_[size_t(q)].trained -= formations_[size_t(q)].trained / 8, parents_.push_back({q, int32_t(men / int64_t(parents.size()))});
            f.men = int32_t(men), field_ -= men, cadre_ += men, f.trained = t.weeks * 7 / 4;
        }
        formations_.push_back(f), begun_[i] = day_;
        if (!t.wave) --left;
    }
}

// The quarter's quotas, and those of a new plan. Before steel is rationed the works order what they like; the conference begins when for two
// months they have ordered a tenth more than there was.
void Economy::promise() {
    const Data& D = *data;
    const bool other = !std::equal(plan_, plan_ + kUses, policy.steel);
    if (other || quarterBegins(day_)) {
        const Conference c = conference(*this, policy);
        for (int u = 0; u < kUses; ++u) quota_[u] = c.gets[u];
        std::copy(policy.steel, policy.steel + kUses, plan_);
    }
    if (rationed_) return;
    for (int s = 0; s < kShops; ++s) order_[s] = appetite(Shop(s));
    order_[ForBuilding] = std::max(D.get("upkeep_steel"), builders() * D.get("steel_per_builder")), order_[ForExport] = D.get("export_steel");
    for (int64_t& o : order_) o = part(o, D.get("asked_over"));
    if (months_.size() < 4) return;                             // the first months only show what is lying about
    over_ = sum(order_, kUses) * 10 > part(months_.back().made[Steel], D.get("rolled")) * D.get("ration_at") / 100 ? over_ + 1 : 0;
    if (over_ >= 2) rationed_ = 1;
}

int Economy::region(int plant) const {
    int64_t s = 0;
    for (size_t r = 0; r < work_.size(); ++r) s += int64_t(data->regions[r].share[plant]) * work_[r];
    return int(s / 1000);
}
// Plants stand in regions; what was built during the war is counted with the heart of the country.
int64_t Economy::capacity(Plant p) const {
    int64_t c = part(data->capacity[p], region(p)) + part(capacity_[p] - data->capacity[p], std::min(1000, region(p)));
    return part(c, 1000 - bombed_[p]);
}
int64_t Economy::asked(size_t i, int month) const {
    const Route& r = data->routes[i];
    const int64_t n = part(r.month[dateOfMonth(month).month - 1], r.scale.at.empty() ? 1000 : r.scale(month));
    return r.dial ? part(n, policy.route[i]) : n;
}
int64_t Economy::left() const { return data->get("by_region", 0) ? std::clamp(region(kPlants), 200, 1000) : 1000; }
int64_t Economy::moving() const { int64_t s = 0; for (auto& m : floorComing_) s += sum(m, kShops); return s; }
int64_t Economy::due(int i) const { return sum(building_[i], 14); }
int Economy::divisions(int type) const {
    int n = 0;
    for (auto& f : formations_) n += f.type == type && f.stage == Formation::Field;
    return n;
}
int64_t Economy::civilians(int born) const {
    for (size_t i = 0; i < cohort_.size(); ++i) if (data->cohorts[i].born == born) return cohort_[i];
    return 0;
}
void Economy::seize(Mat m, int64_t kg, int from) {
    stock_[m] += kg, now_.imported[m] += kg;
    if (from >= 0) now_.seized[m] += kg, now_.robbed |= int64_t(1) << from;
}
void Economy::seize(int i, int64_t pieces, int from) {
    const Kind k = data->designs[size_t(i)].kind;
    if (k == Wagon) wagons_ += pieces; else if (k == Locomotive) locomotives_ += pieces; else depot_[i] += pieces * 1000;
    if (from < 0) return;
    now_.robbed |= int64_t(1) << from;
    if (k == Wagon) now_.wagons += pieces, looted_[0] += pieces;
    else if (k == Locomotive) now_.locomotives += pieces, looted_[1] += pieces;
    else now_.arms[k] += pieces;
}
void Economy::gain(int64_t exchange, int from) {
    peace_.exchange += exchange;
    if (from >= 0) now_.gold += exchange, now_.robbed |= int64_t(1) << from;
}
void Economy::bomb(Plant p, int t) { bombed_[p] = std::min(950, bombed_[p] + t); }
void Economy::bomb(Shop s, int t) { bombedShop_[s] = std::min(950, bombedShop_[s] + t); }

int Economy::full(const Pattern& w) const { return peace_.on ? int(part(w.men, data->get("peace_strength"))) : w.men; }
int64_t Economy::establishment(int64_t* kinds) const {
    int64_t men = 0;
    for (auto& f : formations_) if (f.stage == Formation::Field) {
        const Pattern& t = data->patterns[size_t(f.pattern)];
        if (!data->types[size_t(f.type)].air) men += full(t);
        if (kinds) for (int k = 0; k < kKinds; ++k) kinds[k] += int64_t(t.need[k]) * 1000;
    }
    return men;
}
// Hunger, cold and empty shops: harmless down to comfort_floor, then worse than in proportion. The curve is ours.
int64_t Economy::slack() const {
    int64_t gap = std::max<int64_t>(0, data->get("comfort_floor") - comfort_);
    return std::min<int64_t>(700, gap / 2 + gap * gap / 400);
}
// Civilians were cut to a fifth of their peacetime petrol and a quarter of their diesel and got by (USSBS_OIL, table 15).
// Below that, parts, food and workers stay where they are. How much is lost is ours.
int64_t Economy::haul() const {
    int64_t least = data->get("civil_fuel_least"), have = (civilPetrol_ + civilDiesel_) / 2;
    return 1000 - std::max<int64_t>(0, least - have) * data->get("civil_fuel_loss") / std::max<int64_t>(1, least);
}
int64_t Economy::needBase() const {
    const Data& D = *data;
    return mul(capacity(Mines), D.get("miners_per_mt"), 1000000000) + mul(capacity(Steelworks), D.get("steelmen_per_mt"), 1000000000) + D.get("chemists")
        + mul(D.get("chemists_more"), capacity(Powder) * 1000 / std::max<int64_t>(1, D.norm[Powder]) + capacity(Synthetic) * 1000 / std::max<int64_t>(1, D.norm[Synthetic]), 1000);
}
// What a week of so many hours gets done, thousandths of one of 48. Of an hour less a fifth is made up by working faster: ours.
int64_t Economy::hours() const { return 1000 + (policy.week - 48) * 1000 / 60; }
int64_t Economy::needFloor() const {                            // machines being moved keep half their men
    return (part(sum(floor_, kShops), std::min(1000, region(kPlants))) + moving() / 2) * 1000 / std::max<int64_t>(1, data->get("rm_per_worker"));
}

// ---- The first of the month: orders, projects, people ---------------------------------------------------------
void Economy::monthBegins() {
    const Data& D = *data;
    const Date date = dateOf(day_);
    const int month = monthOf(day_);
    now_.month = month, now_.days = daysIn(date.year, date.month);

    promise();

    // Projects finish.
    for (int p = 0; p < kPlants; ++p) capacity_[p] += coming_[0][p];
    for (int s = 0; s < kShops; ++s) floor_[s] += floorComing_[0][s];
    for (int i = 0; i + 1 < kAhead; ++i) std::copy(coming_[i + 1], coming_[i + 1] + kPlants, coming_[i]), std::copy(floorComing_[i + 1], floorComing_[i + 1] + kShops, floorComing_[i]);
    std::fill(coming_[kAhead - 1], coming_[kAhead - 1] + kPlants, 0), std::fill(floorComing_[kAhead - 1], floorComing_[kAhead - 1] + kShops, 0);

    // The month's building: steel, and hands to put it up. First what keeps the works standing, then new ones.
    if (day_ > D.begins) {
        int64_t hands = part(part(workers(Build), 1000 - policy.railTroops), hours()) * D.get("steel_per_builder");
        int64_t s = std::min(use_[ForBuilding], hands), upkeep = D.get("upkeep_steel");
        use_[ForBuilding] -= s, now_.steelTo[ForBuilding] = s;
        if (s < upkeep) for (int p = 0; p < kPlants; ++p) capacity_[p] -= mul(capacity_[p] / 250, upkeep - s, upkeep);
        s = std::max<int64_t>(0, s - upkeep);
        // New works he has asked for come before the rest of what is built: ours, half of the steel that is left over from repairs for the first of them, half of the rest for the next.
        for (auto& k : works_) if (k.kind == Work::Floor && k.done < 0 && k.made < k.amount) {
            const int64_t cost = std::max<int64_t>(1, D.get("cost_floor")), n = std::min(k.amount - k.made, s / 2 / cost);
            s -= n * cost, k.made += n, floorComing_[std::clamp<int64_t>(D.get("lead_floor"), 1, kAhead) - 1][k.what] += n;
            if (k.made >= k.amount) k.from = dayOf(dateOfMonth(month + int(D.get("lead_floor"))));        // the day the last of it is up
        }
        const int64_t w = std::max<int64_t>(1, sum(policy.invest, kPlants + 1));
        for (int p = 0; p < kPlants; ++p) {
            const std::string id = std::string(p == 0 ? "mines" : p == 1 ? "oremines" : p == 2 ? "steelworks" : p == 3 ? "synthetic" : p == 4 ? "refinery" : p == 5 ? "buna" : p == 6 ? "smelters" : "powder");
            int64_t cost = D.get("cost_" + id), lead = std::clamp<int64_t>(D.get("lead_" + id), 1, kAhead - 1);
            coming_[lead - 1][p] += mul(mul(s, policy.invest[p], w), 1000, std::max<int64_t>(1, cost));
        }
        int64_t more = mul(mul(s, policy.invest[kPlants], w), 1, std::max<int64_t>(1, D.get("cost_floor")));
        for (int i = 0; i < kShops; ++i) floorComing_[std::clamp<int64_t>(D.get("lead_floor"), 1, kAhead) - 1][i] += mul(more, policy.floor[i], std::max<int64_t>(1, sum(policy.floor, kShops)));
    }

    // Machines wear out, and the shops that make new ones are counted with the civilian branch.
    if (day_ > D.begins && machines_ < 1000) {
        const int64_t lost = part(1000 - machines_, D.get("machine_wear"));                   // thousandths a month
        for (auto& f : floor_) f -= part(f, lost);
        for (auto& c : capacity_) c -= part(c, lost / 2);
    }

    // Floor moves between shops: what is moved stands idle for months, and some of it does not fit the new work. A branch
    // can only take in as much as its foremen, tools and buildings allow.
    {
        int64_t own[kShops] = {};                               // what he has had built for one shop stays there
        for (auto& k : works_) if (k.kind == Work::Floor) own[k.what] += k.made;
        const int64_t all = std::max<int64_t>(0, sum(floor_, kShops) - sum(own, kShops)), w = std::max<int64_t>(1, sum(policy.floor, kShops));
        int64_t gap[kShops], shed[kShops], free = 0, lack = 0;
        for (int s = 0; s < kShops; ++s) {
            int64_t coming = 0;
            for (auto& m : floorComing_) coming += m[s];
            gap[s] = mul(all, int64_t(policy.floor[s]) * (1000 + urgency(policy, D, s)) / 1000, w) + own[s] - floor_[s];
            free += shed[s] = gap[s] < 0 ? std::min(-gap[s], part(floor_[s], D.get("floor_move_most"))) : 0;
            const int64_t room = std::max<int64_t>(0, part(part(floor_[s], D.get("floor_grow_most")) + D.get("floor_grow_least"), 1000 + 2 * urgency(policy, D, s)));
            lack += gap[s] = std::clamp<int64_t>(gap[s] - coming, 0, s == CivilShop ? all : room);
        }
        const int64_t kept = D.get("floor_move_kept"), needed = std::min(free, mul(lack, 1000, kept));        // no more is torn out than has a place to go
        for (int s = 0; s < kShops; ++s) {
            floor_[s] -= mul(shed[s], needed, free);
            floorComing_[std::clamp<int64_t>(D.get("floor_move_months"), 1, kAhead) - 1][s] += mul(part(needed, kept), gap[s], lack);
        }
    }

    // New models: the shop is laid out again, and the first pieces come slowly.
    for (int s = 0; s < kShops; ++s) {
        int64_t w = 0, freed = 0, lack = 0, gap[kDesigns] = {};
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && from(i) <= day_) w += weight(i);
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s) {
            tooled_[i] += tooling_[i][0];
            for (int k = 0; k < 5; ++k) tooling_[i][k] = tooling_[i][k + 1];
            tooling_[i][5] = 0;
            int64_t target = w > 0 && this->from(i) <= day_ ? mul(1000, weight(i), w) : 0, on = tooled_[i] + sum(tooling_[i], 6);
            if (tooled_[i] > target) { int32_t cut = int32_t(std::min<int64_t>(tooled_[i] - target, 250)); tooled_[i] -= cut, freed += cut; }
            else gap[i] = std::max<int64_t>(0, target - on), lack += gap[i];
        }
        int64_t idle = 1000;                                    // rounding must not lose floor for good
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s) idle -= tooled_[i] + sum(tooling_[i], 6);
        freed = std::max<int64_t>(freed, idle);
        if (lack > 0) for (size_t i = 0; i < D.designs.size(); ++i) if (gap[i]) tooling_[i][D.get("retool_months") - 1] += int32_t(mul(freed, gap[i], lack));
    }
    for (size_t i = 0; i < D.designs.size(); ++i) {             // ships and repairs come forward a month
        if (D.designs[i].build) { for (int k = 0; k < 13; ++k) building_[i][k] = building_[i][k + 1]; building_[i][13] = 0; }
        depot_[i] += repair_[i][0], repair_[i][0] = repair_[i][1], repair_[i][1] = repair_[i][2], repair_[i][2] = 0;
    }

    // People. Soldiers finish training, the wounded return, recruits leave their work.
    if (day_ > D.begins) {
        for (auto& x : shells_) x -= part(x, D.get("shells_wasted"));
        ready_ += training_[0];
        for (int k = 0; k < 5; ++k) training_[k] = training_[k + 1];
        training_[5] = 0;
        ready_ += hospital_[0];
        for (int k = 0; k < 3; ++k) hospital_[k] = hospital_[k + 1];
        hospital_[3] = 0;
        men_[Civil] += D.get("new_men");
        green_ -= green_ / 3;
    }
    // Nobody under 17. The very young and those over 40 are half of them fit only for guards and offices.
    int64_t open = 0, frail = 0, asked = sum(policy.callup, kServices);
    int youngest = std::min(policy.youngest, date.year - 17);
    const int64_t again = peace_.on ? 0 : fromReserve(asked);
    asked -= again;
    // In peace a class is called up each October, when it is twenty or twenty-one: the men of the whole year at once.
    // Where nobody has to serve, those come who want to, month by month (the row `volunteers`).
    if (peace_.on && D.get("volunteers", 0)) youngest = date.year - int(D.get("called_at", 21));
    else if (peace_.on) asked = date.month == 10 ? asked * 12 : 0, youngest = date.year - int(D.get("called_at", 21));
    auto called_up = [&](size_t i) { return D.cohorts[i].born >= policy.oldest && D.cohorts[i].born <= youngest; };
    for (size_t i = 0; i < cohort_.size(); ++i) if (called_up(i)) open += cohort_[i], frail += D.cohorts[i].born > date.year - 19 || D.cohorts[i].born < date.year - 40 ? cohort_[i] : 0;
    int64_t give[kPools], from = 0;
    for (int p = 0; p < kPools; ++p) {
        int64_t exempt = p == Arms || p == Base || p == Transport ? policy.protect : p == Farm ? D.get("farm_exempt") : 0;
        from += give[p] = part(men_[p], std::max<int64_t>(20, 1000 - exempt));
    }
    int64_t called = std::max<int64_t>(0, std::min({asked, open, from / 6}));
    now_.weak = mul(called, frail, std::max<int64_t>(1, open));
    // An army of engines and radios needs men who know a trade. When the works give up too few, others must first be taught one.
    const int64_t trade = mul(1000, give[Arms] + give[Base] + give[Transport], std::max<int64_t>(1, from)), pupils = std::clamp<int64_t>((D.get("trades_need") - trade) * 5, 0, 800);
    for (size_t i = 0; i < cohort_.size() && open > 0; ++i) if (called_up(i)) cohort_[i] -= mul(called, cohort_[i], open);
    for (int p = 0; p < kPools; ++p) men_[p] -= mul(called, give[p], std::max<int64_t>(1, from));
    for (int s = 0; s < kServices; ++s) {
        int64_t n = mul(called, policy.callup[s], std::max<int64_t>(1, sum(policy.callup, kServices)));
        service_[s] += n;
        if (s != Army) continue;
        const int64_t fit = n - mul(now_.weak, n, std::max<int64_t>(1, called)) / 2, late = part(fit, pupils);
        if (peace_.on) { ready_ += n; continue; }               // in peace recruits learn in the divisions they belong to
        training_[D.get("training_months") - 1] += fit - late, training_[5] += late;
    }
    now_.called = called + again;
    if (peace_.fit) peace_.fit += (std::min<int64_t>(800, D.get("fit_least") + policy.spares * 13 / 10) - peace_.fit) / 6;       // parts are used up and stores filled within half a year
    if (peace_.officers && !peace_.on) {                        // in a war the schools go on, and those who are called up have officers among them; one of fifty dead is one
        auto& p = peace_;
        p.officers += p.cadets[0] + called / 60 - (months_.empty() ? 0 : months_.back().dead / 50);
        for (int k = 0; k < 23; ++k) p.cadets[k] = p.cadets[k + 1];
        p.cadets[23] = policy.cadets / 12;
    }
    if (!peace_.on && D.buys) tradeMonth(month);
    if (peace_.on) peaceMonth(mul(called, policy.callup[Army], std::max<int64_t>(1, sum(policy.callup, kServices))));
    if (policy.comb > 0) {                                      // men and women alike, as they are found there; no more than there is work for
        const int64_t base = std::clamp<int64_t>(needBase() - workers(Base), 0, policy.comb / 2), arms = std::max<int64_t>(0, part(needFloor(), 1050) - workers(Arms));
        const int64_t n = std::min({policy.comb, workers(Civil) / 20, base + arms}), m = mul(n, men_[Civil], std::max<int64_t>(1, men_[Civil] + women_[Civil])), b = std::min(base, m);
        men_[Civil] -= m, women_[Civil] -= n - m;
        men_[Base] += b, men_[Arms] += m - b, women_[Arms] += n - m;
        green_ += n - b;
    }
    // Foreign workers and prisoners of war follow the historical record, whatever the player does: see docs/economy.md.
    for (int p = 0; p < kPools; ++p) foreign_[p] = part(taken(month), D.foreignShare[p]);

    // The harvest comes in over August; after that the grain has to last.
    if (date.month == 8) {
        int64_t fields = std::clamp<int64_t>(mul(1000, men_[Farm] + women_[Farm] + part(foreign_[Farm], 800), D.get("farm_workers")), 300, 1050);
        int64_t fertiliser = 1000 - std::min<int64_t>(300, mul(capacity(Powder), D.get("nitrogen_to_powder"), std::max<int64_t>(1, D.norm[Powder])));
        int64_t crop = part(part(part(D.get("harvest"), D.harvest(date.year)), 400 + part(fields, 600)), fertiliser + D.get("nitrogen_to_powder"));
        crop = part(crop, 1000 - std::max<int64_t>(0, D.get("farm_diesel_least") - civilDiesel_) * D.get("farm_diesel_loss") / std::max<int64_t>(1, D.get("farm_diesel_least")));
        crop = part(crop, std::min(1000, region(kPlants)));     // fields are lost with the regions around them
        crop = part(crop, peace_.people);
        stock_[Grain] += crop;
        now_.made[Grain] += crop;
    }

    // Divisions.
    plan(date.year);
    for (size_t t = 0; t < D.types.size() && t < 16; ++t) {
        for (int64_t n = policy.raise[t]; n > 0; --n) {
            Formation f;
            f.type = int16_t(t), f.pattern = int16_t(D.pattern(int(t), day_)), f.number = int16_t(++raised_[t]), f.since = day_;
            // Men who know the trade come from the divisions that have learnt it: a quarter of the time is saved. Ours.
            if (policy.cadre && D.types[t].division) {
                f.men = int32_t(std::min<int64_t>(D.patterns[size_t(f.pattern)].men / 10, field_ / 20));
                field_ -= f.men, cadre_ += f.men, f.trained = D.types[t].weeks * 7 / 4;
            }
            formations_.push_back(f);
        }
        for (int64_t n = policy.disband[t]; n > 0; --n)
            for (size_t i = formations_.size(); i-- > 0;) if (formations_[i].type == int(t) && formations_[i].stage == Formation::Field) { disband(int(i)); break; }
        // Turned into another kind, a division keeps its men, its weapons and what it has learnt, and waits at home for the rest.
        for (int64_t n = D.types[t].becomes >= 0 ? policy.convert[t] : 0; n > 0; --n)
            for (size_t i = 0; i < formations_.size(); ++i) if (formations_[i].type == int(t) && formations_[i].stage == Formation::Field) {
                refit(int(i), int(establishment() > 0 ? std::min<int64_t>(1000, mul(1000, field_, establishment())) : 1000));
                formations_[i].type = int16_t(D.types[t].becomes), formations_[i].pattern = int16_t(D.pattern(D.types[t].becomes, day_)), formations_[i].number = int16_t(++raised_[D.types[t].becomes]);
                break;
            }
        policy.raise[t] = policy.disband[t] = policy.convert[t] = 0;
    }
}

// ---- The railway ----------------------------------------------------------------------------------------------
void Economy::railway(const Demand& d, int dim) {
    const Data& D = *data;
    const Date date = dateOf(day_);
    int64_t want[kLoads] = {}, army = 0;
    for (auto& f : d.front) army += int64_t(f.trains) + (sum(f.shells, kShells) + f.fuel[1] + f.fuel[2]) / 12000;
    // Wagons that go to the fronts stay away far longer than those that carry coal to the next town.
    want[LoadArmy] = part(D.get("loads_army") / dim, 1000) + part(army, D.get("front_turn"));
    want[LoadCoal] = mul(capacity(Mines) / dim, D.get("coal_by_rail"), 1000) / 18000;
    want[LoadIndustry] = part(D.get("loads_industry"), left()) / dim + capacity(Steelworks) / dim * 4 / 18000;
    want[LoadFood] = mul(part(D.get("loads_food"), left()) / dim, date.month >= 9 && date.month <= 11 ? 1250 : 920, 1000);
    int64_t turn = std::max<int64_t>(1, D.get("wagon_turn"));
    int64_t can = std::min(wagons_ * 1000 / turn, mul(locomotives_, D.get("loads_per_locomotive"), 1000));
    can = part(can, D.railWeather(now_.month));
    can = part(part(can, std::min<int64_t>(1000, mul(1000, workers(Transport), D.get("transport_workers")))), 1000 - slack());
    can = part(can, 1000 - bombedShop_[RailShop]);
    can = part(can, std::min<int64_t>(1000, 300 + part(region(kPlants), 700)));
    int64_t got[kLoads];
    divide(want, policy.rail, kLoads, can, got);
    for (int i = 0; i < kLoads; ++i) railShare_[i] = int32_t(part(want[i] ? mul(1000, got[i], want[i]) : 1000, i == LoadArmy ? 1000 : haul()));   // the last miles go by lorry
    now_.railWant += int32_t(sum(want, kLoads)), now_.railDone += int32_t(sum(got, kLoads));       // in loads; to thousands at the end
    wagons_ -= mul(wagons_, D.get("wagon_wear"), 1000000) / dim, locomotives_ -= mul(locomotives_, D.get("locomotive_wear"), 1000000) / dim;
}

// ---- Coal, ore, steel, oil, rubber, light metal, powder --------------------------------------------------------
void Economy::materials(int dim) {
    const Data& D = *data;
    const Date date = dateOf(day_);
    for (size_t r = 0; r < held_.size(); ++r) {                 // a region taken over comes back to work slowly; one lost is lost at once
        if (work_[r] > held_[r]) { if (D.regions[r].moves) evacuate(int(r), work_[r] - held_[r]); work_[r] = held_[r]; }
        else if (work_[r] < held_[r] && (day_ - D.begins) % 3 == 0) work_[r] = std::min<int32_t>(held_[r], work_[r] + int32_t(D.get("region_recovery")) / 10);
    }
    for (auto& b : bombed_) b -= (b * int32_t(D.get("bomb_repair")) + 999) / 1000;
    for (auto& b : bombedShop_) b -= (b * int32_t(D.get("bomb_repair")) + 999) / 1000;

    auto add = [&](Mat m, int64_t kg) { stock_[m] += kg, now_.made[m] += kg; };
    auto use = [&](Mat m, int64_t want) { int64_t g = std::clamp<int64_t>(want, 0, std::max<int64_t>(0, stock_[m])); stock_[m] -= g, now_.used[m] += g; return g; };

    // Exports pay for much of what comes in. When they fall short, deliveries that depend on them do too.
    int64_t owed = D.get("export_steel") / dim, sent = std::min(owed, use_[ForExport]);
    use_[ForExport] -= sent, now_.steelTo[ForExport] += sent;
    int paid = int(mul(1000, sent, std::max<int64_t>(1, owed)));
    paid_ += (paid - paid_ + (paid > paid_ ? 29 : -29)) / 30;
    for (size_t i = 0; i < D.routes.size(); ++i) {
        auto& r = D.routes[i];
        if (!running(int(i))) continue;
        const int64_t due = asked(i, now_.month);
        if (due < 0) {                                          // it is we who deliver
            const int64_t n = sold(i) / dim;
            if (r.design < 0) stock_[r.mat] -= n, now_.imported[r.mat] -= n;        // weapons go when the day's work is done: shops()
            continue;
        }
        int64_t kg = due / dim;
        kg = trades() ? part(kg, bought(r)) : part(kg, 1000 - part(r.pay, 1000 - std::min(1000, paid_)));
        if (flow_[i] >= 0) kg = part(kg, flow_[i]);
        if (r.design >= 0) { depot_[size_t(r.design)] += kg, now_.shipped[r.design] += kg; continue; }
        stock_[r.mat] += kg, now_.imported[r.mat] += kg;
    }

    // Hands in the mines, steelworks and chemical works.
    int64_t hands = part(std::min<int64_t>(std::max<int64_t>(1000, hours()), mul(hours(), workers(Base), std::max<int64_t>(1, needBase()))), 1000 - slack());

    // Coal goes to whoever keeps the rest moving, then to industry, then to stoves.
    int64_t mined = part(part(capacity(Mines) / dim, hands), railShare_[LoadCoal]);
    ++now_.limitPlant[Mines][railShare_[LoadCoal] < 990 ? ByRail : hands < 990 ? ByLabour : ByFloor];
    add(Coal, mined);
    use(Coal, part(mined, D.get("mines_own_coal")));
    use(Coal, mul(D.get("coal_railway") / dim, now_.railDone + 1, now_.railWant + 1));
    int64_t cold = date.month >= 11 || date.month <= 2 ? 1500 : date.month >= 5 && date.month <= 9 ? 600 : 1000;
    int64_t stoves = part(part(D.get("coal_homes"), left()) / dim, cold), steelwork = part(part(capacity(Steelworks) / dim, hands), railShare_[LoadIndustry]);
    // German ore is poor: the more of it goes into the furnaces of the Reich, the less steel comes out.
    int64_t home = 0;
    for (size_t r = 0; r < work_.size(); ++r) if (D.regions[r].held > 0) home += int64_t(D.regions[r].share[OreMines]) * work_[r] / 1000;
    const int64_t lean = mul(part(D.capacity[OreMines], home) + capacity_[OreMines] - D.capacity[OreMines], 1000, std::max<int64_t>(1, part(capacity(Steelworks), D.get("ore_per_steel"))));
    steelwork = part(steelwork, 1000 - part(std::clamp<int64_t>(lean - D.get("lean_ore"), 0, 500), D.get("lean_loss")));
    // Before a war the works make what is ordered: what the market takes, and on top of it the state's arms, which lift them out of a slump.
    if (peace_.on && !D.market.at.empty()) steelwork = std::min(steelwork, (part(D.capacity[Steelworks], D.market(now_.month)) + mul(sum(order_, ForShips + 1), 1000, D.get("rolled"))) / dim);
    int64_t oilwork = part(capacity(Synthetic) / dim, hands);
    if (lab_.plant[Synthetic]) oilwork = part(oilwork, 1000 + lab_.plant[Synthetic]);
    // Power stations grow with the works they feed, where the row coal_by_floor says how much of their coal does.
    const int64_t grown = D.get("coal_by_floor", 0), power = grown ? part(D.get("coal_power"), 1000 - grown + mul(grown, sum(floor_, kShops), std::max<int64_t>(1, sum(D.floor, kShops)))) : D.get("coal_power");
    int64_t wants[4] = {part(D.power.at.empty() ? power : part(power, D.power(now_.month)), left()) / dim, part(steelwork, D.get("coal_per_steel")) + part(oilwork, D.get("coal_per_oil")), D.get("coal_export") / dim, stoves}, got[4];
    static const int first[4] = {1000, 800, 500, 300};
    divide(wants, first, 4, std::max<int64_t>(0, std::min(stock_[Coal], mined + stock_[Coal] / 20)), got);
    for (int64_t g : got) use(Coal, g);
    power_ += int((int64_t(1000) * got[0] / std::max<int64_t>(1, wants[0]) - power_) / 4);
    homeCoal_ += (mul(1000, got[3], stoves) - homeCoal_) / 15;
    int64_t coal = mul(1000, got[1], std::max<int64_t>(1, wants[1]));

    // Ore and steel.
    add(Ore, part(part(capacity(OreMines) / dim, hands), railShare_[LoadIndustry]));
    int64_t steel = part(steelwork, coal), ore = part(steel, D.get("ore_per_steel"));
    // Works in occupied countries smelt ore of the neighbourhood as well, which the books of the Reich never held (LONG_STEEL).
    int64_t apart = 0;
    for (size_t r = 0; r < work_.size(); ++r) apart += int64_t(D.regions[r].share[Steelworks]) * work_[r] / 1000 * D.regions[r].ownOre / 1000;
    ore -= mul(ore, part(D.capacity[Steelworks], apart), std::max<int64_t>(1, capacity(Steelworks)));
    Limit why = railShare_[LoadIndustry] < 990 && railShare_[LoadIndustry] <= std::min(coal, hands) ? ByRail : coal < 990 && coal <= hands ? ByCoal : hands < 990 ? ByLabour : ByFloor;
    // What comes in can be used, as it did in the last half year; a start may say instead how much that is.
    int64_t flow = D.get("ore_flow");
    if (flow <= 0) {
        const size_t n = std::min<size_t>(6, months_.size());
        for (size_t i = months_.size() - n; i < months_.size(); ++i) flow += (months_[i].made[Ore] + months_[i].imported[Ore]) / int64_t(n);
        if (n < 6) flow = ore * dim;
    }
    int64_t oreHere = std::min(stock_[Ore], stock_[Ore] / std::max<int64_t>(1, D.get("ore_days")) + flow / dim);        // the last of a stock is hard to get at, and no works empties its yard
    if (ore > oreHere) steel = mul(steel, oreHere, ore), ore = oreHere, why = ByOre;
    use(Ore, ore), now_.made[Steel] += steel;
    steel = part(steel, D.get("rolled")), stock_[Steel] += steel;              // from here on finished steel
    ++now_.limitPlant[Steelworks][why];
    ++now_.limitPlant[OreMines][hands < 990 ? ByLabour : ByFloor];
    int64_t give = std::min(stock_[Steel], steel + stock_[Steel] / 60);
    // An urgent programme takes half as much again before the others are served; with two at once each gets half of that, and so on.
    int64_t share[kUses], rush = 0;
    for (int u = 0; u < kUses; ++u) rush += share[u] = int64_t(policy.steel[u]) * (1000 + urgency(policy, D, u)) / 1000;
    // A promise that was not kept is made good first, as far as a third more goes. While steel is free to all, half of it goes to whoever has
    // ordered, plan or no plan. Both ours.
    {
        const int64_t orders = std::max<int64_t>(1, sum(order_, kUses)), plan = std::max<int64_t>(1, rush);
        rush = 0;
        for (int u = 0; u < kUses; ++u) {
            if (quota_[u] > 0) share[u] += part(share[u], std::min<int64_t>(330, mul(170, arrears_[u], quota_[u])));
            if (!rationed_) share[u] = mul(share[u], 500000, plan) + mul(order_[u], 500000, orders);
            rush += share[u];
        }
    }
    const int64_t w = std::max<int64_t>(1, rush);
    use(Steel, give);
    for (int u = 0; u < kUses; ++u) {
        int64_t s = mul(give, share[u], w), most = s * D.get("steel_buffer_days");
        use_[u] += s, given_[u] += s;
        if (use_[u] > most) {                                   // what a branch cannot use goes back, less what it hides in its yards
            const int64_t back = part(use_[u] - most, D.get("steel_returned"));
            stock_[Steel] += back, now_.used[Steel] -= back, use_[u] = most;
        }
    }

    // Oil.
    int64_t oil = part(oilwork, coal);
    ++now_.limitPlant[Synthetic][coal < 990 ? ByCoal : hands < 990 ? ByLabour : ByFloor];
    int64_t light = std::clamp(policy.avgas, 0, 600), rest = D.get("synthetic_liquid") - light;
    add(Avgas, part(oil, light)), add(Petrol, part(oil, part(rest, policy.petrol))), add(Diesel, part(oil, part(rest, 1000 - policy.petrol)));
    int64_t crude = part(capacity(Refinery) / dim, hands);
    ++now_.limitPlant[Refinery][hands < 990 ? ByLabour : ByFloor];
    add(Avgas, part(crude, D.get("refinery_avgas"))), add(Petrol, part(crude, D.get("refinery_petrol")));
    add(Diesel, part(crude, D.get("refinery_diesel"))), add(FuelOil, part(crude, D.get("refinery_fueloil")));
    if (lab_.petrol) use(Petrol, std::min(lab_.petrol, stock_[Petrol] / 30));
    if (lab_.shells) for (Shell c : {LightGun, Armour}) { const int64_t n = std::min(lab_.shells / 2, shells_[c] / 30); shells_[c] -= n, now_.fired[c] += n; }
    // Rubber, light metal, powder; copper from home mines and scrap.
    int64_t chem = std::min(hands, int64_t(power_));
    add(Rubber, part(part(capacity(Buna) / dim, chem), 1000 + lab_.plant[Buna])), add(Aluminium, part(capacity(Smelters) / dim, chem)), add(Explosive, part(capacity(Powder) / dim, chem));
    for (Plant p : {Buna, Smelters, Powder}) ++now_.limitPlant[p][chem >= 990 ? ByFloor : chem == hands ? ByLabour : ByCoal];
    add(Copper, D.get("copper_home") / dim);
    use(Copper, mul(D.get("copper_civil") / dim, share[ForCivil] * 4, w));                          // at a quarter of the steel
    use(Rubber, D.get("rubber_civil") / dim + stock_[Rubber] / 120), use(Aluminium, stock_[Aluminium] / 90);
}

// ---- The shops ------------------------------------------------------------------------------------------------
void Economy::shops(int dim) {
    const Data& D = *data;
    int64_t today[kDesigns] = {};                               // finished and brought to the depots
    int64_t skilled = workers(Arms) - green_ / 2;
    // A bench stands still when its man goes home: a shorter week is less from every shop. Mines and furnaces work round the clock and take more men instead.
    int64_t hands = std::min<int64_t>(1000, mul(1000, skilled, std::max<int64_t>(1, needFloor())));
    int64_t pace = part(part(part(hands, 1000 - slack()), power_), haul());
    pace = part(part(part(pace, hours()), D.productivity(now_.month)), std::min(1000, region(kPlants)));
    const int64_t all = sum(floor_, kShops);
    Limit idle = hands < 960 ? ByLabour : power_ < 960 ? ByCoal : ByFloor;
    auto use = [&](Mat m, int64_t kg) { stock_[m] -= kg, now_.used[m] += kg; };
    for (int s = 0; s < kShops; ++s) {
        // Presses, armour plate, engines and foremen do not follow the floor for ever: past a share of the whole industry
        // only a third of what is added counts.
        const int64_t most = part(all, D.get("floor_useful_most")), useful = s == CivilShop || floor_[s] <= most ? floor_[s] : most + (floor_[s] - most) / 3;
        int64_t rm = part(part(useful, pace), 1000 - bombedShop_[s]) * 1000 / dim;              // Reichsmark of work today
        if (lab_.shop[s]) rm = part(rm, std::max(0, 1000 + lab_.shop[s]));                     // prototypes and tools for what is to come; and what the laboratories have made easier
        // Radios, optics, ball bearings and electrical gear come from the shops counted with the civilian branch.
        if (s >= GunShop && s <= Shipyard) rm = part(rm, 1000 - part(1000 - stores_, D.get("parts_share")));
        if (s == AmmoShop) {
            // Less metal to cut away is less work: the price follows the steel a round takes.
            int64_t per = D.steelShell(now_.month), price = mul(D.get("shell_price"), per, D.steelShell(kBase)), kg = rm * 1000 / std::max<int64_t>(1, price), full = kg;
            int64_t copper = part(per, D.copperShell(now_.month)), powder = D.get("powder_per_shell");
            Limit why = idle;
            auto cap = [&](int64_t have, int64_t each, Limit l) { if (each > 0 && part(kg, each) > have) kg = mul(have, 1000, each), why = l; };
            cap(use_[ForAmmo], per, BySteel), cap(std::max<int64_t>(0, stock_[Copper]) / 10, copper, ByCopper), cap(stock_[Explosive] / 5, powder, ByPowder);
            if (kg * 100 > full * 97) why = idle;
            now_.steelCould[ForAmmo] += part(full, per);
            use_[ForAmmo] -= part(kg, per), now_.steelTo[ForAmmo] += part(kg, per);
            use(Copper, part(kg, copper)), use(Explosive, part(kg, powder));
            int64_t w = std::max<int64_t>(1, sum(policy.shells, kShells));
            for (int c = 0; c < kShells; ++c) { int64_t n = mul(kg, policy.shells[c], w); shells_[c] += n, now_.shells[c] += n; }
            ++now_.limit[s][why];
            continue;
        }
        int64_t want = 0, best = 0;
        // The branch's steel goes to its models by what they would need: a goods wagon is nearly all steel, an engine half of it work.
        const int64_t pot = use_[s];
        int64_t heavy = 0;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && tooled_[i] > 0) heavy += tooled_[i] * D.designs[i].steel * 100 / std::max<int64_t>(1, D.designs[i].price);
        Limit why = idle;
        for (size_t i = 0; i < D.designs.size(); ++i) {
            auto& g = D.designs[i];
            if (g.shop != s || tooled_[i] <= 0) continue;
            int64_t price = g.learn ? g.price + mul(g.price, g.learn * 1000, g.learn * 1000 + made_[i]) : g.price;
            int64_t n = mul(mul(rm, tooled_[i], 1000), 1000, std::max<int64_t>(1, price));     // thousandths of a piece
            if (s == PlaneShop && peace_.fit) n = mul(n, 1000 - policy.spares, 900);         // the prices have a tenth for spares in them
            const int64_t full = n;
            int64_t copper = part(g.steel, D.copperArms(now_.month)) / (s == CivilShop || s == RailShop ? 4 : 1);
            Limit l = idle;
            auto cap = [&](int64_t have, int64_t each, Limit by) { if (each > 0 && part(n, each) > have) n = mul(std::max<int64_t>(0, have), 1000, each), l = by; };
            // Metals are common to all.
            cap(mul(pot, tooled_[i] * g.steel * 100 / std::max<int64_t>(1, g.price), std::max<int64_t>(1, heavy)), g.steel, BySteel), cap(stock_[Copper] / 10, copper, ByCopper);
            cap(stock_[Aluminium] / 10, g.aluminium, ByAluminium), cap(stock_[Rubber] / 10, g.rubber, ByRubber);
            want += full, best += n, now_.steelCould[s] += part(full, g.steel);
            if (n * 100 < full * 97 && full * price > 0) why = l;
            use_[s] -= part(n, g.steel), now_.steelTo[s] += part(n, g.steel);
            use(Copper, part(n, copper)), use(Aluminium, part(n, g.aluminium)), use(Rubber, part(n, g.rubber));
            made_[i] += n;
            if (g.build) { building_[i][std::min(13, g.build)] += n, now_.begun[i] += n; continue; }
            now_.built[i] += n, built(int(i), n);
            if (g.kind == Locomotive || g.kind == Wagon) ;      // counted into the railway at the end of the month
            else if (g.kind != CivilGoods) depot_[i] += n, today[i] = n;
        }
        if (want == 0) why = ByOrders;
        ++now_.limit[s][why];
    }
    int left = dim - dateOf(day_).day + 1;                      // ships are handed over through the month
    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].build) {
        int64_t n = building_[i][0] / left;
        building_[i][0] -= n, depot_[i] += n, now_.built[i] += n, built(int(i), n);
    }
    // What he sells or gives away by contract goes from the works, before the army has its share of the rest: what was finished today, or a part of what lies in store.
    for (size_t i = 0; i < D.routes.size(); ++i) if (const Route& r = D.routes[i]; r.design >= 0 && running(int(i))) if (const int64_t want = -asked(i, now_.month); want > 0) {
        const size_t k = size_t(r.design);
        const int64_t n = std::min(part(want, flow_[i] >= 0 ? flow_[i] : 1000) / dim, std::max(std::min(today[k], depot_[k]), sold(i) / dim));
        depot_[k] -= n, now_.shipped[k] -= n, today[k] -= std::min(today[k], n);
    }
}

// ---- What reaches the fronts ----------------------------------------------------------------------------------
int64_t Economy::issue(Kind k, int64_t want, int64_t* by) {
    int64_t got = 0;
    for (int pass = 1 << 30; got < want;) {                     // the newest first
        int best = -1, from = -(1 << 30);
        for (size_t i = 0; i < data->designs.size(); ++i) {
            auto& g = data->designs[i];
            if (g.kind == k && depot_[i] > 0 && g.from < pass && g.from >= from) from = g.from, best = int(i);
        }
        if (best < 0) break;
        int64_t n = std::min(want - got, depot_[best]);
        depot_[best] -= n, got += n;
        if (by) by[best] += n;
        pass = from;
        if (depot_[best] == 0 && got < want) pass = from + 1;   // another of the same age may still be there
    }
    return got;
}

void Economy::fronts(const Demand& d, Supply& s, int dim) {
    const Data& D = *data;
    const int move = railShare_[LoadArmy];
    static const int lag[kFronts] = {6, 4, 8, 9, 1};            // days on the way; ours
    auto ship = [&](int f, int what, int64_t n) { transit_[f][(day_ + lag[f]) & 15][what] += n; };

    for (int c = 0; c < kShells; ++c) {
        int64_t want[kFronts], got[kFronts];
        for (int f = 0; f < kFronts; ++f) want[f] = part(d.front[f].shells[c], move), now_.shellsAsked[c] += d.front[f].shells[c];
        divide(want, policy.front, kFronts, shells_[c] / 3, got);
        for (int f = 0; f < kFronts; ++f) shells_[c] -= got[f], now_.fired[c] += got[f], ship(f, c, got[f]);
    }

    // Fuel: a slice of the stock is issued each day, by shares; what one claim leaves the others may have, civilians excepted.
    for (int k = 0; k < kFuels; ++k) {
        const Mat m = Mat(Avgas + k);
        // What the railway cannot take to the front stays in the tanks, but it was asked for.
        int64_t want[kClaims] = {}, got[kClaims] = {}, stuck = 0, issue = std::max<int64_t>(0, stock_[m]) * 1000 / (int64_t(std::max(5, policy.release)) * (k == 0 ? D.get("avgas_reserve") : k == 2 ? D.get("diesel_reserve") : 1000));
        if (k < 3) for (auto& f : d.front) want[k == 0 ? ClaimAir : ClaimArmy] += part(f.fuel[k], move), stuck += f.fuel[k] - part(f.fuel[k], move);
        if (k < 3) now_.fuelAsked[k][k == 0 ? ClaimAir : ClaimArmy] += stuck;
        want[ClaimArmy] += k == 1 ? D.get("petrol_home_army") / dim : k == 2 ? D.get("diesel_home_army") / dim : 0;
        want[ClaimAir] += k == 0 ? D.get("avgas_training") / dim : k == 1 ? D.get("petrol_air_force") / dim : 0;
        want[ClaimNavy] = (k == 3 ? D.get("fueloil_navy") : k == 2 ? D.get("diesel_navy") : 0) / dim;
        want[ClaimCivil] = part(k == 1 ? D.get("petrol_civil") : k == 2 ? D.get("diesel_civil") : k == 3 ? D.get("fueloil_civil") : 0, left()) / dim;
        const int64_t w = std::max<int64_t>(1, sum(policy.fuel[k], kClaims));
        int64_t left = issue;
        for (int c = 0; c < kClaims; ++c) got[c] = std::min(want[c], mul(issue, policy.fuel[k][c], w)), left -= got[c];
        int64_t more[kClaims], extra[kClaims];
        for (int c = 0; c < kClaims; ++c) more[c] = c == ClaimCivil ? 0 : want[c] - got[c];
        divide(more, policy.fuel[k], kClaims, left, extra);
        for (int c = 0; c < kClaims; ++c) {
            got[c] += extra[c];
            stock_[m] -= got[c], now_.used[m] += got[c], now_.fuel[k][c] += got[c], now_.fuelAsked[k][c] += want[c];
        }
        if (k == 1 || k == 2) { auto& c = k == 1 ? civilPetrol_ : civilDiesel_; c += (mul(1000, got[ClaimCivil], std::max<int64_t>(1, want[ClaimCivil])) - c) / 20; }
        if (k < 3) {
            Claim c = k == 0 ? ClaimAir : ClaimArmy;
            int64_t fw[kFronts], fg[kFronts], have = got[c];
            for (int f = 0; f < kFronts; ++f) fw[f] = part(d.front[f].fuel[k], move);
            if (k == 0) have = std::max<int64_t>(0, have - mul(D.get("avgas_training") / dim, got[c], std::max<int64_t>(1, want[c])));
            else have = std::max<int64_t>(0, have - mul((k == 1 ? D.get("petrol_home_army") : D.get("diesel_home_army")) / dim, got[c], std::max<int64_t>(1, want[c])));
            divide(fw, policy.front, kFronts, have, fg);
            for (int f = 0; f < kFronts; ++f) ship(f, kShells + k, fg[f]);
        }
    }

    // Sorties: as many as the spirit sent out allows, and the machines with the squadrons.
    int64_t planes = 0;
    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind >= Fighter && D.designs[i].kind <= DiveBomber) planes += fielded_[i] / 1000;
    int64_t flights = part(planes, D.get("sorties_per_plane")), asked = 0;
    if (peace_.fit) flights = mul(flights, peace_.fit, 580);    // what a machine flies is measured in a year in which that many could
    for (auto& f : d.front) asked += f.fuel[0];
    for (int f = 0; f < kFronts; ++f) {
        int64_t fuel = transit_[f][day_ & 15][kShells], n = std::min(fuel / std::max<int64_t>(1, D.get("avgas_per_sortie")), mul(flights, d.front[f].fuel[0], std::max<int64_t>(1, asked)));
        int64_t w = std::max<int64_t>(1, sum(policy.air[f], kMissions));
        for (int m = 0; m < kMissions; ++m) s.front[f].sorties[m] = int32_t(mul(n, policy.air[f][m], w));
    }

    // Losses, then men and weapons to make them good.
    int64_t want[kFronts], got[kFronts];
    for (int f = 0; f < kFronts; ++f) {
        auto& q = d.front[f];
        for (size_t i = 0; i < D.designs.size(); ++i) {
            int64_t lost = std::min(fielded_[i], q.lost[i]);
            fielded_[i] -= lost, now_.lost[i] += lost;
            int64_t broken = std::min(fielded_[i], q.broken[i]);
            fielded_[i] -= broken, repair_[i][1] += broken;
        }
        // Nobody can fall who is not there.
        const int64_t dead = std::clamp<int64_t>(q.dead, 0, field_), hurt = std::clamp<int64_t>(q.hurt, 0, field_ - dead);
        field_ -= dead + hurt, service_[Army] -= dead + part(hurt, D.get("wounded_discharged"));
        now_.dead += dead, now_.hurt += hurt, now_.menAsked += q.men;
        hospital_[3] += part(hurt, lab_.heal ? std::min<int64_t>(1000 - D.get("wounded_discharged"), part(D.get("wounded_return"), 1000 + lab_.heal)) : D.get("wounded_return"));
        want[f] = part(std::max<int64_t>(0, q.men), move);
    }
    divide(want, policy.front, kFronts, ready_ / 4, got);
    for (int f = 0; f < kFronts; ++f) ready_ -= got[f], field_ += got[f], now_.replaced += got[f], ship(f, kShells + 3, got[f]);
    for (int k = 0; k < kKinds; ++k) {
        int64_t have = 0, w2 = 0;
        for (int f = 0; f < kFronts; ++f) w2 += want[f] = part(d.front[f].want[k], move);
        if (w2 == 0) continue;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind == k) have += depot_[i];
        divide(want, policy.front, kFronts, have / 5, got);     // a depot is not emptied in a day
        for (int f = 0; f < kFronts; ++f) {
            int64_t by[kDesigns] = {};
            issue(Kind(k), got[f], by);
            for (size_t i = 0; i < D.designs.size(); ++i) if (by[i]) shipments_.push_back({day_ + lag[f], int16_t(f), int16_t(i), by[i]}), fielded_[i] += by[i];
        }
    }

    // What left some days ago arrives.
    for (int f = 0; f < kFronts; ++f) {
        auto& t = transit_[f][day_ & 15];
        for (int c = 0; c < kShells; ++c) s.front[f].shells[c] = t[c];
        for (int k = 0; k < 3; ++k) s.front[f].fuel[k] = t[kShells + k];
        s.front[f].men = t[kShells + 3];
        std::fill(std::begin(t), std::end(t), 0);
    }
    size_t keep = 0;
    for (auto& p : shipments_) if (p.day <= day_) s.front[p.front].pieces[p.design] += p.amount; else shipments_[keep++] = p;
    shipments_.resize(keep);

    // Only German builders: whose work foreigners and prisoners must do is in nobody's hand here.
    s.railMetres = int32_t(mul(part(men_[Build] + women_[Build], policy.railTroops), D.get("rail_metres_per_1000"), 1000));
}

// ---- Divisions at home ----------------------------------------------------------------------------------------
void Economy::troops(const Demand&, Supply& s, int) {
    const Data& D = *data;
    for (auto& a : std::exchange(called_, {})) s.ready.push_back(a);
    s.cadre = std::exchange(cadre_, 0), s.given = std::exchange(parents_, {});
    // What is kept back for the divisions in the field, if they are to be filled first.
    int64_t menKept = 0, kept[kKinds] = {};
    if (policy.olds > 0) {
        menKept = part(std::max<int64_t>(0, establishment(kept) - field_), policy.olds);
        for (size_t i = 0; i < D.designs.size(); ++i) kept[D.designs[i].kind] -= fielded_[i];
        for (int64_t& k : kept) k = part(std::max<int64_t>(0, k), policy.olds);
    }
    const int64_t pace = peace_.on ? std::clamp<int64_t>(led() * 10 / 7, 500, 1000) : 1000;
    std::vector<int> row;                                       // his own first, as he has ranked them: they need not wait for what is kept back
    for (auto& k : works_) if (k.done < 0 && k.formation >= 0) row.push_back(k.formation);
    const size_t his = row.size();
    int taught = 0;                                             // of his that are at their drill today, in their order: instructor()
    for (size_t n = 0; n < formations_.size(); ++n) if (!his || std::find(row.begin(), row.begin() + long(his), int(n)) == row.begin() + long(his)) row.push_back(int(n));
    for (size_t at = 0; at < row.size(); ++at) {
        const size_t n = size_t(row[at]);
        const int64_t held = at < his ? 0 : 1;
        Formation& f = formations_[n];
        const Type& t = D.types[size_t(f.type)];
        const Pattern& w = D.patterns[size_t(f.pattern)];
        if (f.stage == Formation::Field && (day_ - D.begins) % 5 == 0 && f.trained < t.weeks * 7) ++f.trained;    // what the front teaches, at a price: see Replay
        if (f.stage != Formation::Forming && f.stage != Formation::Refit) continue;
        const bool stored = peace_.on && t.wave;
        int64_t men = stored ? 0 : std::max<int64_t>(0, std::min<int64_t>({full(w) - f.men, t.air ? w.men : std::max<int64_t>(0, ready_ - menKept * held) / 3, std::max(1, w.men / 10)}));
        f.men += int32_t(men);
        if (!t.air) ready_ -= men;
        int64_t need = 0, have = 0;                             // counted in marks, so that a tank weighs more than a rifle
        for (int k = 0; k < kKinds; ++k) if (w.need[k]) {
            int64_t full = int64_t(w.need[k]) * 1000, lack = full - f.have[k], depot = 0, worth = 0;
            for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind == k) depot += depot_[i], worth = D.designs[i].price;
            depot = std::max<int64_t>(0, depot - kept[k] * held);
            int64_t by[kDesigns] = {}, g = lack > 0 ? issue(Kind(k), std::min({lack, full / 10 + 1000, depot / 4}), by) : 0;
            for (size_t i = 0; i < D.designs.size(); ++i) fielded_[i] += by[i];
            f.have[k] += g;
            need += part(full, worth), have += part(std::min(full, f.have[k]), worth);
        }
        // Where there are too few officers, a year teaches what half a year should: ours.
        const int weeks = f.stage == Formation::Refit ? std::min(t.weeks, 6) : t.weeks, days = weeks * 7;
        // The grounds and instructors of the plan are full of the plan's divisions. What he raises besides has one staff to teach it: the first has it whole, the others what it can spare.
        const int64_t drill = at < his && f.trained < days && t.division ? pace * instructor(taught++) / 1000 : pace;
        if (f.men * 10 >= full(w) * 8 && (drill >= 1000 || day_ * drill / 1000 != (day_ + 1) * drill / 1000)) ++f.trained;
        int arms = need ? int(mul(1000, have, need)) : 1000;
        // A division is not formed until it has most of its weapons; it may go with fewer when it has waited long.
        bool fit = f.trained >= days && arms >= (f.trained >= days * 3 / 2 ? 600 : 850);
        if (policy.half && f.trained * 2 >= days && arms >= 450) fit = true;
        f.quality = arms;                                       // while it waits: how far it is armed
        if (!fit || stored) continue;
        f.quality = int32_t(mul(std::min(1000, 1000 * f.trained / std::max(1, days)), 400 + part(arms, 600), 1000));
        f.stage = Formation::Field, f.since = day_;
        if (!t.air) field_ += f.men;
        s.ready.push_back({int(n), f.type, f.quality});
    }
}
int Economy::enrol(int type) {
    const Data& D = *data;
    Formation f;
    f.type = int16_t(type), f.pattern = int16_t(D.pattern(type, day_)), f.number = int16_t(++raised_[type]), f.since = day_, f.stage = Formation::Field, f.trained = D.types[size_t(type)].weeks * 7;
    const Pattern& w = D.patterns[size_t(f.pattern)];
    f.men = int32_t(std::min<int64_t>(full(w), ready_)), ready_ -= f.men, field_ += f.men;
    int64_t need = 0, have = 0;
    for (int k = 0; k < kKinds; ++k) if (w.need[k]) {
        int64_t by[kDesigns] = {}, worth = 0;
        f.have[k] = issue(Kind(k), int64_t(w.need[k]) * 1000, by);
        for (size_t i = 0; i < D.designs.size(); ++i) { fielded_[i] += by[i]; if (D.designs[i].kind == k) worth = D.designs[i].price; }
        need += part(int64_t(w.need[k]) * 1000, worth), have += part(f.have[k], worth);
    }
    f.quality = need ? int32_t(mul(1000, have, need)) : 1000;
    formations_.push_back(f);
    return int(formations_.size()) - 1;
}
void Economy::disband(int n) {
    Formation& f = formations_[size_t(n)];
    if (f.stage == Formation::Gone) return;
    const Pattern& t = data->patterns[size_t(f.pattern)];
    const bool air = data->types[size_t(f.type)].air;
    if (f.stage == Formation::Field) {                          // it brings home its share of what is really there
        int64_t full[kKinds] = {};
        const int64_t men = establishment(full), back = air ? 0 : mul(field_, this->full(t), std::max<int64_t>(1, men));
        field_ -= back, ready_ += part(back, 900);
        for (size_t i = 0; i < data->designs.size(); ++i) {
            const int k = data->designs[i].kind;
            const int64_t n1 = std::min(fielded_[i], mul(fielded_[i], int64_t(t.need[k]) * 1000, std::max<int64_t>(1, full[k])));
            fielded_[i] -= n1, depot_[i] += n1;
        }
    } else if (!air) ready_ += f.men;                         // and one at home hands in what it has got; its weapons are found among those with the troops
    f.stage = Formation::Gone;
}
// Half to the works, half to the farms: where the furloughed divisions of the summer of 1940 were wanted. The split is ours.
void Economy::furlough(int64_t men) {
    men = std::clamp(men, -onLeave_, field_);
    onLeave_ += men, field_ -= men, service_[Army] -= men;
    men_[Arms] += men / 2, men_[Farm] += men - men / 2;
}
// A division is taken out of the line and made up again: men, weapons and the pattern of the day. `men`, `guns` and `tanks` are what it still has,
// thousandths of what it was built after. The less there is left of it, the longer it takes to be one again: three weeks to six.
void Economy::refit(int n, int men, int guns, int tanks) {
    Formation& f = formations_[size_t(n)];
    const Pattern& old = data->patterns[size_t(f.pattern)];
    const bool air = data->types[size_t(f.type)].air;
    if (f.stage != Formation::Field) return;
    men = std::clamp(men, 0, 1000), guns = std::clamp(guns < 0 ? men : guns, 0, 1000), tanks = std::clamp(tanks < 0 ? guns : tanks, 0, 1000);
    f.stage = Formation::Refit, f.since = day_, f.trained = part(21, men), f.men = int32_t(std::min(field_, part(old.men, men)));
    if (!air) field_ -= f.men;
    for (int k = 0; k < kKinds; ++k) f.have[k] = int64_t(old.need[k]) * (k == Rifle || k == MachineGun ? men : k >= LightTank && k <= TankHunter ? tanks : guns);
    if (data->patterns[size_t(f.pattern)].title.empty()) f.pattern = int16_t(data->pattern(f.type, day_));        // one after a player's own drawing stays what it is
}

int64_t Economy::taken(int month) const {
    // Those who came before the war came for wages. Of the others nobody comes from a land that was never held.
    const int64_t all = data->foreign(month), before = std::min(all, data->get("foreign_peace"));
    int64_t due = 0, held = 0;
    for (size_t i = 0; i < data->lands.size(); ++i) if (const Land& l = data->lands[i]; l.workers && l.since <= month) due += l.workers, held += l.workers * reached_[i] / 1000;
    return peace_.on ? before : before + (due ? mul(all - before, held, due) : 0);
}
int Economy::daysLeft(int n) const {
    const Formation& f = formations_[size_t(n)];
    if (f.stage != Formation::Forming && f.stage != Formation::Refit) return 0;
    const int weeks = data->types[size_t(f.type)].weeks;
    return std::max(1, (f.stage == Formation::Refit ? std::min(weeks, 6) : weeks) * 7 - f.trained);
}

// ---- One day --------------------------------------------------------------------------------------------------
Supply Economy::day(const Demand& demand) {
    const Date date = dateOf(day_);
    const int dim = daysIn(date.year, date.month);
    arrange();                                                  // also when there are none: what was moved for the last one is moved no more
    if (date.day == 1) monthBegins();
    Supply s;
    railway(demand, dim);
    materials(dim);
    shops(dim);
    fronts(demand, s, dim);
    troops(demand, s, dim);
    if (!works_.empty()) worked();
    // Bread: the grain in the barns is spread over the days to the next harvest.
    // Foreign workers and prisoners are given less than Germans, the forces more: both on top of the people of 1939.
    int64_t need = part(part(data->get("grain_need"), peace_.people), left()) / dim, days = std::max(15, dayOf({date.year + (date.month >= 8), 8, 10}) - day_);
    need += (part(sum(foreign_, kPools), data->get("foreign_food")) + part(sum(service_, kServices), data->get("forces_food"))) * data->get("grain_head") / dim;
    now_.mouths += need;
    int64_t daily = data->buys ? now_.imported[Grain] / date.day : 0;       // what goes on coming in need not be kept in the barns
    // Where farmers hide the grain and sell it dear nobody keeps back for the spring: the barns are shared out as if the next harvest were nearer than it is, so bread is dearest in June.
    if (const int64_t near = data->get("grain_spread", 0)) days = std::max<int64_t>(15, days * near / 1000);
    // What is taken from others: the army lives off it where it stands, the rest goes to Germany. It follows history's figures as far
    // as the land is held; nobody orders it here.
    for (size_t i = 0; i < data->lands.size(); ++i) {
        const Land& l = data->lands[i];
        const int harvest = std::clamp((date.year - kHarvest) * 12 + date.month - 8, 0, kHarvests * 12 - 1) / 12;
        reached_[i] = std::max<int64_t>(reached_[i], held_[size_t(l.region)] >= 700 ? 1000 : held_[size_t(l.region)]);
        const int64_t kg = part(l.month[harvest] / dim, held_[size_t(l.region)]);
        now_.food[i] += kg, stock_[Grain] += kg, daily += kg;
    }
    int64_t eaten = std::min({need, stock_[Grain] / days + daily, part(need, 400 + part(railShare_[LoadFood], 600))});
    // And where the towns live from day to day a train that stands still is bread that nobody eats.
    if (const int64_t trains = data->get("bread_by_rail", 0)) eaten = part(eaten, 1000 - part(1000 - std::min(1000, railShare_[LoadFood]), trains));
    stock_[Grain] -= std::max<int64_t>(0, eaten), now_.used[Grain] += eaten;
    ration_ += int((mul(1000, eaten, need) - ration_) / 20);
    ++day_;
    if (date.day == dim) monthEnds();
    if (!echoes_.empty()) echo();
    return s;
}

void Economy::monthEnds() {
    const Data& D = *data;
    int64_t goods = 0;                                          // thousands of marks the civilian branch turned out
    for (size_t i = 0; i < D.designs.size(); ++i) {
        auto& g = D.designs[i];
        if (g.kind == Locomotive) locomotives_ += now_.built[i] / 1000;
        if (g.kind == Wagon) wagons_ += now_.built[i] / 1000;
        if (g.kind == CivilGoods) goods += now_.built[i] / 1000;
    }
    // Machines and tools for industry, stores without a line of their own for the forces, then households.
    int64_t want[3] = {part(sum(floor_, kShops), D.get("machine_need")), mul(sum(service_, kServices), D.get("stores_per_man"), 1000), D.get("civil_goods_1939")}, got[3];
    static const int first[3] = {5, 4, 2};
    divide(want, first, 3, goods, got);
    machines_ += (mul(1000, got[0], std::max<int64_t>(1, want[0])) - machines_) / 3, stores_ += (mul(1000, got[1], std::max<int64_t>(1, want[1])) - stores_) / 3;
    civilGoods_ += (mul(1000, got[2], std::max<int64_t>(1, want[2])) - civilGoods_) / 3;
    // How people live: food, what the shops and craftsmen can offer, warmth, and getting about.
    int64_t trades = std::min<int64_t>(1000, mul(1000, workers(Civil), D.get("civil_workers")));
    int64_t c = part(ration_, 400) + part(std::min<int64_t>(1000, civilGoods_), 200) + part(trades, 250) + part(homeCoal_, 100) + part(std::min<int64_t>(1000, (civilPetrol_ + civilDiesel_) / 2), 50);
    // In peace much of what people eat and wear is bought abroad, and who has no work lives on little.
    if (peace_.on) c -= part(1000 - met(FromFood), 250) + part(1000 - met(FromFibres), 200) + mul(peace_.idle, 1, 60000);
    c += (int(D.get("week_usual", 48)) - policy.week) * 4;      // an hour at home is worth something too, against the week they are used to. Ours
    // Lorries that his own trade, works and farms are to have of what is made (a route that takes some out for nothing, without an end): who keeps them back feels it at home. Ours.
    if (const int64_t home = D.get("trucks_home", 0)) for (size_t i = 0; i < D.routes.size(); ++i) if (const Route& r = D.routes[i]; r.dial && r.design >= 0 && !r.price && D.designs[size_t(r.design)].kind == Truck && r.month[0] < 0 && r.until == 1 << 20)
        c += part(std::clamp<int64_t>(policy.route[i] - 1000, -1000, 500), home);
    comfort_ = int32_t(std::clamp<int64_t>(c, 0, 1000));
    for (int u = 0; u < kUses; ++u) {                           // who has all he can work is owed nothing
        const bool full = use_[u] * 10 >= mul(given_[u], D.get("steel_buffer_days") * 9, std::max(1, now_.days));
        arrears_[u] = full ? 0 : std::clamp<int64_t>(arrears_[u] + quota_[u] - given_[u], 0, quota_[u] * 3), given_[u] = 0;
    }
    fill(now_);
    months_.push_back(now_);
    now_ = {}, now_.month = months_.back().month + 1;           // what is seized before the next morning belongs to the next month
}

// Everything that is a state and not a flow.
void Economy::fill(Month& m) const {
    const Data& D = *data;
    for (size_t i = 0; i < D.designs.size(); ++i) m.held[i] = depot_[i] + fielded_[i];
    std::copy(stock_, stock_ + kMats, m.stock), std::copy(shells_, shells_ + kShells, m.shellStock);
    m.stock[Steel] += sum(use_, kUses);
    std::copy(floor_, floor_ + kShops, m.floor);
    for (int p = 0; p < kPlants; ++p) m.capacity[p] = capacity(Plant(p));
    std::copy(men_, men_ + kPools, m.men), std::copy(women_, women_ + kPools, m.women), std::copy(foreign_, foreign_ + kPools, m.foreign);
    std::copy(service_, service_ + kServices, m.service);
    m.railWant /= 1000, m.railDone /= 1000, m.ration = ration_, m.comfort = comfort_, m.machines = int32_t(machines_), m.stores = int32_t(stores_);
    m.hands[0] = needFloor(), m.hands[1] = needBase();
    m.earned = trades() ? peace_.earned : 0, m.exchange = peace_.exchange, m.money = policy.money, m.week = policy.week, m.idle = peace_.idle, m.reserve = reserve(), m.outlay = peace_.outlay, m.debt = peace_.debt, m.prices = peace_.prices;
    for (int k = 0; k < kAbroad; ++k) {
        m.spent[k] = peace_.spent[k][Free] + peace_.spent[k][Clearing], m.wanted[k] = peace_.want[k][Free] + peace_.want[k][Clearing];
        m.freeSpent[k] = peace_.spent[k][Free], m.freeWanted[k] = peace_.want[k][Free];
    }
    m.freeEarned = trades() ? peace_.freeEarned : 0, m.clearing = peace_.clearing;
    m.fit = peace_.fit, m.officers = peace_.officers, m.led = led(), m.courses = sum(peace_.course, 3), m.labour = peace_.labour, m.rationed = rationed_, m.ordered = rationed_ ? 0 : sum(order_, kUses);
    std::copy(peace_.reserve, peace_.reserve + kReserves, m.reserves), std::copy(quota_, quota_ + kUses, m.quota), std::copy(arrears_, arrears_ + kUses, m.arrears);
    m.lootedWagons = looted_[0], m.lootedLocomotives = looted_[1];
    m.seizedWorks = 0;
    for (size_t r = 0; r < work_.size() && r < 63; ++r) if (!D.regions[r].taken.empty() && work_[r] >= 50) m.seizedWorks |= int64_t(1) << r;
    for (int p = 0; p < kPlants; ++p) {
        int64_t s = 0;
        for (size_t r = 0; r < work_.size(); ++r) if (!D.regions[r].taken.empty()) s += int64_t(D.regions[r].share[p]) * work_[r] / 1000;
        m.occupied[p] = std::min<int64_t>(1000, mul(1000, part(part(D.capacity[p], s), 1000 - bombed_[p]), std::max<int64_t>(1, m.capacity[p])));
    }
    m.divisions = m.forming = m.waiting = 0;
    int64_t days = 0, wantDays = 0;
    for (auto& f : formations_) {
        const Type& t = D.types[size_t(f.type)];
        if (!t.division) continue;
        m.divisions += f.stage == Formation::Field;
        if (f.stage == Formation::Field) days += std::min(f.trained, t.weeks * 7), wantDays += t.weeks * 7;
        if (f.stage == Formation::Forming || f.stage == Formation::Refit) ++m.forming, m.waiting += f.trained >= t.weeks * 7;
    }
    // The field army against its establishment. Weapons count by their price, so that a tank weighs more than a rifle.
    int64_t full[kKinds] = {}, have[kKinds] = {}, worth[kKinds] = {}, need = 0, there = 0;
    const int64_t men = establishment(full);
    for (size_t i = 0; i < D.designs.size(); ++i) have[D.designs[i].kind] += fielded_[i], worth[D.designs[i].kind] = std::max(worth[D.designs[i].kind], D.designs[i].from <= D.begins ? D.designs[i].price : 1);
    for (int k = 0; k < kKinds; ++k) need += part(full[k], worth[k]), there += part(std::min(full[k], have[k]), worth[k]);
    m.lacking = std::max<int64_t>(0, men - field_);
    m.manned = int32_t(men > 0 ? std::min<int64_t>(1000, mul(1000, field_, men)) : 1000);
    m.armed = int32_t(need > 0 ? mul(1000, there, need) : 1000);
    int64_t asked = 0, sent = 0, worst = 1000;
    for (int c = 0; c < kShells; ++c) asked += m.shellsAsked[c], sent += m.fired[c];
    for (int c = 0; c < kShells; ++c) if (m.shellsAsked[c] * 25 > asked) worst = std::min(worst, mul(1000, m.fired[c], m.shellsAsked[c]));
    const int64_t shells = asked > 0 ? (mul(1000, sent, asked) + worst) / 2 : 1000;             // a gun without its own shells is not helped by others
    const int64_t wanted = m.fuelAsked[1][ClaimArmy] + m.fuelAsked[2][ClaimArmy], given = m.fuel[1][ClaimArmy] + m.fuel[2][ClaimArmy];
    const int64_t fuel = wanted > 0 ? mul(1000, given, wanted) : 1000, air = m.fuelAsked[0][ClaimAir] > 0 ? mul(1000, m.fuel[0][ClaimAir], m.fuelAsked[0][ClaimAir]) : 1000;
    m.supplied = int32_t((shells * 6 + fuel * 4) / 10);
    // What it is all worth in the field; the weights are ours.
    m.drilled = int32_t(wantDays > 0 ? mul(1000, days, wantDays) : 1000);
    m.power = int32_t(part(part(part(part(m.divisions * 1000, m.manned), 250 + part(m.armed, 750)), 400 + part(m.supplied, 600)), 400 + part(m.drilled, 600)) / 1000);
    int64_t planes = 0;
    for (int k : {Fighter, Heavyfighter, Bomber, DiveBomber}) planes += have[k] / 1000;
    m.planes = int32_t(part(planes, air));
}

Demand Economy::onTheWay() const {
    Demand d;
    for (int f = 0; f < kFronts; ++f) for (auto& t : transit_[f]) {
        for (int c = 0; c < kShells; ++c) d.front[f].shells[c] += t[c];
        for (int k = 0; k < 3; ++k) d.front[f].fuel[k] += t[kShells + k];
        d.front[f].men += t[kShells + 3];
    }
    for (auto& p : shipments_) d.front[p.front].want[data->designs[size_t(p.design)].kind] += p.amount;
    return d;
}

// What `urgent` adds to a use's share, thousandths. It is worth less the more programmes bear the word. Ours.
int64_t urgency(const Policy& policy, const Data& D, int use) {
    static const int of[kProgrammes] = {ForAmmo, ForTanks, ForPlanes, ForShips, ForRail};
    int n = 0;
    bool this_ = false;
    for (int i = 0; i < kProgrammes; ++i) if (policy.urgent >> i & 1) ++n, this_ |= of[i] == use;
    return (this_ ? D.get("urgent_share") / n / n : 0) + policy.first[use];
}
int64_t Economy::appetite(Shop s) const {
    const Data& D = *data;
    const int month = monthOf(day_);
    int64_t floor = floor_[s];
    for (auto& m : floorComing_) floor += m[s];
    if (!months_.empty()) return mul(months_.back().steelCould[s], floor, std::max<int64_t>(1, floor_[s]));
    // Before the first month is over there is only the floor to go by.
    const int64_t rm = part(floor, D.productivity(month)) * 1000;                   // Reichsmark of work a month
    if (s == AmmoShop) return mul(rm * 1000 / std::max<int64_t>(1, mul(D.get("shell_price"), D.steelShell(month), D.steelShell(kBase))), D.steelShell(month), 1000);
    int64_t kg = 0;
    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && tooled_[i] > 0) kg += mul(mul(rm, tooled_[i], 1000), D.designs[i].steel, std::max<int64_t>(1, D.designs[i].price));
    return kg;
}

// ---- The conference -------------------------------------------------------------------------------------------
namespace {
Office officeOf(int use) {
    static const Office of[kUses] = {OfArmy, OfArmy, OfArmy, OfArmy, OfAir, OfNavy, OfRailway, OfPeople, OfBuilding, OfTrade};
    return of[use];
}
std::string thousand(int64_t v) {                               // 1234567 as 1,234,567
    std::string t = std::to_string(v);
    for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ",");
    return t;
}
}  // namespace
Conference conference(const Economy& e, const Policy& p) {
    const Data& D = *e.data;
    Conference c;
    const Month m = e.months().empty() ? e.now() : e.months().back();
    c.steel = part(m.made[Steel] > 0 ? m.made[Steel] : part(D.capacity[Steelworks], 850), D.get("rolled")) + e.stock(Steel) / 2;        // the stock is given out in sixty days
    // What each could use, and something more, since everybody knows that he will be cut: ours.
    int64_t need[kUses] = {};
    for (int s = 0; s < kShops; ++s) need[s] = e.appetite(Shop(s));
    need[ForAmmo] = part(need[ForAmmo], 1000 + std::max(0, 1000 - m.supplied));
    for (int u : {ForGuns, ForTanks, ForTrucks}) need[u] = part(need[u], 1000 + 2 * std::max(0, 1000 - m.armed));
    if (m.railWant > 0) need[ForRail] = part(need[ForRail], 2000 - 1000 * int64_t(m.railDone) / m.railWant);
    need[ForCivil] = part(need[ForCivil], 1000 + std::max(0, 1000 - m.comfort));
    need[ForExport] = D.get("export_steel"), need[ForBuilding] = std::max(D.get("upkeep_steel") * 2, e.builders() * D.get("steel_per_builder"));
    int64_t all = 0, w = 0;
    for (int u = 0; u < kUses; ++u) c.office[officeOf(u)].asks += part(need[u], D.get("asked_over"));
    for (auto& o : c.office) all += o.asks;
    if (all * 100 < c.steel * 115) for (auto& o : c.office) o.asks = mul(o.asks, c.steel * 115 / 100, std::max<int64_t>(1, all));
    int64_t share[kUses], gets[kUses], lack[kUses] = {};
    for (int u = 0; u < kUses; ++u) w += share[u] = int64_t(p.steel[u]) * (1000 + urgency(p, D, u)) / 1000;
    for (int u = 0; u < kUses; ++u) c.office[officeOf(u)].gets += c.gets[u] = gets[u] = mul(c.steel, share[u], std::max<int64_t>(1, w));
    for (int u = 0; u < kUses; ++u) c.office[officeOf(u)].owed += e.arrears(u);
    // In one line, what is not made for want of steel. More than the floor can work would not be made in any case.
    for (int s = 0; s < kShops; ++s) lack[s] = std::max<int64_t>(0, e.appetite(Shop(s)) - gets[s]);
    auto per = [&](Shop s, Kind a, Kind b) {                    // pieces of a kind that the missing steel would make, as the shop builds now
        int64_t kg = 0, n = 0;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s) kg += m.built[i] * D.designs[i].steel / 1000, n += D.designs[i].kind >= a && D.designs[i].kind <= b ? m.built[i] : 0;
        return kg > 0 ? mul(lack[s], n, kg) / 1000 : 0;
    };
    for (int o = 0; o < kOffices; ++o) {
        auto& q = c.office[o];
        std::string text;
        auto miss = [&](int64_t n, const char* one, const char* many) { if (n > 0) text += (text.empty() ? "" : ", ") + thousand(n) + " " + (n == 1 ? one : many); };
        if (o == OfArmy) {
            const int64_t kt = mul(lack[ForAmmo], 1000, std::max<int64_t>(1, D.steelShell(m.month))) / 1000000;
            miss(kt * 1000, "tonnes of shells", "tonnes of shells"), miss(per(TankShop, LightTank, TankHunter), "tank", "tanks"), miss(per(GunShop, FieldGun, SiegeGun), "gun", "guns"), miss(per(TruckShop, Truck, Truck), "lorry", "lorries");
        } else if (o == OfAir) miss(per(PlaneShop, Fighter, OtherPlane), "aircraft", "aircraft");
        else if (o == OfNavy) {
            std::string many = D.names.boats;
            if (!D.names.german) many[0] = char(std::tolower(static_cast<unsigned char>(many[0])));
            miss(per(Shipyard, Submarine, Submarine), many.substr(0, many.size() - 1).c_str(), many.c_str());
        }
        else if (o == OfRailway) miss(per(RailShop, Wagon, Wagon), "goods wagon", "goods wagons"), miss(per(RailShop, Locomotive, Locomotive), "locomotive", "locomotives");
        const int64_t open = std::max<int64_t>(0, q.asks - q.gets);
        if (o <= OfRailway) q.without = text.empty() ? "Its factories have all the steel they can use." : "Missing each month: " + text + ".";
        else if (o == OfTrade) {                                // what then stays away is what the rules take off the routes
            const int64_t paid = std::min<int64_t>(1000, mul(1000, gets[ForExport], std::max<int64_t>(1, need[ForExport])));
            int64_t ore = 0, oil = 0;
            for (size_t i = 0; i < D.routes.size(); ++i) {
                auto& r = D.routes[i];
                if (!e.running(int(i))) continue;
                const int64_t kg = part(part(part(r.month[dateOf(e.today()).month - 1], r.scale.at.empty() ? 1000 : r.scale(m.month)), r.pay), 1000 - paid);
                if (r.mat == Ore) ore += kg; else if (r.mat == Petrol || r.mat == Diesel || r.mat == Avgas || r.mat == FuelOil) oil += kg;
            }
            miss(ore / 1000000 * 1000, "tonnes of ore", "tonnes of iron in ore"), miss(oil / 1000000 * 1000, "tonnes of oil", "tonnes of oil");
            if (D.buys) q.without = paid > 990 ? "All exports are delivered." : std::to_string((1000 - paid) / 10) + " % of the exports cannot be made, and we earn that much less.";
            else q.without = text.empty() ? "The neutral countries are paid in full." : "Not paid for, and not delivered, each month: " + text + ".";
        } else if (o == OfBuilding) q.without = gets[ForBuilding] < D.get("upkeep_steel") ? "Not even repairs are covered: the factories are falling into disrepair." : open * 50 < q.asks ? "Building has all the steel its workers can use." : "Repairs are covered; the new oil, powder and rubber plants come later.";
        else q.without = lack[ForCivil] * 20 < e.appetite(CivilShop) ? "Shops and households are served." : std::to_string(100 * lack[ForCivil] / std::max<int64_t>(1, e.appetite(CivilShop))) + " % of the machines and tools for factories, and of the stoves, pots and radios for the people, are not made.";
    }
    return c;
}
Policy allot(const Economy& e, Policy p, const int64_t (&steel)[kOffices]) {
    const Conference c = conference(e, p);
    int64_t w = 0, before[kUses];
    for (int u = 0; u < kUses; ++u) w += before[u] = int64_t(p.steel[u]) * (1000 + urgency(p, *e.data, u)) / 1000;
    for (int64_t& b : before) b = mul(c.steel, b, std::max<int64_t>(1, w));
    for (int u = 0; u < kUses; ++u) {
        const Office o = officeOf(u);
        // An office divides what it gets as it did before; one that had nothing goes by what its shops could work.
        int64_t had = 0, could = 0;
        for (int k = 0; k < kUses; ++k) if (officeOf(k) == o) had += before[k], could += k < kShops ? e.appetite(Shop(k)) : 1;
        const int64_t now = had > 0 ? mul(steel[o], before[u], had) : mul(steel[o], u < kShops ? e.appetite(Shop(u)) : 1, std::max<int64_t>(1, could));
        p.steel[u] = int(std::max<int64_t>(0, now) / 100 / (1000 + urgency(p, *e.data, u)));   // in hundreds of tonnes: only proportions count
        if (u < kShops && std::llabs(now - before[u]) * 100 > before[u]) p.floor[u] = int(std::clamp<int64_t>(before[u] > 0 ? mul(std::max(1, p.floor[u]), now, before[u]) : 30, 1, 100000));      // floor to work it
    }
    return p;
}

Economy project(const Economy& e, const Policy& p, int days, const Demand& daily) {
    Economy c = e;
    c.policy = p;
    for (int i = 0; i < days; ++i) c.day(usual(c, daily));
    return c;
}
Demand usual(const Economy& e, Demand daily) {
    if (!e.peace()) return daily;
    for (auto& f : daily.front) f.men = 0;
    daily.front[Home].men = std::max<int64_t>(0, e.establishment() - e.field()) / 15;
    return daily;
}

// One walk over the state, for the hash, for saving and for loading. Everything the next day depends on is here.
namespace {
struct Hasher {
    uint64_t h = 1469598103934665603ull;
    template <class T> void raw(T* p, size_t n) { auto b = reinterpret_cast<const uint8_t*>(p); for (size_t i = 0; i < n * sizeof(T); ++i) h = (h ^ b[i]) * 1099511628211ull; }
    template <class T> void list(std::vector<T>& v) { uint64_t n = v.size(); raw(&n, 1), raw(v.data(), v.size()); }
};
struct Writer {
    std::vector<uint8_t> out;
    template <class T> void raw(T* p, size_t n) { auto b = reinterpret_cast<const uint8_t*>(p); out.insert(out.end(), b, b + n * sizeof(T)); }
    template <class T> void list(std::vector<T>& v) { uint64_t n = v.size(); raw(&n, 1), raw(v.data(), v.size()); }
};
struct Reader {
    const std::vector<uint8_t>& in;
    size_t at = 0;
    bool ok = true;
    template <class T> void raw(T* p, size_t n) { if (!ok || n * sizeof(T) > in.size() - at) { ok = false; return; } if (n) std::memcpy(p, in.data() + at, n * sizeof(T)), at += n * sizeof(T); }
    template <class T> void list(std::vector<T>& v) { uint64_t n = 0; raw(&n, 1); if (!ok || n > (in.size() - at) / sizeof(T)) { ok = false; return; } v.resize(size_t(n)), raw(v.data(), v.size()); }
};
}  // namespace
template <class A> void Economy::visit(A& a) {
    auto all = [&](auto&... x) { (a.raw(&x, 1), ...); };        // plain integers and arrays of them: no gaps between
    all(day_, stock_, use_, shells_, capacity_, coming_, floor_, floorComing_, tooled_, tooling_, made_, depot_, fielded_, building_, repair_, bombed_, bombedShop_);
    all(men_, women_, foreign_, green_, service_, training_, ready_, hospital_, field_, railShare_, power_, comfort_, ration_, paid_, wagons_, locomotives_);
    all(homeCoal_, civilGoods_, civilPetrol_, civilDiesel_, machines_, stores_, transit_, raised_, looted_, onLeave_, reached_, quota_, given_, arrears_, order_, plan_, rationed_, over_);
    a.raw(&peace_, 1);
    a.list(held_), a.list(work_), a.list(route_), a.list(flow_), a.list(cohort_), a.list(known_), a.list(begun_), a.list(settled_), a.list(his_);
    std::vector<int64_t> flat;                                  // what has gaps goes out number by number
    for (auto& x : ::nation::list(policy, *data)) flat.push_back(x.second);
    a.list(flat);
    size_t n = 0;
    for (auto& x : ::nation::list(policy, *data)) if (n < flat.size()) set(policy, *data, x.first, flat[n++]);
    flat.clear();
    for (auto& f : formations_) { flat.insert(flat.end(), {f.type, f.number, int64_t(f.stage), f.since, f.trained, f.men, f.quality, f.pattern, f.plan}); flat.insert(flat.end(), f.have, f.have + kKinds); }
    a.list(flat);
    formations_.resize(flat.size() / (9 + kKinds));
    for (size_t i = 0; i < formations_.size(); ++i) {
        const int64_t* v = &flat[i * (9 + kKinds)];
        Formation& f = formations_[i];
        f.type = int16_t(v[0]), f.number = int16_t(v[1]), f.stage = Formation::Stage(v[2]), f.since = int32_t(v[3]), f.trained = int32_t(v[4]), f.men = int32_t(v[5]), f.quality = int32_t(v[6]);
        f.pattern = int16_t(v[7]), f.plan = int32_t(v[8]), std::copy(v + 9, v + 9 + kKinds, f.have);
    }
    flat.clear();
    for (auto& p : shipments_) flat.insert(flat.end(), {p.day, p.front, p.design, p.amount});
    a.list(flat);
    shipments_.resize(flat.size() / 4);
    for (size_t i = 0; i < shipments_.size(); ++i) shipments_[i] = {int32_t(flat[i * 4]), int16_t(flat[i * 4 + 1]), int16_t(flat[i * 4 + 2]), flat[i * 4 + 3]};
}
uint64_t Economy::hash() const {
    Hasher h;
    Economy c = *this;
    c.visit(h);
    if (!c.works_.empty() || !c.echoes_.empty()) h.list(c.works_), h.list(c.echoes_);
    return h.h;
}
// Models, divisions, regions and decisions are kept by their place in the tables: a save made with other tables means something else.
static uint64_t tables(const Data& d) {
    std::string all;
    for (auto& x : d.designs) if (!x.own) all += x.id + ' ';
    for (auto& x : d.types) all += x.id + ' ';
    for (auto& x : d.patterns) if (x.title.empty()) all += x.name + std::to_string(x.from) + ' ';
    for (auto& x : d.regions) all += x.id + ' ';
    for (auto& x : d.routes) all += x.id + ' ';
    for (auto& x : d.plan) all += x.id + ' ';
    for (auto& x : d.causes) all += x.word + ' ';
    for (auto& x : list(Policy{}, d)) if (x.first.rfind("mix.own:", 0)) all += x.first + ' ';
    all += std::to_string(sizeof(Month));                      // the books are kept as they lie in memory
    uint64_t h = 1469598103934665603ull;
    for (char c : all) h = (h ^ uint8_t(c)) * 1099511628211ull;
    return h;
}
std::vector<uint8_t> Economy::save() const {
    Writer w;
    uint64_t key = tables(*data);
    w.raw(&key, 1);
    Economy c = *this;
    c.visit(w), w.list(c.months_), w.raw(&c.now_, 1);           // the books last: they are for reading, not for reckoning
    if (!c.works_.empty() || !c.echoes_.empty()) w.list(c.works_), w.list(c.echoes_);                    // only a player has any, and files from before there were any have none
    return w.out;
}
bool Economy::load(const std::vector<uint8_t>& bytes, std::shared_ptr<const Data> d) {
    Economy e;
    e.data = std::move(d);
    Reader r{bytes};
    uint64_t key = 0;
    if (r.raw(&key, 1); !r.ok || key != tables(*e.data)) return false;
    e.visit(r), r.list(e.months_), r.raw(&e.now_, 1);
    if (r.ok && r.at < bytes.size()) r.list(e.works_), r.list(e.echoes_);
    if (!e.peace_.on && e.data->war) e.data = e.data->war;
    for (auto& w : e.works_) r.ok = r.ok && w.kind >= 0 && w.kind < Work::kWorks && w.what >= 0 && size_t(w.what) < (w.kind <= Work::Turn ? e.data->types.size() : w.kind == Work::Pieces ? size_t(kDesigns) : size_t(kShops)) && w.formation < int(e.formations_.size());
    e.arrange();
    if (!r.ok || r.at != bytes.size() || e.held_.size() != e.data->regions.size() || e.route_.size() != e.data->routes.size() || e.flow_.size() != e.data->routes.size() || e.cohort_.size() != e.data->cohorts.size()) return false;
    *this = std::move(e);
    return true;
}

// ---- By name --------------------------------------------------------------------------------------------------
namespace {
const char* const kUseId[kUses] = {"ammo", "guns", "tanks", "trucks", "planes", "ships", "rail", "civil", "building", "export"};
const char* const kPlantId[kPlants + 1] = {"mines", "oremines", "steelworks", "synthetic", "refinery", "buna", "smelters", "powder", "floor"};
const char* const kShellId[kShells] = {"small", "light", "heavy", "armour", "flak", "bombs"};
const char* const kFuelId[kFuels] = {"avgas", "petrol", "diesel", "fueloil"};
const char* const kClaimId[kClaims] = {"army", "air", "navy", "civil"};
const char* const kFrontId[kFronts] = {"east", "west", "north", "south", "home"};
const char* const kServiceId[kServices] = {"army", "air", "navy"};
const char* const kLoadId[kLoads] = {"army", "coal", "industry", "food"};
const char* const kMissionId[kMissions] = {"superiority", "support", "interdiction", "strategic"};
// One walk over every setting with its bounds, used to read, to write and to list them.
constexpr int64_t kMost = 1000000;                              // of a share: only proportions count
template <class F> void walk(Policy& p, const Data& d, F&& f) {
    std::string n;
    for (int i = 0; i < kUses; ++i) f(std::string("steel.") + kUseId[i], p.steel[i], 0, kMost);
    for (int i = 0; i < kShops; ++i) f(std::string("floor.") + kUseId[i], p.floor[i], 0, kMost);
    for (size_t i = 0; i < d.designs.size(); ++i) if (!d.designs[i].own) f("mix." + d.designs[i].id, p.mix[i], 0, kMost * 10);
    for (int i = 0; i <= kPlants; ++i) f(std::string("invest.") + kPlantId[i], p.invest[i], 0, kMost);
    for (int i = 0; i < kShells; ++i) f(std::string("shells.") + kShellId[i], p.shells[i], 0, kMost);
    f("avgas", p.avgas, 0, 600), f("petrol", p.petrol, 0, 1000), f("release", p.release, 5, 365);
    for (int k = 0; k < kFuels; ++k) for (int c = 0; c < kClaims; ++c) f(std::string("fuel.") + kFuelId[k] + "." + kClaimId[c], p.fuel[k][c], 0, kMost);
    for (int i = 0; i < kFronts; ++i) f(std::string("front.") + kFrontId[i], p.front[i], 0, kMost);
    for (int i = 0; i < kServices; ++i) f(std::string("callup.") + kServiceId[i], p.callup[i], 0, 1000000);
    f("oldest", p.oldest, 1880, 1930), f("youngest", p.youngest, 1880, 1930), f("protect", p.protect, 0, 1000), f("comb", p.comb, 0, 500000);
    for (int i = 0; i < kLoads; ++i) f(std::string("rail.") + kLoadId[i], p.rail[i], 0, kMost);
    f("railtroops", p.railTroops, 0, 1000);
    for (int i = 0; i < kFronts; ++i) for (int m = 0; m < kMissions; ++m) f(std::string("air.") + kFrontId[i] + "." + kMissionId[m], p.air[i][m], 0, kMost);
    for (size_t i = 0; i < d.types.size() && i < 16; ++i) f("raise." + d.types[i].id, p.raise[i], 0, 100), f("disband." + d.types[i].id, p.disband[i], 0, 100);
    for (size_t i = 0; i < d.types.size() && i < 16; ++i) if (d.types[i].becomes >= 0) f("convert." + d.types[i].id, p.convert[i], 0, 100);
    int programme = p.programme;
    f("programme", programme, 0, 1), p.programme = programme != 0;
    f("plan.most", p.most, 0, 99), f("plan.ahead", p.ahead, 0, 24);
    int half = p.half;
    f("half", half, 0, 1), p.half = half != 0;
    int cadre = p.cadre;
    f("cadre", cadre, 0, 1), p.cadre = cadre != 0;
    f("olds", p.olds, 0, 1000);
    f("urgent", p.urgent, 0, (1 << kProgrammes) - 1);
    static const char* const abroad[kAbroad] = {"food", "fibres", "ore", "oil", "metals", "rubber", "rest", "arms"};
    for (int i = 0; i < kAbroad; ++i) f(std::string("abroad.") + abroad[i], p.abroad[i], 0, kMost);
    for (size_t i = 0; i < d.routes.size() && i < size_t(kRoutes); ++i) if (d.routes[i].dial && !d.routes[i].late) f("route." + d.routes[i].id, p.route[i], 0, 3000);
    f("freeexport", p.dollars, 0, 1000);
    f("term", p.term, 6, 36), f("courses", p.courses, 0, 100000), f("cadets", p.cadets, 0, 6000), f("spares", p.spares, 0, 300), f("week", p.week, 36, 66), f("money", p.money, 200, 1500);
    for (size_t i = 0; i < d.routes.size() && i < size_t(kRoutes); ++i) if (d.routes[i].dial && d.routes[i].late) f("route." + d.routes[i].id, p.route[i], 0, 3000);
    for (size_t i = 0; i < d.designs.size(); ++i) if (d.designs[i].own) f("mix." + d.designs[i].id, p.mix[i], 0, kMost * 10);      // last of all: a dial is known by its place
}
}  // namespace
bool set(Policy& p, const Data& d, std::string_view key, int64_t value) {
    bool found = false;
    walk(p, d, [&](const std::string& n, auto& v, int64_t low, int64_t high) { if (!found && n == key) v = static_cast<std::remove_reference_t<decltype(v)>>(std::clamp(value, low, high)), found = true; });
    return found;
}
std::vector<std::pair<std::string, int64_t>> list(const Policy& p, const Data& d) {
    std::vector<std::pair<std::string, int64_t>> out;
    Policy q = p;
    walk(q, d, [&](const std::string& n, auto& v, int64_t, int64_t) { out.emplace_back(n, int64_t(v)); });
    return out;
}

// ---- What others see ------------------------------------------------------------------------------------------
int lasts(const Economy& e, const Month& u, Mat m) { return u.used[m] > 0 ? int(std::min<int64_t>(999, e.stock(m) * std::max(1, u.days) / u.used[m])) : 999; }
Might might(const Economy& e) {
    const Data& D = *e.data;
    const Month last = e.months().empty() ? e.now() : e.months().back(), now = e.now();
    Might m;
    m.steel = last.made[Steel], m.reserve = e.reserve(), m.divisions = now.divisions, m.forming = now.forming, m.fit = now.power;
    for (int s = 0; s < kServices; ++s) m.men += e.strength(Service(s));
    for (size_t i = 0; i < D.designs.size(); ++i) {
        const Kind k = D.designs[i].kind;
        if (k >= Fighter && k <= OtherPlane) m.aircraft += last.built[i];
        if (k >= Fighter && k <= DiveBomber) m.squadrons += now.held[i];
        if (k >= LightTank && k <= TankHunter) m.tanks += last.built[i], m.armour += now.held[i];
    }
    for (int64_t* v : {&m.aircraft, &m.squadrons, &m.tanks, &m.armour}) *v /= 1000;
    return m;
}
double Powers::at(std::string_view nation, std::string_view what, int month) const {
    const Point* before = nullptr;
    for (auto& p : points) if (p.nation == nation && p.what == what) {
        if (p.month >= month) return !before ? p.value : before->value + (p.value - before->value) * (month - before->month) / (p.month - before->month);
        before = &p;
    }
    return before ? before->value : -1;
}

namespace { int placeOf(const Policy& p, const Data& d, const std::string& key) { const auto all = list(p, d); for (size_t i = 0; i < all.size(); ++i) if (all[i].first == key) return int(i); return -1; } }
void Economy::weigh(int dial) {
    const Answer* last = nullptr;
    int64_t up = 1, down = 1, v = 0;
    bool any = false;
    for (auto& a : his_) if (a.dial == dial) { any = true, v = a.without; if (a.percent) up *= a.percent, down *= 100; else last = &a; }
    if (!any) return;
    if (last) v = last->value;
    else if (v > 0 && up != down) {                             // a small number moves by one at least, and is never nothing where something was
        const int64_t w = (v * up * 2 + down) / (down * 2);
        v = std::max<int64_t>(up > 0, w == v ? v + (up > down ? 1 : -1) : w);
    }
    set(policy, *data, ::nation::list(policy, *data)[size_t(dial)].first, v);
}
void Economy::rule(const std::string& key, int64_t value) {
    const int i = his_.empty() ? -1 : placeOf(policy, *data, key);
    bool any = false;
    for (auto& a : his_) if (a.dial == i) a.without = value, any = true;
    if (any) weigh(i); else set(policy, *data, key, value);
}
void Economy::answer(const std::string& key, int percent, int64_t value, int until) {
    const int i = placeOf(policy, *data, key);
    if (i < 0) return;
    int64_t without = ::nation::list(policy, *data)[size_t(i)].second;
    for (auto& a : his_) if (a.dial == i) without = a.without;
    if (!percent) std::erase_if(his_, [&](auto& a) { return a.dial == i && !a.percent && !a.step; });        // a second answer takes the place of the first
    his_.push_back({i, until, percent, 0, value, without}), weigh(i);
}
void Economy::lean(const std::string& key, int step, int percent, int64_t value) {
    const int i = placeOf(policy, *data, key);
    if (i < 0) return;
    int64_t without = ::nation::list(policy, *data)[size_t(i)].second;
    for (auto& a : his_) if (a.dial == i) without = a.without;
    std::erase_if(his_, [&](auto& a) { return a.dial == i && a.step; });
    if (step) his_.push_back({i, 1 << 30, percent, step, value, without});
    if (std::any_of(his_.begin(), his_.end(), [&](auto& a) { return a.dial == i; })) weigh(i); else set(policy, *data, key, without);
}
int Economy::leaning(const std::string& key) const {
    const int i = his_.empty() ? -1 : placeOf(policy, *data, key);
    for (auto& a : his_) if (a.dial == i && a.step) return a.step;
    return 0;
}
void Economy::expire() {
    for (size_t k = 0; k < his_.size();) {
        if (his_[k].until > day_) { ++k; continue; }
        const Answer a = his_[k];
        his_.erase(his_.begin() + long(k));
        if (std::any_of(his_.begin(), his_.end(), [&](auto& b) { return b.dial == a.dial; })) weigh(a.dial);
        else set(policy, *data, ::nation::list(policy, *data)[size_t(a.dial)].first, a.without);
    }
}
void Economy::sign(const Policy& p) {
    const auto was = ::nation::list(policy, *data), now = ::nation::list(p, *data);
    std::erase_if(his_, [&](auto& a) { return was[size_t(a.dial)].second != now[size_t(a.dial)].second; });
    policy = p, arrange();                                      // what goes first follows from his programmes alone
}
void Economy::resume(const Policy& p) {
    policy = p, arrange();
    const auto now = ::nation::list(p, *data);
    for (auto& a : his_) a.without = now[size_t(a.dial)].second;
    for (auto& a : his_) weigh(a.dial);
}
std::pair<int64_t, int64_t> Economy::dial(const std::string& key) const {
    const int i = placeOf(policy, *data, key);
    if (i < 0) return {-1, -1};
    const int64_t v = ::nation::list(policy, *data)[size_t(i)].second;
    for (auto& a : his_) if (a.dial == i) return {v, a.without};
    return {v, v};
}

// ---- The other powers -----------------------------------------------------------------------------------------
std::vector<Schedule::Arrival> Schedule::on(std::string_view nation, int day, int held) const {
    std::vector<Arrival> out;
    std::vector<std::string_view> done;
    const Date t = dateOf(day);
    const int dim = daysIn(t.year, t.month);
    for (size_t i = lines.size(); i-- > 0;) {                   // the latest rate before today counts
        auto& l = lines[i];
        if (l.nation != nation || l.day > day) continue;
        if (l.what.rfind("division:", 0) == 0) { if (l.day == day) out.push_back({l.what, l.amount, l.note}); continue; }
        if (std::find(done.begin(), done.end(), l.what) != done.end()) continue;
        done.push_back(l.what);
        int64_t month = part(l.amount, held), n = mul(month, t.day, dim) - mul(month, t.day - 1, dim);
        if (n > 0) out.push_back({l.what, n, l.note});
    }
    return out;
}

}  // namespace nation
