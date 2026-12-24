// What a player can ask and order. Asking changes nothing; an order starts nothing before it has reached the troops.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {

const char* words(Answer a) {
    static const char* w[] = {"yes", "it no longer exists", "it is in the middle of a battle", "it is on a train", "it is still mobilising", "fortress troops cannot move", "there is no land there",
        "that is neutral territory", "it cannot get there", "no railway connects the two places", "that army is not under your command", "it has no troops", "that is not possible now", "the enemy is too close", "we have no railway here", "it is at sea; Hold calls it back", "it is broken and must rest before it attacks", "it lacks the supplies to attack", "frontier troops stay in their district", "a treaty forbids troops there", "choose a place", "that is our own land"};
    static_assert(sizeof w / sizeof *w == size_t(Answer::kAnswers));
    return w[size_t(a)];
}
const char* words(Reason r) {
    static const char* w[] = {"", "exhausted", "tired from marching", "out of supply", "the enemy ahead is too strong", "there is no way through", "waiting for its neighbours", "surrounded", "overrun"};
    return w[size_t(r)];
}
const char* words(Progress::Doing d) {
    static const char* w[] = {"waiting", "marching", "fighting", "resting", "held up", "there", "by rail", "in battle", "gone"};
    return w[size_t(d)];
}

// Names that the English of 1939 left alone (Kraków, Łódź, Lwów, Danzig) stay as the map has them.
const std::string& english(const std::string& town) {
    static const std::map<std::string, std::string> names = {{"Warszawa", "Warsaw"}, {"København", "Copenhagen"}, {"Roma", "Rome"}, {"Lisboa", "Lisbon"}, {"Praha", "Prague"}, {"Wien", "Vienna"}, {"Beograd", "Belgrade"}, {"București", "Bucharest"}, {"İstanbul", "Istanbul"},
        {"Bruxelles", "Brussels"}, {"Brussel", "Brussels"}, {"Den Haag", "The Hague"}, {"Moskva", "Moscow"}, {"Kyiv", "Kiev"}, {"München", "Munich"}, {"Köln", "Cologne"}, {"Nürnberg", "Nuremberg"}, {"Hannover", "Hanover"}, {"Torino", "Turin"}, {"Milano", "Milan"},
        {"Napoli", "Naples"}, {"Genova", "Genoa"}, {"Venezia", "Venice"}, {"Firenze", "Florence"}, {"Padova", "Padua"}, {"Mantova", "Mantua"}, {"Siracusa", "Syracuse"}, {"Göteborg", "Gothenburg"}, {"Antwerpen", "Antwerp"}, {"Gent", "Ghent"}, {"Brugge", "Bruges"},
        {"Dunkerque", "Dunkirk"}, {"Genève", "Geneva"}, {"Luzern", "Lucerne"}, {"Sevilla", "Seville"}, {"La Coruña", "Corunna"}, {"Alger", "Algiers"}, {"Tanger", "Tangier"}, {"Tiranë", "Tirana"}, {"Athína", "Athens"}, {"Thessaloniki", "Salonika"},
        {"Klagenfurt am Wörthersee", "Klagenfurt"}, {"Universitäts- und Hansestadt Greifswald", "Greifswald"}};       // and names that a town took long after the war
    const auto k = names.find(town);
    return k == names.end() ? town : k->second;
}
const City* Campaign::landmark(int cell, uint8_t land) const {
    const City* best = nullptr;
    double v = 1e18;
    if (cell >= 0) for (auto& t : ground->cities) if (t.people >= 40 && !t.suburb && (!land || country(t) == land)) if (const double m = ground->metres(t.cell, cell) - 10e3 * std::log2(double(t.people) / 40); m < v) v = m, best = &t;
    return best;
}
std::string Campaign::place(int cell) const {
    if (cell < 0) return "";
    int best = -1;
    float far = 1e9f;
    for (size_t k = 0; k < ground->cities.size(); ++k) {
        const City& c = ground->cities[k];
        if (c.suburb) continue;
        float d = float(ground->metres(c.cell, cell)) / 1000 - std::min(14.0f, float(c.people) / 25);         // the better known place, if it is about as near
        if (d < far) far = d, best = int(k);
    }
    static const char* side[] = {"east of ", "north-east of ", "north of ", "north-west of ", "west of ", "south-west of ", "south of ", "south-east of "};
    if (ground->south() && ground->desert[size_t(cell)]) {      // in the desert a well with a name is a place
        const std::pair<int32_t, std::string>* near = nullptr;
        for (auto& s : ground->spots) if (const float d = float(ground->metres(s.first, cell)) / 1000; d < far) far = d, near = &s;
        if (near) return ground->apart(near->first, cell) <= 1 ? near->second : side[ground->direction(near->first, cell)] + near->second;
    }
    if (best < 0) return "";
    const City& c = ground->cities[size_t(best)];
    return ground->apart(c.cell, cell) <= 1 ? english(c.name) : side[ground->direction(c.cell, cell)] + english(c.name);
}

