// The governments and this war (src/states decides, this carries out). Every morning at six they are shown what their staffs know of it, and
// what they resolve is done: a declaration of war becomes a line of the timeline for a certain hour, land goes over by settle(), reservists
// are called by callUp(). Nothing here has a date of its own.
#include "campaign.hpp"
#include "chancellery.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace campaign {
namespace {
constexpr int kSiege = 2;                                       // squares: an enemy who is no farther than this from the middle of a town is in its suburbs or before them. Ours
constexpr int kDivision = 15000;                                // men that count as one, so that brigades and thin divisions do not count as much
}

states::View Campaign::view() const {
    const Cabinets& k = cabinets;
    states::View v;
    v.day = hour / 24;
    const std::vector<int64_t> soon = this->soon(30);
    int whole[kNations] = {}, taken[kNations] = {};
    { const Seams& m = seams(); for (int n = 1; n < kHolders; ++n) for (int o = 0; o < kHolders; ++o) if (const int32_t k = m.count[size_t(n) * kHolders + size_t(o)]) whole[size_t(n)] += k, taken[size_t(n)] += enemies(uint8_t(n), uint8_t(o)) ? k : 0; }
    int own[kNations] = {}, lost[kNations] = {};       // own, lost: without colonies, and without what no land of data/map/areas.tsv names (area 0: 50,629 of France's 63,354 squares, Algeria and the Sahara). "The enemy holds 2 % of the country", with Germans before Paris and on the Seine: Algeria's desert was counted
    std::vector<uint8_t> colony(256);
    if (affairs.data && !ground->area.empty()) for (size_t a = 0; a < affairs.land.size() && a < 256; ++a) colony[a] = affairs.land[a] >= 0 && affairs.data->lands[size_t(affairs.land[a])].of >= 0;
    for (int c : ground->landCells) if (const uint8_t n = law[size_t(c)]) {
        const bool gone = enemies(n, owner[size_t(c)]);
        if (ground->area.empty() || (ground->area[size_t(c)] && !colony[ground->area[size_t(c)]])) ++own[n], lost[n] += gone;
    }
    for (auto& q : covers) if (const int p = k.power[q.nation]; p >= 0) v.border[p] = int16_t(std::min(q.size, 30000));
    for (size_t p = 0; p < k.nation.size(); ++p) {
        const uint8_t n = k.nation[p];
        states::Side& s = v.side[p];
        if (!n) { s.beaten = true; continue; }                  // no such country on this map today
        const Nation& a = nations[n];
        if (const Beyond* w = beyondOf(n)) {                    // beyond the chart: what it had, and what of it is here
            if (asleep) { s.beaten = true; continue; }
            const Afield::Way* like = wayOf(n);                // two hundred Chinese divisions are not two hundred
            const int64_t worth = like && !asleep ? like->worth : 100;
            s.day30 = int32_t((int64_t(w->men) + (like && !asleep ? like->called : 0)) * worth / 100 * 10 / kDivision), s.here = int32_t(soon[n] * 10 / kDivision), s.beaten = a.fallen;
            for (size_t q = 0; q < k.nation.size(); ++q) if (const uint8_t o = k.nation[q]; o && enemies(n, o) && !a.fallen && !nations[o].fallen) s.foes |= states::bit(int(q));
            s.level = s.foes ? states::Level::General : states::Level::Peace;
            if (const FarHost* h = farHost(n); h && a.foes && farLand) {          // a war out there: what is left of its army and of its land, and whether its government still sits where it sat
                s.day30 = int32_t(int64_t(h->men) * worth / 100 * 10 / kDivision), s.lost = int16_t(std::min<int64_t>(1000, int64_t(h->owed) * 1000 / std::max<int64_t>(1, int64_t(h->men) + h->owed)));         // places that nobody has filled yet: an army that is made good is not lost
                int64_t all = 0, gone = 0;
                for (size_t i = 0; i < farHolds.size(); ++i) if (const campaign::Piece& q = farLand->pieces[i]; q.owner == n) all += q.people, gone += enemies(n, farHolds[i]) ? q.people : 0;
                s.land = int16_t(all ? gone * 1000 / all : 0), s.capital = gone * 5 < all;          // it has moved when a fifth of the people are under the enemy
                // Where it could go on from, and who fights beside it: while there is both, no government lays down its arms.
                s.refuge = int16_t(all ? (all - gone) * 1000 / all : 0);
                int64_t help = 0;
                for (auto& o : farHosts) if (o.nation != n && friends(n, o.nation) && wayOf(o.nation)) help += int64_t(o.men) * wayOf(o.nation)->worth / 100 * 10 / kDivision;
                s.help = int16_t(std::min<int64_t>(help, 3000));
            }
            // Days of oil in store, for whoever has to buy it and is sold none: until he holds wells.
            if (const Afield::Way* q = wayOf(n); q && q->store) if (const int cut = k.states.since(q->stop); !asleep && cut >= 0) {
                bool wells = false;
                for (size_t i = 0; i < farHolds.size(); ++i) wells |= farHolds[i] == n && farLand->pieces[i].oil;
                s.petrol = int16_t(wells ? 999 : std::clamp(q->store + farWord(n).oil - (hour / 24 - cut), 0, 999));
            }
            v.near[p] |= w->near;
            for (int o : w->near) v.near[o] |= states::bit(int(p));
            continue;
        }
        s.day30 = int32_t((soon[n] + listed(n, 30)) * 10 / kDivision);
        for (size_t q = 0; q < k.nation.size(); ++q) if (const uint8_t o = k.nation[q]; o && enemies(n, o) && !a.fallen && !nations[o].fallen) s.foes |= states::bit(q);
        s.beaten = a.fallen || !whole[n];                       // or there is no such country any more: Austria in 1939
        if (const peace::Exile* e = a.fallen && affairs ? exileOf(n) : nullptr) s.away = e->lawful;
        s.land = int16_t(own[n] ? std::max(lost[n] * 1000 / own[n], taken[n] ? taken[n] * 1000 / whole[n] : 0) : whole[n] ? taken[n] * 1000 / whole[n] : 0);
        // What is gone of all who were ever under arms.
        const int64_t gone = int64_t(a.dead) + a.prisoners + a.interned + a.scattered;
        s.lost = a.foes ? int16_t(std::clamp<int64_t>(gone * 1000 / std::max<int64_t>(1, a.start), 0, 1000)) : int16_t(0);
        for (auto& q : ground->cities) if (q.capital && country(q) == n) s.capital = friends(n, owner[size_t(q.cell)]);
        if (a.foes) if (const int at_ = seat(n); at_ >= 0) {
            if (!splits.empty() && splitOf(n)) s.capital = friends(n, owner[size_t(at_)]);                    // where it sits today
            for (auto& e : seen_[n]) s.siege |= ground->apart(e.first, at_) <= kSiege;
        }
        const int wave = called(n);
        int most = -1;
        for (auto& w : waves) most += w.nation == n;
        s.level = a.foes || (wave >= 0 && wave >= most) ? states::Level::General : wave >= 1 ? states::Level::Partial : wave == 0 ? states::Level::Cover : states::Level::Peace;
    }
    // Of the others each has what its own service reckons, by the eyes of its staff; of its friends the truth.
    if (reports) for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]) for (size_t q = 0; q < k.nation.size(); ++q) if (const uint8_t o = k.nation[q]; o && o != n && !friends(n, o)) if (const Estimate& e = reckoned(n, o); e.hour >= 0 && !v.side[q].beaten && v.side[q].day30 > 0) v.seen[p][q] = std::max(1, e.men30 * k.data->powers[p].sees / 100);
    if (home && k.power[home.nation] >= 0) v.side[k.power[home.nation]].purse = int16_t(home.economy.currency());
    for (auto& q : lands) if (k.power[q.nation] >= 0) v.side[k.power[q.nation]].purse = int16_t(q.economy.currency());       // the others tell nobody how theirs stands
    // How the people live whose books are kept: bread and trains of the last whole month, petrol for so many days as it was used then.
    auto homes = [&](const Country& b) {
        if (!b || k.power[b.nation] < 0) return;
        const auto& e = b.economy;
        const nation::Month m = e.months().empty() ? e.now() : e.months().back();
        states::Side& s = v.side[k.power[b.nation]];
        if (m.ration > 0) s.bread = int16_t(m.ration / 10);
        if (m.railWant > 0) s.trains = int16_t(std::min<int64_t>(100, 100 * int64_t(m.railDone) / m.railWant));
        if (m.used[nation::Petrol] > 0) s.petrol = int16_t(nation::lasts(e, m, nation::Petrol));
    };
    homes(home);
    for (auto& q : lands) homes(q);
    // What their supreme commands say of the wars they think of: supreme.cpp.
    for (auto& b : ledger) if (const int p = k.power[b.nation]; p >= 0) v.can[p] = b.cans;
    // Who has a border with whom, as the land is by right; and whose troops stand at it, whoever the land belongs to: the Germans at the Pyrenees.
    for (int c : ground->landCells) if (const int p = k.power[law[size_t(c)]]; p >= 0) for (int d : {0, 2, 4, 6}) if (const int o = ground->step(c, d); o >= 0 && law[size_t(o)] != law[size_t(c)]) {
        if (const int q = k.power[law[size_t(o)]]; q >= 0) v.near[p] |= states::bit(q), v.near[q] |= states::bit(p);
        if (const int q = k.power[owner[size_t(o)]]; q >= 0 && q != p) v.stands[p] |= states::bit(q);
    }
    // What decides how a war can end: src/peace.
    if (affairs) {
        v.ruled = true;
        for (auto& w : affairs.data->wants) if (w.kind == peace::Want::Whole && w.size >= 35 && k.states.holds(w.needs)) v.whole[w.by] |= states::bit(w.of);      // from 35 points on it is the country itself that is to go
        states::Bits seen;
        for (auto& r : affairs.data->regimes) if (!seen.has(r.power) && k.states.holds(r.needs)) { seen |= states::bit(r.power); if (!r.asks && k.states.replaced(r.power) < 0) v.silent |= states::bit(r.power); }
        for (auto& u : affairs.data->unions) if (k.states.holds(u.needs)) v.one[u.a] = u.b, v.one[u.b] = u.a;
        int64_t tons[kNations] = {};
        for (auto& s : sea.ships) if (!s.gone() && s.nation < kFar) tons[s.nation] += s.tons;
        for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]; n && tons[n] >= 200000) v.overseas |= states::bit(p);
    }
    // Where the enemy is in the country: what of it he cannot reach within a week or two, and who has come to help.
    for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]; n && v.side[p].land > 0 && !v.side[p].beaten) {
        states::Side& s = v.side[p];
        const int far = refuge(n, &s.refuge);
        if (far < 0) s.refuge = 0;
        int help = 0;
        for (auto& u : units) if (u.nation != n && friends(n, u.nation) && !u.gone_() && types[size_t(u.type)].men >= 3000) {
            const navy::Voyage* w = u.state == State::OnShip && sea ? sea.voyage(int(&u - units.data())) : nullptr;
            const int cell = u.inField() ? u.cell : w && !w->home ? ground->cellAt(w->what.to.x, w->what.to.y) : -1;
            const int on = cell < 0 ? -1 : ground->land[size_t(cell)] ? cell : coast_.empty() ? -1 : coast_[size_t(cell)];
            if (on >= 0 && law[size_t(on)] == n && (!u.inField() || u.cut < 48)) help += big(u) ? 10 : 3;
        }
        s.help = int16_t(std::min(help, 3000));
    }
    // Limited wars: one asked for so much land and has it.
    for (size_t q : k.data->asked) if (const auto& Q = k.data->questions[q]; Q.limited && Q.claimant >= 0) {
        const uint8_t him = k.nation[size_t(Q.claimant)], from = Q.target >= 0 ? k.nation[size_t(Q.target)] : uint8_t(0);
        const bool line = him == soviet_ && k.gives[q].empty();             // until the map has that land as an area: what lies beyond the line of the pact
        int have = 0, whole = 0;
        for (int c : ground->landCells) if (line ? ground->pact[size_t(c)] && ground->home[size_t(c)] == from : !ground->area.empty() && std::find(k.gives[q].begin(), k.gives[q].end(), ground->area[size_t(c)]) != k.gives[q].end()) ++whole, have += owner[size_t(c)] == him;
        if (whole && have * 10 >= whole * 8) v.held.add(q);
    }
    return v;
}

