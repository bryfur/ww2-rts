// The economy itself. One day: railway, materials, shops, fronts, troops; decisions and slow changes on the first of
// each month. The rules in words, and which numbers are ours: docs/economy.md.
#include "nation/nation.hpp"
#include <algorithm>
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
const char* const kLimitName[kLimits] = {"factory floor", "steel", "copper", "aluminium", "rubber", "powder and explosives", "coal", "workers", "iron ore", "the railway", "nothing on order"};

// ---- Calendar -------------------------------------------------------------------------------------------------
namespace {
int serial(int y, int m, int d) {               // days since some fixed day, by the Gregorian rules
    y -= m <= 2;
    int era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy;
}
const int kStart = serial(1939, 9, 1);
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

int dayOf(Date d) { return serial(d.year, d.month, d.day) - kStart; }
int daysIn(int y, int m) { return serial(m == 12 ? y + 1 : y, m == 12 ? 1 : m + 1, 1) - serial(y, m, 1); }
Date dateOf(int day) {
    Date d{1939, 9, day + 1};
    while (d.day > daysIn(d.year, d.month)) { d.day -= daysIn(d.year, d.month); if (++d.month > 12) d.month = 1, ++d.year; }
    return d;
}
int monthOf(int day) { Date d = dateOf(day); return (d.year - 1939) * 12 + d.month - 9; }
bool readDate(std::string_view t, int& day) {
    auto num = [&](size_t at, size_t n) { int v = 0; for (size_t i = at; i < at + n && i < t.size(); ++i) { if (t[i] < '0' || t[i] > '9') return -1; v = v * 10 + t[i] - '0'; } return v; };
    if (t.size() < 7 || t[4] != '-') return false;
    Date d{num(0, 4), num(5, 2), t.size() >= 10 ? num(8, 2) : 1};
    if (d.year < 1900 || d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31) return false;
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
    std::copy(D.stock, D.stock + kMats, stock_);
    std::copy(D.shells, D.shells + kShells, shells_);
    std::copy(D.capacity, D.capacity + kPlants, capacity_);
    std::copy(D.floor, D.floor + kShops, floor_);
    std::copy(D.men, D.men + kPools, men_), std::copy(D.women, D.women + kPools, women_);
    std::copy(D.service, D.service + kServices, service_);
    for (auto& p : D.pipeline) if (p.month >= 1 && p.month < kAhead) coming_[p.month][p.plant] += p.amount;
    for (auto& r : D.regions) held_.push_back(r.held), work_.push_back(r.work);
    for (auto& r : D.routes) route_.push_back(r.open);
    for (auto& c : D.cohorts) cohort_.push_back(c.men);
    for (int s = 0; s < kShops; ++s) {                          // each shop laid out as the first plan asks
        int64_t w = 0;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && D.designs[i].from <= 0) w += policy.mix[i];
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && D.designs[i].from <= 0) tooled_[i] = int32_t(mul(1000, policy.mix[i], w));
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
        f.type = int16_t(a.first), f.number = int16_t(++raised_[a.first]), f.stage = Formation::Field, f.quality = 1000, f.men = D.types[size_t(a.first)].men;
        for (int k = 0; k < kKinds; ++k) f.have[k] = D.types[size_t(a.first)].need[k] * 1000;
        formations_.push_back(f);
    }
    for (int p = 0; p < kPools; ++p) foreign_[p] = part(D.foreign(0), D.foreignShare[p]);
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
void Economy::seize(int i, int64_t pieces) {
    const Kind k = data->designs[size_t(i)].kind;
    if (k == Wagon) wagons_ += pieces; else if (k == Locomotive) locomotives_ += pieces; else depot_[i] += pieces * 1000;
}
void Economy::bomb(Plant p, int t) { bombed_[p] = std::min(950, bombed_[p] + t); }
void Economy::bomb(Shop s, int t) { bombedShop_[s] = std::min(950, bombedShop_[s] + t); }

int64_t Economy::needFloor() const {                            // machines being moved keep half their men
    return (part(sum(floor_, kShops), std::min(1000, region(kPlants))) + moving() / 2) * 1000 / std::max<int64_t>(1, data->get("rm_per_worker"));
}

