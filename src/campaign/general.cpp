// What a general staff does with the armies it can miss. Two things, once a day, for every country whose armies hold. The player's own is asked: where his armies wait for him it
// touches none that has his word, moves by itself only what he has left to its staffs, and says of the others what it would do (Campaign::Counsel).
// How much goes to which front is the supreme command's to say (supreme.cpp): nobody goes from one of its theatres to another but by its book.
// While its front is quiet it looks along its whole border as the enemy's staff would (resolve.cpp): over the border they have in common, and over that with a neutral country he
// could come through. Whoever stands where he is needed least goes to where the least stands. When the front is broken it looks where somebody strong has nobody before him, and
// sends whoever has no enemy before himself: behind that place, not to it, and to the capital when he is near it. Both by rail, and no more in a day than trains can load.
// France in 1939 began with seventy divisions behind the works of Lorraine and eleven on the 300 km from Montmedy to the sea, and here they stayed: that decided the war in the west.
// Three parts: what it sees (survey(), holds(), thin(), loosePieces()), what it weighs (cover(), relief(): they name one
// move and change nothing), what it orders (carry(), shift()).
#include "campaign.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>

namespace campaign {
namespace {
// All ours.
constexpr int kLoads = 4;                                       // divisions a day that begin to load, as in assemble.cpp
constexpr int kWide = 5;                                        // squares to either side of a place, as in resolve.cpp
constexpr double kWater = 1.7;                                  // what Campaign::across() leaves of an attack, the other way round: 1.5 to 2; and so many times as much behind a great river, as there. Works count with the men in them (shield()) and not by themselves: this staff knows how few it has, the enemy's counts them higher
constexpr double kNeutral = 0.1;                                // of a neutral's army, for each place on the border with it: the enemy has to come through it first. resolve.cpp counts 0.6 of it against 6 times what stands at the place
constexpr int kReach = 30;                                      // squares, 240 km: from there he is at the border in a week
constexpr double kFar = 0.4;                                    // a place he has nobody near counts that much: at 1 half of France stood on the Jura before Switzerland, at 0.25 one division by the sea
constexpr int kRail = 3;                                        // squares from the border to the nearest line
constexpr double kSpare = 0.2;                                  // of what holds stays behind the front, for the day on which it breaks
constexpr double kBetter = 1.15;                                // a move has to make the thinnest place so much stronger than the place that is left would be
constexpr double kBare = 3;                                     // so many times stronger is the place that gives: then it is urgent
constexpr int kQuiet = 8;                                       // squares: an enemy known within that is before it
constexpr float kStake = 4;                                     // the greatest town counts so many times a small one
constexpr int kBefore = 60;                                     // squares, 480 km: a place farther than that he does not make for yet
constexpr int kLost = 12;                                       // squares in the enemy's hands, its own or its friends': its front is broken
constexpr int kHouse = 48;                                      // squares, 3,000 square km, of its own land: then nobody there sets out for somebody else's
constexpr int kLies = 14 * 24;                                  // hours of war before anybody thinks of it: until then the plans of peace run
constexpr int kCalls = 5 * 24;                                  // hours of war in which the trains have reservists to carry, and nobody else
constexpr int kWon = 20;                                        // squares, 160 km: what is known within that has still to be beaten
constexpr int kAhead = 11;                                      // squares, 88 km: so far before him the relief gets off its trains. It takes two days, and he makes 40 to 50 km a day
constexpr int kSends = 21 * 24, kRelieves = 5 * 24;              // hours in which those he has said yes to go; who could not by then stays
constexpr int kStep = 6, kWalks = 20;                            // squares: on foot; and no further where no train goes
constexpr int kTries = 6;                                       // squares about a place that are tried for a train
constexpr int kLooks = 7 * 24;                                  // hours between two looks at a border about which there was nothing to say
constexpr int kAgain = 21 * 24;                                 // and after which it speaks again of a border that is still thin
constexpr int kWorth = 8;                                       // divisions: fewer are not worth his time
constexpr int kLain = 21 * 24;                                  // hours a division stays where it has been sent before it goes to another quiet place
constexpr float kWheels = 0.25f;                                 // share of its strength
constexpr float kHolds = 2;                                      // who holds in his trenches is a match for so many times his strength: those beside a division that leaves have to be
constexpr float kMatch = 1.2f;                                  // and until it is so many times as strong as he is
}  // namespace

bool Campaign::mayTake(const Unit& u, bool asked, int32_t since) const {
    if (u.held || u.hq < 0) return false;
    for (int h = u.hq, k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) if (const Hq& o = hqs[size_t(h)]; o.held || o.runs || o.own) return false;
    if (!waits || u.nation != player) return true;
    const int a = leads(u.hq);                                  // whose word it goes by: a corps he leads, or has told to wait, is not its army's
    if (a < 0) return false;
    const Hq& q = hqs[size_t(a)];
    return q.leave == Hq::ByStaff || (asked && (q.leave == Hq::Unsaid || (q.leave == Hq::Stays && q.since <= since)));
}

// Whole corps whose divisions all hold, are fit and have no enemy before them; and single divisions that belong to no corps.
std::vector<Campaign::Piece> Campaign::loosePieces(uint8_t n, bool every) const {
    std::vector<Piece> out;
    const bool rests_ = commanded && war(n) && quiet_[n];       // whoever has beaten all his enemies attacks nobody, whatever his armies have been told
    const Book* book = bookOf(n);
    // As good as won: three times what is still known there, and six times while a great town holds out, which nobody storms with less (command.cpp, drill()).
    auto settled_ = [&](int cell) {
        float has = 0;
        for (auto& u : units) if (u.nation == n && u.inField() && u.state != State::Mobilising && ground->apart(u.cell, cell) <= kWon) has += power(u, true);
        const bool siege = std::any_of(ground->cities.begin(), ground->cities.end(), [&](const City& t) { return t.strong && enemies(n, owner[size_t(t.cell)]) && ground->apart(t.cell, cell) <= kWon; });
        return has > (siege ? 6 : 3) * expected(n, cell, kWon);
    };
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
        bool holds = mayTake(u, every, hour);
        int army = -1;
        for (int h = u.hq, k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) holds &= !waits_for[size_t(h)], army = army < 0 && hqs[size_t(h)].level == 2 ? h : army;
        // Or its army attacks, but nobody is before it any more and the book has more there than it takes: the front that is as good as won gives to the one that is not.
        const bool won = army >= 0 && commanded && war(n) && hqs[size_t(army)].stance == Stance::Attack && book && theatreOf(u) > 0 && spares(*book, theatreOf(u)) > 0 && expected(n, u.cell, kQuiet) <= 0 && settled_(u.cell);
        holds &= army >= 0 && (hqs[size_t(army)].stance == Stance::Hold || hqs[size_t(army)].stance == Stance::Stand || rests_ || won);
        const bool fit = holds && !u.dismissed && !cadre(u) && u.inField() && u.state == State::Ready && !u.held && u.fresh < 0 && !u.goes && u.train == Rail::None && hour >= u.detached && u.assault < 0 && u.post < 0 && u.stand < 0 && u.cut == 0 && u.cohesion > 600 && (u.mission != Mission::Attack || won) && !sea.voyage(int(i)) && waitsFor(int(i)) < 0 && !hostileNear(u.cell, n);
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
    const bool his = waits && n == player;
    // First where each of them finds a place, and whether it gets there: nobody changes his staff for a train that does not go.
    std::vector<int> full(g.size());
    for (auto& u : units) if (!u.gone_() && u.target >= 0 && friends(n, u.nation)) ++full[size_t(u.train != Rail::None || u.mission == Mission::Withdraw ? u.target : u.cell)];
    std::vector<std::pair<int, int>> go;
    for (int i : p.units) {
        const Unit& u = units[size_t(i)];
        int best = -1;
        std::vector<std::pair<double, int>> squares;
        for (int y = -kWide; y <= kWide; ++y) for (int x = -kWide; x <= kWide; ++x) {
            const int qx = g.x(to) + x, qy = g.y(to) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int c = qy * g.w + qx;
            if (!g.land[size_t(c)] || !friends(n, owner[size_t(c)]) || law[size_t(c)] != law[size_t(to)] || hostileNear(c, n) || full[size_t(c)] >= 3) continue;
            double s = g.metres(c, to) + 16e3 * full[size_t(c)];                        // side by side, not all at one crossroads: between two heaps he walks through
            for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0) s += 12e3 * full[size_t(q)];
            squares.push_back({s, c});
        }
        std::sort(squares.begin(), squares.end());
        for (size_t k = 0; k < squares.size() && k < size_t(kTries) && best < 0; ++k) {               // where no train goes to the best place, one goes to the next
            int a = -1, b = -1;
            std::vector<int32_t> way;
            if (g.apart(u.cell, squares[k].second) <= kWalks || train(u, squares[k].second, nullptr, a, b, way) == Answer::Yes) best = squares[k].second;
        }
        if (best < 0) continue;
        go.push_back({i, best}), ++full[size_t(best)];
    }
    if (go.empty()) return 0;
    // Under the nearest army there. Not under one that is on wheels: it would be one no longer. Nor one that has its place at another border: assemble.cpp would fetch them back to it. The
    // player's go under an army to which he has said the same as to the one they leave: whom he has left to a staff goes on by a staff, and who waits for him still does.
    const int old = units[size_t(p.units[0])].hq, from = p.hq >= 0 ? ends(p.hq) : ends(old), word = leads(old);
    const Hq::Leave said = word >= 0 ? hqs[size_t(word)].leave : Hq::Unsaid;
    auto wheels = [&](size_t h) { float all = 0, fast = 0; for (int i : under_[h]) { const float s = power(units[size_t(i)], true); all += s, fast += types[size_t(units[size_t(i)].type)].motorised ? s : 0; } return fast > kWheels * all; };
    std::vector<uint8_t> elsewhere(hqs.size());
    for (auto& d : deployments) if (d.nation == n) for (size_t k = 0; k < d.hqs.size() && k < d.place.size(); ++k) elsewhere[size_t(d.hqs[k])] = d.hour >= 0 || g.apart(d.place[k], to) > 2 * kWide;
    int army = -1;
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.cell >= 0 && !q.held && !q.own && (q.stance == Stance::Hold || q.stance == Stance::Stand || (commanded && war(n) && quiet_[n])) && !under_[h].empty() && !(his && q.leave != said) && (army < 0 || g.metres(q.cell, to) < g.metres(hqs[size_t(army)].cell, to)) && !elsewhere[h] && !wheels(h)) army = int(h);
    if (army < 0) {                                             // no staff there to take them: a new one
        const City* t = landmark(to, law[size_t(to)]);             // after a town of the land it stands in, not after one across the border
        if (!t) t = landmark(to);
        army = raise(n, "Army of " + (t ? english(t->name) : place(to)), to);
        if (army < 0) return 0;
        Hq& q = hqs[size_t(army)];
        q.own = false, q.id = "staff:" + std::to_string(army), q.leave = said, q.since = word >= 0 ? hqs[size_t(word)].since : -1, q.asked = word >= 0 ? hqs[size_t(word)].asked : -1;       // not one the player has made
    }
    if (n == player) {                                          // groups.cpp: the one place where his go from one staff to another
        std::vector<int> divisions, corps;
        if (p.hq >= 0) { if (ends(p.hq) != army) corps.push_back(p.hq); } else if (ends(old) != army) for (auto& [i, c] : go) divisions.push_back(i);
        std::vector<int16_t> before;
        for (int i : divisions) before.push_back(units[size_t(i)].origin);
        const int16_t whose = corps.empty() ? Hq::kNever : hqs[size_t(p.hq)].was;
        if (!corps.empty() || !divisions.empty()) hand(divisions, corps, army);
        // Where it came from is for what he has regrouped himself; whom the general staff sends has its staff there now, as in reserves().
        for (size_t k = 0; k < divisions.size(); ++k) if (before[k] < 0) units[size_t(divisions[k])].origin = -1;
        if (!corps.empty() && whose == Hq::kNever) hqs[size_t(p.hq)].was = Hq::kNever;
    } else {
        if (p.hq < 0) for (auto& [i, c] : go) units[size_t(i)].hq = int16_t(army);
        else if (p.hq != army) hqs[size_t(p.hq)].parent = int16_t(army);
        // What an army of the others did with its quiet weeks was for the front it had: its staff looks again. What the player has told his stands.
        if (calms) { if (from >= 0) lapse(from, true); lapse(army, true); }
        rebuild();                                              // who is under whom: the next of this morning asks for it
    }
    int went = 0;
    for (auto& [i, best] : go) {
        Unit& u = units[size_t(i)];
        if (g.apart(u.cell, best) <= kStep || !entrain(i, best)) { if (g.apart(u.cell, best) > kWalks) continue; send(u, Mission::Withdraw, best, nations[n].planHours); }
        u.sent = hour, u.detached = hour + kUnderWay, ++went, told({i}, best);
    }
    return went;
}

