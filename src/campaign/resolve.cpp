// What a general staff tells its government of an offensive against the enemy it is at war with, across a front that has gone quiet: how it would stand against what it
// would meet, straight over the common border or through the neutral countries beside it; how far its own divisions are ready again; and whether time works for it. The
// government (src/states: Urge) makes up its mind out of that, and may never do it. Nothing here has a date. And the way it goes when it is resolved: the armies that are fast
// gather where the other side is thinnest, as far as they know.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// All ours, and fitted: with the armies as they stand in our own wars in May 1940, nobody a player, the way through Belgium comes out a little better than even.
constexpr double kMass = 0.8;                                   // of its whole strength it brings to the place it has chosen
constexpr double kComes = 0.3;                                  // of what the enemy has elsewhere is there before it is through, without the trenches and works it comes out of
constexpr double kHere = 3;                                        // what stands at the place itself counts so many times: there it is decided, before the others come
constexpr double kWorks = 3;                                    // strength points that a line of works is worth by itself, for each per cent of what it could be: the garrison of a fortress and its guns
constexpr double kWater = 1.7;                                  // what Campaign::across() leaves of an attack, the other way round: 1.5 to 2; and so many times again behind a great river
constexpr double kBeside = 0.6;                                 // of the army of a neutral it goes through
constexpr int kWide = 5;                                        // squares to either side of the place, 40 km
constexpr double kStops = 0.6, kGoesOn = 1;                      // of what stands there: an attack on nobody but those it goes against stops below the one and goes on above the other
constexpr double kJoins = 1.5;                                  // an army before his works joins in at these odds, by itself
constexpr int kReach = 12;                                      // squares: the border before an army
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
    Nations foes;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) foes.add(o);
    // The act that asks for a war with somebody and goes against others: through them, at him.
    for (auto& a : d.acts) if (a.power == me && a.what == states::Row::Claim) for (auto& f : a.needs) if (f.kind == states::Fact::War && !f.no && (f.a == me || f.b == me)) {
        const uint8_t foe = cabinets.nation[size_t(f.a == me ? f.b : f.a)];
        if (!foe || !foes.has(foe)) continue;
        Nations through;
        for (int q : a.about) if (d.questions[size_t(q)].target >= 0) if (const uint8_t o = cabinets.nation[size_t(d.questions[size_t(q)].target)]; o && o != foe && !friends(n, o) && !nations[o].fallen) through.add(o);
        // Only by land: some of them touch the enemy.
        bool touches = false, common = false;
        for (int c : g.landCells) if (law[size_t(c)] == foe) for (int e = 0; e < 8; ++e) if (const int q = g.step(c, e); q >= 0 && g.land[size_t(q)]) touches |= through.has(owner[size_t(q)]), common |= friends(n, owner[size_t(q)]);
        if (!touches && !common) continue;
        p.foe = foe, p.neutrals = through;
        for (auto& q : hqs) if (q.nation == n && q.level == 2 && q.stance == Stance::Attack && q.cell >= 0 && !p.on) for (int c : g.landCells) if (owner[size_t(c)] == foe && g.apart(c, q.cell) <= 40) { p.on = true; break; }
        double own = 0, full = 0, fit = 0, soon = 0, later_ = 0, coming = 0, theirs = 0, theirSoon = 0, theirLater = 0, theirComing = 0, between = 0;
        // Whoever else it fights by land keeps the armies before him busy, and half of what he has himself at the least.
        std::vector<int8_t> bound(hqs.size(), -1);
        auto elsewhere = [&](const Unit& u) {
            int h = u.hq;
            while (h >= 0 && hqs[size_t(h)].level < 2 && hqs[size_t(h)].parent >= 0) h = hqs[size_t(h)].parent;
            if (h < 0) return false;
            if (bound[size_t(h)] < 0) bound[size_t(h)] = tied(h, foe);
            return bound[size_t(h)] > 0;
        };
        double there_ = 0, other = 0;
        const std::vector<Seen> seen = believed(n, true);       // what stands opposite is what its reports say, and what must be somewhere besides: belief.cpp
        for (auto& q : seen) if (enemies(n, q.nation) && q.nation != foe && !friends(foe, q.nation) && !nations[q.nation].fallen) other += q.strength / 10.0;
        auto whole_ = [](const Unit& u) { return 1 - std::min(0.9, double(u.away) / 1000); };        // whoever is at school or on leave is back before it begins
        std::vector<float> bare(g.size());                      // and without that
        std::vector<float> stand(g.size());                     // of the enemy, with what the ground, his trenches and his works give him
        for (const Unit& u : units) if (!u.gone_()) {
            const Type& t = types[size_t(u.type)];
            const bool field = u.inField() && u.state != State::Mobilising;
            const double w = potential(u);
            if (u.nation == n && !t.local && t.kind != Type::Fortress) {
                if (field && elsewhere(u)) there_ += power(u, true); else if (field) { const Unit alone = u; own += double(power(u, true)) / whole_(u), full += w, fit += power(alone, true); }        // without what corps and army lend it
                if (field || u.ready <= hour + kSoon) soon += w;
                if (field || u.ready <= hour + kLater) later_ += w;
            }
        }
        for (auto& q : seen) if (friends(foe, q.nation)) { const double b = q.strength / 10.0; theirs += 1.2 * b, stand[size_t(q.cell)] += float(b * bulwark(q.nation, q.cell, trenches(q))), bare[size_t(q.cell)] += float(1.2 * b); }
            else if (through.has(q.nation) && !q.works) between += q.whole * 0.12;
        for (int o = 1; o < here(); ++o) if (friends(foe, uint8_t(o))) { const Estimate e = force_(n, uint8_t(o)); theirSoon += e.soon / 10.0, theirLater += e.later / 10.0, theirComing += e.coming / 10.0; }
        // And who is still being raised.
        for (size_t i = 0; i < later.size(); ++i) if (const Unit& u = later[i]; (i >= joined.size() || !joined[i]) && u.ready <= hour + kLater && types[size_t(u.type)].kind != Type::Fortress) {
            const double w = potential(u);
            if (u.nation == n) coming += w;
        }
        own -= std::max(0.0, other / 2 - there_);               // who still has to be sent
        if (own <= 0) return p;
        later_ += coming, theirLater += theirComing;
        // Along the enemy's own border: the place where the least stands, and what stands there. Works that nobody mans hold for a while all the same.
        auto weakest = [&](Nations from, int& cell, double& leaves) {         // leaves: of those, without what the place gives them
            double best = 1e18;
            for (int c : g.landCells) if (law[size_t(c)] == foe && friends(foe, owner[size_t(c)])) {
                bool there = false, dry = false;                // dry: somewhere without a great river between
                for (int e = 0; e < 8 && !dry; ++e) if (const int q = g.step(c, e); q >= 0 && g.land[size_t(q)] && from.has(owner[size_t(q)])) there = true, dry = !(g.great[size_t(c)] >> e & 1);
                if (!there) continue;
                double s = 0, b = 0;
                int works = 0;
                for (int y = -kWide; y <= kWide; ++y) for (int x = -kWide; x <= kWide; ++x) {
                    const int qx = g.x(c) + x, qy = g.y(c) + y;
                    if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
                    const int q = qy * g.w + qx;
                    if (!g.land[size_t(q)] || law[size_t(q)] != foe) continue;
                    s += double(stand[size_t(q)]), b += double(bare[size_t(q)]);
                    if (std::max(std::abs(x), std::abs(y)) <= 2) works = std::max(works, fort(q));
                }
                s = (s + kWorks * works) * (dry ? 1 : kWater);
                if (s < best) best = s, cell = c, leaves = b;
            }
            return best;
        };
        Nations ours;
        for (int o = 1; o < here(); ++o) if (friends(n, uint8_t(o))) ours.add(o);
        auto odds = [&](double local, double there, double more) {
            if (local > 1e17) return -900;
            const double meets = kHere * local + kComes * std::max(0.0, theirs - there) + kBeside * more;
            return int(std::lround(std::clamp(100 * std::log2(kMass * own / std::max(1.0, meets)), -900.0, 900.0)));
        };
        double at_ = 0, beside = 0;
        const double straight = weakest(ours, p.gate, at_), side = weakest(through, p.gap, beside);
        p.through = int16_t(odds(straight, at_, 0)), p.around = int16_t(odds(side, beside, between));
        p.ready = int16_t(std::lround(1000 * fit / std::max(1.0, full)));
        p.time = int16_t(std::lround(100 * (std::log2(std::max(1.0, later_) / std::max(1.0, soon)) - std::log2(std::max(1.0, theirLater) / std::max(1.0, theirSoon)))));
        p.own = int32_t(own), p.theirs = int32_t(theirs), p.atGate = int32_t(std::min(1e6, straight)), p.atGap = int32_t(std::min(1e6, side)), p.between = int32_t(between);
        return p;
    }
    return p;
}

