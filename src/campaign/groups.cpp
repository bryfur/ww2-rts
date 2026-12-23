// Armies of the player's own (docs/orders.md, step 4): divisions of his choice under a staff he sets up, or under another army of his; and back again. Everybody knows a
// staff by its place in the list, so none is ever taken out: an army that is no more is an empty one without a place. Unit::origin remembers the staff a division came
// from, Hq::was the army a whole corps came from. Nothing of this runs, and nothing is saved, before he has moved somebody.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr int kFar = 6;                                         // squares, as give(): from further than that whoever joins an army goes by rail
}

bool Campaign::movable(const Unit& u) const { return u.nation == player && !u.gone_() && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress; }
// Nobody is left there whom one could send somewhere: works and frontier troops alone are no army.
bool Campaign::empty(int h) const { return h < 0 || size_t(h) >= under_.size() || std::none_of(under_[size_t(h)].begin(), under_[size_t(h)].end(), [&](int i) { return movable(units[size_t(i)]); }); }

// Every division under it, at any depth, is among these.
bool Campaign::entire(int h, const std::vector<uint8_t>& in) const { return hqs[size_t(h)].level == 1 && !empty(h) && std::none_of(under_[size_t(h)].begin(), under_[size_t(h)].end(), [&](int i) { return movable(units[size_t(i)]) && !in[size_t(i)]; }); }

// What would come of it: these divisions under army `to`, or under a new one (-1).
Campaign::Group Campaign::considerGroup(const std::vector<int>& list, int to) const {
    Group r;
    if (to >= 0 && (size_t(to) >= hqs.size() || hqs[size_t(to)].nation != player || hqs[size_t(to)].level > 2 || ends(to) != to)) return r.answer = Answer::Foreign, r;          // an army, or a corps that has none above it: under a corps of an army a corps could come to stand above itself
    if (to >= 0 && hqs[size_t(to)].own && empty(to)) return r.answer = Answer::NoForces, r;             // dissolved: its line in the list is all that is left of it
    std::vector<uint8_t> in(units.size());
    std::vector<int> go;
    for (int i : list) if (i >= 0 && size_t(i) < units.size() && !in[size_t(i)]) {
        const Unit& u = units[size_t(i)];
        in[size_t(i)] = 1;
        if (!movable(u)) { if (!u.gone_() && u.nation == player) r.stay.push_back(i); }
        else if (to < 0 || ends(u.hq) != to) go.push_back(i);
    }
    if (go.empty()) return r.answer = std::none_of(list.begin(), list.end(), [&](int i) { return i >= 0 && size_t(i) < units.size() && movable(units[size_t(i)]); }) && !r.stay.empty() ? Answer::Fortress : Answer::NotNow, r;
    // A corps all of whose divisions go, and those of the corps below it, is one that goes: with its staff and its guns.
    for (int i : go) if (const int h = units[size_t(i)].hq; h >= 0 && std::find(r.corps.begin(), r.corps.end(), h) == r.corps.end() && entire(h, in)) r.corps.push_back(h);
    auto below = [&](int i) { for (int h = units[size_t(i)].hq, n = 0; h >= 0 && n < 6; h = hqs[size_t(h)].parent, ++n) if (std::find(r.corps.begin(), r.corps.end(), h) != r.corps.end()) return true; return false; };
    const std::vector<int> all = r.corps;                       // one below another of them goes with that one
    std::erase_if(r.corps, [&](int k) { for (int h = hqs[size_t(k)].parent, n = 0; h >= 0 && n < 6; h = hqs[size_t(h)].parent, ++n) if (std::find(all.begin(), all.end(), h) != all.end()) return true; return false; });
    std::erase_if(r.stay, below);                               // frontier troops of that corps stay under it
    for (int i : go) (below(i) ? r.whole : r.divisions).push_back(i);
    auto guns = [&](int h) { int n = 0; for (const Troop& t : troops) n += t.hq == h && t.men > 0 && troopTypes[size_t(t.type)].moves != TroopType::Fixed; return n; };
    for (size_t k = 0; k < hqs.size(); ++k) for (int h = int(k), n = 0; h >= 0 && n < 6; h = hqs[size_t(h)].parent, ++n) if (std::find(r.corps.begin(), r.corps.end(), h) != r.corps.end()) { r.brings += guns(int(k)); break; }
    // Whom they leave: every staff above them, up to the army.
    for (int i : go) for (int h = units[size_t(i)].hq, n = 0; h >= 0 && n < 6 && hqs[size_t(h)].level <= 2; h = hqs[size_t(h)].parent, ++n) {
        if (std::find(all.begin(), all.end(), h) != all.end()) continue;
        auto it = std::find_if(r.left.begin(), r.left.end(), [&](auto& k) { return k.hq == h; });
        if (it == r.left.end()) {
            Group::Left k{h, 0, 0, guns(h)};
            for (int j : under_[size_t(h)]) k.has += !in[size_t(j)] && movable(units[size_t(j)]);
            r.left.push_back(k), it = r.left.end() - 1;
        }
        ++it->gives;
    }
    // From one end to the other, and from the army they join.
    for (size_t a = 0; a < go.size(); ++a) {
        for (size_t b = a + 1; b < go.size(); ++b) r.apart = std::max(r.apart, int(ground->metres(units[size_t(go[a])].cell, units[size_t(go[b])].cell) / 1000));
        if (to >= 0 && hqs[size_t(to)].cell >= 0) r.far = std::max(r.far, int(ground->metres(units[size_t(go[a])].cell, hqs[size_t(to)].cell) / 1000));
        r.lined += units[size_t(go[a])].post >= 0 && !units[size_t(go[a])].spare;
        r.goes += units[size_t(go[a])].goes;
    }
    return r;
}

