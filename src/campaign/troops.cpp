// Troops that belong to no division: the heavy artillery, tank and engineer battalions and armoured trains of corps and
// armies. A staff lends each to one of its divisions; it marches there, adds its weight, and shares what happens to it.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

// What the troops with a division add to it. Those still on their way add nothing.
void Campaign::lend() {
    aid_.assign(units.size(), {});
    for (const Troop& t : troops) {
        if (t.with < 0 || t.men <= 0 || hour < t.there) continue;
        const TroopType& y = troopTypes[size_t(t.type)];
        Aid& a = aid_[size_t(t.with)];
        const float full = float(t.men) / float(std::max(1, y.men));
        // A 15 cm gun does the work of two light ones, a siege gun that of three, and only heavy shells open works.
        a.guns += float(t.guns) * (y.calibre >= 200 ? 3.0f : y.calibre >= 140 ? 2.0f : y.calibre >= 100 ? 1.4f : 1.0f), a.heavy += y.calibre >= 140 ? float(t.guns) : 0.0f;
        a.tanks += float(t.tanks), a.antiTank += y.arm == TroopType::AntiTank ? float(t.guns) : 0.0f;
        if (y.arm == TroopType::AntiTank) a.guns -= float(t.guns);
        if (y.arm == TroopType::Engineer) a.engineers += full;
        if (y.arm == TroopType::Infantry || y.arm == TroopType::Scouts) a.men += float(t.men);
        ++a.count;
    }
}

void Campaign::support(int troop, int unit) {
    Troop& t = troops[size_t(troop)];
    if (t.with == unit) return;
    const TroopType& y = troopTypes[size_t(t.type)];
    const int from = t.with >= 0 ? units[size_t(t.with)].cell : t.cell;
    t.with = unit;
    if (unit < 0) { t.cell = from; return; }
    // By lorry some 80 km a day with everything, by horse 25; trains and railway guns as the line allows; then half a day to go into position.
    const float km = float(ground->metres(from, units[size_t(unit)].cell)) / 1000, speed = y.moves == TroopType::Horse ? 25.0f : y.moves == TroopType::Rail ? 200.0f : 80.0f;
    t.there = hour + (hour < nations[t.nation].warSince + 8 ? 0 : 12 + int(km * 24 / speed)), t.cell = units[size_t(unit)].cell;
}

bool Campaign::lendTo(int troop, int unit) {
    if (troop < 0 || size_t(troop) >= troops.size() || unit >= int(units.size())) return false;
    Troop& t = troops[size_t(troop)];
    if (t.men <= 0 || (player && !friends(player, t.nation))) return false;
    if (unit < 0) { t.held = false; return true; }                                      // back to its staff
    const Unit& u = units[size_t(unit)];
    if (u.gone_() || !friends(t.nation, u.nation)) return false;
    if (troopTypes[size_t(t.type)].moves == TroopType::Fixed && ground->apart(t.cell, u.cell) > 2) return false;
    support(troop, unit), t.held = true;
    lend();
    return true;
}

// The heavy artillery of the quiet fronts, for the place he attacks: heavy battalions and regiments, from 10 cm on, that belong to an army which neither attacks nor is attacked, or to nobody below the high
// command, as near as a staff sends for it (110 km by horse, 230 by lorry); the nearest first, and never more than two thirds of what an army has. Whoever comes belongs to the staff of the attack from then on, which lends them on every morning (allot).
Heavies Campaign::heavies(int hq) const {
    Heavies r;
    if (hq < 0 || size_t(hq) >= hqs.size() || under_[size_t(hq)].empty()) return r;
    const uint8_t n = hqs[size_t(hq)].nation;
    auto army = [&](int h) { while (h >= 0 && hqs[size_t(h)].level < 2) h = hqs[size_t(h)].parent; return h; };
    const int mine = army(hq);
    double x = 0, y = 0;
    for (int i : under_[size_t(hq)]) x += ground->mapX(units[size_t(i)].cell), y += ground->mapY(units[size_t(i)].cell);
    x /= double(under_[size_t(hq)].size()), y /= double(under_[size_t(hq)].size());
    std::map<int, int> has, taken;                              // [army]: heavy batteries
    std::vector<std::pair<double, int>> near;
    for (size_t k = 0; k < troops.size(); ++k) {
        const Troop& t = troops[k];
        const TroopType& w = troopTypes[size_t(t.type)];
        if (t.nation != n || t.men <= 0 || t.held || hour < t.ready || w.arm != TroopType::Artillery || w.calibre < 100 || w.moves == TroopType::Fixed) continue;
        const int a = army(t.hq);
        if (a == mine) continue;
        ++has[a];
        if (a >= 0) if (const Hq& q = hqs[size_t(a)]; q.level == 2 && (q.stance == Stance::Attack || (q.runs && q.running.stance == Stance::Attack) || q.wants == Hq::Pressed)) continue;
        const int at = t.with >= 0 ? units[size_t(t.with)].cell : t.cell;
        if (t.with >= 0 && units[size_t(t.with)].state == State::Away) continue;
        if (at >= 0) if (const double m = std::hypot(ground->mapX(at) - x, ground->mapY(at) - y); m < (w.moves == TroopType::Horse ? 110e3 : w.moves == TroopType::Rail ? 200e3 : 230e3)) near.push_back({m, int(k)});
    }
    std::sort(near.begin(), near.end());
    for (auto& [m, k] : near) {
        const int a = army(troops[size_t(k)].hq);
        if (a >= 0 && hqs[size_t(a)].level == 2 && (taken[a] + 1) * 3 > has[a] * 2) continue;
        if (r.troops.size() >= under_[size_t(hq)].size()) break;       // one for each of its divisions: more would only stand behind one another
        ++taken[a], r.troops.push_back(k), r.guns += troops[size_t(k)].guns;
        const auto moves = troopTypes[size_t(troops[size_t(k)].type)].moves;
        r.days = std::max(r.days, 1 + int(m / 1000 / (moves == TroopType::Horse ? 25 : moves == TroopType::Rail ? 200 : 80)));
    }
    return r;
}
void Campaign::bring(int hq, const Heavies& h) {
    for (int k : h.troops) if (k >= 0 && size_t(k) < troops.size() && troops[size_t(k)].nation == hqs[size_t(hq)].nation) {
        Troop& t = troops[size_t(k)];
        if (t.with >= 0) t.cell = units[size_t(t.with)].cell, t.with = -1;             // it leaves the division it stood with, and the new staff lends it on in the morning
        t.hq = int16_t(hq);
    }
}

