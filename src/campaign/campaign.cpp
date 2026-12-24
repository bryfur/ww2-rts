// The hour: history, ownership, rest, and the small tools everything else uses.
#include "campaign.hpp"
#include "kin.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace campaign {

float Campaign::unit(int who, int purpose, int k) const {
    uint64_t h = seed * 0x9e3779b97f4a7c15ull ^ (uint64_t(uint32_t(since())) << 32 | uint32_t(who)) * 0xbf58476d1ce4e5b9ull ^ (uint64_t(uint32_t(purpose)) << 32 | uint32_t(k)) * 0x94d049bb133111ebull;
    h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull, h ^= h >> 27, h *= 0x94d049bb133111ebull, h ^= h >> 31;
    return float(h >> 40) / 16777216.0f;
}
int Campaign::draw(float e, int who, int purpose, int k) const {        // rounds up or down by chance, so small rates add up
    if (e <= 0) return 0;
    float f = std::floor(e);
    return int(f) + (unit(who, purpose, k) < e - f);
}

void Campaign::begin() {
    std::fill(std::begin(staffs_), std::end(staffs_), int16_t(100));
    raiseWorks();
    rights();
    weather();
    known.resize(kNations);
    const size_t n = ground->size();
    owner = ground->home;
    track.assign(n, 100), trains.assign(n, 0), flow.assign(n, 0), haul.assign(n, 0);
    known.assign(kNations, {});
    hour = start;
    for (auto& h : hqs) h.until = std::max(h.until, midnight()), h.hold = std::max(h.hold, midnight());
    for (auto& u : units) {
        u.target = u.cell, u.wait = 0;
        u.state = u.ready > hour ? State::Mobilising : State::Ready;
        nations[u.nation].start += std::max(u.men, u.start);    // in peace with those who will be called up: what is lost later is reckoned against all of them
        if (types[size_t(u.type)].local && u.camp < 0) u.camp = u.cell;
        if (const uint8_t o = owner[size_t(u.cell)]; o && !passes(u.nation, o) && u.state == State::Ready) owner[size_t(u.cell)] = u.nation;      // a garrison in another country
    }
    for (auto& w : wings) w.zone = -1;
    rebuild();
    if (home) muster(home);
    for (auto& k : lands) muster(k);
    record(), record();
    if (reports) for (int by = 1; by < here(); ++by) if (pictures(uint8_t(by))) for (int n = 1; n < here(); ++n) if (n != by && !nations[size_t(n)].name.empty() && !friends(uint8_t(by), uint8_t(n))) peacetime(uint8_t(by), uint8_t(n));
    if (reports) rims(), reckon();
    sail(true);
}

void Campaign::fitTo(const std::shared_ptr<const Ground>& on) {
    const size_t was = ground->size(), n = on->size(), towns = ground->cities.size();
    ground = on;
    for (auto [v, none] : {std::pair{&owner, uint8_t(0)}, {&law, uint8_t(0)}, {&track, uint8_t(100)}}) v->resize(n, none);
    trains.resize(n), flow.resize(n), haul.resize(n);
    if (parted.size() == was) parted.resize(n);
    // Which depots of a country a square lives by: on the other chart none is nearer than another. These stand in the file.
    if (home && home.front.size() == was) home.front.resize(n, uint8_t(nation::East));
    for (Country& k : lands) if (k.front.size() == was) k.front.resize(n, uint8_t(nation::East));
    for (size_t c = was; c < n; ++c) owner[c] = law[c] = ground->home[c];
    if (n > was) for (auto [c, him] : ground->held) owner[size_t(c)] = him;
    stock.resize(ground->cities.size());
    for (size_t i = towns; i < stock.size(); ++i) stock[i] = int16_t(std::min(2400, ground->cities[i].people * 24 / 60));       // as readStart() has it for a town of which nobody has said more
    zonesHigh_ = ground->h / kZone + 1, zones_.resize(size_t(zonesWide_ * zonesHigh_));
    edge_.clear(), roads_.clear(), forts_.clear(), skies_.reset(), ++version;                       // what is worked out by the square is worked out anew
}

void Campaign::wake() {
    if (!atlas || awake()) return;
    fitTo(atlas), spread(), raiseWorks(), weather();
    if (arrays) takeField();
    rebuild();
    if (arrays && reports) for (int by = 1; by < kFar; ++by) if (pictures(uint8_t(by))) for (int n = kFar; n < here(); ++n) if (!nations[size_t(n)].name.empty() && !friends(uint8_t(by), uint8_t(n))) peacetime(uint8_t(by), uint8_t(n));       // what attachés had written home of them
    if (reports) rims();
}

