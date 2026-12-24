// What governments agree on, carried out: land that changes its owner by treaty, armies that go home, are disbanded or join
// another's, peace between two countries, and troops that may cross a country which does not resist. Who agrees to what, and why,
// is decided elsewhere (src/states); nothing here happens by itself. And the call-up: men come so many days after the order.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {

// Whose the land is by right, square by square: as the war began, but for the areas that have changed hands since.
void Campaign::rights() {
    const Ground& g = *ground;
    law = g.home;
    edge_.clear();                                              // borders may be somewhere else now
    if (!holders.empty() && g.area.size() == g.size()) for (int c : g.landCells) if (const uint8_t a = g.area[size_t(c)]; a < holders.size() && holders[a] != kAsBegun) law[size_t(c)] = holders[a];
    if (parted.size() == g.size()) for (int c : g.landCells) if (parted[size_t(c)]) law[size_t(c)] = parted[size_t(c)];       // a state in two halves: split.cpp
}

// Works grow from their first day to their last, as the map shows them (World::setDay). Nothing of it is saved: it follows from the date.
void Campaign::raiseWorks() {
    const int day = hour / 24;
    if (ground->works.empty() || (!forts_.empty() && std::all_of(ground->works.begin(), ground->works.end(), [&](auto& w) { return calendar::share(day - 1, w.from, w.to) == calendar::share(day, w.from, w.to); }))) return;
    forts_.assign(ground->size(), 0);
    for (auto& w : ground->works) for (int c : w.cells) forts_[size_t(c)] = std::max(forts_[size_t(c)], uint8_t(float(w.strength) * calendar::share(day, w.from, w.to) + 0.5f));
}

void Campaign::allow(uint8_t land, uint8_t guest, bool yes) {
    if (land == guest) return;
    if (yes) nations[land].opens.add(guest); else nations[land].opens.drop(guest);
}

// The two fight no more. What each still holds of the other's goes back, unless it is handed over: say so with settle().
void Campaign::peace(uint8_t a, uint8_t b) {
    if (!enemies(a, b)) return;
    nations[a].foes.drop(b), nations[b].foes.drop(a);
    for (uint8_t n : {a, b}) if (!nations[n].foes) nations[n].warSince = -1;
    for (int c : ground->landCells) {
        uint8_t& o = owner[size_t(c)];
        if ((o == a && law[size_t(c)] == b) || (o == b && law[size_t(c)] == a)) o = law[size_t(c)], ++version;
    }
    allow(a, b, true), allow(b, a, true);                       // until everybody has marched home
    guests.push_back({hour + 24 * 30, a, b});
    // Whoever stands on the other's land goes home, whatever other wars his country has: an enemy beaten long ago stays one on paper.
    for (Unit& u : units) if ((u.nation == a || u.nation == b) && !u.gone_()) {
        const bool his = u.inField() && law[size_t(u.cell)] == (u.nation == a ? b : a);
        if (!war(u.nation) || his) u.assault = -1, u.path.clear(), u.nextTarget = -1, u.mission = Mission::Hold, u.target = u.cell;
        if (his || (u.inField() && !war(u.nation) && law[size_t(u.cell)] != u.nation)) goHome(u);
    }
    bind();                                                     // and the lands that went with either of them
    rebuild();
    // A dominion that went to war for the Crown's sake has peace when the Crown has.
    if (afar) for (auto [me, him] : {std::pair{a, b}, {b, a}}) for (auto& w : *afar) if (w.nation && enemies(w.nation, him) && leader(w.nation) == me) peace(w.nation, him);
}

