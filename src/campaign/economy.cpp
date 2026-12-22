// The campaign and the war economy behind it (src/nation). Every evening the fronts report what they used and lost; the
// economy answers with what left its depots some days before, with weapons, men and new divisions. What the player signs on
// the economy's sheet reaches the front this way, and a lost battle or province reaches the works.
#include "campaign.hpp"
#include <algorithm>
#include <deque>

namespace campaign {
using namespace nation;

namespace {
// Where the war of each neighbour is fought, for the shares between fronts. Everything else is the east.
Front frontAgainst(const std::string& n) {
    for (const char* w : {"France", "Belgium", "Netherlands", "Luxembourg", "Luxemburg", "United Kingdom", "Ireland", "Spain", "Portugal"}) if (n == w) return West;
    for (const char* w : {"Denmark", "Norway", "Sweden", "Finland", "Iceland"}) if (n == w) return North;
    for (const char* w : {"Italy", "Yugoslavia", "Greece", "Bulgaria", "Albania", "Turkey", "Switzerland"}) if (n == w) return South;
    return East;
}
bool tank(int k) { return k >= LightTank && k <= TankHunter; }
bool gun(int k) { return k == FieldGun || k == HeavyHowitzer; }
int role(int k) { return k == Fighter || k == Heavyfighter ? int(Role::Fighter) : k == Bomber ? int(Role::Bomber) : k == DiveBomber ? int(Role::Dive) : k == OtherPlane ? int(Role::Recon) : -1; }
constexpr int kDays = 8;                                        // of usual use the depots at the railheads aim to hold. Invented
constexpr int64_t kIdle = 16;                                   // kilograms of fuel a day for each lorry of a division that stands still. Invented
}  // namespace

void Campaign::muster() {
    const Ground& g = *ground;
    // Each square of Germany belongs to the front of the nearest neighbour.
    front_.assign(g.size(), 255);
    std::deque<int> next;
    for (int c : g.landCells) if (uint8_t h = g.home[size_t(c)]; h && h != home.nation) front_[size_t(c)] = uint8_t(frontAgainst(nations[h].name)), next.push_back(c);
    while (!next.empty()) {
        const int c = next.front();
        next.pop_front();
        for (int d = 0; d < 8; d += 2) if (int q = g.step(c, d); q >= 0 && front_[size_t(q)] == 255) front_[size_t(q)] = front_[size_t(c)], next.push_back(q);
    }
    for (auto& f : front_) if (f == 255) f = Home;

    Economy& e = home.economy;
    e.policy = home.files->start, e.begin(home.files->data);
    home.taken.assign(home.files->events.size(), 0);
    std::vector<uint8_t> used(e.formations().size());
    for (auto& u : units) if (u.nation == home.nation) {
        for (size_t i = 0; i < used.size() && u.formation < 0; ++i)
            for (int k : home.kinds[size_t(u.type)]) if (!used[i] && e.formations()[i].type == k) { used[i] = 1, u.formation = int16_t(i); break; }
        home.countedGuns += u.guns;
        // What was loaded in August: half of what the divisions carry, over again.
        auto& d = home.depot[frontOf(u.cell)];
        const Type& t = types[size_t(u.type)];
        const int64_t shells = shellLoad(t) / 2;
        for (int c = 0; c < kShells; ++c) d.shells[c] += shells * kParts[c] / 1000;
        d.fuel += fuelLoad(t) / 2, d.dayShells += shells / kDays, d.dayFuel += fuelLoad(t) / 2 / kDays;
    }
    for (auto& w : wings) if (w.nation == home.nation) {
        const int64_t day = w.planes * home.files->data->get("avgas_per_sortie");
        home.depot[frontOf(w.cell)].avgas += day * kDays, home.depot[frontOf(w.cell)].dayAvgas += day;
    }
}

void Campaign::account() {
    Economy& e = home.economy;
    const Data& data = *home.files->data;
    if (e.today() != hour / 24) return;                         // it began on the same morning
    if (home.following) nation::decide(*home.files, e);

    // Which regions are held, and what is taken with them. Bombing, trade and the rest follow the calendar.
    for (size_t r = 0; r < home.regions.size(); ++r) {
        int64_t ours = 0;
        for (int c : home.regions[r]) ours += friends(home.nation, owner[size_t(c)]);
        if (!home.regions[r].empty()) e.hold(int(r), int(ours * 1000 / int64_t(home.regions[r].size())));
    }
    for (size_t i = 0; i < home.taken.size(); ++i) {
        auto& c = home.files->events[i];
        if (home.taken[i] || c.key.rfind("need.", 0) == 0 || c.key.rfind("region.", 0) == 0) continue;
        if (c.needs.empty() ? c.day <= e.today() : e.held(data.region(c.needs)) >= 700) nation::happen(c, e), home.taken[i] = 1;
    }

    // Losses and wishes, by front.
    Demand d;
    const Demand coming = e.onTheWay();
    int64_t weight[kFronts] = {}, load[kFronts] = {}, tankful[kFronts] = {}, fallen = 0, all = 0;
    int32_t guns = 0;
    for (auto& u : units) if (u.nation == home.nation) {
        const int f = frontOf(u.cell);
        // One in three of those a division loses is dead or missing; of one that is no more, all are.
        const int64_t dead = u.gone_() ? u.toll : u.toll / 3;
        d.front[f].dead += dead, d.front[f].hurt += u.toll - dead, fallen += u.toll, weight[f] += u.toll;
        u.toll = 0;
        if (u.gone_()) {
            if (u.formation >= 0) e.lose(u.formation), u.formation = -1;
            continue;
        }
        const Type& t = types[size_t(u.type)];
        guns += u.guns, weight[f] += 20, ++all;
        d.front[f].men += u.start - u.men;
        load[f] += shellLoad(t) / 2, tankful[f] += fuelLoad(t) / 2;
        if (u.state == State::OnTrain) d.front[f].trains += 600;
        auto& q = home.depot[f];
        const int64_t burnt = std::min(q.fuel, t.trucks * kIdle);
        q.fuel -= burnt, q.usedFuel += t.trucks * kIdle;
        for (int c = 0; c < kShells; ++c) q.shells[c] -= std::min<int64_t>(q.shells[c], kParts[c]);           // a tonne a day in outposts and training
        q.usedShells += 1000;
    }
    const int64_t lostTanks = nations[home.nation].tanksLost - home.countedTanks, lostPlanes = nations[home.nation].planesLost - home.countedPlanes, lostGuns = std::max(0, home.countedGuns - guns);
    home.countedTanks = nations[home.nation].tanksLost, home.countedPlanes = nations[home.nation].planesLost;
    int64_t have[3] = {};
    auto group = [&](int k) { return tank(k) ? 0 : gun(k) ? 1 : k >= Fighter && k <= DiveBomber ? 2 : -1; };
    for (size_t i = 0; i < data.designs.size(); ++i) if (int k = group(data.designs[i].kind); k >= 0) have[k] += e.fielded(int(i));
    const int64_t gone[3] = {lostTanks, lostGuns, lostPlanes};
    int busiest = Home;
    for (int f = 0; f < kFronts; ++f) if (weight[f] > weight[busiest]) busiest = f;
    for (size_t i = 0; i < data.designs.size(); ++i) {
        const int kind = data.designs[i].kind, k = group(kind);
        // Rifles, lorries and the rest go with the men; a lorry in two thousand breaks down for good every day. Ours.
        const int64_t part = kind <= FlakHeavy || kind == Carrier || kind == Tractor || kind == Truck ? fallen * 700 / std::max<int64_t>(1, e.field()) : 0;
        int64_t n = k >= 0 ? e.fielded(int(i)) * gone[k] * 1000 / std::max<int64_t>(1, have[k]) : e.fielded(int(i)) * part / 1000;
        if (kind == Truck || kind == Tractor) n += e.fielded(int(i)) / 2000;
        d.front[busiest].lost[i] = n;
    }
    nation::ask(e, d, weight);
    for (int f = 0; f < kFronts; ++f) {
        auto& q = home.depot[f];
        auto& o = d.front[f];
        q.dayShells += (q.usedShells - q.dayShells) / 6, q.dayFuel += (q.usedFuel - q.dayFuel) / 6, q.dayAvgas += (q.usedAvgas - q.dayAvgas) / 6;
        const int64_t shells = std::max(load[f], q.dayShells * kDays), fuel = std::max(tankful[f], q.dayFuel * kDays);
        int64_t fuelComing = coming.front[f].fuel[1] + coming.front[f].fuel[2];
        for (int c = 0; c < kShells; ++c) o.shells[c] = std::max<int64_t>(0, (shells + q.usedShells * 3) * kParts[c] / 1000 - q.shells[c] - coming.front[f].shells[c]) / 2;
        const int64_t f1 = std::max<int64_t>(0, fuel + q.usedFuel * 3 - q.fuel - fuelComing) / 2;
        o.fuel[0] = std::max<int64_t>(0, q.dayAvgas * (kDays + 3) - q.avgas - coming.front[f].fuel[0]) / 2, o.fuel[1] = f1 * 78 / 100, o.fuel[2] = f1 - o.fuel[1];
        o.men = std::max<int64_t>(0, o.men - q.men - coming.front[f].men);
        o.trains += int32_t(1500 * weight[f] / std::max<int64_t>(1, all * 20 + fallen));
        q.usedShells = q.usedFuel = q.usedAvgas = 0;
    }

    const Supply s = e.day(d);
    home.metres = s.railMetres;
    auto lately = [](auto& usual, auto today) { usual = std::decay_t<decltype(usual)>(usual + (today - usual) / 8); };
    for (int f = 0; f < kFronts; ++f) {
        auto& u = home.asked.front[f];
        auto& t = d.front[f];
        for (int c = 0; c < kShells; ++c) lately(u.shells[c], t.shells[c]);
        for (int k = 0; k < 3; ++k) lately(u.fuel[k], t.fuel[k]);
        for (int k = 0; k < kKinds; ++k) lately(u.want[k], t.want[k]);
        for (int i = 0; i < kDesigns; ++i) lately(u.lost[i], t.lost[i]);
        lately(u.men, t.men), lately(u.dead, t.dead), lately(u.hurt, t.hurt), lately(u.trains, t.trains);
    }
    for (int f = 0; f < kFronts; ++f) {
        auto& q = home.depot[f];
        for (int c = 0; c < kShells; ++c) q.shells[c] += s.front[f].shells[c];
        q.fuel += s.front[f].fuel[1] + s.front[f].fuel[2], q.avgas += s.front[f].fuel[0], q.men += s.front[f].men;
        for (size_t i = 0; i < data.designs.size(); ++i) {
            const int k = data.designs[i].kind;
            if (tank(k)) home.tanks += s.front[f].pieces[i];
            else if (gun(k)) home.guns += s.front[f].pieces[i];
            else if (int r = role(k); r >= 0) home.planes[r] += s.front[f].pieces[i];
        }
    }
    for (auto& a : s.ready) recruit(a);

    // Weapons go to those who are short of them and out of the fight. Broken up at home, a division leaves the map.
    for (auto& u : units) if (u.nation == home.nation && !u.gone_()) {
        const bool quiet = u.inField() && u.state != State::Away && !(war(u.nation) && hostileNear(u.cell, u.nation) > 0);
        // What becomes of the divisions given up in history is written in the changes: they go on their day, not before.
        const bool leaves = [&] { for (size_t i = 0; i < changes.size(); ++i) if (changes[i].id == u.id && changes[i].what >= Change::Into && changes[i].what != Change::Furlough && (i >= changed.size() || !changed[i])) return true; return false; }();
        if (quiet && !leaves && u.formation >= 0 && e.formations()[size_t(u.formation)].stage == Formation::Gone) {
            say(Event::Done, u.nation, u.cell, 1, u.name + " is broken up; its men and weapons go to other divisions", true).unit = int(&u - units.data());
            u.men = 0, u.tanks = u.broken = u.guns = 0, u.endCell = u.cell, u.endHour = hour, u.formation = -1;
            put(int(&u - units.data()), -1);
            u.state = State::Disbanded, u.next = u.assault = -1, u.path.clear(), u.train = Rail::None;
            continue;
        }
        const Type& t = types[size_t(u.type)];
        if (!quiet || u.cut) continue;
        const int wantTanks = t.tanks * u.start / std::max(1, t.men) - u.tanks - u.broken, wantGuns = t.guns * u.start / std::max(1, t.men) - u.guns;
        const int newTanks = int(std::clamp<int64_t>(std::min<int64_t>(wantTanks, home.tanks / 1000), 0, t.tanks / 10 + 1)), newGuns = int(std::clamp<int64_t>(std::min<int64_t>(wantGuns, home.guns / 1000), 0, t.guns / 10 + 1));
        u.tanks = int16_t(u.tanks + newTanks), u.guns = int16_t(u.guns + newGuns);
        home.tanks -= newTanks * 1000, home.guns -= newGuns * 1000;
    }
    for (auto& w : wings) if (w.nation == home.nation && w.planes < w.start) {
        int64_t& pool = home.planes[int(w.role)];
        const int n = int(std::min<int64_t>({pool / 1000, w.start - w.planes, w.start / 10 + 1}));
        w.planes = int16_t(w.planes + n), pool -= n * 1000;
    }
    home.countedGuns = 0;
    for (auto& u : units) if (u.nation == home.nation) home.countedGuns += u.guns;
}

// A division is formed. It takes the name history gave the next one of its kind; when those run out it is a new one.
void Campaign::recruit(const Supply::Arrival& a) {
    const Formation& f = home.economy.formations()[size_t(a.formation)];
    auto fits = [&](const Unit& u) { auto& k = home.kinds[size_t(u.type)]; return u.nation == home.nation && std::find(k.begin(), k.end(), int16_t(a.type)) != k.end(); };
    int best = -1;
    joined.resize(later.size());
    for (size_t i = 0; i < later.size(); ++i) if (fits(later[i]) && !joined[i] && (best < 0 || later[i].ready < later[size_t(best)].ready)) best = int(i);
    for (auto& u : units) if (u.formation == a.formation) return;                      // home from refitting
    Unit u;
    if (best >= 0) u = later[size_t(best)], u.cell = room(u.cell, u.nation);
    else {
        for (size_t i = 0; i < types.size() && !fits(u); ++i) u.nation = types[i].nation, u.type = int16_t(i);
        if (!fits(u)) return;                                   // flak, corps troops: the map does not show them
        const std::string kind = home.files->data->types[size_t(a.type)].name;
        u.id = "raised:" + std::to_string(a.formation), u.name = kind + " (new " + std::to_string(f.number) + ")", u.dug = 0;
        for (auto& c : ground->cities) if (c.country == home.nation && (u.cell < 0 || c.capital)) u.cell = c.cell;
    }
    if (u.cell < 0 || !friends(u.nation, owner[size_t(u.cell)])) return;
    const Type& t = types[size_t(u.type)];
    int64_t tanks = 0, guns = 0;
    for (int k = 0; k < kKinds; ++k) tanks += tank(k) ? f.have[k] : 0, guns += gun(k) ? f.have[k] : 0;
    int64_t needGuns = 0;
    for (int k = 0; k < kKinds; ++k) needGuns += gun(k) ? home.files->data->types[size_t(a.type)].need[k] * 1000 : 0;
    const int weeks = std::max(1, home.files->data->types[size_t(a.type)].weeks);
    u.formation = int16_t(a.formation), u.start = t.men, u.men = int32_t(int64_t(t.men) * f.men / std::max(1, home.files->data->types[size_t(a.type)].men));
    u.tanks = int16_t(std::min<int64_t>(t.tanks, tanks / 1000)), u.guns = int16_t(t.guns * guns / std::max<int64_t>(1, needGuns)), u.broken = 0;
    u.experience = int16_t(u.experience * std::clamp(400 + 600 * f.trained / (weeks * 7), 400, 1000) / 1000);
    u.target = u.cell, u.ready = hour, u.state = State::Ready;
    nations[u.nation].start += u.start;
    if (best >= 0) joined[size_t(best)] = 1;
    const std::string news = u.name + " is ready for the field" + (a.quality < 800 ? ", weak in weapons or training" : "");
    const int cell = u.cell;
    enlist(std::move(u));
    say(Event::Arrives, home.nation, cell, 1, news, true).unit = int(units.size()) - 1;
}
}  // namespace campaign
