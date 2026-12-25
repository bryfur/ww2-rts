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
constexpr int kLong = 3;                                        // squares of neck: beyond that whoever stands on it is inside
constexpr int kFree = 60;                                       // squares, 3,800 square km: land that hangs together by more than necks and is larger than that is no sack
constexpr int kStrikers = 6;                                    // squares from the neck: a division on foot is there in two days
constexpr int kGuards = 12;                                     // squares: who comes to cover a neck of one's own, three or four days on foot
constexpr int kSpear = 6;                                       // squares, 48 km: so far ahead of free land it is a spearhead
constexpr int kCovers = 6;                                      // divisions for one neck, and no more than one for two of those it leads to
constexpr float kWorthIt = 8;                                   // strength of a division: less is not worth a blow, or a guard
constexpr float kPrize = 0.8f;                                  // times the usual odds when twice as much is shut in as holds the neck
constexpr int kGoal = 6;                                        // squares about the place an attack makes for: whoever is there will be before it when it comes
constexpr float kCatch = 40;                                    // strength of an army of four divisions: for that the point of an attack turns round
constexpr int kTurns = 6;                                       // squares, 48 km, a day's drive back: for nobody who is farther behind than that does it turn at all. In May 1940 two corps drove back 100 km to the Belgians at Liège, twice
constexpr int kStrikes = 30, kStays = 48;                       // hours before its own staff has it again, after the order is there. That takes the whole way from the top, for it goes over the heads of several armies
constexpr int kNearest = 4, kFarthest = 10;                     // squares behind the army: a line nearer than that he is at tomorrow, one farther gives away what need not be given
constexpr int kSees = 25, kPocket = 1500;                       // onwards(): squares about a group in which it looks for its next goal, five days for it; and 96,000 square km: more land than that is a country and no pocket
constexpr int kNearPort = 3, kBehind = 4;                       // squares: a harbour as near as that to where it comes to the sea; those on foot as near as that behind it
constexpr float kDaysCost = 4;                                  // strength shut in that a square of the way has to be worth
constexpr float kStep = 0.12f;                                  // what a square of land given up counts against ground that holds
}  // namespace

