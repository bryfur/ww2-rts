// The hour: history, ownership, rest, and the small tools everything else uses.
#include "campaign.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace campaign {

float Campaign::unit(int who, int purpose, int k) const {
    uint64_t h = seed * 0x9e3779b97f4a7c15ull ^ (uint64_t(uint32_t(hour)) << 32 | uint32_t(who)) * 0xbf58476d1ce4e5b9ull ^ (uint64_t(uint32_t(purpose)) << 32 | uint32_t(k)) * 0x94d049bb133111ebull;
    h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull, h ^= h >> 27, h *= 0x94d049bb133111ebull, h ^= h >> 31;
    return float(h >> 40) / 16777216.0f;
}
int Campaign::draw(float e, int who, int purpose, int k) const {        // rounds up or down by chance, so small rates add up
    if (e <= 0) return 0;
    float f = std::floor(e);
    return int(f) + (unit(who, purpose, k) < e - f);
}

std::string dateOf(int day) {
    static const char* names[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int m = 8, y = 1939;
    for (;;) {
        int n = days[m] + (m == 1 && y % 4 == 0);
        if (day < n) return std::to_string(day + 1) + " " + names[m] + " " + std::to_string(y);
        day -= n;
        if (++m == 12) m = 0, ++y;
    }
}

void Campaign::begin() {
    const size_t n = ground->size();
    owner = ground->home;
    track.assign(n, 100), trains.assign(n, 0), flow.assign(n, 0), haul.assign(n, 0);
    known.assign(kNations, {});
    hour = 4;                                                   // the first shots fell at a quarter to five
    for (auto& u : units) {
        u.target = u.cell, u.wait = 0;
        u.state = u.ready > hour ? State::Mobilising : State::Ready;
        nations[u.nation].start += u.men;
    }
    for (auto& w : wings) w.zone = -1;
    index();
    if (home) muster();
}

// Everything that can be worked out from the saved state.
void Campaign::index() {
    const size_t n = ground->size();
    if (slot_.size() != n) slot_.assign(n, -1), piles_.clear(), used_.clear();
    if (zones_.empty()) zonesWide_ = ground->w / kZone + 1, zonesHigh_ = ground->h / kZone + 1, zones_.assign(size_t(zonesWide_ * zonesHigh_), {});
    for (int c : used_) slot_[size_t(c)] = -1;
    used_.clear();
    for (auto& p : piles_) p.clear();
    if (edge_.empty()) for (int c : ground->landCells) for (int d = 0; d < 8; d += 2)
        if (int o = ground->step(c, d); o >= 0 && ground->land[size_t(o)] && ground->home[size_t(o)] != ground->home[size_t(c)]) edge_.push_back({c, o});
    at_war_.clear();
    if (!soviet_) for (int i = 1; i < kNations; ++i) if (nations[size_t(i)].name == "Soviet Union") soviet_ = uint8_t(i);
    for (int i = 0; i < kNations; ++i) if (nations[size_t(i)].foes) at_war_.push_back(i);
    side_.assign(kNations, -1);
    int sides = 0;
    for (int i : at_war_) if (side_[size_t(i)] < 0 && sides < kSides) {
        for (int j : at_war_) if (friends(uint8_t(i), uint8_t(j))) side_[size_t(j)] = int8_t(sides);
        ++sides;
    }
    std::fill(std::begin(against_), std::end(against_), 0);
    for (int i : at_war_) if (side_[size_t(i)] >= 0) against_[side_[size_t(i)]] |= nations[size_t(i)].foes;
    threat_.resize(kNations), fear_.resize(kNations), dread_.resize(kNations), seen_.resize(kNations);
    for (int i : at_war_) threat_[size_t(i)].assign(n, 0);
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (!u.inField()) continue;
        int16_t& s = slot_[size_t(u.cell)];
        if (s < 0) {
            s = int16_t(used_.size()), used_.push_back(u.cell);
            if (piles_.size() < used_.size()) piles_.emplace_back();
        }
        piles_[size_t(s)].push_back(int(i));
        for (int o : at_war_) if (nations[u.nation].foes >> o & 1) {
            ++threat_[size_t(o)][size_t(u.cell)];
            for (int d = 0; d < 8; ++d) if (int c = ground->step(u.cell, d); c >= 0) ++threat_[size_t(o)][size_t(c)];
        }
    }
    // An army whose country is being overrun loses heart, and men who slip away home: up to 45 per cent. Invented.
    spirit_.assign(kNations, 1000);
    std::vector<int64_t> all(kNations), gone(kNations);
    for (auto& c : ground->cities) {
        uint8_t h = ground->home[size_t(c.cell)];
        int64_t v = c.people * (c.capital ? 2 : 1);
        all[h] += v;
        if (!friends(h, owner[size_t(c.cell)])) gone[h] += v;
    }
    for (int i : at_war_) if (all[size_t(i)] > 0) spirit_[size_t(i)] = int16_t(1000 - 450 * gone[size_t(i)] / all[size_t(i)]);
    under_.assign(hqs.size(), {});
    for (size_t i = 0; i < units.size(); ++i) if (!units[i].gone_())
        for (int h = units[i].hq, k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) under_[size_t(h)].push_back(int(i));
}