// ---- A division -----------------------------------------------------------------------------------------------
Reply Campaign::consider(int i, Mission m, int cell) const {
    Reply r;
    auto no = [&](Answer a) { r.answer = a; return r; };
    if (i < 0 || size_t(i) >= units.size()) return no(Answer::Gone);
    const Unit& u = units[size_t(i)];
    if (u.gone_()) return no(Answer::Gone);
    if (player && !friends(player, u.nation)) return no(Answer::Foreign);
    if (u.state == State::Away) return no(Answer::InBattle);
    if (u.train != Rail::None && u.train != Rail::Marching) return no(Answer::OnTrain);
    if (u.state == State::OnShip) return no(Answer::OnShip);
    if (cadre(u) && !war(u.nation) && u.nation == player) return m == Mission::Attack ? no(Answer::Mobilising) : considerStation(i, cell);
    if (u.state == State::Mobilising) return no(Answer::Mobilising);
    if (cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)]) return no(Answer::Water);
    if (types[size_t(u.type)].kind == Type::Fortress && cell != u.cell) return no(Answer::Fortress);
    if (uint8_t o = owner[size_t(cell)]; !passes(u.nation, o) && !against(u.nation, o)) return no(Answer::Neutral);
    // It refuses now, and not after a week on the road: drill() asks for the same.
    if (m == Mission::Attack && war(u.nation) && stores(u) < 90 && !u.cut) return no(Answer::Empty);
    if (m == Mission::Attack && war(u.nation) && u.cohesion < kStalled) return no(Answer::Worn);
    r.arrives = std::max<int>(1, (nations[u.nation].planHours + 1) / 2);        // it goes straight to the division: the army's half of the work falls away, as for one under a staff he leads
    if (u.nextTarget >= 0 && u.nextMission == m && ground->apart(u.nextTarget, cell) <= 2) r.arrives = std::min<int>(r.arrives, u.nextIn);       // a small change to what is already on the wire
    if (cell != u.cell) {
        Unit t = u;                                             // a copy marches ahead
        t.held = true;
        if (!route(t, cell, true) || t.path.empty() || t.path.front() != cell) return no(Answer::NoWay);
        // By the clock: as march() has it, faster than on average while it is light and not at all at night, unless it goes back.
        const bool must = m == Mission::Withdraw || m == Mission::Refuge || u.cut > 0;
        const float slow = 1 + float(std::max(0, u.fatigue - 400)) / 1500;
        auto clock = [&](float work) {
            int n = 0;
            for (float left = work * slow; left > 0.01f && n < 24 * 60; ++n) { const int h = (hour + r.arrives + n) % 24; const bool dark = h < 5 || h >= 20; if (must) left -= 1 / (dark ? 1.3f : 0.8f); else if (!dark) left -= 1 / 0.65f; }
            return n;
        };
        float h = 0;
        int at_ = u.cell;
        for (size_t k = t.path.size(); k-- > 0;) { float c = cost(t, at_, ground->direction(at_, t.path[k])); if (!k) r.contact = clock(h); h += std::max(0.0f, c), at_ = t.path[k]; r.way.push_back(at_); }
        r.march = clock(h);
    }
    if (m == Mission::Attack && war(u.nation)) {
        float with = 0, there = worth(u.nation, cell) + 0.4f * std::max(0.0f, expected(u.nation, cell, 1) - float(fear_[u.nation][size_t(cell)]) / 10);
        for (auto& o : units) if (friends(u.nation, o.nation) && o.inField() && (o.state == State::Ready || (companies && o.state == State::Away)) && (&o == &u || (o.mission == Mission::Attack && ground->apart(o.cell, cell) <= 2))) with += power(o, true);
        if (there > 0.5f) r.odds = std::clamp(int(100 * with / there), 1, 999);
        // A day of fight() against somebody half dug in, ten hours of light, this division's share of it.
        // What a defence costs is what it has to shoot with, and how near the ground lets one come to it: how deep it sits is in how long it stands (fight()).
        const Land land = Land(ground->land[size_t(cell)]);
        const float shoots = kFire * (0.9f * float(fear_[u.nation][size_t(cell)]) / 10 + 0.1f * expected(u.nation, cell, 1)) * (land == Land::Mountain ? 1.8f : land == Land::Plain ? 1.0f : 1.3f);
        if (there > 0.5f) r.lose = int(1.5f * (0.4f + 1.6f * 0.5f) * std::min(shoots, with * 3) * 10 * power(u, true) / std::max(1.0f, with)) / 50 * 50;
        for (auto& s : known[u.nation].empty() ? std::vector<Sighting>{} : sightings(u.nation)) if (s.cell >= 0 && !s.old && ground->apart(s.cell, cell) <= 1 && enemies(u.nation, s.nation)) r.foe += s.men;
        r.works = enemies(u.nation, law[size_t(cell)]) && fort(cell) > 20;
        r.lack = stores(u) < 300 ? Reason::NoSupply : u.cohesion < 700 ? Reason::Worn : u.fatigue > 650 ? Reason::Tired : Reason::None;
    }
    return r;
}