// The border as he sees it: every place an army could come through, with what stands there. Whoever is a friend and stands there counts with what he has, and nobody but his own staff moves him.
Campaign::Survey Campaign::survey(uint8_t n) const {
    const Ground& g = *ground;
    Survey out;
    Nations foes;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) foes.add(o);
    std::vector<uint8_t> touches(kNations);                     // neutral countries he has a border with
    for (int c : g.landCells) if (foes.has(owner[size_t(c)])) for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) if (const uint8_t o = owner[size_t(q)]; o && !war(o) && !friends(n, o)) touches[o] = 1;
    std::vector<double> army(kNations);
    std::vector<float>& stand = out.stand;
    stand.assign(g.size(), 0);
    for (const Unit& u : units) if (!u.gone_() && !types[size_t(u.type)].local) {
        const bool rides = u.train != Rail::None || (u.mission == Mission::Withdraw && u.target >= 0);
        if (!friends(n, u.nation) || u.state == State::Mobilising) continue;
        Unit v = u;
        if (rides) v.cell = u.target, v.dug = 0;                           // whoever is on his way counts as there, without a trench
        stand[size_t(v.cell)] += float(potential(u) * shield(v));
    }
    if (std::any_of(touches.begin(), touches.end(), [](uint8_t t) { return t; })) for (auto& q : believed(n)) if (touches[q.nation]) army[q.nation] += q.whole / 10.0 * bulwark(q.nation, q.cell, 0);
    auto& line = out.line;
    for (int c : g.landCells) if (owner[size_t(c)] == n) {        // what it holds, also of another's: Germany's border with the Soviet Union runs through Poland
        double add = 1e18;
        bool dry = false;
        for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)]) {
            const uint8_t o = owner[size_t(q)];
            if (foes.has(o)) add = 0; else if (o && touches[o]) add = std::min(add, kNeutral * army[o]); else continue;
            dry |= !(g.great[size_t(c)] >> d & 1);
        }
        // No army comes, or is fed, where no railway leads.
        bool leads_ = false;
        for (int y = -kRail; y <= kRail && !leads_; ++y) for (int x = -kRail; x <= kRail && !leads_; ++x) if (const int qx = g.x(c) + x, qy = g.y(c) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const auto q = size_t(qy * g.w + qx); owner[q] == n) leads_ = g.rail[q] && track[q] >= 100;
        if (add > 1e17 || !leads_) continue;
        line.push_back({c, add, dry ? 0.0 : 1.0, double(expected(n, c, kReach))});
    }
    if (line.empty()) return out;
    // What the water before a place is worth goes by its neighbours too: where the river ends, the last dry square between two wet ones was the thinnest of all for ever, and half the army went there in turn.
    std::vector<double> wet;
    for (auto& l : line) { double k = 0, w = 0; for (auto& o : line) if (g.apart(o.cell, l.cell) <= kWide) ++k, w += o.wet; wet.push_back(w / k); }
    for (size_t k = 0; k < line.size(); ++k) line[k].wet = wet[k];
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
    return (s * (1 + (kWater - 1) * p.wet) + p.add) / p.near;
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