void Campaign::put(int i, int cell) {
    Unit& u = units[size_t(i)];
    auto mark = [&](int c, int by) {
        for (int o : at_war_) if (nations[u.nation].foes >> o & 1) {
            auto& t = threat_[size_t(o)];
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
    index();
    history();
    if (hour % 12 == 6) garrisons();
    arrivals();
    if (hour % 24 == 5 || zones_.empty()) air();
    if (hour % 6 == 0 || hour == 4) supplies();
    if (hour % 3 == 0 || hour == 4) look();
    else believe();
    command();
    fight();
    move();
    hold();
    rest();
    if (home && hour % 24 == 23) account();
    ++hour;
}

// ---- History --------------------------------------------------------------------------------------------------
namespace {
std::string low(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool contains(const std::string& s, std::initializer_list<const char*> w) {
    for (auto* q : w) if (s.find(q) != std::string::npos) return true;
    return false;
}
}  // namespace

// Conditions are plain words. What can be judged from this war is: whether the countries named are fighting, and whether
// one is not an enemy. The player's own choices never happen by themselves. The rest is taken as history had it.
bool Campaign::meets(const Turn& t) const {
    std::string s = low(t.condition);
    if (contains(s, {"player's choice"})) return false;
    bool named = false, fighting = false;
    for (int i = 1; i < kNations; ++i) {
        std::string n = low(nations[size_t(i)].name);
        if (n.empty() || s.find(n) == std::string::npos) continue;
        if (s.find("no war with " + n) != std::string::npos) { if (enemies(t.nation, uint8_t(i))) return false; continue; }
        named = true, fighting |= nations[size_t(i)].foes != 0 && !nations[size_t(i)].fallen;
    }
    return !named || fighting || !contains(s, {"at war", "invaded", "attacks", "fighting"});
}

void Campaign::happen(Turn& t) {
    t.done = 1;
    Nation& a = nations[t.nation];
    // What the notes tell of a country at war (a capital that falls, an army that gives up) is for this war to decide.
    if (t.what == Turn::Note && a.foes) return;
    say(-1, a.name + ": " + t.text);
    if ((t.what != Turn::War && t.what != Turn::Enter) || !t.against) return;
    Nation& b = nations[t.against];
    for (Nation* n : {&a, &b}) if (!n->foes) {
        n->warSince = hour;
        known[size_t(n - nations.data())].assign(units.size(), {});
    }
    a.foes |= 1ull << t.against, b.foes |= 1ull << t.nation;
    a.friends &= ~(1ull << t.against), b.friends &= ~(1ull << t.nation);
    // Peacetime intelligence: about half of what stands within 100 km of the border, roughly right.
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        for (auto [me, it] : {std::pair{t.nation, t.against}, {t.against, t.nation}}) {
            if (u.nation != it || !u.inField() || unit(int(i), 1, me) > 0.55f) continue;
            for (int r = 1; r <= 12; ++r) {
                bool near = false;
                for (int d = 0; d < 8 && !near; ++d) {
                    int x = ground->x(u.cell) + kDx[d] * r, y = ground->y(u.cell) + kDy[d] * r;
                    near = x >= 0 && y >= 0 && x < ground->w && y < ground->h && friends(me, owner[size_t(y * ground->w + x)]) && owner[size_t(y * ground->w + x)];
                }
                if (near) { known[me][i] = {u.cell, hour, int16_t(power(u, false) * (0.7f + 0.6f * unit(int(i), 2, me)) * 10)}; break; }
            }
        }
    }
    index();
}

void Campaign::history() {
    for (auto& t : timeline) {
        if (t.done) continue;
        // The war begins before dawn; notes were delivered later in the day.
        int due = t.hour + (t.what == Turn::War ? 11 : 4);
        bool early = false;
        if (hour < due && t.what == Turn::Enter && t.against && contains(low(t.fallback), {"at once", "early", "collapse", "falls"}) && t.hour - hour < 40 * 24) {
            int64_t left = 0;                                   // the victim is already beaten
            for (auto& u : units) if (u.nation == t.against && !u.gone_()) left += u.men;
            early = nations[t.against].foes && nations[t.against].start > 0 && left * 100 < int64_t(nations[t.against].start) * 35;
            // Or its capital has been lost for two days.
            for (auto& q : ground->cities) if (q.capital && q.country == t.against && enemies(q.country, owner[size_t(q.cell)]))
                for (auto& e : events) early |= e.cell == q.cell && e.hour <= hour - 48 && e.hour >= 0 && e.text.find(" falls to ") != std::string::npos;
        }
        if (hour < due && !early) continue;
        if ((t.what == Turn::War || t.what == Turn::Enter) && !early && !meets(t)) {
            t.done = 2;
            say(-1, nations[t.nation].name + " does not act: \"" + t.text + "\" needed \"" + t.condition + "\"");
            continue;
        }
        happen(t);
    }
}

// ---- Holding ground -------------------------------------------------------------------------------------------
void Campaign::take(int c, uint8_t n) {
    uint8_t& o = owner[size_t(c)];
    uint8_t to = n;
    if (uint8_t h = ground->home[size_t(c)]; h != n && friends(n, h)) to = h;              // set free, not taken
    else if (h != n) for (int m : at_war_) if (friends(n, uint8_t(m)) && enemies(uint8_t(m), o) && nations[size_t(m)].start > nations[to].start) to = uint8_t(m);    // the senior partner keeps it
    if (o == to) return;
    if (ground->rail[size_t(c)]) track[size_t(c)] = uint8_t(std::min<int>(track[size_t(c)], int(50 * unit(c, 3))));       // blown up in leaving
    if (int k = ground->city[size_t(c)]; k >= 0 && ground->cities[size_t(k)].people >= 60) {
        const City& q = ground->cities[size_t(k)];
        say(c, q.name + (to == q.country ? " is retaken by " : " falls to ") + nations[to].name);
        stock[size_t(k)] = int16_t(stock[size_t(k)] / 4);
    }
    o = to;
    ++version;
}

// Great towns raise a garrison from depots, police and volunteers when the enemy comes within a day or two.
void Campaign::garrisons() {
    for (auto& c : ground->cities) {
        if (!c.garrison || !war(c.country) || owner[size_t(c.cell)] != c.country) continue;
        bool near = false;
        for (auto& s : seen_[c.country]) near |= ground->apart(s.first, c.cell) <= 12;
        if (!near) continue;
        std::string id = "garrison:" + c.name;
        if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.id == id; })) continue;
        int type = -1;
        for (size_t i = 0; i < types.size(); ++i) if (types[i].nation == c.country && (type < 0 || (types[i].kind == Type::Fortress && types[size_t(type)].kind != Type::Fortress))) type = int(i);
        if (type < 0) continue;
        Unit u;
        u.id = id, u.name = c.name + " garrison", u.type = int16_t(type), u.nation = c.country, u.cell = u.target = c.cell, u.mission = Mission::Hold;
        u.men = u.start = c.garrison, u.guns = int16_t(c.garrison / 300), u.experience = 420, u.dug = 300, u.cohesion = 850;
        nations[c.country].start += u.men;
        enlist(std::move(u));
        say(c.cell, c.name + " prepares to defend itself");
    }
}
void Campaign::enlist(Unit u) {
    units.push_back(std::move(u));
    for (auto& k : known) if (!k.empty()) k.resize(units.size());
    index();
}

