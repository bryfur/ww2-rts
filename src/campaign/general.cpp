// What a general staff does with the armies it can miss. Two things, once a day, for every country whose armies hold. The player's own is asked: where his armies wait for him it
// touches none that has his word, moves by itself only what he has left to its staffs, and says of the others what it would do (Campaign::Counsel).
// While its front is quiet it looks along its whole border as the enemy's staff would (resolve.cpp): over the border they have in common, and over that with a neutral country he
// could come through. Whoever stands where he is needed least goes to where the least stands. When the front is broken it looks where somebody strong has nobody before him, and
// sends whoever has no enemy before himself: behind that place, not to it, and to the capital when he is near it. Both by rail, and no more in a day than trains can load.
// France in 1939 began with seventy divisions behind the works of Lorraine and eleven on the 300 km from Montmedy to the sea, and here they stayed: that decided the war in the west.
// Three parts, so that a command above can later say how much goes where: what it sees (survey(), holds(), thin(), loosePieces()), what it weighs (cover(), relief(): they name one
// move and change nothing), what it orders (carry(), shift()).
#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace campaign {
namespace {
// All ours.
constexpr int kLoads = 4;                                       // divisions a day that begin to load, as in assemble.cpp
constexpr int kWide = 5;                                        // squares to either side of a place, as in resolve.cpp
constexpr double kWater = 2.5;                                  // and so many times as much behind a great river, as there. Works count with the men in them (shield()) and not by themselves: this staff knows how few it has, the enemy's counts them higher
constexpr double kNeutral = 0.1;                                // of a neutral's army, for each place on the border with it: the enemy has to come through it first. resolve.cpp counts 0.6 of it against 6 times what stands at the place
constexpr int kReach = 30;                                      // squares, 240 km: from there he is at the border in a week
constexpr double kFar = 0.25;                                   // a place he has nobody near counts that much: half of France stood on the Jura before Switzerland otherwise
constexpr int kRail = 3;                                        // squares from the border to the nearest line
constexpr double kSpare = 0.2;                                  // of what holds stays behind the front, for the day on which it breaks
constexpr double kBetter = 1.15;                                // a move has to make the thinnest place so much stronger than the place that is left would be
constexpr double kBare = 3;                                     // so many times stronger is the place that gives: then it is urgent
constexpr int kQuiet = 8;                                       // squares: an enemy known within that is before it
constexpr int kLost = 12;                                       // squares in the enemy's hands, its own or its friends': its front is broken
constexpr int kLies = 14 * 24;                                  // hours of war before anybody thinks of it: until then the plans of peace run
constexpr int kAhead = 11;                                      // squares, 88 km: so far before him the relief gets off its trains. It takes two days, and he makes 40 to 50 km a day
constexpr int kSends = 45 * 24, kRelieves = 5 * 24;              // hours for which his yes holds
constexpr int kAgain = 21 * 24;                                 // and after which it speaks again of a border that is still thin
constexpr int kWorth = 8;                                       // divisions: fewer are not worth his time
constexpr int kLain = 21 * 24;                                  // hours a division stays where it has been sent before it goes to another quiet place
constexpr float kWheels = 0.25f;                                 // share of its strength
constexpr float kHolds = 2;                                      // who holds in his trenches is a match for so many times his strength: those beside a division that leaves have to be
constexpr float kMatch = 1.2f;                                  // and until it is so many times as strong as he is
}  // namespace