const std::string& adjectiveOf(const std::string& country) {
    static const std::map<std::string, std::string> all = {{"Poland", "Polish"}, {"France", "French"}, {"United Kingdom", "British"}, {"Soviet Union", "Soviet"}, {"Slovakia", "Slovak"}, {"Belgium", "Belgian"}, {"Netherlands", "Dutch"}, {"Norway", "Norwegian"}, {"Denmark", "Danish"}, {"Italy", "Italian"}, {"Finland", "Finnish"},
        {"Romania", "Romanian"}, {"Yugoslavia", "Yugoslav"}, {"Greece", "Greek"}, {"Hungary", "Hungarian"}, {"Germany", "German"}, {"Spain", "Spanish"}, {"Portugal", "Portuguese"}, {"Sweden", "Swedish"}, {"Switzerland", "Swiss"}, {"Turkey", "Turkish"}, {"Bulgaria", "Bulgarian"}, {"Austria", "Austrian"}, {"Czechoslovakia", "Czechoslovak"},
        {"Estonia", "Estonian"}, {"Latvia", "Latvian"}, {"Lithuania", "Lithuanian"}, {"Albania", "Albanian"}, {"Ireland", "Irish"}};
    const auto it = all.find(country);
    if (it == all.end()) if (const kin::Of* o = kin::find(country); o && !o->adjective.empty()) return o->adjective;
    return it == all.end() ? country : it->second;
}

Event& Campaign::say(Event::What what, uint8_t nation, int cell, int weight, std::string text, bool secret) {
    Event e;
    e.hour = hour, e.cell = cell, e.text = std::move(text), e.what = what, e.nation = nation, e.weight = int8_t(weight), e.secret = secret;
    events.push_back(std::move(e));
    return events.back();
}

// Everything that can be worked out from the saved state.
void Campaign::rebuild() {
    const size_t n = ground->size();
    if (slot_.size() != n) slot_.assign(n, -1), piles_.clear(), used_.clear();
    if (zones_.empty()) zonesWide_ = ground->w / kZone + 1, zonesHigh_ = ground->h / kZone + 1, zones_.assign(size_t(zonesWide_ * zonesHigh_), {});
    for (int c : used_) slot_[size_t(c)] = -1;
    used_.clear();
    for (auto& p : piles_) p.clear();
    if (edge_.empty()) for (int c : ground->landCells) for (int d = 0; d < 8; d += 2)
        if (int o = ground->step(c, d); o >= 0 && ground->land[size_t(o)] && law[size_t(o)] != law[size_t(c)]) edge_.push_back({c, o});
    here_ = kFar;
    for (auto& u : units) here_ = std::max(here_, u.nation + 1);
    for (auto& w : wings) here_ = std::max(here_, w.nation + 1);
    at_war_.clear();
    if (!soviet_) for (int i = 1; i < here(); ++i) if (nations[size_t(i)].name == "Soviet Union") soviet_ = uint8_t(i);
    for (int i = 0; i < here(); ++i) if (nations[size_t(i)].foes) at_war_.push_back(i);
    eve_.assign(kNations, {});
    for (auto& t : timeline) if (!t.done && t.what == Turn::Enter && t.against && t.choice >= 0 && t.hour <= hour) eve_[t.nation].add(t.against);
    side_.assign(kNations, -1);
    int sides = 0;
    for (int i : at_war_) if (side_[size_t(i)] < 0 && sides < kSides) {
        for (int j : at_war_) if (friends(uint8_t(i), uint8_t(j))) side_[size_t(j)] = int8_t(sides);
        ++sides;
    }
    quiet_.assign(kNations, 0);
    for (int i : at_war_) { bool foe = false; for (int j : at_war_) foe |= enemies(uint8_t(i), uint8_t(j)) && !nations[size_t(j)].fallen; quiet_[size_t(i)] = !foe; }
    std::fill(std::begin(against_), std::end(against_), Nations{});
    for (int i : at_war_) if (side_[size_t(i)] >= 0) against_[side_[size_t(i)]] |= nations[size_t(i)].foes;
    threat_.resize(kNations), fear_.resize(kNations), dread_.resize(kNations), seen_.resize(kNations);
    felt_.resize(kNations);
    for (size_t i = 0; i < size_t(here_); ++i) if (nations[i].foes) {
        if (Span& s = felt_[i]; threat_[i].size() != n) threat_[i].assign(n, 0); else if (s.lo < s.hi) std::fill(threat_[i].begin() + std::max(0, s.lo), threat_[i].begin() + std::min(int32_t(n), s.hi), uint8_t(0));
        felt_[i] = {};
    } else threat_[i].clear(), fear_[i].clear(), dread_[i].clear(), seen_[i].clear();       // at peace again: nobody is feared any more
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (!u.inField()) continue;
        int16_t& s = slot_[size_t(u.cell)];
        if (s < 0) {
            s = int16_t(used_.size()), used_.push_back(u.cell);
            if (piles_.size() < used_.size()) piles_.emplace_back();
        }
        piles_[size_t(s)].push_back(int(i));
        for (int o : at_war_) if (nations[u.nation].foes.has(o)) {
            ++threat_[size_t(o)][size_t(u.cell)], felt_[size_t(o)].add(u.cell, ground->w + 1);
            for (int d = 0; d < 8; ++d) if (int c = ground->step(u.cell, d); c >= 0) ++threat_[size_t(o)][size_t(c)];
        }
    }
    // An army whose country is being overrun loses heart, and men who slip away home: up to 45 per cent. Invented.
    spirit_.assign(kNations, 1000);
    std::vector<int64_t> all(kNations), gone(kNations);
    for (auto& c : ground->cities) {
        uint8_t h = law[size_t(c.cell)];
        int64_t v = c.people * (c.capital ? 2 : 1);
        all[h] += v;
        if (!friends(h, owner[size_t(c.cell)])) gone[h] += v;
    }
    for (int i : at_war_) if (all[size_t(i)] > 0) spirit_[size_t(i)] = int16_t(1000 - 450 * gone[size_t(i)] / all[size_t(i)]);
    lend();
    stirred_ = false;
    for (auto& u : units) stirred_ |= !u.gone_() && (u.afoot || u.bound >= 0);
    regrouped_ = false;
    for (auto& u : units) regrouped_ |= u.origin >= 0;
    for (auto& q : hqs) regrouped_ |= q.own || q.was != Hq::kNever;
    under_.assign(hqs.size(), {});
    for (size_t i = 0; i < units.size(); ++i) if (!units[i].gone_())
        for (int h = units[i].hq, k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) under_[size_t(h)].push_back(int(i));
}

