// Land under foreign troops, on this map: who holds how much of whom, how many divisions stand there, the lines that are blown up behind his front, and the day on which a land is free again. How the
// resistance grows is src/peace/hold.cpp. And governments that go on from abroad. docs/peace.md, sections 3 and 4
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr states::Bits bit(int p) { return p < 0 ? 0 : states::Bits(1) << p; }
constexpr int kCut = 270, kWhere = 271, kStore = 272;           // which throws are whose: Campaign::unit
}  // namespace

const peace::Hold* Campaign::holdOf(uint8_t land, uint8_t by) const {
    const int p = cabinets.power[land], o = by ? cabinets.power[by] : -1;
    for (auto& h : affairs.holds) if (h.of == p && (!by || h.by == o)) return &h;
    return nullptr;
}
const peace::Exile* Campaign::exileOf(uint8_t n) const { for (auto& e : affairs.exiles) if (e.power == cabinets.power[n]) return &e; return nullptr; }

// Once a day, at five in the morning: before the governments meet.
void Campaign::holds() {
    const Ground& g = *ground;
    const Cabinets& k = cabinets;
    const int today = hour / 24, n_ = int(k.nation.size());
    // Of each country the squares, and who has them; towns weigh by their people, the open land the rest.
    std::vector<int32_t> land(kNations), has(size_t(kNations) * kNations), people(kNations);
    for (int c : g.landCells) { const uint8_t n = law[size_t(c)]; ++land[n]; if (owner[size_t(c)] != n) ++has[size_t(n) * kNations + owner[size_t(c)]]; }
    for (size_t a = 1; a < affairs.land.size(); ++a) if (affairs.land[a] >= 0) {
        uint8_t n = !holders.empty() && holders[a] != kAsBegun ? holders[a] : uint8_t(0);
        if (!n) for (int c : g.landCells) if (g.area[size_t(c)] == a) { n = law[size_t(c)]; break; }
        people[n] += affairs.data->lands[size_t(affairs.land[a])].people;
    }
    std::vector<peace::Hold> now;
    for (int p = 0; p < n_; ++p) if (const uint8_t n = k.nation[size_t(p)]; n && land[n]) for (int q = 0; q < n_; ++q) if (const uint8_t o = k.nation[size_t(q)]; o && o != n) {
        const int held = has[size_t(n) * kNations + o];
        if (!held || friends(n, o) || (!splits.empty() && otherHalf(n) == o)) continue;          // the other half of its own country is no foreign army
        const int part = held * 1000 / land[n];
        const peace::Hold* was = holdOf(n, o);
        if (part < (was ? 20 : nations[n].fallen ? 40 : 200) || held < 12) continue;
        peace::Hold h;
        if (was) h = *was;
        else {
            // His own offices where nobody fought, or where an armistice leaves the country a government; a commissioner where he wants the land for himself; else the army governs.
            bool wants = false;
            for (auto& w : affairs.data->wants) wants |= w.by == q && w.of == p && w.kind == peace::Want::Whole && w.size >= 35 && k.states.holds(w.needs);
            h.by = int8_t(q), h.of = int8_t(p), h.since = today;
            h.rule = truce(n) || (nations[n].fallen && nations[n].dead < 2000) ? peace::Hold::Offices : wants ? peace::Hold::Commissioner : peace::Hold::Army;
        }
        peace::Around a;
        a.people = int32_t(int64_t(people[n]) * held / land[n]);
        // How near those are who fight him, by the towns of that land; and how strong.
        int64_t his = 0, theirs = 0;
        std::vector<int> towns;
        for (auto& t : g.cities) if (law[size_t(t.cell)] == n && owner[size_t(t.cell)] == o) towns.push_back(t.cell);
        if (towns.empty()) for (int c : g.landCells) if (law[size_t(c)] == n && owner[size_t(c)] == o) { towns.push_back(c); break; }
        for (auto& u : units) if (!u.gone_() && u.inField() && u.men > 0) {
            if (u.nation == o || friends(o, u.nation)) {
                his += u.men;
                if (law[size_t(u.cell)] == n && owner[size_t(u.cell)] != n && u.state != State::Mobilising) { bool line = false; for (int d = 0; d < 8 && !line; ++d) for (int far = g.step(u.cell, d), s = 0; far >= 0 && s < 4; far = g.step(far, d), ++s) line |= g.land[size_t(far)] && enemies(o, owner[size_t(far)]) && !nations[owner[size_t(far)]].fallen; if (!line) a.there = int16_t(std::min<int>(30000, a.there + u.men * 10 / 15000)); }
            } else if (enemies(o, u.nation) && !nations[u.nation].fallen) {
                theirs += u.men;
                for (int c : towns) a.front = std::min(a.front, int32_t(g.metres(c, u.cell) / 1000));
            }
        }
        if (theirs) a.odds = int16_t(std::clamp<int64_t>(theirs >= his ? (theirs * 100 / std::max<int64_t>(1, his)) - 100 : 100 - his * 100 / theirs, -300, 300));
        a.voice = exileOf(n) != nullptr;
        const std::string before = peace::mood(h);
        peace::day(h, a, *affairs.data, today);
        const bool ours = o == player || n == player || friends(player, n);
        // A line blown up in the night, and those who guarded it.
        if (unit(p * 32 + q, kCut) * 1e6f < float(peace::blows(h))) {
            std::vector<int> lines;
            for (int c : g.landCells) if (law[size_t(c)] == n && owner[size_t(c)] == o && g.rail[size_t(c)] && track[size_t(c)] >= 100) lines.push_back(c);
            if (!lines.empty()) {
                const int c = lines[size_t(unit(p * 32 + q, kWhere) * float(lines.size())) % lines.size()];
                track[size_t(c)] = uint8_t(20 + 40 * unit(p * 32 + q, kStore));
                const int lost = 2 + int(float(h.anger) / 1000 * 40 * unit(p * 32 + q, kStore, 1));
                ++h.cuts, h.lost += lost, nations[o].dead += lost;
                if (ours && (h.cuts == 1 || h.cuts % 10 == 0)) say(Event::Note, o, c, 1, "The railway " + (g.city[size_t(c)] >= 0 ? "at " + townAt(c) : beside(c)) + " is blown up in the night").other = n;
            }
        }
        if (was && ours && before != peace::mood(h)) {
            const std::string the = k.states.The(p);
            const bool worse = h.anger > was->anger || h.order < was->order;
            say(Event::Note, o, -1, 2, the + " is " + peace::mood(h) + (worse ? ". There are " + std::to_string(h.there / 10) + " divisions to hold it, and it would take " + std::to_string(h.need / 10 + 1) : std::string(" again"))).other = n;
        }
        if (o == player && !h.asked && today - h.since >= kAskHold + 14) h.asked = true;            // he has let the paper lie: it stays as it is
        now.push_back(h);
    }
    // Who is free again: those that were held yesterday and stand in their own hands, or a friend's.
    for (auto& h : affairs.holds) if (std::none_of(now.begin(), now.end(), [&](auto& x) { return x.of == h.of && x.by == h.by; })) {
        const uint8_t n = k.nation[size_t(h.of)], o = k.nation[size_t(h.by)];
        if (!n || !o || today - h.since < 20) continue;
        int own = 0;
        for (int c : g.landCells) if (law[size_t(c)] == n) own += owner[size_t(c)] == n || friends(n, owner[size_t(c)]);
        if (!land[n] || own * 10 < land[n] * 6) continue;       // it only has another master
        const peace::Exile* away = exileOf(n);
        affairs.freed.push_back({n, o, away && away->host >= 0 ? k.nation[size_t(away->host)] : uint8_t(0), h.since, today});
        say(Event::Freed, n, seat(n), 3, k.states.The(h.of) + " is free, after " + std::to_string(today - h.since) + " days").other = o;
        for (auto& e : affairs.exiles) if (e.power == h.of && nations[n].fallen) { nations[n].fallen = false; break; }         // its government goes home, and who served abroad stands under it again
    }
    std::erase_if(affairs.exiles, [&](auto& e) { return !nations[k.nation[size_t(e.power)]].fallen; });
    affairs.holds = std::move(now);
}