std::vector<uint8_t> Campaign::wouldFight(uint8_t by, uint8_t against) const {
    std::vector<uint8_t> out;
    if (!cabinets || cabinets.power[by] < 0 || cabinets.power[against] < 0) return out;
    states::States s = cabinets.states;                         // asking changes nothing
    s.show(view());
    for (int p : s.wouldFight(cabinets.power[by], cabinets.power[against])) out.push_back(cabinets.nation[size_t(p)]);
    return out;
}

void Campaign::propose(uint8_t by, uint8_t against, int32_t day, std::string text) {
    Turn t;
    t.hour = day * 24, t.nation = by, t.against = against, t.what = Turn::Enter, t.text = std::move(text), t.condition = "Player's choice";
    timeline.push_back(std::move(t));
}

// Of its own land, what no enemy troops could reach soon: farther from any of them than 200 km, or over water from them. The town there where a government could go to, -1: none; share: thousandths of the country.
int Campaign::refuge(uint8_t n, int16_t* share) const {
    const Ground& g = *ground;
    std::vector<int32_t> foes;
    for (auto& u : units) if (enemies(n, u.nation) && u.inField() && u.state != State::Mobilising && (foes.empty() || g.apart(foes.back(), u.cell) > 1)) foes.push_back(u.cell);
    int whole = 0, left = 0, best = -1;
    double most = 0;
    std::vector<uint8_t> safe(g.size());
    for (int c : g.landCells) if (law[size_t(c)] == n) {
        ++whole;
        if (!friends(n, owner[size_t(c)]) || std::any_of(foes.begin(), foes.end(), [&](int32_t f) { return g.apart(c, f) < 25 && g.byLand(c, f); })) continue;
        ++left, safe[size_t(c)] = 1;
    }
    for (auto& t : g.cities) if (safe[size_t(t.cell)]) if (const double v = std::sqrt(double(t.people) + 1) + 6 * sizeOf(t.cell); v > most) most = v, best = t.cell;
    if (share) *share = int16_t(whole ? left * 1000 / whole : 0);
    return best;
}