void Campaign::put(int i, int cell) {
    Unit& u = units[size_t(i)];
    auto mark = [&](int c, int by) {
        for (int o : at_war_) if (nations[u.nation].foes.has(o)) {
            auto& t = threat_[size_t(o)];
            felt_[size_t(o)].add(c, ground->w + 1);
            t[size_t(c)] = uint8_t(t[size_t(c)] + by);
            for (int d = 0; d < 8; ++d) if (int q = ground->step(c, d); q >= 0) t[size_t(q)] = uint8_t(t[size_t(q)] + by);
        }
    };
    if (slot_[size_t(u.cell)] >= 0) {
        auto& p = piles_[size_t(slot_[size_t(u.cell)])];
        if (auto it = std::find(p.begin(), p.end(), i); it != p.end()) p.erase(it), mark(u.cell, -1);
    }
    u.cell = cell >= 0 ? cell : u.cell;
    if (cell < 0) return;                                       // off the ground: on a train, or no more
    int16_t& s = slot_[size_t(cell)];
    if (s < 0) {
        s = int16_t(used_.size()), used_.push_back(cell);
        if (piles_.size() < used_.size()) piles_.emplace_back();
    }
    auto& p = piles_[size_t(s)];
    p.insert(std::lower_bound(p.begin(), p.end(), i), i);
    mark(cell, 1);
}

void Campaign::step() {
    weather(), rebuild(), believe();                                       // all that is not saved is worked out here, for a war read from a file as for one that goes on: raids at four change what is known, and air() at five read what had been believed before them
    if (!handovers.empty() || !guests.empty()) handOver();
    if (hour % 24 == 6) barracks();
    if (stirred_) stationed();
    if (reports) rims();                                        // a treaty signed between two hours moves the borders as well
    if (reports && (hour % 24 == 5 || estimates.empty())) reckon();
    if (reports) watchBorders(), service();
    if (player && hour % 24 == 5) noticed();
    history();
    if (schisms || !splits.empty()) rifts();
    if (!charges.empty() || !bridges.empty()) demolitions();
    if (lab && hour % 24 == 2) study();
    if (hour % 24 == 7 && !exercises.empty()) exercisesDay();
    if (hour % 24 == 7) supreme(), offensives(), resolved(), assemblies(), generals(), shoresOf(), succour(), comesAway(), coasts(), atSea();
    if (hour % 12 == 6) garrisons();
    arrivals();
    if (hour % 24 == 5) inTheAir();
    if (hour % 24 == 5 || zones_.empty()) air();
    broadside();
    if (sea && !landings.empty()) overTheSea();
    if (hour % 6 == 0 || hour == start) supplies();
    if (hour % 24 == 3) relay();
    if (hour % 24 == 3 && !docks.empty()) shipyards();
    if (hour % 3 == 0 || hour == start) look();
    else believe();
    if (hour % 24 == 4) allot();
    allies();
    begins();
    respond();
    command();
    fight();
    patrols();
    if (calms) calmly();
    move();
    hold();
    if (waits) tally();
    if (persons) careers();
    remember();
    spend();
    rest();
    if (hour % 24 == 5) cold();
    if (player && hour % 24 == 7) turns();
    if (waits && hour % 24 == 7) pooled();
    if (home && hour % 24 == 23) account(home);
    if (hour % 24 == 23) for (auto& k : lands) account(k);
    if (hour % 24 == 23) moreBooks();
    if (!orders.empty() && hour % 24 == 23) deliver();
    if (hour % 24 == 23) for (int n : at_war_) {
        const Nation& k = nations[size_t(n)];
        tolls.push_back({hour / 24, uint8_t(n), k.dead, k.prisoners, k.interned, k.scattered, k.tanksLost, k.planesLost});
    }
    ++hour;
    if (hour % 24 == 0) raiseWorks();                           // where the day turns, so that a war read from a file at any hour has the same
    sail();
    record();
    if (reports) rims();
}

