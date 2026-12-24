// A front that armies hold because the player has said so: docs/orders.md, rules 4 to 14. It is the border between our squares and theirs, worked out
// anew each time from who holds what, and never saved. What is saved is where each division has its post. That changes for two reasons only: the front
// is somewhere else, or a hole has to be filled, and then the reserve goes. In all other cases the limits between neighbours move, and nobody marches.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace campaign {
namespace {
// All ours, docs/orders.md: guesses to be measured.
constexpr int kBridge = 3;                                      // squares: a lake or a corner of a neutral country does not end a front
constexpr float kThin = 2.5f;                                   // km a battalion holds before somebody has to come. docs/depth.md
constexpr float kHole = 2.0f;                                   // and so many times what the others hold: a front that is thin everywhere has no hole. Chosen looking at two French
                                                                // armies on the Belgian border: squares of 8 km alone make some stretches 1.6 to 1.9 times as thin as the mean
constexpr int kShort = 3;                                       // squares: a stretch no longer than that is no hole, however few hold it. There is no smaller measure
constexpr int kOneIn = 4;                                       // of so many divisions of an army one is in reserve
constexpr double kFetched = 250e3;                              // metres: from further than that no reserve is fetched to fill a hole
constexpr int kOversea = 30;                                    // squares: whoever is further away is asked whether there is a way at all
constexpr int kLost = 20;                                       // squares: an end of a front that would have to jump further is no longer there. The longest seen when a pocket closed in Poland was 14
constexpr int kAside = 6;                                       // squares along the front: so far a division looks for a new place when the old one is gone
constexpr int kShaken = 600;                                    // cohesion: whoever has been thrown out of his post gathers himself first, where he is
constexpr int kTrains = 2;                                      // divisions that begin to load in peace, every six hours
constexpr int kBehind = 3;                                      // squares behind the front where it lies, 24 km

float capacity(const Unit& u, const Type& t) {                  // battalions fit to fight
    const float n = t.battalions > 0 ? float(t.battalions) : float(u.start) / 900;
    return std::max(0.5f, n * float(u.men) / float(std::max(1, u.start)) * (u.cohesion < 400 ? 0.5f : 1.0f));
}
// How far a square is from an end of the stretch. Forward and back count little: a front that has gone a hundred kilometres ahead or back has the same flanks as
// before, and the nearest of its squares would be somewhere else.
double aside(const Ground& g, const Directive& d, int32_t end, int32_t cell) {
    const double cx = g.mapX(d.to) - g.mapX(d.from), cy = g.mapY(d.to) - g.mapY(d.from), l = std::hypot(cx, cy), x = g.mapX(cell) - g.mapX(end), y = g.mapY(cell) - g.mapY(end);
    if (l < 30e3) return std::hypot(x, y);
    const double along = (x * cx + y * cy) / l, ahead = (x * cy - y * cx) / l;
    return std::hypot(along, 0.3 * ahead);
}
bool alike(const Directive& a, const Directive& b) { return a.against == b.against && a.from == b.from && a.to == b.to && (a.against || a.line == b.line); }
std::string near(const std::string& place) { return !place.empty() && place[0] >= 'a' && place[0] <= 'z' ? place : "at " + place; }      // "north of Radom", "at Radom"
}  // namespace

