// Everybody may attack. Once a week every government at war is shown by its general staff what an attack on each stretch of border or front would bring, and weighs it: the same sum
// for all of them (src/states: Push, States::offensive()), and what differs between them is a row in data/states/powers.tsv. No country, date or place is named here. Through a neutral
// country is politics and stays an act of the government (acts.tsv, prospect()).
// Three parts, so that a command above can later say how much goes where: what a staff sees (stretches()), what its government makes of it (offensive(), because()), what is ordered
// (offensives(), resolves by set(), gatherHere(), calledOff(), stopsNow()). resolve.cpp carries it out. An attack is over when its reason is gone, the odds are, or its divisions are.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// Ours. The first five are those of resolve.cpp, for the same questions.
constexpr double kMass = 0.8, kComes = 0.3, kHere = 3, kWorks = 3, kWater = 1.7;
constexpr double kManned = 100, kEmptyWorks = 0.35;            // strength points round about with which works count whole; and what they are worth with nobody in them
constexpr int kWide = 5;                                        // squares to either side of the place
constexpr double kBound = 0.1;                                  // of what he has before somebody else, a day's journey away, is there in time
constexpr double kDoubt = 0.12;                                 // whoever does not know what stands there reckons with so much more: he keeps more back, and looks first (flies())
constexpr double kFar = 0.5;                                    // of its own that hold another part of the front can be missed
constexpr int kStretch = 40;                                    // squares, 320 km: one stretch
constexpr int kMost = 4;                                        // stretches that a staff looks at, the thinnest places
constexpr int kNear = 12;                                       // squares from its own divisions: a border of a friend's by which they stand is theirs too
constexpr double kLives = 0.6;                                  // of what a division needs in a fight: with that it goes on (depots.cpp)
constexpr double kRoom = 2.5;                                   // divisions for each square of the front: more find no room
constexpr int kTrack = 15;                                      // Campaign::flow: less reaches that place, and nobody attacks out of it
constexpr int kFresh = 650;                                     // Unit::cohesion of an enemy who still attacks
constexpr double kWear = 40, kWorn = 600;                       // Unit::spent of a day of battle, and what a division can bear
constexpr double kPace = 3;                                     // squares a day
constexpr int kDue = 500, kKeeps = 300, kSpent = 200;           // tenths of points: an ally goes with it; what was resolved is not called off; what is under way goes on, seasons and tiredness left aside
constexpr double kStops = 0.6, kEmpty = 0.4;                    // of what stands before those who attack; of what they would be when whole
constexpr int kCorner = 12;                                       // squares of a land it answers for in the enemy's hands: more than a frontier post
constexpr int kIsland = 5;                                      // squares: a group of camps no wider than that, with nobody near enough to help it
constexpr double kTurned = 1.5;                                 // instead of kHere, before somebody who can be come at from all sides
constexpr double kRound = 1.25;                                 // whoever is mostly on wheels, against those
constexpr double kBlowLasts = 72;                               // hours
constexpr int kDays = 3;                                        // in a row
constexpr int kRests = 21 * 24;                                 // hours until it is thought of again
constexpr int kQuietLead = 16, kLongLead = 28, kQuickLead = 6;  // days from the resolve to the attack: against works and trenches; the most; against somebody who is still on the move
constexpr int kStirs = 30;                                      // Stretch::stormed: he attacks, and nothing here is settled
constexpr int kDug = 300;                                       // Unit::dug of whoever has settled down
constexpr int kWaits = 10 * 24;                                 // hours that one who goes only with us waits for us
constexpr int kSpeaks = 28 * 24;                                // hours between two proposals
constexpr int kAsk = 28 * 24;                                   // hours in which the same request has the same answer
constexpr int kAsked = 80;                                      // tenths of points that the word of an ally weighs who asks, and as much again for whoever is bound to him most

std::string times(double r) {                                   // of what it would meet
    static const std::pair<double, const char*> all[] = {{0.3, "a quarter of"}, {0.42, "a third of"}, {0.6, "half of"}, {0.72, "two thirds of"}, {0.88, "three quarters of"}, {1.15, "about"}, {1.4, "a quarter more than"}, {1.75, "one and a half times"}, {2.5, "twice"}, {3.5, "three times"}};
    for (auto& [upTo, w] : all) if (r < upTo) return w;
    return "four times";
}
std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
std::string upper(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
}  // namespace

// ---- What a staff sees ---------------------------------------------------------------------------------------------------------
// with: whose divisions go too, by country. The thinnest place of each stretch, what it would bring there and what it would meet, the best odds first.
bool Campaign::big(const Unit& u) const { const Type& t = types[size_t(u.type)]; return t.men >= 7000 || (t.men >= 2500 && t.base.starts_with("split:")) || (t.men >= 5000 && u.cell >= 0 && ground->south() && ground->desert[size_t(u.cell)]); }         // a division: those of Italy have two regiments