// ---- Holding ground -------------------------------------------------------------------------------------------
void Campaign::take(int c, uint8_t n) {
    uint8_t& o = owner[size_t(c)];
    uint8_t to = n;
    if (uint8_t h = law[size_t(c)]; h != n && friends(n, h)) to = h;              // set free, not taken
    else if (h != n) for (int m : at_war_) if (friends(n, uint8_t(m)) && enemies(uint8_t(m), o) && nations[size_t(m)].start > nations[to].start) {
        bool there = false;                                     // the senior partner keeps it, if he is there to hold it
        for (int y = -4; y <= 4 && !there; ++y) for (int x = -4; x <= 4 && !there; ++x) {
            int qx = ground->x(c) + x, qy = ground->y(c) + y;
            there = qx >= 0 && qy >= 0 && qx < ground->w && qy < ground->h && owner[size_t(qy * ground->w + qx)] == m;
        }
        if (there) to = uint8_t(m);
    }
    if (o == to) return;
    if (ground->rail[size_t(c)]) track[size_t(c)] = uint8_t(std::min<int>(track[size_t(c)], int(50 * unit(ground->name(c), 3))));       // blown up in leaving
    if (int k = ground->city[size_t(c)]; k >= 0 && ground->cities[size_t(k)].suburb) stock[size_t(k)] = int16_t(stock[size_t(k)] / 4);        // its town falls, not Montegnée
    else if (k >= 0 && ground->cities[size_t(k)].people >= 60) {
        const City& q = ground->cities[size_t(k)];
        auto& e = say(Event::TownFalls, to, c, q.capital ? 3 : q.people >= 100 ? 2 : 1, english(q.name) + (to != country(q) ? " falls to " + nations[to].name : to != n ? " is freed by " + nations[n].name : " is retaken by " + nations[to].name));
        e.other = o;
        stock[size_t(k)] = int16_t(stock[size_t(k)] / 4);
    }
    if (persons) credit(c, o, to);
    o = to;
    ++version;
}

// Great towns raise a garrison from depots, police and volunteers when the enemy comes within a day or two.
void Campaign::garrisons() {
    if (!splits.empty()) militias();
    for (auto& c : ground->cities) {
        const uint8_t ours = country(c);
        if (!c.garrison || !war(ours) || owner[size_t(c.cell)] != ours) continue;
        bool near = false;
        for (auto& s : seen_[ours]) near |= ground->apart(s.first, c.cell) <= 12;
        if (!near) continue;
        std::string id = "garrison:" + c.name;
        if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.id == id; })) continue;
        int type = -1;
        for (size_t i = 0; i < types.size(); ++i) if (types[i].nation == ours && (type < 0 || (types[i].kind == Type::Fortress && types[size_t(type)].kind != Type::Fortress))) type = int(i);
        if (type < 0) continue;
        Unit u;
        u.id = id, u.name = c.name + " garrison", u.type = int16_t(type), u.nation = ours, u.cell = u.target = c.cell, u.mission = Mission::Hold;
        u.men = u.start = c.garrison, u.guns = int16_t(c.garrison / 300), u.experience = 420, u.dug = 300, u.cohesion = 850;
        nations[ours].start += u.men;
        enlist(std::move(u));
        say(Event::Garrison, ours, c.cell, 1, english(c.name) + " prepares to defend itself");
    }
}