const char* Campaign::dry(const Unit& u) const {
    if (types[size_t(u.type)].motorised && u.fuel <= std::min(u.supply, u.ammo)) return "petrol";
    return u.ammo <= u.supply ? "shells" : "bread";
}

Reply Campaign::order(int i, Mission m, int cell) {
    Reply r = consider(i, m, cell);
    if (!r) return r;
    Unit& u = units[size_t(i)];
    if (cadre(u) && !war(u.nation)) return station(i, cell);
    if (u.train == Rail::Marching) u.train = Rail::None, u.path.clear();
    u.held = true, u.fresh = -1, u.stand = -1;
    u.nextMission = m, u.nextTarget = cell, u.nextIn = int16_t(r.arrives), u.nextTold = true;
    return r;
}
// Its post waits for it, as when he sends it on foot: it goes back when he lets it go.
Reply Campaign::byRail(int i, int cell) {
    if (i >= 0 && size_t(i) < units.size() && cadre(units[size_t(i)]) && !war(units[size_t(i)].nation) && units[size_t(i)].nation == player) return station(i, cell);
    const Reply r = entrain(i, cell);
    if (r) units[size_t(i)].stand = -1;
    if (r && (units[size_t(i)].post >= 0 || units[size_t(i)].spare || units[size_t(i)].goes)) units[size_t(i)].held = true;
    return r;
}
Reply Campaign::release(int i) {
    Reply yes;
    if (i < 0 || size_t(i) >= units.size()) return yes.answer = Answer::Gone, yes;
    Unit& u = units[size_t(i)];
    if (!war(u.nation) && displaced(u)) {                       // back to its old garrison
        const int home_ = u.district >= 0 ? u.district : u.camp;
        const Reply r = station(i, home_);
        if (r.answer == Answer::OnTrain && passes(u.nation, owner[size_t(home_)])) { live(i, Life::ToGarrison, home_, hour); return yes; }        // it turns round where it gets off
        return r;
    }
    if (u.fresh >= 0 && ends(u.hq) >= 0) { give({i}, ends(u.hq)); return yes; }            // a new one: to its army, and by train
    u.fresh = -1, u.held = u.told = u.nextTold = false, u.nextTarget = -1;                          // its staff gives it something to do when it next looks round
    for (int h = u.hq; h >= 0; h = hqs[size_t(h)].parent) if (hqs[size_t(h)].level <= 2) hqs[size_t(h)].until = std::min(hqs[size_t(h)].until, hour + 1);
    return yes;
}

