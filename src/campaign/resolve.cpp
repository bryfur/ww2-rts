// What a general staff tells its government of an offensive against the enemy it is at war with, across a front that has gone quiet: how it would stand against what it
// would meet, straight over the common border or through the neutral countries beside it; how far its own divisions are ready again; and whether time works for it. The
// government (src/states: Urge) makes up its mind out of that, and may never do it. Nothing here has a date. And the way it goes when it is resolved: the armies that are fast
// gather where the other side is thinnest. What stands opposite is taken as it is: both sides knew each other's order of battle well by the spring of 1940.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// All ours, and fitted: with the armies as they stand in our own wars in May 1940, nobody a player, the way through Belgium comes out a little better than even.
constexpr double kMass = 0.65;                                  // of its whole strength it brings to the place it has chosen
constexpr double kComes = 0.2;                                  // of what the enemy has elsewhere is there before it is through
constexpr double kHere = 6;                                     // what stands at the place itself counts so many times: there it is decided, before the others come
constexpr double kWorks = 3;                                    // strength points that a line of works is worth by itself, for each per cent of what it could be: the garrison of a fortress and its guns
constexpr double kWater = 2.5;                                  // and so many times again behind a great river
constexpr double kBeside = 0.6;                                 // of the army of a neutral it goes through
constexpr int kWide = 5;                                        // squares to either side of the place, 40 km
constexpr int kSoon = 30 * 24, kLater = 150 * 24;               // hours: who is coming anyway
}  // namespace

// Whole: what it would be with all its men, tanks and shells, rested.
double Campaign::potential(const Unit& u) const {
    const Type& t = types[size_t(u.type)];
    return (double(std::max(u.men, u.start)) / 1000 + std::max<int>(u.guns, t.guns) * 0.11 + std::max(u.tanks + u.broken, t.tanks) * 0.045) * (0.5 + double(u.experience) / 1000) * (1 + double(nations[u.nation].skill) / 100);
}