// Quiet: who can best be missed goes to where the least stands. shut: places nobody got to today; net: of lines(). First from a theatre that has more than the book gives it to the one that lacks most; then inside each.
Campaign::Move Campaign::cover(uint8_t n, bool every, const std::vector<int32_t>& shut, const std::vector<int32_t>& net) const {
    const Ground& g = *ground;
    const Survey v = survey(n);
    const auto& line = v.line;
    const Book* b = bookOf(n);
    if (line.empty() && !b) return {};
    const std::vector<Piece> all = loosePieces(n, every);
    std::vector<int> of(line.size());
    if (b) for (size_t k = 0; k < line.size(); ++k) of[k] = theatreAt(*b, line[k].cell);
    auto closed = [&](int cell) { return std::any_of(shut.begin(), shut.end(), [&](int c) { return g.apart(c, cell) <= kWide; }); };
    auto stays_ = [&](const Piece& p) { return int(p.units.size()) > kLoads || std::any_of(p.units.begin(), p.units.end(), [&](int i) { return (units[size_t(i)].sent >= 0 && hour - units[size_t(i)].sent < kLain) || types[size_t(units[size_t(i)].type)].motorised; }); };        // what is on wheels lines no border: it is kept for the day on which it breaks, or for an attack
    if (b) {
        std::vector<const Theatre*> lack;
        for (auto& t : b->theatres) if (t.kind != command::Kind::Home && t.kind != command::Kind::Abroad && t.lacks() * 2 >= b->unit) lack.push_back(&t);
        std::stable_sort(lack.begin(), lack.end(), [&](auto* x, auto* y) { return int64_t(x->lacks()) * std::max(1, y->line.wants) > int64_t(y->lacks()) * std::max(1, x->line.wants); });
        auto station = [&](int cell, int far) { for (int r = 0; r <= far; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) if (std::max(std::abs(x), std::abs(y)) == r) if (const int qx = g.x(cell) + x, qy = g.y(cell) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const int32_t k = net[size_t(qy * g.w + qx)]) return k; return 0; };
        for (const Theatre* t : net.empty() ? std::vector<const Theatre*>{} : lack) {
            std::vector<int32_t> tried;                         // places nobody could get to by rail
            while (tried.size() < size_t(kTries)) {
                auto open = [&](int c) { return !closed(c) && std::none_of(tried.begin(), tried.end(), [&](int32_t o) { return g.apart(o, c) <= kWide; }); };
                int to = -1;
                double least = 1e18;
                for (size_t k = 0; k < line.size(); ++k) if (of[k] == t->id && open(line[k].cell)) if (const double h = holds(v, line[k]); h < least) least = h, to = line[k].cell;
                // A border from which no enemy comes today: where a railway leads; and before those one has a claim on, by the way to their capital.
                const int him = t->line.task == command::Task::Prepare ? seat(t->foe) : -1;
                if (to < 0) for (int32_t c : t->cells) if (owner[size_t(c)] == n && open(c) && !hostileNear(c, n) && station(c, kRail)) if (const double h = holds(v, {c, 0, 0, 1}) + (him >= 0 ? g.metres(c, him) / 1000 : 0); h < least) least = h, to = c;
                if (to < 0) break;
                const int32_t there = station(to, kStep);
                const Piece* best = nullptr;
                double most = -1e18;
                for (auto& p : all) {
                    const int f = theatreOf(units[size_t(p.units[0])]);
                    if (f == t->id || stays_(p) || !g.byLand(p.cell, to)) continue;
                    const auto s = int32_t(std::lround(10 * double(p.strength)));
                    if (s > spares(*b, f) + b->unit / 2 || s > t->lacks() + b->unit) continue;
                    if (g.apart(p.cell, to) > kWalks && (!there || station(p.cell, kStep) != there)) continue;
                    double less = 0, left = 1e6;
                    for (int i : p.units) less += potential(units[size_t(i)]) * double(shield(units[size_t(i)]));
                    for (auto& l : line) if (g.apart(l.cell, p.cell) <= kWide) left = std::min(left, holds(v, l, p.cell, less));
                    const double w = 100 * std::min(10.0, double(spares(*b, f)) / b->unit) + std::min(1000.0, left) - g.metres(p.cell, to) / 2000;
                    if (w > most) most = w, best = &p;
                }
                if (best) return {*best, to, t->lacks() > 3 * b->unit};
                tried.push_back(to);
            }
        }
    }
    double behind = 0, whole = 0;
    auto rear = [&](const Piece& p) { return std::none_of(line.begin(), line.end(), [&](auto& l) { return g.apart(l.cell, p.cell) <= kWide; }); };
    for (auto& p : all) if (rear(p)) behind += p.strength;
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == n && hqs[h].level == 2 && hqs[h].stance == Stance::Hold) for (int i : under_[h]) if (types[size_t(units[size_t(i)].type)].kind != Type::Fortress) whole += power(units[size_t(i)], false);
    std::vector<std::pair<double, size_t>> thinnest;            // of each theatre
    for (size_t k = 0; k < line.size(); ++k) if (!closed(line[k].cell)) {
        const double h = holds(v, line[k]);
        const auto t = std::find_if(thinnest.begin(), thinnest.end(), [&](auto& o) { return of[o.second] == of[k]; });
        if (t == thinnest.end()) thinnest.push_back({h, k}); else if (h < t->first) *t = {h, k};
    }
    std::stable_sort(thinnest.begin(), thinnest.end(), [](auto& x, auto& y) { return x.first < y.first; });
    for (auto& [least, place_] : thinnest) {
    const int to = line[place_].cell;
    double most = 0;
    // Whoever leaves the strongest place behind him.
    const Piece* best = nullptr;
    for (auto& p : all) {
        if (g.apart(p.cell, to) <= kWide || stays_(p) || (b && theatreOf(units[size_t(p.units[0])]) != of[place_])) continue;
        double less = 0, left = 1e18;
        for (int i : p.units) less += potential(units[size_t(i)]) * double(shield(units[size_t(i)]));
        for (auto& l : line) if (g.apart(l.cell, p.cell) <= kWide) left = std::min(left, holds(v, l, p.cell, less));
        if (left > 1e17 && behind - p.strength < kSpare * whole) continue;
        if (left > 1e17) left = 1e6 - g.metres(p.cell, to) / 1000;                  // behind the front, not in it: he goes first, the nearest before the others
        if (left > most) most = left, best = &p;
    }
    if (best && most >= least * kBetter + 20) return {*best, to, most > least * kBare};
    }
    return {};
}

