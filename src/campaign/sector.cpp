// A sector handed to the company battle, and the result booked. While it is fought its divisions are Away: they hold
// their ground here, but the war above can neither move nor hurt them.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {

Sector Campaign::open(const std::vector<int>& who) {
    Sector s;
    s.hour = hour, s.id = ++sectors;
    for (int i : who) {
        if (i < 0 || size_t(i) >= units.size()) continue;
        Unit& u = units[size_t(i)];
        if (!u.inField() || u.state == State::Away) continue;
        if (s.forces.empty()) s.cell = u.cell;
        s.forces.push_back({i, u.men, u.tanks, u.guns, u.cohesion, u.supply, u.fatigue, u.dug, u.experience, u.facing, u.mission, u.cell, u.assault, u.target, u.ammo, u.fuel});
        u.was = u.state, u.sector = s.id, u.state = State::Away, u.next = -1, u.gone = 0;
    }
    rebuild();
    return s;
}
Sector Campaign::open(int cell, int reach) {
    std::vector<int> who;
    for (size_t i = 0; i < units.size(); ++i) if (units[i].inField() && ground->apart(units[i].cell, cell) <= reach) who.push_back(int(i));
    Sector s = open(who);
    s.cell = cell, s.reach = reach;
    return s;
}

void Campaign::giveWay(int i) {
    Unit& u = units[size_t(i)];
    if (u.inField() && u.state != State::Away) retreat(i, u.cell);
}

void Campaign::moveIn(int i, int cell) {
    Unit& u = units[size_t(i)];
    if (!u.inField() || u.state == State::Away || ground->apart(u.cell, cell) > 1) return;
    for (int j : at(cell)) if (enemies(u.nation, units[size_t(j)].nation) && units[size_t(j)].inField()) return;
    if (u.cell != cell) put(i, cell), u.path.clear();
    rebuild();
    if (enemies(u.nation, owner[size_t(cell)])) take(cell, u.nation);
}

void Campaign::close(const Outcome& o) {
    book(o, true);
    for (auto& u : units) if (u.state == State::Away && (!o.sector || u.sector == o.sector)) u.state = u.was;                     // not mentioned: nothing happened to it
    rebuild();
}

void Campaign::book(const Outcome& o, bool home_) {
    std::vector<int> back;
    for (auto& l : o.lines) {
        if (l.unit < 0 || size_t(l.unit) >= units.size()) continue;
        Unit& u = units[size_t(l.unit)];
        if (u.state != State::Away || (o.sector && u.sector != o.sector)) continue;
        back.push_back(l.unit);
        Nation& n = nations[u.nation];
        const int men = std::clamp(l.men, 0, u.men), lost = u.men - men, taken = std::clamp(l.prisoners, 0, lost);
        const int machines = u.tanks + u.broken, left = std::clamp(l.tanks + l.broken, 0, machines);
        n.dead += lost - taken, n.prisoners += taken, n.tanksLost += machines - left;
        u.lost += lost, u.men = men, u.tanks = int16_t(std::clamp(l.tanks, 0, left)), u.broken = int16_t(left - u.tanks), u.guns = int16_t(std::clamp<int>(l.guns, 0, u.guns));
        u.cohesion = int16_t(std::clamp(l.cohesion, 0, 1000)), u.supply = int16_t(std::clamp(l.supply, 0, 1000)), u.fatigue = int16_t(std::clamp(l.fatigue, 0, 1000));
        if (l.ammo >= 0) u.ammo = int16_t(std::min(l.ammo, 1000));
        if (l.fuel >= 0) u.fuel = int16_t(std::min(l.fuel, 1000));
        if (l.cell >= 0 && size_t(l.cell) < ground->size() && ground->land[size_t(l.cell)] && l.cell != u.cell && (friends(u.nation, owner[size_t(l.cell)]) || enemies(u.nation, owner[size_t(l.cell)])))
{
            bool foe = false;                                   // somebody else's fight: two enemies on one square could never attack each other
            for (int j : at(l.cell)) foe |= enemies(u.nation, units[size_t(j)].nation) && std::none_of(o.lines.begin(), o.lines.end(), [&](const Outcome::Line& q) { return q.unit == j && q.cell != l.cell; });
            if (!foe) put(l.unit, l.cell), u.path.clear();
        }
        if (!home_) {
            if (u.men * 100 < u.start * 15) leave(u, u.cut > 24 ? State::Captured : State::Destroyed, u.cut > 24 ? 85 : 50);      // what is left of it does not count as a division
            continue;
        }
        u.assault = -1;
        const bool raw = u.was == State::Mobilising && hour < u.ready && u.cohesion >= 400;        // it was fetched from its barracks, and goes back
        u.state = u.men <= 0 ? State::Destroyed : u.cohesion < 200 ? State::Routed : u.cohesion < 400 ? State::Withdrawing : raw ? State::Mobilising : State::Ready;
        if (u.gone_()) u.endCell = u.cell, u.endHour = hour, u.toll += u.lost;
    }
    for (auto& l : o.troops) {                                  // what corps and armies had lent them
        if (l.troop < 0 || size_t(l.troop) >= troops.size()) continue;
        Troop& t = troops[size_t(l.troop)];
        Nation& n = nations[t.nation];
        const int men = std::clamp(l.men, 0, t.men), lost = t.men - men, taken = std::clamp(l.prisoners, 0, lost), tanks = std::clamp<int>(l.tanks, 0, t.tanks);
        n.dead += lost - taken, n.prisoners += taken, n.tanksLost += t.tanks - tanks;
        t.men = men, t.tanks = int16_t(tanks), t.guns = int16_t(std::clamp<int>(l.guns, 0, t.guns));
    }
    rebuild();
    if (home_ && !companies) for (int i : back) if (Unit& u = units[size_t(i)]; u.inField() && enemies(u.nation, owner[size_t(u.cell)])) take(u.cell, u.nation);        // else hold() sees to it
}
}  // namespace campaign
