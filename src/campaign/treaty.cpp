// How wars end on this map: who sits at the table and how each of them stands, and what was signed carried out: land, armies, garrisons, who governs. What an article is worth to whom, and who signs,
// is src/peace; who asks for terms, src/states. docs/peace.md
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
namespace {
constexpr states::Bits bit(int p) { return p < 0 ? 0 : states::Bits(1) << p; }
// Tenths of points, a hundred for twice as strong.
int odds(int64_t mine, int64_t his) {
    if (mine <= 0) return -300;
    if (his <= 0) return 300;
    int s = 0;
    const bool more = mine >= his;
    int64_t a = more ? mine : his, b = more ? his : mine;
    while (a >= 2 * b && s < 300) s += 100, b *= 2;
    s = std::min<int>(300, s + int((a - b) * 100 / b));         // between two doublings by a straight line
    return more ? s : -s;
}
}  // namespace

int Campaign::powerOf(uint8_t n) const {
    if (!n) return -1;
    if (cabinets.power[n] >= 0) return cabinets.power[n];
    if (affairs) for (auto& l : affairs.data->lands) if (l.of >= 0 && l.name == nations[n].name) return l.of;
    return -1;
}
const peace::Treaty* Campaign::truce(uint8_t n) const {
    if (affairs.treaties.empty()) return nullptr;
    const int p = cabinets.power[n];
    for (size_t i = affairs.treaties.size(); i--;) if (const auto& t = affairs.treaties[i]; t.over < 0 && t.armistice && (t.second & bit(p)) && nations[n].fallen) return &t;
    return nullptr;
}