// ---- The first of the month: orders, projects, people ---------------------------------------------------------
void Economy::monthBegins() {
    const Data& D = *data;
    const Date date = dateOf(day_);
    const int month = monthOf(day_);
    now_.month = month, now_.days = daysIn(date.year, date.month);

    // Projects finish.
    for (int p = 0; p < kPlants; ++p) capacity_[p] += coming_[0][p];
    for (int s = 0; s < kShops; ++s) floor_[s] += floorComing_[0][s];
    for (int i = 0; i + 1 < kAhead; ++i) std::copy(coming_[i + 1], coming_[i + 1] + kPlants, coming_[i]), std::copy(floorComing_[i + 1], floorComing_[i + 1] + kShops, floorComing_[i]);
    std::fill(coming_[kAhead - 1], coming_[kAhead - 1] + kPlants, 0), std::fill(floorComing_[kAhead - 1], floorComing_[kAhead - 1] + kShops, 0);

    // The month's building: steel, and hands to put it up. First what keeps the works standing, then new ones.
    if (day_ > 0) {
        int64_t hands = part(workers(Build), 1000 - policy.railTroops) * D.get("steel_per_builder");
        int64_t s = std::min(use_[ForBuilding], hands), upkeep = D.get("upkeep_steel");
        use_[ForBuilding] -= s, now_.steelTo[ForBuilding] = s;
        if (s < upkeep) for (int p = 0; p < kPlants; ++p) capacity_[p] -= mul(capacity_[p] / 250, upkeep - s, upkeep);
        s = std::max<int64_t>(0, s - upkeep);
        const int64_t w = std::max<int64_t>(1, sum(policy.invest, kPlants + 1));
        for (int p = 0; p < kPlants; ++p) {
            const std::string id = std::string(p == 0 ? "mines" : p == 1 ? "oremines" : p == 2 ? "steelworks" : p == 3 ? "synthetic" : p == 4 ? "refinery" : p == 5 ? "buna" : p == 6 ? "smelters" : "powder");
            int64_t cost = D.get("cost_" + id), lead = std::clamp<int64_t>(D.get("lead_" + id), 1, kAhead - 1);
            coming_[lead][p] += mul(mul(s, policy.invest[p], w), 1000, std::max<int64_t>(1, cost));
        }
        int64_t more = mul(mul(s, policy.invest[kPlants], w), 1, std::max<int64_t>(1, D.get("cost_floor")));
        for (int i = 0; i < kShops; ++i) floorComing_[std::clamp<int64_t>(D.get("lead_floor"), 1, kAhead - 1)][i] += mul(more, policy.floor[i], std::max<int64_t>(1, sum(policy.floor, kShops)));
    }

    // Floor moves between shops: what is moved stands idle for months, and some of it does not fit the new work.
    {
        const int64_t all = sum(floor_, kShops), w = std::max<int64_t>(1, sum(policy.floor, kShops));
        int64_t gap[kShops], shed[kShops], free = 0, lack = 0;
        for (int s = 0; s < kShops; ++s) {
            int64_t coming = 0;
            for (auto& m : floorComing_) coming += m[s];
            gap[s] = mul(all, policy.floor[s], w) - floor_[s];
            free += shed[s] = gap[s] < 0 ? std::min(-gap[s], part(floor_[s], D.get("floor_move_most"))) : 0;
            lack += gap[s] = std::max<int64_t>(0, gap[s] - coming);
        }
        const int64_t kept = D.get("floor_move_kept"), needed = std::min(free, mul(lack, 1000, kept));        // no more is torn out than has a place to go
        for (int s = 0; s < kShops; ++s) {
            floor_[s] -= mul(shed[s], needed, free);
            floorComing_[std::clamp<int64_t>(D.get("floor_move_months"), 1, kAhead - 1)][s] += mul(part(needed, kept), gap[s], lack);
        }
    }

    // New models: the shop is laid out again, and the first pieces come slowly.
    for (int s = 0; s < kShops; ++s) {
        int64_t w = 0, freed = 0, lack = 0, gap[kDesigns] = {};
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s && D.designs[i].from <= day_) w += policy.mix[i];
        if (w == 0) continue;
        for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].shop == s) {
            tooled_[i] += tooling_[i][0];
            for (int k = 0; k < 5; ++k) tooling_[i][k] = tooling_[i][k + 1];
            tooling_[i][5] = 0;
            int64_t target = D.designs[i].from <= day_ ? mul(1000, policy.mix[i], w) : 0, on = tooled_[i] + sum(tooling_[i], 6);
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
    if (day_ > 0) {
        ready_ += training_[0];
        for (int k = 0; k < 5; ++k) training_[k] = training_[k + 1];
        training_[5] = 0;
        ready_ += hospital_[0];
        for (int k = 0; k < 3; ++k) hospital_[k] = hospital_[k + 1];
        hospital_[3] = 0;
        men_[Civil] += D.get("new_men");
        green_ -= green_ / 3;
    }
    int64_t open = 0, asked = sum(policy.callup, kServices);
    for (size_t i = 0; i < cohort_.size(); ++i) if (D.cohorts[i].born >= policy.oldest && D.cohorts[i].born <= policy.youngest) open += cohort_[i];
    int64_t give[kPools], from = 0;
    for (int p = 0; p < kPools; ++p) {
        int64_t exempt = p == Arms || p == Base || p == Transport ? policy.protect : p == Farm ? D.get("farm_exempt") : 0;
        from += give[p] = part(men_[p], std::max<int64_t>(20, 1000 - exempt));
    }
    int64_t called = std::min({asked, open, from / 6});
    for (size_t i = 0; i < cohort_.size() && open > 0; ++i) if (D.cohorts[i].born >= policy.oldest && D.cohorts[i].born <= policy.youngest) cohort_[i] -= mul(called, cohort_[i], open);
    for (int p = 0; p < kPools; ++p) men_[p] -= mul(called, give[p], std::max<int64_t>(1, from));
    for (int s = 0; s < kServices; ++s) {
        int64_t n = mul(called, policy.callup[s], std::max<int64_t>(1, asked));
        service_[s] += n;
        if (s == Army) training_[D.get("training_months") - 1] += n;
    }
    now_.called = called;
    if (policy.comb > 0) {                                      // men and women alike, as they are found there
        int64_t n = std::min(policy.comb, workers(Civil) / 20), m = mul(n, men_[Civil], men_[Civil] + women_[Civil]);
        int64_t base = part(n, D.get("comb_to_base"));
        men_[Civil] -= m, women_[Civil] -= n - m;
        men_[Base] += mul(m, base, n), men_[Arms] += m - mul(m, base, n), women_[Arms] += n - m;
        green_ += n - base;
    }
    // Foreign workers and prisoners of war follow the historical record, whatever the player does: see docs/economy.md.
    for (int p = 0; p < kPools; ++p) foreign_[p] = part(D.foreign(month), D.foreignShare[p]);

    // The harvest comes in over August; after that the grain has to last.
    if (date.month == 8) {
        int64_t fields = std::clamp<int64_t>(mul(1000, men_[Farm] + women_[Farm] + part(foreign_[Farm], 800), D.get("farm_workers")), 400, 1050);
        int64_t fertiliser = 1000 - std::min<int64_t>(300, mul(capacity(Powder), D.get("nitrogen_to_powder"), D.capacity[Powder]));
        farmWork_ = fields;
        int64_t crop = part(part(part(D.get("harvest"), D.harvest(date.year)), 400 + part(fields, 600)), fertiliser + D.get("nitrogen_to_powder"));
        stock_[Grain] += part(crop, std::min(1000, region(kPlants)));       // fields are lost with the regions around them
        now_.made[Grain] += crop;
    }

    // Divisions.
    for (size_t t = 0; t < D.types.size() && t < 16; ++t) {
        for (int64_t n = policy.raise[t]; n > 0; --n) {
            Formation f;
            f.type = int16_t(t), f.number = int16_t(++raised_[t]), f.since = day_;
            formations_.push_back(f);
        }
        for (int64_t n = policy.disband[t]; n > 0; --n)
            for (auto f = formations_.rbegin(); f != formations_.rend(); ++f) if (f->type == int(t) && f->stage == Formation::Field) {
                f->stage = Formation::Gone, ready_ += part(f->men, 900);
                for (int k = 0; k < kKinds; ++k) {              // its weapons go back, of each model in proportion
                    int64_t total = 0;
                    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind == k) total += fielded_[i];
                    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind == k && total > 0) {
                        int64_t n1 = std::min(fielded_[i], mul(std::min(f->have[k], total), fielded_[i], total));
                        fielded_[i] -= n1, depot_[i] += n1;
                    }
                }
                break;
            }
        policy.raise[t] = policy.disband[t] = 0;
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
    want[LoadIndustry] = D.get("loads_industry") / dim + capacity(Steelworks) / dim * 4 / 18000;
    want[LoadFood] = mul(D.get("loads_food") / dim, date.month >= 9 && date.month <= 11 ? 1250 : 920, 1000);
    int64_t turn = std::max<int64_t>(1, D.get("wagon_turn"));
    int64_t can = std::min(wagons_ * 1000 / turn, mul(locomotives_, D.get("loads_per_locomotive"), 1000));
    can = part(can, D.railWeather(now_.month));
    can = part(can, std::min<int64_t>(1000, mul(1000, workers(Transport), D.get("transport_workers"))));
    can = part(can, 1000 - bombedShop_[RailShop]);
    can = part(can, std::min<int64_t>(1000, 300 + part(region(kPlants), 700)));
    int64_t got[kLoads];
    divide(want, policy.rail, kLoads, can, got);
    for (int i = 0; i < kLoads; ++i) railShare_[i] = int32_t(want[i] ? mul(1000, got[i], want[i]) : 1000);
    now_.railWant += int32_t(sum(want, kLoads)), now_.railDone += int32_t(sum(got, kLoads));       // in loads; to thousands at the end
    wagons_ -= mul(wagons_, D.get("wagon_wear"), 1000000) / dim, locomotives_ -= mul(locomotives_, D.get("locomotive_wear"), 1000000) / dim;
}