Progress Campaign::progress(int i) const {
    Progress p;
    if (i < 0 || size_t(i) >= units.size()) { p.doing = Progress::Gone; return p; }
    const Unit& u = units[size_t(i)];
    p.mission = u.mission, p.target = u.target, p.nextTarget = u.nextTarget, p.nextMission = u.nextMission, p.arrives = u.nextTarget >= 0 ? u.nextIn : 0;
    if (u.gone_()) { p.doing = Progress::Gone; return p; }
    if (u.state == State::Away) { p.doing = Progress::InBattle; return p; }
    if (u.train != Rail::None) { p.doing = Progress::ByRail, p.hours = u.wait + int(u.path.size()) * 8 / 25; return p; }
    int at_ = u.cell;
    float h = 0;
    if (u.next >= 0) h += std::max(0.0f, cost(u, at_, ground->direction(at_, u.next))) * (1 - float(u.gone) / 1000), at_ = u.next;
    for (size_t k = u.path.size(); k-- > 0;) if (ground->apart(at_, u.path[k]) == 1) h += std::max(0.0f, cost(u, at_, ground->direction(at_, u.path[k]))), at_ = u.path[k];
    p.hours = int(std::lround(h));
    if (u.assault >= 0) p.doing = Progress::Fighting;
    else if (u.next >= 0 || !u.path.empty()) p.doing = Progress::Marching;
    else if (u.cut >= 24) p.doing = Progress::Stuck, p.reason = Reason::Surrounded;
    else if (u.reason == Reason::Worn || u.reason == Reason::Tired || u.reason == Reason::NoSupply || u.state == State::Withdrawing || u.state == State::Routed) p.doing = Progress::Resting, p.reason = u.reason == Reason::None ? Reason::Overrun : u.reason;
    else if (u.target == u.cell && u.mission != Mission::Stand) p.doing = Progress::Arrived;
    else if (u.reason != Reason::None) p.doing = Progress::Stuck, p.reason = u.reason;
    return p;
}

// ---- Headquarters --------------------------------------------------------------------------------------------
// The one test of an order in peace, before the eve of a war: does it lead anywhere, and does it leave a front that is held, or a plan, for nothing?
Answer Campaign::idle(int h, const Directive& d) const {
    const Hq& q = hqs[size_t(h)];
    if (q.nation != player || war(q.nation) || (q.nation < eve_.size() && eve_[q.nation])) return Answer::Yes;
    if (q.level > 2) {                                          // a group: what its armies say, if none of them can
        Answer last = Answer::NoForces;
        for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h && hqs[k].level <= 2) { if (const Reply r = consider(int(k), d)) return Answer::Yes; else if (r.answer != Answer::NoForces) last = r.answer; }
        return last;
    }
    if (d.stance == Stance::Attack) return d.objective < 0 ? Answer::Where : size_t(d.objective) < owner.size() && friends(q.nation, owner[size_t(d.objective)]) ? Answer::Ours : Answer::Yes;
    const bool keeps = painted(q) || q.prepared || (q.held && q.orderIn >= 0);
    if (d.stance == Stance::Hold) return keeps && !d.against && d.line.empty() ? Answer::Where : Answer::Yes;
    return keeps ? Answer::NotNow : Answer::Yes;
}