// Whoever is much smaller goes the way of the one he follows: Slovakia Germany's. Not one with a fleet and lands overseas, however few divisions it has: London fights on without Paris.
static bool follows(const Campaign& c, uint8_t small, uint8_t great) {
    const int p = c.cabinets.power[small];
    return c.nations[small].start * 5 < c.nations[great].start && !(p >= 0 && (c.cabinets.states.view().overseas & bit(p)));
}
peace::View Campaign::tableView(uint8_t loser, uint8_t victor) const {
    peace::View v;
    const Cabinets& k = cabinets;
    if (!affairs || !k || k.power[loser] < 0 || k.power[victor] < 0) return v;
    v.day = hour / 24;
    states::States s = k.states;
    const states::View w = view();
    s.show(w);
    // Everybody who fights the one that asks sits across the table. Beside him sit his friends, but only when none of them fights on: else it is an armistice for him alone.
    std::vector<std::pair<uint8_t, uint8_t>> who;               // country, side: 0 whoever is winning
    std::vector<uint8_t> small;
    for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]; n && n != loser) {
        if (enemies(n, loser) && !nations[n].fallen) who.push_back({n, 0});
        else if (friends(loser, n) && !nations[n].fallen) for (size_t o = 1; o < nations.size(); ++o) if (enemies(n, uint8_t(o)) && enemies(loser, uint8_t(o)) && !nations[o].fallen) {
            if (follows(*this, n, loser)) small.push_back(n); else v.armistice = true;
            break;
        }
    }
    who.push_back({loser, 1});
    if (!v.armistice) for (uint8_t n : small) who.push_back({n, 1});
    // The beaten sit with those they fought beside: but not one whose cause is fought for elsewhere by a friend who does not sit here (Poland at a table of Moscow and Helsinki, while London fights on).
    const std::vector<std::pair<uint8_t, uint8_t>> first = who;
    if (!v.armistice) for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]; n && n != loser && nations[n].fallen && !truce(n) && std::none_of(who.begin(), who.end(), [&](auto& x) { return x.first == n; })) {
        bool elsewhere = false;
        int side = -1;
        for (size_t o = 1; o < nations.size(); ++o) if (friends(n, uint8_t(o)) && o != n && !nations[o].fallen && (nations[o].foes & nations[n].foes) && std::none_of(first.begin(), first.end(), [&](auto& x) { return x.first == o; })) elsewhere = true;
        for (auto [o, x] : first) if (side < 0 && friends(n, o)) for (auto [e, y] : first) if (y != x && enemies(n, e)) { side = x; break; }
        if (!elsewhere && side >= 0) who.push_back({n, uint8_t(side)});
    }
    int64_t force[2] = {}, tons[kNations] = {};
    for (auto& q : sea.ships) if (!q.gone()) tons[q.nation] += q.tons;
    for (auto [n, side] : who) if (!nations[n].fallen) force[side] += w.side[k.power[n]].day30;
    for (auto [n, side] : who) {
        const int p = k.power[n];
        const states::Side& me = w.side[p];
        const Nation& a = nations[n];
        peace::Party q;
        q.power = int8_t(p), q.side = side, q.fallen = a.fallen, q.capital = me.capital;
        int whole = 0, held = 0, taken = 0, theirs = 0;
        for (int c : ground->landCells) {
            const uint8_t of = law[size_t(c)], by = owner[size_t(c)];
            if (of == n) ++whole, held += by != n;
            for (auto [o, x] : who) if (x != side && o == of) ++theirs, taken += by == n;
        }
        q.land = int16_t(whole ? held * 1000 / whole : 1000), q.taken = int16_t(theirs ? taken * 1000 / theirs : 0);
        q.exile = a.fallen && exileOf(n) != nullptr;
        q.lost = int16_t(std::clamp<int64_t>((int64_t(a.dead) + a.prisoners + a.interned + a.scattered) * 1000 / std::max(1, a.start), 0, 1000));
        q.captive = int16_t(std::clamp<int64_t>(int64_t(a.prisoners) * 1000 / std::max(1, a.start), 0, 1000));
        q.strength = a.fallen ? 0 : me.day30, q.before = std::max(me.day30, a.start / 1500);
        q.days = int16_t(a.warSince >= 0 ? std::min(30000, (hour - a.warSince) / 24) : 0);
        q.odds = int16_t(odds(force[side], force[1 - side]));
        q.ships = int16_t(std::min<int64_t>(100, tons[n] / 12000));
        int foe = -1;                                           // the strongest across the table
        for (auto [o, x] : who) if (x != side && !nations[o].fallen && (foe < 0 || w.side[k.power[o]].day30 > w.side[foe].day30)) foe = k.power[o];
        const int worn = s.worn(p);
        const int firm = foe >= 0 ? s.endures(p, foe).firm() - worn : 750;
        q.firm = int16_t(a.fallen ? 0 : std::clamp(!q.land && me.capital ? std::max(750 - worn / 2, firm) : firm, 0, 1500));
        for (size_t o = 1; o < nations.size(); ++o) if (enemies(n, uint8_t(o)) && !nations[o].fallen && k.power[o] >= 0 && std::none_of(who.begin(), who.end(), [&](auto& x) { return x.first == o; }) && (q.rival < 0 || (!(w.near[p] & bit(k.power[o])) && !q.sea) || (w.side[k.power[o]].day30 > w.side[q.rival].day30 && q.sea == !(w.near[p] & bit(k.power[o]))))) q.rival = k.power[o], q.busy = true, q.sea = !(w.near[p] & bit(q.rival));       // one that it cannot reach by land before all others
        for (size_t o = 0; o < k.nation.size(); ++o) if (int(o) != p) { q.fears[o] = int16_t(s.alarm(p, int(o))); if (s.pledged(p, int(o), -1) >= 12 || s.pledged(int(o), p, -1) >= 12 || friends(n, k.nation[o])) if (k.nation[o]) q.word |= bit(int(o)); }
        for (auto& r : affairs.data->regimes) if (r.power == p && s.holds(r.needs)) { q.votes = r.votes, q.hunts = r.hunts; break; }
        if (s.replaced(p) >= 0) q.votes = s.heldBy(p) < 0, q.hunts = false;
        v.parties.push_back(q);
    }
    // Two that have declared themselves one state have one voice: the player's, else that of the one whose land is not lost, else of the stronger.
    for (auto& q : v.parties) if (const uint8_t o = unionOf(k.nation[size_t(q.power)])) for (auto& r : v.parties) if (r.power == k.power[o] && r.side == q.side && q.with < 0 && r.with < 0) {
        const int me = player ? k.power[player] : -1;
        const bool he = r.power == me || (q.power != me && (q.fallen != r.fallen ? q.fallen : r.strength > q.strength));
        (he ? q.with : r.with) = he ? r.power : q.power;
    }
    // The lands: whose by right, who stands there, whose before. Those of a party, or taken by one of them.
    const size_t areas = affairs.land.size();
    std::vector<int32_t> right(areas * kNations), hold(areas * kNations);
    std::vector<states::Bits> near(areas);
    for (int c : ground->landCells) if (const size_t a = ground->area.empty() ? 0 : ground->area[size_t(c)]; a && a < areas) {
        ++right[a * kNations + law[size_t(c)]], ++hold[a * kNations + owner[size_t(c)]];
        for (int d : {0, 2, 4, 6}) if (const int o = ground->step(c, d); o >= 0 && ground->area[size_t(o)] != a) near[a] |= bit(k.power[law[size_t(o)]]);
    }
    auto most = [&](const std::vector<int32_t>& of, size_t a) { size_t m = 0; for (size_t n = 1; n < size_t(kNations); ++n) if (of[a * kNations + n] > of[a * kNations + m]) m = n; return uint8_t(m); };
    auto sits = [&](int p) { return std::any_of(v.parties.begin(), v.parties.end(), [&](auto& q) { return q.power == p; }); };
    for (size_t a = 1; a < areas; ++a) if (affairs.land[a] >= 0) {
        peace::Piece x;
        x.land = affairs.land[a], x.owner = int8_t(powerOf(most(right, a))), x.holder = int8_t(powerOf(most(hold, a))), x.was = int8_t(a < affairs.was.size() ? powerOf(affairs.was[a]) : x.owner), x.near = near[a];
        if (x.owner < 0 || !(sits(x.owner) || sits(x.holder))) continue;
        for (auto& q : ground->cities) x.seat |= q.capital && ground->area[size_t(q.cell)] == a && powerOf(country(q)) == x.owner;
        v.pieces.push_back(x);
    }
    for (size_t p = 0; p < k.nation.size(); ++p) { bool any = false; for (size_t a = 1; a < areas && !any; ++a) any = k.nation[p] && right[a * kNations + k.nation[p]] > 0; if (!any) v.gone |= bit(int(p)); }
    for (auto& x : affairs.data->wants) if (s.holds(x.needs)) v.wants.push_back(x);
    return v;
}

