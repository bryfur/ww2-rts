// Supply: from the cities along whole railways to the railheads, and by road from there. Pockets live on what is in them.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

// What the columns of a division carry when they are full, and for it those of corps, flak and bombers: kilograms. Ours, set so that the campaign in Poland uses about the
// 61,000 t of shells the sources give (data/nation/sources.tsv, LONG_AMMO).
int64_t shellLoad(const Type& t) { return t.men * 20 + t.guns * 12000 + t.tanks * 800; }
int64_t fuelLoad(const Type& t) { return t.trucks * 145 + t.tanks * 600; }
namespace {
constexpr float kFood = 0.6f, kAmmo = 0.65f, kFuel = 0.41f, kLittleFuel = 0.1f;       // points that fill a thousandth of each
constexpr int kMetres = 600;                                    // of track a day for each point of repair, above what the troops do themselves
}  // namespace

// How much of what the units of each front want its depots can give: shells, fuel. Thousandths would do; it is not stored.
void Campaign::rations(Country& home) const {
    auto& share = home.share;
    for (auto& s : share) s[0] = s[1] = 1;
    int64_t want[nation::kFronts][2] = {};
    for (auto& u : units) if (u.nation == home.nation && !u.gone_() && u.state != State::OnTrain && u.state != State::OnShip && !u.cut && (companies || u.state != State::Away)) {
        const Type& t = types[size_t(u.type)];
        auto& w = want[home.frontOf(u.cell)];
        w[0] += shellLoad(t) * (1000 - u.ammo) / 1000, w[1] += fuelLoad(t) * (1000 - u.fuel) / 1000;
    }
    for (int f = 0; f < nation::kFronts; ++f) {
        // The guns need their own shells: a class that is missing counts as much as all the others together.
        const auto& d = home.depot[f];
        float all = 0, worst = 1;
        for (int c = 0; c < nation::kShells; ++c) {
            const float r = std::min(1.0f, float(d.shells[c]) * 1000 / float(std::max<int64_t>(1, want[f][0] * kParts[c])));
            all += r * float(kParts[c]) / 1000, worst = std::min(worst, r);
        }
        share[f][0] = (all + worst) / 2, share[f][1] = std::min(1.0f, float(d.fuel) / float(std::max<int64_t>(1, want[f][1])));
    }
}

// `points` arrive by road; bread, shells and fuel share them by what is lacking.
Campaign::Loads Campaign::loads(const Unit& u, float points) const {
    const Type& t = types[size_t(u.type)];
    // In a pocket there is the town's bread. Shells are what was inside when it closed, and in a fortified town a little from its
    // arsenal; petrol there is none, and the depots of the front are outside.
    const Country* k0 = books(u.nation);
    const bool shut = u.cut > 0, ours = k0 && !shut;
    const nation::Front f = ours ? k0->frontOf(u.cell) : nation::East;
    const float fuel = t.motorised ? kFuel : kLittleFuel;
    float food = float(1000 - u.supply) * kFood, ammo = float(1000 - u.ammo) * kAmmo * (ours ? k0->share[f][0] : 1), drive = float(1000 - u.fuel) * fuel * (ours ? k0->share[f][1] : 1);
    if (shut) ammo = stronghold(u.cell) ? std::min(ammo, points / 4) : 0, drive = 0;
    const float all = food + ammo + drive, k = all > points ? points / all : 1;
    return {int(food * k / kFood), int(ammo * k / kAmmo), int(drive * k / fuel)};
}
// What the road brings to a square in six hours. Horse columns reach less far than lorries.
float Campaign::road(const Unit& u) const {
    int f = flow[size_t(u.cell)];
    if (!types[size_t(u.type)].motorised) f = std::max(0, f - std::max(0, int(haul[size_t(u.cell)]) - 60) / 4);
    return float(f) * 1.3f;
}
int Campaign::shellsIn(const Unit& u, int ammo, int hours) const {
    if (u.cut > 0) return 0;
    Unit v = u;
    v.ammo = int16_t(std::clamp(ammo, 0, 1000));
    for (int h = 0; h + 6 <= hours; h += 6) { const Loads l = loads(v, road(v)); v.supply = int16_t(std::min(1000, v.supply + l.food)), v.ammo = int16_t(v.ammo + l.ammo), v.fuel = int16_t(v.fuel + l.fuel); }
    return v.ammo - std::clamp(ammo, 0, 1000);
}
void Campaign::feed(Unit& u, float points) {
    const Type& t = types[size_t(u.type)];
    Country* k0 = books(u.nation);
    const bool ours = k0 && u.cut <= 0;
    const nation::Front f = ours ? k0->frontOf(u.cell) : nation::East;
    const auto [bread, a, d] = loads(u, points);
    u.supply = int16_t(std::min(1000, u.supply + bread)), u.ammo = int16_t(u.ammo + a), u.fuel = int16_t(u.fuel + d);
    if (!ours) return;
    auto& q = k0->depot[f];
    const int64_t shells = shellLoad(t) * a / 1000, petrol = std::min(q.fuel, fuelLoad(t) * d / 1000);
    for (int c = 0; c < nation::kShells; ++c) q.shells[c] -= std::min(q.shells[c], shells * kParts[c] / 1000);
    q.usedShells += shells, q.fuel -= petrol, q.usedFuel += petrol;
}