std::vector<Campaign::Stretch> Campaign::stretches(uint8_t n, Nations with, uint8_t only) const {
    const Ground& g = *ground;
    std::vector<Stretch> out;
    if (!n || !war(n) || nations[n].fallen) return out;
    with.add(n);
    auto fights = [&](const Unit& u) { const Type& t = types[size_t(u.type)]; return !u.gone_() && u.inField() && u.state != State::Mobilising && !t.local && t.kind != Type::Fortress; };
    auto whole = [](const Unit& u) { return 1 - std::min(0.9, double(u.away) / 1000); };                 // whoever is at school or on leave is back before it begins
    auto box = [&](std::vector<uint8_t>& in, int c, int r) { for (int y = std::max(0, g.y(c) - r); y <= std::min(g.h - 1, g.y(c) + r); ++y) std::fill_n(in.begin() + long(y * g.w + std::max(0, g.x(c) - r)), size_t(std::min(g.w - 1, g.x(c) + r) - std::max(0, g.x(c) - r) + 1), uint8_t(1)); };
    const double sees = cabinets && cabinets.power[n] >= 0 ? double(cabinets.data->powers[size_t(cabinets.power[n])].sees) / 100 : 1.0;      // how its staff reckons others
    std::vector<uint8_t> near(g.size()), at_(g.size());
    std::vector<float> stand(g.size()), bare(g.size()), guess(g.size());        // guess: of `stand`, what nobody has looked at these days
    for (const Unit& u : units) if (!u.gone_()) {
        if (u.nation == n && fights(u) && !at_[size_t(u.cell)]) at_[size_t(u.cell)] = 1, box(near, u.cell, kNear);
    }
    // Of the enemy what its reports say, and what must be somewhere besides: belief.cpp.
    const std::vector<Seen> foes = believed(n, true);
    std::vector<Nations> friends_(kNations);
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) for (int k : at_war_) if (friends(uint8_t(o), uint8_t(k))) friends_[size_t(o)].add(k);
    for (auto& q : foes) if (friends_[q.nation] && q.strength > 0) {
        const double b = q.strength * sees / 10;
        stand[size_t(q.cell)] += float(b * bulwark(q.nation, q.cell, trenches(q))), bare[size_t(q.cell)] += float(1.2 * b);
        if (q.unit < 0 || q.age > 72) guess[size_t(q.cell)] += float(b * bulwark(q.nation, q.cell, trenches(q)));
    }
    // Every square of his that touches one of ours, and what stands round it.
    struct Place { int cell, from; double holds, leaves; bool wet; int works; double unseen = 0, bad = 0; };      // bad: in the desert, as if so many more stood there where hardly a road leads on
    std::vector<Place> line;
    std::vector<uint8_t> fronts(g.size());                      // near any front of the two sides
    std::vector<int32_t> edge;
    for (int c : seams().cells) {
        const uint8_t o = owner[size_t(c)];
        if (!enemies(n, o) || nations[o].fallen || beyond(n, c)) continue;
        int from = -1;
        bool dry = false, front = false;
        for (int e = 0; e < 8; ++e) if (const int k = g.step(c, e); k >= 0 && g.land[size_t(k)] && friends(n, owner[size_t(k)])) {
            front = true;
            if ((master(owner[size_t(k)]) != n && !near[size_t(k)]) || (!flow.empty() && flow[size_t(k)] < kTrack)) continue;
            const bool river = g.great[size_t(c)] >> e & 1;
            if (from < 0 || (!river && !dry)) from = k;
            dry |= !river;
        }
        if (front) edge.push_back(c);
        if (from < 0 || (only && master(o) != only)) continue;
        Place p{c, from, 0, 0, !dry, 0};
        for (int y = -kWide; y <= kWide; ++y) for (int x = -kWide; x <= kWide; ++x) {
            const int qx = g.x(c) + x, qy = g.y(c) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int q = qy * g.w + qx;
            if (!g.land[size_t(q)] || !enemies(n, owner[size_t(q)])) continue;
            p.holds += double(stand[size_t(q)]), p.leaves += double(bare[size_t(q)]), p.unseen += double(guess[size_t(q)]);
            if (std::max(std::abs(x), std::abs(y)) <= 2 && !friends(n, law[size_t(q)])) p.works = std::max(p.works, fort(q));        // those he has taken look the other way
        }
        p.unseen = p.holds > 0 ? p.unseen / p.holds : 1;
        p.holds = (p.holds + kWorks * p.works * (kEmptyWorks + (1 - kEmptyWorks) * std::min(1.0, p.holds / kManned))) * (dry ? 1 : kWater);
        if (g.south() && g.desert[size_t(c)]) p.bad = g.lorries[size_t(c)] >= 300 ? 0 : g.lorries[size_t(c)] >= 100 ? 100 : 1000;
        line.push_back(p);
    }
    for (int c : edge) if (!fronts[size_t(c)] || g.x(c) % 4 == 0 || g.y(c) % 4 == 0) box(fronts, c, kNear);
    std::stable_sort(line.begin(), line.end(), [](auto& a, auto& b) { return a.holds + a.bad < b.holds + b.bad; });
    std::vector<Place> places;
    for (auto& p : line) if (int(places.size()) < kMost && std::none_of(places.begin(), places.end(), [&](auto& q) { return g.apart(q.cell, p.cell) < kStretch; })) places.push_back(p);

    for (auto& p : places) {
        Stretch s;
        s.place = p.cell, s.from = p.from, s.foe = master(owner[size_t(p.cell)]), s.sand = g.south() && g.desert[size_t(p.cell)], s.wet = p.wet, s.works = p.works, s.fed = flow.empty() ? int16_t(1000) : int16_t(std::min(1000, flow[size_t(p.from)] * 10));
        const std::vector<uint8_t> ours = landOf(n, {p.from}), his = landOf(s.foe, {p.cell});
        std::vector<int8_t> bound(hqs.size(), -1);
        auto elsewhere = [&](const Unit& u) {                   // before another enemy, or told off for another attack
            int h = u.hq;
            while (h >= 0 && hqs[size_t(h)].level < 2 && hqs[size_t(h)].parent >= 0) h = hqs[size_t(h)].parent;
            if (h < 0) return false;
            if (bound[size_t(h)] < 0) bound[size_t(h)] = tied(h, s.foe) || std::any_of(deployments.begin(), deployments.end(), [&](auto& d) { return d.nation == u.nation && d.hour >= 0 && !d.against.has(s.foe) && std::find(d.hqs.begin(), d.hqs.end(), h) != d.hqs.end(); });
            return bound[size_t(h)] > 0;
        };
        double own = 0, full = 0, fit = 0, spent = 0, there = 0, other = 0, free = 0, tied_ = 0, soon = 0, then = 0, theirSoon = 0, theirThen = 0, storm = 0, dug = 0, all = 0;
        for (const Unit& u : units) if (!u.gone_()) {
            const Type& t = types[size_t(u.type)];
            const double w = potential(u);
            if (t.local || t.kind == Type::Fortress) continue;
            const bool field = u.inField() && u.state != State::Mobilising;
            if (with.has(u.nation)) {
                if (field || u.ready <= hour + 30 * 24) soon += w;
                if (field || u.ready <= hour + 150 * 24) then += w;
                if (!field || !ours[size_t(u.cell)]) continue;
                if (elsewhere(u)) { there += double(power(u, true)); continue; }
                const Unit alone = u;                           // without what corps and army lend it
                const double far = g.apart(u.cell, p.cell) > kStretch && fronts[size_t(u.cell)] ? kFar : 1;
                own += far * double(power(u, true)) / whole(u), full += w, fit += double(power(alone, true)), spent += double(u.spent) * w;
                if (g.apart(u.cell, p.cell) <= kStretch && big(u)) ++s.divisions;
            }
        }
        for (int o = 1; o < here(); ++o) if (friends_[size_t(o)]) theirSoon += force_(n, uint8_t(o)).soon / 10.0, theirThen += force_(n, uint8_t(o)).later / 10.0;
        for (auto& q : foes) if (friends_[q.nation] && q.strength > 0) {
            const double b = q.strength * sees / 10;
            if (q.nation != s.foe && !friends(s.foe, q.nation)) { if (!s.sand || g.desert[size_t(q.cell)]) other += b; continue; }       // whoever stands in Europe is not fought by those in Africa
            (his[size_t(q.cell)] && !(g.apart(q.cell, p.cell) > kStretch && fronts[size_t(q.cell)]) ? free : tied_) += 1.2 * b;
            if (g.apart(q.cell, p.cell) <= 2 * kWide) dug += double(trenches(q)) * b, all += b;
            // Whoever stands before our own men and has been seen today: whether he comes on, they know.
            if (q.unit >= 0 && q.age <= 24 && near[size_t(q.cell)]) if (const Unit& u = units[size_t(q.unit)]; u.cohesion > kFresh && u.hq >= 0) if (const int a = ends(u.hq); a >= 0 && hqs[size_t(a)].stance == Stance::Attack) storm += b;
        }
        own -= std::max(0.0, other / 2 - there);                // who still has to be sent against another
        if (s.sand) {                                           // in the desert so many go as can live beyond the frontier while they fight, with what they take along: more would starve
            float eat = 0;
            for (const Unit& u : units) if (u.inField() && with.has(u.nation) && fights(u) && ours[size_t(u.cell)] && g.apart(u.cell, p.cell) <= kStretch) eat += tonsOf(u);
            const Living l = living(n, p.cell);
            own *= std::min(1.0, double(l.can) / std::max(1.0, kLives * double(eat)));
            s.fed = int16_t(std::min(1000, 1000 * l.tons / std::max(1, l.want)));
        }
        if (own <= 0 || s.divisions < 1) continue;
        int len = 0, divisions = 0;
        for (auto& q : line) len += g.apart(q.cell, p.cell) <= kStretch / 2;
        for (auto& u : units) divisions += with.has(u.nation) && fights(u) && big(u) && ours[size_t(u.cell)];
        own *= std::min(1.0, kRoom * std::max(8, len) / std::max(1, divisions));
        s.doubt = int16_t(std::lround(1000 * p.unseen));
        // Camps, or a front? Who is linked to whom there: near enough to help the next within a day, by the hours his staff takes and the pace of the division. A front hangs together for hundreds of kilometres.
        // A handful that stands by itself is beaten one after the other, from whichever side one likes: then what counts is the strongest square, or the root of the sum
        // of their squares (Lanchester's law of those who come one by one), and of the others whoever can be there while it lasts.
        struct Camp { int cell; double holds; float speed; int late; bool in; };
        std::vector<Camp> camps;
        double ghosts = 0;                                      // of those that must be somewhere, and nobody has found, a little everywhere: they are no camp and link none
        for (auto& q : foes) if (friends_[q.nation] && q.strength > 0 && (q.nation == s.foe || friends(s.foe, q.nation)) && g.apart(q.cell, p.cell) <= 3 * kIsland && g.byLand(q.cell, p.cell)) {
            if (q.unit < 0) ghosts += g.apart(q.cell, p.cell) <= kIsland ? q.strength * sees / 10 : 0;
            else camps.push_back({q.cell, q.strength * sees / 10 * bulwark(q.nation, q.cell, trenches(q)), float(std::max(10, types[size_t(units[size_t(q.unit)].type)].speed)), nations[q.nation].planHours, false});
        }
        int first = kWide + 1;                                  // it begins with those next to the place
        for (auto& c : camps) first = std::min(first, g.apart(c.cell, p.cell));
        for (auto& c : camps) c.in = first <= kWide && g.apart(c.cell, p.cell) <= std::max(2, first);
        auto links = [&](const Camp& c) { return 2 + int(std::max(0, 24 - c.late) / 24.0 * double(c.speed) * 1000 / kCell); };
        for (bool more = true; more;) { more = false; for (auto& a : camps) if (a.in) for (auto& b : camps) if (!b.in && g.apart(a.cell, b.cell) <= std::min(links(a), links(b))) b.in = more = true; }
        int x0 = 1 << 20, x1 = -1, y0 = 1 << 20, y1 = -1;
        double sum = 0, once = 0, late_ = 0;
        std::map<int, double> squares;
        for (auto& c : camps) if (c.in) x0 = std::min(x0, g.x(c.cell)), x1 = std::max(x1, g.x(c.cell)), y0 = std::min(y0, g.y(c.cell)), y1 = std::max(y1, g.y(c.cell)), once = std::max(once, squares[c.cell] += c.holds), sum += c.holds;
            else if (c.late + g.apart(c.cell, p.cell) * kCell / 1000.0 * 1.3 / double(c.speed) * 24 <= kBlowLasts) late_ += c.holds / 1.2;
        double square = 0;
        for (auto& [c, h] : squares) square += h * h;
        const bool island = x1 >= 0 && std::max(x1 - x0, y1 - y0) < kIsland && !p.works && s.stormed < kStirs;
        double local = kHere * p.holds * (1 + kDoubt * p.unseen), meets = local + kComes * std::max(0.0, free - p.leaves) + kBound * tied_, back = local + kComes * std::max(0.0, free + tied_ - p.leaves);
        if (island) {
            local = (std::max(kTurned * once, std::sqrt(square)) + 1.2 * ghosts) * (1 + kDoubt * p.unseen) * (p.wet ? kWater : 1), meets = back = std::min(meets, local + kComes * late_);
            // Those on wheels are round those on foot before they are back, and in the open nothing stops a tank but a gun.
            double quick = 0, plates = 0, stops = 0, tanks = 0;
            for (const Unit& u : units) if (!u.gone_() && u.inField() && fights(u) && u.state != State::Mobilising) {
                if (with.has(u.nation) && g.apart(u.cell, p.cell) <= kStretch) quick += types[size_t(u.type)].motorised ? double(power(u, true)) : 0, tanks += u.tanks, plates += double(u.tanks) * 0.045;
            }
            for (auto& q : foes) if (friends_[q.nation] && q.unit >= 0 && g.apart(q.cell, p.cell) <= kIsland) { const Type& t = types[size_t(units[size_t(q.unit)].type)]; stops += t.antiTank + 0.4 * t.guns; }
            if (quick > 0.5 * own) own *= kRound;
            if (treeless(p.cell)) own += plates * double(naked(float(tanks), float(stops / 3)));       // a third of them at one camp
        }
        auto odds = [&](double m) { return int(std::lround(std::clamp(100 * std::log2(kMass * own / std::max(1.0, m)), -900.0, 900.0))); };
        s.odds = int16_t(odds(meets)), s.window = int16_t(s.odds - odds(back)), s.own = int32_t(kMass * own), s.meets = int32_t(meets);
        s.ready = int16_t(std::lround(1000 * std::min(1.0, fit / std::max(1.0, full))));
        s.time = int16_t(std::lround(100 * (std::log2(std::max(1.0, then) / std::max(1.0, soon)) - std::log2(std::max(1.0, theirThen) / std::max(1.0, theirSoon)))));
        s.stormed = int16_t(std::clamp(250 * storm / std::max(1.0, own), 0.0, 300.0));
        s.settled = (all <= 0 || dug / all >= kDug) && s.stormed < kStirs;
        s.lasts = int16_t(std::clamp((kWorn - spent / std::max(1.0, full)) / kWear, 0.0, 30.0));
        double best = -1e9;                                     // the first great thing beyond, as its armies would choose it: command.cpp, options()
        for (auto& t : g.cities) if (t.people >= 30 && enemies(n, owner[size_t(t.cell)]) && !beyond(n, t.cell) && his[size_t(t.cell)]) if (const double v = std::min(70.0, 10 + double(t.people) / 12) + (t.capital ? 25 : 0) + prize(n, t.cell) / 4.0 - 1.6 * g.apart(p.cell, t.cell); v > best) best = v, s.goal = t.cell;
        if (s.sand) {                                           // there it is the next harbour down the coast
            best = 1e9;
            for (auto& q : g.harbours) if (enemies(n, owner[size_t(q.cell)]) && his[size_t(q.cell)]) if (const double v = g.apart(p.cell, q.cell); v >= kWide && v < best) best = v, s.goal = q.cell;
        }
        s.needs = s.goal < 0 ? int16_t(1) : int16_t(std::ceil(g.apart(p.cell, s.goal) / kPace));
        out.push_back(s);
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.odds > b.odds; });
    return out;
}