// ---- They sit down --------------------------------------------------------------------------------------------------------------------------
bool Campaign::openTable(uint8_t loser, uint8_t victor) {
    if (!affairs || affairs.table.state == peace::Table::Open) return false;
    peace::View v = tableView(loser, victor);
    if (v.parties.size() < 2) return false;
    // The chair is the strongest of those who are winning.
    int chair = -1;
    for (auto& q : v.parties) if (!q.side && !q.fallen && (chair < 0 || q.strength > v.parties[size_t(chair)].strength)) chair = int(&q - v.parties.data());
    if (chair < 0) return false;
    const int by = v.parties[size_t(chair)].power, me = player ? cabinets.power[player] : -1;
    peace::Table t;
    t.open(*affairs.data, cabinets.states, std::move(v), by);
    t.id = affairs.signed_ + 1, t.until = hour / 24 + kTable;
    if (!playerDecides || me < 0 || !t.party(me)) {             // none of the player's: over within the hour
        t.settle();
        if (t.state == peace::Table::Signed) enact(t); else say(Event::Note, loser, -1, 1, cabinets.states.The(cabinets.power[loser]) + " and " + cabinets.states.the(by) + " do not agree on terms, and the war goes on").other = victor;
        return true;
    }
    if (by != me) t.lay(by, t.first(by));
    affairs.table = std::move(t);
    say(Event::Asks, loser, -1, 3, "Delegates sit down to talk about the end of the war").other = victor;
    return true;
}
bool Campaign::talks(uint8_t a, uint8_t b, std::string* why, bool open_) {
    auto no = [&](std::string w) { if (why) *why = std::move(w); return false; };
    if (!affairs || !enemies(a, b) || nations[a].fallen || nations[b].fallen) return no("There is no war to end");
    if (!splits.empty() && otherHalf(a) == b) return no("Both want the whole country, and neither speaks with the other");
    if (affairs.table.state == peace::Table::Open) return no("The delegates sit at one table already");
    peace::View v = tableView(a, b);
    const peace::Party* first = nullptr;
    for (auto& q : v.parties) if (q.power == cabinets.power[a]) first = &q;
    uint8_t loser = a, victor = b;
    if (first && first->odds > 0) std::swap(loser, victor), v = tableView(loser, victor);        // the stronger one has the chair
    int chair = -1;
    for (auto& q : v.parties) if (!q.side && !q.fallen && (chair < 0 || q.strength > v.parties[size_t(chair)].strength)) chair = int(&q - v.parties.data());
    if (chair < 0) return no("There is nobody to talk to");
    peace::Table t;
    const int by = v.parties[size_t(chair)].power;
    t.open(*affairs.data, cabinets.states, std::move(v), by), t.settle();
    if (t.state != peace::Table::Signed) {
        const uint8_t other = a == player ? b : a;
        const peace::Answer* q = t.answer(cabinets.power[other]);
        return no(q && !q->why.empty() ? q->why : "It sees no treaty that both could sign");
    }
    if (why) *why = "There is a treaty that both could sign";
    return !open_ || openTable(loser, victor);
}
bool Campaign::layDraft(const peace::Draft& d) {
    peace::Table& t = affairs.table;
    const int me = player ? cabinets.power[player] : -1;
    if (t.state != peace::Table::Open || t.round >= peace::Table::kRounds || !t.party(me)) return false;
    t.data = affairs.data.get(), t.words = &cabinets.states;
    const peace::Draft last = t.draft;
    const bool all = t.lay(me, d);
    if (all || t.chair == me || t.round >= peace::Table::kRounds) return all;
    // The chair does not sign it: it goes as far as it can, and its own paper lies there again.
    const peace::Answer* a = t.answer(t.chair);
    if (a && a->says != peace::Answer::Signs) {
        const peace::Draft met = t.meet(t.chair, last, d);
        const uint8_t round = t.round;
        const auto notes = t.notes;
        t.lay(t.chair, met), t.round = round, t.notes = notes;  // one exchange, not two
        return t.answer(me) && t.answer(me)->says == peace::Answer::Signs;
    }
    return false;
}
bool Campaign::passTable() {
    peace::Table& t = affairs.table;
    const int me = player ? cabinets.power[player] : -1;
    if (t.state != peace::Table::Open || t.chair == me) return false;
    t.data = affairs.data.get(), t.words = &cabinets.states;
    bool all = false;
    return t.step(all);
}
bool Campaign::signTable() {
    peace::Table& t = affairs.table;
    if (t.state != peace::Table::Open || t.draft.empty()) return false;
    t.data = affairs.data.get(), t.words = &cabinets.states;
    const int me = player ? cabinets.power[player] : -1;
    for (auto& a : t.answers) if (a.power != me && t.must(a.power) && a.says != peace::Answer::Signs) return false;
    for (auto& a : t.answers) if (a.power != me && (a.says == peace::Answer::Asks || a.says == peace::Answer::Refuses)) t.away |= bit(a.power);
    t.state = peace::Table::Signed;
    const peace::Table done = t;
    enact(done);
    return true;
}
void Campaign::leaveTable() {
    peace::Table& t = affairs.table;
    if (t.state != peace::Table::Open) return;
    t.data = affairs.data.get(), t.words = &cabinets.states;
    if (const int me = player ? cabinets.power[player] : -1; t.party(me) && !t.must(me)) {          // the others do not need his name: they sign without him, and he keeps what he holds and his war
        t.leave(me), t.settle();
        const peace::Table done = t;
        say(Event::Note, player, -1, 2, "We leave the table. The others go on without us");
        if (done.state == peace::Table::Signed) enact(done);
        else affairs.table.state = peace::Table::Broken;
        return;
    }
    t.state = peace::Table::Broken;
    const uint8_t other = t.chair >= 0 ? cabinets.nation[size_t(t.chair)] : uint8_t(0);
    for (auto& p : t.view.parties) cabinets.states.refusedTerms(p.power, 14);
    say(Event::Note, player, -1, 2, "The talks are broken off, and the war goes on").other = other == player ? uint8_t(0) : other;
}
// Once a day. Whoever says nothing for five days leaves it to his staff: as chair it settles, else his government signs what it can bear.
void Campaign::tables() {
    peace::Table& t = affairs.table;
    if (t.state != peace::Table::Open || hour / 24 < t.until) return;
    t.data = affairs.data.get(), t.words = &cabinets.states;
    const int me = player ? cabinets.power[player] : -1;
    if (t.chair == me) {
        t.settle();
        const peace::Table done = t;
        if (done.state == peace::Table::Signed) enact(done); else t.state = peace::Table::Open, leaveTable();
    } else if (const auto* a = t.answer(me); a && a->says == peace::Answer::Signs) { if (!signTable()) leaveTable(); } else leaveTable();
}