// Broken: somebody strong is inside, and nobody before him.
Campaign::Move Campaign::relief(uint8_t n, bool every) const {
    const Ground& g = *ground;
    // What he makes for: the greatest place of ours before him, as his own staff would choose it (command.cpp, options()). Not the capital alone: it lies 500 km behind most fronts.
    const int seat_ = seat(n);
    auto goal = [&](int from) {
        int to = -1;
        double best = -1e9;
        for (auto& t : g.cities) if ((t.people >= 80 || t.capital) && (owner[size_t(t.cell)] == n || (country(t) == n && friends(n, owner[size_t(t.cell)]))) && g.apart(from, t.cell) <= kBefore && g.byLand(from, t.cell))
            if (const double v = std::min(70.0, 10 + double(t.people) / 12) + (t.cell == seat_ ? 25 : 0) - 1.6 * g.apart(from, t.cell); v > best) best = v, to = t.cell;
        return to;
    };
    auto ours = [&](int cell, int reach) { float s = 0; for (auto& u : units) if (!u.gone_() && friends(n, u.nation) && u.state != State::Mobilising && !types[size_t(u.type)].local) if (g.apart(u.train != Rail::None || u.mission == Mission::Withdraw ? std::max(0, u.target) : u.cell, cell) <= reach) s += power(u, false); return s; };
    // Whom he has on the straight way there, 30 km to either side, from where he stands now.
    auto barred = [&](int from, int capital) {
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
        const int capital = goal(s.first);
        if (capital < 0) continue;
        const int home = g.apart(s.first, capital);
        const uint8_t whose = law[size_t(s.first)];
        // On our land or a friend's, or on his own where we hold the towns behind him: elsewhere he is at home, and has broken nothing.
        if (!(whose == n || friends(n, whose) || nations[whose].fallen || enemies(n, law[size_t(capital)]))) continue;
        // How much is missing there, how near he is to what he makes for, and how much that is: a million people or the government before a market town.
        const City& aim_ = g.cities[size_t(g.city[size_t(capital)])];
        const float lack = (kMatch * expected(n, s.first, 3) - barred(s.first, capital)) * 20 / float(10 + home) * std::min(kStake, 1 + float(aim_.people) / 500 + (capital == seat_ ? 1.0f : 0.0f));
        if (lack <= worst) continue;
        // The place on his way where the relief can be before him, on its own land; the capital itself when he is as near as that.
        for (int far = kAhead;; far += 3) {
            const int p = home <= far + 3 ? capital : landing(int(std::lround(g.y(s.first) + double(g.y(capital) - g.y(s.first)) * far / home)) * g.w + int(std::lround(g.x(s.first) + double(g.x(capital) - g.x(s.first)) * far / home)), n);
            if (p >= 0 && (law[size_t(p)] == n || owner[size_t(p)] == n) && friends(n, owner[size_t(p)]) && !hostileNear(p, n)) { worst = lack, to = p; break; }
            if (p == capital) break;
        }
    }
    if (to < 0 || worst < 5) return {};
    const std::vector<Piece> all = loosePieces(n, every);
    const Piece* best = nullptr;
    double most = 0;
    const Book* b = bookOf(n);
    const int there_ = b ? theatreAt(*b, to) : 0;
    for (auto& p : all) {
        if (g.apart(p.cell, to) <= kWide) continue;
        if (const int f = theatreOf(units[size_t(p.units[0])]); b && f && f != there_ && spares(*b, f) < int32_t(5 * double(p.strength))) continue;          // no other front is stripped for this one but by the book
        float before = 0;
        for (int i : p.units) before = std::max(before, expected(n, units[size_t(i)].cell, kQuiet));
        const float beside = ours(p.cell, kQuiet) - p.strength;
        if (before > kHolds * beside + 3 * float(fort(p.cell)) / 10) continue;                    // he has an enemy of his own, and those beside him are not enough for that one
        // Whoever has just come from another place goes last: only when nobody else can.
        const bool tired = std::any_of(p.units.begin(), p.units.end(), [&](int i) { return units[size_t(i)].sent >= 0 && hour - units[size_t(i)].sent < kLain; });
        const double v = 1000 / (1 + g.metres(p.cell, to) / 1000 / 100) * double(beside + 10) / double(before + 10) * (tired ? 0.01 : 1);
        if (v > most) most = v, best = &p;
    }
    if (best) return {*best, to};
    return {};
}