// Troops of the one on the land of the other go home, and may cross it for a month to get there.
void Campaign::shut(uint8_t a, uint8_t b) {
    allow(a, b, true), allow(b, a, true), guests.push_back({hour + 24 * 30, a, b});
    for (Unit& u : units) if ((u.nation == a || u.nation == b) && !u.gone_() && u.inField() && law[size_t(u.cell)] == (u.nation == a ? b : a)) u.assault = -1, u.path.clear(), u.nextTarget = -1, goHome(u);
    rebuild();
}
// Whoever still stands in a country that lets him through no longer and is not his enemy, a month after it said so or because a ship landed him too late, has come home somehow.
void Campaign::strays() {
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (u.gone_() || !u.inField() || u.state == State::Away || u.train != Rail::None) continue;
        const uint8_t land = law[size_t(u.cell)];
        if (land == u.nation || !land || owner[size_t(u.cell)] != land || passes(u.nation, land) || enemies(u.nation, land) || cabinets.power[land] < 0) continue;
        int home_ = u.camp >= 0 && owner[size_t(u.camp)] == u.nation ? room(u.camp, u.nation) : -1;
        for (auto& q : ground->cities) if (home_ < 0 && q.capital && country(q) == u.nation && friends(u.nation, owner[size_t(q.cell)])) home_ = room(q.cell, u.nation);
        if (home_ < 0) continue;
        put(int(i), home_);
        Unit& w = units[i];
        w.target = home_, w.next = -1, w.path.clear(), w.assault = w.nextTarget = -1, w.mission = Mission::Hold;
    }
}
void Campaign::peaceAlone(uint8_t a, uint8_t b) {
    peace(a, b);
    for (auto [me, him] : {std::pair{a, b}, {b, a}}) for (size_t o = 1; o < nations.size(); ++o) if (o != me && o != him && friends(me, uint8_t(o)) && enemies(him, uint8_t(o)) && !enemies(me, uint8_t(o)) && cabinets.power[o] >= 0 && !nations[o].fallen) {
        nations[me].friends.drop(o), nations[o].friends.drop(me);
        shut(me, uint8_t(o));
    }
}

// Sent home: neither killed nor taken.
void Campaign::disband(Unit& u) {
    u.men = 0, u.tanks = u.broken = u.guns = 0, u.lost = 0, u.assault = u.next = -1, u.path.clear(), u.endCell = u.cell, u.endHour = hour;
    u.train = Rail::None, u.state = State::Disbanded;
}

void Campaign::stops(uint8_t nation, bool home, bool truce, const std::string& text) {
    Nation& a = nations[nation];
    if (a.fallen) return;
    if (home) for (Unit& u : units) if (u.nation == nation && !u.gone_() && u.state != State::Away) disband(u);     // who is in a battle, when he comes out of it: rest()
    if (home) for (Wing& w : wings) if (w.nation == nation) w.planes = w.ready = 0;
    a.fallen = true;                                            // whoever has not gone home is taken prisoner within the hour
    if (home) a.rearLeft = 0; else rearGoes(nation, a.rearLeft, false);
    if (truce) {
        for (Nation& o : nations) if (o.foes.has(nation)) o.foes.drop(nation);
        a.foes = {}, a.warSince = -1;
    }
    bind();
    say(Event::Fallen, nation, -1, 3, text);
    rebuild();
}

// To the nearest square of its own country with room for it.
void Campaign::goHome(Unit& u) {
    const Ground& g = *ground;
    int best = -1;
    double far = 1e18;
    for (int c : g.landCells) if (law[size_t(c)] == u.nation && friends(u.nation, owner[size_t(c)]) && !crowded(c, u)) if (const double m = g.metres(c, u.cell) + (g.byLand(c, u.cell) ? 0 : 300e3); m < far) far = m, best = c;          // nobody goes on board to stand on a spit of land across the lagoon
    if (best < 0) return;
    if (const int i = int(&u - units.data()); sea && !g.byLand(u.cell, best) && u.state != State::OnShip) {        // over the water by ship; if there is none today it asks again: shipping()
        const Type& t = types[size_t(u.type)];
        if (t.kind == Type::Fortress || t.local || (u.camp >= 0 && g.apart(u.cell, u.camp) <= 5)) return;       // the garrison of Malta is at home there
        u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(), u.nextTarget = -1;
        orderVoyages({i}, best);
        return;
    }
    u.mission = Mission::Withdraw, u.target = best, u.assault = -1, u.path.clear(), u.nextTarget = -1, u.detached = std::max(u.detached, hour + 24 * 20);
}