// ---- What holds, and for how long -------------------------------------------------------------------------------------------------------
// Payments once a month. And once a week: whoever has signed because he had to looks at how strong he is again and how busy the other; first he does what the paper forbids, then he tears it up. An
// armistice is broken by the victor when his enemies come near the part he does not hold.
void Campaign::keep() {
    const int today = hour / 24, me = player ? cabinets.power[player] : -1;
    auto land = [&](int p) { return p >= 0 ? cabinets.nation[size_t(p)] : uint8_t(0); };
    for (size_t i = 0; i < affairs.treaties.size(); ++i) {
        if (affairs.treaties[i].over >= 0) continue;
        const peace::Treaty t = affairs.treaties[i];
        const uint8_t chair = land(t.chair);
        if (!chair || nations[chair].fallen) { affairs.treaties[i].over = today; continue; }          // whoever would hold him to it is gone
        if (calendar::dateOf(today).day == 1) for (auto& x : t.draft) if (x.kind == peace::Article::Money && (!x.years || today < t.day + x.years * 365)) {
            const int64_t much = int64_t(nations[land(x.by)].start) * x.size * 3 / 1000;               // thousands of Reichsmark: three million a month for each hundredth and each million men it could arm. Ours
            if (Country* b = books(land(x.to))) b->economy.gain(much);
            if (Country* b = books(land(x.by))) b->economy.gain(-much);
        }
        // Whoever does not keep it any more raises what it forbade: in two years as many as it could have.
        if (t.broke >= 0 && today % 30 == 17) if (const uint8_t n = land(t.broke); n && n != player && !nations[n].fallen) {
            int many = 0;
            for (auto& u : units) many += u.nation == n && !u.gone_() && u.men >= 6000;
            const int full = nations[n].start / 15000 * 4 / 10;            // those it raises count again in `start`: with that it comes to a little over half
            for (int k = 0; k < std::max(1, full / 24) && many + k < full; ++k) if (const int at_ = seat(n) >= 0 ? room(seat(n), n) : -1; at_ < 0 || !raise(n, std::to_string(400 + many + k) + "th Division", "-raised" + std::to_string(many + k), 9000, at_)) break;
        }
        // An army has a limit as long as the paper is kept: what is raised beyond it is counted by the other side.
        if (t.broke < 0 && today % 7 == 3 && !t.armistice) for (auto& x : t.draft) if (x.kind == peace::Article::Army && land(x.by) && !war(land(x.by))) {
            const uint8_t n = land(x.by);
            int many = 0;
            for (auto& u : units) many += u.nation == n && !u.gone_() && u.state != State::Mobilising && types[size_t(u.type)].kind != Type::Fortress && u.men >= 6000;
            if (n != player && many > x.size + 2) limit(n, x.size);
            else if (n == player && many * 10 > (x.size + 2) * 12 && today % 28 == 3) { for (int o = 0; o < states::kPowers; ++o) if (t.first & bit(o)) cabinets.states.anger(o, x.by, 60); say(Event::Note, chair, -1, 2, cabinets.states.The(t.chair) + " has counted " + std::to_string(many) + " of our divisions, where the treaty allows " + std::to_string(x.size)).other = n; }
        }
        for (int p = 0; p < states::kPowers; ++p) if ((t.second & bit(p)) && land(p) && p != me && (today + p) % 7 == 0) {
            const uint8_t n = land(p);
            if (t.armistice || t.cost[p] < 200 || today - t.day < 300 || nations[n].fallen) continue;
            const auto& v = cabinets.states.view();
            // What it could have under arms if nobody forbade it: six in ten of those who served in its war. A paper that leaves it ten divisions does not take the others' memory of the drill away.
            const int could_ = std::max(v.side[p].day30, nations[n].start / 1500 * 6 / 10), his = std::max(1, v.side[t.chair].day30);
            const bool busy = nations[chair].foes != 0;
            // Hardness, what it could be, the other busy, and the years: a hard peace (55 points) holds some three to four years beside a neighbour as strong as itself, a year if he has a war; the mildest that is remembered at all (20 points) six.
            const int strain = t.cost[p] / 4 + std::clamp(odds(could_, his), -150, 150) / 2 + (busy ? 80 : 0) + std::min(250, (today - t.day) / 10) - 200, back = odds(v.side[p].day30, his);
            peace::Treaty& mine = affairs.treaties[i];
            if (strain > 60 && mine.broke < 0) {
                mine.broke = int8_t(p);
                for (int o = 0; o < states::kPowers; ++o) if (t.first & bit(o)) cabinets.states.anger(o, p, 80);
                say(Event::Broken, n, -1, chair == player ? 3 : 2, cabinets.states.The(p) + " no longer keeps the treaty: it raises divisions that it may not have, and stops paying").other = chair;
                std::erase_if(mine.draft, [&](auto& x) { return x.by == p && (x.kind == peace::Article::Army || x.kind == peace::Article::Money || x.kind == peace::Article::Empty); });
            } else if (strain > 160 && mine.broke == p && back > 0) {
                mine.over = today;
                propose(n, chair, today + 1, "Tears up the peace treaty and attacks");
                timeline.back().what = Turn::Enter, timeline.back().choice = 1;
            }
        }
        if (t.armistice && chair != player && today % 7 == 0) for (int p = 0; p < states::kPowers; ++p) if ((t.second & bit(p)) && land(p)) {
            const uint8_t n = land(p);
            double near = 1e18;                                 // of his enemies to what is free
            std::vector<int> free;
            for (auto& q : ground->cities) if (law[size_t(q.cell)] == n && owner[size_t(q.cell)] == n) free.push_back(q.cell);
            for (auto& u : units) if (!u.gone_() && u.inField() && enemies(chair, u.nation) && u.men > 3000) for (int q : free) near = std::min(near, ground->metres(q, u.cell));
            if (!free.empty() && near < 350e3 && today - t.day > 90) breakTruce(n, chair);
        }
    }
}
// A power is beaten to the last man, and nobody fights on beside it: those who beat it sit down and say what becomes of it. It sits there too, and signs. Not where the victor wants the whole country and no
// government left in it: then the land is held, and its government speaks from abroad until others ask about it.
void Campaign::reckoning() {
    if (affairs.table.state == peace::Table::Open || hour / 24 % 2) return;
    for (size_t i = 1; i < nations.size(); ++i) {
        const uint8_t n = uint8_t(i);
        if (!nations[n].fallen || !nations[n].foes || cabinets.power[n] < 0 || nations[n].dead < 2000 || truce(n) || cabinets.states.rests(cabinets.power[n])) continue;
        uint8_t victor = 0;
        bool alone = true;
        for (size_t o = 1; o < nations.size(); ++o) if (cabinets.power[o] >= 0 && !nations[o].fallen) {
            if (enemies(n, uint8_t(o)) && (!victor || cabinets.states.view().side[cabinets.power[o]].day30 > cabinets.states.view().side[cabinets.power[victor]].day30)) victor = uint8_t(o);
            if (friends(n, uint8_t(o)) && !follows(*this, uint8_t(o), n)) alone &= !(nations[o].foes & nations[n].foes);
        }
        if (!victor || !alone || (cabinets.states.view().whole[cabinets.power[victor]] >> cabinets.power[n] & 1)) continue;
        cabinets.states.refusedTerms(cabinets.power[n], 60);
        say(Event::Note, n, -1, 2, cabinets.states.The(cabinets.power[n]) + " is beaten, and those who beat it sit down to say what becomes of it").other = victor;
        openTable(n, victor);
        return;
    }
}
// A war that has worn both out, or that one of them can only lose: once a month those who lead a side find out whether there is a treaty that both could sign. Nobody of the player's is sat down unasked:
// he hears that the other would come.
void Campaign::weariness() {
    const int today = hour / 24;
    if (today % 30 != 11 || affairs.table.state == peace::Table::Open) return;
    for (int i : at_war_) for (int j : at_war_) if (i < j && enemies(uint8_t(i), uint8_t(j)) && !nations[size_t(i)].fallen && !nations[size_t(j)].fallen && cabinets.power[size_t(i)] >= 0 && cabinets.power[size_t(j)] >= 0) {
        const uint8_t a = uint8_t(i), b = uint8_t(j);
        if (hour - std::max(nations[a].warSince, nations[b].warSince) < 24 * 240) continue;
        // Only the leaders of either side: whoever has a stronger friend against the same enemy waits for him.
        bool leads = true;
        for (int o : at_war_) for (auto [me, him] : {std::pair{a, b}, {b, a}}) leads &= o == me || !friends(me, uint8_t(o)) || !enemies(uint8_t(o), him) || nations[size_t(o)].fallen || cabinets.states.view().side[std::max(0, int(cabinets.power[size_t(o)]))].day30 <= cabinets.states.view().side[cabinets.power[me]].day30;
        const auto& v = cabinets.states.view();
        if (!leads || (v.silent & (bit(cabinets.power[a]) | bit(cabinets.power[b])))) continue;
        if (!wouldTalk(a, b)) continue;
        if (a == player || b == player) { const uint8_t o = a == player ? b : a; say(Event::Demand, o, -1, 3, cabinets.states.The(cabinets.power[o]) + " would sit down with us and talk about peace").other = player; }
        else talks(a, b, nullptr, true);
        return;
    }
}
// The victor marches into what the armistice had left free.
bool Campaign::breakTruce(uint8_t n, uint8_t by) {
    for (auto& t : affairs.treaties) if (t.over < 0 && t.armistice && (t.second & bit(cabinets.power[n])) && t.chair == cabinets.power[by]) {
        t.over = hour / 24, t.broke = t.chair;
        for (Unit& u : units) if (u.nation == n && !u.gone_() && u.district >= 0) u.district = -1, disband(u);
        for (int c : ground->landCells) if (law[size_t(c)] == n && owner[size_t(c)] == n) owner[size_t(c)] = by;
        ++version;
        for (size_t o = 0; o < cabinets.nation.size(); ++o) if (int(o) != t.chair) cabinets.states.anger(int(o), t.chair, 60);
        say(Event::Broken, by, seat(n), 3, cabinets.states.The(t.chair) + " breaks the armistice and marches into the unoccupied part of " + cabinets.states.the(cabinets.power[n])).other = n;
        rebuild();
        return true;
    }
    return false;
}