// ---- What it orders ------------------------------------------------------------------------------------------------------------
// One morning's work: moves until the trains are full. How many divisions went.
int Campaign::carry(uint8_t n, bool broken, bool every, std::vector<Counsel::Named>* named) {
    std::vector<int32_t> shut;
    int sent = 0;
    const Book* b = bookOf(n);
    const std::vector<int32_t> net = !broken && b && std::any_of(b->theatres.begin(), b->theatres.end(), [&](auto& t) { return t.kind != command::Kind::Home && t.kind != command::Kind::Abroad && t.lacks() * 2 >= b->unit; }) ? lines(n) : std::vector<int32_t>{};
    bool urgent = false;                                        // a place that is bare against all others: as many as the trains take
    for (int tries = 0; tries < 5 && sent < (broken || urgent ? kLoads : 1); ++tries) {
        const Move m = broken ? relief(n, every) : cover(n, every, shut, net);
        if (m.to < 0) break;
        urgent |= m.urgent;
        const std::string who = m.who.hq >= 0 ? hqs[size_t(m.who.hq)].name : units[size_t(m.who.units[0])].name, at_ = place(m.to);
        const int went = shift(m.who, m.to, n);
        if (!went) { if (broken) break; shut.push_back(m.to); continue; }
        sent += went;
        if (named) named->push_back({m.who.hq, m.to, {m.who.units.begin(), m.who.units.end()}});
        const bool near = at_.find(' ') == std::string::npos;
        if (broken) say(Event::Note, n, m.who.cell, 1, who + " is sent " + (near ? "to " : "to the country ") + at_ + ", where the way is open to the enemy", true);
        else say(Event::Note, n, m.who.cell, 0, who + " goes by rail to the border " + (near ? "at " : "") + at_, true);
    }
    return sent;
}

