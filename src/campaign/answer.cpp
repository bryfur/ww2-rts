// What a staff does when a front breaks, on either side of the break. Four times a day, for every country at war and by the same rules; no country, place or date is named here.
//  - Who is about to be shut in leaves in time: land that hangs on the rest of its own by a neck the enemy can close (sacks()). Who holds a great town stays, and so does whoever has nobody strong at the neck.
//  - Who has gone far on a narrow way gets cut off: all who are free within two days' march of the thinnest place of his neck strike there together, whoever of them stands on which side of it.
//  - Whoever breaks through covers his own neck with those on foot, who come behind; the quick ones go on.
//  - An army that cannot hold where it is looks for the next line behind it (lineBehind()): a river, hills, works. Whoever of it is not in contact goes there first and digs; the rest follows when it must (defend()).
// Nobody moves here who goes by the player's word (mayTake()). general.cpp brings those who come from afar.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// All ours.
constexpr int kNeck = 4;                                        // steps from his land on one side to his land on the other, across: 24 km of ours at the most, a night's march for either half of the pincers
constexpr int kFree = 60;                                       // squares, 3,800 square km: land that hangs together by more than necks and is larger than that is no sack
constexpr int kStrikers = 6;                                    // squares from the neck: a division on foot is there in two days
constexpr int kGuards = 8;                                      // squares: who comes to cover a neck of one's own
constexpr int kCovers = 4;                                      // divisions for one neck
constexpr float kWorthIt = 8;                                   // strength of a division: less is not worth a blow, or a guard
constexpr float kPrize = 0.8f;                                  // times the usual odds when twice as much is shut in as holds the neck
constexpr int kStrikes = 30, kStays = 48;                       // hours before its own staff has it again
constexpr int kNearest = 4, kFarthest = 10;                     // squares behind the army: a line nearer than that he is at tomorrow, one farther gives away what need not be given
constexpr float kStep = 0.12f;                                  // what a square of land given up counts against ground that holds
}  // namespace

// Land of one side that hangs on the rest of it by necks, with who stands in it. side: of side_. What belongs to whom everybody sees.
std::vector<Campaign::Sack> Campaign::sacks(int side) const {
    const Ground& g = *ground;
    std::vector<Sack> out;
    std::vector<uint8_t> kind(kNations);                        // 1 ours, 2 the enemy's
    for (int n : at_war_) kind[size_t(n)] = side_[size_t(n)] == side ? 1 : against_[side] >> n & 1 ? 2 : 0;
    std::vector<uint8_t> who(g.size()), near(g.size());
    for (int c : g.landCells) who[size_t(c)] = kind[owner[size_t(c)]];
    std::vector<int32_t> edge, necks;
    for (int c : g.landCells) if (who[size_t(c)] == 1) for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && who[size_t(q)] == 2) { edge.push_back(c); break; }
    for (int c : edge) for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? c : g.step(c, d); q >= 0 && who[size_t(q)] == 1 && !near[size_t(q)]) {
        near[size_t(q)] = 1;
        for (int e = 0; e < 4; ++e) {
            int far[2] = {9, 9};
            for (int s = 0; s < 2; ++s) for (int k = 1, p = q; k < kNeck; ++k) { p = g.step(p, e + 4 * s); if (p < 0) break; if (who[size_t(p)] == 2) { far[s] = k; break; } }
            if (far[0] + far[1] <= kNeck) { near[size_t(q)] = 2, necks.push_back(q); break; }
        }
    }
    if (necks.empty()) return out;
    // The pieces beside the necks. A large one is the country, a small one a sack.
    std::vector<int32_t> piece(g.size());                       // 0 not looked at, -1 free land, else 1 + its number
    std::vector<int32_t> todo;
    for (int n : necks) for (int d = 0; d < 8; ++d) if (const int s = g.step(n, d); s >= 0 && who[size_t(s)] == 1 && near[size_t(s)] != 2 && !piece[size_t(s)]) {
        const int mark = int(out.size()) + 1;
        todo.assign(1, s), piece[size_t(s)] = mark;
        bool free_ = false;
        for (size_t k = 0; k < todo.size() && !free_; ++k) {
            free_ = todo.size() > size_t(kFree);
            for (int e = 0; e < 8 && !free_; ++e) if (const int q = g.step(todo[k], e); q >= 0 && who[size_t(q)] == 1 && near[size_t(q)] != 2) { if (piece[size_t(q)] == -1) free_ = true; else if (!piece[size_t(q)]) piece[size_t(q)] = mark, todo.push_back(q); }
        }
        if (free_) { for (int c : todo) piece[size_t(c)] = -1; continue; }
        out.push_back({todo, {}, {}, 0, -1});
    }
    // The necks that lead from each to free land, those nearest to it first; without any it is shut already, or an island.
    for (size_t s = 0; s < out.size(); ++s) {
        Sack& k = out[s];
        std::vector<int32_t> way(k.cells), from(g.size(), -1);
        for (int c : way) from[size_t(c)] = c;
        int end = -1;
        for (size_t i = 0; i < way.size() && end < 0; ++i) for (int d = 0; d < 8 && end < 0; ++d) if (const int q = g.step(way[i], d); q >= 0 && who[size_t(q)] == 1 && from[size_t(q)] < 0) { from[size_t(q)] = way[i]; if (piece[size_t(q)] == -1) end = q; else way.push_back(q); }
        if (end < 0) continue;
        k.out = end;
        for (int c = from[size_t(end)]; c >= 0 && near[size_t(c)] == 2 && from[size_t(c)] != c; c = from[size_t(c)]) k.neck.push_back(c);
    }
    std::erase_if(out, [](const Sack& k) { return k.out < 0 || k.neck.empty(); });
    for (Sack& k : out) for (int c : k.cells) for (int i : at(c)) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && side_[u.nation] == side) k.units.push_back(i), k.inside += power(u, false);
    return out;
}