// ---- Coal, ore, steel, oil, rubber, light metal, powder --------------------------------------------------------
void Economy::materials(int dim) {
    const Data& D = *data;
    const Date date = dateOf(day_);
    for (size_t r = 0; r < held_.size(); ++r) {                 // a region taken over comes back to work slowly; one lost is lost at once
        if (work_[r] > held_[r]) work_[r] = held_[r];
        else if (work_[r] < held_[r] && day_ % 3 == 0) work_[r] = std::min<int32_t>(held_[r], work_[r] + int32_t(D.get("region_recovery")) / 10);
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
        if (!route_[i] || day_ < r.from || day_ >= r.until) continue;
        int64_t kg = part(r.month[date.month - 1], r.scale.at.empty() ? 1000 : r.scale(now_.month)) / dim;
        kg = part(kg, 1000 - part(r.pay, 1000 - std::min(1000, paid_)));
        stock_[r.mat] += kg, now_.imported[r.mat] += kg;
    }

    // Hands in the mines, steelworks and chemical works.
    int64_t need = mul(capacity(Mines), D.get("miners_per_mt"), 1000000000) + mul(capacity(Steelworks), D.get("steelmen_per_mt"), 1000000000)
        + D.get("chemists") + mul(D.get("chemists_more"), capacity(Powder) * 1000 / D.capacity[Powder] + capacity(Synthetic) * 1000 / D.capacity[Synthetic], 1000);
    int64_t hands = std::min<int64_t>(1000, mul(1000, workers(Base), std::max<int64_t>(1, need)));
    int64_t spirit = 1000 - std::max(0, int(D.get("comfort_floor")) - comfort_) / 2;
    hands = part(hands, spirit);

    // Coal goes to whoever keeps the rest moving, then to industry, then to stoves.
    int64_t mined = part(part(capacity(Mines) / dim, hands), railShare_[LoadCoal]);
    ++now_.limitPlant[Mines][railShare_[LoadCoal] < 990 ? ByRail : hands < 990 ? ByLabour : ByFloor];
    add(Coal, mined);
    use(Coal, part(mined, D.get("mines_own_coal")));
    use(Coal, mul(D.get("coal_railway") / dim, now_.railDone + 1, now_.railWant + 1));
    int64_t cold = date.month >= 11 || date.month <= 2 ? 1500 : date.month >= 5 && date.month <= 9 ? 600 : 1000;
    int64_t home = part(D.get("coal_homes") / dim, cold), steelwork = part(part(capacity(Steelworks) / dim, hands), railShare_[LoadIndustry]);
    int64_t oilwork = part(capacity(Synthetic) / dim, hands);
    int64_t wants[4] = {D.get("coal_power") / dim, part(steelwork, D.get("coal_per_steel")) + part(oilwork, D.get("coal_per_oil")), D.get("coal_export") / dim, home}, got[4];
    static const int first[4] = {1000, 800, 500, 300};
    divide(wants, first, 4, std::max<int64_t>(0, std::min(stock_[Coal], mined + stock_[Coal] / 20)), got);
    for (int64_t g : got) use(Coal, g);
    power_ += int((int64_t(1000) * got[0] / std::max<int64_t>(1, wants[0]) - power_) / 4);
    homeCoal_ += (mul(1000, got[3], home) - homeCoal_) / 15;
    int64_t coal = mul(1000, got[1], std::max<int64_t>(1, wants[1]));

    // Ore and steel.
    add(Ore, part(part(capacity(OreMines) / dim, hands), railShare_[LoadIndustry]));
    int64_t steel = part(steelwork, coal), ore = part(steel, D.get("ore_per_steel"));
    Limit why = railShare_[LoadIndustry] < 990 && railShare_[LoadIndustry] <= std::min(coal, hands) ? ByRail : coal < 990 && coal <= hands ? ByCoal : hands < 990 ? ByLabour : ByFloor;
    int64_t oreHere = std::min(stock_[Ore], stock_[Ore] / 20 + D.get("ore_flow") / dim);        // the last of a stock is hard to get at
    if (ore > oreHere) steel = mul(steel, oreHere, ore), ore = oreHere, why = ByOre;
    use(Ore, ore), now_.made[Steel] += steel;
    steel = part(steel, D.get("rolled")), stock_[Steel] += steel;              // from here on finished steel
    ++now_.limitPlant[Steelworks][why];
    ++now_.limitPlant[OreMines][hands < 990 ? ByLabour : ByFloor];
    int64_t give = std::min(stock_[Steel], steel + stock_[Steel] / 60), w = std::max<int64_t>(1, sum(policy.steel, kUses));
    use(Steel, give);
    for (int u = 0; u < kUses; ++u) {
        int64_t s = mul(give, policy.steel[u], w), most = s * D.get("steel_buffer_days");
        use_[u] += s;
        if (use_[u] > most) stock_[Steel] += use_[u] - most, now_.used[Steel] -= use_[u] - most, use_[u] = most;       // what a branch cannot use goes back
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
    // Rubber, light metal, powder; copper from home mines and scrap.
    int64_t chem = std::min(hands, int64_t(power_));
    add(Rubber, part(capacity(Buna) / dim, chem)), add(Aluminium, part(capacity(Smelters) / dim, chem)), add(Explosive, part(capacity(Powder) / dim, chem));
    for (Plant p : {Buna, Smelters, Powder}) ++now_.limitPlant[p][chem >= 990 ? ByFloor : chem == hands ? ByLabour : ByCoal];
    add(Copper, D.get("copper_home") / dim);
    use(Copper, mul(D.get("copper_civil") / dim, int64_t(policy.steel[ForCivil]) * 4, w));                          // at a quarter of the steel
    use(Rubber, D.get("rubber_civil") / dim + stock_[Rubber] / 120), use(Aluminium, stock_[Aluminium] / 90);
}

// ---- The shops ------------------------------------------------------------------------------------------------
void Economy::shops(int dim) {
    const Data& D = *data;
    int64_t skilled = workers(Arms) - green_ / 2;
    int64_t hands = std::min<int64_t>(1000, mul(1000, skilled, std::max<int64_t>(1, needFloor())));
    int64_t pace = part(part(hands, 1000 - std::max(0, int(D.get("comfort_floor")) - comfort_) / 2), power_);
    pace = part(part(pace, D.productivity(now_.month)), std::min(1000, region(kPlants)));
    Limit idle = hands < 960 ? ByLabour : power_ < 960 ? ByCoal : ByFloor;
    auto use = [&](Mat m, int64_t kg) { stock_[m] -= kg, now_.used[m] += kg; };
    for (int s = 0; s < kShops; ++s) {
        int64_t rm = part(part(floor_[s], pace), 1000 - bombedShop_[s]) * 1000 / dim;            // Reichsmark of work today
        if (s == AmmoShop) {
            // Less metal to cut away is less work: the price follows the steel a round takes.
            int64_t per = D.steelShell(now_.month), price = mul(D.get("shell_price"), per, D.steelShell(0)), kg = rm * 1000 / std::max<int64_t>(1, price), full = kg;
            int64_t copper = part(per, D.copperShell(now_.month)), powder = D.get("powder_per_shell");
            Limit why = idle;
            auto cap = [&](int64_t have, int64_t each, Limit l) { if (each > 0 && part(kg, each) > have) kg = mul(have, 1000, each), why = l; };
            cap(use_[ForAmmo], per, BySteel), cap(std::max<int64_t>(0, stock_[Copper]) / 10, copper, ByCopper), cap(stock_[Explosive] / 5, powder, ByPowder);
            if (kg * 100 > full * 97) why = idle;
            use_[ForAmmo] -= part(kg, per), now_.steelTo[ForAmmo] += part(kg, per);
            use(Copper, part(kg, copper)), use(Explosive, part(kg, powder));
            int64_t w = std::max<int64_t>(1, sum(policy.shells, kShells));
            for (int c = 0; c < kShells; ++c) { int64_t n = mul(kg, policy.shells[c], w); shells_[c] += n, now_.shells[c] += n; }
            ++now_.limit[s][why];
            continue;
        }
        int64_t want = 0, best = 0;
        Limit why = idle;
        for (size_t i = 0; i < D.designs.size(); ++i) {
            auto& g = D.designs[i];
            if (g.shop != s || tooled_[i] <= 0) continue;
            int64_t price = g.learn ? g.price + mul(g.price, g.learn * 1000, g.learn * 1000 + made_[i]) : g.price;
            int64_t n = mul(mul(rm, tooled_[i], 1000), 1000, std::max<int64_t>(1, price)), full = n;     // thousandths of a piece
            int64_t copper = part(g.steel, D.copperArms(now_.month)) / (s == CivilShop || s == RailShop ? 4 : 1);
            Limit l = idle;
            auto cap = [&](int64_t have, int64_t each, Limit by) { if (each > 0 && part(n, each) > have) n = mul(std::max<int64_t>(0, have), 1000, each), l = by; };
            // Each model may draw on its share of the branch's steel; metals are common to all.
            cap(mul(use_[s], tooled_[i], 1000), g.steel, BySteel), cap(stock_[Copper] / 10, copper, ByCopper);
            cap(stock_[Aluminium] / 10, g.aluminium, ByAluminium), cap(stock_[Rubber] / 10, g.rubber, ByRubber);
            want += full, best += n;
            if (n * 100 < full * 97 && full * price > 0) why = l;
            use_[s] -= part(n, g.steel), now_.steelTo[s] += part(n, g.steel);
            use(Copper, part(n, copper)), use(Aluminium, part(n, g.aluminium)), use(Rubber, part(n, g.rubber));
            made_[i] += n;
            if (g.build) { building_[i][std::min(13, g.build)] += n, now_.begun[i] += n; continue; }
            now_.built[i] += n;
            if (g.kind == Locomotive || g.kind == Wagon) ;      // counted into the railway at the end of the month
            else if (g.kind != CivilGoods) depot_[i] += n;
        }
        if (want == 0) why = ByOrders;
        ++now_.limit[s][why];
    }
    int left = dim - dateOf(day_).day + 1;                      // ships are handed over through the month
    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].build) {
        int64_t n = building_[i][0] / left;
        building_[i][0] -= n, depot_[i] += n, now_.built[i] += n;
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
    auto ship = [&](int f, int what, int64_t n) { transit_[f][(day_ + lag[f]) % 16][what] += n; };

    for (int c = 0; c < kShells; ++c) {
        int64_t want[kFronts], got[kFronts];
        for (int f = 0; f < kFronts; ++f) want[f] = part(d.front[f].shells[c], move);
        divide(want, policy.front, kFronts, shells_[c] / 3, got);
        for (int f = 0; f < kFronts; ++f) shells_[c] -= got[f], now_.fired[c] += got[f], ship(f, c, got[f]);
    }

    // Fuel: a slice of the stock is issued each day, by shares; what one claim leaves the others may have, civilians excepted.
    for (int k = 0; k < kFuels; ++k) {
        const Mat m = Mat(Avgas + k);
        int64_t want[kClaims] = {}, got[kClaims] = {}, issue = std::max<int64_t>(0, stock_[m]) / std::max(5, policy.release);
        if (k < 3) for (auto& f : d.front) want[k == 0 ? ClaimAir : ClaimArmy] += f.fuel[k];
        want[ClaimArmy] += k == 1 ? D.get("petrol_home_army") / dim : k == 2 ? D.get("diesel_home_army") / dim : 0;
        want[ClaimAir] += k == 0 ? D.get("avgas_training") / dim : k == 1 ? D.get("petrol_air_force") / dim : 0;
        want[ClaimNavy] = (k == 3 ? D.get("fueloil_navy") : k == 2 ? D.get("diesel_navy") : 0) / dim;
        want[ClaimCivil] = (k == 1 ? D.get("petrol_civil") : k == 2 ? D.get("diesel_civil") : k == 3 ? D.get("fueloil_civil") : 0) / dim;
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
        if (k == 1 || k == 2) civilFuel_ += (mul(1000, got[ClaimCivil], std::max<int64_t>(1, want[ClaimCivil])) - civilFuel_) / 40;
        if (k < 3) {
            Claim c = k == 0 ? ClaimAir : ClaimArmy;
            int64_t fw[kFronts], fg[kFronts], have = got[c];
            for (int f = 0; f < kFronts; ++f) fw[f] = d.front[f].fuel[k];
            if (k == 0) have = std::max<int64_t>(0, have - mul(D.get("avgas_training") / dim, got[c], std::max<int64_t>(1, want[c])));
            else have = std::max<int64_t>(0, have - mul((k == 1 ? D.get("petrol_home_army") : D.get("diesel_home_army")) / dim, got[c], std::max<int64_t>(1, want[c])));
            divide(fw, policy.front, kFronts, have, fg);
            for (int f = 0; f < kFronts; ++f) ship(f, kShells + k, part(fg[f], move));
        }
    }

    // Sorties: as many as the spirit sent out allows, and the machines with the squadrons.
    int64_t planes = 0;
    for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind >= Fighter && D.designs[i].kind <= DiveBomber) planes += fielded_[i] / 1000;
    int64_t flights = part(planes, D.get("sorties_per_plane")), asked = 0;
    for (auto& f : d.front) asked += f.fuel[0];
    for (int f = 0; f < kFronts; ++f) {
        int64_t fuel = transit_[f][day_ % 16][kShells], n = std::min(fuel / std::max<int64_t>(1, D.get("avgas_per_sortie")), mul(flights, d.front[f].fuel[0], std::max<int64_t>(1, asked)));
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
        service_[Army] -= q.dead, now_.dead += q.dead, now_.hurt += q.hurt;
        int64_t back = part(q.hurt, D.get("wounded_return"));
        hospital_[3] += back;
        service_[Army] -= part(q.hurt, D.get("wounded_discharged"));
        want[f] = part(q.men, move);
    }
    divide(want, policy.front, kFronts, ready_ / 4, got);
    for (int f = 0; f < kFronts; ++f) ready_ -= got[f], now_.replaced += got[f], ship(f, kShells + 3, got[f]);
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
        auto& t = transit_[f][day_ % 16];
        for (int c = 0; c < kShells; ++c) s.front[f].shells[c] = t[c];
        for (int k = 0; k < 3; ++k) s.front[f].fuel[k] = t[kShells + k];
        s.front[f].men = t[kShells + 3];
        std::fill(std::begin(t), std::end(t), 0);
    }
    size_t keep = 0;
    for (auto& p : shipments_) if (p.day <= day_) s.front[p.front].pieces[p.design] += p.amount; else shipments_[keep++] = p;
    shipments_.resize(keep);

    s.railMetres = int32_t(mul(part(workers(Build), policy.railTroops), D.get("rail_metres_per_1000"), 1000));
}