bool Campaign::administer(uint8_t land, peace::Hold::Rule r) {
    const int p = cabinets.power[land], me = player ? cabinets.power[player] : -1;
    for (auto& h : affairs.holds) if (h.of == p && h.by == me && h.rule != r) {
        h.rule = r, h.asked = true;
        static const char* const done[] = {"The army governs in ", "A civil commissioner governs in ", "Its own offices go on, watched by us, in ", "A government of our choice sits in "};
        say(Event::Note, player, -1, 1, done[int(r)] + cabinets.states.the(p)).other = land;
        return true;
    }
    return false;
}

// Divisions to hold a land down, out of those that stand at no front: the least fit for the field first, to its largest towns. How many went.
int Campaign::garrison(uint8_t land, int divisions, uint8_t by) {
    std::vector<int> who, towns;
    const Ground& g = *ground;
    for (size_t i = 0; i < g.cities.size(); ++i) if (law[size_t(g.cities[i].cell)] == land && friends(by, owner[size_t(g.cities[i].cell)]) && !hostileNear(g.cities[i].cell, by)) towns.push_back(int(i));
    std::stable_sort(towns.begin(), towns.end(), [&](int a, int b) { return g.cities[size_t(a)].people > g.cities[size_t(b)].people; });
    if (towns.empty() || divisions <= 0) return 0;
    const uint64_t foes = nations[by].foes;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        const Type& t = types[size_t(u.type)];
        if (u.nation != by || u.gone_() || !u.inField() || u.state != State::Ready || u.train != Rail::None || u.assault >= 0 || u.men < 6000 || t.kind == Type::Fortress || t.kind == Type::Panzer || t.kind == Type::Motor || t.local || (by == player && (u.held || u.post >= 0))) continue;
        if (law[size_t(u.cell)] == land && owner[size_t(u.cell)] != land) continue;             // it is there
        bool line = false;                                      // two days' march from any enemy
        for (auto& f : units) if (!line && f.cell >= 0 && !f.gone_() && (foes >> f.nation & 1) && !nations[f.nation].fallen) line = g.apart(u.cell, f.cell) <= 9;
        if (!line) who.push_back(int(i));
    }
    std::stable_sort(who.begin(), who.end(), [&](int a, int b) { return units[size_t(a)].experience < units[size_t(b)].experience; });
    int sent = 0;
    for (int i : who) {
        if (sent >= divisions) break;
        const int to = room(g.cities[size_t(towns[size_t(sent) % std::min<size_t>(towns.size(), 12)])].cell, by);
        if (to < 0) continue;
        if (!entrain(i, to)) { if (!g.byLand(units[size_t(i)].cell, to)) continue; Unit& u = units[size_t(i)]; u.mission = Mission::Hold, u.target = to, u.path.clear(); }
        units[size_t(i)].detached = hour + 24 * 45, ++sent;
    }
    return sent;
}
// Governments led by the computer keep in each land what they need there, if they can spare it: once a week.
void Campaign::guardLands() {
    for (auto& h : affairs.holds) {
        const uint8_t by = cabinets.nation[size_t(h.by)], of = cabinets.nation[size_t(h.of)];
        if (by == player || (hour / 24 + h.of) % 7) continue;
        if (const int lack = h.need - h.there; lack >= 10) garrison(of, std::min(3, lack / 10), by);
    }
}