Reply Campaign::consider(int h, const Directive& d) const {
    Reply r;
    auto no = [&](Answer a) { r.answer = a; return r; };
    if (h < 0 || size_t(h) >= hqs.size()) return no(Answer::Gone);
    const Hq& q = hqs[size_t(h)];
    if (player && !friends(player, q.nation)) return no(Answer::Foreign);
    bool anyone = false;
    for (int i : under_[size_t(h)]) anyone |= units[size_t(i)].inField();
    if (!anyone) return no(Answer::NoForces);
    if (const Answer a = idle(h, d); a != Answer::Yes) return no(a);
    std::vector<int32_t> all = d.axis;
    all.insert(all.end(), d.line.begin(), d.line.end());
    if (d.objective >= 0) all.push_back(d.objective);
    if (d.stance == Stance::Hold && d.against && stretch(q.nation, d).empty()) return no(Answer::NoWay);        // no such border
    for (int32_t c : all) {
        if (c < 0 || size_t(c) >= ground->size() || !ground->land[size_t(c)]) return no(Answer::Water);
        const bool later = d.stance == Stance::Attack && !war(q.nation) && q.nation == player && q.level <= 2 && owner[size_t(c)];        // to be prepared: it begins with that war
        if (uint8_t o = owner[size_t(c)]; !later && !passes(q.nation, o) && !against(q.nation, o)) return no(Answer::Neutral);
    }
    if (!war(q.nation) && q.nation == player && d.stance == Stance::Hold && (d.against || !d.line.empty())) if (const auto shut = forbidden(q.nation); !shut.empty())
        for (auto& p : stretch(q.nation, d)) for (int32_t c : p) if (std::find(shut.begin(), shut.end(), ground->area[size_t(c)]) != shut.end()) return no(Answer::Treaty);
    r.arrives = settling(q, std::max(1, nations[q.nation].planHours / 2));       // to its staff; as long again from there to the divisions
    if (d.objective >= 0 && d.stance == Stance::Attack && war(q.nation)) {
        Force f = gather(h);
        float there = 0;
        for (int s = 1; s <= 4; ++s) {
            int x = ground->x(f.cell) + (ground->x(d.objective) - ground->x(f.cell)) * s / 4, y = ground->y(f.cell) + (ground->y(d.objective) - ground->y(f.cell)) * s / 4;
            there = std::max(there, expected(q.nation, y * ground->w + x, 2));
        }
        there = std::max(there, worth(q.nation, d.objective));
        if (there > 0.5f) r.odds = std::clamp(int(100 * f.strength / there), 1, 999);
        r.march = ground->apart(f.cell, d.objective) * 24 / (f.fast > f.strength * 0.3f ? 5 : 3);
    }
    return r;
}

Reply Campaign::direct(int h, const Directive& given) {
    Directive d = given;
    // Out of the front it holds, or is about to hold: as that lies by now. Without one it is an attack of the whole army.
    if (d.stance == Stance::Attack && h >= 0 && size_t(h) < hqs.size()) {
        const Hq& q = hqs[size_t(h)];
        const Directive none, &f = q.orderIn >= 0 && q.order.against ? q.order : painted(q) ? q.running : none;
        const bool out = q.nation == player && d.objective >= 0 && f.against && f.from >= 0;
        d.against = out ? f.against : Nations{}, d.from = out ? f.from : -1, d.to = out ? f.to : -1;
    }
    Reply r = consider(h, d);
    if (!r) return r;
    if (hqs[size_t(h)].level > 2) {                             // an army group has no divisions of its own to speak of: every army gets the directive
        for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h && hqs[k].level <= 2) direct(int(k), d);
        hqs[size_t(h)].held = true, hqs[size_t(h)].order = d;
        return r;
    }
    backToArmy(h);                                              // his word reaches those too whom the general staff has just sent there
    Hq& q = hqs[size_t(h)];
    if (d.stance == Stance::Attack && d.objective >= 0 && !war(q.nation) && q.nation == player && !against(q.nation, owner[size_t(d.objective)]) && !friends(q.nation, owner[size_t(d.objective)])) {
        q.prepared = true, q.planSince = -1, q.plan_ = d;                         // what it does until then stays as it is: a front it holds, above all
        return r;
    }
    if (d.stance == Stance::Attack || !d.against) q.prepared = false;           // a front to hold is no change of the plan
    if (!war(q.nation) && q.nation == player) for (int i : under_[size_t(h)]) if (!ownFront(units[size_t(i)], h)) live(i, Life::Joins);
    if (d.stance == Stance::Attack && d.begins < hour + 2 * 24 && war(q.nation)) if (const int a = ends(h); a >= 0 && calms) lapse(a), hqs[size_t(a)].stirred = hour;         // quiet.cpp: that front is quiet no longer. Until an attack of a later day it goes on with its weeks
    if (!q.held && q.was == Hq::kNever) q.ownStance = q.stance, q.ownLegs = q.legs;       // of a corps under his army they are kept for the day it goes back: groups.cpp
    q.held = true, q.order = d, q.orderIn = int16_t(r.arrives), q.chosen = {};
    if (d.against) q.options.clear();
    // A front of his takes it out of what his country was gathering elsewhere.
    if (d.against) for (auto& a : deployments) for (size_t k = a.hqs.size(); k-- > 0;) if (a.hqs[k] == h) {
        a.hqs.erase(a.hqs.begin() + long(k));
        if (k < a.place.size()) a.place.erase(a.place.begin() + long(k));
        for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; u.train == Rail::None) u.detached = 0;
    }
    if (waits && q.nation == player) q.leave = Hq::Unsaid, q.asked = std::max(q.asked, hour), begun(q, r.march ? (r.arrives + r.march + std::max(0, d.begins - hour) + 23) / 24 : 0);
    return r;
}