// Our squares along the border with those countries, from left to right as we look at them, in as many pieces as there are. A ring is a pocket.
Border Campaign::border(uint8_t n, uint64_t against) const {
    const Ground& g = *ground;
    Border out;
    struct Side { int cell, from, to; };                        // corners of squares: the enemy lies on the left of the way from one to the other
    std::vector<Side> sides;
    const int wide = g.w + 1;
    // A finger of conquered land one square wide is a road with his columns on it and no front: nobody gives up his trench on both sides of it.
    auto finger = [&](int x, int y) {
        if (owner[size_t(y * g.w + x)] == law[size_t(y * g.w + x)]) return false;
        int n = 0;
        for (int b = std::max(0, y - 1); b <= std::min(g.h - 1, y + 1); ++b) for (int a = std::max(0, x - 1); a <= std::min(g.w - 1, x + 1); ++a) n += g.land[size_t(b * g.w + a)] && (against >> owner[size_t(b * g.w + a)] & 1);
        return n <= 3;
    };
    auto theirs = [&](int x, int y) { if (x < 0 || y < 0 || x >= g.w || y >= g.h) return false; const auto c = size_t(y * g.w + x); return g.land[c] && (against >> owner[c] & 1) && !finger(x, y); };
    for (int c : g.landCells) if (friends(n, owner[size_t(c)]) && !(against >> owner[size_t(c)] & 1)) {        // a neighbour he guards himself against does not become ours because he is an ally by now
        const int x = g.x(c), y = g.y(c);
        auto corner = [&](int a, int b) { return (y + b) * wide + x + a; };
        if (theirs(x, y + 1)) sides.push_back({c, corner(0, 1), corner(1, 1)});
        if (theirs(x + 1, y)) sides.push_back({c, corner(1, 1), corner(1, 0)});
        if (theirs(x, y - 1)) sides.push_back({c, corner(1, 0), corner(0, 0)});
        if (theirs(x - 1, y)) sides.push_back({c, corner(0, 0), corner(0, 1)});
    }
    std::multimap<int, int> from;
    std::map<int, int> into;
    for (size_t i = 0; i < sides.size(); ++i) from.insert({sides[i].from, int(i)}), ++into[sides[i].to];
    std::vector<uint8_t> used(sides.size());
    auto follow = [&](int i) {
        std::vector<int32_t> line;
        while (i >= 0) {
            used[size_t(i)] = 1;
            if (line.empty() || line.back() != sides[size_t(i)].cell) line.push_back(sides[size_t(i)].cell);
            int next = -1;                                      // where two meet in one corner, round our own square first
            for (auto [a, b] = from.equal_range(sides[size_t(i)].to); a != b; ++a) if (!used[size_t(a->second)] && (next < 0 || (sides[size_t(a->second)].cell == sides[size_t(i)].cell && sides[size_t(next)].cell != sides[size_t(i)].cell))) next = a->second;
            i = next;
        }
        return line;
    };
    for (size_t i = 0; i < sides.size(); ++i) if (!used[i] && !into.count(sides[i].from)) out.pieces.push_back(follow(int(i)));
    for (size_t i = 0; i < sides.size(); ++i) if (!used[i]) out.rings.push_back(follow(int(i)));
    // Short breaks are bridged: the end of one and the beginning of the next, the nearest first.
    for (;;) {
        int a = -1, b = -1, best = kBridge + 1;
        for (size_t i = 0; i < out.pieces.size(); ++i) for (size_t k = 0; k < out.pieces.size(); ++k) if (i != k) if (const int d = g.apart(out.pieces[i].back(), out.pieces[k].front()); d < best) best = d, a = int(i), b = int(k);
        if (a < 0) break;
        const std::vector<int32_t> y = out.pieces[size_t(b)];
        auto& x = out.pieces[size_t(a)];
        x.insert(x.end(), y.begin() + (x.back() == y.front()), y.end());
        out.pieces.erase(out.pieces.begin() + b);
    }
    return out;
}

// Whom it looks at. Between two places of a border it is the front that runs there, whoever stands before it by now: the Belgian border is held against the Germans too.
uint64_t Campaign::whom(uint8_t n, const Directive& d) const { return d.against | (d.from >= 0 && d.to >= 0 ? uint64_t(nations[n].foes) : 0); }

// The stretch of it a directive means: all, or from one place to another.
std::vector<std::vector<int32_t>> Campaign::stretch(uint8_t n, const Directive& d) const {
    if (!d.against && !d.line.empty()) {                        // a line inside the country, manned in peace: square by square from one corner of it to the next
        std::vector<int32_t> l;
        for (size_t k = 0; k < d.line.size(); ++k) {
            const int a = d.line[k ? k - 1 : 0], b = d.line[k], n_ = std::max(1, ground->apart(a, b));
            for (int s = 0; s <= n_; ++s) if (const int32_t c = (ground->y(a) + (ground->y(b) - ground->y(a)) * s / n_) * ground->w + ground->x(a) + (ground->x(b) - ground->x(a)) * s / n_; ground->land[size_t(c)] && passes(n, owner[size_t(c)]) && (l.empty() || l.back() != c)) l.push_back(c);
        }
        return l.empty() ? std::vector<std::vector<int32_t>>{} : std::vector<std::vector<int32_t>>{l};
    }
    auto pieces = border(n, whom(n, d)).pieces;
    if (d.from < 0 || d.to < 0) return pieces;
    int pa = -1, pb = -1;
    size_t a = 0, b = 0;
    double x = 1e18, y = 1e18;
    for (size_t p = 0; p < pieces.size(); ++p) for (size_t k = 0; k < pieces[p].size(); ++k) {
        if (ground->apart(pieces[p][k], d.from) <= kLost) if (const double m = aside(*ground, d, d.from, pieces[p][k]); m < x) x = m, pa = int(p), a = k;
        if (ground->apart(pieces[p][k], d.to) <= kLost) if (const double m = aside(*ground, d, d.to, pieces[p][k]); m < y) y = m, pb = int(p), b = k;
    }
    if (pa < 0 && pb < 0) return {};                            // such a front is no more: another one far away is not the same
    if (pa == pb) {
        if (a > b) std::swap(a, b);
        return {{pieces[size_t(pa)].begin() + long(a), pieces[size_t(pa)].begin() + long(b) + 1}};
    }
    // On two pieces: of each the part towards the other place.
    auto part = [&](const std::vector<int32_t>& l, size_t k, int32_t other) {
        return ground->metres(l.front(), other) < ground->metres(l.back(), other) ? std::vector<int32_t>(l.begin(), l.begin() + long(k) + 1) : std::vector<int32_t>(l.begin() + long(k), l.end());
    };
    std::vector<std::vector<int32_t>> out;                      // one end may be gone: then as far as it goes
    if (pa >= 0) out.push_back(part(pieces[size_t(pa)], a, d.to));
    if (pb >= 0) out.push_back(part(pieces[size_t(pb)], b, d.from));
    return out;
}