// New divisions, and those that cross the sea. Both have a date in the data, and happen if the land is still theirs.
void Campaign::arrivals() {
    if (hour % 24 != 6) return;
    for (auto& u : later) {
        if (home && u.nation == home.nation && !home.kinds[size_t(u.type)].empty()) continue;       // its country forms it, when it can
        if (hour / 24 != u.ready / 24 || nations[u.nation].fallen || !friends(u.nation, owner[size_t(u.cell)])) continue;
        nations[u.nation].start += u.men;
        enlist(u);
        if (war(u.nation)) say(u.cell, u.name + " is ready for the field");
    }
    for (auto& p : passages) {
        if (hour / 24 != p.hour / 24) continue;
        Unit& u = units[size_t(p.unit)];
        const uint8_t there = owner[size_t(p.cell)];
        if (!u.inField() || u.held || !war(u.nation) || !friends(u.nation, there) || nations[there].fallen) continue;
        put(p.unit, p.cell);
        u.target = p.cell, u.next = -1, u.path.clear(), u.mission = Mission::Hold, u.state = State::Ready, u.dug = 0;
        say(p.cell, u.name + " has crossed to " + nations[there].name);
    }
}

void Campaign::hold() {
    // Where a division stands is its own, and the squares around it unless an enemy is as near.
    for (size_t k = 0; k < used_.size(); ++k) for (int i : piles_[k]) {
        const Unit& u = units[size_t(i)];
        if (!u.inField() || !war(u.nation) || u.state == State::Mobilising) continue;
        if (enemies(u.nation, owner[size_t(u.cell)])) take(u.cell, u.nation);
        if (hour % 3) continue;
        if (types[size_t(u.type)].kind == Type::Fortress || (u.hq >= 0 && hqs[size_t(u.hq)].stance == Stance::Demonstrate)) continue;
        for (int d = 0; d < 8; ++d) {
            int c = ground->step(u.cell, d);
            if (c < 0 || !ground->land[size_t(c)] || !enemies(u.nation, owner[size_t(c)]) || !at(c).empty()) continue;
            if (ground->great[size_t(u.cell)] >> d & 1) continue;                       // not over a great river
            if (ground->fort[size_t(c)] > 20) continue;
            bool contested = false;
            for (int e = 0; e < 8 && !contested; ++e) if (int q = ground->step(c, e); q >= 0) for (int j : at(q)) contested |= enemies(u.nation, units[size_t(j)].nation);
            if (!contested) take(c, u.nation);
        }
    }
    // Land nobody defends goes to the side that is moving in: border troops and police follow the army at a walk.
    if (hour % 3 != 1) return;
    std::vector<std::pair<int, uint8_t>> change;
    uint64_t offensive = 0;
    for (auto& h : hqs) if (h.stance == Stance::Attack) offensive |= 1ull << h.nation;
    for (int c : ground->landCells) {
        uint8_t o = owner[size_t(c)];
        if (!o || !war(o) || threat_[o].empty() || ground->fort[size_t(c)] > 20) continue;
        int sides[8], n = 0;
        for (int d = 0; d < 8; ++d) if (int q = ground->step(c, d); q >= 0 && enemies(o, owner[size_t(q)]) && !(ground->great[size_t(c)] >> d & 1)) sides[n++] = q;
        if (!n) continue;
        // Any defender within 24 km keeps it; the taker must have troops within 50 km, unless it is a corner left behind.
        bool kept = false;
        for (int y = -3; y <= 3 && !kept; ++y) for (int x = -3; x <= 3 && !kept; ++x) {
            int qx = ground->x(c) + x, qy = ground->y(c) + y;
            if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h) continue;
            for (int j : at(qy * ground->w + qx)) kept |= friends(o, units[size_t(j)].nation) && units[size_t(j)].state != State::Mobilising;
        }
        if (kept) continue;
        uint8_t who = owner[size_t(sides[int(unit(c, 4) * float(n)) % n])];
        if (nations[who].warSince < 0) continue;
        const bool back = friends(who, ground->home[size_t(c)]) && n >= 2 && !(offensive >> o & 1);                // its own land, given up again
        if (!(offensive >> who & 1) && n < 6 && !back) continue;          // the defender does not send police into the enemy's rear
        bool army = n >= 5 || nations[o].fallen || back;
        for (int y = -6; y <= 6 && !army; ++y) for (int x = -6; x <= 6 && !army; ++x) {
            int qx = ground->x(c) + x, qy = ground->y(c) + y;
            if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h) continue;
            for (int j : at(qy * ground->w + qx)) army |= enemies(o, units[size_t(j)].nation) && units[size_t(j)].mission == Mission::Attack;
        }
        if (!army && n >= 3) {                                  // nobody at all for 80 km: the border guard walks in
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
        if (unit(c, 5) < float(n) * (nations[o].fallen ? 0.14f : city ? 0.02f : 0.07f)) change.push_back({c, who});
    }
    for (auto [c, n] : change) take(c, n);
}