int Campaign::raise(uint8_t nation, const std::string& name, int cell) {
    if (!nation || nations[nation].name.empty() || hqs.size() > 30000 || cell < 0 || size_t(cell) >= ground->size()) return -1;
    Hq q;
    int n = 1;
    for (auto& o : hqs) n += o.own;
    // Two armies of one name in the field nobody can tell apart: an Army of Reims stood below an Army of Reims in June 1940. The second takes the next town.
    auto borne = [&](const std::string& s) { for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].nation == nation && hqs[k].level == 2 && hqs[k].name == s && k < under_.size() && !under_[k].empty()) return true; return false; };
    std::string called = name;
    if (called.starts_with("Army of ") && borne(called)) {
        const City* near = nullptr;
        for (auto& t : ground->cities) if (t.people >= 15 && !t.suburb && law[size_t(t.cell)] == law[size_t(cell)] && !borne("Army of " + english(t.name)) && (!near || ground->apart(t.cell, cell) < ground->apart(near->cell, cell))) near = &t;
        if (near) called = "Army of " + english(near->name);
    }
    q.id = "own:" + std::to_string(n), q.name = called, q.nation = nation, q.level = 2, q.stance = Stance::Hold, q.cell = cell, q.own = true, q.until = hour;
    hqs.push_back(std::move(q));                                // never taken out again: everybody knows a staff by its place in the list
    rebuild();
    return int(hqs.size()) - 1;
}
Answer Campaign::assign(int i, int h) {
    if (i < 0 || size_t(i) >= units.size() || units[size_t(i)].gone_()) return Answer::Gone;
    Unit& u = units[size_t(i)];
    if (h < 0 || size_t(h) >= hqs.size() || hqs[size_t(h)].nation != u.nation || (player && !friends(player, u.nation))) return Answer::Foreign;
    if (u.hq == h) return Answer::Yes;
    if (u.origin < 0) u.origin = u.hq;
    if (u.origin == h) u.origin = -1;
    u.hq = int16_t(h), loosen(u);
    hqs[size_t(h)].until = hour;
    rebuild();
    return Answer::Yes;
}