// ---- What was signed, carried out ----------------------------------------------------------------------------------------------------------
// What foreign troops hold under an armistice: where they stand; the coast that faces the other enemy, and the capital, with whatever that cuts off; or everything.
std::vector<uint8_t> Campaign::zoneOf(uint8_t land, int part, uint8_t rival) const {
    const Ground& g = *ground;
    std::vector<uint8_t> in(g.size());
    std::vector<int> mine, his;
    for (int c : g.landCells) { if (law[size_t(c)] == land) mine.push_back(c), in[size_t(c)] = part >= 3 || owner[size_t(c)] != land; if (rival && law[size_t(c)] == rival) his.push_back(c); }
    if (part != 2) return in;
    auto shore = [&](int c) { for (int d = 0; d < 8; ++d) if (const int o = g.step(c, d); o >= 0 && !g.land[size_t(o)]) return true; return false; };
    std::vector<int> coast, his_;
    for (int c : his) if (shore(c)) his_.push_back(c);
    for (int c : mine) if (shore(c)) for (int o : his_) if (g.metres(c, o) < 850e3) { coast.push_back(c); break; }       // as far as his ships and aircraft come
    const int seat_ = seat(land);
    for (int c : mine) {
        if (seat_ >= 0 && g.metres(c, seat_) < 110e3) in[size_t(c)] = 1;
        for (int o : coast) if (!in[size_t(c)] && std::abs(g.x(c) - g.x(o)) <= 7 && std::abs(g.y(c) - g.y(o)) <= 7) in[size_t(c)] = 1;
    }
    // What is left has to hang together: the largest piece, by the people in its towns.
    std::vector<int> piece(g.size(), -1), way;
    std::vector<int64_t> size;
    for (int c : mine) if (!in[size_t(c)] && piece[size_t(c)] < 0) {
        const int k = int(size.size());
        size.push_back(0), way.assign(1, c), piece[size_t(c)] = k;
        while (!way.empty()) {
            const int q = way.back();
            way.pop_back();
            ++size.back();
            if (g.city[size_t(q)] >= 0) size.back() += g.cities[size_t(g.city[size_t(q)])].people;
            for (int d : {0, 2, 4, 6}) if (const int o = g.step(q, d); o >= 0 && g.land[size_t(o)] && law[size_t(o)] == land && !in[size_t(o)] && piece[size_t(o)] < 0) piece[size_t(o)] = k, way.push_back(o);
        }
    }
    const int best = size.empty() ? -1 : int(std::max_element(size.begin(), size.end()) - size.begin());
    for (int c : mine) if (!in[size_t(c)] && piece[size_t(c)] != best && g.byLand(c, seat_ >= 0 ? seat_ : c)) in[size_t(c)] = 1;
    return in;
}
// So many divisions stay under arms: the best, in towns that are its own. The others go home.
void Campaign::limit(uint8_t n, int divisions) {
    std::vector<int> mine;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && !u.gone_() && u.state != State::Away) mine.push_back(int(i));
    std::stable_sort(mine.begin(), mine.end(), [&](int a, int b) { const Unit &x = units[size_t(a)], &y = units[size_t(b)]; return (x.men >= 6000) != (y.men >= 6000) ? x.men >= 6000 : x.experience > y.experience; });
    std::vector<int> towns;                                     // the largest of what is its own and in its own hands
    for (size_t i = 0; i < ground->cities.size(); ++i) if (const City& q = ground->cities[i]; law[size_t(q.cell)] == n && owner[size_t(q.cell)] == n) towns.push_back(q.cell);
    std::stable_sort(towns.begin(), towns.end(), [&](int a, int b) { return ground->cities[size_t(ground->city[size_t(a)])].people > ground->cities[size_t(ground->city[size_t(b)])].people; });
    int left = towns.empty() ? 0 : divisions;
    size_t at = 0;
    for (int i : mine) {
        Unit& u = units[size_t(i)];
        if (left <= 0 || types[size_t(u.type)].kind == Type::Fortress) { disband(u), u.district = -1; continue; }
        const int cell = room(towns[at++ % std::min<size_t>(towns.size(), 10)], n);
        if (cell < 0) { disband(u); continue; }
        --left, put(i, cell);
        Unit& w = units[size_t(i)];
        w.mission = Mission::Hold, w.target = cell, w.camp = w.district = cell, w.assault = w.nextTarget = w.next = -1, w.path.clear(), w.state = State::Ready;
    }
}

