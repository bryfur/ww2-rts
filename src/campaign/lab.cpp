// Laboratories and doctrine (src/research, docs/research.md) in this war: every night they are shown who is at war with whom, and what they make of it goes where the war already has a place for it.
//   tank, together, spread   what a tank weighs in Campaign::power(): of an armoured division when it attacks, or lent to infantry; and how many are lost
//   foot, guns, quickfire    men and guns there; quickfire only in defence. setpiece: how far heavy guns open works, in fight()
//   antitank, stand, spare   in fight(): what a defence takes of tanks; the cohesion below which it gives way; its men. pursue: what a beaten division loses on its way back
//   step, bridge             attacks from several sides; attacks over rivers
//   fighter, sweep, warning  a group's weight over a zone; warning over land of its own side. bomber, cover, support, rails: what bombers do, and are spared (air.cpp)
//   read                     intel.cpp. talk, orders: Nation::planHours. heal: men a day that come back, or the hospitals of the economy
//   submarine, escort, convoy, hunt   Navy::Craft. tankworks and the rest: Economy::Laboratory
// Everything is against history, and one while nothing is otherwise. Nothing here is in a file but research::Research itself.
#include "campaign.hpp"
#include "sim/sim.hpp"
#include <cmath>

namespace campaign {
using namespace research;

float Campaign::wingCraft(const Wing& w) const {
    if (!science[w.nation]) return 1;
    if (w.role != Role::Fighter) return craft(w.nation, Bomber);
    const int cell = w.zone < 0 ? -1 : std::min(ground->h - 1, w.zone / zonesWide_ * kZone + kZone / 2) * ground->w + std::min(ground->w - 1, w.zone % zonesWide_ * kZone + kZone / 2);
    return craft(w.nation, Fighter) * craft(w.nation, Sweep) * (cell >= 0 && friends(w.nation, law[size_t(cell)]) ? craft(w.nation, Warning) : 1.0f);
}
int Campaign::skilled(const Unit& u, sim::Branch b, int experience) const {
    if (!science[u.nation]) return experience;
    const float f = b == sim::Branch::Tank || b == sim::Branch::Tankette || b == sim::Branch::ArmouredCar ? craft(u.nation, Tank) : b == sim::Branch::AntiTank ? craft(u.nation, AntiTank) : b == sim::Branch::Artillery ? craft(u.nation, Artillery) : craft(u.nation, Foot);
    return f == 1 ? experience : std::clamp(int(std::lround(float(experience) * f)), 100, 950);
}

void Campaign::study() {
    const Data& d = *lab.data;
    const int n = int(d.countries.size()), day = hour / 24;
    std::vector<uint8_t> who(size_t(n), 0);                     // [country of the tables]: the one on the map; 0: beyond it
    for (int k = 1; k < here() && k < int(nations.size()); ++k) if (science[size_t(k)]) who[size_t(science[size_t(k)]) - 1] = uint8_t(k);
    World w;
    w.day = day, w.of.resize(size_t(n));
    auto great = [&](int c) { return !d.countries[size_t(c)].teams.empty() && d.countries[size_t(c)].teams.back().second >= 3; };
    bool fighting = false;
    for (int a = 0; a < n; ++a) if (const uint8_t x = who[size_t(a)]) {
        World::Side& s = w.of[size_t(a)];
        s.gone = nations[x].fallen;
        for (int b = 0; b < n; ++b) if (const uint8_t y = who[size_t(b)]; y && a != b) {
            if (friends(x, y)) s.friends |= 1u << b;
            if (enemies(x, y) && !nations[x].fallen) s.foes |= 1u << b, s.war |= great(b), fighting = true;
        }
        // Of ten thousand men, those of yesterday.
        const Toll *last = nullptr, *before = nullptr;
        for (size_t i = tolls.size(); i-- > 0 && !before && tolls[i].day >= day - 3;) if (tolls[i].nation == x) (last ? before : last) = &tolls[i];
        if (last && before) s.losses = int(std::clamp<int64_t>(int64_t(last->dead - before->dead) * 10000 / std::max(1, nations[x].start), 0, 200));
    }
    // Those beyond the map have the wars they had, as far as these are there.
    const int us = d.country("US"), gb = d.country("GB"), de = d.country("DE");
    for (int c = 0; c < n; ++c) if (!who[size_t(c)] && d.countries[size_t(c)].away) w.of[size_t(c)].war = day >= d.countries[size_t(c)].war;
    if (us >= 0 && gb >= 0 && de >= 0 && day >= d.countries[size_t(us)].war && (w.of[size_t(gb)].foes >> de & 1)) w.of[size_t(us)].foes |= 1u << de, w.of[size_t(de)].foes |= 1u << us;
    if (fighting) for (int c : ground->landCells) if (const uint8_t a = owner[size_t(c)]; a && science[a]) for (int k : {0, 2}) if (const int q = ground->step(c, k); q >= 0) if (const uint8_t b = owner[size_t(q)]; b != a && science[b] && enemies(a, b))
        w.of[size_t(science[a]) - 1].meets |= 1u << (science[b] - 1), w.of[size_t(science[b]) - 1].meets |= 1u << (science[a] - 1);
    // How much of what a model can do has really been built, where the books are kept.
    lab.built.assign(size_t(n), {});
    for (int c = 0; c < n; ++c) if (const Country* k = who[size_t(c)] ? books(who[size_t(c)]) : nullptr) {
        const nation::Month m = k->economy.months().empty() ? k->economy.now() : k->economy.months().back();
        if (m.ration > 0) w.of[size_t(c)].bread = m.ration / 10;
        if (m.used[nation::Petrol] > 0 && m.made[nation::Petrol] * 2 < m.used[nation::Petrol]) w.of[size_t(c)].petrol = int(std::min<int64_t>(999, k->economy.stock(nation::Petrol) * std::max(1, m.days) / m.used[nation::Petrol]));
        auto& b = lab.built[size_t(c)];
        b.assign(d.programmes.size(), -1);
        const nation::Data& e = *k->files->data;
        auto count = [&](const std::vector<std::string>& designs, int programme) {
            int64_t his = 0, all = 0;
            for (auto& id : designs) if (const int i = e.design(id); i >= 0) {
                his += k->economy.fielded(i), all = 0;
                for (size_t j = 0; j < e.designs.size(); ++j) if (e.designs[j].kind == e.designs[size_t(i)].kind || (e.designs[j].kind >= nation::LightTank && e.designs[j].kind <= nation::HeavyTank && e.designs[size_t(i)].kind >= nation::LightTank && e.designs[size_t(i)].kind <= nation::HeavyTank)) all += k->economy.fielded(int(j));
            }
            if (all > 0) b[size_t(programme)] = int(his * 1000 / all); else if (programme >= d.tables && d.tables) b[size_t(programme)] = 0;
        };
        for (auto& r : d.rows) if (r.country == c && !r.designs.empty()) count(r.designs, r.programme);
        for (size_t p = 0; p < d.programmes.size(); ++p) if (d.programmes[p].own == c) count(d.programmes[p].designs, int(p));
    }
    lab.led = player && science[player] ? science[player] - 1 : -1;
    lab.step(w);
    armoury();
    outfit();
}

// What follows from it: worked out again after a file is read.
void Campaign::outfit() {
    if (!lab) return;
    const Data& d = *lab.data;
    for (int x = 1; x < here() && x < int(nations.size()); ++x) if (science[size_t(x)]) {
        const int c = science[size_t(x)] - 1;
        const auto n = uint8_t(x);
        // Whoever reads what the other sends to his convoys finds them; whoever reads what he sends to his boats leads the convoys round them, and finds the boats: service.cpp.
        float reads = 0;
        for (auto& k : keys) if (k.by == n) reads = std::max(reads, float(k.reads) / 1000);
        if (sea) sea.craft[size_t(x)] = {craft(n, Submarine) * (1 + 0.3f * reads), craft(n, Escort) * (1 + 0.2f * reads), craft(n, Convoy) * (1 + 0.3f * reads), craft(n, Hunt) * (1 + 0.2f * reads)};
        // Orders: the hours of the files, by radio and by the way they are given. Where the books count officers, account() has them already.
        Country* k = books(n);
        const int quick = lab.edge(c, Orders) * lab.edge(c, Talk) / 1000;
        if (planOfFiles[size_t(x)] > 0) { const int hours = std::clamp(planOfFiles[size_t(x)] * 1000 / std::max(1, quick), 2, 100); if (k && k->planHours) k->planHours = int8_t(hours); else nations[size_t(x)].planHours = int8_t(hours); }
        if (!k) continue;
        nation::Economy::Laboratory l;
        const nation::Data& e = *k->files->data;
        l.from.reserve(e.designs.size());
        for (auto& g : e.designs) l.from.push_back(g.from);
        for (auto& r : d.rows) if (r.country == c && !r.designs.empty() && r.ready > start / 24) for (auto& id : r.designs) if (const int i = e.design(id); i >= 0) {
            const int due = lab.due(c, r.programme);
            l.from[size_t(i)] = due >= 1 << 20 ? 1 << 20 : e.designs[size_t(i)].from + due - r.ready;
        }
        for (size_t p = 0; p < d.programmes.size(); ++p) if (d.programmes[p].own == c) for (auto& id : d.programmes[p].designs) if (const int i = e.design(id); i >= 0) l.from[size_t(i)] = std::min(lab.due(c, int(p)), arsenal::kNever);      // of his own drawing
        static constexpr struct { const char* id; nation::Shop shop; Measure better; } kShops[] = {{"ammo", nation::AmmoShop, kMeasures}, {"guns", nation::GunShop, kMeasures}, {"tanks", nation::TankShop, TankWorks}, {"trucks", nation::TruckShop, kMeasures}, {"planes", nation::PlaneShop, PlaneWorks},
            {"ships", nation::Shipyard, ShipWorks}, {"civil", nation::CivilShop, kMeasures}};
        for (auto& q : kShops) l.shop[q.shop] = (q.better == kMeasures ? 0 : lab.edge(c, q.better) - 1000) - (c == lab.led && lab.touched() ? lab.takes(c, q.id) : 0);
        l.plant[nation::Synthetic] = lab.edge(c, Fuel) - 1000, l.plant[nation::Buna] = lab.edge(c, Rubber) - 1000, l.heal = lab.edge(c, Heal) - 1000;
        // Exercises beyond the usual ones, of an army that learns something new.
        if (c == lab.led) for (int a = 0; a < kArms; ++a) if (const Learning& q = lab.learning(c, Arm(a)); q.own && q.learnt < 1000000 && q.drill) l.petrol += q.drill * (a == research::Armour ? 90000 : 30000), l.shells += q.drill * (a == Guns_ ? 40000 : 10000);
        k->economy.laboratory(std::move(l));
    }
}
}  // namespace campaign