void Campaign::hold() {
    // Under a battle of companies both sides may have men on a square, and its middle wanders. It changes hands when one side has been
    // alone there for some hours, and not each time somebody looks.
    std::vector<Claim> now;
    if (companies) for (size_t k = 0; k < used_.size(); ++k) {
        int who = -1;
        bool alone = true;
        for (int i : piles_[k]) if (const Unit& u = units[size_t(i)]; u.state == State::Away) {
            alone &= who < 0 || !enemies(u.nation, units[size_t(who)].nation);
            if (who < 0 && enemies(u.nation, owner[size_t(u.cell)])) who = i;
        }
        for (int i : piles_[k]) alone &= who < 0 || !enemies(units[size_t(i)].nation, units[size_t(who)].nation);
        if (who < 0 || !alone) continue;
        Claim c{units[size_t(who)].cell, units[size_t(who)].nation, 1};
        for (auto& o : claims) if (o.cell == c.cell && friends(o.nation, c.nation) && o.hours > 0) c.hours = int16_t(o.hours + 1);
        if (c.hours >= kClaim) take(c.cell, c.nation), c.hours = -kClaim;
        now.push_back(c);
    }
    for (auto& o : claims) if (o.hours < -1 && std::none_of(now.begin(), now.end(), [&](const Claim& c) { return c.cell == o.cell; })) now.push_back({o.cell, o.nation, int16_t(o.hours + 1)});
    claims = std::move(now);
    auto fresh = [&](int c) { return std::any_of(claims.begin(), claims.end(), [&](const Claim& k) { return k.cell == c && k.hours < 0; }); };
    // Where a division stands is its own, and the squares around it unless an enemy is as near.
    for (size_t k = 0; k < used_.size(); ++k) for (int i : piles_[k]) {
        const Unit& u = units[size_t(i)];
        if (!u.inField() || !war(u.nation) || u.state == State::Mobilising) continue;
        if (enemies(u.nation, owner[size_t(u.cell)]) && !(companies && u.state == State::Away)) {
            bool foe = false;
            for (int j : piles_[k]) foe |= enemies(u.nation, units[size_t(j)].nation);
            if (!foe) take(u.cell, u.nation);
        }
        if (hour % 3) continue;
        if (types[size_t(u.type)].kind == Type::Fortress || (u.hq >= 0 && hqs[size_t(u.hq)].stance == Stance::Demonstrate)) continue;
        if (!firm(u)) continue;                                 // shut in or on the run, it holds the ground under its feet and no more
        for (int d = 0; d < 8; ++d) {
            int c = ground->step(u.cell, d);
            if (c < 0 || !ground->land[size_t(c)] || !enemies(u.nation, owner[size_t(c)]) || !at(c).empty()) continue;
            if (ground->great[size_t(u.cell)] >> d & 1 && !frozenOver(u, u.cell, true)) continue;      // not over a great river
            if (fort(c) > 20) continue;
            if (u.mission != Mission::Attack && enemies(u.nation, law[size_t(c)]) && !enemies(u.nation, law[size_t(u.cell)])) continue;       // on guard at its own border
            bool contested = false;
            for (int e = 0; e < 8 && !contested; ++e) if (int q = ground->step(c, e); q >= 0) for (int j : at(q)) contested |= enemies(u.nation, units[size_t(j)].nation);
            if (!contested && !fresh(c)) take(c, u.nation);
        }
    }
    // Land nobody defends goes to the side that is moving in: border troops and police follow the army at a walk.
    if (hour % 3 != 1) return;
    std::vector<std::pair<int, uint8_t>> change;
    Nations offensive;
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].stance == Stance::Attack && !rests(int(h))) offensive.add(hqs[h].nation);
    const float roads_ = skies_ && !ground->hard.empty() ? float(season->get("wilderness", 25)) : 0;
    for (int c : seams().cells) {
        uint8_t o = owner[size_t(c)];
        const bool over = nations[o].fallen;                    // works without a garrison, and rivers, stop nobody then
        if (!o || !war(o) || threat_[o].empty()) continue;
        int sides[8], n = 0;
        for (int d = 0; d < 8; ++d) if (int q = ground->step(c, d); q >= 0 && enemies(o, owner[size_t(q)]) && (over || !(ground->great[size_t(c)] >> d & 1))) sides[n++] = q;
        if (n && fresh(c)) continue;
        if (!n || (fort(c) > 20 && !over && n < 6)) continue;            // works stop police and border guards, until they are left behind
        // Any defender within 24 km keeps it; the taker must have troops within 50 km, unless it is a corner left behind.
        bool kept = false;
        for (int y = -3; y <= 3 && !kept; ++y) for (int x = -3; x <= 3 && !kept; ++x) {
            int qx = ground->x(c) + x, qy = ground->y(c) + y;
            if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h) continue;
            for (int j : at(qy * ground->w + qx)) if (const Unit& u = units[size_t(j)]; friends(o, u.nation) && u.state != State::Mobilising) kept |= firm(u) || u.next == c || std::max(std::abs(x), std::abs(y)) == 0;
        }
        if (kept) continue;
        uint8_t who = owner[size_t(sides[int(unit(ground->name(c), 4) * float(n)) % n])];
        if (nations[who].warSince < 0 || nations[who].fallen) continue;              // there is nobody left to come back: in the winter of 1939 Lodz and Cracow went to a Poland without a single soldier
        const bool back = friends(who, law[size_t(c)]) && n >= 2 && !offensive.has(o);                // its own land, given up again
        if (!offensive.has(who) && n < 6 && !back && !over) continue;          // the defender does not send police into the enemy's rear
        // In a country at war with itself every village has people of its own side with rifles: it changes hands when a column comes by, not because the next one has.
        const bool own = !splits.empty() && !over && otherHalf(o) == who;
        bool army = own ? n >= 7 : n >= 5 || nations[o].fallen || back;
        const int near_ = own ? 3 : 6;
        for (int y = -near_; y <= near_ && !army; ++y) for (int x = -near_; x <= near_ && !army; ++x) {
            int qx = ground->x(c) + x, qy = ground->y(c) + y;
            if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h) continue;
            for (int j : at(qy * ground->w + qx)) army |= enemies(o, units[size_t(j)].nation) && units[size_t(j)].mission == Mission::Attack;
        }
        if (!army && n >= 3 && !own) {                          // nobody at all for 80 km: the border guard walks in
            army = true;
            for (int y = -10; y <= 10 && army; ++y) for (int x = -10; x <= 10 && army; ++x) {
                int qx = ground->x(c) + x, qy = ground->y(c) + y;
                if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h) continue;
                for (int j : at(qy * ground->w + qx)) army &= !friends(o, units[size_t(j)].nation);
            }
        }
        if (!army) continue;
        if (ground->pact[size_t(c)] && soviet_ && enemies(o, soviet_) && who != soviet_) continue;              // that side of the line is for the Soviet Union
        bool city = ground->city[size_t(c)] >= 0 && ground->cities[size_t(ground->city[size_t(c)])].people >= 200;
        // Police and border guards go by road, and as far as somebody can feed them: into a wilderness in the snow nobody follows the army by himself.
        float follows = 1;
        if (roads_ > 0 && !(ground->south() && ground->desert[size_t(c)])) { const Soil& s = soil(c); follows = std::min(1.0f, float(ground->hard[size_t(c)] + ground->earth[size_t(c)]) / roads_) * float(s.foot) / 100 * (haul[size_t(sides[0])] >= 0 && haul[size_t(sides[0])] < 250 ? 1.0f : 0.25f); }
        if (unit(ground->name(c), 5) < float(n) * follows * (nations[o].fallen ? 0.14f : city ? 0.02f : 0.07f)) change.push_back({c, who});
    }
    for (auto [c, n] : change) take(c, n);
}