// Whole corps whose divisions all hold, are fit and have no enemy before them; and single divisions that belong to no corps.
std::vector<Campaign::Piece> Campaign::loosePieces(uint8_t n, bool every) const {
    std::vector<Piece> out;
    std::vector<int> at_(hqs.size(), -1);
    std::vector<uint8_t> no(hqs.size());
    std::vector<uint8_t> waits_for(hqs.size());                 // those that are gathered for an attack with a day. Those that only guard a border can be missed there as anybody
    for (auto& d : deployments) if (d.nation == n && d.hour >= 0) for (int32_t h : d.hqs) waits_for[size_t(h)] = 1;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (u.nation != n || u.gone_() || u.hq < 0) continue;
        const Type& t = types[size_t(u.type)];
        if (t.kind == Type::Fortress || t.local || u.state == State::Mobilising) continue;
        const Hq& q = hqs[size_t(u.hq)];
        bool holds = true;
        int army = -1;
        for (int h = u.hq, k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) { const Hq& o = hqs[size_t(h)]; holds &= !o.held && !o.runs && !o.own && !waits_for[size_t(h)]; if (o.level == 2 && army < 0) army = h; }
        if (waits && n == player && army >= 0) holds &= hqs[size_t(army)].leave == Hq::ByStaff || (every && (hqs[size_t(army)].leave == Hq::Unsaid || hqs[size_t(army)].leave == Hq::Stays));       // his: only those he has left to their staffs; when he has said yes, those too that have no word of his or wait here
        holds &= army >= 0 && (hqs[size_t(army)].stance == Stance::Hold || hqs[size_t(army)].stance == Stance::Stand);
        const bool fit = holds && u.inField() && u.state == State::Ready && !u.held && u.fresh < 0 && !u.goes && u.train == Rail::None && hour >= u.detached && u.assault < 0 && u.post < 0 && u.stand < 0 && u.cut == 0 && u.cohesion > 600 && u.mission != Mission::Attack && !sea.voyage(int(i)) && waitsFor(int(i)) < 0 && !hostileNear(u.cell, n);
        const int corps = q.level == 1 ? u.hq : -1;
        if (corps >= 0 && !fit) { no[size_t(corps)] = 1; continue; }
        if (!fit) continue;
        if (corps < 0) { out.push_back({-1, {int(i)}, u.cell, power(u, false)}); continue; }
        int& k = at_[size_t(corps)];
        if (k < 0) k = int(out.size()), out.push_back({corps, {}, -1, 0});
        out[size_t(k)].units.push_back(int(i)), out[size_t(k)].strength += power(u, false);
    }
    std::erase_if(out, [&](const Piece& p) { return p.hq >= 0 && no[size_t(p.hq)]; });
    for (auto& p : out) if (p.cell < 0) {                       // that of the division nearest to all the others
        double best = 1e18;
        for (int i : p.units) { double s = 0; for (int j : p.units) s += ground->metres(units[size_t(i)].cell, units[size_t(j)].cell); if (s < best) best = s, p.cell = units[size_t(i)].cell; }
    }
    return out;
}

int Campaign::shift(const Piece& p, int to, uint8_t n) {
    const Ground& g = *ground;
    int army = -1, went = 0;
    const int was = units[size_t(p.units[0])].hq;
    // Not under an army that is on wheels: it would be one no longer.
    auto wheels = [&](size_t h) { float all = 0, fast = 0; for (int i : under_[h]) { const float s = power(units[size_t(i)], true); all += s, fast += types[size_t(units[size_t(i)].type)].motorised ? s : 0; } return fast > kWheels * all; };
    // Nor under one that has its place at another border: assemble.cpp would fetch them back to it.
    std::vector<uint8_t> elsewhere(hqs.size());
    for (auto& d : deployments) if (d.nation == n) for (size_t k = 0; k < d.hqs.size() && k < d.place.size(); ++k) elsewhere[size_t(d.hqs[k])] = d.hour >= 0 || g.apart(d.place[k], to) > 2 * kWide;
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.cell >= 0 && !q.held && !q.own && (q.stance == Stance::Hold || q.stance == Stance::Stand) && !under_[h].empty() && (army < 0 || g.metres(q.cell, to) < g.metres(hqs[size_t(army)].cell, to)) && !elsewhere[h] && !wheels(h)) army = int(h);
    if (army < 0) {                                             // no staff there to take them: a new one
        std::string at_ = place(to);
        if (const auto k = at_.find(" of "); k != std::string::npos) at_ = at_.substr(k + 4);
        army = raise(n, "Army of " + at_, to);
        if (army < 0) return 0;
        hqs[size_t(army)].own = false, hqs[size_t(army)].id = "staff:" + std::to_string(army);                          // not one the player has made
    }
    std::vector<int> full(g.size());
    for (auto& u : units) if (!u.gone_() && u.target >= 0 && friends(n, u.nation)) ++full[size_t(u.train != Rail::None || u.mission == Mission::Withdraw ? u.target : u.cell)];
    for (int i : p.units) {
        Unit& u = units[size_t(i)];
        int best = -1;
        double v = 1e18;
        for (int y = -kWide; y <= kWide; ++y) for (int x = -kWide; x <= kWide; ++x) {
            const int qx = g.x(to) + x, qy = g.y(to) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int c = qy * g.w + qx;
            if (!g.land[size_t(c)] || !friends(n, owner[size_t(c)]) || law[size_t(c)] != law[size_t(to)] || hostileNear(c, n) || full[size_t(c)] >= 3) continue;
            double s = g.metres(c, to) + 16e3 * full[size_t(c)];                        // side by side, not all at one crossroads: between two heaps he walks through
            for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0) s += 12e3 * full[size_t(q)];
            if (s < v) v = s, best = c;
        }
        if (best < 0) continue;
        if (g.apart(u.cell, best) > 6) { if (!entrain(i, best)) { if (g.apart(u.cell, best) > 20) continue; send(u, Mission::Withdraw, best, nations[n].planHours); } }
        else send(u, Mission::Withdraw, best, nations[n].planHours);
        u.sent = hour, u.detached = hour + 6 * 24, ++full[size_t(best)], ++went;
        if (p.hq < 0 && army >= 0) u.hq = int16_t(army);
    }
    // What an army of the others did with its quiet weeks was for the front it had: its staff looks again. What the player has told his stands.
    if (went && calms && n != player) { if (const int from = ends(p.hq >= 0 ? p.hq : was); from >= 0) lapse(from, true); lapse(army, true); }
    if (went && p.hq >= 0 && army >= 0 && army != hqs[size_t(p.hq)].parent) hqs[size_t(p.hq)].parent = int16_t(army);
    return went;
}