// An army nobody is under any more: what it was told, and what it wanted, is over. One of history's keeps what its staff had in mind, for the day somebody comes back.
void Campaign::emptied(int h) {
    Hq& q = hqs[size_t(h)];
    if (q.held || q.prepared || q.runs) releaseHq(h);
    quit(h);
    lapse(h, true), q.stirred = -1;                             // quiet.cpp: nobody is left whose weeks they were
    q.leave = Hq::Unsaid, q.wants = Hq::Nothing, q.said.clear(), q.chosen = {}, q.asked = q.since = q.due = -1, q.cost = 0, q.plan = Hq::None, q.objective = -1, q.options.clear();
    if (q.own) q.cell = -1, q.stance = Stance::Stand, q.legs.clear(), q.leg = 0;
}

// Under another staff its place on the old front, its part of the old order and his pin on it are over. assign() goes through here too: whatever else ties a division to the
// task of its army is to be cleared here, and nowhere else.
void Campaign::loosen(Unit& u) { u.post = u.stand = -1, u.spare = u.goes = u.held = u.told = u.nextTold = false, u.fresh = -1, u.detached = 0, u.nextTarget = -1, live(int(&u - units.data()), Life::Joins); }

// The staff whose word it goes by: the first above it that is led by itself, else its army.
int Campaign::leads(const Unit& u) const {
    for (int h = u.hq, n = 0; h >= 0 && n < 8; h = hqs[size_t(h)].parent, ++n) if (hqs[size_t(h)].level == 2 || apart(h)) return h;
    return ends(u.hq);
}
// A place on a line is given up when that staff has no line any more, or another staff leads him. And a line that was manned in peace is no front in a war (painted()): what were
// posts are places on it, for those who have not got there yet.
void Campaign::astray() {
    for (Unit& u : units) if (u.nation == player && !u.gone_() && (u.stand >= 0 || u.post >= 0 || u.spare)) {
        const int h = leads(u);
        const bool line = h >= 0 && hqs[size_t(h)].runs && !hqs[size_t(h)].running.line.empty() && !painted(hqs[size_t(h)]);
        if ((u.post >= 0 || u.spare) && !ownFront(u, -1)) {     // no staff above him holds a front
            if (line && war(u.nation) && !u.spare && !u.held && u.cell != u.post) u.stand = u.post;
            u.post = -1, u.spare = false;
        }
        if (!line) u.stand = -1;
    }
}

// So far that the railway is quicker, a day and more for loading and unloading included, and nobody has set out yet: three days on foot, a day and a half on wheels.
bool Campaign::longWay(const Unit& u, int cell) const {
    return u.state == State::Ready && u.train == Rail::None && u.next < 0 && u.path.empty() && u.assault < 0 && u.target != cell && !hostileNear(u.cell, u.nation) && ground->apart(u.cell, cell) * 8 > (types[size_t(u.type)].motorised ? 200 : 80);
}