void Campaign::arriveOrder(int h) {
    Hq& q = hqs[size_t(h)];
    if (same(q)) return amend(h);
    const bool attack = assault(q, q.order), out = attack && q.order.against;
    // Out of the same front to another goal: those who went go there, if it is not for days.
    std::vector<int> go;
    if (out && toldOff(q) && q.running.against == q.order.against && q.running.from == q.order.from && q.running.to == q.order.to && !q.order.many && q.order.begins - 24 <= hour) go = goers(h);
    quit(h);
    // Another front, or none: the posts of the old one are given up. But where the new one runs along the old, whoever stands on it stays in his trench.
    if (size_t(h) < under_.size()) {
        std::vector<int32_t> line;
        if (q.runs && painted(q) && (q.order.stance == Stance::Hold || out) && q.order.against) for (auto& p : stretch(q.nation, q.order)) line.insert(line.end(), p.begin(), p.end());
        for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; (u.post >= 0 || u.spare) && !ownFront(u, h)) {
            const int most = u.spare ? 8 : 1;
            if (std::none_of(line.begin(), line.end(), [&](int32_t c) { return ground->apart(c, u.post) <= most; })) u.post = -1, u.spare = false;
        }
    }
    q.orderIn = -1, q.runs = true, q.running = q.order, q.stance = q.order.stance, q.legs.clear(), q.leg = 0, q.until = hour, q.hold = hour, q.plan = Hq::None, q.objective = -1;
    if (size_t(h) < under_.size()) for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; leads(u) == h) u.stand = -1;          // places on the old line. deploy() deals new ones
    if (q.stance == Stance::Attack) {
        for (int32_t c : q.order.axis) q.legs.push_back({place(c), c, -1});
        if (q.order.objective >= 0) q.legs.push_back({place(q.order.objective), q.order.objective, -1});
    } else if (q.order.line.size() >= 1) q.legs.push_back({place(q.order.line[0]), q.order.line.front(), q.order.line.back()});
    if (!attack || !war(q.nation)) return;
    turn(h, Hq::Signed, Hq::Under), q.plan = Hq::None;
    if (!go.empty()) tellOff(h, go);
}

void Campaign::releaseHq(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    if (q.level > 2) for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h) releaseHq(int(k));
    if (q.held) lapse(h);
    if (q.held && q.level <= 2 && q.was == Hq::kNever) q.stance = q.ownStance, q.legs = q.ownLegs, q.leg = 0;       // places already taken are ticked off when it looks
    if (q.held && q.was != Hq::kNever) q.stance = q.parent >= 0 ? hqs[size_t(q.parent)].stance : q.ownStance, q.legs.clear(), q.leg = 0;        // it goes with his army again, and its own places wait
    quit(h);
    q.held = q.asks = q.runs = q.prepared = false, q.orderIn = -1, q.order = q.running = {}, q.chosen = {}, q.until = hour;
    if (waits && q.nation == player) q.leave = Hq::ByStaff, begun(q, 0), passed(h);       // whoever is given back to his staff is led by it
    // What he had sent its divisions to do is their staff's now, but for those he holds himself or under another staff of his.
    for (Unit& u : units) if (!u.held && (u.told || u.nextTold)) {
        bool under = false, led = false;
        for (int k = u.hq; k >= 0; k = hqs[size_t(k)].parent) under |= k == h, led |= hqs[size_t(k)].level <= 2 && hqs[size_t(k)].held;
        if (under && !led) u.told = u.nextTold = false;
    }
    for (Unit& u : units) if (u.post >= 0 || u.spare) {
        bool holds = false;
        for (int k = u.hq; k >= 0; k = hqs[size_t(k)].parent) holds |= painted(hqs[size_t(k)]);
        if (!holds) u.post = -1, u.spare = false;
    }
    astray();
}

void Campaign::ask(int h, bool yes) {
    if (h >= 0 && size_t(h) < hqs.size()) hqs[size_t(h)].asks = yes, hqs[size_t(h)].until = std::min(hqs[size_t(h)].until, hour);
}

