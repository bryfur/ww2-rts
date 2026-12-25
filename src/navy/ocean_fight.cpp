// Fights beyond the chart. Guns and torpedoes are those of Europe, minute by minute (tactics.hpp), on an empty sea; before them come the aircraft of the carriers and of the shore, wave by wave. Shares and rates are ours, held against
// what such days cost: Pearl Harbor, the end of Force Z, the Coral Sea, Midway (docs/oceans.md).
#include "tactics.hpp"
#include <algorithm>
#include <cmath>

namespace navy {
using map::ball::Dir;
namespace {
constexpr double kAtSea = 0.105, kAlert = 0.17, kAsleep = 0.36; // hits for each bomber or torpedo plane that gets through, by crews of the usual kind: on ships under way; at anchor; at anchor and nobody expects it
constexpr double kDown = 0.40;                                  // of a wave, that fighters as many as itself shoot down; and with them as much again turns away
constexpr int kRounds = 3;                                      // waves in a day
}  // namespace

const Book::Admiralty& Book::admiralty(uint8_t nation, int day) const {
    static const Admiralty none;
    const Admiralty* best = &none;
    for (auto& a : admiralties) if (a.from <= day && (a.nation == nation || !a.nation) && (best == &none || (a.nation && !best->nation) || (a.nation == best->nation && a.from >= best->from))) best = &a;
    return *best;
}
int Navy::planes(int ship) const {
    const Class& c = book->classes[size_t(ships[size_t(ship)].type)];
    if (!c.planes) return 0;
    const Ship& a = [&]() -> const Ship& { for (auto& [i, s] : after_) if (i == ship) return s; return ships[size_t(ship)]; }();
    if (!a.fit() || a.hull < 600) return 0;                     // with a torn deck nobody flies
    for (auto& d : ocean.decks) if (d.ship == ship) return d.planes;
    return c.planes;
}

// One wave of so many aircraft, `fighters` of them, against ships. Returns how many do not come back.
int Navy::wave(const Shore& s, uint8_t by, int aircraft, int airmen, const std::vector<int>& targets, int patrol, bool harbour, bool asleep, int second, int k) {
    Tactics t{*this, s, {}, {}, {}, 0, 0, false, true};
    std::vector<int> left;
    for (int i : targets) if (!will(i).gone() && ships[size_t(i)].kind != Kind::Submarine) left.push_back(i);
    if (left.empty() || aircraft <= 0) return 0;
    double flak = 0;
    for (int i : left) flak += book->classes[size_t(ships[size_t(i)].type)].flak * will(i).guns / 1000.0;
    if (asleep) flak *= 0.3, patrol = 0;
    const int who = 60000 + k * 97 + by;
    const double met = std::min(1.0, patrol / double(aircraft)), down = aircraft * kDown * met, through = std::max(0.0, aircraft - 2 * down) * 0.75;        // a quarter of them are fighters of their own
    const double burnt = through * 0.35 * flak / (flak + 1800);
    const int hits = t.draw(through * (harbour ? asleep ? kAsleep : kAlert : kAtSea) * airmen / 100, who, 200, k);
    for (int h = 0; h < hits && !left.empty(); ++h) {
        // Carriers draw them, then battleships.
        std::vector<double> want;
        double all = 0;
        for (int i : left) { const Kind q = ships[size_t(i)].kind; want.push_back(q == Kind::Carrier ? 5 : q == Kind::Battleship ? (harbour ? 6 : 3) : q == Kind::Cruiser ? 1 : q == Kind::FastBoat || q == Kind::Gunboat || harbour ? 0.04 : 0.25), all += want.back(); }
        double pick = chance(who, 201, h) * all;
        size_t at = 0;
        while (at + 1 < left.size() && (pick -= want[at]) > 0) ++at;
        const int i = left[at];
        const bool torpedo = chance(who, 202, h) < 0.4f, deck = ships[size_t(i)].kind == Kind::Carrier && planes(i) > 0;          // fuel and bombs among aircraft
        t.hurt(i, torpedo ? 750 : deck ? 900 : 380, torpedo ? 0 : 110, torpedo, by, torpedo ? Cause::Torpedo : Cause::Bombs, elsewhereAt_, std::min(3599, second + h * 7), 4000 + k * 64 + h);
        if (will(i).gone()) left.erase(left.begin() + ptrdiff_t(at));
    }
    return std::min(aircraft, int(std::lround(down * airmen / 130 + burnt)));
}

// Two sides that have found each other. `a` has come for something, `b` may lie in harbour. Returns 1 if a has the better of it, -1 if b, 0 if nobody.
int Navy::battle(const Shore& s, const std::vector<int>& a, const std::vector<int>& b, Dir at, bool harbour, bool asleep, int shoreA, int shoreB, bool close) {
    double lon, lat, x, y;
    map::ball::lonLat(at, lon, lat), map::ball::toChart(0, at, x, y);
    elsewhereAt_ = {int32_t(x), int32_t(y)}, elsewhere_ = placeAbroad(at);
    const std::vector<int>* side[2] = {&a, &b};
    std::vector<int> all[2];
    uint8_t nation[2] = {0, 0};
    for (int e = 0; e < 2; ++e) for (int k : *side[e]) { if (!nation[e]) nation[e] = squadrons[size_t(k)].nation; for (int i : squadrons[size_t(k)].ships) if (ships[size_t(i)].fit()) all[e].push_back(i); }
    if (all[0].empty() || all[1].empty()) return elsewhere_.clear(), all[1].empty();
    auto tons = [&](int e) { double v = 0; for (int i : all[e]) if (!will(i).gone()) v += ships[size_t(i)].tons * (0.4 + 0.6 * will(i).hull / 1000.0); return v; };
    auto guns_ = [&](int e) { double v = 0; for (int i : all[e]) if (!will(i).gone()) v += worth(will(i)); return v; };
    const double whole[2] = {tons(0), tons(1)};
    const size_t salvo = salvoes.size(), blow = blows.size(), told = coming.size();
    int shoreLeft[2] = {shoreA, shoreB};
    auto decks = [&](int e) { int n = 0; for (int i : all[e]) if (!will(i).gone()) n += planes(i); return n; };
    auto lose = [&](int e, int n) {                             // of the shore's and the ships' as many as each has sent
        const int had = decks(e) + shoreLeft[e];
        if (had <= 0) return;
        const int ashore = int(int64_t(n) * shoreLeft[e] / had);
        shoreLeft[e] -= ashore, n -= ashore;
        for (int i : all[e]) if (const int p = planes(i); p > 0) {
            const int gone = std::min(p, int(int64_t(n) * p / std::max(1, had)) + 1);
            auto d = std::find_if(ocean.decks.begin(), ocean.decks.end(), [&](auto& q) { return q.ship == i; });
            if (d == ocean.decks.end()) ocean.decks.push_back({i, int16_t(p)}), d = ocean.decks.end() - 1;
            d->planes = int16_t(d->planes - gone);
        }
    };
    int aloft[2] = {decks(0) + shoreA, decks(1) + (asleep ? 0 : shoreB)}, down[2] = {0, 0};
    const bool flown = aloft[0] + aloft[1] > 0;
    for (int r = 0; r < (harbour ? 2 : kRounds); ++r) {
        int gone[2] = {0, 0};
        // Who has seen the other first strikes first; at the same time, if both have.
        const int first = asleep && r == 0 ? 0 : chance(all[0][0], 210, r) < 0.5f + 0.15f * float(book->admiralty(nation[0], hour / 24).airmen - book->admiralty(nation[1], hour / 24).airmen) / 100 ? 0 : 1;
        const bool both = chance(all[1][0], 211, r) < 0.55f;
        for (int turn = 0; turn < 2; ++turn) {
            const int e = turn ? 1 - first : first;
            if (turn && !both) aloft[0] = decks(0) + shoreLeft[0], aloft[1] = decks(1) + shoreLeft[1];                // the second one flies with what is left
            const int go = aloft[e] * 6 / 10, patrol = (turn && !both ? decks(1 - e) + shoreLeft[1 - e] : aloft[1 - e]) / 5;
            if (go < 6 || (e == 1 && asleep && r == 0)) continue;
            gone[e] = wave(s, nation[e], go, book->admiralty(nation[e], hour / 24).airmen, all[1 - e], patrol, harbour && e == 0, asleep && r == 0, 300 + r * 1100 + turn * 400, r * 2 + turn), down[e] += gone[e];
        }
        for (int e = 0; e < 2; ++e) lose(e, gone[e]);
        aloft[0] = decks(0) + shoreLeft[0], aloft[1] = decks(1) + shoreLeft[1];
        if (harbour && (down[0] > 60 || tons(1) < whole[1] * 0.4)) break;
        if (tons(0) < whole[0] * 0.6 || tons(1) < whole[1] * 0.6) break;
    }
    // Then the guns, if they can come to that: by night and close in, or where one has to stand and the other has nothing that flies.
    const double g[2] = {guns_(0), guns_(1)};
    const bool wantA = g[0] > g[1] * 1.1 * 90 / std::max<int>(40, book->admiralty(nation[0], hour / 24).daring), wantB = g[1] > g[0] * 1.1 * 90 / std::max<int>(40, book->admiralty(nation[1], hour / 24).daring);
    if (!harbour && close && (wantA || wantB) && g[0] > 0 && g[1] > 0) {
        Tactics t{*this, s, {}, {}, {}, 0, 0, false, true};
        const double way = chance(all[0][0], 212) * 2 * 3.14159265;
        for (int e = 0; e < 2; ++e) for (int k : *side[e]) if (fit(squadrons[size_t(k)])) {
            Tactics::Party p;
            p.squadron = k, p.side = e, p.knots = knots(squadrons[size_t(k)], true), p.course = way + (e ? 3.14159265 : 0) + 0.4;
            p.at = {int32_t(x + std::cos(way) * (e ? 9000 : -9000)), int32_t(y + std::sin(way) * (e ? 9000 : -9000) + double(t.all.size()) * 700)}, p.strong = t.power(p);
            t.all.push_back(std::move(p));
        }
        double sides[2] = {};
        for (auto& p : t.all) sides[p.side] += p.strong;
        int last = 1800;
        for (int second = 1800; second < 1800 + 4500; second += 60) {
            bool sighted = false;
            for (auto& p : t.all) t.step(p, second, sides, sighted);
            if (sighted) last = second;
            if (second - last > 900) break;
        }
        for (auto& p : t.all) squadrons[size_t(p.squadron)].seen = hour;
    }
    salvoes.resize(salvo), blows.resize(blow);                  // nothing of it is on the chart
    const double now[2] = {tons(0), tons(1)}, lost[2] = {1 - now[0] / std::max(1.0, whole[0]), 1 - now[1] / std::max(1.0, whole[1])};
    // One line for all of it; the ships that sank have theirs.
    std::string text;
    auto ships_ = [&](int e) { int heavy = 0, n = 0; std::string one; for (int i : all[e]) if (will(i).gone()) { ++n, heavy += ships[size_t(i)].kind <= Kind::Cruiser; if (one.empty() || ships[size_t(i)].kind <= Kind::Carrier) one = ships[size_t(i)].name; } return n == 1 ? one : n ? std::to_string(n) + " ships, " + one + " among them" : std::string("no ship"); };
    const bool sunk = coming.size() > told, great = lost[0] * whole[0] > 15000 || lost[1] * whole[1] > 15000;
    std::map<uint8_t, int> mates;
    if (flown || sunk) {
        auto name = [&](int e) {                                // of all who have ships in it
            std::vector<uint8_t> who;
            for (int k : *side[e]) if (std::find(who.begin(), who.end(), squadrons[size_t(k)].nation) == who.end()) who.push_back(squadrons[size_t(k)].nation);
            std::string t;
            for (size_t i = 0; i < who.size(); ++i) { const std::string& n = book->nations[who[i]]; t += (!i ? "" : i + 1 == who.size() ? " and " : ", ") + std::string(n.starts_with("United") || n == "Netherlands" || n == "Soviet Union" ? "the " : "") + n; }
            return t;
        };
        text = harbour ? "Aircraft of " + name(0) + " strike the ships " + (elsewhere_.starts_with("off ") ? "at " + elsewhere_.substr(4) : elsewhere_) + (asleep ? ", without a warning" : "") : "Battle " + elsewhere_;
        text += ": " + name(0) + (std::any_of(side[0]->begin(), side[0]->end(), [&](int k) { return squadrons[size_t(k)].nation != nation[0]; }) ? " lose " : " loses ") + ships_(0) + (down[0] ? " and " + std::to_string(down[0]) + " aircraft" : "") + ", " + name(1) + " " + ships_(1) + (down[1] ? " and " + std::to_string(down[1]) + " aircraft" : "");
        coming.insert(coming.begin() + ptrdiff_t(told), News{hour, 200, elsewhereAt_, nation[0], nation[1], int8_t(great ? 3 : sunk ? 2 : 1), false, a[0], -1, text});
    }
    elsewhere_.clear();
    const double done[2] = {lost[1] * whole[1], lost[0] * whole[0]};
    return done[0] > done[1] * 1.3 && lost[0] < 0.4 ? 1 : done[1] > done[0] * 1.3 && lost[1] < 0.4 ? -1 : lost[0] < lost[1] ? 1 : lost[1] < lost[0] ? -1 : 0;
}

// A submarine has hit her.
void Navy::torpedo(const Shore& s, uint8_t by, int ship, int hits, Dir at) {
    double x, y;
    map::ball::toChart(0, at, x, y), elsewhereAt_ = {int32_t(x), int32_t(y)}, elsewhere_ = placeAbroad(at);
    Tactics t{*this, s, {}, {}, {}, 0, 0, false, true};
    const size_t blow = blows.size();
    for (int h = 0; h < hits; ++h) t.hurt(ship, 800, 0, true, by, Cause::Torpedo, elsewhereAt_, 900 + h * 20, 8000 + h);
    blows.resize(blow);
    if (!will(ship).gone()) tell(900, elsewhereAt_, ships[size_t(ship)].nation, by, ships[size_t(ship)].kind <= Kind::Carrier ? 2 : 1, ships[size_t(ship)].name + " is torpedoed " + elsewhere_ + " and stays afloat", ships[size_t(ship)].squadron, ship);
    elsewhere_.clear();
}
}  // namespace navy