bool Campaign::painted(const Hq& q) const { return q.runs && q.level <= 2 && ((q.running.stance == Stance::Attack && q.running.against && q.running.objective >= 0) || (q.running.stance == Stance::Hold && (q.running.against || (!q.running.line.empty() && q.nation == player && !war(q.nation))))); }         // an attack out of it leaves it manned: strike.cpp

bool Campaign::ordered(const Hq& q) const { return painted(q) || (q.held && q.orderIn >= 0 && q.level <= 2 && q.order.stance == Stance::Hold && (q.order.against || (!q.order.line.empty() && !war(q.nation)))); }
bool Campaign::ownFront(const Unit& u, int h) const {
    for (int k = u.hq, n = 0; k >= 0 && k != h && n < 8; k = hqs[size_t(k)].parent, ++n) if (painted(hqs[size_t(k)])) return true;
    return false;
}

bool Campaign::ownStrike(const Unit& u, int h) const {
    for (int k = u.hq, n = 0; k >= 0 && k != h && n < 8; k = hqs[size_t(k)].parent, ++n) if (striking(hqs[size_t(k)])) return true;
    return false;
}

bool Campaign::mans(int h, const Unit& u) const {
    for (int k = u.hq, n = 0; k >= 0 && k != h && n < 8; k = hqs[size_t(k)].parent, ++n) if (apart(k)) return false;        // that corps has its own order, or a course, or is asking for one
    return !u.dismissed && !types[size_t(u.type)].local;
}

// By rail to its post: that is his already, in peace and in war, and nobody else fills it.
bool Campaign::comes(const Unit& u) const { return u.nation == player && !u.held && u.train != Rail::None && u.post >= 0 && u.target >= 0 && ground->apart(u.target, u.post) <= 7; }

// Who answers for which squares, by the posts that have been given: the limit between two neighbours lies where each has as much for what he has.
FrontView Campaign::shared(const std::vector<int>& staffs) const {
    FrontView v;
    if (staffs.empty()) return v;
    const Hq& first = hqs[size_t(staffs[0])];
    const uint8_t me = first.nation;
    v.pieces = stretch(me, first.running);
    const uint64_t against = whom(me, first.running);
    const Ground& g = *ground;
    struct Post { int unit; size_t at; float men; };
    std::vector<std::vector<Post>> on(v.pieces.size());
    for (int h : staffs) for (int i : under_[size_t(h)]) {
        const Unit& u = units[size_t(i)];
        if ((u.train != Rail::None || !u.inField()) && !comes(u)) continue;
        if (u.held || u.post < 0 || hour < u.detached || !mans(h, u)) continue;
        if (u.spare) { v.reserve.push_back(i); continue; }
        int piece = -1;
        size_t at_ = 0;
        double best = 1e18;
        for (size_t p = 0; p < v.pieces.size(); ++p) for (size_t k = 0; k < v.pieces[p].size(); ++k) if (const double m = g.metres(v.pieces[p][k], u.post); m < best) best = m, piece = int(p), at_ = k;
        if (piece >= 0 && g.apart(v.pieces[size_t(piece)][at_], u.post) <= 1) on[size_t(piece)].push_back({i, at_, capacity(u, types[size_t(u.type)])});
    }
    for (size_t p = 0; p < v.pieces.size(); ++p) {
        const auto& line = v.pieces[p];
        auto& here = on[p];
        std::sort(here.begin(), here.end(), [](const Post& a, const Post& b) { return a.at != b.at ? a.at < b.at : a.unit < b.unit; });
        if (here.empty()) { v.parts.push_back({-1, int(p), 0, int(line.size()) - 1, 99, 0}); continue; }
        std::vector<float> until(line.size() + 1);              // what is to be held up to there
        for (size_t k = 0; k < line.size(); ++k) {
            const int c = line[k];
            bool river = false;
            for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && (against >> owner[size_t(q)] & 1)) river |= g.great[size_t(c)] >> d & 1;
            until[k + 1] = until[k] + (1 + std::min(2.0f, expected(me, c, 2) / 20)) * (river ? 0.5f : 1.0f) * (fort(c) > 20 ? 0.6f : 1.0f);
        }
        int begin = 0;
        for (size_t k = 0; k < here.size(); ++k) {
            int end = int(line.size()) - 1;
            if (k + 1 < here.size()) {
                const Post &a = here[k], &b = here[k + 1];
                const float to = until[a.at] + (until[b.at] - until[a.at]) * a.men / (a.men + b.men);
                end = int(a.at);
                while (end + 1 < int(b.at) && until[size_t(end) + 1] < to) ++end;
            }
            const float km = begin <= end ? (until[size_t(end) + 1] - until[size_t(begin)]) * 8 : 0.0f;          // as much as so many of open country
            v.need += km, v.men += here[k].men;
            const int from = std::min(begin, int(line.size()) - 1);
            v.parts.push_back({here[k].unit, int(p), from, begin <= end ? end : from - 1, km / here[k].men, here[k].men});          // two on the last square: the second answers for none
            begin = std::max(begin, end + 1);
        }
    }
    return v;
}