// ---- Divisions at home ----------------------------------------------------------------------------------------
void Economy::troops(const Demand&, Supply& s, int) {
    const Data& D = *data;
    for (size_t n = 0; n < formations_.size(); ++n) {
        Formation& f = formations_[n];
        if (f.stage != Formation::Forming && f.stage != Formation::Refit) continue;
        const Type& t = D.types[size_t(f.type)];
        int64_t men = std::min<int64_t>({t.men - f.men, ready_ / 3, std::max(1, t.men / 10)});
        f.men += int32_t(men), ready_ -= men;
        int64_t need = 0, have = 0;                             // counted in marks, so that a tank weighs more than a rifle
        for (int k = 0; k < kKinds; ++k) if (t.need[k]) {
            int64_t full = int64_t(t.need[k]) * 1000, lack = full - f.have[k], depot = 0, worth = 0;
            for (size_t i = 0; i < D.designs.size(); ++i) if (D.designs[i].kind == k) depot += depot_[i], worth = D.designs[i].price;
            int64_t by[kDesigns] = {}, g = lack > 0 ? issue(Kind(k), std::min({lack, full / 10 + 1000, depot / 4}), by) : 0;
            for (size_t i = 0; i < D.designs.size(); ++i) fielded_[i] += by[i];
            f.have[k] += g;
            need += part(full, worth), have += part(std::min(full, f.have[k]), worth);
        }
        if (f.men * 10 >= t.men * 8) ++f.trained;
        const int weeks = f.stage == Formation::Refit ? std::min(t.weeks, 6) : t.weeks, days = weeks * 7;
        int arms = need ? int(mul(1000, have, need)) : 1000;
        bool fit = f.trained >= days && (arms >= 900 || f.trained >= days * 3 / 2);
        if (policy.half && f.trained * 2 >= days && arms >= 500) fit = true;
        if (!fit) continue;
        f.quality = int32_t(mul(std::min(1000, 1000 * f.trained / std::max(1, days)), 400 + part(arms, 600), 1000));
        f.stage = Formation::Field, f.since = day_;
        s.ready.push_back({int(n), f.type, f.quality});
    }
}
void Economy::refit(int n, int strength) {
    Formation& f = formations_[size_t(n)];
    const Type& t = data->types[size_t(f.type)];
    f.stage = Formation::Refit, f.since = day_, f.trained = 0, f.men = int32_t(part(t.men, strength));
    for (int k = 0; k < kKinds; ++k) f.have[k] = int64_t(t.need[k]) * strength;
}