// ---- What its government makes of it ---------------------------------------------------------------------------------------------
// The best of all stretches, or of those against one enemy. asked: what the word of an ally weighs who wants it.
Campaign::Push Campaign::offensive(uint8_t n, uint8_t only, Nations with, int asked) const {
    Push best;
    if (!cabinets || cabinets.power[n] < 0) return best;
    const auto& st = cabinets.states;
    const int me = cabinets.power[n];
    std::vector<int> whole(kNations), taken(kNations);
    const Seams& m = seams();
    for (int o = 1; o < here(); ++o) if (friends(n, uint8_t(o))) for (int h = 0; h < kHolders; ++h) if (const int32_t k = m.count[size_t(o) * kHolders + size_t(h)]) whole[size_t(o)] += k, taken[size_t(o)] += enemies(n, uint8_t(h)) ? k : 0;
    const Prospect round = prospect(n);
    for (auto& s : stretches(n, with, only)) {
        const int foe = cabinets.power[s.foe];
        if (foe < 0) continue;
        Push p;
        p.nation = n, p.s = s, p.with = with & ~(Nations{n});
        states::Push& q = p.p;
        q.bog = int16_t(bog(s.place)), q.frost = int16_t(hardened(n, s.place, s.needs));
        q.by = int8_t(me), q.foe = int8_t(foe), q.odds = s.odds, q.ready = s.ready, q.fed = s.fed, q.desert = s.sand, q.time = s.time, q.window = s.window, q.lasts = s.lasts, q.needs = s.needs, q.stormed = s.stormed, q.asked = int16_t(asked);
        if (taken[n] * 200 >= whole[n] && taken[n]) q.own = int16_t(std::min(250, 100 + taken[n] * 1000 / std::max(1, whole[n])));
        for (int o = 1; o < here(); ++o) if (o != n && keeper(uint8_t(o)) == n && taken[size_t(o)] >= kCorner) q.own = std::max<int16_t>(q.own, 100);         // land it answers for: Egypt is not Britain's, but nobody else will throw him out
        for (int o : at_war_) if (o != n && friends(n, uint8_t(o)) && enemies(uint8_t(o), s.foe) && !nations[size_t(o)].fallen && cabinets.power[size_t(o)] >= 0 && taken[size_t(o)] * 100 >= whole[size_t(o)])
            if (const int v = 200 * std::min(20, st.word(me, cabinets.power[size_t(o)], foe)) / 20; v > q.relief) q.relief = int16_t(v), p.help = uint8_t(o);
        for (size_t k : cabinets.data->asked) if (const auto& w = cabinets.data->questions[k]; w.claimant == me && w.target == foe && st.crisis(int(k)).stage != states::States::Settled) q.claim = 80;
        for (auto& r : resolves) if (r.nation == n && r.foe != s.foe && !r.against.has(s.foe)) q.elsewhere = 150;
        std::tie(q.bare, p.strips) = cost(n, s.place, double(s.meets) / kMass);           // what it would lay bare elsewhere: supreme.cpp
        q.around = round.foe == s.foe && round.neutrals && round.around > s.odds;
        p.u = st.offensive(q);
        if (s.goal >= 0) p.u.want += prize(n, s.goal);
        if (const int k = strikes(n); k != 100 && ground->sheet(s.place)) p.u.want += k ? p.u.all() > 0 ? p.u.all() * (std::min(k, 200) - 100) / 100 : 0 : -5000;       // what the capital has said of attacks there
        if (!best || p.u.all() > best.u.all()) best = p;
    }
    return best;
}