// The border as he sees it: every place an army could come through, with what stands there. Whoever is a friend and stands there counts with what he has, and nobody but his own staff moves him.
Campaign::Survey Campaign::survey(uint8_t n) const {
    const Ground& g = *ground;
    Survey out;
    uint64_t foes = 0;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) foes |= 1ull << o;
    std::vector<uint8_t> touches(kNations);                     // neutral countries he has a border with
    for (int c : g.landCells) if (foes >> owner[size_t(c)] & 1) for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) if (const uint8_t o = owner[size_t(q)]; o && !war(o) && !friends(n, o)) touches[o] = 1;
    std::vector<double> army(kNations);
    std::vector<float>& stand = out.stand;
    stand.assign(g.size(), 0);
    for (const Unit& u : units) if (!u.gone_() && !types[size_t(u.type)].local) {
        const bool rides = u.train != Rail::None || (u.mission == Mission::Withdraw && u.target >= 0);
        if (u.nation && !war(u.nation)) army[u.nation] += potential(u) * double(shield(u));
        if (!friends(n, u.nation) || u.state == State::Mobilising) continue;
        Unit v = u;
        if (rides) v.cell = u.target, v.dug = 0;                           // whoever is on his way counts as there, without a trench
        stand[size_t(v.cell)] += float(potential(u) * shield(v));
    }
    auto& line = out.line;
    for (int c : g.landCells) if (owner[size_t(c)] == n) {        // what it holds, also of another's: Germany's border with the Soviet Union runs through Poland
        double add = 1e18;
        bool dry = false;
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) {
            const uint8_t o = owner[size_t(q)];
            if (foes >> o & 1) add = 0; else if (o && touches[o]) add = std::min(add, kNeutral * army[o]); else continue;
            dry |= !(g.great[size_t(c)] >> d & 1);
        }
        // No army comes, or is fed, where no railway leads.
        bool leads_ = false;
        for (int y = -kRail; y <= kRail && !leads_; ++y) for (int x = -kRail; x <= kRail && !leads_; ++x) if (const int qx = g.x(c) + x, qy = g.y(c) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const auto q = size_t(qy * g.w + qx); owner[q] == n) leads_ = g.rail[q] && track[q] >= 100;
        if (add > 1e17 || !leads_) continue;
        line.push_back({c, add, !dry, double(expected(n, c, kReach))});
    }
    if (line.empty()) return out;
    double all_ = 1;
    for (auto& l : line) all_ = std::max(all_, l.near);
    for (auto& l : line) l.near = kFar + (1 - kFar) * l.near / all_;
    return out;
}
// What stands within 40 km of a place, against how likely he is to come there. from, less: what would leave from round about there.
double Campaign::holds(const Survey& v, const Survey::Place& p, int from, double less) const {
    const Ground& g = *ground;
    double s = 0;
    for (int y = -kWide; y <= kWide; ++y) for (int x = -kWide; x <= kWide; ++x) if (const int qx = g.x(p.cell) + x, qy = g.y(p.cell) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) s += double(v.stand[size_t(qy * g.w + qx)]);
    if (from >= 0 && g.apart(from, p.cell) <= kWide) s = std::max(0.0, s - less);
    return (s * (p.wet ? kWater : 1) + p.add) / p.near;
}
// The thin stretches of a country's border, the thinnest first, none within 80 km of another: for whoever has somebody to send there, an ally above all.
std::vector<Campaign::Thin> Campaign::thin(uint8_t n) const {
    const Survey v = survey(n);
    std::vector<Thin> all, out;
    for (auto& p : v.line) all.push_back({p.cell, holds(v, p), 0});
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.holds < b.holds; });
    for (auto& t : all) if (std::none_of(out.begin(), out.end(), [&](auto& o) { return ground->apart(o.cell, t.cell) <= 2 * kWide; })) out.push_back(t);
    for (auto& t : out) for (auto& u : units) t.divisions += u.inField() && friends(n, u.nation) && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && u.start >= 9000 && ground->apart(u.cell, t.cell) <= kWide;
    return out;
}