// ---- From the resolve to the attack -------------------------------------------------------------------------------------------
// Once a day, before assemblies(). For every nation the computer leads: what its government has resolved gets its armies and its place on the first morning, and keeps them.
void Campaign::resolved() {
    if (!cabinets) return;
    const auto& d = *cabinets.data;
    for (int i = 1; i < here(); ++i) if (const auto n = uint8_t(i); n != player && cabinets.power[n] >= 0 && war(n) && !nations[n].fallen) for (auto& w : cabinets.states.prepares(cabinets.power[n])) {
        const auto& a = d.acts[size_t(w.row)];
        if (std::any_of(resolves.begin(), resolves.end(), [&](const Resolve& r) { return r.nation == n && r.row == w.row && r.begun < 0; })) continue;
        Resolve r;
        r.nation = n, r.row = w.row, r.hour = (w.due + 1) * 24;      // a war on a neutral country begins the night after
        const Prospect p = prospect(n);
        for (int q : a.about) if (d.questions[size_t(q)].form == states::Question::Attack && d.questions[size_t(q)].target >= 0)
            if (const uint8_t o = cabinets.nation[size_t(d.questions[size_t(q)].target)]; o && o != n && !enemies(n, o) && !nations[o].fallen) r.against.add(o);
        if (!r.against) continue;
        // Nobody sets out while somebody else stands in his own house. The matter rests: else it would be resolved anew every morning, and the war on the neutral would come all the same.
        if (invaded(n, p.foe && (p.neutrals & r.against) ? p.foe : uint8_t(0))) { cabinets.states.shelve(w.row); continue; }
        if (p.foe && (p.neutrals & r.against) && p.gap >= 0) r.foe = p.foe, r.around = true, r.place = p.gap;
        std::vector<int16_t> behind;
        if (!borderWith(n, r.against, behind).empty() && !gather(r)) { cabinets.states.shelve(w.row); continue; }        // every army has an enemy before it: nothing comes of it
        // Who can only be reached over the sea: harbours, ships and a division for each, on the same morning.
        if (sea) for (int o = 1; o < here(); ++o) if (r.against.has(o) && borderWith(n, Nations{o}, behind).empty()) if (const int k = harboursOf(n, uint8_t(o), r.hour + 1, true); k > 0) say(Event::Note, n, seat(uint8_t(o)), 0, nations[n].name + " tells off " + std::to_string(k) + (k == 1 ? " division" : " divisions") + " for the harbours of " + nations[size_t(o)].name, true).other = uint8_t(o);
        resolves.push_back(r);
        if (r.foe && r.place >= 0) hides(n, r.foe, r.place);
    }
    for (size_t k = 0; k < resolves.size();) {
        Resolve& r = resolves[k];
        const uint8_t n = r.nation;
        bool begun = false, alive = false;
        for (int o = 1; o < here(); ++o) if (r.against.has(o)) begun |= enemies(n, uint8_t(o)) && !(r.foe == o), alive |= !nations[size_t(o)].fallen;
        const bool stops = n == player || nations[n].fallen || !war(n) || (r.foe && (nations[r.foe].fallen || !enemies(n, r.foe)));
        if (r.begun < 0 && !stops && r.row < 0) {               // an attack of offensive.cpp: over a border or a front they share
            const bool lost = invaded(n, r.foe);
            if (lost || waitedLong(r)) { const Resolve was = r; resolves.erase(resolves.begin() + long(k)), calledOff(was, lost ? "it is being invaded itself" : "we did not join it"); continue; }
            if (goesNow(r)) {
                r.begun = hour;
                const bool ours = player && (friends(player, n) || enemies(player, n));
                say(Event::Note, n, r.place, ours ? 3 : 2, nations[n].name + " begins an offensive " + beside(r.place)).other = r.foe;
                release(Resolve(r));
            }
            ++k;
            continue;
        }
        if (r.begun < 0 && !stops) {
            bool still_ = hour <= r.hour + 48;                  // the last act is a day before the attack
            if (invaded(n, r.foe)) still_ = false, cabinets.states.shelve(r.row);
            if (still_ && hour < r.hour - 48) { still_ = false; for (auto& w : cabinets.states.prepares(cabinets.power[n])) still_ |= w.row == r.row; }
            if (begun) r.begun = hour, release(r);
            else if (still_) { gather(r); ++k; continue; }
        }
        bool done = stops || r.begun < 0;                       // dropped
        if (!done) {
            // Those that stand before his works while the others attack join in when what one of them has is enough for what lies before it, works and all: not because the
            // whole army is stronger than his. Sixty divisions stormed the works of Lorraine from the fourth day on, while two went to Paris.
            const std::vector<Seen> seen = r.foe ? believed(n, true) : std::vector<Seen>{};
            if (r.foe) for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.stance == Stance::Hold && !q.held && !q.runs && q.cell >= 0 && !under_[h].empty() && opposite(int(h), r.foe, seen) >= kJoins) {
                setsOut(int(h), r, -1);
                for (auto& e : deployments) if (e.nation == n) for (size_t x = e.hqs.size(); x-- > 0;) if (e.hqs[x] == int32_t(h)) e.hqs.erase(e.hqs.begin() + long(x)), e.place.erase(e.place.begin() + long(x));
                say(Event::Note, n, hqs[h].cell, 1, hqs[h].name + " joins the offensive", true).hq = int32_t(h);
            }
            if (r.foe) {                                        // it is over when nobody attacks there any more: then the staff may think of another
                done = hour > r.begun + (r.row < 0 ? 5 : 30) * 24 && !attacking(n, r.foe);
            } else {
                // Against nobody else: over when there is nobody left to fight of those it goes against. Until then it stops when they are too strong for it, and goes on when they are not.
                done = true;
                for (int o = 1; o < here(); ++o) if (r.against.has(o)) done &= !enemies(n, uint8_t(o)) || nations[size_t(o)].fallen;
                if (const double odds = done ? 1 : means(r); !done && (r.rests ? odds > kGoesOn : odds < kStops)) {
                    r.rests = !r.rests;
                    int32_t at_ = -1;
                    for (Hq& q : hqs) if (q.nation == n && q.only == r.against && !q.held) q.stance = r.rests ? Stance::Hold : Stance::Attack, q.legs.clear(), q.leg = 0, q.plan = r.rests ? Hq::Line : Hq::None, q.objective = -1, q.options.clear(), q.until = hour, at_ = q.level == 2 ? q.cell : at_;
                    if (at_ >= 0) say(Event::Note, n, at_, 2, nations[n].name + (r.rests ? " halts its offensive: the enemy is too strong" : " resumes its offensive"));
                }
            }
        }
        if (!done) { ++k; continue; }
        // Its armies, if they are still waiting for the day, guard the border again.
        const Resolve was = r;
        if (!was.foe) for (Hq& q : hqs) if (q.nation == n && q.only == was.against) { q.only = {}; if (!q.held) q.stance = Stance::Hold, q.legs.clear(), q.leg = 0, q.plan = Hq::Line, q.objective = -1, q.options.clear(), q.until = hour; }
        resolves.erase(resolves.begin() + long(k));
        for (auto& e : deployments) if (e.nation == n && e.hour == was.hour && e.against == was.against) {
            e.hour = -1, e.against = {};
            for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) e.against.add(o);
            for (auto& g : deployments) if (&g != &e && g.nation == n && g.hour < 0) { g.hqs.insert(g.hqs.end(), e.hqs.begin(), e.hqs.end()), g.place.insert(g.place.end(), e.place.begin(), e.place.end()), e.hqs.clear(), e.place.clear(); break; }
            if (!e.against) e.hqs.clear(), e.place.clear();
        }
        std::erase_if(deployments, [](const Deployment& e) { return e.hqs.empty(); });
    }
    // A day that has gone by without a war, whoever had set it: they guard, or are at home again.
    for (auto& e : deployments) if (e.hour >= 0 && hour > e.hour + 48 && std::none_of(resolves.begin(), resolves.end(), [&](const Resolve& r) { return r.nation == e.nation && r.hour == e.hour && r.against == e.against; })) {
        e.hour = -1, e.against = {};
        for (int o : at_war_) if (enemies(e.nation, uint8_t(o)) && !nations[size_t(o)].fallen) e.against.add(o);
        if (e.against) continue;
        for (int32_t h : e.hqs) for (size_t c = 0; c < hqs.size(); ++c) if (Hq& q = hqs[c]; (int32_t(c) == h || q.parent == h) && !q.held && q.stance == Stance::Hold && e.nation != player) q.stance = Stance::Stand;
        e.hqs.clear(), e.place.clear();
    }
    std::erase_if(deployments, [](const Deployment& e) { return e.hqs.empty(); });
}