// The one place where a division, or a corps, goes from one staff to another, whichever way it goes. to -1: under nobody. rebuild() afterwards.
void Campaign::hand(const std::vector<int>& divisions, const std::vector<int>& corps, int to) {
    std::vector<int> old;                                       // armies, corps by themselves too, that give somebody up
    auto leaves = [&](int h) { for (int n = 0; h >= 0 && n < 6 && hqs[size_t(h)].level <= 2; h = hqs[size_t(h)].parent, ++n) if (std::find(old.begin(), old.end(), h) == old.end()) old.push_back(h); };
    // Whom an attack loses to another staff: the price of those who stay is counted for them alone. It ends by itself if nobody is left. strike.cpp
    auto going = [&](int h) { int64_t men = 0; for (int i : goers(h)) men += units[size_t(i)].men; return men; };
    std::vector<std::pair<int, int64_t>> attacks;
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == player && toldOff(hqs[h])) attacks.push_back({int(h), going(int(h))});
    std::vector<int> all = divisions;
    // What they do on a quiet front (quiet.cpp) is said to an army. A new one of divisions that were all told the same goes on with that, and with the days for which they had been quiet.
    int32_t moved_ = -1;
    Duty weeks = Duty::Usual;
    bool alike = true, first_ = true;
    for (auto* list : {&divisions, &corps}) for (int k : *list) if (const int a = ends(list == &corps ? k : units[size_t(k)].hq); a >= 0) {
        const Hq& o = hqs[size_t(a)];
        const Duty d = o.ordered ? o.duty : Duty::Usual;
        moved_ = std::max(moved_, o.stirred), alike &= first_ || d == weeks, weeks = d, first_ = false;
    }
    for (int h : corps) {
        Hq& q = hqs[size_t(h)];
        leaves(q.parent);
        all.insert(all.end(), under_[size_t(h)].begin(), under_[size_t(h)].end());         // those of a corps below it too
        for (size_t k = 0; k < hqs.size(); ++k) {               // it shares the task of its army now, and so does a corps below it
            bool below = false;
            for (int p = int(k), n = 0; p >= 0 && n < 6; p = hqs[size_t(p)].parent, ++n) below |= p == h;
            if (!below) continue;
            Hq& o = hqs[k];
            if (o.held || o.prepared || o.runs) releaseHq(int(k));
            quit(int(k)), lapse(int(k), true), o.stirred = -1;
            o.leave = Hq::Unsaid, o.wants = Hq::Nothing, o.said.clear(), o.chosen = {}, o.since = o.asked = o.due = -1, o.cost = 0, o.plan = Hq::None, o.objective = -1, o.until = hour;
        }
        const int from = q.parent;
        if (q.was == Hq::kNever) q.was = int16_t(from), q.ownLegs = q.legs, q.ownStance = q.stance, q.legs.clear(), q.leg = 0;       // its part in the plan of the army it leaves is somebody else's
        q.parent = int16_t(to), q.stance = to < 0 || hqs[size_t(to)].level > 2 ? q.ownStance : hqs[size_t(to)].stance;
        if (q.was == to) q.was = Hq::kNever, q.legs = q.ownLegs, q.leg = 0;
    }
    for (int i : divisions) {
        Unit& u = units[size_t(i)];
        leaves(u.hq);
        if (u.origin < 0 && !(u.hq >= 0 && hqs[size_t(u.hq)].own)) u.origin = u.hq;           // whom the general staff has sent to his army has no other staff
        if (u.origin == to || to < 0) u.origin = -1;
        u.hq = int16_t(to);
    }
    for (int i : all) {
        Unit& u = units[size_t(i)];
        if (!movable(u)) { u.post = u.stand = -1, u.spare = false; continue; }            // the works of that corps: in the front of the army it has left they count no more
        loosen(u);
        if (war(u.nation) && u.inField() && u.state == State::Ready && u.train == Rail::None && u.mission != Mission::Withdraw && u.target != u.cell) send(u, Mission::Hold, u.next >= 0 ? u.next : u.cell, (nations[u.nation].planHours + 1) / 2);
    }
    rebuild();
    // The battalions of the staffs they have left go back there: a corps keeps its guns. Those he has lent himself stay where he has sent them.
    for (size_t k = 0; k < troops.size(); ++k) if (const Troop& t = troops[k]; t.with >= 0 && !t.held && t.hq >= 0 && std::find(all.begin(), all.end(), t.with) != all.end()) {
        bool below = false;
        for (int h = units[size_t(t.with)].hq, n = 0; h >= 0 && n < 6; h = hqs[size_t(h)].parent, ++n) below |= h == t.hq;
        if (!below) support(int(k), -1);
    }
    lend();
    for (auto& [h, men] : attacks) if (Hq& q = hqs[size_t(h)]; toldOff(q) && men > 0) if (const int64_t now = going(h); now < men) q.spent = int32_t(q.spent * now / men);
    for (int h : old) if (h != to && empty(h)) emptied(h);
    if (to >= 0) hqs[size_t(to)].until = std::min(hqs[size_t(to)].until, hour);
    if (calms && to >= 0) if (Hq& q = hqs[size_t(to)]; q.stirred < 0 && ends(to) == to) {
        q.stirred = moved_, q.foes = quiet_[q.nation] ? 0 : nations[q.nation].foes;
        if (alike && weeks != Duty::Usual) tell(to, weeks);
    }
}