FrontView Campaign::front(int h) const {
    if (h < 0 || size_t(h) >= hqs.size() || !painted(hqs[size_t(h)])) return {};
    std::vector<int> all;
    for (size_t k = 0; k < hqs.size() && k < under_.size(); ++k) if (hqs[k].nation == hqs[size_t(h)].nation && painted(hqs[k]) && alike(hqs[k].running, hqs[size_t(h)].running)) all.push_back(int(k));
    return shared(all);
}

// Every six hours, and at once when an order has arrived. In peace as in war.
void Campaign::fronts() {
    std::vector<uint8_t> done(hqs.size());
    for (size_t h = 0; h < hqs.size(); ++h) if (!done[h] && painted(hqs[h]) && !nations[hqs[h].nation].fallen) {
        std::vector<int> group;                                 // all who hold the same one share it
        bool now = hour % 6 == 3;
        for (size_t k = h; k < hqs.size(); ++k) if (const Hq& q = hqs[k]; q.nation == hqs[h].nation && painted(q) && alike(q.running, hqs[h].running)) done[k] = 1, group.push_back(int(k)), now |= q.plan == Hq::None;
        if (now) man(group);
    }
}

// The country behind it has fallen, or been joined to ours: they halt where they are and wait for something else to do.
void Campaign::leaveFront(const std::vector<int>& staffs) {
    std::string who;
    for (size_t k = 0; k < staffs.size(); ++k) {
        Hq& q = hqs[size_t(staffs[k])];
        quit(staffs[k]);
        who += (!k ? "" : k + 1 == staffs.size() ? " and " : ", ") + q.name;
        for (int i : under_[size_t(staffs[k])]) if (Unit& u = units[size_t(i)]; (u.post >= 0 || u.spare || u.goes) && !ownFront(u, staffs[k]) && !ownStrike(u, staffs[k])) {
            u.post = -1, u.spare = u.goes = false;
            if (!u.held && u.inField() && u.train == Rail::None && u.state != State::Mobilising) send(u, Mission::Hold, u.cell, 2, true);
        }
        if (waits && q.nation == player) {                      // waits.cpp: it has no word of his any more, and asks for one. What he has signed meanwhile stays on the wire
            if (q.orderIn >= 0) { q.runs = false; continue; }
            releaseHq(staffs[k]), q.leave = Hq::Unsaid;
            come(staffs[k], Hq::Reached, q.name + " has no front any more and is waiting for your orders.");
            continue;
        }
        Directive d;
        d.stance = Stance::Halt;
        if (q.orderIn < 0) q.order = d;
        q.running = d, q.stance = Stance::Halt, q.plan = Hq::None, q.objective = -1, q.until = hour;
    }
    const Hq& q = hqs[size_t(staffs[0])];
    if (waits && q.nation == player) return;
    say(Event::Front, q.nation, q.cell, 2, who + (staffs.size() > 1 ? " have no front any more and halt" : " has no front any more and halts"), true).hq = staffs[0];
}