// Quiet: who can best be missed goes to where the least stands. shut: places nobody got to today.
Campaign::Move Campaign::cover(uint8_t n, bool every, const std::vector<int32_t>& shut) const {
    const Ground& g = *ground;
    const Survey v = survey(n);
    const auto& line = v.line;
    if (line.empty()) return {};
    const std::vector<Piece> all = loosePieces(n, every);
    double behind = 0, whole = 0;
    auto rear = [&](const Piece& p) { return std::none_of(line.begin(), line.end(), [&](auto& l) { return g.apart(l.cell, p.cell) <= kWide; }); };
    for (auto& p : all) if (rear(p)) behind += p.strength;
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == n && hqs[h].level == 2 && hqs[h].stance == Stance::Hold) for (int i : under_[h]) if (types[size_t(units[size_t(i)].type)].kind != Type::Fortress) whole += power(units[size_t(i)], false);
    int to = -1;
    double least = 1e18, most = 0;
    for (auto& l : line) if (std::none_of(shut.begin(), shut.end(), [&](int c) { return g.apart(c, l.cell) <= kWide; })) if (const double k = holds(v, l); k < least) least = k, to = l.cell;
    if (to < 0) return {};
    // Whoever leaves the strongest place behind him.
    const Piece* best = nullptr;
    for (auto& p : all) {
        if (g.apart(p.cell, to) <= kWide || int(p.units.size()) > kLoads || std::any_of(p.units.begin(), p.units.end(), [&](int i) { return units[size_t(i)].sent >= 0 && hour - units[size_t(i)].sent < kLain; })) continue;
        if (std::any_of(p.units.begin(), p.units.end(), [&](int i) { return types[size_t(units[size_t(i)].type)].motorised; })) continue;        // what is on wheels lines no border: it is kept for the day on which it breaks, or for an attack
        double less = 0, left = 1e18;
        for (int i : p.units) less += potential(units[size_t(i)]) * double(shield(units[size_t(i)]));
        for (auto& l : line) if (g.apart(l.cell, p.cell) <= kWide) left = std::min(left, holds(v, l, p.cell, less));
        if (left > 1e17 && behind - p.strength < kSpare * whole) continue;
        if (left > 1e17) left = 1e6 - g.metres(p.cell, to) / 1000;                  // behind the front, not in it: he goes first, the nearest before the others
        if (left > most) most = left, best = &p;
    }
    if (best && most >= least * kBetter + 20) return {*best, to, most > least * kBare};
    return {};
}