std::string Campaign::unusedName(const std::string& wish) const {
    auto taken = [&](const std::string& s) { for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == player && hqs[h].name == s && (!hqs[h].own || !empty(int(h)))) return true; return false; };
    std::string s = wish;
    for (int n = 2; taken(s); ++n) s = wish + " " + std::to_string(n);
    return s;
}

int Campaign::found(const std::vector<int>& list, const std::string& name) {
    const Group r = considerGroup(list, -1);
    if (!r) return -1;
    std::vector<int> all = r.divisions;
    all.insert(all.end(), r.whole.begin(), r.whole.end());
    // The staff goes where most of them are; it belongs to the army group they all come from, if there is one.
    double x = 0, y = 0;
    int group = -2;
    for (int i : all) {
        const Unit& u = units[size_t(i)];
        x += ground->x(u.cell), y += ground->y(u.cell);
        int g = -1;
        for (int h = u.hq, n = 0; h >= 0 && n < 8; h = hqs[size_t(h)].parent, ++n) if (hqs[size_t(h)].level > 2) { g = h; break; }
        group = group == -2 || group == g ? g : -1;
    }
    const double n = double(all.size());
    int cell = landing(int(y / n) * ground->w + int(x / n), player);
    if (cell < 0) cell = units[size_t(all[0])].cell;
    const int h = raise(player, unusedName(name), cell);
    if (h < 0) return -1;
    hqs[size_t(h)].parent = int16_t(group >= 0 ? group : -1);
    hqs[size_t(h)].settled = hour + kSettles;
    // Led by its staff it does what the armies did it was taken from: an army of divisions that were to attack does not sit down.
    int attack_ = 0;
    for (int i : all) if (const int a = ends(units[size_t(i)].hq); a >= 0) attack_ += hqs[size_t(a)].stance == Stance::Attack ? 1 : -1;
    if (attack_ > 0) hqs[size_t(h)].stance = Stance::Attack;
    hqs[size_t(h)].asked = hour;                                // he knows that it has no order yet
    hand(r.divisions, r.corps, h);
    say(Event::Note, player, cell, 1, hqs[size_t(h)].name + " is formed of " + std::to_string(all.size()) + (all.size() == 1 ? " division" : " divisions"), true).hq = h;
    return h;
}

int Campaign::join(const std::vector<int>& list, int to) {
    const Group r = considerGroup(list, to);
    if (!r) return 0;
    std::vector<int> all = r.divisions;
    all.insert(all.end(), r.whole.begin(), r.whole.end());
    hand(r.divisions, r.corps, to);
    // Its staff is far away: by rail to where it is. In peace they keep their garrisons, unless it holds a front: that sends for them itself.
    if (const int cell = hqs[size_t(to)].cell; cell >= 0 && war(player)) for (int i : all) if (const Unit& u = units[size_t(i)]; u.inField() && u.state == State::Ready && u.train == Rail::None && ground->apart(u.cell, cell) > kFar && !hostileNear(u.cell, player)) entrain(i, cell);
    say(Event::Note, player, hqs[size_t(to)].cell, 1, (all.size() == 1 ? units[size_t(all[0])].name + " joins " : std::to_string(all.size()) + " divisions join ") + hqs[size_t(to)].name, true).hq = to;
    return int(all.size());
}