double Campaign::means(const Resolve& r) const {
    double own = 0, theirs = 0;
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == r.nation && hqs[h].level == 2 && hqs[h].only == r.against) for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising) own += double(power(u, true));
    for (auto& q : believed(r.nation, true)) if (enemies(r.nation, q.nation) && std::any_of(at_war_.begin(), at_war_.end(), [&](int o) { return r.against.has(o) && friends(uint8_t(o), q.nation); })) theirs += q.strength / 10.0;
    return own / std::max(1.0, theirs);
}

// What this army would bring against the thinnest place of that country's border before it, against what stands there with ground, trenches and works. 0: there is none.
double Campaign::opposite(int h, uint8_t foe, const std::vector<Seen>& seen) const {
    const Ground& g = *ground;
    const Hq& q = hqs[size_t(h)];
    double own = 0, best = 1e18;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && u.train == Rail::None && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && g.apart(u.cell, q.cell) <= kReach + kWide) own += double(power(u, true));
    std::vector<std::pair<int, float>> there;
    for (auto& k : seen) if (enemies(q.nation, k.nation) && g.apart(k.cell, q.cell) <= kReach + kWide) there.push_back({k.cell, float(k.strength / 10.0 * bulwark(k.nation, k.cell, trenches(k)))});
    for (int c : g.landCells) if (law[size_t(c)] == foe && g.apart(c, q.cell) <= kReach && enemies(q.nation, owner[size_t(c)])) {
        bool edge = false;
        for (int e = 0; e < 8 && !edge; ++e) if (const int k = g.step(c, e); k >= 0 && g.land[size_t(k)]) edge = friends(q.nation, owner[size_t(k)]);
        if (!edge) continue;
        double s = 0;
        for (auto& [k, p] : there) if (g.apart(k, c) <= kWide) s += double(p);
        best = std::min(best, s + kWorks * fort(c));
    }
    return best > 1e17 ? 0 : own / std::max(1.0, best);
}