// Broken: somebody strong is inside, and nobody before him.
Campaign::Move Campaign::relief(uint8_t n, bool every) const {
    const Ground& g = *ground;
    int capital = -1;
    for (auto& t : g.cities) if (t.capital && country(t) == n && friends(n, owner[size_t(t.cell)])) capital = t.cell;
    if (capital < 0) return {};
    auto ours = [&](int cell, int reach) { float s = 0; for (auto& u : units) if (!u.gone_() && friends(n, u.nation) && u.state != State::Mobilising && !types[size_t(u.type)].local) if (g.apart(u.train != Rail::None || u.mission == Mission::Withdraw ? std::max(0, u.target) : u.cell, cell) <= reach) s += power(u, false); return s; };
    // Whom he has on the straight way to the capital, 30 km to either side, from where he stands now.
    auto barred = [&](int from) {
        const double ax = g.x(capital) - g.x(from), ay = g.y(capital) - g.y(from), l = std::max(1.0, std::hypot(ax, ay));
        float s = 0;
        for (auto& u : units) if (!u.gone_() && friends(n, u.nation) && u.state != State::Mobilising && !types[size_t(u.type)].local) {
            const int c = u.train != Rail::None || u.mission == Mission::Withdraw ? std::max(0, u.target) : u.cell;
            const double x = g.x(c) - g.x(from), y = g.y(c) - g.y(from), along = (x * ax + y * ay) / l, aside = std::fabs(x * ay - y * ax) / l;
            if (along > -2 && along < l + 3 && aside < 4) s += power(u, false);
        }
        return s;
    };
    int to = -1;
    float worst = 0;
    for (auto& s : seen_[n]) {
        const int home = g.apart(s.first, capital);
        if (home > 60 || !(law[size_t(s.first)] == n || friends(n, law[size_t(s.first)]) || nations[law[size_t(s.first)]].fallen) || !g.byLand(s.first, capital)) continue;
        const float lack = (kMatch * expected(n, s.first, 3) - barred(s.first)) * 20 / float(10 + home);
        if (lack <= worst) continue;
        // The place on his way where the relief can be before him, on its own land; the capital itself when he is as near as that.
        for (int far = kAhead;; far += 3) {
            const int p = home <= far + 3 ? capital : landing(int(std::lround(g.y(s.first) + double(g.y(capital) - g.y(s.first)) * far / home)) * g.w + int(std::lround(g.x(s.first) + double(g.x(capital) - g.x(s.first)) * far / home)), n);
            if (p >= 0 && law[size_t(p)] == n && friends(n, owner[size_t(p)]) && !hostileNear(p, n)) { worst = lack, to = p; break; }
            if (p == capital) break;
        }
    }
    if (to < 0 || worst < 5) return {};
    const std::vector<Piece> all = loosePieces(n, every);
    const Piece* best = nullptr;
    double most = 0;
    for (auto& p : all) {
        if (g.apart(p.cell, to) <= kWide) continue;
        float before = 0;
        for (int i : p.units) before = std::max(before, expected(n, units[size_t(i)].cell, kQuiet));
        const float beside = ours(p.cell, kQuiet) - p.strength;
        if (before > kHolds * beside + 3 * float(fort(p.cell)) / 10) continue;                    // he has an enemy of his own, and those beside him are not enough for that one
        const double v = 1000 / (1 + g.metres(p.cell, to) / 1000 / 100) * double(beside + 10) / double(before + 10);
        if (v > most) most = v, best = &p;
    }
    if (best) return {*best, to};
    return {};
}

// ---- What it orders ------------------------------------------------------------------------------------------------------------
// One morning's work: moves until the trains are full. How many divisions went; where: the last place.
int Campaign::carry(uint8_t n, bool broken, bool every, int32_t* where) {
    std::vector<int32_t> shut;
    int sent = 0;
    bool urgent = false;                                        // a place that is bare against all others: as many as the trains take
    for (int tries = 0; tries < 5 && sent < (broken || urgent ? kLoads : 1); ++tries) {
        const Move m = broken ? relief(n, every) : cover(n, every, shut);
        if (m.to < 0) break;
        urgent |= m.urgent;
        const std::string who = m.who.hq >= 0 ? hqs[size_t(m.who.hq)].name : units[size_t(m.who.units[0])].name, at_ = place(m.to);
        const int went = shift(m.who, m.to, n);
        if (!went) { if (broken) break; shut.push_back(m.to); continue; }
        sent += went;
        if (where) *where = m.to;
        const bool near = at_.find(' ') == std::string::npos;
        if (broken) say(Event::Note, n, m.who.cell, 1, who + " is sent " + (near ? "to " : "to the country ") + at_ + ", where nobody stands before the enemy", true);
        else say(Event::Note, n, m.who.cell, 0, who + " goes by rail to the border " + (near ? "at " : "") + at_, true);
    }
    return sent;
}