Reply Campaign::approve(int h, const Hq::Option& o) {
    Reply r = consider(h, Directive{});
    if (!r) return r;
    for (auto& a : o.arrows) if (a.to >= 0) {
        if (size_t(a.to) >= ground->size() || !ground->land[size_t(a.to)]) return r.answer = Answer::Water, r;
        if (uint8_t w = owner[size_t(a.to)]; !friends(hqs[size_t(h)].nation, w) && !against(hqs[size_t(h)].nation, w)) return r.answer = Answer::Neutral, r;
        if (a.hq < 0 || size_t(a.hq) >= hqs.size() || (a.hq != h && hqs[size_t(a.hq)].parent != h)) return r.answer = Answer::NoForces, r;
    }
    backToArmy(h);
    Hq& q = hqs[size_t(h)];
    if (waits && q.nation == player && o.plan == Hq::Line) return stay(h), r;             // to hold is no course that ends
    if (waits && q.nation == player) {                          // one course, to its end: the place is taken, or its time is up
        if (q.held) releaseHq(h);
        if (calms && o.plan != Hq::Halt) lapse(h), q.stirred = hour;
        quit(h), q.prepared = false;                            // what he says last counts, also against an attack prepared in peace
        const int time = o.plan == Hq::Broad ? 5 : o.plan == Hq::Halt ? 3 : o.days;
        q.leave = Hq::ByCourse, q.asked = std::max(q.asked, hour), q.chosen = o, q.until = hour, q.plan = Hq::None, begun(q, time);
        if (o.plan == Hq::Strike || o.plan == Hq::FallBack) q.hold = hour - 48;
        q.chosenUntil = hour + 24 * (o.plan == Hq::Broad || o.plan == Hq::Halt ? time : o.plan == Hq::Trap ? std::max(6, o.days * 2) : 40);
        return r;
    }
    q.chosen = o, q.chosenUntil = hour + 96, q.until = hour;    // a plan is good for four days at most, then the staff asks again
    return r;
}

std::vector<Hq::Option> Campaign::weigh(int h) const {
    if (h < 0 || size_t(h) >= hqs.size()) return {};
    const uint8_t n = hqs[size_t(h)].nation;
    if (!war(n)) {                                              // on the eve of an attack staffs plan for the morning: as if it had begun
        if (n >= eve_.size() || !eve_[n]) return {};
        Campaign next = *this;
        for (int k = 0; k < 24 && !next.war(n) && next.eve_[n]; ++k) next.step();
        return next.war(n) ? next.weigh(h) : std::vector<Hq::Option>{};
    }
    Force f = gather(h);
    return f.units.empty() ? std::vector<Hq::Option>{} : options(h, f);
}

// ---- Leaving history -----------------------------------------------------------------------------------------
std::vector<Decision> Campaign::decisions() const {
    std::vector<Decision> out;
    for (size_t i = 0; i < timeline.size(); ++i) if (const Turn& t = timeline[i]; !t.done && t.nation == player && t.what != Turn::Note) out.push_back({int(i), t.hour, t.text, t.choice > 0, t.choice < 0});
    return out;
}
bool Campaign::decide(int i, bool yes) {
    if (i < 0 || size_t(i) >= timeline.size() || timeline[size_t(i)].done || timeline[size_t(i)].nation != player) return false;
    timeline[size_t(i)].choice = yes ? 1 : -1;
    rebuild();
    return true;
}
Answer Campaign::declare(uint8_t by, uint8_t against) {
    if (!by || !against || by >= kNations || against >= kNations || nations[by].name.empty() || nations[against].name.empty() || by == against) return Answer::Foreign;
    if (enemies(by, against)) return Answer::NotNow;            // already done
    Turn t;
    t.hour = hour - 24, t.nation = by, t.against = against, t.what = Turn::Enter, t.text = "Declares war on " + nations[against].name, t.choice = 1;
    timeline.push_back(t);
    // Against somebody who is attacking a third one it is no attack of our own: nobody comes to his help for it as if he were the victim.
    if (cabinets) for (size_t q = 0; q < cabinets.data->questions.size(); ++q) if (const auto& k = cabinets.states.crisis(int(q)); k.claimant >= 0 && k.claimant == cabinets.power[against] && cabinets.data->questions[q].target != cabinets.power[by] && (k.stage == states::States::Fighting || k.stage == states::States::Marched)) timeline.back().what = Turn::War;
    return Answer::Yes;
}
}  // namespace campaign
