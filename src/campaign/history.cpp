// The timeline, and what happens when somebody leaves it: declarations of war, guarantees, the German-Soviet line.
#include "campaign.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>

namespace campaign {
constexpr int kFears = 300;                                      // States::alarm, tenths: whom one fears so much one lets in as little as the attacker. Ours


namespace {
std::string low(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool contains(const std::string& s, std::initializer_list<const char*> w) {
    for (auto* q : w) if (s.find(q) != std::string::npos) return true;
    return false;
}
// "Declares war on Germany at 17:00": the hour the text names, else the usual one.
int hourIn(const std::string& s, int usual) {
    const size_t p = s.find(" at ");
    int h = 0, m = 0;
    return p != std::string::npos && std::sscanf(s.c_str() + p, " at %d:%d", &h, &m) == 2 && h >= 0 && h < 24 ? h : usual;
}
constexpr int kGuards = 12, kNearby = 40;                       // squares: round the capital of a land that has declared no war; from the frontier of the other side
constexpr int kLeave = 10 * 24;                                 // hours Germany has to clear the land beyond the line. Invented
}  // namespace

// Conditions are plain words. What can be judged from this war is: whether the countries named are at war (with each other,
// when two are named) and whether one is not an enemy. The player's own choices never happen by themselves. The rest is taken
// as history had it.
void Campaign::bind() {
    if (bound.empty()) return;
    Nations there;                                              // who holds land in the south, by himself or by one that is bound to him
    for (int c : ground->landCells) if (ground->desert[size_t(c)]) there.add(owner[size_t(c)]);
    for (int n = 1; n < kFar && size_t(n) < bound.size(); ++n) if (bound[size_t(n)] & there) there.add(n);
    Nations east;                                               // and who on the further chart
    if (awake()) { const Seams& m = seams(); for (int k = kFar; k < kHolders; ++k) for (int l = 0; l < kHolders; ++l) if (m.count[size_t(l) * kHolders + size_t(k)]) { east.add(k); break; } }
    const Nations all = kept();
    std::vector<std::pair<uint8_t, uint8_t>> over;              // land, and with whom its power fights no more
    for (size_t n = 1; n < bound.size(); ++n) if (bound[n] && !nations[n].fallen) for (int k_ : bound[n]) {
        const auto k = size_t(k_);
        Nation &power = nations[n], &land = nations[k];
        Nations foes;
        for (size_t o = 1; o < size_t(here()); ++o) if (power.foes.has(o) && !all.has(o) && !land.friends.has(o)) {
            // One without land there comes by leave of an ally who has some, and is at war with the same: Germany, once Italy fights.
            const Nations& on = isCommand(uint8_t(k)) ? east : there;
            bool near = on.has(o);
            for (size_t a = 1; a < size_t(here()) && !near; ++a) near = nations[o].friends.has(a) && on.has(a) && power.foes.has(a);
            if (near) foes |= wards(uint8_t(o));
        }
        foes &= ~(land.friends | Nations{k});
        for (size_t o = 1; o < size_t(here()); ++o) if (land.foes.has(o) && !foes.has(o)) over.push_back({uint8_t(k), uint8_t(o)});
        for (size_t o = 1; o < size_t(here()); ++o) if (foes.has(o) && !land.foes.has(o)) {
            for (Nation* q : {&land, &nations[o]}) if (!q->foes) q->warSince = hour;
            for (size_t q : {k, o}) if (known[q].size() != units.size()) known[q].assign(units.size(), {});
            land.foes.add(o), nations[o].foes.add(k), nations[o].friends.drop(k), land.friends.drop(o);
            stocked(uint8_t(k));
            if (isCommand(uint8_t(k))) continue;                  // its power's own troops, and its staff leads them
            // Its own army has no part in it: it leaves the frontier to the power's troops and guards the capital and what lies round it.
            const int home_ = seat(uint8_t(k));
            for (Unit& u : units) if (u.nation == k && u.inField()) u.held = true;        // no staff of the war has a say in it
            for (Unit& u : units) if (u.nation == k && u.inField() && u.state == State::Ready && home_ >= 0 && ground->apart(u.cell, home_) > kGuards)
                if (std::any_of(ground->landCells.begin(), ground->landCells.end(), [&](int c) { return owner[size_t(c)] != k && (wards(uint8_t(o)).has(owner[size_t(c)])) && ground->apart(c, u.cell) <= kNearby; })) send(u, Mission::Withdraw, home_, 6);
        }
    }
    for (auto [k, o] : over) peace(k, o);
}
bool Campaign::meets(const Turn& t) const {
    std::string s = low(t.condition);
    if (t.choice) return t.choice > 0;
    if (contains(s, {"player's choice"})) return !playerDecides || t.nation != player;
    std::vector<uint8_t> who;
    for (int i = 1; i < here(); ++i) {
        std::string n = low(nations[size_t(i)].name);
        if (n.empty() || s.find(n) == std::string::npos) continue;
        if (s.find("no war with " + n) != std::string::npos) { if (enemies(t.nation, uint8_t(i))) return false; continue; }
        if (i != t.nation) who.push_back(uint8_t(i));
    }
    if (who.empty() || !contains(s, {"at war", "invaded", "attacks", "fighting"})) return true;
    if (who.size() == 1) return nations[who[0]].foes && !nations[who[0]].fallen;
    for (uint8_t a : who) for (uint8_t b : who) if (enemies(a, b) && !nations[a].fallen && !nations[b].fallen) return true;
    return false;
}

void Campaign::happen(size_t index) {
    Turn t = timeline[index];                                   // a copy: answers to it lengthen the list
    timeline[index].done = 1;
    Nation& a = nations[t.nation];
    // What the notes tell of a country at war (a capital that falls, an army that gives up) is for this war to decide.
    if (t.what == Turn::Note && a.foes && t.choice <= 0) return;
    const bool war_ = (t.what == Turn::War || t.what == Turn::Enter) && t.against;
    if (war_ && enemies(t.nation, t.against)) return;           // already so
    const Beyond* small = war_ && t.nation != player && t.against != player ? beyondOf(t.against) : nullptr;         // that somebody is at war with Manchukuo too is no news
    say(war_ ? Event::War : Event::Note, t.nation, -1, small && small->kind == "puppet" ? 0 : war_ ? (leader(t.nation) || (t.nation >= kFar && t.against >= kFar) ? 2 : 3) : 1, a.name + ": " + t.text, contains(low(t.text), {"hidden", "secret", "without announcement"})).other = t.against;
    if (!war_) return;
    Nation& b = nations[t.against];
    const bool busy = bool(b.foes);                                  // at war with somebody else before this
    for (Nation* n : {&a, &b}) {
        if (!n->foes) n->warSince = hour;
        auto& k = known[size_t(n - nations.data())];
        if (k.size() != units.size()) k.assign(units.size(), {});
    }
    a.foes.add(t.against), b.foes.add(t.nation);
    a.friends.drop(t.against), b.friends.drop(t.nation);
    bind();
    // Its files are what it has: whoever has kept none asks its attachés on the last day.
    for (auto [me, it] : {std::pair{t.nation, t.against}, {t.against, t.nation}}) {
        if (!reports ? me != player : std::none_of(units.begin(), units.end(), [&, me = me, it = it](const Unit& u) { return u.nation == it && known[me][size_t(&u - units.data())].cell >= 0; })) peacetime(me, it);
        else for (size_t i = 0; i < units.size(); ++i) if (Report& r = known[me][i]; units[i].nation == it && r.cell >= 0) r.hour = hour, r.flags = uint8_t(r.flags & ~Report::Old);
    }
    if (t.nation == soviet_ && pactHour < 0) {
        bool line = false;                                      // the line was agreed about this country
        for (int c : ground->landCells) line |= ground->pact[size_t(c)] && law[size_t(c)] == t.against;
        if (line) pactHour = hour;
    }
    stand();
    rebuild();
    outbreak(t.nation, t.against, t.what == Turn::Enter);
    if (cabinets) {
        // Whoever had given the victim his word and fights the same enemy is from now on its ally, and may stand on its land.
        for (int n : at_war_) if (n != t.nation && n != t.against) for (auto [him, foe] : {std::pair{t.against, t.nation}, {t.nation, t.against}}) if (enemies(uint8_t(n), foe) && !enemies(uint8_t(n), him) && !friends(uint8_t(n), him))
            if (const int p = cabinets.power[n], q = cabinets.power[him]; p >= 0 && q >= 0 && cabinets.states.stands(p, q, cabinets.power[foe])) nations[size_t(n)].friends.add(him), nations[him].friends.add(n);
        // And whoever is attacked without such a word takes the help of those who fight the same enemy already, unless it fears them as well.
        if (t.what == Turn::Enter && !busy) if (const int q = cabinets.power[t.against], by = cabinets.power[t.nation]; q >= 0 && by >= 0 && (t.against == player || cabinets.states.resists(q, by)))
            for (int n : at_war_) if (n != t.against && enemies(uint8_t(n), t.nation) && !enemies(uint8_t(n), t.against) && !friends(uint8_t(n), t.against) && !nations[size_t(n)].fallen) if (const int p = cabinets.power[n]; p >= 0 && cabinets.states.alarm(q, p) < kFears) nations[size_t(n)].friends.add(t.against), nations[t.against].friends.add(n);
        // Its small partners do not count: the others judge the one who leads the attack.
        bool partner = false;
        for (int n : at_war_) partner |= friends(t.nation, uint8_t(n)) && n != t.nation && enemies(uint8_t(n), t.against) && nations[size_t(n)].start > a.start;
        if (t.what == Turn::Enter && !partner) {
            const int by = cabinets.power[t.nation], him = cabinets.power[t.against];
            // Some do not take up arms at all, as Denmark did not: then nobody is shot, and the other marches in.
            if (by >= 0 && him >= 0 && t.against != player && !busy && !cabinets.states.resists(him, by)) stops(t.against, true, false, nations[t.against].name + ": gives way within hours, and its army stays in barracks");
            cabinets.states.attacked(by, him);
        }
        rebuild();
        return;
    }
    // Those who had given their word to the one attacked.
    if (t.what == Turn::Enter) for (auto& g : answers) {
        if (g.victim != t.against || (g.by && g.by != t.nation) || g.nation == t.nation || enemies(g.nation, t.nation) || friends(g.nation, t.nation)) continue;
        bool planned = false;                                   // history has its own line for this
        for (auto& o : timeline) planned |= !o.done && o.nation == g.nation && o.against == t.nation && (o.what == Turn::War || o.what == Turn::Enter) && o.hour <= hour + 15 * 24;
        if (planned) continue;
        // Its word is given against the one who leads the attack; a small partner of his is not declared war on for himself.
        // And whoever is at war already with an enemy as strong as himself does not take on a second great power for a third country: he protests.
        bool partner = false, busy = false;
        const Nation& me = nations[g.nation];
        for (int n : at_war_) {
            partner |= friends(t.nation, uint8_t(n)) && n != t.nation && enemies(uint8_t(n), t.against) && nations[size_t(n)].start > a.start;
            busy |= enemies(g.nation, uint8_t(n)) && !nations[size_t(n)].fallen && nations[size_t(n)].start >= me.start;
        }
        if (partner) continue;
        const bool fights = g.war && !(busy && a.start >= me.start);
        Turn r;
        if (!fights) r.choice = 1;                               // its own words: to be heard also when it is at war
        r.hour = hour + g.days * 24 - (fights ? 11 : 4), r.nation = g.nation, r.against = t.nation, r.what = fights ? Turn::War : Turn::Note;
        r.text = !fights && g.war ? "Protests against the attack on " + b.name + ", but has no troops to spare for a second war" : g.text.empty() ? "Declares war on " + a.name : g.text;
        timeline.push_back(r);
    }
}

void Campaign::history() {
    for (size_t i = 0; i < timeline.size(); ++i) {
        Turn& t = timeline[i];
        if (t.done) continue;
        // The war begins before dawn; notes were delivered later in the day.
        int due = t.hour + (t.what == Turn::War ? hourIn(t.text, 11) : 4);
        bool early = false;
        if (hour < due && t.what == Turn::Enter && t.against && contains(low(t.fallback), {"at once", "early", "collapse", "falls"}) && t.hour - hour < 40 * 24) {
            int64_t left = 0;                                   // the victim is already beaten
            for (auto& u : units) if (u.nation == t.against && !u.gone_()) left += u.men;
            early = nations[t.against].foes && nations[t.against].start > 0 && left * 100 < int64_t(nations[t.against].start) * 35;
            // Or its capital has been lost for two days.
            for (auto& q : ground->cities) if (q.capital && q.country == t.against && enemies(q.country, owner[size_t(q.cell)]))
                for (auto& e : events) early |= e.what == Event::TownFalls && e.cell == q.cell && e.hour <= hour - 48 && e.nation != q.country;
        }
        if (hour < due && !early) continue;
        if ((t.what == Turn::War || t.what == Turn::Enter) && !early && !meets(t)) {
            t.done = 2;
            if (cabinets && t.against && t.nation == player && cabinets.power[t.nation] >= 0 && cabinets.power[t.against] >= 0) cabinets.states.refused(cabinets.power[t.nation], cabinets.power[t.against]);
            if (low(t.condition).find("player's choice") == std::string::npos) say(Event::Note, t.nation, -1, 2, nations[t.nation].name + (t.choice < 0 ? " does not: " : " does not act, for the condition does not hold: ") + t.text);
            continue;
        }
        happen(i);
    }
    if (cabinets && hour % 24 == 6) grow(), govern();
    pact();
}

// Germany and the Soviet Union had agreed on a line. When the Soviet Union has marched, German staffs take their troops back
// behind it and the land goes over as Soviet troops come up. Divisions the player holds stay where he keeps them; after ten
// days the Soviet Union takes that for a breach of the pact, and it is war if it feels strong enough on the spot.
void Campaign::pact() {
    if (pactHour < 0 || !soviet_ || nations[soviet_].fallen) return;
    const Ground& g = *ground;
    uint8_t other = 0;                                          // the other party: whoever fights the same enemy and is not one
    for (int n : at_war_) if (n != soviet_ && (nations[size_t(n)].foes & nations[soviet_].foes) && !enemies(uint8_t(n), soviet_) && !friends(uint8_t(n), soviet_) && (!other || nations[size_t(n)].start > nations[other].start)) other = uint8_t(n);
    if (!other || enemies(other, soviet_)) return;
    if (hour % 6 == 0) {
        int left = 0, near = 0, where = -1;
        for (size_t i = 0; i < units.size(); ++i) {
            Unit& u = units[i];
            if (!u.inField() || u.state == State::Mobilising || u.state == State::Away || !friends(other, u.nation) || !g.pact[size_t(u.cell)]) continue;
            if (u.held) { ++left, where = u.cell; continue; }
            if (u.detached > hour && u.mission == Mission::Withdraw) continue;
            int back = -1;                                      // the nearest square behind it that is not full, counting those on their way
            for (int r = 1; r < 40 && back < 0; ++r) for (int d = 0; d < 8 && back < 0; ++d) {
                int x = g.x(u.cell) + kDx[d] * r, y = g.y(u.cell) + kDy[d] * r;
                if (x < 0 || y < 0 || x >= g.w || y >= g.h) continue;
                if (int c = y * g.w + x; g.land[size_t(c)] && !g.pact[size_t(c)] && friends(other, owner[size_t(c)]) && std::count_if(units.begin(), units.end(), [&](const Unit& o) { return o.nextTarget == c || (o.target == c && !o.gone_()); }) < 3) back = c;
            }
            if (back >= 0) u.detached = hour + 24 * 12, u.assault = -1, send(u, Mission::Withdraw, back, nations[u.nation].planHours);
        }
        if (left && (hour - pactHour) / 24 == 1 && hour % 24 == 0) {
            auto& e = say(Event::Demand, soviet_, where, 3, "The Soviet Union demands that German troops leave the land beyond the agreed line by " + dateOf((pactHour + kLeave) / 24));
            e.other = other;
        }
        if (left && hour >= pactHour + kLeave && hour % 24 == 0) {
            float ours = 0, theirs = 0;
            for (auto& u : units) if (u.inField() && u.cell >= 0 && g.apart(u.cell, where) <= 12) { if (u.nation == soviet_) theirs += power(u, true); else if (friends(other, u.nation)) ours += power(u, false); }
            near = int(theirs);
            if (near > 0 && theirs > 1.5f * ours) {
                Turn t;
                t.hour = hour - 24, t.nation = soviet_, t.against = other, t.what = Turn::Enter, t.choice = 1, t.text = "Calls the German troops beyond the line a breach of the pact, and attacks";
                timeline.push_back(t);
                return;
            }
            if ((hour - pactHour) / 24 % 7 == 3) say(Event::Demand, soviet_, where, 2, "The Soviet Union protests: German troops are still beyond the line").other = other;
        }
    }
    // The land goes over where Soviet troops are within a day's march and no others stand on it.
    if (hour % 3 != 2) return;
    std::vector<int> over;
    for (int c : g.landCells) if (g.pact[size_t(c)] && friends(other, owner[size_t(c)]) && at(c).empty()) {
        bool near = false, held_ = false;
        for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) {
            int qx = g.x(c) + x, qy = g.y(c) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            for (int j : at(qy * g.w + qx)) { const Unit& u = units[size_t(j)]; near |= u.nation == soviet_; held_ |= friends(other, u.nation) && std::max(std::abs(x), std::abs(y)) <= 1; }
        }
        if ((near && !held_) || hour > pactHour + kLeave + 24 * 5) if (!held_) over.push_back(c);
    }
    for (int c : over) take(c, soviet_);
}
}  // namespace campaign