// Works, or a town with something left in its stores.
bool Campaign::behindWalls(const Unit& u) const {
    const int k = ground->city[size_t(u.cell)];
    return fort(u.cell) > 20 || (k >= 0 && stock[size_t(k)] > 0 && ground->cities[size_t(k)].people >= 80);
}
constexpr int kAtHome = 200;                                    // of a thousand, what being shut in takes from the heart of a formation in its own country. Ours
int Campaign::heart(const Unit& u) const {
    const int most = !splits.empty() && splitOf(u.nation) && splitOf(law[size_t(u.cell)]) == splitOf(u.nation) ? kAtHome : 450;        // shut in among people who speak as they do, with bread: Oviedo, Teruel, Belchite
    return std::max(150, spirit_[u.nation] - u.weary / 2 - u.spent / 2 - (behindWalls(u) ? (u.cut > 48 ? 150 : 0) : std::clamp((u.cut - 24) * 3, 0, most)));
}

// What weeks of battle take [all ours; tried on Poland and on the west of 1940 together, docs/prewar.md 5.6a].
constexpr int kSpends = 6;                                      // thousandths an hour of battle leaves behind: half of it is off the most cohesion a division can have
constexpr int kSpent = 900;                                     // and no more than this
constexpr int kMends = 1;                                       // an hour out of the line gives back, from the second day on; twice that where its army rests
constexpr int kEmpty = 240;                                     // days until a column that is shut in has eaten the villages about it empty, a division of three times as many men in half of that. In Spain nobody was starved out in the open: the civil guards of Santa María de la Cabeza held out for eight months, Oviedo for three, the 43rd Division under the Pyrenees for two (memory). Ours
constexpr int kVillages = 200;                                  // of Unit::supply, what the country about it gives a small column: a day and a half. Ours
constexpr int kLay = 72;                                        // hours out of the line until men from the depots join it
constexpr int kGreen = 350;                                     // what those know, as in economy.cpp
// ---- Rest, wear and supply used ------------------------------------------------------------------------------
void Campaign::rest() {
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.gone_()) continue;
        if (u.state == State::Away) {                           // its companies tire, dig and lose heart in their battle; bread is eaten here
            if (!companies) continue;
            u.supply = int16_t(std::max(0, u.supply - 6)), u.toll += u.lost, u.lost = 0;
            if (u.cut > 72 && u.supply == 0 && u.cohesion < 130) leave(u, State::Captured, 85);
            continue;
        }
        if (u.state == State::Mobilising && hour >= u.ready) { u.state = State::Ready; const bool back = u.home; if (back) u.home = false, u.men = u.start; if (waits && (!back || u.hq < 0)) newly(u); }
        // The date in the data is when it can fight, at the front: it leaves its garrison by rail some days before.
        if (u.state == State::Mobilising && !u.home && hour >= u.ready - 60 && u.hq >= 0 && war(u.nation) && !u.held && !(waits && u.nation == player && rests(u.hq))) {
            int army = -1;
            for (int h = u.hq; h >= 0 && army < 0; h = hqs[size_t(h)].parent) if (hqs[size_t(h)].level <= 2 && hqs[size_t(h)].cell >= 0) army = h;
            if (army >= 0 && ground->apart(hqs[size_t(army)].cell, u.cell) > 10) { u.state = State::Ready; if (!entrain(int(i), hqs[size_t(army)].cell)) u.state = State::Mobilising; }
        }
        const bool must = u.state == State::Withdrawing || u.mission == Mission::Withdraw || u.mission == Mission::Refuge || u.cut > 0;
        // With its last enemy gone an army lives as in peace.
        const bool at_war = war(u.nation) && !quiet_[u.nation], moving = (u.next >= 0 && (must || !night())) || u.state == State::OnTrain, carried = u.state == State::OnTrain || u.state == State::OnShip, fighting = u.lost > 0;
        const Type& t = types[size_t(u.type)];
        const bool touched = at_war && hostileNear(u.cell, u.nation) > 0 && u.inField();
        if (at_war && u.state != State::Mobilising) {
            // What the columns carry lasts a week of bread and oats, three days of fighting, 300 km for lorries. Invented.
            u.supply = int16_t(std::max(0, u.supply - (carried ? 3 : moving && !t.motorised ? 15 : 6)));
            if (moving && u.inField()) u.fuel = int16_t(std::max(0, u.fuel - (t.motorised ? 22 : 10)));
            if (fighting) u.ammo = int16_t(std::max(0, u.ammo - 15));
        }
        if (moving && u.inField()) u.fatigue = int16_t(std::min(1000, u.fatigue + (t.motorised ? 6 : 10) + (night() ? 5 : 0)));
        else u.fatigue = int16_t(std::max(0, u.fatigue - (fighting ? 0 : touched ? 12 : 22)));
        if (fighting) u.fatigue = int16_t(std::min(1000, u.fatigue + 8));
        // A night brings back wind and order, and not what weeks of battle take: the best men, horses, engines, nerves. That comes back out of the line, in as many weeks.
        u.lay = int16_t(!at_war || (!touched && !moving && !fighting && u.inField() && u.cut == 0) ? std::min(1000, u.lay + 1) : 0);
        if (fighting) u.spent = int16_t(std::min(kSpent, u.spent + kSpends)); else if (u.lay > 24) u.spent = int16_t(std::max(0, u.spent - kMends * (dutyOf(u) == Duty::Rest ? 2 : 1)));
        // Cohesion comes back with rest and food, faster in good troops, and leaks away without supply.
        // Shut in, it loses heart day by day: slowly behind walls with stores, soon in the open.
        const bool walls = behindWalls(u);
        const int most = at_war ? heart(u) : 1000;
        if (u.cohesion > most) u.cohesion = int16_t(std::max(most, u.cohesion - (walls ? hour % 2 : 3)));
        if (!fighting && u.cohesion < most) {
            float back = (touched ? 4.0f : moving ? 7.0f : 15.0f) * (0.6f + float(u.experience) / 1300) * std::min(1.0f, float(stores(u)) / 350);
            if (u.cut > 24) back *= 0.5f;
            u.cohesion = int16_t(std::min(most, u.cohesion + draw(back, int(i), 6)));
        }
        // A column of two or three thousand in its own country eats in the villages, shut in or not: Huesca, Oviedo and Teruel held out for months. It has no shells from there.
        // A division finds half of that. Day by day there is less, until the country about it is eaten empty.
        if (!splits.empty() && splitOf(u.nation) && splitOf(law[size_t(u.cell)]) == splitOf(u.nation)) {
            const bool small = t.men < Schism::kDivision;
            const int days = small ? kEmpty : kEmpty / 2, most = small ? kVillages : kVillages / 2;
            u.supply = std::max<int16_t>(u.supply, int16_t(most * std::max(0, days * 24 - u.cut) / (days * 24)));
        }
        if (u.supply == 0 && at_war) u.cohesion = int16_t(std::max(0, u.cohesion - 4));
        if (u.inField() && u.next < 0 && u.assault < 0) u.dug = int16_t(std::min(1000, u.dug + (skies_ ? draw(float(touched ? 10 : 6) * digs(u.cell), int(i), 93) : touched ? 10 : 6)));
        else if (moving) u.dug = 0;
        // Workshops: a third of the broken tanks a day, when the ground was held.
        if (u.broken > 0 && !fighting) { int r = std::min<int>(u.broken, draw(float(u.broken) * 0.014f, int(i), 7)); u.broken = int16_t(u.broken - r), u.tanks = int16_t(u.tanks + r); }
        // Men from the depots join a division that has lain out of the line for some days, not far from a railway; they know less than those they replace.
        if (hour % 24 == 23 && at_war && u.lay >= kLay && haul[size_t(u.cell)] >= 0 && haul[size_t(u.cell)] <= 100 && u.state != State::Mobilising && u.state != State::OnShip && u.cut == 0 && u.supply > 400 && u.men < u.start) {
            int n = std::min<int>(u.start - u.men, nations[u.nation].replace * crafts(u.nation, research::Heal) / 1000);
            if (Country* k = books(u.nation)) {                 // those the depots of his front have sent
                auto& d = k->depot[k->frontOf(u.cell)];
                n = int(std::min<int64_t>(n, d.men)), d.men -= n;
            }
            else if (FarHost* h = arrays && ground->sheet(u.cell) ? const_cast<FarHost*>(farHost(u.nation)) : nullptr) n = std::max(0, std::min(n, h->calls)), h->calls -= n;       // orbat.cpp
            else if (Split::Chest* q = splits.empty() ? nullptr : chestOf(u.nation)) n = std::max(0, std::min(n, q->men)), q->men -= n;
            if (n > 0) u.experience = int16_t((int64_t(u.experience) * u.men + int64_t(std::min<int>(u.experience, kGreen)) * n) / (u.men + n));
            u.men += n;
        }
        if (u.state == State::Withdrawing || u.state == State::Routed) if (u.cohesion > 520 && !touched) u.state = State::Ready;
        u.toll += u.lost, u.lost = 0;
        // Shut in for days, without bread or cartridges and past caring: it gives up, attacked or not.
        if (at_war && u.inField() && u.cut > 72 && u.supply == 0 && u.cohesion < 130) { leave(u, State::Captured, 85); continue; }
        // Stragglers: on forced retreats by night and through broken country a division melts a little every day.
        if (at_war && must && moving && spirit_[u.nation] < 900) {
            int n = draw(float(u.men) * float(1000 - spirit_[u.nation]) / 1000 * 0.0016f, int(i), 8);
            u.men -= n, u.toll += n, nations[u.nation].prisoners += n;
        }
        // Face the nearest enemy it knows of.
        if (touched) {
            int fx = 0, fy = 0;
            for (int d = 0; d < 8; ++d) if (int c = ground->step(u.cell, d); c >= 0) for (int j : at(c)) if (enemies(u.nation, units[size_t(j)].nation)) fx += kDx[d], fy += kDy[d];
            if (fx || fy) u.facing = int8_t(int(std::lround(std::atan2(double(fy), double(fx)) / 0.78539816339744831) + 8) & 7);
        } else if (u.next >= 0) u.facing = int8_t(ground->direction(u.cell, u.next));
        if (hour % 6 == 0) {                                    // squares of front it answers for: those no friend stands nearer to
            int f = 0;
            for (int d = 0; d < 8 && touched; ++d) if (int c = ground->step(u.cell, d); c >= 0 && hostileNear(c, u.nation) > 0) ++f;
            u.front = int8_t(f);
        }
    }
    // A nation falls when its army in the field is gone: when what still fights is no more than a division or two, of a million men that is two
    // in a hundred. In Poland the last were Group Polesie, some 17,000 men, by Kock on 6 October. With five in a hundred, as it was before,
    // whole pockets that still fought were written off.
    if (hour % 6 == 0) for (int n : at_war_) {
        Nation& k = nations[size_t(n)];
        if (k.fallen || k.start <= 0 || n >= kFar) continue;    // of a power beyond Europe only a part of the army is on the map: there its government decides it
        int64_t men = 0;
        for (auto& u : units) if (u.nation == n && !u.gone_()) men += types[size_t(u.type)].kind == Type::Fortress && ground->city[size_t(u.cell)] < 0 ? u.men / 4 : u.men;
        int lost = k.dead + k.prisoners + k.interned;
        if (men * 100 < int64_t(k.start) * 2 && lost * 2 > k.start) k.fallen = true, rearGoes(uint8_t(n), k.rearLeft, false), say(Event::Fallen, uint8_t(n), -1, 3, k.name + ": the last organised resistance ends"), affairs ? goAbroad(uint8_t(n), true) : void();
    }
    // The trains of a country that has given up stop where they are: four Belgian divisions rode on, one of them for days before a full line.
    for (auto& u : units) if (u.state == State::OnTrain && nations[u.nation].fallen) u.train = Rail::None, u.state = State::Ready, u.wait = 0, u.gone = 0, u.path.clear(), u.mission = Mission::Hold, u.target = u.cell, put(int(&u - units.data()), u.cell);
    // Whoever comes out of a battle after his country's armistice goes home like the others: there is nobody left to take him.
    for (auto& u : units) if (!u.gone_() && u.inField() && u.state != State::Away && nations[u.nation].fallen && !nations[u.nation].foes && !truce(u.nation)) disband(u), put(int(&u - units.data()), -1);
    for (auto& u : units) if (!u.gone_() && u.inField() && u.state != State::Away && nations[u.nation].fallen && !truce(u.nation) && !(owner[size_t(u.cell)] != u.nation && friends(u.nation, owner[size_t(u.cell)]))) u.endCell = u.cell, u.endHour = hour, u.state = State::Captured, u.toll += u.men, nations[u.nation].prisoners += u.men, u.men = 0;
}