// One sentence out of the numbers and nothing else: the two heaviest reasons for it, or against.
std::string Campaign::because(const Push& p, bool attacks) const {
    if (!p) return "";
    const std::string foe = the(nations[p.s.foe].name);
    std::vector<std::pair<int, std::string>> l;
    const double odds = std::exp2(double(p.s.odds) / 100);
    const std::string brings = p.with ? "together they would bring " : "it would bring ", meets = " the enemy's strength there";
    auto add = [&](int w, std::string t) { if (w >= 30) l.push_back({w, std::move(t)}); };
    if (attacks) {
        add(p.u.chance, brings + times(odds) + meets);
        add(p.p.own + 1, "it wants its land back"), add(p.p.claim, "it claims land of " + foe), add(p.p.asked, "it has been asked to");
        if (const int v = p.s.goal >= 0 ? prize(p.nation, p.s.goal) : 0; v >= 100) add(v, "the way by which arms come in from abroad runs by " + place(p.s.goal));
        if (p.help) add(p.p.relief, "it wants to relieve " + the(nations[p.help].name));
        add(p.p.window, "much of " + foe + (foe.ends_with("s") ? "'" : "'s") + " army is tied down elsewhere");
        add(-p.p.time, "waiting would only make " + foe + " stronger");
        if (p.u.all() < 600 && l.empty()) add(30, "its government insists on it");
        if (l.empty()) add(30, "it wants to end the war rather than wait");
    } else {
        add(-p.u.chance, brings + (odds < 0.88 ? "only " : "") + times(odds) + meets + (p.s.works >= 30 ? ", behind fortifications" : p.s.wet ? ", behind a great river" : ""));
        if (p.u.chance > -30 && p.u.chance < 60) add(60 - p.u.chance, brings + (odds < 1.15 ? "no more than" : times(odds)) + meets);
        const int day = calendar::dayOfYear(hour / 24), sticks = bog(p.s.place);
        const states::Months m = marchDays(p.s.place);
        add(-p.u.ground, sticks >= 25 ? going(soil(p.s.place)) == Going::Snow ? "its columns would stick in the snow" : "its columns would stick in the mud" : day < m.thaw || day > m.mud ? p.p.frost >= 0 ? "the cold would cost it dear" : "it will not attack in winter" : day < m.dry ? "the ground is still too wet" : "too little of the summer is left");
        if (p.u.unready >= 80) add(p.u.unready, p.s.fed < 500 && p.s.sand ? "road and wells there cannot feed so many" : p.s.fed < 500 ? "the railways cannot supply enough troops there" : "its divisions are at " + std::to_string(p.s.ready / 10) + " % of their strength");
        add(p.p.stormed, "it has to stop the enemy's own attack first"), add(p.p.elsewhere, "another attack of its own comes first");
        if (p.s.goal >= 0) add((p.p.needs - p.p.lasts) * 10, "its divisions are too weak to get as far as " + place(p.s.goal));
        add(p.p.time, "it grows stronger by waiting");
        if (!p.strips.empty()) add(p.p.bare, "it would strip " + p.strips);
        if (p.p.around) add(400, "it sees a better way");
        if (p.s.doubt >= 600) add(35, "nobody has looked closely at what stands there");
        if (l.empty()) add(30, "it would rather wait");
    }
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first > b.first; });
    return l[0].second + (l.size() > 1 ? (l[1].second.find(',') == std::string::npos && l[0].second.find(',') == std::string::npos ? " and " : ", and ") + l[1].second : "");
}