// Tonnes that go to a division on a usual day of the front: bread and what its own country does not give, fodder, shells and petrol for what its columns have used up, spread over two days.
int64_t Campaign::wants(const Unit& u) const {
    const Type& t = types[size_t(u.type)];
    return (int64_t(u.men) * 2 + int64_t(t.horses) * 5 + (shellLoad(t) * (1000 - u.ammo) + fuelLoad(t) * (1000 - u.fuel)) / 2000) / 1000 + 1;
}
// How much of that gets there, per cent: everybody on the way back to the railway wants the same road, and it carries what it carries. The way is the one supplies() has just found.
std::vector<uint8_t> Campaign::carried(std::vector<int32_t>* load) const {
    const Ground& g = *ground;
    std::vector<uint8_t> out(units.size(), 100);
    if (!skies_) return out;
    // desert: whoever lives there by one road shares it already, in supplies(): not a second time.
    static thread_local std::vector<int32_t> asked, stamp;      // [square]: tonnes a day over it
    static thread_local std::vector<int> touched;
    if (asked.size() != g.size()) asked.assign(g.size(), 0);
    touched.clear();
    auto back = [&](int c) {                                    // a step nearer to the railway: 8 km at the least
        int best = -1, far = haul[size_t(c)];
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && haul[size_t(q)] >= 0 && haul[size_t(q)] < far && friends(owner[size_t(c)], owner[size_t(q)])) far = haul[size_t(q)], best = q;
        return best;
    };
    auto fed = [&](const Unit& u) { return u.inField() && war(u.nation) && (companies || u.state != State::Away) && haul[size_t(u.cell)] > 0; };
    for (auto& u : units) if (fed(u)) { const auto w = int32_t(wants(u)); for (int c = u.cell; c >= 0 && haul[size_t(c)] > 0; c = back(c)) { if (!asked[size_t(c)]) touched.push_back(c); asked[size_t(c)] += w; } }
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; fed(u)) {
        int64_t part = 100;
        for (int c = u.cell; c >= 0 && haul[size_t(c)] > 0; c = back(c)) part = std::min(part, roadTons(c) * 100 / std::max(1, asked[size_t(c)]));
        out[i] = uint8_t(std::clamp<int64_t>(part, 0, 100));
    }
    if (load) *load = asked;
    for (int c : touched) asked[size_t(c)] = 0;
    return out;
}

bool Campaign::besieged(const Unit& u) const {
    int closed = 0;
    for (int d = 0; d < 8; ++d) {
        bool foe = false;
        for (int c = ground->step(u.cell, d), k = 0; c >= 0 && k < 2 && !foe; c = ground->step(c, d), ++k) {
            foe = !ground->land[size_t(c)];                     // the sea closes a side as well
            for (int j : at(c)) foe |= enemies(u.nation, units[size_t(j)].nation);
        }
        closed += foe;
    }
    return closed >= 6;
}

int Campaign::laying(uint8_t n) const { return n == soviet_ ? 9 : books(n) ? std::clamp(20 + books(n)->metres / kMetres, 20, 60) : nations[n].skill > 0 ? 30 : 15; }

// Where nobody shoots any more the lines are put back all the same: once a day, from every sound end of a line, as fast as behind a front without an enemy.
void Campaign::relay() {
    const Ground& g = *ground;
    std::vector<int> next;
    for (int c : g.landCells) if (const uint8_t o = owner[size_t(c)]; g.rail[size_t(c)] && track[size_t(c)] < 100 && o && !war(o))
        for (int d = 0; d < 8; ++d) if (const int q = g.rail[size_t(c)] >> d & 1 ? g.step(c, d) : -1; q >= 0 && track[size_t(q)] >= 100 && !enemies(o, owner[size_t(q)])) { next.push_back(c); break; }
    for (int c : next) {
        auto down = std::find_if(bridges.begin(), bridges.end(), [&](const Bridge& b) { return b.cell == c && b.rail && b.state == Bridge::Blown && !b.battle; });
        if (down != bridges.end()) mend(*down, 24);
        else track[size_t(c)] = uint8_t(std::min(100, track[size_t(c)] + laying(owner[size_t(c)]) * 2 * 4));
    }
}