void Campaign::rearGoes(uint8_t who, int men, bool interned) {
    Nation& n = nations[who];
    men = std::min(men, n.rearLeft), n.rearLeft -= men;
    if (interned) n.interned += men;
    else n.prisoners += men * 7 / 10, n.scattered += men - men * 7 / 10;                 // invented, a little better than a broken division's
}

// The garrison of a town that holds takes in what is left of beaten divisions near by. Warsaw's defenders grew that way from some
// 25,000 on 8 September to about 120,000, Modlin's to 30,000: mostly remains of the armies Lodz, Modlin, Poznan and Pomorze.
int Campaign::rally(const Unit& u, int men) {
    Unit* best = nullptr;
    int far = 9;                                                // 70 km: three nights on foot. Invented, as is the share of them that gets there
    for (Unit& o : units) if (o.inField() && o.nation == u.nation && &o != &u && stronghold(o.cell) && (types[size_t(o.type)].kind == Type::Fortress || o.id.rfind("garrison:", 0) == 0) && o.cohesion > 125) if (int d = ground->apart(o.cell, u.cell); d < far) far = d, best = &o;
    if (!best) return 0;
    const int come = int(int64_t(men) * (best->cut > 24 ? 35 : 70) * (12 - far) / 1200);
    best->men += come, best->start += come;
    return come;
}