// The armies that guard and those with nobody left to fight are shared out along the borders concerned: whoever comes to stand before those who will be attacked goes with it, the
// others guard. For a small country as many as it takes, the nearest first.
bool Campaign::gather(const Resolve& r) {
    const uint8_t n = r.nation;
    for (auto& d : deployments) if (d.nation == n && d.hour == r.hour && d.against == r.against) return true;
    std::vector<int16_t> behind;
    const std::vector<int> border = borderWith(n, r.against, behind);
    if (border.empty()) return false;                           // over the sea: nobody here does that yet
    if (commanded) plan(n, true, &r);                           // what it takes, and who can be missed elsewhere: supreme.cpp
    auto busy = [&](int32_t h) { return std::any_of(deployments.begin(), deployments.end(), [&](const Deployment& d) { return d.nation == n && d.hour >= 0 && std::find(d.hqs.begin(), d.hqs.end(), h) != d.hqs.end(); }); };
    auto far = [&](int32_t h) { int m = 9999; for (int c : border) m = std::min(m, ground->apart(c, hqs[size_t(h)].cell)); return m; };
    std::vector<int32_t> pool;
    for (auto& d : deployments) if (d.nation == n && d.hour < 0) pool.insert(pool.end(), d.hqs.begin(), d.hqs.end());
    for (int32_t h : spare(n, r.against | (r.foe ? Nations{r.foe} : Nations{}), border)) if (std::find(pool.begin(), pool.end(), h) == pool.end() && !busy(h)) pool.push_back(h);
    std::erase_if(pool, [&](int32_t h) { return hqs[size_t(h)].held || hqs[size_t(h)].cell < 0; });
    if (pool.empty()) {                                         // nobody is free: half of those that only hold somewhere, the nearest
        for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && !q.held && !q.runs && q.cell >= 0 && (q.stance == Stance::Hold || q.stance == Stance::Stand) && !under_[h].empty() && !busy(int32_t(h)) && !tied(int(h), r.foe)) pool.push_back(int32_t(h));
        std::stable_sort(pool.begin(), pool.end(), [&](int32_t a, int32_t b) { return far(a) < far(b); });
        pool.resize((pool.size() + 1) / 2);
    }
    Nations him = r.against | (r.foe ? Nations{r.foe} : Nations{});
    for (int o : at_war_) if (r.foe && friends(r.foe, uint8_t(o))) him.add(o);
    std::map<int, int32_t> gone;
    std::erase_if(pool, [&](int32_t h) { return !lets(n, h, him, gone); });
    if (!r.foe) {
        float need = 0, own = 0;
        for (auto& u : units) if (!u.gone_() && r.against.has(u.nation)) need += 2.5f * power(u, false);
        std::stable_sort(pool.begin(), pool.end(), [&](int32_t a, int32_t b) { return far(a) < far(b); });
        size_t k = 0;
        for (; k < pool.size() && (!k || own < need); ++k) for (int i : under_[size_t(pool[k])]) own += power(units[size_t(i)], true);
        pool.resize(k);
    }
    if (pool.empty()) return false;
    Deployment d, guard;
    d.hour = r.hour, d.nation = n, d.against = r.against, d.hqs = pool;
    std::vector<uint8_t> faces;
    posts(d, r.around ? Nations{r.foe} : Nations{}, r.place, faces);
    if (d.place.size() != d.hqs.size()) return false;
    guard.nation = n;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) guard.against.add(o);
    const Deployment all = d;
    d.hqs.clear(), d.place.clear();
    for (size_t k = 0; k < all.hqs.size(); ++k) { Deployment& to = r.against.has(faces[k]) ? d : guard; to.hqs.push_back(all.hqs[k]), to.place.push_back(all.place[k]); }
    if (d.hqs.empty()) d.hqs.swap(guard.hqs), d.place.swap(guard.place);
    for (auto& e : deployments) if (e.nation == n && e.hour < 0) for (size_t x = e.hqs.size(); x-- > 0;) if (std::find(pool.begin(), pool.end(), e.hqs[x]) != pool.end()) e.hqs.erase(e.hqs.begin() + long(x)), e.place.erase(e.place.begin() + long(x));
    std::erase_if(deployments, [](const Deployment& e) { return e.hqs.empty(); });
    for (int32_t h : pool) for (size_t c = 0; c < hqs.size(); ++c) if (Hq& q = hqs[c]; (int32_t(c) == h || q.parent == h) && !q.held)
        q.stance = Stance::Hold, q.legs.clear(), q.leg = 0, q.plan = Hq::Line, q.objective = -1, q.options.clear(), q.until = hour;
    for (size_t k = 0; k < all.hqs.size(); ++k) told(under_[size_t(all.hqs[k])], all.place[k]);
    for (size_t k = 0; k < all.hqs.size(); ++k) if (faces[k]) say(Event::Note, n, hqs[size_t(all.hqs[k])].cell, 1, hqs[size_t(all.hqs[k])].name + " moves by rail to the border with " + nations[faces[k]].name, true).hq = all.hqs[k];
    deployments.push_back(std::move(d));
    if (!guard.hqs.empty()) deployments.push_back(std::move(guard));
    return true;
}

