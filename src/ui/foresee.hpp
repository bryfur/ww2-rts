// Which of his divisions is about to meet the enemy somewhere worth seeing. Only from what his side knows: his own divisions, and reports of the other's; so it may be wrong
// about who stands there. No graphics; src/ui/test_lead.cpp runs whole wars through it, and leads what it finds.
// The sign is the hour in which a division goes over to the attack. Marches say it earlier and are wrong three times in five (measured in eight wars of fourteen days):
// a division stands for days before an enemy who is too strong for it.
#pragma once
#include "campaign/battlefield.hpp"
#include "campaign/campaign.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace ui {
struct Meeting {
    int unit = -1, foe = -1;                                    // his division; a handle for the report of the other
    int cell = -1;                                              // the square where they meet: the one attacked
    float worth = 0;                                            // of a look; all of it ours
    bool his = false;                                           // on a way he painted himself, or under his own hand
    bool attacked = false;                                      // the other comes
};

// Of a whole country, the best first. `seen`: what sightings() says to it. `was`: the square each division attacked an hour ago, -1 for none.
inline std::vector<Meeting> foresee(const campaign::Campaign& c, uint8_t nation, const std::unordered_map<int, campaign::Sighting>& seen, const std::vector<int32_t>& was) {
    using namespace campaign;
    std::vector<Meeting> out;
    if (was.size() != c.units.size() || c.hour % 24 < 5 || c.hour % 24 > 15) return out;        // it takes an hour or two until the first of them go, and by night there is nothing to be seen
    const Ground& g = *c.ground;
    auto quick = [](Type::Kind k) { return k == Type::Panzer || k == Type::Motor || k == Type::Cavalry; };
    auto known = [&](int i) { const auto it = seen.find(i); return it != seen.end() && !it->second.peacetime && c.hour - it->second.hour <= 12 ? &it->second : nullptr; };
    auto fit = [&](const Unit& u) { const Type& t = c.types[size_t(u.type)]; return u.nation == nation && u.inField() && (u.state == State::Ready || (c.companies && u.state == State::Away)) && u.men >= 2500 && t.kind != Type::Fortress && !t.local && !u.name.starts_with("SS"); };      // nobody is invited to lead those
    auto weigh = [&](Meeting m, const Sighting& foe) {
        const Unit& u = c.units[size_t(m.unit)];
        const float theirs = float(foe.men > 0 ? foe.men : foe.brigade ? 6000 : 12000), ours = float(u.men);
        m.worth = 0.6f + (quick(c.types[size_t(u.type)].kind) ? 1.0f : 0.0f) + (foe.known && quick(foe.kind) ? 1.2f : 0.0f) + 1.5f * std::min(theirs, ours) / std::max(theirs, ours);        // neither a massacre nor a hopeless stand
        if (const int town = g.city[size_t(m.cell)]; town >= 0) m.worth += std::min(0.8f, 0.2f + float(g.cities[size_t(town)].people) / 200);
        for (int h = u.hq, deep = 0; h >= 0 && deep < 6 && !m.his; h = c.hqs[size_t(h)].parent, ++deep) m.his = c.hqs[size_t(h)].held;
        if (m.his |= u.held) m.worth += 4;
        out.push_back(m);
    };
    for (size_t i = 0; i < c.units.size(); ++i) {
        const Unit& u = c.units[i];
        if (u.assault < 0 || was[i] >= 0 || !u.inField()) continue;
        const Sighting* foe = nullptr;
        if (fit(u)) {                                           // ours goes over to the attack: against the greatest of those reported there
            for (auto& [k, s] : seen) if (s.cell == u.assault && known(k) && c.enemies(nation, s.nation) && (!foe || s.men > foe->men || (s.men == foe->men && s.unit < foe->unit))) foe = &s;
            if (foe) weigh({int(i), foe->unit, u.assault, 0, false, false}, *foe);
        } else if (c.enemies(nation, u.nation) && (foe = known(int(i)))) {        // one we know of comes for one of ours
            for (int j : c.at(u.assault)) if (fit(c.units[size_t(j)])) { weigh({j, int(i), u.assault, 0, false, true}, *foe); break; }
        }
    }
    std::stable_sort(out.begin(), out.end(), [](const Meeting& a, const Meeting& b) { return a.worth > b.worth; });
    return out;
}
// Would a battle open if he went there now? A report may be old and the other gone: nobody is called to an empty field (one Polish call in three came to nothing).
inline void dropIdle(std::vector<Meeting>& all, const campaign::Campaign& c, uint8_t nation) {
    if (all.empty()) return;
    const auto open = battlefield::clashes(c, nation);
    std::erase_if(all, [&](const Meeting& m) {
        return std::none_of(open.begin(), open.end(), [&](const battlefield::Clash& k) { return std::find(k.attackers.begin(), k.attackers.end(), m.unit) != k.attackers.end() || std::find(k.defenders.begin(), k.defenders.end(), m.unit) != k.defenders.end(); });
    });
}
// Seldom: the longer nobody has called, the less it takes. `last`: the hour of the last slip; `gap`: hours that must lie between, more if he said no.
inline const Meeting* worthACall(const std::vector<Meeting>& all, int hour, int last, int gap) {
    if (all.empty() || hour - last < gap) return nullptr;
    const float least = 3.4f - 1.4f * std::min(1.0f, float(hour - last - gap) / 48);
    return all[0].worth >= least ? &all[0] : nullptr;
}
}  // namespace ui