bool Campaign::invaded(uint8_t n, uint8_t but) const {
    int lost = 0;
    for (int c : ground->landCells) lost += law[size_t(c)] == n && enemies(n, owner[size_t(c)]) && !(but && friends(but, owner[size_t(c)]));
    return lost >= kHouse;
}

void Campaign::generals() {
    const std::vector<int> all = at_war_;                       // shift() has it made anew
    for (int i : all) {
        const auto n = uint8_t(i);
        if (nations[n].fallen) continue;
        const bool young = hour < nations[n].warSince + kLies;
        if (hour < nations[n].warSince + kCalls) continue;
        int holds_ = 0, lost = 0;
        for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && !under_[h].empty()) holds_ += q.stance == Stance::Hold || (commanded && quiet_[n]);
        if (!holds_) continue;                                  // those that attack have other cares: resolve.cpp. A country may do both, on two fronts
        // Its own land, and that of a friend next door: what happens to one at the other end of Europe breaks no front of its own.
        Nations near = Nations{n};
        for (int c : ground->landCells) if (law[size_t(c)] == n) for (int d = 0; d < 8; ++d) if (const int q = ground->step(c, d); q >= 0 && friends(n, law[size_t(q)]) && !nations[law[size_t(q)]].fallen) near.add(law[size_t(q)]);
        for (int c : ground->landCells) lost += near.has(law[size_t(c)]) && enemies(n, owner[size_t(c)]);
        // Or it holds land of the enemy's, and he comes back there.
        bool abroad = false;
        for (size_t h = 0; h < hqs.size() && !abroad; ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.stance == Stance::Hold && q.cell >= 0 && !under_[h].empty()) abroad = enemies(n, law[size_t(q.cell)]);
        const bool broken = lost >= kLost || (abroad && relief(n, false).to >= 0);
        if (young && !broken) continue;                         // until then the plans of peace run
        const int went = carry(n, broken, false);
        if (broken && !young && went < kLoads) carry(n, false, false);    // and elsewhere, on another front of its own, it may still be quiet
        if (waits && n == player) dispatch(), counsels(broken);
    }
    // At peace, and with its divisions still under arms, a country goes by its book too: before those it has a claim on, and where somebody could come.
    if (commanded) for (int i = 1; i < here(); ++i) if (const auto n = uint8_t(i); n != player && !war(n) && !nations[n].fallen && called(n) >= 0 && bookOf(n)) if (const Book& b = *bookOf(n); std::any_of(b.theatres.begin(), b.theatres.end(), [&](auto& t) { return t.lacks() * 2 >= b.unit; })) carry(n, false, false);
}