void Campaign::supplies() {
    const Ground& g = *ground;
    const int age = warAge();
    static thread_local std::vector<int> queue, area;
    static thread_local std::vector<std::vector<int>> bucket;
    area.assign(g.size(), 0);
    std::vector<uint8_t> main{0};                               // [area]: joined to its country
    std::vector<int> stores{0};                                 // [area]: division-hours in its cities
    std::vector<int> eaters{0};
    for (int c : g.landCells) if (war(owner[size_t(c)])) flow[size_t(c)] = 0, haul[size_t(c)] = -1;

    // Areas: land of one side that hangs together.
    for (int c0 : g.landCells) {
        uint8_t o = owner[size_t(c0)];
        if (!war(o) || area[size_t(c0)]) continue;
        const int id = int(main.size());
        queue.clear(), queue.push_back(c0), area[size_t(c0)] = id;
        int sources = 0, store = 0;
        for (size_t i = 0; i < queue.size(); ++i) {
            int c = queue[i];
            if (int k = g.city[size_t(c)]; k >= 0) {
                const City& q = g.cities[size_t(k)];
                if (country(q) == owner[size_t(c)] && q.people >= 40) ++sources;
                store += stock[size_t(k)];
            }
            for (int d = 0; d < 8; ++d) if (int q = g.step(c, d); q >= 0 && !area[size_t(q)] && g.land[size_t(q)] && owner[size_t(q)] && friends(o, owner[size_t(q)])) area[size_t(q)] = id, queue.push_back(q);
        }
        // A ring around one city is a siege; a country is something with land and several towns. 450 squares is 29,000 square km.
        main.push_back(queue.size() >= 450 && sources >= 3), stores.push_back(store), eaters.push_back(0);
        // A country taking back its strength in another's land counts by its army's way home, so an area without a source but
        // touching the sea (an expeditionary force) would be cut off; nobody is in that position in 1939.
        if (!main.back()) continue;

        // Along the rails from every town that can feed an army.
        auto& rail = queue;                                     // reuse: start again with the sources
        std::vector<int> land(queue.begin(), queue.end());
        rail.clear();
        for (int c : land) if (int k = g.city[size_t(c)]; k >= 0 && g.cities[size_t(k)].people >= 40 && country(g.cities[size_t(k)]) == owner[size_t(c)] && g.rail[size_t(c)] && track[size_t(c)] >= 100) haul[size_t(c)] = 0, rail.push_back(c);
        for (size_t i = 0; i < rail.size(); ++i) {
            int c = rail[i];
            for (int d = 0; d < 8; ++d) if (g.rail[size_t(c)] >> d & 1) {
                int q = g.step(c, d);
                if (q < 0 || area[size_t(q)] != id || haul[size_t(q)] >= 0) continue;
                bool front = !threat_[owner[size_t(q)]].empty() && threat_[owner[size_t(q)]][size_t(q)] > 0;
                if (track[size_t(q)] >= 100 && !front) haul[size_t(q)] = 0, rail.push_back(q);
                else if (track[size_t(q)] < 100 && !front) {    // engineers work outwards from the railhead
                    // German railway troops put lines in Poland back at roughly 10 km a day each. Invented: others are slower;
                    uint8_t o2 = owner[size_t(q)];
                    // First the bridge, if one is down there. Only while they are there does it go on.
                    if (auto down = std::find_if(bridges.begin(), bridges.end(), [&](const Bridge& b) { return b.cell == q && b.rail && b.state == Bridge::Blown && !b.battle; }); down != bridges.end()) { mend(*down, 6); continue; }
                    // the Soviet Union also has to change the gauge. Without an enemy left they get on twice as fast.
                    int rate = laying(o2) * (quiet_[o2] ? 2 : 1);
                    track[size_t(q)] = uint8_t(std::min(100, track[size_t(q)] + rate));
                }
            }
        }
        // By road, in buckets of a kilometre.
        const int most = 400;
        bucket.resize(size_t(most) + 1);
        for (auto& b : bucket) b.clear();
        for (int c : rail) bucket[0].push_back(c);
        for (int k = 0; k <= most; ++k) for (size_t i = 0; i < bucket[size_t(k)].size(); ++i) {
            int c = bucket[size_t(k)][i];
            if (haul[size_t(c)] != k) continue;
            for (int d = 0; d < 8; ++d) {
                int q = g.step(c, d);
                if (q < 0 || area[size_t(q)] != id) continue;
                float km = (d & 1 ? 11.3f : 8.0f) * 100 / float(std::max<int>(30, g.road[size_t(q)]));
                Land l = Land(g.land[size_t(q)]);
                km *= l == Land::Mountain ? 2.0f : l == Land::Marsh ? 1.6f : l == Land::Hills ? 1.2f : 1.0f;
                if (skies_) km *= 200 / float(skies_->soil[size_t(q)].wheels + skies_->soil[size_t(q)].horse);         // lorries and carts, by the ground of today
                if (g.great[size_t(c)] >> d & 1 && !bears(c, 5, true)) km += 10;
                if (!threat_[owner[size_t(q)]].empty() && threat_[owner[size_t(q)]][size_t(q)]) km *= at(q).empty() ? 3.0f : 1.3f;       // under fire, or past enemies
                km *= 1 + float(harried(q, owner[size_t(q)])) / 200;
                int v = k + std::max(1, int(km));
                if (v <= most && (haul[size_t(q)] < 0 || v < haul[size_t(q)])) haul[size_t(q)] = int16_t(v), bucket[size_t(v)].push_back(q);
            }
        }
        for (int c : land) if (haul[size_t(c)] >= 0) flow[size_t(c)] = uint8_t(std::clamp(118 - haul[size_t(c)] * 100 / 210, 0, 100));     // full to 40 km, nothing beyond 250
    }

    for (auto& u : units) if (u.inField() && war(u.nation)) ++eaters[size_t(area[size_t(u.cell)])];
    std::vector<int> eaten(main.size());
    std::vector<float> landed_;                                 // troops in an ally's land over the sea: allies.cpp
    std::vector<std::vector<uint8_t>> whole;                    // the land that hangs together with the ally's capital: whoever stands there with a harbour is not cut off, however small it is
    for (auto& f : overseas) landed_.push_back(landed(f)), whole.push_back(seat(f.host) >= 0 && friends(f.nation, owner[size_t(seat(f.host))]) && f.hq >= 0 ? landOf(f.nation, {seat(f.host)}) : std::vector<uint8_t>(g.size()));
    if (home) rations(home);
    for (auto& k : lands) rations(k);
    const std::vector<uint8_t> comes = carried();
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.gone_() || !war(u.nation) || u.state == State::OnTrain || u.state == State::OnShip || (u.state == State::Away && !companies)) continue;       // away in a battle opened by hand: it comes back with what it has
        int a = area[size_t(u.cell)];
        if (!friends(u.nation, owner[size_t(u.cell)])) a = 0;
        const bool guest = !a && passes(u.nation, owner[size_t(u.cell)]) && !war(owner[size_t(u.cell)]);        // an ally at peace, Malta say, feeds it
        if (guest) u.cut = 0, u.supply = int16_t(std::min(1000, u.supply + 100));
        else if (a && main[size_t(a)]) {
            u.cut = 0;
            const int over = landed_.empty() ? -1 : this->guest(u);
            feed(u, (over < 0 ? road(u) : road(u) * landed_[size_t(over)]) * float(comes[i]) / 100);
            if (age > 48 && haul[size_t(u.cell)] < 0) u.cut = 1;
        } else if (const int over = landed_.empty() ? -1 : this->guest(u); over >= 0 && landed_[size_t(over)] > 0.25f && whole[size_t(over)][size_t(u.cell)]) {
            u.cut = 0;
            feed(u, 60 * landed_[size_t(over)]);
        } else {
            u.cut = int16_t(std::min(9999, u.cut + 6));
            if (a && stores[size_t(a)] > eaten[size_t(a)]) feed(u, 60), eaten[size_t(a)] += 6;
        }
        u.siege = int16_t(u.cut && besieged(u) ? std::min(9999, u.siege + 6) : u.cut ? std::max(0, u.siege - 6) : 0);
        // Bread, oats and cattle from the land; in a pocket that is eaten bare in some days.
        u.supply = int16_t(std::min(1000, u.supply + (types[size_t(u.type)].motorised ? 7 : 23) * std::clamp(144 - u.cut, 0, 96) / 96));
    }
    // What was eaten comes out of the stores of that pocket.
    for (size_t k = 0; k < g.cities.size(); ++k) {
        int a = area[size_t(g.cities[k].cell)];
        if (!a || !eaten[size_t(a)] || !stock[k]) continue;
        int take = std::min<int>(stock[k], eaten[size_t(a)]);
        stock[k] = int16_t(stock[k] - take), eaten[size_t(a)] -= take;
    }
}
}  // namespace campaign