// ---- One day --------------------------------------------------------------------------------------------------
Supply Economy::day(const Demand& demand) {
    const Date date = dateOf(day_);
    const int dim = daysIn(date.year, date.month);
    if (date.day == 1) monthBegins();
    Supply s;
    railway(demand, dim);
    materials(dim);
    shops(dim);
    fronts(demand, s, dim);
    troops(demand, s, dim);
    // Bread: the grain in the barns is spread over the days to the next harvest.
    int64_t need = data->get("grain_need") / dim, days = std::max(15, dayOf({date.year + (date.month >= 8), 8, 10}) - day_);
    int64_t eaten = std::min({need, stock_[Grain] / days, part(need, 400 + part(railShare_[LoadFood], 600))});
    stock_[Grain] -= std::max<int64_t>(0, eaten), now_.used[Grain] += eaten;
    ration_ += int((mul(1000, eaten, need) - ration_) / 20);
    ++day_;
    if (date.day == dim) monthEnds();
    return s;
}

void Economy::monthEnds() {
    const Data& D = *data;
    for (size_t i = 0; i < D.designs.size(); ++i) {
        auto& g = D.designs[i];
        if (g.kind == Locomotive) locomotives_ += now_.built[i] / 1000;
        if (g.kind == Wagon) wagons_ += now_.built[i] / 1000;
        if (g.kind == CivilGoods) civilGoods_ += (mul(1000, now_.built[i] / 1000, std::max<int64_t>(1, D.get("civil_goods_1939"))) - civilGoods_) / 3;
        now_.held[i] = depot_[i] + fielded_[i];
    }
    // How people live: food, what the shops and craftsmen can offer, warmth, and getting about.
    int64_t trades = std::min<int64_t>(1000, mul(1000, workers(Civil), D.get("civil_workers")));
    int64_t c = part(ration_, 400) + part(std::min<int64_t>(1000, civilGoods_), 200) + part(trades, 250) + part(homeCoal_, 100) + part(std::min<int64_t>(1000, civilFuel_), 50);
    comfort_ = int32_t(std::clamp<int64_t>(c, 0, 1000));
    for (auto& x : shells_) x -= x / 100;                       // spoiled, or fired in training
    std::copy(stock_, stock_ + kMats, now_.stock), std::copy(shells_, shells_ + kShells, now_.shellStock);
    now_.stock[Steel] += sum(use_, kUses);
    std::copy(floor_, floor_ + kShops, now_.floor);
    for (int p = 0; p < kPlants; ++p) now_.capacity[p] = capacity(Plant(p));
    std::copy(men_, men_ + kPools, now_.men), std::copy(women_, women_ + kPools, now_.women), std::copy(foreign_, foreign_ + kPools, now_.foreign);
    std::copy(service_, service_ + kServices, now_.service);
    now_.railWant /= 1000, now_.railDone /= 1000, now_.ration = ration_, now_.comfort = comfort_;
    for (auto& f : formations_) if (D.types[size_t(f.type)].division) now_.divisions += f.stage == Formation::Field, now_.forming += f.stage == Formation::Forming || f.stage == Formation::Refit;
    months_.push_back(now_);
    now_ = {}, now_.month = months_.back().month + 1;           // what is seized before the next morning belongs to the next month
}