void Campaign::heed() {
    if (!asksLeave()) return;
    counsel.agreed = hour;
    dispatch();
}

// Those it has named, once, and nobody else. Whoever has another word of his by now, is no longer where he was, or is not free in time stays.
void Campaign::dispatch() {
    if (!sends()) return;
    const std::vector<Piece> free = loosePieces(player, true);
    int sent = 0;
    for (size_t k = 0; k < counsel.moves.size() && sent < kLoads;) {
        const Counsel::Named m = counsel.moves[k];
        const bool over = hour > counsel.agreed + (counsel.relief ? kRelieves : kSends) || !friends(player, owner[size_t(m.to)]) || std::any_of(m.units.begin(), m.units.end(), [&](int32_t i) { return units[size_t(i)].gone_() || !mayTake(units[size_t(i)], true, counsel.agreed); });
        const auto p = std::find_if(free.begin(), free.end(), [&](const Piece& q) { return q.hq == m.hq && q.units == std::vector<int>(m.units.begin(), m.units.end()); });
        if (!over && p == free.end()) { ++k; continue; }        // not today
        counsel.moves.erase(counsel.moves.begin() + long(k));
        if (over) continue;
        const std::string who = p->hq >= 0 ? hqs[size_t(p->hq)].name : units[size_t(p->units[0])].name, at_ = place(m.to);
        const int went = shift(*p, m.to, player);
        if (went) say(Event::Note, player, p->cell, 1, who + " goes by rail to " + (at_.find(' ') == std::string::npos ? "" : "the country ") + at_ + ", by your order", true);
        sent += went;
    }
}