void Campaign::enact(const peace::Table& t) {
    using peace::Article;
    peace::Treaty r = peace::signedBy(t, ++affairs.signed_);
    const auto& k = cabinets;
    auto land = [&](int p) { return p >= 0 ? k.nation[size_t(p)] : uint8_t(0); };
    states::States::Signing a;
    a.first = r.first, a.second = r.second, a.chair = r.chair, a.armistice = r.armistice;
    for (int p = 0; p < states::kPowers; ++p) a.cost[p] = r.cost[p];
    std::vector<uint8_t> one, two;
    for (int p = 0; p < int(k.nation.size()); ++p) if (land(p)) { if (r.first & bit(p)) one.push_back(land(p)); if (r.second & bit(p)) two.push_back(land(p)); }
    const std::string whom = [&] { std::string s; std::vector<std::string> l; for (uint8_t n : two) if (!exileOf(n) || two.size() == 1) l.push_back(k.states.the(k.power[n])); for (size_t i = 0; i < l.size(); ++i) s += (!i ? "" : i + 1 == l.size() ? " and " : ", ") + l[i]; return s; }();
    const uint8_t head = land(r.chair);
    uint8_t beaten = 0;                                         // the greatest of the other side
    for (uint8_t n : two) if (!beaten || nations[n].start > nations[beaten].start) beaten = n;
    if (r.armistice) {
        for (uint8_t n : two) {
            int part = 0, keeps = 0;
            uint8_t guard = head;
            for (auto& x : r.draft) if (land(x.by) == n) { if (x.kind == Article::Stay) part = x.size, guard = land(x.to); if (x.kind == Article::Army) keeps = x.size; }
            uint8_t rival = 0;
            if (const peace::Party* q = t.party(r.chair); q && q->rival >= 0) rival = land(q->rival);
            const std::vector<uint8_t> zone = zoneOf(n, std::max(1, part), rival);
            const bool limited = std::any_of(r.draft.begin(), r.draft.end(), [&](auto& x) { return x.kind == Article::Army && land(x.by) == n; });
            goAbroad(n, false);
            // Its enemies fight it no more, whoever they are; the lines are drawn, and each goes behind his own.
            for (size_t o = 1; o < nations.size(); ++o) if (enemies(n, uint8_t(o))) nations[o].foes &= ~(1ull << n);
            nations[n].foes = 0, nations[n].warSince = -1, nations[n].fallen = true;
            for (size_t o = 1; o < nations.size(); ++o) if (friends(n, uint8_t(o)) && k.power[o] >= 0 && nations[o].foes) nations[n].friends &= ~(1ull << o), nations[o].friends &= ~(1ull << n), shut(n, uint8_t(o));      // whoever fights on fights without it, and his troops leave
            for (int c : ground->landCells) if (law[size_t(c)] == n) {
                uint8_t& o = owner[size_t(c)];
                const uint8_t to = zone[size_t(c)] ? o == n || !o ? guard : o : n;
                if (o != to) o = to, ++version;
            }
            affairs.treaties.push_back(r);                      // from here on it lives under it: calmDivision()
            limit(n, limited ? keeps : std::max(0, int(nations[n].start / 150000)));
            affairs.treaties.pop_back();
            for (Unit& u : units) if (!u.gone_() && u.nation != n && u.inField() && law[size_t(u.cell)] == n && owner[size_t(u.cell)] == n) {      // whoever stands in what stays free goes to the nearest square of the zone
                int best = -1;
                for (int c : ground->landCells) if (zone[size_t(c)] && friends(u.nation, owner[size_t(c)]) && (best < 0 || ground->metres(c, u.cell) < ground->metres(best, u.cell)) && !crowded(c, u)) best = c;
                allow(n, u.nation, true), guests.push_back({hour + 24 * 20, n, u.nation});
                if (best >= 0) u.mission = Mission::Withdraw, u.target = best, u.assault = -1, u.path.clear(), u.nextTarget = -1, u.detached = std::max(u.detached, hour + 24 * 12);
            }
        }
        say(Event::Fallen, beaten, -1, 3, nations[beaten].name + ": signs an armistice with " + k.states.the(r.chair)).squadron = r.id;
    } else {
        for (uint8_t x : one) for (uint8_t y : two) if (enemies(x, y)) peace(x, y);
        // Land goes from whoever has it by right; a country that is free again gets what was its own before.
        std::map<std::pair<uint8_t, uint8_t>, Terms> over;
        auto give = [&](uint8_t area, uint8_t to) {
            uint8_t from = 0;
            for (int c : ground->landCells) if (ground->area[size_t(c)] == area) { from = law[size_t(c)]; break; }
            if (!from || !to || from == to) return;
            Terms& x = over[{from, to}];
            x.from = from, x.to = to, x.days = 10, x.army = Terms::Keeps, x.areas.push_back(area);
        };
        auto free = [&](uint8_t n) { if (n && nations[n].fallen) { nations[n].fallen = false, nations[n].foes = 0, nations[n].warSince = -1; } };
        for (auto& x : r.draft) if (x.kind == Article::Give) {
            if (x.land >= 0) { if (const uint8_t area = areaOf(x.land)) give(area, land(x.to)); continue; }
            const uint8_t n = land(x.by);
            for (auto& q : t.view.pieces) if (q.was == x.by && std::none_of(r.draft.begin(), r.draft.end(), [&](auto& y) { return y.kind == Article::Give && y.land == q.land; })) if (const uint8_t area = areaOf(q.land)) {
                give(area, land(x.to));
                if (x.by == x.to) for (int c : ground->landCells) if (ground->area[size_t(c)] == area && owner[size_t(c)] != n && law[size_t(c)] == n && std::any_of(one.begin(), one.end(), [&](uint8_t o) { return o == owner[size_t(c)]; })) owner[size_t(c)] = n, ++version;      // friends leave it too
            }
            if (x.by == x.to) free(n);
        }
        for (uint8_t n : one) free(n);
        for (uint8_t n : two) free(n);
        for (size_t q = 0; q < k.gives.size(); ++q) for (auto& x : r.draft) if (x.kind == Article::Give && x.land >= 0 && k.data->questions[q].claimant == x.to) for (uint8_t area : k.gives[q]) if (area == areaOf(x.land)) { a.given.push_back(int(q)); break; }
        for (auto& [who, x] : over) settle(x);
        for (auto& x : r.draft) if (x.kind == Article::Army && land(x.by)) limit(land(x.by), x.size);
        // A zone without soldiers: they march out by the nearest way.
        for (auto& x : r.draft) if (x.kind == Article::Empty && x.land >= 0) if (const uint8_t n = land(x.by), area = areaOf(x.land); n && area) for (Unit& u : units) if (u.nation == n && !u.gone_() && u.cell >= 0 && ground->area[size_t(u.cell)] == area) {
            int best = -1;
            for (int c : ground->landCells) if (law[size_t(c)] == n && owner[size_t(c)] == n && ground->area[size_t(c)] != area && (best < 0 || ground->metres(c, u.cell) < ground->metres(best, u.cell)) && !crowded(c, u)) best = c;
            if (best < 0) { disband(u); continue; }
            u.camp = u.camp >= 0 && ground->area[size_t(u.camp)] == area ? best : u.camp;
            u.mission = Mission::Withdraw, u.target = best, u.assault = -1, u.path.clear(), u.nextTarget = -1, u.detached = std::max(u.detached, hour + 24 * 20);
        }
        // Troops of the victors that stay for some years: they may cross and stand there.
        for (auto& x : r.draft) if (x.kind == Article::Stay && land(x.by) && land(x.to)) allow(land(x.by), land(x.to), true);
    }
    for (auto& x : r.draft) if (x.kind == Article::Fleet && x.size) if (const uint8_t n = land(x.by), to = land(x.to); n) {      // laid up: every squadron in its harbour, and nobody's to order; or under another flag
        for (auto& q : sea.squadrons) if (q.nation == n) { if (x.size == 2 && to) q.nation = to, q.held = false; else q.held = true, q.task = {}, q.next = {}, q.nextIn = -1; }
        if (x.size == 2 && to) for (auto& s : sea.ships) if (s.nation == n) s.nation = to;
    }
    for (auto& x : r.draft) {
        if (x.kind == Article::Pact) a.lonely |= bit(x.by);
        if (x.kind == Article::Rule && x.size == 3) a.governs[x.by] = x.to;
        if (x.kind == Article::Rule && x.size == 1) a.elects |= bit(x.by);
    }
    cabinets.states.agreed(a);
    r.day = hour / 24;
    affairs.treaties.push_back(r);
    if (affairs.table.id == t.id) affairs.table.state = peace::Table::Signed;
    auto& e = say(Event::Treaty, head, seat(beaten), 3, k.states.The(r.chair) + (r.armistice ? " signs an armistice with " : " signs a peace treaty with ") + whom);
    e.other = beaten, e.squadron = r.id;
    ++version, rebuild();
}
}  // namespace campaign