// ---- What is ordered ------------------------------------------------------------------------------------------------------------
bool Campaign::attacking(uint8_t n, uint8_t foe) const {
    for (auto& q : hqs) if (q.nation == n && q.level == 2 && (q.stance == Stance::Attack || q.phase == Hq::Goes) && !q.only && q.cell >= 0)
        for (int c : ground->landCells) if ((wards(foe).has(owner[size_t(c)])) && ground->apart(c, q.cell) <= kStretch) return true;
    return false;
}

std::string Campaign::beside(int cell) const { const std::string t = place(cell); return t.find(' ') == std::string::npos ? "near " + t : t; }

// It is resolved: the armies near that place are told off, and the day is set. not before: an hour an ally has named, -1.
bool Campaign::set(const Push& p, int32_t when, Nations with, bool onlyWith) {
    const uint8_t n = p.nation;
    Resolve r;
    r.nation = n, r.foe = p.s.foe, r.against = wards(p.s.foe), r.row = -1, r.place = p.s.place, r.goal = p.s.goal, r.with = with, r.onlyWith = onlyWith;
    if (when < 0) when = (hour / 24 + (p.s.settled ? kQuietLead : kQuickLead)) * 24 + 7;
    r.hour = when;
    if (invaded(n, p.s.foe) || !gatherHere(r, p.s.settled)) return false;
    resolves.push_back(r);
    if (p.s.settled) hides(n, p.s.foe, p.s.place);
    if (player && n != player && friends(player, n) && enemies(player, p.s.foe) && !nations[player].fallen) {
        int ours = 0;
        for (auto& u : units) ours += u.nation == player && u.inField() && big(u) && u.state != State::Mobilising && ground->apart(u.cell, p.s.place) <= kStretch / 2;
        if (!onlyWith && !p.p.asked) say(Event::Word, n, p.s.place, 2, city(n) + " plans to attack " + beside(p.s.place) + " about " + dateOf(r.hour / 24) + ": " + because(p, true) + "." + (ours >= 2 ? " Our divisions there could join it." : ""), true).other = player;
    }
    return true;
}