// Land of one side that hangs on the rest of it by necks, with who stands in it. side: of side_. What belongs to whom everybody sees. borders: the squares beside one of another owner.
std::vector<Campaign::Sack> Campaign::sacks(int side, const std::vector<int32_t>& borders) const {
    const Ground& g = *ground;
    std::vector<Sack> out;
    std::vector<uint8_t> kind(kNations);                        // 1 ours, 2 the enemy's
    for (int n : at_war_) kind[size_t(n)] = side_[size_t(n)] == side ? 1 : against_[side].has(n) ? 2 : 0;
    // The map has half a million squares, and this looks at some thousands: what it writes on them stays from one call to the next, and each wipes up behind itself.
    struct Notes {
        std::vector<uint8_t> near, done;
        std::vector<int8_t> piece;                              // 0 not looked at, -1 free land, 1 a small piece
        std::vector<int16_t> steps;
        std::vector<int32_t> from, edge, necks, seen, all, way, todo;           // edge: ours beside his; necks: ours between his; seen, all: squares with something in near, in piece
        void wipe() { for (int c : seen) near[size_t(c)] = 0; for (int c : all) piece[size_t(c)] = 0; for (int c : way) steps[size_t(c)] = 0, done[size_t(c)] = 0, from[size_t(c)] = -1; edge.clear(), necks.clear(), seen.clear(), all.clear(), way.clear(); }
    };
    static thread_local Notes notes;
    if (notes.near.size() != g.size()) notes = {}, notes.near.assign(g.size(), 0), notes.done.assign(g.size(), 0), notes.piece.assign(g.size(), 0), notes.steps.assign(g.size(), 0), notes.from.assign(g.size(), -1);
    struct Wipe { ~Wipe() { notes.wipe(); } } wipe;
    auto& [near, done, piece, steps, from, edge, necks, seen, all, way, todo] = notes;
    auto who = [&](int c) { return kind[owner[size_t(c)]]; };
    for (int c : borders) if (who(c) == 1) for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && who(q) == 2) { edge.push_back(c); break; }
    for (int c : edge) for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? c : g.step(c, d); q >= 0 && who(q) == 1 && !near[size_t(q)]) {
        near[size_t(q)] = 1, seen.push_back(q);
        for (int e = 0; e < 4; ++e) {
            int far[2] = {9, 9};
            for (int s = 0; s < 2; ++s) for (int k = 1, p = q; k < kNeck; ++k) { p = g.step(p, e + 4 * s); if (p < 0) break; if (who(p) == 2) { far[s] = k; break; } }
            if (far[0] + far[1] <= kNeck) { near[size_t(q)] = 2, necks.push_back(q); break; }
        }
    }
    if (necks.empty()) return out;
    // The pieces beside the necks. A large one is the country.
    for (int n : necks) for (int d = 0; d < 8; ++d) if (const int s = g.step(n, d); s >= 0 && who(s) == 1 && near[size_t(s)] != 2 && !piece[size_t(s)]) {
        todo.assign(1, s), piece[size_t(s)] = 1;
        bool free_ = false;
        for (size_t k = 0; k < todo.size() && !free_; ++k) {
            free_ = todo.size() > size_t(kFree);
            for (int e = 0; e < 8 && !free_; ++e) if (const int q = g.step(todo[k], e); q >= 0 && who(q) == 1 && near[size_t(q)] != 2) { if (piece[size_t(q)] == -1) free_ = true; else if (!piece[size_t(q)]) piece[size_t(q)] = 1, todo.push_back(q); }
        }
        if (free_) for (int c : todo) piece[size_t(c)] = -1;
        all.insert(all.end(), todo.begin(), todo.end());
    }
    // From free land inwards, over necks and small pieces: how many steps, and by which square. What is not reached is shut in already, or an island.
    for (int n : necks) for (int d = 0; d < 8 && !steps[size_t(n)]; ++d) if (const int q = g.step(n, d); q >= 0 && who(q) == 1 && near[size_t(q)] != 2 && piece[size_t(q)] == -1) steps[size_t(n)] = 1, from[size_t(n)] = q, way.push_back(n);
    for (size_t i = 0; i < way.size(); ++i) for (int d = 0; d < 8; ++d) if (const int q = g.step(way[i], d); q >= 0 && who(q) == 1 && !steps[size_t(q)] && (near[size_t(q)] == 2 || piece[size_t(q)] == 1)) steps[size_t(q)] = int16_t(steps[size_t(way[i])] + 1), from[size_t(q)] = way[i], way.push_back(q);
    // Inside is a small piece, and a long neck from its third square on: a column on a road is nothing but neck.
    auto inside = [&](int c) { return steps[size_t(c)] && (piece[size_t(c)] == 1 || steps[size_t(c)] >= kLong); };
    for (int c : way) if (inside(c) && !done[size_t(c)]) {
        Sack k;
        k.cells.assign(1, c), done[size_t(c)] = 1;
        for (size_t i = 0; i < k.cells.size(); ++i) for (int d = 0; d < 8; ++d) if (const int q = g.step(k.cells[i], d); q >= 0 && who(q) == 1 && !done[size_t(q)] && inside(q)) done[size_t(q)] = 1, k.cells.push_back(q);
        int tip = -1;
        for (int q : k.cells) for (int i : at(q)) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && side_[u.nation] == side) {
            k.units.push_back(i), k.inside += power(u, false);
            if (tip < 0 || steps[size_t(q)] > steps[size_t(tip)]) tip = q;
        }
        if (tip < 0) continue;
        for (int q = tip; near[size_t(q)] == 2 || piece[size_t(q)] == 1; q = k.out) { if (near[size_t(q)] == 2) k.neck.push_back(q); k.out = from[size_t(q)]; }
        if (k.neck.empty()) continue;
        k.deep = steps[size_t(tip)];
        for (int q : k.cells) k.far.push_back(steps[size_t(q)]);
        for (int q : k.neck) k.nearer.push_back(steps[size_t(q)]);
        out.push_back(std::move(k));
    }
    return out;
}