void Campaign::settle(const Terms& t) {
    peace(t.from, t.to);
    if (holders.empty()) holders.assign(256, kAsBegun);
    allow(t.from, t.to, true), allow(t.to, t.from, true);
    // Zone by zone in the order given, the last at the end of the time; at once when there is none.
    const int n = int(t.areas.size()), last = hour + t.days * 24;
    for (int k = 0; k < n; ++k) handovers.push_back({hour + t.days * 24 * (k + 1) / n, t.areas[size_t(k)], t.from, t.to, t.army});
    guests.push_back({last + 24 * 30, t.from, t.to});
    handOver();
}

void Campaign::handOver() {
    bool moved = false;
    std::vector<Handover> later;
    for (const Handover& h : handovers) {
        if (hour < h.hour) { later.push_back(h); continue; }
        moved = true, holders[h.area] = h.to;
        std::vector<uint8_t> in(ground->size());
        for (int c : ground->landCells) if (ground->area[size_t(c)] == h.area && law[size_t(c)] == h.from) {
            in[size_t(c)] = 1, law[size_t(c)] = h.to;
            if (owner[size_t(c)] == h.from) owner[size_t(c)] = h.to, ++version;        // a third country that holds it by arms goes on holding it
        }
        bool left = false;                                      // has the country any land after this?
        for (int c : ground->landCells) left |= law[size_t(c)] == h.from;
        for (const Handover& o : handovers) if (&o != &h && o.from == h.from && hour < o.hour) left = true;
        Nation &a = nations[h.from], &b = nations[h.to];
        for (Unit& u : units) if (u.nation == h.from && !u.gone_() && u.state != State::Away && (!left || (u.cell >= 0 && in[size_t(u.cell)]))) {
            if (h.army == Terms::Joins) {
                a.start -= u.start, b.start += u.start;
                int hq = -1;                                    // the nearest staff of its new army
                for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].nation == h.to && hqs[k].level <= 2 && hqs[k].cell >= 0 && (hq < 0 || ground->metres(hqs[k].cell, u.cell) < ground->metres(hqs[size_t(hq)].cell, u.cell))) hq = int(k);
                u.nation = h.to, u.hq = int16_t(hq), u.origin = -1, u.mission = Mission::Hold, u.target = u.cell, u.assault = -1, u.path.clear(), u.nextTarget = -1, u.held = false;
            } else if (h.army == Terms::Keeps && left) goHome(u);
            else {                                              // sent home: neither killed nor taken, and the weapons stay where the land is
                a.start -= u.start, disband(u);
            }
        }
        if (!left) {
            for (Wing& w : wings) if (w.nation == h.from) { if (h.army == Terms::Joins) w.nation = h.to; else w.planes = w.ready = 0; }
            a.foes = {}, a.friends = {}, a.warSince = -1, a.fallen = true;               // there is no such country any more
            for (Nation& o : nations) o.foes.drop(h.from), o.friends.drop(h.from);
        }
    }
    handovers = std::move(later);
    std::erase_if(guests, [&](const Guest& q) { if (hour < q.until) return false; allow(q.a, q.b, false), allow(q.b, q.a, false); return true; });
    if (moved) edge_.clear(), rebuild();
}

// ---- Mobilisation ----------------------------------------------------------------------------------------------
void Campaign::assignWaves(uint8_t nation, bool mobilised) {
    std::vector<const Wave*> mine;
    for (auto& w : waves) if (w.nation == nation) mine.push_back(&w);
    if (mine.empty()) return;
    std::vector<int> order;
    for (size_t i = 0; i < units.size(); ++i) if (units[i].nation == nation && !units[i].gone_()) order.push_back(int(i));
    std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return units[size_t(a)].experience > units[size_t(b)].experience; });
    size_t wave = 0;
    int in = 0;                                                 // half divisions
    for (int i : order) {
        Unit& u = units[size_t(i)];
        while (wave + 1 < mine.size() && in >= 2 * mine[wave]->divisions) ++wave, in = 0;
        u.wave = int8_t(wave), u.camp = u.cell, in += u.start >= 9000 ? 2 : 1;
        if (!u.peace) u.peace = u.men;
        if (!mobilised) u.ready = kNever, u.state = State::Mobilising, u.home = true;
    }
}