// The armies near the place, as many as it takes, and never all: somebody holds the rest of the line. Who is far from it comes by rail.
bool Campaign::gatherHere(Resolve& r, bool settled) {
    const Ground& g = *ground;
    const uint8_t n = r.nation;
    std::vector<int16_t> behind;
    std::vector<int> border = borderWith(n, wards(r.foe), behind);
    std::erase_if(border, [&](int c) { return g.apart(c, r.place) > kStretch / 2; });
    for (auto& f : overseas) if (f.nation == n && f.hq >= 0 && !f.leaves && !under_[size_t(f.hq)].empty() && hqs[size_t(f.hq)].cell >= 0 && g.apart(hqs[size_t(f.hq)].cell, r.place) <= kStretch) return true;       // allies.cpp leads them
    if (border.empty()) return false;
    std::vector<uint8_t> busy(hqs.size());
    for (auto& d : deployments) if (d.nation == n && d.hour >= 0) for (int32_t h : d.hqs) busy[size_t(h)] = 1;
    std::vector<std::pair<int, int32_t>> pool;
    std::vector<double> strong(hqs.size());
    double all = 0;
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && !q.held && !q.runs && q.cell >= 0 && !under_[h].empty() && expedition(int(h)) < 0) {
        for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) strong[h] += double(power(u, true));
        all += strong[h];
        if (busy[h] || strong[h] <= 0 || tied(int(h), r.foe) || (q.stance != Stance::Hold && q.stance != Stance::Stand && q.stance != Stance::Attack)) continue;
        const int far = g.apart(q.cell, r.place);
        if (far <= (settled ? kStretch : kStretch / 2)) pool.push_back({far, int32_t(h)});
    }
    std::stable_sort(pool.begin(), pool.end());
    Deployment d;
    d.hour = r.hour, d.nation = n, d.against = r.against;
    double own = 0, need = 0;
    for (auto& q : believed(n, true)) if (enemies(n, q.nation) && g.apart(q.cell, r.place) <= kStretch / 2) need += 0.15 * q.strength * bulwark(q.nation, q.cell, trenches(q));
    int rides = 0;
    std::map<int, int32_t> gone;
    std::vector<int> taken(border.size());
    for (auto [far, h] : pool) {
        if (!d.hqs.empty() && (own >= need || own + strong[size_t(h)] > 0.8 * all)) break;
        if (!lets(n, h, wards(r.foe), gone)) continue;
        size_t at_ = 0;                                         // where it stands already, or the nearest place beside the others
        auto v = [&](size_t k) { return g.metres(border[k], far <= kNear ? hqs[size_t(h)].cell : int(r.place)) + 40e3 * taken[k]; };
        for (size_t k = 1; k < border.size(); ++k) if (v(k) < v(at_)) at_ = k;
        for (size_t k = 0; k < border.size(); ++k) taken[k] += g.apart(border[k], border[at_]) <= 2;
        d.hqs.push_back(h), d.place.push_back(border[at_]), own += strong[size_t(h)], told(under_[size_t(h)], border[at_]);
        if (far > kNear) for (int i : under_[size_t(h)]) rides += big(units[size_t(i)]);
    }
    if (d.hqs.empty()) return false;
    if (settled) r.hour = d.hour = std::max(r.hour, (hour / 24 + std::min(kLongLead, kQuietLead + rides / 4)) * 24 + 7);
    for (auto& e : deployments) if (e.nation == n && e.hour < 0) for (size_t x = e.hqs.size(); x-- > 0;) if (std::find(d.hqs.begin(), d.hqs.end(), e.hqs[x]) != d.hqs.end()) e.hqs.erase(e.hqs.begin() + long(x)), e.place.erase(e.place.begin() + long(x));
    std::erase_if(deployments, [](const Deployment& e) { return e.hqs.empty(); });
    deployments.push_back(std::move(d));
    return true;
}

// Those that were to attack hold again, or never set out.
void Campaign::calledOff(const Resolve& r, const std::string& why) {
    const uint8_t n = r.nation;
    int32_t at_ = r.place;
    std::erase_if(deployments, [&](const Deployment& d) { return d.nation == n && d.hour == r.hour && d.against == r.against; });
    for (size_t h = 0; h < hqs.size() && r.begun >= 0; ++h) if (Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.stance == Stance::Attack && !q.held && !q.runs && !q.only && q.cell >= 0 && !tied(int(h), r.foe))
        for (size_t c = 0; c < hqs.size(); ++c) if (Hq& k = hqs[c]; (c == h || k.parent == int(h)) && !k.held) k.stance = Stance::Hold, k.legs.clear(), k.leg = 0, k.plan = Hq::None, k.objective = -1, k.options.clear(), k.until = hour, at_ = q.cell;
    rested.push_back({hour + kRests, n, r.foe});
    const bool ally = player && friends(player, n) && n != player;
    if (r.begun >= 0) say(Event::Note, n, at_, ally ? 2 : 1, upper(the(nations[n].name)) + " stops its attack on " + the(nations[r.foe].name) + ": " + why, true);
    else if (!ally) say(Event::Note, n, at_, 0, upper(the(nations[n].name)) + " gives up its attack " + beside(r.place) + ": " + why, true);
    else say(Event::Word, n, at_, 2, city(n) + " does not attack " + beside(r.place) + " after all: " + why + ".", true).other = player;
}

// Once a week, each country on its own day; what is under way is looked at every day.
void Campaign::offensives() {
    if (!cabinets || !attacksAll) return;
    std::erase_if(rested, [&](auto& r) { return hour >= r.until; });
    answerAttacks();
    const std::vector<int> all = at_war_;
    for (int i : all) {
        const auto n = uint8_t(i);
        if (cabinets.power[n] < 0 || nations[n].fallen || hour < nations[n].warSince + 48) continue;
        const bool today = (hour / 24 + i) % 7 == 0;
        if (n != player) for (size_t k = 0; k < resolves.size();) {
            Resolve& r = resolves[k];
            std::string why;
            if (r.nation != n || !r.foe || !enemies(n, r.foe) || nations[r.foe].fallen || !stopsNow(r, today, why)) { ++k; continue; }
            const Resolve was = r;
            resolves.erase(resolves.begin() + long(k)), calledOff(was, why);
        }
        if (!today) continue;
        if (n != player) adopt(n);
        Nations done;                                           // whom it attacks already, or has just stopped attacking
        for (auto& r : resolves) if (r.nation == n) done |= r.against | (r.foe ? Nations{r.foe} : Nations{});
        for (auto& r : rested) if (r.nation == n) done.add(r.foe);
        for (int o : all) if (const auto foe = uint8_t(o); enemies(n, foe) && !done.has(foe) && !nations[foe].fallen && cabinets.power[foe] >= 0) {
            // Friends who attack him already, or are about to.
            Nations going;
            int32_t when = -1;
            for (auto& r : resolves) if (r.foe == foe && r.nation != n && friends(n, r.nation) && !r.onlyWith) { going.add(r.nation); if (r.begun < 0) when = std::max(when, r.hour); }
            if (player && n != player && friends(n, player) && enemies(player, foe) && attacking(player, foe)) going.add(player);
            // Its armies are at it already, by their plan and not by a resolve: no second offensive is prepared with the same divisions. In May 1940 the staff called the panzers back from half way to the sea, on
            // the sixth day, to where they were to stand for an attack on Belgium in June.
            if (n != player && attacking(n, foe)) continue;
            Push p = offensive(n, foe, going);
            if (!p || p.s.foe != foe) continue;
            if (n == player) { if (!attacking(n, foe)) suggest(p); continue; }
            if (cabinets.states.dares(cabinets.power[n], cabinets.power[foe], p.u.all())) { if (set(p, when, going)) partners(n, foe); continue; }
            if (going) continue;
            // Not alone. With a friend who stands there too?
            Nations friends_;
            for (int m : all) if (m != n && friends(n, uint8_t(m)) && enemies(uint8_t(m), foe) && cabinets.power[size_t(m)] >= 0 && !nations[size_t(m)].fallen) {
                int many = 0;
                for (auto& u : units) many += u.nation == m && u.inField() && u.state != State::Mobilising && big(u) && ground->apart(u.cell, p.s.place) <= kStretch;
                if (many >= 2) friends_.add(m);
            }
            if (!friends_) continue;
            const Push both = offensive(n, foe, friends_);
            if (!both || both.s.foe != foe || both.u.all() < kDue) continue;
            if (friends_.has(player) && player) { if (both.u.all() >= 550) suggest(both); friends_.drop(player); }
            if (!friends_ || !cabinets.states.dares(cabinets.power[n], cabinets.power[foe], both.u.all())) continue;
            Nations with;                                       // whoever of them would come
            for (int m : all) if (friends_.has(m)) if (const Push q = offensive(uint8_t(m), foe, Nations{n}); q && q.s.foe == foe && q.u.all() >= kDue) with.add(m);
            if (with && set(both, -1, with)) partners(n, foe);
        }
    }
}