void Campaign::respond() {
    if (hour % 6 != 4 || side_.empty()) return;
    const Ground& g = *ground;
    std::vector<std::vector<Sack>> all(kSides);
    for (int s = 0; s < kSides; ++s) if (against_[s]) all[size_t(s)] = sacks(s);
    auto field = [&](const Unit& u) { const Type& t = types[size_t(u.type)]; return u.inField() && u.state == State::Ready && u.train == Rail::None && t.kind != Type::Fortress && !t.local && !u.held && !u.goes && u.post < 0 && u.stand < 0 && hour >= u.detached; };
    auto stance = [&](const Unit& u) { const int a = ends(u.hq); return a < 0 ? Stance::Stand : hqs[size_t(a)].stance; };
    std::vector<uint8_t> in(units.size());
    for (auto& v : all) for (Sack& k : v) for (int i : k.units) in[size_t(i)] = 1;

    for (int s = 0; s < kSides; ++s) for (Sack& k : all[size_t(s)]) {
        if (k.inside < kWorthIt) continue;
        // Out of it, while there is a way.
        int went = 0, who = -1;
        for (int i : k.units) {
            Unit& u = units[size_t(i)];
            if (!field(u) || (stance(u) != Stance::Hold && stance(u) != Stance::Halt) || u.mission == Mission::Withdraw || u.nextMission == Mission::Withdraw || u.mission == Mission::Refuge || !mayTake(u, false, hour)) continue;
            const int town = g.city[size_t(u.cell)] >= 0 ? g.cities[size_t(g.city[size_t(u.cell)])].people : 0;
            if (town >= 80 || stronghold(u.cell)) continue;     // that is held to the last: drill()
            const int neck = k.neck[k.neck.size() / 2];
            float ours = 0;
            for (int c : k.neck) for (int j : at(c)) if (friends(u.nation, units[size_t(j)].nation)) ours += power(units[size_t(j)], false);
            if (expected(u.nation, neck, 3) <= ours + kWorthIt) continue;        // nobody there who could close it
            int to = -1;
            double far = 1e18;
            for (int r = 1; r < 8; ++r) for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
                const int qx = g.x(k.out) + x, qy = g.y(k.out) + y;
                if (std::max(std::abs(x), std::abs(y)) != r || qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
                const int c = qy * g.w + qx;
                if (!g.land[size_t(c)] || !friends(u.nation, owner[size_t(c)]) || hostileNear(c, u.nation) || at(c).size() >= 2 || expected(u.nation, c, 2) > 0) continue;
                const double m = g.metres(c, k.out) + 6e3 * double((c * 7 + i) % 4);        // side by side, and not all at one crossroads
                if (m < far) far = m, to = c;
            }
            if (to < 0) continue;
            send(u, Mission::Withdraw, to, nations[u.nation].planHours / 2), u.detached = hour + kStays, ++went, who = i;
        }
        if (went >= 2) say(Event::FallsBack, units[size_t(who)].nation, k.cells[0], went >= 4 ? 2 : 1, std::to_string(went) + " divisions leave the country " + (place(k.cells[0]).find(' ') == std::string::npos ? "round " : "") + place(k.cells[0]) + " before the enemy can shut them in", true);
        // Or, on the way forward: those on foot hold the way open for those who have gone ahead.
        if (std::none_of(k.units.begin(), k.units.end(), [&](int i) { return stance(units[size_t(i)]) == Stance::Attack; })) continue;
        int covers = 0;
        for (size_t c = k.neck.size(); c-- > 0 && covers < kCovers;) {
            const int cell = k.neck[c];
            bool held_ = false;
            for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? cell : g.step(cell, d); q >= 0) for (int j : at(q)) held_ |= side_[units[size_t(j)].nation] == s && !in[size_t(j)] && units[size_t(j)].mission == Mission::Hold;
            if (held_) { ++covers; continue; }
            int best = -1, near_ = kGuards + 1;
            for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; side_[u.nation] == s && !in[i] && field(u) && u.assault < 0 && stance(u) == Stance::Attack && !types[size_t(u.type)].motorised && u.cohesion > 500 && mayTake(u, false, hour) && !hostileNear(u.cell, u.nation)) if (const int a = g.apart(u.cell, cell); a < near_) near_ = a, best = int(i);
            if (best < 0) continue;
            Unit& u = units[size_t(best)];
            send(u, Mission::Hold, cell, nations[u.nation].planHours / 2), u.detached = hour + kStays, ++covers;
        }
    }

    // Whoever stands long and thin: at his neck, from both sides of it.
    for (int s = 0; s < kSides; ++s) for (int t = 0; t < kSides; ++t) if (s != t && against_[s]) for (Sack& k : all[size_t(t)]) {
        if (k.units.empty() || !(against_[s] >> units[size_t(k.units[0])].nation & 1)) continue;
        // The staff that has most there decides, by what its country knows.
        std::vector<int> free_;
        std::map<uint8_t, float> has;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; side_[u.nation] == s && !in[i] && field(u) && u.cohesion > 650 && stores(u) > 250 && u.mission != Mission::Withdraw && mayTake(u, false, hour))
            if (std::any_of(k.neck.begin(), k.neck.end(), [&](int c) { return g.apart(c, u.cell) <= kStrikers; })) free_.push_back(int(i)), has[u.nation] += power(u, true);
        if (free_.size() < 2) continue;
        const uint8_t me = std::max_element(has.begin(), has.end(), [](auto& a, auto& b) { return a.second < b.second; })->first;
        float shut = 0;
        for (int c : k.cells) shut += worth(me, c) > 0 ? float(fear_[me][size_t(c)]) / 10 : 0;
        if (shut < kWorthIt) continue;                          // nobody known there who would be missed
        int to = -1;
        float most = 0, need_ = 0;
        for (int c : k.neck) {
            float with = 0;
            for (int i : free_) if (g.apart(units[size_t(i)].cell, c) <= kStrikers) with += power(units[size_t(i)], true);
            const float next = expected(me, c, 1), there = 1.35f * next + 0.35f * (expected(me, c, 3) - next) + 1, need = float(nations[me].boldness) / 100 * (shut > 2 * there ? kPrize : 1.0f);
            if (with > need * there && with - need * there > most) most = with - need * there, to = c, need_ = need * there;
        }
        if (to < 0) continue;
        // No more than twice what it takes, the nearest first.
        std::stable_sort(free_.begin(), free_.end(), [&](int a, int b) { return g.apart(units[size_t(a)].cell, to) < g.apart(units[size_t(b)].cell, to); });
        float sent = 0;
        int many = 0;
        for (int i : free_) if (Unit& u = units[size_t(i)]; g.apart(u.cell, to) <= kStrikers && (sent < 2 * need_ || many < 2)) sent += power(u, true), ++many, send(u, Mission::Attack, to, nations[u.nation].planHours / 2), u.detached = hour + kStrikes;
        const int a = ends(units[size_t(free_[0])].hq);
        say(Event::Strikes, me, to, shut >= 4 * kWorthIt ? 2 : 1, (a >= 0 ? hqs[size_t(a)].name : nations[me].name) + " strikes at the flank of the enemy " + (place(to).find(' ') == std::string::npos ? "at " : "") + place(to) + ", to cut off those who have gone on", true).hq = a;
    }
}