void Campaign::leave(Unit& u, State end, int percent) {
    if (!landings.empty() && end != State::Interned && rearGuard(u, percent)) return;        // most of it is in the ships already
    Nation& n = nations[u.nation];
    if (end != State::Interned) shareLoss(int(&u - units.data()), float(percent) / 100, true);
    rearGoes(u.nation, int(int64_t(n.rear) * u.start / std::max(1, n.start)), end == State::Interned);
    int taken = u.men * percent / 100;
    Split::Chest* chest = splits.empty() || end == State::Interned ? nullptr : chestOf(u.nation);
    if (chest) taken = taken * 2 / 5;                           // in their own country, among people who speak as they do, most of those who are cut off get away. Ours
    if (end == State::Interned) n.interned += u.men;
    else {
        const int dead = (u.men - taken) / 5, away = u.men - taken - dead;
        const int on = rally(u, away);                          // some find their way to a town that still holds; the others throw away their uniforms and go home
        n.prisoners += taken, n.dead += dead, n.scattered += chest ? (away - on) / 4 : away - on;
        if (chest) chest->men += (away - on) * 3 / 4;           // and come back to a depot
    }
    n.tanksLost += u.tanks + u.broken;
    say(end == State::Interned ? Event::Interned : Event::Lost, u.nation, u.cell, types[size_t(u.type)].men >= 9000 ? 1 : 0, u.name + (end == State::Interned ? " crosses the border and is interned" : end == State::Captured ? " lays down its arms" : " is destroyed")).unit = int(&u - units.data());
    u.toll += u.lost + u.men;                                   // with what the last hour cost
    u.lost = u.men, u.men = 0, u.tanks = u.broken = u.guns = 0;
    u.endCell = u.cell, u.endHour = hour;
    put(int(&u - units.data()), -1);
    u.state = end, u.next = u.assault = -1, u.path.clear(), u.train = Rail::None;
}
}  // namespace campaign