// A division that no calendar knows: infantry of its own kind, half its guns, green. How many men it has; 0: there is no room, or nobody it could be made after.
int Campaign::raise(uint8_t n, const std::string& name, const std::string& mark, int men, int cell) {
    int like = -1;
    for (size_t u = 0; u < units.size() && like < 0; ++u) if (const Type& t = types[size_t(units[u].type)]; units[u].nation == n && t.kind == Type::Infantry && !t.local && t.men >= 6000) like = int(u);
    if (like < 0 || cell < 0 || men < 6000) return 0;
    const Type& t = types[size_t(units[size_t(like)].type)];
    Unit u;
    u.id = units[size_t(like)].id + mark, u.name = name, u.nation = n, u.type = units[size_t(like)].type, u.start = t.men, u.men = std::min(men, t.men), u.guns = int16_t(t.guns / 2);
    u.cell = u.target = cell, u.hq = -1, u.state = State::Ready, u.mission = Mission::Hold, u.ready = hour, u.experience = 450;
    nations[n].start += u.men;
    units.push_back(u);
    for (auto& q : known) if (!q.empty()) q.resize(units.size());
    rebuild();
    return u.men;
}

// ---- From abroad -------------------------------------------------------------------------------------------------------------------------------
// The army has laid down its arms, but not all have: the government goes where a friend still fights, if it had fought itself and there is a way out.
uint8_t Campaign::unionOf(uint8_t n) const {
    const int p = cabinets.power[n];
    if (affairs && p >= 0) for (auto& u : affairs.data->unions) if ((u.a == p || u.b == p) && cabinets.states.holds(u.needs)) return cabinets.nation[size_t(u.a == p ? u.b : u.a)];
    return 0;
}
uint8_t Campaign::shelter(uint8_t n) const {
    if (const uint8_t o = unionOf(n); o && !nations[o].fallen) return o;
    uint8_t host = 0;
    const int p = cabinets.power[n];
    for (size_t o = 1; o < nations.size(); ++o) if (o != n && cabinets.power[o] >= 0 && !nations[o].fallen && (nations[o].foes & nations[n].foes) && (friends(n, uint8_t(o)) || cabinets.states.pledged(cabinets.power[o], p, -1) >= 12))
    {
        // The strongest; one that no army of theirs can walk to counts double, one that is being overrun itself nothing if there is another.
        auto worth = [&](size_t x) { const auto& v = cabinets.states.view(); const auto& me = v.side[cabinets.power[x]]; bool far = true; for (size_t e = 0; e < cabinets.nation.size(); ++e) if (cabinets.nation[e] && enemies(uint8_t(x), cabinets.nation[e]) && !nations[cabinets.nation[e]].fallen) far &= !(v.near[cabinets.power[x]] >> e & 1); return int64_t(nations[x].start) * (far ? 2 : 1) / (me.land >= 50 || me.lost >= 200 ? 100 : 1); };
        if (!host || worth(o) > worth(host)) host = uint8_t(o);
    }
    return host;
}
bool Campaign::goOverseas() {
    if (!player || affairs.table.state != peace::Table::Open || !shelter(player)) return false;
    goAbroad(player, true);
    if (!exileOf(player)) return false;
    affairs.table.state = peace::Table::Broken;
    stops(player, false, false, nations[player].name + ": lays down its arms at home, and fights on from overseas");
    return true;
}
void Campaign::goAbroad(uint8_t n, bool lawful) {
    const Cabinets& k = cabinets;
    const int p = k.power[n];
    if (p < 0 || !affairs || exileOf(n) || (!lawful && unionOf(n))) return;
    const uint8_t host = shelter(n);
    if (!host || nations[n].dead < 500) return;
    // Out over a coast, or over the border of somebody who lets them pass.
    bool way = false;
    for (int c : ground->landCells) if (law[size_t(c)] == n) for (int d = 0; d < 8 && !way; ++d) if (const int o = ground->step(c, d); o >= 0) way = !ground->land[size_t(o)] || (law[size_t(o)] != n && !enemies(n, owner[size_t(o)]));
    if (!way) return;
    peace::Exile e;
    e.power = int8_t(p), e.host = int8_t(k.power[host]), e.since = hour / 24, e.lawful = lawful;
    e.men = int32_t(std::min<int64_t>(80000, int64_t(nations[n].start) * (lawful ? 6 : 1) / 100));             // as many as in time come after it: of a million Poles some 80,000 were in France by June 1940, half of them from the mines there. Ours
    if (lawful) for (auto& q : sea.ships) if (q.nation == n && !q.gone()) e.ships += q.tons / 1000;            // beside a government that has signed the fleet lies where the armistice has it
    affairs.exiles.push_back(e);
    nations[n].friends |= 1ull << host, nations[host].friends |= 1ull << n;
    say(lawful ? Event::Exile : Event::Note, n, seat(host), lawful ? 3 : 2, lawful && unionOf(n) == host ? "The ministers of " + k.states.the(p) + " go to " + city(host) + ", where one government sits for both countries" : lawful ? "The government of " + k.states.the(p) + " goes to " + city(host) + " and fights on from there" : "Some of the officers of " + k.states.the(p) + " do not accept the armistice and go to " + city(host)).other = host;
}
// Once a day: whose host has fallen moves on, and every quarter those who have come form a division, armed by the host.
void Campaign::abroad() {
    const Cabinets& k = cabinets;
    for (size_t i = 0; i < affairs.exiles.size();) {
        peace::Exile& e = affairs.exiles[i];
        const uint8_t n = k.nation[size_t(e.power)];
        uint8_t host = e.host >= 0 ? k.nation[size_t(e.host)] : uint8_t(0);
        if (!host || nations[host].fallen) {
            host = 0;
            for (size_t o = 1; o < nations.size(); ++o) if (o != n && k.power[o] >= 0 && !nations[o].fallen && (nations[o].foes & nations[n].foes) && (!host || nations[o].start > nations[host].start)) host = uint8_t(o);
            if (!host) { say(Event::Note, n, -1, 2, "Nobody is left who would shelter the government of " + k.states.the(e.power)); affairs.exiles.erase(affairs.exiles.begin() + long(i)); continue; }
            e.host = int8_t(k.power[host]), e.men = e.men * 2 / 3;
            nations[n].friends |= 1ull << host, nations[host].friends |= 1ull << n;
            say(Event::Note, n, seat(host), 2, "The government of " + k.states.the(e.power) + " moves on to " + city(host)).other = host;
        }
        // Where the calendar of the orders of battle has its divisions abroad, those come by it (changes.cpp); for all others the men are here.
        const int age = hour / 24 - e.since;
        const bool known_ = std::any_of(later.begin(), later.end(), [&](auto& u) { return u.nation == n; });
        if (!known_ && e.lawful && e.men >= 9000 && age >= 90 && age % 90 == e.power % 90) {
            const int at_ = seat(host) >= 0 ? room(seat(host), host) : -1;
            const std::string name = std::string(e.raised == 0 ? "1st" : e.raised == 1 ? "2nd" : e.raised == 2 ? "3rd" : std::to_string(e.raised + 1) + "th") + " Division in exile";
            if (const int men = raise(n, name, "-exile" + std::to_string(e.raised + 1), e.men, at_)) {
                e.men -= men, ++e.raised;
                say(Event::Arrives, n, at_, 1, name + " of " + k.states.the(e.power) + " is formed near " + city(host), false).other = host;
                rebuild();
            }
        }
        ++i;
    }
}
}  // namespace campaign