// The next line behind an army that will not hold where it is: across the way he comes, as wide as the army stands, where ground, rivers and works help most and least is given up for it. cell -1: none.
Leg Campaign::lineBehind(int index, const std::vector<int>& mine) const {
    const Ground& g = *ground;
    const Hq& q = hqs[size_t(index)];
    const uint8_t me = q.nation;
    if (q.cell < 0 || mine.empty()) return {};
    double ex = 0, ey = 0, e = 0;
    for (auto& s : seen_[me]) if (g.apart(s.first, q.cell) <= 14) ex += g.x(s.first) * double(s.second), ey += g.y(s.first) * double(s.second), e += s.second;
    if (e <= 0) return {};
    double ax = g.x(q.cell) - ex / e, ay = g.y(q.cell) - ey / e;
    const double l = std::hypot(ax, ay);
    if (l > 0.1) ax /= l, ay /= l; else ax = ay = 0;
    if (const int home_ = seat(me); home_ >= 0 && friends(me, owner[size_t(home_)])) if (const double hx = g.x(home_) - g.x(q.cell), hy = g.y(home_) - g.y(q.cell), m = std::hypot(hx, hy); m > 2) ax += 0.7 * hx / m, ay += 0.7 * hy / m;
    const double m = std::hypot(ax, ay);
    if (m < 0.2) return {};
    ax /= m, ay /= m;
    double lo = 1e9, hi = -1e9;
    for (int i : mine) if (const Unit& u = units[size_t(i)]; types[size_t(u.type)].kind != Type::Fortress && g.apart(u.cell, q.cell) <= 14) { const double a = (g.x(u.cell) - g.x(q.cell)) * -ay + (g.y(u.cell) - g.y(q.cell)) * ax; lo = std::min(lo, a), hi = std::max(hi, a); }
    if (lo > hi) return {};
    lo -= 1, hi += 1;
    static const float land[] = {0, 0, 0.3f, 0.3f, 0.35f, 0.9f};
    Leg best;
    float most = -1e9f;
    for (int back = kNearest; back <= kFarthest; ++back) {
        float sum = 0;
        int n = 0, bad = 0, first = -1, last = -1, middle = -1;
        for (double a = lo; a <= hi + 0.01; a += 1) {
            const int x = int(std::lround(g.x(q.cell) + ax * back - ay * a)), y = int(std::lround(g.y(q.cell) + ay * back + ax * a));
            ++n;
            const int c = x < 0 || y < 0 || x >= g.w || y >= g.h ? -1 : y * g.w + x;
            if (c < 0 || !g.land[size_t(c)] || !friends(me, owner[size_t(c)])) { ++bad; continue; }
            if (first < 0) first = c;
            last = c;
            if (a <= (lo + hi) / 2 + 0.5) middle = c;
            const int d = g.direction(c, std::clamp(y - int(std::lround(ay * 3)), 0, g.h - 1) * g.w + std::clamp(x - int(std::lround(ax * 3)), 0, g.w - 1));       // towards him
            float v = land[g.land[size_t(c)]] + (friends(me, law[size_t(c)]) ? float(fort(c)) / 50 : 0.0f) + (made(c, me) ? float(made(c, me)) / 1000 : 0.0f);
            bool great = false, river = false;
            for (int o : {(d + 7) % 8, d, (d + 1) % 8}) great |= g.great[size_t(c)] >> o & 1, river |= g.river[size_t(c)] >> o & 1;
            v += great ? 1.5f : river ? 0.5f : 0.0f;
            if (expected(me, c, 1) > 0) v -= 2;                 // he is there already
            sum += v;
        }
        if (n < 1 || bad * 3 > n || first < 0) continue;
        if (const float v = sum / float(n) - kStep * float(back - kNearest); v > most) most = v, best.cell = first, best.end = last, best.name = place(middle >= 0 ? middle : first);
    }
    if (best.cell == best.end) best.end = -1;
    return best;
}
}  // namespace campaign