// ---- Rest, wear and supply used ------------------------------------------------------------------------------
void Campaign::rest() {
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (u.gone_() || u.state == State::Away) continue;
        if (u.state == State::Mobilising && hour >= u.ready) u.state = State::Ready;
        const bool must = u.state == State::Withdrawing || u.mission == Mission::Withdraw || u.mission == Mission::Refuge || u.cut > 0;
        const bool at_war = war(u.nation), moving = (u.next >= 0 && (must || !night())) || u.state == State::OnTrain, fighting = u.lost > 0;
        const Type& t = types[size_t(u.type)];
        const bool touched = at_war && hostileNear(u.cell, u.nation) > 0 && u.inField();
        if (at_war && u.state != State::Mobilising) {
            // What the columns carry lasts three days of bread and oats, a night and two days of fighting, 250 km for lorries. Invented.
            u.supply = int16_t(std::max(0, u.supply - (u.state == State::OnTrain ? 7 : moving && !t.motorised ? 30 : 13)));
            if (moving && u.inField()) u.fuel = int16_t(std::max(0, u.fuel - (t.motorised ? 30 : 10)));
            if (fighting) u.ammo = int16_t(std::max(0, u.ammo - 25));
        }
        if (moving && u.inField()) u.fatigue = int16_t(std::min(1000, u.fatigue + (t.motorised ? 6 : 10) + (night() ? 5 : 0)));
        else u.fatigue = int16_t(std::max(0, u.fatigue - (fighting ? 0 : touched ? 12 : 22)));
        if (fighting) u.fatigue = int16_t(std::min(1000, u.fatigue + 8));
        // Cohesion comes back with rest and food, faster in good troops, and leaks away without supply.
        const int most = at_war ? spirit_[u.nation] - (u.cut > 48 ? 150 : 0) : 1000;
        if (u.cohesion > most && hour % 2) --u.cohesion;
        if (!fighting && u.cohesion < most) {
            float back = (touched ? 4.0f : moving ? 7.0f : 15.0f) * (0.6f + float(u.experience) / 1300) * std::min(1.0f, float(stores(u)) / 350);
            if (u.cut > 24) back *= 0.5f;
            u.cohesion = int16_t(std::min(most, u.cohesion + draw(back, int(i), 6)));
        }
        if ((u.supply == 0 || (u.ammo == 0 && touched)) && at_war) u.cohesion = int16_t(std::max(0, u.cohesion - 4));
        if (u.inField() && u.next < 0 && u.assault < 0) u.dug = int16_t(std::min(1000, u.dug + (touched ? 10 : 6)));
        else if (moving) u.dug = 0;
        // Workshops: a third of the broken tanks a day, when the ground was held.
        if (u.broken > 0 && !fighting) { int r = std::min<int>(u.broken, draw(float(u.broken) * 0.014f, int(i), 7)); u.broken = int16_t(u.broken - r), u.tanks = int16_t(u.tanks + r); }
        if (hour % 24 == 23 && at_war && !touched && u.cut == 0 && u.supply > 400 && u.men < u.start) {
            int n = std::min<int>(u.start - u.men, nations[u.nation].replace);
            if (home && u.nation == home.nation) {              // those the depots of his front have sent
                auto& d = home.depot[frontOf(u.cell)];
                n = int(std::min<int64_t>(n, d.men)), d.men -= n;
            }
            u.men += n;
        }
        if (u.state == State::Withdrawing || u.state == State::Routed) if (u.cohesion > 520 && !touched) u.state = State::Ready;
        u.toll += u.lost, u.lost = 0;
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
    // A nation falls when its army in the field is gone.
    if (hour % 6 == 0) for (int n : at_war_) {
        Nation& k = nations[size_t(n)];
        if (k.fallen || k.start <= 0) continue;
        int64_t men = 0;
        for (auto& u : units) if (u.nation == n && !u.gone_()) men += types[size_t(u.type)].kind == Type::Fortress && ground->city[size_t(u.cell)] < 0 ? u.men / 4 : u.men;
        int lost = k.dead + k.prisoners + k.interned;
        if (men * 100 < int64_t(k.start) * 5 && lost * 2 > k.start) k.fallen = true, say(-1, k.name + ": the last organised resistance ends");
    }
    for (auto& u : units) if (!u.gone_() && u.inField() && nations[u.nation].fallen) u.endCell = u.cell, u.endHour = hour, u.state = State::Captured, u.toll += u.men, nations[u.nation].prisoners += u.men, u.men = 0;
}