// Whoever is bound to one who has resolved it, and would do well by it, goes on the same day.
void Campaign::partners(uint8_t n, uint8_t foe) {
    int32_t when = -1;
    for (auto& r : resolves) if (r.nation == n && r.foe == foe && r.begun < 0) when = r.hour;
    for (int i : std::vector<int>(at_war_)) if (const auto m = uint8_t(i); m != n && m != player && friends(n, m) && enemies(m, foe) && cabinets.power[m] >= 0 && !nations[m].fallen && std::none_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == m && (r.foe == foe || r.begun < 0); }) && std::none_of(rested.begin(), rested.end(), [&](auto& r) { return r.nation == m && r.foe == foe; })) {
        const int duty = std::min(20, cabinets.states.word(cabinets.power[m], cabinets.power[n], cabinets.power[foe])) * 5;
        if (const Push p = offensive(m, foe, Nations{n}, duty); p && p.s.foe == foe && p.u.all() >= kDue) set(p, when, Nations{n});
    }
}

// Armies that attack because a war began so, or a plan of peace says so, are looked at like those of a resolve: they stop for the same reasons.
void Campaign::adopt(uint8_t n) {
    for (int o : at_war_) if (const auto foe = uint8_t(o); enemies(n, foe) && !nations[foe].fallen && std::none_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == n && (r.foe == foe || r.against.has(foe)); }) && attacking(n, foe)) {
        Resolve r;
        r.nation = n, r.foe = foe, r.against = wards(foe), r.hour = r.begun = hour, r.row = -1;
        const auto s = stretches(n, {}, foe);
        if (s.empty()) continue;
        r.place = s[0].place, r.goal = s[0].goal, resolves.push_back(r);
        break;
    }
}

// Is its reason gone, or are the odds or the divisions? today: its government weighs it anew, once a week.
bool Campaign::stopsNow(Resolve& r, bool today, std::string& why) {
    const uint8_t n = r.nation;
    if (r.begun < 0) {
        if (r.row >= 0 || (!today && hour < r.hour)) return false;
        const Push p = offensive(n, r.foe, r.with, r.asked);
        if (!p) { why = "there is no front left to attack on"; return true; }
        if (p.u.all() >= kKeeps) {                              // the front has moved meanwhile: there, where it is thinnest today
            if (hour >= r.hour && (!enemies(n, owner[size_t(r.place)]) || (!r.asked && !p.s.settled)) && ground->apart(p.s.place, r.place) <= kStretch) r.place = p.s.place, r.goal = p.s.goal;
            return false;
        }
        why = because(p, false);
        return true;
    }
    // Those that attack him, against whoever stands before them.
    std::vector<uint8_t> there(ground->size());
    double own = 0, full = 0, foe = 0, beside_ = 0;            // beside_: friends who stand there too
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.stance == Stance::Attack && !q.only && q.cell >= 0 && !tied(int(h), r.foe)) for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && types[size_t(u.type)].kind != Type::Fortress && !types[size_t(u.type)].local) {
        own += double(power(u, true)), full += potential(u);
        for (int y = std::max(0, ground->y(u.cell) - 8); y <= std::min(ground->h - 1, ground->y(u.cell) + 8); ++y) for (int x = std::max(0, ground->x(u.cell) - 8); x <= std::min(ground->w - 1, ground->x(u.cell) + 8); ++x) there[size_t(y * ground->w + x)] = 1;
    }
    if (own <= 0) return false;                                 // resolved() sees that nobody attacks
    for (auto& q : believed(n, true)) if (enemies(n, q.nation) && there[size_t(q.cell)]) foe += q.strength / 10.0;
    for (const Unit& u : units) if (u.inField() && u.nation != n && friends(n, u.nation) && u.state != State::Mobilising && there[size_t(u.cell)]) beside_ += double(power(u, true));
    const bool weak = own + beside_ < kStops * foe, empty = own < kEmpty * full;
    r.weak = int16_t(weak || empty ? r.weak + 1 : 0);
    if (r.weak >= kDays) { why = weak ? "the enemy is too strong" : "its divisions are exhausted"; return true; }
    if (!today) return false;
    Nations with = r.with;                                      // and those of its friends who attack him by now
    for (int m : at_war_) if (m != n && friends(n, uint8_t(m)) && enemies(uint8_t(m), r.foe) && attacking(uint8_t(m), r.foe)) with.add(m);
    const Push p = offensive(n, r.foe, with);
    if (!p || p.u.aim + p.u.want + p.u.chance + p.u.time >= kSpent) { r.idle = 0; return false; }
    if (++r.idle < 2) return false;
    why = because(p, false);
    return true;
}