void Campaign::govern() {
    Cabinets& k = cabinets;
    const auto& d = *k.data;
    k.states.player = player ? k.power[player] : -1, k.states.books = player && books(player), k.states.tables = bool(affairs);
    if (awake()) gather(), affrays();
    if (farLand && !asleep) farSettled();
    if (farLand && hour / 24 % 7 == 3) farWar();
    if (affairs) tables(), abroad(), holds(), guardLands(), helpers(), keep(), weariness(), reckoning();
    std::erase_if(acts, [&](const states::Act& a) { return a.day < hour / 24 - 7; });
    states::View v = view();
    for (auto& a : affray) if (const int q = d.question(a.question); q >= 0 && a.lost[0] + a.lost[1] > 1000) v.bled[q] = int(std::clamp<int64_t>(int64_t(a.lost[0] - a.lost[1]) * 100 / std::max(1, std::max(a.lost[0], a.lost[1])), -100, 100));
    for (int n : at_war_) if (const int p = k.power[size_t(n)]; p >= 0) if (const Prospect q = prospect(uint8_t(n)); q.foe) {
        states::Outlook& o = v.outlook[p];
        o.busy = q.on || std::any_of(resolves.begin(), resolves.end(), [&](const Resolve& r) { return r.nation == n && r.foe == q.foe; });
        o.foe = k.power[q.foe], o.around = q.around, o.through = q.through, o.ready = q.ready, o.time = q.time;
    }
    // A government whose capital has gone moves to what is left, once.
    for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]; n && !v.side[p].capital && !v.side[p].beaten && v.side[p].refuge >= 120 && hour < nations[n].warSince + 90 * 24) if (const int to = refuge(n, nullptr); to >= 0) {
        static const char* const on = " and fights on from there";
        if (std::none_of(events.begin(), events.end(), [&](const Event& e) { return e.nation == n && e.what == Event::Note && e.hour >= nations[n].warSince && e.text.ends_with(on); })) say(Event::Note, n, to, n == player || friends(player, n) || enemies(player, n) ? 2 : 1, (n == player ? std::string("Our government") : "The government of " + k.states.the(int(p))) + " goes to " + place(to) + on);
    }
    const std::vector<states::Act> today = k.states.morning(v);
    if (k.states.dealt()) strays();
    for (size_t p = 0; p < k.nation.size(); ++p) if (const uint8_t n = k.nation[p]; n && !nations[n].fallen) if (const std::string t = k.states.succession(int(p)); !t.empty()) say(Event::Note, n, seat(n), n == player ? 3 : 1, t);       // leaders.tsv
    for (const states::Act& a : today) {
        acts.push_back(a);
        const uint8_t by = a.by >= 0 ? k.nation[size_t(a.by)] : uint8_t(0), about = a.about >= 0 ? k.nation[size_t(a.about)] : uint8_t(0);
        if (!by) continue;
        const states::Question* q = a.question >= 0 ? &d.questions[size_t(a.question)] : nullptr;
        int waves_ = 0;
        for (auto& w : waves) waves_ += w.nation == by;
        // What touches the player's country is worth stopping for, a war more than a protest.
        const bool ours = by == player || about == player;
        // And what two do to each other an ocean away is for the diary, not for the bell; that one of them calls up men there is for nobody but them.
        const bool away = !ours && by >= kFar && (!about || about >= kFar);
        auto note = [&](int weight) { auto& e = say(Event::Note, by, -1, away ? std::clamp(weight - 1, 0, 1) : weight, a.text); e.other = about; };
        switch (a.what) {
        case states::What::Order: ordered(a); break;
        case states::What::Step:                                // of a path: his own, or one of another government, which is news everywhere
            if (by != player || !a.due) { note(ours ? 2 : 1); break; }
            [[fallthrough]];
        case states::What::Told:                                // what he took up himself: he sees what came of it
            if (by != player && a.row >= 0 && k.data->acts[size_t(a.row)].hushed) { say(Event::Note, by, -1, 0, a.text, true).other = about; break; }          // Rome read in November 1939 that the Red Army breaks up its tank corps
            if (const std::string more = by == player ? outcome(*this, a.row) : ""; more.empty()) note(2);
            else say(Event::Note, by, -1, 2, a.text + "." + more).other = about;
            break;
        case states::What::Vouch: case states::What::Confer: note(2); break;
        case states::What::Demand: case states::What::Refuse: case states::What::CallOff: note(ours ? 3 : 2); break;
        case states::What::Yield:
            note(ours ? 3 : 2);
            if (q && q->form == states::Question::Attack && about && !enemies(by, about)) {        // attacked, and it will not fight: he marches in all the same
                Turn t;
                t.nation = about, t.against = by, t.choice = 1, t.what = Turn::Enter, t.hour = (hour / 24 + 1) * 24, t.text = "Occupies " + k.states.the(a.by);
                timeline.push_back(std::move(t));
            }
            break;
        case states::What::March:                               // where the other fights it is one deed, and the war tells it
            if (std::none_of(today.begin(), today.end(), [&](const states::Act& w) { return w.what == states::What::War && w.by == a.by && w.about == a.about; })) note(ours ? 3 : 2);
            break;
        case states::What::Protest:                             // what is resolved this morning is done before the next dawn: nobody protests against it a day before. The war itself is the news
            if (std::none_of(today.begin(), today.end(), [&](const states::Act& w) { return w.what == states::What::War && a.question >= 0 && w.question == a.question; })) note(ours ? 1 : 0);
            break;
        case states::What::Cover: callUp(by, 0), note(ours ? 2 : 1); break;
        case states::What::Partial: callUp(by, 1), note(ours ? 2 : 1); break;
        case states::What::General: callUp(by, std::max(0, waves_ - 1)), note(ours ? 3 : 1); break;
        case states::What::StandDown: standDown(by), note(0); break;
        case states::What::War: {
            Turn t;
            t.nation = by, t.against = about, t.choice = 1, t.text = a.text;
            if (const std::string me = k.states.The(a.by); t.text.rfind(me + " ", 0) == 0) t.text.erase(0, me.size() + 1), t.text[0] = char(std::toupper(static_cast<unsigned char>(t.text[0])));       // the event says whose it is
            // An attack begins before the next dawn; a declaration is handed over in the course of the day.
            if (q && a.by == k.states.crisis(a.question).claimant) t.what = Turn::Enter, t.hour = (hour / 24 + 1) * 24;
            else {
                auto noted = [&](uint8_t n) {                   // 9 to 17 o'clock: history() adds eleven. London at eleven and Paris at five, as on 3 September 1939 (data/oob/timeline.tsv)
                    const std::string id = k.power[n] >= 0 ? d.powers[size_t(k.power[n])].id : std::string();
                    return hour / 24 * 24 + (id == "GB" ? 0 : id == "FR" ? 6 : int(unit(n, 90) * 9) - 2);
                };
                t.what = Turn::War, t.hour = noted(by);
                // Whoever joins a war follows those who have made it theirs that day: New Zealand after London, not seven hours before it.
                if (!q) for (auto& w : today) if (w.what == states::What::War && w.question >= 0 && w.about == a.about && w.by >= 0 && k.nation[size_t(w.by)]) t.hour = std::max(t.hour, noted(k.nation[size_t(w.by)]) + 1);
            }
            timeline.push_back(std::move(t));
            break;
        }
        case states::What::Decree:                              // an answer of the player's turns a dial of his economy
            if (Country* mine = books(by)) {
                // A number of hours, or the worth of the money, is what it is; a share is so many per cent of what would hold on each of these days without his answer.
                if (a.text[0] == '=') nation::decree(mine->economy, a.text.substr(1), a.row, a.due);
                else nation::tilt(mine->economy, a.text, a.row, a.due);
            }
            break;
        case states::What::Plea: note(3); break;
        case states::What::Word: note(ours ? 2 : 1); break;
        case states::What::Pass: note(ours ? 3 : 2); if (about) std::erase_if(guests, [&](auto& q) { return (q.a == by && q.b == about) || (q.a == about && q.b == by); }), allow(by, about, true); break;
        case states::What::Shut: note(ours ? 2 : 1); if (about) shut(by, about); break;
        case states::What::Side: {                              // allies; and where they have an enemy together already, from this day on one side of the war
            note(ours ? 3 : 2);
            bool same = false;
            for (int n : at_war_) same |= enemies(by, uint8_t(n)) && enemies(about, uint8_t(n)) && !nations[size_t(n)].fallen;
            if (about && same) nations[by].friends.add(about), nations[about].friends.add(by), rebuild();
            break;
        }
        case states::What::Peace: note(3); if (about) peaceAlone(by, about); break;
        case states::What::Seek: note(ours ? 2 : 1); if (about) openTable(by, about); break;
        case states::What::Truce: stops(by, true, true, a.text); break;
        case states::What::LayDown: if (affairs) goAbroad(by, true); stops(by, false, false, a.text); break;
        case states::What::Settle: {
            note(ours ? 3 : 2);
            const auto& c = k.states.crisis(a.question);
            // A peace says whose the land is, over whatever it was made. Land that was only conquered is held by arms and not by right, unless the war was over it and no more.
            const bool peace_ = c.fought && c.stage == states::States::Settled;
            if (!about || (c.fought && !peace_ && q->limited != 1) || (k.gives[size_t(a.question)].empty() && !peace_)) break;
            Terms t;
            t.areas = k.gives[size_t(a.question)], t.from = about, t.to = by, t.days = q->zones;
            // Only what is still the other's: somebody may have been quicker.
            std::erase_if(t.areas, [&](uint8_t x) { for (int s : ground->landCells) if (ground->area[size_t(s)] == x) return law[size_t(s)] != about; return true; });
            if (!t.areas.empty() || peace_) settle(t);
            break;
        }
        case states::What::Ask: {                               // the staff of the player's own state wants this: it lies on his desk
            const auto& row = d.acts[size_t(a.row)];
            bool attack = row.what == states::Row::Claim;
            for (int x : row.about) attack &= row.what == states::Row::Claim && d.questions[size_t(x)].form == states::Question::Attack;
            if (!playerDecides) { note(2); break; }
            if (!attack) break;          // chancellery.cpp writes the paper
            for (int x : row.about) if (const uint8_t n = k.nation[size_t(d.questions[size_t(x)].target)]; n && !enemies(by, n)) propose(by, n, a.due, row.text);
            k.states.answer(a.row, states::Reply::No);          // asked again after some months, if he does not; the paper is a turn of the timeline
            break;
        }
        default: break;
        }
    }
}
}  // namespace campaign