int Campaign::called(uint8_t nation) const {
    int most = -1;
    for (auto& u : units) if (u.nation == nation && !u.gone_() && u.ready < kNever && !u.dismissed) most = std::max<int>(most, u.wave);
    return most;
}

void Campaign::callUp(uint8_t nation, int upTo) {
    std::vector<const Wave*> mine;
    for (auto& w : waves) if (w.nation == nation) mine.push_back(&w);
    for (int k = 0; k <= upTo && k < int(mine.size()); ++k) {
        std::vector<int> who;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == nation && !u.gone_() && u.wave == k && u.ready >= kNever) who.push_back(int(i));
        for (Unit& u : units) if (u.nation == nation && u.wave == k) u.dismissed = 0;     // called back on the way home
        // One after another between the first day and the last: trains and weapons do not reach all of them at once.
        for (size_t j = 0; j < who.size(); ++j) units[size_t(who[j])].ready = hour + 12 * (mine[size_t(k)]->first + (mine[size_t(k)]->last - mine[size_t(k)]->first) * int(j) / std::max(1, int(who.size()) - 1));
        // Whoever lies far from his district waits for them longer: station.cpp.
        for (int i : who) if (Unit& u = units[size_t(i)]; u.district >= 0 || u.afoot || u.bound >= 0) u.ready += behind(u, u.post >= 0 ? u.post : u.bound >= 0 ? u.bound : u.cell);
    }
    muster(nation, std::min(upTo, int(mine.size()) - 1));
}

void Campaign::standDown(uint8_t nation) {
    for (Unit& u : units) if (u.nation == nation && !u.gone_() && u.wave >= 0 && u.state != State::Away) {
        if (u.afoot) { u.ready = kNever; continue; }            // covering troops of his, who stay
        if (u.peace > 0 && u.state != State::Mobilising && (u.post >= 0 || u.spare)) { live(int(&u - units.data()), Life::StoodDown, -1, hour + 24 * 14); continue; }        // on a front of his: the reservists go home, the others stay. station.cpp
        if (u.state == State::Mobilising) { if (!u.peace) disperse(u); else u.ready = kNever, u.home = true, u.men = std::min(u.men, u.peace); continue; }
        // It marches back to its garrison town; on the way its reservists go home.
        u.dismissed = hour + 24 * 14;
        if (u.inField() && u.camp >= 0 && u.cell != u.camp && !entrain(int(&u - units.data()), u.camp)) u.mission = Mission::Withdraw, u.target = u.camp, u.assault = -1, u.path.clear(), u.nextTarget = -1;
    }
}

void Campaign::barracks() {
    for (Unit& u : units) if (u.dismissed && !u.gone_() && u.state != State::Away && hour >= u.dismissed) {
        if (war(u.nation)) { u.dismissed = 0; continue; }           // no peace after all
        if (u.train != Rail::None) continue;
        if (u.camp >= 0 && u.cell != u.camp && u.inField() && hour < u.dismissed + 24 * 30) {        // from the station, or if there was no train, on foot
            if (u.target != u.camp) u.mission = Mission::Withdraw, u.target = u.camp, u.path.clear();
            continue;
        }
        if (!u.peace) { disperse(u); continue; }
        if (u.nation == player && u.camp >= 0 && u.cell != u.camp && u.inField() && passes(u.nation, owner[size_t(u.camp)])) put(int(&u - units.data()), u.camp), u.target = u.camp;        // after six weeks everybody has come home somehow
        u.dismissed = 0, u.ready = kNever, u.state = State::Mobilising, u.home = true, u.men = std::min(u.men, u.peace), u.dug = 0, u.mission = Mission::Stand, u.path.clear();
    }
}
}  // namespace campaign