bool Campaign::invaded(uint8_t n, uint8_t but) const {
    int lost = 0;
    for (int c : ground->landCells) lost += law[size_t(c)] == n && enemies(n, owner[size_t(c)]) && !(but && friends(but, owner[size_t(c)]));
    return lost >= kLost;
}

void Campaign::generals() {
    for (int i : at_war_) {
        const auto n = uint8_t(i);
        if (nations[n].fallen || hour < nations[n].warSince + kLies) continue;
        int holds_ = 0, lost = 0;
        for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && !under_[h].empty()) holds_ += q.stance == Stance::Hold;
        const bool his = waits && n == player;
        if (!holds_) continue;                                  // those that attack have other cares: resolve.cpp. A country may do both, on two fronts
        // Its own land, and that of a friend next door: what happens to one at the other end of Europe breaks no front of its own.
        uint64_t near = 1ull << n;
        for (int c : ground->landCells) if (law[size_t(c)] == n) for (int d = 0; d < 8; ++d) if (const int q = ground->step(c, d); q >= 0 && friends(n, law[size_t(q)]) && !nations[law[size_t(q)]].fallen) near |= 1ull << law[size_t(q)];
        for (int c : ground->landCells) lost += (near >> law[size_t(c)] & 1) && enemies(n, owner[size_t(c)]);
        const bool broken = lost >= kLost;
        const int went = carry(n, broken, his && heeds());
        if (broken && went < kLoads) carry(n, false, his && heeds());       // and elsewhere, on another front of its own, it may still be quiet
        if (his && !heeds()) counsels(broken);
    }
}

void Campaign::heed() {
    if (!waits || counsel.said < 0) return;
    counsel.until = hour + (counsel.relief ? kRelieves : kSends);
    carry(player, counsel.relief, true);
}

// What it would do if it might: worked out on a war of its own, and told. One answer sends them.
void Campaign::counsels(bool broken) {
    if (hour < counsel.said + (broken && !counsel.relief ? 24 : broken ? 3 * 24 : kAgain)) return;
    Campaign other = *this;
    int n = 0, from = 0;
    int32_t to = -1, first = -1;
    for (int k = 0; k < (broken ? 3 : 40); ++k) { const int went = other.carry(player, broken, true, &to); if (!went) break; n += went; if (first < 0) first = to; other.rebuild(); }
    if (n < (broken ? 1 : kWorth)) return;
    // How it stands there now, and where they come from.
    std::map<int, int> gives;
    for (size_t i = 0; i < units.size() && i < other.units.size(); ++i) if (const Unit &u = units[i], &v = other.units[i]; u.nation == player && (u.train != v.train || u.target != v.target)) if (const int a = ends(u.hq); a >= 0) ++gives[a];
    int most = -1;
    for (auto& [a, k] : gives) if (k > from) from = k, most = a;
    int stand = 0;
    for (auto& u : units) stand += u.inField() && friends(player, u.nation) && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && u.start >= 9000 && ground->apart(u.cell, first) <= kWide;
    const std::string at_ = (place(first).find(' ') == std::string::npos ? "at " : "") + place(first), many = std::to_string(n) + (n == 1 ? " division" : " divisions");
    counsel = {hour, first, -1, broken};
    say(Event::Line, player, first, 2, broken ? "The general staff: he is through, and " + (stand ? "only " + std::to_string(stand) + (stand == 1 ? " division stands" : " divisions stand") : std::string("nobody stands")) + " before him " + at_ + ". " + many + " could go there by rail" + (most >= 0 ? ", most from " + hqs[size_t(most)].name : "") + "."
        : "The general staff: the thinnest place of our border is " + at_ + ", with " + (stand ? std::to_string(stand) + (stand == 1 ? " division" : " divisions") : std::string("nobody")) + " on 90 km. " + many + " can be missed elsewhere" + (most >= 0 ? ", most of them by " + hqs[size_t(most)].name : "") + ", and could go by rail, four a day.", true);
}
}  // namespace campaign