// n: whose staff. The neutral countries its government would go through are those its acts name (data/states/acts.tsv).
Campaign::Prospect Campaign::prospect(uint8_t n) const {
    Prospect p;
    if (!cabinets || cabinets.power[n] < 0 || !war(n) || nations[n].fallen) return p;
    const Ground& g = *ground;
    const auto& d = *cabinets.data;
    const int me = cabinets.power[n];
    uint64_t foes = 0;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) foes |= 1ull << o;
    // The act that asks for a war with somebody and goes against others: through them, at him.
    for (auto& a : d.acts) if (a.power == me && a.what == states::Row::Claim) for (auto& f : a.needs) if (f.kind == states::Fact::War && !f.no && (f.a == me || f.b == me)) {
        const uint8_t foe = cabinets.nation[size_t(f.a == me ? f.b : f.a)];
        if (!foe || !(foes >> foe & 1)) continue;
        uint64_t through = 0;
        for (int q : a.about) if (d.questions[size_t(q)].target >= 0) if (const uint8_t o = cabinets.nation[size_t(d.questions[size_t(q)].target)]; o && o != foe && !friends(n, o) && !nations[o].fallen) through |= 1ull << o;
        // Only by land: some of them touch the enemy.
        bool touches = false, common = false;
        for (int c : g.landCells) if (law[size_t(c)] == foe) for (int e = 0; e < 8; ++e) if (const int q = g.step(c, e); q >= 0 && g.land[size_t(q)]) touches |= through >> owner[size_t(q)] & 1, common |= friends(n, owner[size_t(q)]);
        if (!touches && !common) continue;
        p.foe = foe, p.neutrals = through;
        for (auto& q : hqs) if (q.nation == n && q.level == 2 && q.stance == Stance::Attack && q.cell >= 0 && !p.on) for (int c : g.landCells) if (owner[size_t(c)] == foe && g.apart(c, q.cell) <= 40) { p.on = true; break; }
        double own = 0, full = 0, fit = 0, soon = 0, later_ = 0, coming = 0, theirs = 0, theirSoon = 0, theirLater = 0, theirComing = 0, between = 0;
        std::vector<float> stand(g.size());                     // of the enemy, with what the ground, his trenches and his works give him
        for (const Unit& u : units) if (!u.gone_()) {
            const Type& t = types[size_t(u.type)];
            const bool field = u.inField() && u.state != State::Mobilising;
            const double w = potential(u);
            if (u.nation == n && !t.local && t.kind != Type::Fortress) {
                if (field) { const Unit alone = u; own += power(u, true), full += w, fit += power(alone, true); }        // without what corps and army lend it
                if (field || u.ready <= hour + kSoon) soon += w;
                if (field || u.ready <= hour + kLater) later_ += w;
            } else if (friends(foe, u.nation) && !t.local) {
                if (t.kind != Type::Fortress) { if (field || u.ready <= hour + kSoon) theirSoon += w; if (field || u.ready <= hour + kLater) theirLater += w; }
                if (field) { const double s = double(power(u, false) * shield(u)); theirs += s, stand[size_t(u.cell)] += float(s); }
            } else if (through >> u.nation & 1 && u.inField()) between += w * 1.2;
        }
        // And who is still being raised.
        for (size_t i = 0; i < later.size(); ++i) if (const Unit& u = later[i]; (i >= joined.size() || !joined[i]) && u.ready <= hour + kLater && types[size_t(u.type)].kind != Type::Fortress) {
            const double w = potential(u);
            if (u.nation == n) coming += w; else if (friends(foe, u.nation)) theirComing += w;
        }
        if (own <= 0) return p;
        later_ += coming, theirLater += theirComing;
        // Along the enemy's own border: the place where the least stands, and what stands there. Works that nobody mans hold for a while all the same.
        auto weakest = [&](uint64_t from, int& cell) {
            double best = 1e18;
            for (int c : g.landCells) if (law[size_t(c)] == foe && friends(foe, owner[size_t(c)])) {
                bool there = false, dry = false;                // dry: somewhere without a great river between
                for (int e = 0; e < 8 && !dry; ++e) if (const int q = g.step(c, e); q >= 0 && g.land[size_t(q)] && (from >> owner[size_t(q)] & 1)) there = true, dry = !(g.great[size_t(c)] >> e & 1);
                if (!there) continue;
                double s = 0;
                int works = 0;
                for (int y = -kWide; y <= kWide; ++y) for (int x = -kWide; x <= kWide; ++x) {
                    const int qx = g.x(c) + x, qy = g.y(c) + y;
                    if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
                    const int q = qy * g.w + qx;
                    if (!g.land[size_t(q)] || law[size_t(q)] != foe) continue;
                    s += double(stand[size_t(q)]);
                    if (std::max(std::abs(x), std::abs(y)) <= 2) works = std::max(works, fort(q));
                }
                s = (s + kWorks * works) * (dry ? 1 : kWater);
                if (s < best) best = s, cell = c;
            }
            return best;
        };
        uint64_t ours = 0;
        for (int o = 1; o < kNations; ++o) if (friends(n, uint8_t(o))) ours |= 1ull << o;
        auto odds = [&](double local, double more) {
            if (local > 1e17) return -900;
            const double meets = kHere * local + kComes * std::max(0.0, theirs - local) + kBeside * more;
            return int(std::lround(std::clamp(100 * std::log2(kMass * own / std::max(1.0, meets)), -900.0, 900.0)));
        };
        const double straight = weakest(ours, p.gate), side = weakest(through, p.gap);
        p.through = int16_t(odds(straight, 0)), p.around = int16_t(odds(side, between));
        p.ready = int16_t(std::lround(1000 * fit / std::max(1.0, full)));
        p.time = int16_t(std::lround(100 * (std::log2(std::max(1.0, later_) / std::max(1.0, soon)) - std::log2(std::max(1.0, theirLater) / std::max(1.0, theirSoon)))));
        p.own = int32_t(own), p.theirs = int32_t(theirs), p.atGate = int32_t(std::min(1e6, straight)), p.atGap = int32_t(std::min(1e6, side)), p.between = int32_t(between);
        return p;
    }
    return p;
}

// An army that is let go has an intention: what is fast breaks through where the enemy is thinnest and makes for his capital; the others take what lies before them.
void Campaign::goes(int h, const Prospect& p) {
    Hq& q = hqs[size_t(h)];
    if (!p.foe || !q.legs.empty()) return;
    float all = 0, fast = 0;
    for (int i : under_[size_t(h)]) { const float s = power(units[size_t(i)], true); all += s, fast += types[size_t(units[size_t(i)].type)].motorised ? s : 0; }
    if (fast <= 0.3f * all) return;
    const int first = p.around >= p.through ? p.gap : p.gate;
    if (first >= 0) q.legs.push_back({place(first), first, -1});
    for (auto& t : ground->cities) if (t.capital && country(t) == p.foe && enemies(q.nation, owner[size_t(t.cell)])) q.legs.push_back({t.name, t.cell, -1});
    q.leg = 0;
}
}  // namespace campaign