// ---- The player ---------------------------------------------------------------------------------------------------------------------
// To the player, who alone sends his own armies: his staff's view, or an ally's who would go if he does. Not oftener than every four weeks.
void Campaign::suggest(const Push& p) {
    if (!player || p.u.all() < 550) return;
    for (auto& s : spoken) if (s.nation == p.nation && hour < s.until) return;
    std::erase_if(spoken, [&](auto& s) { return s.nation == p.nation; });
    spoken.push_back({hour + kSpeaks, p.nation, p.s.foe});
    const int day = hour / 24 + (p.s.settled ? kQuietLead : kQuickLead);
    if (p.nation == player) say(Event::Word, player, p.s.place, 2, "The General Staff: we could attack " + beside(p.s.place) + " about " + dateOf(day) + ". " + mine(because(p, true)) + ".", true);
    else say(Event::Word, p.nation, p.s.place, 2, city(p.nation) + " and we could attack " + beside(p.s.place) + " about " + dateOf(day) + ": " + because(p, true) + ". It will attack if we do, or if we ask it to.", true).other = player;
}
std::string Campaign::mine(std::string t) const {               // the sentence of our own staff
    static const std::pair<const char*, const char*> all[] = {{"it has been", "we have been"}, {"they would", "we would"}, {"it would", "we would"}, {"it wants its", "we want our"}, {"it wants", "we want"}, {"it claims", "we claim"}, {"it has", "we have"}, {"it grows", "we grow"}, {"it sees", "we see"}, {"it will", "we will"}, {"its divisions", "our divisions"}, {"its government wants", "the government wants"}, {"of its own", "of our own"}};
    for (auto& [a, b] : all) for (size_t k = 0; (k = t.find(a, k)) != std::string::npos; k += std::string(b).size()) t.replace(k, std::string(a).size(), b);
    return upper(t);
}

bool Campaign::mayAsk(uint8_t ally, std::string* why) const {
    auto no = [&](const std::string& t) { if (why) *why = t; return false; };
    if (!player || !cabinets || !ally || ally >= kNations || ally == player || cabinets.power[ally] < 0 || !friends(player, ally) || nations[ally].fallen || nations[player].fallen || !(nations[ally].foes & nations[player].foes)) return no("There is no ally to ask.");
    for (auto& a : appeals) if (a.ally == ally) { if (a.due >= 0) return no(city(ally) + " still has our last request."); if (hour < a.again) return no(city(ally) + " answered that on " + dateOf(a.heard / 24) + " and has not changed its mind."); }
    for (auto& r : resolves) if (r.nation == ally && r.row < 0 && nations[player].foes.has(r.foe)) return no(r.begun >= 0 ? city(ally) + " is attacking already." : city(ally) + " plans to attack about " + dateOf(r.hour / 24) + " in any case.");
    if (invaded(ally, 0)) return no("It is fighting for its own land.");
    if (!stretches(ally).empty()) return true;
    const Overseas* f = force(ally, player);
    return no(f && f->hq >= 0 && !under_[size_t(f->hq)].empty() ? "Its army here does not face the enemy. Give it a part of our front that does." : "It has no front with our enemy.");
}
bool Campaign::askAttack(uint8_t ally, int32_t by, std::string* why) {
    if (!mayAsk(ally, why)) return false;
    if (by < hour + 48) { if (why) *why = "That is too soon."; return false; }
    std::erase_if(appeals, [&](auto& a) { return a.ally == ally; });
    Appeal a;
    a.ally = ally, a.by = by, a.due = hour + 30, appeals.push_back(a);
    return true;
}

void Campaign::answerAttacks() {
    for (size_t k = 0; k < appeals.size(); ++k) if (appeals[k].due >= 0 && hour >= appeals[k].due) {
        Appeal& a = appeals[k];
        const uint8_t n = a.ally;
        a.due = -1, a.heard = hour, a.again = hour + kAsk;
        std::string t = city(n);
        if (nations[n].fallen || !friends(player, n) || !(nations[n].foes & nations[player].foes)) { a.said = t + " and we no longer fight the same war.", a.again = hour; continue; }
        Push alone, both;
        for (int o : at_war_) if (enemies(n, uint8_t(o)) && enemies(player, uint8_t(o)) && !nations[size_t(o)].fallen && cabinets.power[size_t(o)] >= 0) {
            const int bonus = kAsked + kAsked * std::min(20, std::max(0, cabinets.states.word(cabinets.power[n], cabinets.power[player], cabinets.power[size_t(o)]))) / 20;
            if (const Push p = offensive(n, uint8_t(o), {}, bonus); p && (!alone || p.u.all() > alone.u.all())) alone = p;
            if (const Push p = offensive(n, uint8_t(o), Nations{player}, bonus); p && (!both || p.u.all() > both.u.all())) both = p;
        }
        const bool busy = alone && std::any_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == n && r.foe == alone.s.foe; });
        const Push& p = alone.u.all() >= kDue || !both ? alone : both;
        int32_t cell = seat(n);
        if (!p) t += " says no: it has no army that faces our enemy.";
        else if (busy) t += " says that it is already attacking.";
        else {
            cell = p.s.place;
            const bool ifWe = bool(p.with);
            if (p.u.all() < kDue) t += " says no. " + upper(beside(cell)) + " " + because(p, false) + ".";
            else if (!set(p, std::max(a.by / 24 * 24 + 7, (hour / 24 + (p.s.settled ? kQuietLead : kQuickLead)) * 24 + 7), p.with, ifWe)) t += " says no: it cannot spare an army for it.";
            else {
                Resolve& r = resolves.back();
                r.asked = p.p.asked;
                t += std::string(ifWe ? " says yes, if we attack too: " : " says yes: ") + "it attacks " + beside(cell) + " on " + dateOf(r.hour / 24) + (r.hour > a.by + 36 ? ", and cannot be ready sooner" : "") + ". " + upper(because(p, true)) + ".";
            }
        }
        a.said = t;
        say(Event::Word, n, cell, 2, t, true).other = player;
    }
}

// The day has come. One that goes only with us waits for us some days, and then does not go.
bool Campaign::goesNow(Resolve& r) {
    if (hour < r.hour) return false;
    if (r.onlyWith && player && !attacking(player, r.foe)) {
        if (hour < r.hour + kWaits) { if (!r.waited) r.waited = true, say(Event::Word, r.nation, r.place, 2, city(r.nation) + " is ready to attack " + beside(r.place) + " and will wait for us until " + dateOf((r.hour + kWaits) / 24) + ".", true).other = player; return false; }
        return false;
    }
    return true;
}
bool Campaign::waitedLong(const Resolve& r) const { return r.onlyWith && r.begun < 0 && hour >= r.hour + kWaits; }
}  // namespace campaign