// What it would do if it might: worked out on a war of its own, and told, with the names. One answer sends those.
void Campaign::counsels(bool broken) {
    if (sends() && broken == counsel.relief) return;            // they are still going
    const bool other_ = counsel.said >= 0 && broken != counsel.relief;
    if (counsel.said >= 0 && hour < counsel.said + (broken ? other_ ? 24 : 3 * 24 : other_ ? 3 * 24 : kAgain)) return;
    if (counsel.looked >= 0 && hour < counsel.looked + (broken ? 24 : kLooks)) return;
    counsel.looked = hour;
    Campaign other = *this;
    std::vector<Counsel::Named> moves;
    int n = 0;
    for (int k = 0; k < (broken ? 3 : 40); ++k) { const int went = other.carry(player, broken, true, &moves); if (!went) break; n += went; }
    // Those that go anyhow, for he has left them to their staffs, need no yes.
    std::erase_if(moves, [&](auto& m) { return std::all_of(m.units.begin(), m.units.end(), [&](int32_t i) { return mayTake(units[size_t(i)], false, hour); }); });
    n = 0;
    std::map<int, int> gives;
    std::vector<int32_t> places;
    for (auto& m : moves) { n += int(m.units.size()); if (const int a = ends(units[size_t(m.units[0])].hq); a >= 0) gives[a] += int(m.units.size()); if (std::none_of(places.begin(), places.end(), [&](int32_t p) { return ground->apart(p, m.to) <= kWide; })) places.push_back(m.to); }
    if (n < (broken ? 1 : kWorth)) return;
    int most = -1, from = 0, stand = 0;
    for (auto& [a, k] : gives) if (k > from) from = k, most = a;
    const int32_t first = moves[0].to;
    for (auto& u : units) stand += u.inField() && friends(player, u.nation) && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && u.start >= 9000 && ground->apart(u.cell, first) <= kWide;
    const std::string at_ = (place(first).find(' ') == std::string::npos ? "at " : "") + place(first), many = std::to_string(n) + (n == 1 ? " division" : " divisions"), field = stand ? std::to_string(stand) + (stand == 1 ? " field division" : " field divisions") : std::string("no field division");
    const std::string whence = most >= 0 ? (from == n ? ", from " : ", most from ") + hqs[size_t(most)].name : "";
    counsel = {hour, first, hour, -1, broken, std::move(moves)};
    say(Event::Line, player, first, 2, broken ? "The General Staff: the enemy has broken through " + at_ + ". " + std::string(1, char(std::toupper(field[0]))) + field.substr(1) + (stand == 1 || !stand ? " stands" : " stand") + " in its way. " + many + " could go " + (places.size() > 1 ? "there and to other places in its path" : "there") + " by rail" + whence + "."
        : "The General Staff: our border is thinly held " + at_ + ", with " + field + " on 90 km. " + many + " could go " + (places.size() > 1 ? "there and to other thin places" : "there") + " by rail, some each day" + whence + ".", true);
}
}  // namespace campaign