// Whoever leads an attack on wheels does not turn round for what lies behind him: that is for those who follow. Only for an army, and when he knows of less before the place he makes for than is shut in
// there. The first tanks half way to a capital were called back again and again for one division that others had long left behind them.
bool Campaign::goesOn(const Unit& u, int cell, float shut) const {
    const Ground& g = *ground;
    if (u.mission != Mission::Attack || u.target < 0 || u.told || !types[size_t(u.type)].motorised || g.apart(cell, u.target) <= g.apart(u.cell, u.target)) return false;
    const int a = ends(u.hq);
    return a >= 0 && hqs[size_t(a)].stance == Stance::Attack && (g.apart(u.cell, cell) > kTurns || shut <= std::max(kCatch, expected(u.nation, u.target, kGoal)));
}

void Campaign::respond() {
    if (hour % 6 != 4 || side_.empty()) return;
    const Ground& g = *ground;
    std::vector<std::vector<Sack>> all(kSides);
    std::vector<int32_t> borders;
    for (int c : seams().cells) if (const uint8_t o = owner[size_t(c)]; war(o)) for (int d = 0; d < 4; ++d) if (const int q = g.step(c, d); q >= 0 && owner[size_t(q)] != o && war(owner[size_t(q)])) borders.push_back(c), borders.push_back(q);       // each pair once
    std::sort(borders.begin(), borders.end()), borders.erase(std::unique(borders.begin(), borders.end()), borders.end());
    for (int s = 0; s < kSides; ++s) if (against_[s]) all[size_t(s)] = sacks(s, borders);
    // Whose army asks before it changes its plan, or goes by one that has been approved, does that and nothing beside it.
    std::vector<uint8_t> bound_(hqs.size());
    for (size_t h = 0; h < hqs.size(); ++h) if (const int a = ends(int(h)); a >= 0) bound_[h] = hqs[size_t(a)].asks || hqs[size_t(a)].chosen.plan != Hq::None;
    auto field = [&](const Unit& u) { const Type& t = types[size_t(u.type)]; return u.inField() && u.state == State::Ready && u.train == Rail::None && t.kind != Type::Fortress && !t.local && !u.held && !u.goes && u.post < 0 && u.stand < 0 && hour >= u.detached && (u.hq < 0 || !bound_[size_t(u.hq)]); };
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
            send(u, Mission::Withdraw, to, nations[u.nation].planHours), u.detached = hour + nations[u.nation].planHours + kStays, ++went, who = i;
        }
        if (went >= 2) say(Event::FallsBack, units[size_t(who)].nation, k.cells[0], went >= 4 ? 1 : 0, std::to_string(went) + " divisions leave the country " + (place(k.cells[0]).find(' ') == std::string::npos ? "round " : "") + place(k.cells[0]) + " before the enemy can shut them in", true);
        // Or, on the way forward: those on foot hold the way open for those who have gone ahead.
        if (k.deep < kSpear || std::none_of(k.units.begin(), k.units.end(), [&](int i) { return stance(units[size_t(i)]) == Stance::Attack; })) continue;       // a front that is not straight is no spearhead
        const int most = std::min<int>(kCovers, 1 + int(k.units.size()) / 2);
        int covers = 0;
        for (size_t c = k.neck.size(); c-- > 0 && covers < most;) {
            const int cell = k.neck[c];
            bool held_ = false;
            for (int d = -1; d < 8; ++d) if (const int q = d < 0 ? cell : g.step(cell, d); q >= 0) for (int j : at(q)) held_ |= side_[units[size_t(j)].nation] == s && !in[size_t(j)] && units[size_t(j)].mission == Mission::Hold;
            if (held_) { ++covers; continue; }
            int best = -1, near_ = kGuards + 1;
            for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; side_[u.nation] == s && !in[i] && field(u) && u.assault < 0 && stance(u) == Stance::Attack && !types[size_t(u.type)].armoured && u.cohesion > 500 && mayTake(u, false, hour) && !hostileNear(u.cell, u.nation)) if (const int a = g.apart(u.cell, cell); a < near_) near_ = a, best = int(i);
            if (best < 0) continue;
            Unit& u = units[size_t(best)];
            send(u, Mission::Hold, cell, nations[u.nation].planHours / 2), u.detached = hour + kStays, ++covers;
        }
    }

    // Whoever stands long and thin: at his neck, from both sides of it.
    for (int s = 0; s < kSides; ++s) for (int t = 0; t < kSides; ++t) if (s != t && against_[s]) for (Sack& k : all[size_t(t)]) {
        if (k.units.empty() || !against_[s].has(units[size_t(k.units[0])].nation)) continue;
        // The staff that has most there decides, by what its country knows.
        std::vector<int> free_;
        std::map<uint8_t, float> has;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; side_[u.nation] == s && !in[i] && field(u) && u.cohesion > 650 && stores(u) > 250 && u.mission != Mission::Withdraw && mayTake(u, false, hour))
            if (std::any_of(k.neck.begin(), k.neck.end(), [&](int c) { return g.apart(c, u.cell) <= kStrikers; })) free_.push_back(int(i)), has[u.nation] += power(u, true);
        if (free_.size() < 2) continue;
        const uint8_t me = std::max_element(has.begin(), has.end(), [](auto& a, auto& b) { return a.second < b.second; })->first;
        int to = -1;
        float most = 0, need_ = 0;
        float prize = 0;
        for (size_t n = 0; n < k.neck.size(); ++n) {
            const int c = k.neck[n];
            float with = 0, shut = 0;                           // shut: known beyond that square
            for (size_t q = 0; q < k.cells.size(); ++q) if (k.far[q] > k.nearer[n]) shut += float(fear_[me][size_t(k.cells[q])]) / 10;
            if (shut < kWorthIt) continue;                      // nobody known there who would be missed
            for (int i : free_) if (g.apart(units[size_t(i)].cell, c) <= kStrikers && !goesOn(units[size_t(i)], c, shut)) with += power(units[size_t(i)], true);
            const float next = expected(me, c, 1), there = 1.35f * next + 0.35f * (expected(me, c, 3) - next) + 1, need = float(nations[me].boldness) / 100 * (shut > 2 * there ? kPrize : 1.0f);
            if (with > need * there && with - need * there > most) most = with - need * there, to = c, need_ = need * there, prize = shut;
        }
        if (to < 0) continue;
        // No more than twice what it takes, the nearest first. Those at the point of an attack after all others, and no more of them than it takes: the rest goes on.
        auto point = [&](int i) { return goesOn(units[size_t(i)], to, 0); };
        std::stable_sort(free_.begin(), free_.end(), [&](int a, int b) { const bool x = point(a), y = point(b); return x != y ? y : g.apart(units[size_t(a)].cell, to) < g.apart(units[size_t(b)].cell, to); });
        float sent = 0;
        int many = 0;
        for (int i : free_) if (Unit& u = units[size_t(i)]; g.apart(u.cell, to) <= kStrikers && !goesOn(u, to, prize) && (point(i) ? sent < need_ : sent < 2 * need_ || many < 2)) sent += power(u, true), ++many, send(u, Mission::Attack, to, nations[u.nation].planHours), u.detached = hour + nations[u.nation].planHours + kStrikes;
        const int a = ends(units[size_t(free_[0])].hq);
        say(Event::Strikes, me, to, prize >= 4 * kWorthIt ? 1 : 0, (a >= 0 ? hqs[size_t(a)].name : nations[me].name) + " strikes at the flank of the enemy " + (place(to).find(' ') == std::string::npos ? "at " : "") + place(to) + ", to cut off those who have gone on", true).hq = a;
    }
}

