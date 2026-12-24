// Formations come and go: new divisions, those that become others, troops sent home or across the sea. data/oob gives the
// dates as history had them; here they happen when the war allows: a division in contact, on a train or in the player's
// hand changes later, one that was lost does not change at all, and what it was to become lacks its men.
#include "campaign.hpp"
#include <algorithm>
#include <sstream>

namespace campaign {

void Campaign::enlist(Unit u) {
    // One that the calendar or a call-up brings is manned and armed out of the same depots as all others. The garrison of a town is not: police, volunteers and whoever is there, as many as the table has for it
    // and not as many as a fortress regiment has.
    if (Country* k = books(u.nation); k && !k->raises && !u.id.starts_with("garrison:") && u.formation < 0 && !k->kinds[size_t(u.type)].empty()) {
        u.formation = int16_t(k->economy.enrol(k->kinds[size_t(u.type)][0]));
        if (!k->economy.peace()) { Unit had = u; equip(*k, u, k->economy.formations()[size_t(u.formation)]); u.type = had.type, u.men = std::min(had.men, u.men), u.tanks = std::min(had.tanks, u.tanks), u.guns = std::min(had.guns, u.guns); }
        k->countedGuns += u.guns;
    }
    units.push_back(std::move(u));
    for (auto& k : known) if (!k.empty()) k.resize(units.size());
    rebuild();
}

namespace {
// Its establishment, filled as far as it was.
void refit(Unit& u, const Type& t, int type, float full, float machines) {
    u.type = int16_t(type), u.start = t.men, u.men = int32_t(float(t.men) * full);
    u.tanks = int16_t(float(t.tanks) * machines), u.broken = 0, u.guns = int16_t(float(t.guns) * full);
    u.next = u.assault = -1, u.gone = 0, u.path.clear();
}
}  // namespace

// Some rows of the data are what a war did to an army and not what a staff decided. They wait for their cause.
bool Campaign::caused(const std::string& needs) const {
    std::istringstream in(needs);
    std::string what, who;
    in >> what, std::getline(in >> std::ws, who);
    uint8_t n = 0;
    for (size_t i = 1; i < nations.size(); ++i) if (!who.empty() && nations[i].name == who) n = uint8_t(i);
    if (what == "fallen") return n && nations[n].fallen;
    if (what == "peace") return n && !war(n);
    if (what == "invaded") {                                    // the enemy stands on its own land, and a tenth of its army is gone
        if (!n || !war(n) || int64_t(nations[n].dead + nations[n].prisoners) * 10 < nations[n].start) return false;
        for (int c : ground->landCells) if (law[size_t(c)] == n && enemies(n, owner[size_t(c)])) return true;
        return false;
    }
    if (what == "lost") {                                       // all of them destroyed, or under half their men
        std::istringstream ids(who);
        for (std::string id; ids >> id;) {                      // one that has not been raised yet, or that this war does not know, nobody has lost
            const auto u = std::find_if(units.begin(), units.end(), [&](const Unit& q) { return q.id == id; });
            if (u == units.end() || (!u->gone_() && u->men * 2 >= u->start)) return false;
        }
        return true;
    }
    return true;
}

void Campaign::arrivals() {
    if (hour % 24 != 6) return;
    joined.resize(later.size()), changed.resize(changes.size());
    auto find = [&](const std::string& id) { for (size_t i = 0; i < units.size(); ++i) if (units[i].id == id) return int(i); return -1; };
    auto staff = [&](const std::string& id) { for (size_t i = 0; i < hqs.size(); ++i) if (hqs[i].id == id) return int(i); return -1; };
    // A unit can be taken apart when nobody shoots at it.
    // Where the front has slept for two weeks it can be relieved too.
    auto calm = [&](const Unit& u, int late) { return u.inField() && u.state != State::Away && !u.held && u.train == Rail::None && u.assault < 0 && u.cut == 0 && (!war(u.nation) || !hostileNear(u.cell, u.nation) || (late > 14 * 24 && u.cohesion > 850)); };

    for (size_t i = 0; i < changes.size(); ++i) {
        const Change& c = changes[i];
        if (changed[i] || hour < c.hour || (!c.needs.empty() && !caused(c.needs))) continue;
        if (int h = staff(c.id); h >= 0) {
            Hq& q = hqs[size_t(h)];
            if (c.what == Change::Rename) say(Event::Note, q.nation, q.cell, 0, q.name + " is now " + c.name, true).hq = h, q.name = c.name;
            else if (c.what == Change::Into && !c.into.empty()) if (int n = staff(c.into[0]); n >= 0 && n != h) {
                // The new staff takes over the old one's troops, place and orders.
                Hq& to = hqs[size_t(n)];
                if (to.parent < 0 && q.parent != n) to.parent = q.parent;
                to.stance = q.stance, to.legs = q.legs, to.leg = q.leg, to.cell = q.cell, to.plan = q.plan, to.objective = q.objective;
                to.held = q.held, to.asks = q.asks, to.order = q.order, to.running = q.running, to.runs = q.runs, to.orderIn = q.orderIn, to.ownStance = q.ownStance, to.ownLegs = q.ownLegs;
                if (q.prepared) to.prepared = true, to.plan_ = q.plan_, q.prepared = false;
                to.leave = q.leave, to.wants = q.wants, to.asked = q.asked, to.since = q.since, to.due = q.due, to.cost = q.cost, to.near = q.near, to.nearAt = q.nearAt, to.said = q.said;
                quit(n), to.phase = q.phase, to.ended = q.ended, static_cast<Account&>(to) = q, q.phase = Hq::NoAttack, q.ended = Hq::Under;
                if (waits) to.chosen = q.chosen, to.chosenUntil = q.chosenUntil, q.wants = Hq::Nothing;
                for (Unit& u : units) if (u.hq == h) u.hq = int16_t(n);
                for (Unit& u : units) if (u.origin == h) u.origin = int16_t(u.hq == n ? -1 : n);          // groups.cpp
                for (Hq& o : hqs) if (o.was == h) o.was = int16_t(o.parent == n ? int(Hq::kNever) : n);
                to.own = q.own, to.settled = q.settled;
                if (q.was != Hq::kNever) to.was = q.was == to.parent || q.was == n ? Hq::kNever : q.was, q.parent = q.was == h ? int16_t(-1) : q.was, q.was = Hq::kNever;       // it goes home where the old one would have gone, and the empty staff is there already
                for (Hq& o : hqs) if (o.parent == h && &o != &to) o.parent = int16_t(n);
                q.held = q.runs = false;
            }
            changed[i] = 1;
            continue;
        }
        const int n = find(c.id);
        if (n < 0) {                                            // still to come itself, or never raised
            bool coming = false;
            for (size_t k = 0; k < later.size(); ++k) coming |= later[k].id == c.id && !joined[k];
            if (!coming || hour > c.hour + 24 * 200) changed[i] = 2;
            continue;
        }
        Unit& u = units[size_t(n)];
        if (u.gone_()) { changed[i] = 2; continue; }
        if (c.what == Change::Rename) { u.name = c.name, changed[i] = 1; continue; }
        if (!calm(u, hour - c.hour) && u.state != State::Mobilising) continue;                          // tomorrow, then
        if (c.what >= Change::Into && c.what != Change::Furlough && books(u.nation) && !ends(u, c)) continue;
        const int guns = u.guns;
        if (c.what == Change::Convert) {
            const float full = float(u.men) / float(std::max(1, u.start)), machines = types[size_t(u.type)].tanks ? std::min(1.0f, float(u.tanks + u.broken) / float(types[size_t(u.type)].tanks)) : full;
            const int men = u.men, start = u.start;
            if (c.type >= 0) refit(u, types[size_t(c.type)], c.type, full, machines);
            nations[u.nation].start += u.start - start;
            (void)men;
            if (!c.name.empty()) u.name = c.name;
            if (c.ready > hour) u.state = State::Mobilising, u.ready = c.ready;
        } else if (c.what == Change::Furlough) {
            u.men = u.start / 10, u.state = State::Mobilising, u.ready = c.ready > hour ? c.ready : hour + 24 * 365, u.home = true;       // a cadre stays with the weapons
            u.next = u.assault = -1, u.path.clear(), u.nextTarget = -1;
        } else {                                                // Into, Disband: it ends. What it becomes comes below
            left[u.id] = u.men * 1000 / std::max(1, u.start);
            nations[u.nation].start -= u.start;
            u.endCell = u.cell, u.endHour = hour, put(n, -1), u.state = State::Disbanded, u.men = 0, u.tanks = u.broken = u.guns = 0, u.next = u.assault = -1, u.path.clear(), u.nextTarget = -1;
        }
        if (Country* k = books(u.nation); k && !u.gone_()) k->countedGuns += u.guns - guns;          // another establishment is no loss
        changed[i] = 1;
    }
    inherit();
    rebuild();

    for (size_t k = 0; k < later.size(); ++k) {
        if (joined[k] || raised(later[k])) continue;            // its country's economy forms it, when it can
        if (const uint8_t w = raisedBy(later[k]); w && !(nations[w].foes & nations[later[k].nation].foes)) continue;          // a dominion sends nobody to a war it is not in
        Unit u = later[k];
        if (auto q = std::find_if(rebuilt.begin(), rebuilt.end(), [&](const Rebuilt& r) { return r.id == u.id; }); q != rebuilt.end()) {
            // Put together from what is left of others: two weeks after they were lost [ours], whatever the day. No loss, no such division.
            std::string need = q->invaded ? "invaded " + nations[u.nation].name : "lost";
            if (!q->invaded) for (auto& f : q->from) need += " " + f;
            const std::string key = "forming " + u.id;
            const auto began = left.find(key);
            if (began == left.end()) { if (war(u.nation) && caused(need)) left[key] = hour; continue; }
            if (hour < began->second + 14 * 24) continue;
            u.ready = hour;
        }
        // Raised from others: when the last of them has ended, though it may still be training. Otherwise on its day.
        int from = 0, open = 0, have = 0;
        for (size_t i = 0; i < changes.size(); ++i) if (changes[i].what == Change::Into && std::find(changes[i].into.begin(), changes[i].into.end(), u.id) != changes[i].into.end() && staff(changes[i].id) < 0) {
            ++from, open += changed[i] == 0;
            if (auto it = left.find(changes[i].id); it != left.end()) have += it->second;
        }
        if (from ? open > 0 || (hour < u.ready && have == 0) : hour < u.ready) continue;                 // with nothing left of them, on its day and at half strength
        // An army in exile is raised on a friend's land, never at home.
        if (nations[u.nation].fallen && (!owner[size_t(u.cell)] || owner[size_t(u.cell)] == u.nation || !friends(u.nation, owner[size_t(u.cell)]))) { joined[k] = 2; continue; }
        // Nobody is raised in an ally's land over the sea: he is formed at home, and goes there if his government sends him.
        if (const int at_home = seat(u.nation); at_home >= 0 && !nations[u.nation].fallen && owner[size_t(u.cell)] != u.nation && !ground->byLand(u.cell, at_home) && friends(u.nation, owner[size_t(at_home)])) u.cell = at_home;
        // On land its side holds on that day. An occupied depot moves: to the nearest place with room, or to the capital.
        int cell = room(u.cell, u.nation);
        if (cell < 0 || !friends(u.nation, owner[size_t(cell)])) {
            cell = -1;
            for (auto& q : ground->cities) if (q.capital && country(q) == u.nation && friends(u.nation, owner[size_t(q.cell)])) cell = room(q.cell, u.nation);
        }
        if (cell < 0 || !friends(u.nation, owner[size_t(cell)])) continue;
        u.cell = u.target = cell;
        if (from) { float f = 0.5f + 0.5f * float(have) / float(from) / 1000; u.men = int32_t(float(u.men) * f), u.tanks = int16_t(float(u.tanks) * f); }
        u.state = hour < u.ready ? State::Mobilising : State::Ready;
        joined[k] = 1, nations[u.nation].start += u.start;
        const bool now = u.state == State::Ready;
        enlist(u);
        if (waits && now && !from) newly(units.back());
        if (war(u.nation) && now) say(Event::Arrives, u.nation, u.cell, 1, u.name + " is ready for the field", true).unit = int(units.size()) - 1;
    }

    // Where its divisions went by rail when the war began, two days ahead. What went over the sea is no row of a table: allies.cpp decides that.
    for (auto& p : passages) {
        Unit& u = units[size_t(p.unit)];
        const uint8_t there = owner[size_t(p.cell)];
        if (!passes(u.nation, there) || !ground->byLand(u.cell, p.cell) || hour / 24 != p.hour / 24 - 2) continue;
        if ((this->sea && this->sea.voyage(p.unit)) || waitsFor(p.unit) >= 0 || std::find(crossed_.begin(), crossed_.end(), p.unit) != crossed_.end()) continue;       // somebody sends it, or has sent it, by ship
        if (!u.inField() || u.state == State::Away || u.held || !war(u.nation) || nations[there].fallen || hostileNear(u.cell, u.nation)) continue;
        if (u.state == State::Mobilising) { if (int c = room(p.cell, u.nation); c >= 0) put(p.unit, c), u.target = c; }         // it forms up where it is needed
        else if (ground->apart(u.cell, p.cell) > 3 && !entrain(p.unit, p.cell)) send(u, Mission::Withdraw, p.cell, 0);
    }
}
}  // namespace campaign