// Every morning a staff looks where its troops are needed: with the division that attacks what it cannot beat alone, else where the enemy presses.
void Campaign::allot() {
    std::vector<float> need(units.size());
    std::vector<float> sent(units.size());                      // battalions it has already, weighed by what a unit of its size can use
    auto share = [&](int i) { return 9000.0f / float(std::max(2500, units[size_t(i)].men)); };
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (!u.inField() || u.state == State::Mobilising || u.state == State::Away || !war(u.nation) || types[size_t(u.type)].kind == Type::Fortress) continue;
        float n = u.mission == Mission::Attack ? 8.0f : 3.0f;
        float foe = 0;
        for (int d = 0; d < 8; ++d) if (int c = ground->step(u.cell, d); c >= 0) foe = std::max(foe, worth(u.nation, c) + (fort(c) > 20 && enemies(u.nation, owner[size_t(c)]) ? 10.0f : 0.0f));
        n += std::min(40.0f, foe) + (u.assault >= 0 ? 15.0f : 0.0f) - (u.cut > 0 ? 30.0f : 0.0f);
        need[i] = n;
    }
    for (const Troop& t : troops) if (t.with >= 0 && t.held) sent[size_t(t.with)] += share(t.with);
    for (size_t k = 0; k < troops.size(); ++k) {
        Troop& t = troops[k];
        if (t.men <= 0 || !war(t.nation) || hour < t.ready || t.held || nations[t.nation].fallen) continue;
        const TroopType& y = troopTypes[size_t(t.type)];
        if (t.with >= 0 && units[size_t(t.with)].state == State::Away) continue;         // fighting in a sector
        if (y.moves == TroopType::Fixed) { t.with = -1; continue; }                      // guns in concrete: see worth() of the works themselves
        const int here = t.with >= 0 ? units[size_t(t.with)].cell : t.cell;
        const float reach = y.moves == TroopType::Horse ? 8 : y.moves == TroopType::Rail ? 14 : 16;
        int best = -1;
        float most = t.with >= 0 && !units[size_t(t.with)].gone_() && need[size_t(t.with)] > 0 ? need[size_t(t.with)] / (1 + sent[size_t(t.with)]) * 1.25f + 3 : 1.0f;      // moving about costs days
        int staff = t.hq;                                       // where he has taken the last division from a staff, the one above it has its guns
        if (regrouped_ && t.nation == player) while (staff >= 0 && empty(staff)) staff = hqs[size_t(staff)].parent;
        const std::vector<int>* below = staff >= 0 && size_t(staff) < under_.size() ? &under_[size_t(staff)] : nullptr;
        if (below) for (int i : *below) {
            const Unit& u = units[size_t(i)];
            if (need[size_t(i)] <= 0 || i == t.with) continue;
            const float far = float(ground->apart(here, u.cell));
            if (hour > nations[t.nation].warSince + 8 && far > reach * 2) continue;
            if (y.moves == TroopType::Rail && (!ground->rail[size_t(u.cell)] || track[size_t(u.cell)] < 100)) continue;        // it cannot leave the line
            float v = need[size_t(i)] / (1 + sent[size_t(i)]) * (y.arm == TroopType::Tank && ground->land[size_t(u.cell)] == uint8_t(Land::Mountain) ? 0.3f : 1.0f) - far / reach * 4;
            if (v > most) most = v, best = i;
        }
        if (best >= 0) support(int(k), best);
        if (t.with >= 0) sent[size_t(t.with)] += share(t.with);
    }
    lend();
}

// The division it is with has lost men, or is lost: so have they, in their measure, though they stand further back.
void Campaign::shareLoss(int unit, float part, bool captured) {
    if (unit < 0 || size_t(unit) >= aid_.size() || !aid_[size_t(unit)].count || part <= 0) return;
    for (size_t k = 0; k < troops.size(); ++k) {
        Troop& t = troops[k];
        if (t.with != unit || t.men <= 0 || hour < t.there) continue;
        Nation& n = nations[t.nation];
        const float p = std::min(1.0f, part * (captured ? 1.0f : troopTypes[size_t(t.type)].arm == TroopType::Artillery ? 0.4f : 0.9f));
        const int men = std::min<int>(t.men, draw(float(t.men) * p, int(k), 70)), guns = std::min<int>(t.guns, draw(float(t.guns) * p, int(k), 71)), tanks = std::min<int>(t.tanks, draw(float(t.tanks) * p, int(k), 72));
        t.men -= men, t.guns = int16_t(t.guns - guns), t.tanks = int16_t(t.tanks - tanks), n.tanksLost += tanks;
        (captured ? n.prisoners : n.dead) += men;
        if (captured && p > 0.9f) t.men = t.guns = t.tanks = 0, t.with = -1;
        else if (captured) t.with = -1, t.cell = units[size_t(unit)].cell;
    }
}
}  // namespace campaign