void Campaign::leave(Unit& u, State end, int percent) {
    Nation& n = nations[u.nation];
    int taken = u.men * percent / 100;
    if (end == State::Interned) n.interned += u.men;
    else n.prisoners += taken, n.dead += (u.men - taken) / 5;                           // the others scatter and go home
    n.tanksLost += u.tanks + u.broken;
    say(u.cell, u.name + (end == State::Interned ? " crosses the border and is interned" : end == State::Captured ? " lays down its arms" : " is destroyed"));
    u.lost = u.men, u.toll += u.men, u.men = 0, u.tanks = u.broken = u.guns = 0;
    u.endCell = u.cell, u.endHour = hour;
    put(int(&u - units.data()), -1);
    u.state = end, u.next = u.assault = -1, u.path.clear(), u.train = Rail::None;
}

// ---- The player, and an opened sector -------------------------------------------------------------------------
bool Campaign::order(int i, Mission m, int cell) {
    if (i < 0 || size_t(i) >= units.size() || cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)]) return false;
    Unit& u = units[size_t(i)];
    if (u.gone_() || u.state == State::Away || u.state == State::OnTrain) return false;
    u.held = true;
    send(u, m, cell, std::max(1, nations[u.nation].planHours / 2));
    return true;
}
void Campaign::release(int i) { if (i >= 0 && size_t(i) < units.size()) units[size_t(i)].held = false; }