// The staff it came from; where that is no more, or in another country's hands, the nearest army of its own country that has troops.
int Campaign::homeOf(const Unit& u) const {
    if (u.origin >= 0 && hqs[size_t(u.origin)].nation == u.nation) return u.origin;
    if (u.origin < 0 && !(u.hq >= 0 && hqs[size_t(u.hq)].own)) return -1;
    int best = -1;
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == u.nation && q.level == 2 && !q.own && q.cell >= 0 && !empty(int(h)) && (best < 0 || ground->metres(q.cell, u.cell) < ground->metres(hqs[size_t(best)].cell, u.cell))) best = int(h);
    return best;
}

// Back where they came from. First the corps, so that whoever goes back to one of them finds it where it belongs.
void Campaign::restore(const std::vector<int>& corps, const std::vector<int>& divisions) {
    std::map<int, std::vector<int>> staffs, home;
    for (int k : corps) staffs[hqs[size_t(k)].was].push_back(k);
    for (int i : divisions) if (const int h = homeOf(units[size_t(i)]); h >= 0) home[h].push_back(i);
    // One that has no old army it knows of came to be below his in some other way, by a change of history's: the nearest army has it.
    for (auto& [h, v] : staffs) if (h != Hq::kNever) hand({}, v, h);
    else for (int k : v) {
        const int from = hqs[size_t(k)].parent, cell = hqs[size_t(k)].cell;
        int best = -1;
        for (size_t a = 0; a < hqs.size() && cell >= 0; ++a) if (const Hq& q = hqs[a]; int(a) != from && q.nation == player && q.level == 2 && !q.own && q.cell >= 0 && !empty(int(a)) && (best < 0 || ground->metres(q.cell, cell) < ground->metres(hqs[size_t(best)].cell, cell))) best = int(a);
        Hq& q = hqs[size_t(k)];
        hand({}, {k}, best), q.was = Hq::kNever, q.legs = q.ownLegs, q.leg = 0;
    }
    for (auto& [h, v] : home) hand(v, {}, h);
}
// Of these, who can: divisions by themselves, and corps that are in hand with all they have. A single division of a corps that has moved as one stays with it.
Campaign::Group Campaign::considerBack(const std::vector<int>& list) const {
    Group r;
    std::vector<uint8_t> in(units.size());
    for (int i : list) if (i >= 0 && size_t(i) < units.size() && movable(units[size_t(i)])) in[size_t(i)] = 1;
    for (size_t i = 0; i < units.size(); ++i) if (in[i]) {
        const int h = units[i].hq;
        if (homeOf(units[i]) >= 0) r.divisions.push_back(int(i));
        else if (h >= 0 && hqs[size_t(h)].was != Hq::kNever) {
            if (!entire(h, in)) continue;
            r.whole.push_back(int(i));
            if (std::find(r.corps.begin(), r.corps.end(), h) == r.corps.end()) r.corps.push_back(h);
        }
    }
    if (r.divisions.empty() && r.corps.empty()) r.answer = Answer::NotNow;
    return r;
}
int Campaign::sendBack(const std::vector<int>& list) {
    const Group r = considerBack(list);
    if (r) restore(r.corps, r.divisions);
    return int(r.divisions.size() + r.whole.size());
}

int Campaign::dissolve(int h) {
    if (h < 0 || size_t(h) >= hqs.size() || !hqs[size_t(h)].own || hqs[size_t(h)].nation != player) return 0;
    const std::string name = hqs[size_t(h)].name;
    const int cell = hqs[size_t(h)].cell;
    int n = 0;
    std::vector<int> corps, divisions;
    for (int i : under_[size_t(h)]) n += movable(units[size_t(i)]);
    for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h) corps.push_back(int(k));         // also one that has lost its last division
    for (size_t i = 0; i < units.size(); ++i) if (units[i].hq == h && !units[i].gone_()) divisions.push_back(int(i));
    restore(corps, divisions);
    // Whoever is still there has nowhere to go back to: the general staff finds him an army.
    for (Unit& u : units) if (u.origin == h) u.origin = -1;
    std::vector<int> rest;
    for (size_t i = 0; i < units.size(); ++i) if (units[i].hq == h) rest.push_back(int(i));
    if (!rest.empty()) hand(rest, {}, -1);
    for (Troop& t : troops) if (t.hq == h) t.hq = -1;
    rebuild(), emptied(h);
    say(Event::Note, player, cell, 1, name + " is dissolved", true).hq = h;
    return n;
}
}  // namespace campaign