void Campaign::release(const Resolve& r) {
    for (auto& d : deployments) if (d.nation == r.nation && d.hour == r.hour && d.against == r.against) { for (int32_t h : d.hqs) setsOut(h, r, r.place); d.hqs.clear(), d.place.clear(); }
    std::erase_if(deployments, [](const Deployment& d) { return d.hqs.empty(); });
}

// An army that is let go has an intention: what is fast breaks through where the enemy was thinnest when it was resolved, and makes for his capital; the others take what lies before them.
void Campaign::setsOut(int h, const Resolve& r, int first) {
    for (size_t c = 0; c < hqs.size(); ++c) if (Hq& q = hqs[c]; (int(c) == h || q.parent == h) && !q.held) q.stance = Stance::Attack, q.legs.clear(), q.leg = 0, q.plan = Hq::None, q.objective = -1, q.options.clear(), q.until = hour, q.only = r.foe ? Nations{} : r.against;
    if (!r.foe) return;                                         // whoever takes Denmark does not go on to France by himself
    Hq& q = hqs[size_t(h)];
    float all = 0, fast = 0;
    for (int i : under_[size_t(h)]) { const float s = power(units[size_t(i)], true); all += s, fast += types[size_t(units[size_t(i)].type)].motorised ? s : 0; }
    if (fast <= 0.3f * all) return;
    if (first >= 0) q.legs.push_back({place(first), first, -1});
    if (r.goal >= 0 && r.goal != first && enemies(q.nation, owner[size_t(r.goal)])) q.legs.push_back({place(r.goal), r.goal, -1});
    else if (r.goal < 0) for (auto& t : ground->cities) if (t.capital && country(t) == r.foe && enemies(q.nation, owner[size_t(t.cell)])) q.legs.push_back({t.name, t.cell, -1});
}

// It stands before another enemy than the one it is asked for, and he is no friend of that one: a front of its own.
bool Campaign::tied(int h, uint8_t foe) const {
    const Hq& q = hqs[size_t(h)];
    if (q.cell < 0) return false;
    for (int o : at_war_) if (enemies(q.nation, uint8_t(o)) && o != foe && !(foe && friends(foe, uint8_t(o))) && !nations[size_t(o)].fallen)
        for (int y = std::max(0, ground->y(q.cell) - 40); y <= std::min(ground->h - 1, ground->y(q.cell) + 40); ++y) for (int x = std::max(0, ground->x(q.cell) - 40); x <= std::min(ground->w - 1, ground->x(q.cell) + 40); ++x)
            if (const int c = y * ground->w + x; ground->land[size_t(c)] && owner[size_t(c)] == o && ground->byLand(c, q.cell)) return true;
    return false;
}
}  // namespace campaign