Sector Campaign::open(int cell, int reach) {
    Sector s{cell, reach, hour, {}};
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (!u.inField() || ground->apart(u.cell, cell) > reach) continue;
        s.forces.push_back({int(i), u.men, u.tanks, u.guns, u.cohesion, u.supply, u.fatigue, u.dug, u.experience, u.facing, u.mission, u.cell, u.assault, u.ammo, u.fuel});
        u.state = State::Away, u.next = -1, u.gone = 0;
    }
    index();
    return s;
}
void Campaign::close(const Outcome& o) {
    for (auto& l : o.lines) {
        if (l.unit < 0 || size_t(l.unit) >= units.size()) continue;
        Unit& u = units[size_t(l.unit)];
        if (u.state != State::Away) continue;
        nations[u.nation].dead += std::max(0, u.men - l.men);
        nations[u.nation].tanksLost += std::max(0, u.tanks + u.broken - l.tanks - l.broken);
        u.lost = std::max(0, u.men - l.men);
        u.men = l.men, u.tanks = int16_t(l.tanks), u.broken = int16_t(l.broken), u.guns = int16_t(l.guns);
        u.cohesion = int16_t(l.cohesion), u.supply = int16_t(l.supply), u.fatigue = int16_t(l.fatigue);
        if (l.ammo >= 0) u.ammo = int16_t(l.ammo);
        if (l.fuel >= 0) u.fuel = int16_t(l.fuel);
        if (l.cell >= 0 && ground->land[size_t(l.cell)] && l.cell != u.cell) u.cell = l.cell, u.path.clear(), u.assault = -1;
        u.state = u.men <= 0 ? State::Destroyed : u.cohesion < 200 ? State::Routed : u.cohesion < 400 ? State::Withdrawing : State::Ready;
        if (u.gone_()) u.endCell = u.cell, u.endHour = hour, u.toll += u.lost;
    }
    for (auto& u : units) if (u.state == State::Away) u.state = State::Ready;              // not mentioned: nothing happened to it
    index();
}
}  // namespace campaign