// Whether that place lies ahead of a group, or back by no more than a third of the way it has come: along the line of the places its plan had.
bool Campaign::ahead(const Hq& c, int at_, int to) const {
    if (c.legs.size() < 2) return true;
    const Ground& g = *ground;
    const int first = c.legs.front().cell, last = c.legs.back().cell;
    const double ax = g.x(last) - g.x(first), ay = g.y(last) - g.y(first), l = std::max(1.0, std::hypot(ax, ay));
    auto along = [&](int q) { return ((g.x(q) - g.x(first)) * ax + (g.y(q) - g.y(first)) * ay) / l; };
    const double come = along(at_);
    return along(to) >= come - std::max(3.0, come / 3);
}

// Where a group on wheels goes when the places of its plan are used up, by what its position is worth now. c: its staff; at: where it is; has: its strength; theirs: what its army is about.
//  - An enemy army is shut in near it: the nearest harbour by which that lives.
//  - It could shut one in by going on to a coast, a border or its own people: the shortest way there that shuts in the most.
//  - Else it stands, until those on foot are there, and then goes with its army; but never back for more than a third of the way it has come.
// -1: it stands. Without this three corps turned round half way to the sea, when somebody else had touched the last place of their plan, and went back to the first place of their army's.
int Campaign::onwards(const Hq& c, int at_, float has, int theirs) const {
    const Ground& g = *ground;
    const uint8_t me = c.nation;
    if (c.legs.empty() || seen_[me].empty()) return theirs;
    auto forward = [&](int q) { return ahead(c, at_, q); };
    auto his = [&](int q) { return g.land[size_t(q)] && enemies(me, owner[size_t(q)]); };
    static thread_local std::vector<uint8_t> in;                // 1 a wall, 2 looked at
    if (in.size() != g.size()) in.assign(g.size(), 0);
    std::vector<int32_t> marked;
    auto mark_ = [&](int q, uint8_t v) { if (!in[size_t(q)]) marked.push_back(q); in[size_t(q)] = v; };
    // The strongest of his armies that would be shut in as the land and the wall are, and its land: what is known, on land that hangs together and is no country.
    auto shut = [&](std::vector<int32_t>& land) {
        float most = 0;
        std::vector<int32_t> todo;
        for (auto& s : seen_[me]) if (g.apart(s.first, at_) <= kSees && his(s.first) && !in[size_t(s.first)]) {
            todo.assign(1, s.first), mark_(s.first, 2);
            bool open = false;
            for (size_t k = 0; k < todo.size(); ++k) {
                if (open |= todo.size() > size_t(kPocket)) break;
                for (int d = 0; d < 8; ++d) if (const int q = g.step(todo[k], d); q >= 0 && !in[size_t(q)] && his(q)) mark_(q, 2), todo.push_back(q);
            }
            if (open) continue;                                 // what is left of it is looked at from its other squares, and is as large
            float in_ = 0;
            for (int q : todo) in_ += float(fear_[me][size_t(q)]) / 10;
            if (in_ > most) most = in_, land = todo;
        }
        return most;
    };
    auto wipe = [&] { for (int q : marked) in[size_t(q)] = 0; marked.clear(); };
    int to = -1;
    std::vector<int32_t> land;
    if (const float s = shut(land); s >= kCatch) {
        int near = kSees + 1;
        for (int q : land) if (const int far = g.apart(q, at_) - (q == c.objective ? kNearPort : 0); far < near && sizeOf(q) > 0 && forward(q) && !beyond(me, q)) near = far, to = q;
    }
    wipe();
    float most = 0;
    if (to < 0) for (int ray = 0; ray < 16; ++ray) {            // eight ways, and those between them
        int q = at_, end = -1, far = 0;
        float against = 0;
        bool closes = false;
        for (int k = 0; k < kSees && !closes; ++k) {
            const int next = g.step(q, (ray / 2 + (ray % 2 && k % 2)) % 8);
            if (next < 0 || !g.land[size_t(next)] || (end >= 0 && !his(next))) { closes = end >= 0; break; }
            q = next, ++far;
            if (his(q)) end = q, against = std::max(against, expected(me, q, 1));
            mark_(q, 1);
            for (int d = 0; d < 8; d += 2) if (const int b = g.step(q, d); b >= 0) mark_(b, 1);
        }
        if (closes && forward(end) && !beyond(me, end) && g.byLand(at_, end)) {
            const float s = shut(land), p = has / (has + 1.5f * against + 3), v = std::min(s, 3 * kCatch) * p - kDaysCost * float(far) / 4 + (c.objective >= 0 && g.apart(c.objective, end) <= kNearPort ? kCatch / 2 : 0.0f);         // it does not turn at every crossroads
            if (s >= kCatch && v > most) most = v, to = end;
        }
        wipe();
    }
    if (to >= 0) {
        int near = kNearPort + 1;                               // a town with a harbour is worth more than the dunes beside it
        const int end = to;
        for (auto& t : g.cities) if (const int far = g.apart(t.cell, end); far < near && his(t.cell) && sizeOf(t.cell) > 0) near = far, to = t.cell;
        return to;
    }
    if (theirs < 0 || !forward(theirs)) return -1;
    float foot = 0;
    for (const Unit& u : units) if (friends(me, u.nation) && u.inField() && u.state == State::Ready && !types[size_t(u.type)].motorised && !types[size_t(u.type)].local && g.apart(u.cell, at_) <= kBehind) foot += power(u, true);
    return foot * 2 >= has ? theirs : -1;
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