void Campaign::man(const std::vector<int>& staffs) {
    const Ground& g = *ground;
    const uint8_t me = hqs[size_t(staffs[0])].nation;
    std::vector<int32_t> line;                                  // all pieces one after another
    for (auto& p : stretch(me, hqs[size_t(staffs[0])].running)) line.insert(line.end(), p.begin(), p.end());
    // Who speaks for them all: one that holds. An army that attacks out of it has a goal of its own.
    int speaks = -1;
    for (int h : staffs) {
        Hq& q = hqs[size_t(h)];
        if (q.running.stance == Stance::Attack) { q.plan = Hq::Drive, q.objective = q.running.objective; continue; }
        if (speaks < 0) { speaks = h; if (q.plan == Hq::None) q.score = 0; if (q.plan == Hq::Drive) q.score = 0, q.objective = -1; }
        q.plan = Hq::Line, q.until = hour + 6;
    }
    if (line.empty()) return leaveFront(staffs);                // no such border any more
    auto nearest = [&](int cell) { size_t best = 0; double m = 1e18; for (size_t k = 0; k < line.size(); ++k) if (const double d = g.metres(line[k], cell); d < m) m = d, best = k; return best; };
    // Its two ends go with the front, so that it means the same men next week. In the order he signed too: that is this one.
    const Directive now = hqs[size_t(staffs[0])].running;
    auto end = [&](int32_t was) { int32_t best = was; double m = 1e18; for (int32_t q : line) if (g.apart(q, was) <= kLost) if (const double x = aside(g, now, was, q); x < m) m = x, best = q; return best; };
    if (now.from >= 0 && now.to >= 0) if (const int32_t a = end(now.from), b = end(now.to); a != b && (g.apart(a, now.from) > 1 || g.apart(b, now.to) > 1)) {
        for (int h : staffs) hqs[size_t(h)].running.from = a, hqs[size_t(h)].running.to = b;
        for (Hq& q : hqs) if (q.nation == me && (q.order.stance == Stance::Hold || (q.order.stance == Stance::Attack && q.order.against)) && alike(q.order, now)) q.order.from = a, q.order.to = b;       // also of those who are to join it and have not got the order yet
    }
    line.clear();                                               // and from here on it runs between them
    for (auto& p : stretch(me, hqs[size_t(staffs[0])].running)) line.insert(line.end(), p.begin(), p.end());
    struct Man { int unit, staff; };
    std::vector<int> shut;                                      // whom the enemy has gone round
    std::vector<Man> all;
    const std::vector<uint8_t> land = me == player && !war(me) ? landOf(me, line) : std::vector<uint8_t>{};       // in peace nobody goes round through another country
    for (int h : staffs) for (int i : under_[size_t(h)]) {
        Unit& u = units[size_t(i)];
        const Type& t = types[size_t(u.type)];
        if (u.goes) continue;                                   // he is with an attack: turn() says when no more
        // One the player has sent elsewhere keeps its post, but does not stand there; and one that is on its way by rail comes later.
        if (!mans(h, u)) {
            if (!ownFront(u, h) || u.dismissed) u.post = -1, u.spare = false;
            continue;
        }
        const bool cadre_ = me == player && !war(me) && u.home && u.peace > 0 && u.state == State::Mobilising && !turning(u);           // in its barracks, in peace: it goes as it is. station.cpp
        if (!land.empty() && !land[size_t(u.cell)]) { u.post = -1, u.spare = false; continue; }
        if (!war(me) && u.lodged) { u.post = -1, u.spare = false; continue; }          // he has given it a garrison elsewhere
        if (!u.inField() || (u.state == State::Mobilising && !cadre_) || u.held || u.train != Rail::None) { if (comes(u)) all.push_back({i, h}); continue; }
        if (u.cut >= 24) { u.post = -1, u.spare = false, shut.push_back(i); continue; }       // shut in: the line closes before it, and it helps itself, see drill()
        // Fortress troops hold what lies before their works, and never leave them.
        if (land.empty() && t.kind != Type::Fortress && g.apart(u.cell, line[nearest(u.cell)]) > kOversea) {        // in Africa he waits until a ship brings him
            Unit there = u;
            const int32_t to = line[nearest(u.cell)];
            there.path.clear();
            if (!route(there, to, true) || there.path.empty() || there.path.front() != to) { u.post = -1, u.spare = false; continue; }
        }
        if (t.kind == Type::Fortress) { u.post = g.apart(u.cell, line[nearest(u.cell)]) <= 1 ? u.cell : -1, u.spare = false; continue; }
        if (me == player && !war(me)) live(i, Life::ToFront);
        all.push_back({i, h});
    }
    if (all.empty()) return;

    // The staffs go with their divisions: who is called up now is sent to where they are.
    auto settle = [&](int h) {
        double x = 0, y = 0;
        int n = 0;
        for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && !u.held && u.state != State::Mobilising && u.train == Rail::None && (u.post >= 0 || u.spare) && g.apart(u.cell, line[nearest(u.cell)]) <= kOversea) x += g.x(u.cell), y += g.y(u.cell), ++n;
        if (n) if (const int c = landing(int(y / n) * g.w + int(x / n), me); c >= 0) hqs[size_t(h)].cell = c;
    };
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == me && (std::find(staffs.begin(), staffs.end(), int(h)) != staffs.end() || (q.level == 1 && !q.runs && std::find(staffs.begin(), staffs.end(), int(q.parent)) != staffs.end()))) settle(int(h));

    // The front has moved: whoever is no longer on it goes to the nearest place of it, and nobody else.
    // Which land still hangs together with the front.
    std::vector<uint8_t> whole;
    auto joined = [&](int32_t c) {
        if (whole.empty()) {
            whole.resize(g.size());
            std::vector<int32_t> queue(line);
            for (int32_t q : queue) whole[size_t(q)] = 1;
            for (size_t k = 0; k < queue.size(); ++k) for (int d = 0; d < 8; ++d) if (const int q = g.step(queue[k], d); q >= 0 && !whole[size_t(q)] && g.land[size_t(q)] && friends(me, owner[size_t(q)])) whole[size_t(q)] = 1, queue.push_back(q);
        }
        return whole[size_t(c)] > 0;
    };
    const uint64_t against = whom(me, hqs[size_t(staffs[0])].running);
    std::map<int32_t, int> crowd;
    std::vector<int> gone, late;
    int posted = 0;
    for (auto& m : all) if (Unit& u = units[size_t(m.unit)]; u.post >= 0 && !u.spare) {
        const int32_t at_ = line[nearest(u.post)];
        if (friends(me, owner[size_t(u.post)]) && g.apart(u.post, at_) <= 1) { ++crowd[u.post], ++posted; continue; }
        // The enemy has closed behind him, and where he stands is a front still: he holds it. Whoever is shut in for a day helps himself, see drill().
        bool faces = false;
        if (friends(me, owner[size_t(u.post)])) for (int d = 0; d < 8; ++d) if (const int c = g.step(u.post, d); c >= 0) faces |= g.land[size_t(c)] && (against >> owner[size_t(c)] & 1);
        if (faces && !joined(u.post)) { shut.push_back(m.unit); continue; }
        gone.push_back(m.unit);
    }
    // Each to the nearest place that is not taken, seen along the front: two stand on one another's feet, and whoever finds no room near by becomes a reserve.
    // In the order they stood in: the places found are dealt out again from left to right, so that nobody crosses his neighbour.
    const double alongX = g.mapX(line.back()) - g.mapX(line.front()), alongY = g.mapY(line.back()) - g.mapY(line.front());
    auto before = [&](int a, int b) {
        const int32_t p = units[size_t(a)].post, q = units[size_t(b)].post;
        const size_t x = nearest(p), y = nearest(q);
        if (x != y) return x < y;
        const double u = g.mapX(p) * alongX + g.mapY(p) * alongY, v = g.mapX(q) * alongX + g.mapY(q) * alongY;
        return u != v ? u < v : a < b;
    };
    std::sort(gone.begin(), gone.end(), before);
    std::vector<uint8_t> stays(line.size());                    // those who keep their posts are not passed by
    for (size_t k = 0; k < line.size(); ++k) stays[k] = crowd.count(line[k]) > 0;
    std::vector<int> found;
    std::vector<long> places;
    for (int i : gone) {
        Unit& u = units[size_t(i)];
        const long k = long(nearest(u.post));
        long to = -1;
        bool shut[2] = {false, false};
        for (long off = 0; off <= kAside && to < 0; ++off) for (int side : {0, 1}) if (const long q = side ? k + off : k - off; q >= 0 && q < long(line.size()) && !shut[side]) {
            if (off && (stays[size_t(q)] || g.apart(line[size_t(q)], line[size_t(k)]) > kAside)) shut[side] = true;       // the next piece of the front may begin far away
            if (shut[side] && g.apart(line[size_t(q)], line[size_t(k)]) > kAside) continue;
            if (crowd[line[size_t(q)]]) continue;
            bool beside = false;                                // and not beside somebody either, while there is a better one
            for (long e : {q - 1, q + 1}) beside |= off < kAside / 2 && e >= 0 && e < long(line.size()) && crowd[line[size_t(e)]] > 0;
            if (!beside) { to = q; break; }
        }
        if (to >= 0) ++crowd[line[size_t(to)]], ++posted, found.push_back(i), places.push_back(to); else u.post = -1, u.spare = true, late.push_back(i);
    }
    std::sort(places.begin(), places.end());
    for (size_t k = 0; k < found.size(); ++k) units[size_t(found[k])].post = line[size_t(places[k])];
    auto middle = [&](const std::vector<int>& v) { double x = 0; for (int i : v) x += double(nearest(units[size_t(i)].cell)); return v.empty() ? 0 : x / double(v.size()); };
    if (!posted) {
        // Nobody stands there yet. Armies, in them their corps, in those their divisions, from left to right as they are now. One in four stays back, fast ones first.
        struct Place { double army, corps, own; int unit; };
        std::vector<Place> order;
        for (int h : staffs) {
            std::vector<int> mine;
            for (auto& m : all) if (m.staff == h) mine.push_back(m.unit);
            std::stable_sort(mine.begin(), mine.end(), [&](int a, int b) { return types[size_t(units[size_t(a)].type)].speed > types[size_t(units[size_t(b)].type)].speed; });
            const size_t back = mine.size() / size_t(kOneIn);
            for (size_t k = 0; k < mine.size(); ++k) units[size_t(mine[k])].spare = k < back, units[size_t(mine[k])].post = -1;
            mine.erase(mine.begin(), mine.begin() + long(back));
            const double army = middle(mine);
            for (int i : mine) {
                std::vector<int> corps;
                for (int j : mine) if (units[size_t(j)].hq == units[size_t(i)].hq) corps.push_back(j);
                order.push_back({army, middle(corps), double(nearest(units[size_t(i)].cell)), i});
            }
        }
        std::stable_sort(order.begin(), order.end(), [&](const Place& a, const Place& b) {
            if (a.army != b.army) return a.army < b.army;
            if (a.corps != b.corps) return a.corps < b.corps;
            if (units[size_t(a.unit)].hq != units[size_t(b.unit)].hq) return units[size_t(a.unit)].hq < units[size_t(b.unit)].hq;
            return a.own != b.own ? a.own < b.own : a.unit < b.unit;
        });
        float sum = 0, past = 0;
        for (auto& o : order) sum += capacity(units[size_t(o.unit)], types[size_t(units[size_t(o.unit)].type)]);
        for (auto& o : order) {
            const float own = capacity(units[size_t(o.unit)], types[size_t(units[size_t(o.unit)].type)]);
            units[size_t(o.unit)].post = line[std::min(line.size() - 1, size_t((past + own / 2) / sum * float(line.size())))], past += own;
        }
        // On paper, before anybody marches: each to the middle of what falls to him, until those between fixed works have as much as the others.
        for (int turn = 0; turn < 40; ++turn) {
            const FrontView v = shared(staffs);
            bool moved = false;
            for (auto& p : v.parts) if (p.unit >= 0 && p.last >= p.first && types[size_t(units[size_t(p.unit)].type)].kind != Type::Fortress) {
                const int32_t to = v.pieces[size_t(p.piece)][size_t((p.first + p.last) / 2)];
                if (int32_t& post = units[size_t(p.unit)].post; post != to) post = to, moved = true;
            }
            if (!moved) break;
        }
    }
    // New ones, and those there was no room for: into the reserve while that is short of its quarter, or to where it is thinnest.
    std::vector<int> fresh;
    auto rested = [&](int i) { const Unit& u = units[size_t(i)]; return u.state == State::Ready && u.cohesion >= kShaken && std::find(late.begin(), late.end(), i) == late.end(); };         // fit to be sent somewhere, and not just come out of the line
    for (int h : staffs) {
        int n = 0, back = 0;
        for (auto& m : all) if (m.staff == h) ++n, back += units[size_t(m.unit)].spare;
        for (auto& m : all) if (m.staff == h) if (Unit& u = units[size_t(m.unit)]; u.post < 0 && !u.spare) { if (back < n / kOneIn) u.spare = true, ++back; else fresh.push_back(m.unit); }
        // Some have been taken out or lost: then more lie in reserve than one in four, and those go into the line. Never the other way round: nobody is
        // taken out of his trench to make up a reserve.
        for (auto m = all.rbegin(); m != all.rend() && back > n / kOneIn; ++m) if (Unit& u = units[size_t(m->unit)]; m->staff == h && u.spare && rested(m->unit)) u.spare = false, u.post = -1, --back, fresh.push_back(m->unit);
    }
    auto staffOf = [&](int unit) { for (auto& m : all) if (m.unit == unit) return m.staff; return -1; };
    // Holes, the worst first: a new one goes in, not too far from where he is, or the nearest of the reserve, of its own army if there is one.
    int32_t open = -1;
    int whose = staffs[0];
    std::vector<int> bare;                                      // holes for which there is nobody near
    for (size_t turn = 0; turn <= all.size() * 2; ++turn) {
        const FrontView v = shared(staffs);
        const FrontView::Part* worst = nullptr;
        const int first = fresh.empty() ? -1 : fresh.front();
        auto bad = [&](const FrontView::Part& p) { return first < 0 ? double(p.load) : double(p.load) / (1 + g.metres(units[size_t(first)].cell, v.pieces[size_t(p.piece)][size_t((p.first + std::max(p.first, p.last)) / 2)]) / 60e3); };
        for (auto& p : v.parts) if (std::find(bare.begin(), bare.end(), p.unit) == bare.end() && (p.unit < 0 || p.last - p.first >= kShort || first >= 0)) if (!worst || bad(p) > bad(*worst)) worst = &p;
        if (!worst || (worst->load <= std::max(kThin, kHole * v.need / std::max(1.0f, v.men)) && first < 0)) break;
        // The longer side of the stretch, seen from who has it; the middle of one that nobody has.
        const auto& l = v.pieces[size_t(worst->piece)];
        int at_ = (worst->first + worst->last) / 2;
        if (worst->unit >= 0) {
            int own = worst->first;
            double m = 1e18;
            for (int k = worst->first; k <= worst->last; ++k) if (const double d = g.metres(l[size_t(k)], units[size_t(worst->unit)].post); d < m) m = d, own = k;
            at_ = own - worst->first > worst->last - own ? (worst->first * 2 + own) / 3 : (worst->last * 2 + own) / 3;
        }
        const int32_t cell = l[size_t(std::clamp(at_, worst->first, std::max(worst->first, worst->last)))];
        const int army = worst->unit >= 0 ? staffOf(worst->unit) : -1;
        int go = -1;
        if (first >= 0) go = first, fresh.erase(fresh.begin());
        else {
            double best = kFetched;
            for (auto& m : all) if (const Unit& u = units[size_t(m.unit)]; u.spare && rested(m.unit)) if (const double d = g.metres(u.cell, cell) + (m.staff == army || army < 0 ? 0 : 40e3); d < best) best = d, go = m.unit;
        }
        if (go < 0) {                                           // nobody near: the line bends, and he is told
            if (open < 0) open = cell, whose = army >= 0 ? army : staffs[0];
            bare.push_back(worst->unit);
            continue;
        }
        units[size_t(go)].post = cell, units[size_t(go)].spare = false;
    }
    if (me == player && !war(me)) for (int i : fresh) units[size_t(i)].spare = true;         // for whom there is no hole lies behind it: in peace nobody goes to and fro
    // The reserve lies behind the weakest part of its army, and stays there until the front has come too near or gone too far.
    const FrontView v = shared(staffs);
    for (auto& m : all) if (Unit& u = units[size_t(m.unit)]; u.spare) {
        const int off = u.post >= 0 ? g.apart(u.post, line[nearest(u.post)]) : -1;
        if (off >= 1 && off <= kBehind * 2 && friends(me, owner[size_t(u.post)])) continue;
        const FrontView::Part* worst = nullptr;                 // the first time; later it goes back or forward with the front where it is
        if (u.post < 0 && std::find(late.begin(), late.end(), m.unit) == late.end()) for (auto& p : v.parts) if (p.unit >= 0 && staffOf(p.unit) == m.staff && (!worst || p.load > worst->load)) worst = &p;
        const int32_t before = worst ? v.pieces[size_t(worst->piece)][size_t((worst->first + std::max(worst->first, worst->last)) / 2)] : line[nearest(u.cell)];
        int best = -1;
        double value = -1e18;
        for (int y = -kBehind; y <= kBehind; ++y) for (int x = -kBehind; x <= kBehind; ++x) {
            const int qx = g.x(before) + x, qy = g.y(before) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int c = qy * g.w + qx;
            if (!g.land[size_t(c)] || !friends(me, owner[size_t(c)])) continue;
            const double deep = std::min(g.metres(c, line[nearest(c)]), kBehind * 8000.0) - 0.3 * g.metres(c, before) - 4000.0 * crowd[c];
            if (deep > value) value = deep, best = c;
        }
        if (best >= 0) u.post = best, ++crowd[best];
    }
    int going = 0;
    // Who is not where he belongs is told, by the player's order. Who fights or runs is not disturbed.
    for (auto& m : all) {
        Unit& u = units[size_t(m.unit)];
        if (u.train != Rail::None || u.goes) continue;          // it is coming, or goes with the attack
        if (u.post < 0 || (u.state != State::Ready && !(companies && u.state == State::Away)) || hour < u.detached) continue;
        // Thrown out of it: he gathers himself first where he has stopped, instead of running into the same enemy again.
        if (u.cohesion < kShaken && u.cell != u.post && u.mission == Mission::Hold && u.nextTarget < 0 && g.apart(u.cell, u.post) <= 6 && friends(me, owner[size_t(u.cell)])) continue;
        const Mission what = u.spare ? Mission::Reserve : Mission::Hold;
        if (u.mission == what && u.target == u.post && u.nextTarget < 0) continue;
        if (!war(me) && me == player && g.apart(u.cell, u.post) > 8 && u.next < 0 && u.nextTarget < 0 && u.target != u.post) {        // in peace the trains run for them
            if (going >= kTrains) continue;                     // six hours from now
            if (entrain(m.unit, u.post)) { ++going; continue; }
        }
        if (war(me) && longWay(u, u.post) && entrain(m.unit, u.post)) continue;           // and in war for whoever has days to walk: a reserve army on foot comes when it is over
        send(u, what, u.post, u.target == u.post || u.told ? 2 : settling(hqs[size_t(m.staff)], (nations[me].planHours + 1) / 2), true);
    }
    // He hears of a hole once a day at most, and of the same one again only after three. The place is remembered with the first of them, whosever it is.
    if (speaks < 0) {                                           // they all attack: no place to remember a hole in, so every two days at most
        if (Hq& q = hqs[size_t(staffs[0])]; open >= 0 && hour >= q.hold + 48) q.hold = hour, say(Event::Front, me, open, 2, hqs[size_t(whose)].name + " is attacking and has too few troops left to hold its front " + near(place(open)), true).hq = whose;
        return;
    }
    Hq& q = hqs[size_t(speaks)];
    if (open >= 0 && (q.objective < 0 || g.apart(q.objective, open) > 4 || hour >= q.hold + 72) && hour >= q.hold + 24) {
        q.hold = hour, q.objective = open;
        say(Event::Front, me, open, 2, hqs[size_t(whose)].name + " has too few troops to hold its front " + near(place(open)) + (v.reserve.empty() ? " and no reserve left" : ", and its reserve is used up or too far away"), true).hq = whose;
    } else if (open >= 0 && q.objective < 0) q.objective = open;
    else if (open < 0 && hour >= q.hold + 72) q.objective = -1;
    // And of divisions the enemy has gone round, when there are more of them than he knows. A staff that holds has no score for its plan: the number is kept there.
    if (shut.size() > 1 && int(shut.size()) >= (q.score > 1 ? q.score + 3 : 2)) say(Event::Front, me, units[size_t(shut[0])].cell, 2, std::to_string(shut.size()) + " divisions are surrounded " + near(place(units[size_t(shut[0])].cell)), true).unit = shut[0];
    if (shut.size() < 2 || int(shut.size()) >= (q.score > 1 ? q.score + 3 : 2)) q.score = int16_t(shut.size());
}
}  // namespace campaign