Economy project(const Economy& e, const Policy& p, int days, const Demand& daily) {
    Economy c = e;
    c.policy = p;
    for (int i = 0; i < days; ++i) c.day(daily);
    return c;
}

uint64_t Economy::hash() const {
    uint64_t h = 1469598103934665603ull;
    auto mix = [&](const void* p, size_t n) { auto b = static_cast<const uint8_t*>(p); for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull; };
    mix(&day_, sizeof day_), mix(stock_, sizeof stock_), mix(use_, sizeof use_), mix(shells_, sizeof shells_), mix(capacity_, sizeof capacity_), mix(coming_, sizeof coming_);
    mix(floor_, sizeof floor_), mix(floorComing_, sizeof floorComing_), mix(tooled_, sizeof tooled_), mix(tooling_, sizeof tooling_), mix(made_, sizeof made_), mix(depot_, sizeof depot_);
    mix(fielded_, sizeof fielded_), mix(building_, sizeof building_), mix(men_, sizeof men_), mix(women_, sizeof women_), mix(foreign_, sizeof foreign_), mix(&green_, sizeof green_);
    mix(cohort_.data(), cohort_.size() * 8), mix(service_, sizeof service_), mix(training_, sizeof training_), mix(&ready_, sizeof ready_), mix(hospital_, sizeof hospital_);
    mix(&wagons_, sizeof wagons_), mix(&locomotives_, sizeof locomotives_), mix(transit_, sizeof transit_), mix(repair_, sizeof repair_);
    for (auto& f : formations_) mix(&f.type, 2), mix(&f.stage, 1), mix(&f.men, 4), mix(&f.trained, 4), mix(f.have, sizeof f.have);
    for (auto& p : shipments_) mix(&p.day, 4), mix(&p.amount, 8);
    return h;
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
// One walk over every setting, used to read, to write and to list them.
template <class F> void walk(Policy& p, const Data& d, F&& f) {
    std::string n;
    for (int i = 0; i < kUses; ++i) f(std::string("steel.") + kUseId[i], p.steel[i]);
    for (int i = 0; i < kShops; ++i) f(std::string("floor.") + kUseId[i], p.floor[i]);
    for (size_t i = 0; i < d.designs.size(); ++i) f("mix." + d.designs[i].id, p.mix[i]);
    for (int i = 0; i <= kPlants; ++i) f(std::string("invest.") + kPlantId[i], p.invest[i]);
    for (int i = 0; i < kShells; ++i) f(std::string("shells.") + kShellId[i], p.shells[i]);
    f("avgas", p.avgas), f("petrol", p.petrol), f("release", p.release);
    for (int k = 0; k < kFuels; ++k) for (int c = 0; c < kClaims; ++c) f(std::string("fuel.") + kFuelId[k] + "." + kClaimId[c], p.fuel[k][c]);
    for (int i = 0; i < kFronts; ++i) f(std::string("front.") + kFrontId[i], p.front[i]);
    for (int i = 0; i < kServices; ++i) f(std::string("callup.") + kServiceId[i], p.callup[i]);
    f("oldest", p.oldest), f("youngest", p.youngest), f("protect", p.protect), f("comb", p.comb);
    for (int i = 0; i < kLoads; ++i) f(std::string("rail.") + kLoadId[i], p.rail[i]);
    f("railtroops", p.railTroops);
    for (int i = 0; i < kFronts; ++i) for (int m = 0; m < kMissions; ++m) f(std::string("air.") + kFrontId[i] + "." + kMissionId[m], p.air[i][m]);
    for (size_t i = 0; i < d.types.size() && i < 16; ++i) f("raise." + d.types[i].id, p.raise[i]), f("disband." + d.types[i].id, p.disband[i]);
    int half = p.half;
    f("half", half), p.half = half != 0;
}
}  // namespace
bool set(Policy& p, const Data& d, std::string_view key, int64_t value) {
    bool found = false;
    walk(p, d, [&](const std::string& n, auto& v) { if (!found && n == key) v = static_cast<std::remove_reference_t<decltype(v)>>(value), found = true; });
    return found;
}
std::vector<std::pair<std::string, int64_t>> list(const Policy& p, const Data& d) {
    std::vector<std::pair<std::string, int64_t>> out;
    Policy q = p;
    walk(q, d, [&](const std::string& n, auto& v) { out.emplace_back(n, int64_t(v)); });
    return out;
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
