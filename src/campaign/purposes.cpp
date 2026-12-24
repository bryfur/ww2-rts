// What a supreme command does over the sea, and what for its fleets and its aircraft are there. docs/landings.md, "Who decides"; the sum for a shore is command::shore(), the rules of a landing are
// landing.cpp. Four parts: which shore of an enemy's is worth a landing (shoreFor(), once a week); the harbours of a neutral its government has resolved to attack over the sea (harboursOf()); whose
// coasts are guarded, and where (coasts()); and what fleets and air fleets are told each morning (atSea(), inTheAir()). Whoever has nothing pressing to do has no order, and goes by its staff's usual
// rules: so a quiet war stays what it was. Nothing here names a country, a date or a place.
#include "campaign.hpp"
#include "shores.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
using Work = navy::Charge;                                      // Campaign has a Charge of its own, for bridges
using navy::Risk, navy::Standing;
// All ours.
constexpr int kFar = 260;                                       // squares by sea: no landing goes farther than some 2,000 km
constexpr int kRested = 120 * 24;                               // hours after a landing before the next is thought of
constexpr int kMany = 8;                                        // divisions in one landing at the most
constexpr int kLooks = 5;                                       // harbours that are laid out in full
constexpr int kOwn = 500, kFriends = 420, kHeart = 400, kOutpost = 120;       // tenths: its own land to free; a friend's; the land in which his capital lies; an island or a colony
constexpr int kEasier = 200;                                    // off, where it stands before him on land anyway
constexpr int kWait = 300;                                      // of a landing that is prepared: below this it is called off
constexpr int kSpreads = 14;                                    // squares between two harbours that are taken on one morning
constexpr int kBleeds = 13;                                     // thousandths of its merchant fleet sunk in a month: then the lanes come first. Britain's 17.9 million tons lost some 9 a month in the first autumn and 15 to 20 from June 1940 on [from memory]
constexpr int kLead = 6 * 24;                                   // hours before the ships sail: from then on fleet and aircraft work for them
constexpr int kStays = 21 * 24;                                 // and after the first men are ashore
constexpr double kHurt = 0.65, kWeak = 0.35;                    // a fleet that has lost a third of its great ships and has not a third of the enemy's stays at home
constexpr int kRaids = 10 * 24;                                 // hours: bombs on its towns within these days, and fighters come home
const char* const kLacks[] = {"we could not land enough against what stands there", "there are not enough ships and landing craft", "the enemy's fleet rules that sea", "the enemy rules the sky over it", "what lands there could not be supplied", "it is not worth the price"};
}  // namespace

// Divisions it can send: fit, trained, before no enemy, and not needed where they stand. The best first.
std::vector<int> Campaign::freeDivisions(uint8_t n, int most, bool willed) const {
    const Book* b = bookOf(n);
    const int home_ = seat(n);
    std::vector<std::pair<int, int>> all;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && u.state == State::Ready && big(u) && u.train == Rail::None && u.assault < 0 && !u.held && u.cut == 0 && hour >= u.detached && u.cohesion > 750 && u.men * 100 > u.start * 80 && u.experience >= 480 && !u.goes && u.post < 0) {
        const Type& t = types[size_t(u.type)];
        if (t.local || t.kind == Type::Fortress || hostileNear(u.cell, n) || guest(u) >= 0 || landingOf(int(i)) || sea.voyage(int(i)) || waitsFor(int(i)) >= 0 || (home_ >= 0 && !ground->byLand(u.cell, home_))) continue;
        const int a = ends(u.hq);
        if (!willed && a >= 0 && (hqs[size_t(a)].stance == Stance::Attack || std::any_of(deployments.begin(), deployments.end(), [&](auto& d) { return d.nation == n && d.hour >= 0 && std::find(d.hqs.begin(), d.hqs.end(), a) != d.hqs.end(); }))) continue;
        if (std::any_of(overseas.begin(), overseas.end(), [&](auto& f) { return std::find(f.bound.begin(), f.bound.end(), int32_t(i)) != f.bound.end(); })) continue;
        const Theatre* k = b ? b->at(theatreOf(u)) : nullptr;
        const bool spare_ = !k || k->kind == command::Kind::Home || k->now - k->line.wants > b->unit / 2;
        all.push_back({(spare_ ? 0 : 100000) - u.experience - (t.kind == Type::Mountain ? 150 : 0) + (t.kind == Type::Panzer ? 400 : 0), int(i)});
    }
    std::sort(all.begin(), all.end());
    // One from each theatre that has none to spare is too many already.
    std::vector<int> out;
    int32_t left = b ? 0 : 1 << 30;
    if (b) for (auto& t : b->theatres) left += std::max(0, t.now - (t.kind == command::Kind::Home ? std::min(t.line.needs, t.line.wants) : t.line.wants));
    for (auto& [v, i] : all) { const auto s = int32_t(std::lround(10 * double(power(units[size_t(i)], false)))); if (int(out.size()) >= most || (b && !willed && left < s / 2)) break; left -= s, out.push_back(i); }
    return out;
}

// What a shore is worth to its government, tenths of points.
int Campaign::shoreWorth(uint8_t n, int cell) const {
    const uint8_t foe = owner[size_t(cell)], by = law[size_t(cell)];
    const int his = seat(foe), own = seat(n), size = sizeOf(cell);
    int v = kOutpost + 15 * size;
    if (by == n) v = kOwn;
    else if (friends(n, by) || (by != foe && war(by) && enemies(by, foe))) v = kFriends;
    else if (his >= 0 && ground->byLand(cell, his)) v = kHeart;
    if (v >= kHeart) v += 10 * size;
    // On the way to his capital it counts more; where a front of ours stands on the same land, less.
    if (v >= kHeart && his >= 0 && ground->byLand(cell, his)) v += std::clamp(60 - ground->apart(cell, his) / 2, 0, 60);
    bool front = false;
    for (auto& u : units) if (u.nation == n && u.inField() && !landingOf(int(&u - units.data())) && ground->byLand(u.cell, cell) && hostileNear(u.cell, n)) { front = true; break; }
    if (front && by != n) v -= kEasier;
    if (own >= 0 && ground->metres(cell, own) < 400e3) v += 50; // whoever stands there is a threat to it
    return v;
}

Campaign::Sketch Campaign::weighed(uint8_t n, Sketch s, int aim) const {
    if (!s.ok) return s;
    s.coast.aim = int16_t(aim);
    if (!s.units.empty()) s.coast.bare = int16_t(cost(n, s.place, 0).first);
    s.sum = command::shore(s.coast);
    return s;
}

// The shore of an enemy's that is worth most, laid out in full.
Campaign::Sketch Campaign::shoreFor(uint8_t n) const {
    Sketch best;
    if (!sea || seat(n) < 0 || sea.book->lift[n] < 3500 * 4) return best;
    const std::vector<int> units_ = freeDivisions(n, kMany);
    if (units_.empty()) return best;
    std::vector<std::pair<double, int>> all;
    const auto files = suspected(n);
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && enemies(n, owner[size_t(c)]) && !nations[owner[size_t(c)]].fallen && ground->apart(c, seat(n)) <= kFar) {
        double v = shoreWorth(n, c) / 10.0 - 0.06 * ground->apart(c, units[size_t(units_[0])].cell), stands = 0;
        for (auto& q : files) if (enemies(n, q.nation)) if (const int d = ground->apart(q.cell, c); d <= 12) stands += double(q.strength) / 280 * (d <= 3 ? 1 : 0.5);
        all.push_back({v - 12 * std::log2(1 + stands), c});
    }
    std::sort(all.rbegin(), all.rend());
    for (size_t k = 0; k < all.size() && k < size_t(kLooks); ++k) {
        const Sketch s = weighed(n, considerLanding(n, units_, all[k].second), shoreWorth(n, all[k].second));
        if (s.ok && (!best.ok || s.sum.all() > best.sum.all())) best = s;
    }
    return best;
}

// Once a week, each country on its own day. What it would do, and what that would be under a sky of its own, is kept (Wish) until the next.
void Campaign::shoresOf() {
    if (!sea || !cabinets) return;
    for (int i : std::vector<int>(at_war_)) if (const auto n = uint8_t(i); n != player && cabinets.power[n] >= 0 && !nations[n].fallen && hour >= nations[n].warSince + 21 * 24 && (hour / 24 + i) % 7 == 3) {
        std::erase_if(wishes, [&](auto& w) { return w.nation == n; });
        if (invaded(n, 0)) continue;
        bool busy = false;
        for (auto& l : landings) if (l.nation == n && !l.away) {
            if (!l.live()) { busy |= l.end != Landing::Joined && hour < l.hour + kRested; continue; }
            busy = true;
            if (l.surprise || l.phase != Landing::Gathers || hour > l.hour - 10 * 24) continue;
            // Is it still worth it? Weighed as if nothing had been ordered.
            Campaign k = *this;
            std::vector<int> list;
            for (auto& p : l.parts) if (!units[size_t(p.unit)].gone_()) list.push_back(p.unit);
            std::erase_if(k.landings, [&](auto& o) { return o.id == l.id; });
            const Sketch s = k.weighed(n, k.considerLanding(n, list, l.port >= 0 ? l.port : l.place, l.hour), k.shoreWorth(n, l.place));
            if (s.ok && s.sum.all() >= kWait) continue;
            const std::string at = l.name;
            callOff(l.id);
            say(Event::Note, n, l.place, 0, nations[n].name + " gives up its landing " + Landing::at(at) + (s.ok ? std::string(": ") + kLacks[s.sum.lacks()] : ""), true);
        }
        if (busy) continue;
        const Sketch s = shoreFor(n);
        if (!s.ok) continue;
        Sketch blue = s;
        blue.coast.sky = std::max<int16_t>(blue.coast.sky, 250);
        wishes.push_back({n, s.place, hour, int16_t(s.sum.all()), int16_t(command::shore(blue.coast).all())});
        const uint8_t foe = s.foe;
        if (cabinets.power[foe] < 0 || !cabinets.states.dares(cabinets.power[n], cabinets.power[foe], s.sum.all())) continue;
        if (const int id = orderLanding(s); id > 0) say(Event::Note, n, s.place, 0, nations[n].name + " prepares a landing " + landing(id)->at(), true).other = foe;
    }
}

// A country over the sea its government has resolved to attack: its harbours, the capital's first, each by a division, all on one morning, as many as there are ships and divisions for.
int Campaign::harboursOf(uint8_t n, uint8_t on, int32_t when, bool order) {
    if (!sea) return 0;
    std::vector<std::pair<double, int>> all;
    const int his = seat(on);
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 1 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && owner[size_t(c)] == on) all.push_back({p.size * 10.0 + (his >= 0 && ground->apart(c, his) <= 6 ? 60 : 0) - (his >= 0 ? 0.03 * ground->apart(c, his) : 0), c});
    std::sort(all.rbegin(), all.rend());
    std::vector<int> quays;
    for (auto& [v, c] : all) if (quays.size() < 6 && std::none_of(quays.begin(), quays.end(), [&](int q) { return ground->apart(q, c) < kSpreads; })) quays.push_back(c);
    int done = 0, tons = 0;
    const int has = sea.book->lift[n] * 3;
    std::vector<int> free = freeDivisions(n, int(quays.size()), true);
    for (int c : quays) if (!free.empty()) {
        // Whoever stands nearest to it by sea goes; airborne troops are not for a harbour in the north.
        const int i = free.front();
        const Sketch s = considerLanding(n, {i}, c, when, true);
        if (!s.ok || tons + s.ships * 3500 > has) continue;
        if (order && orderLanding(s) < 0) continue;
        tons += s.ships * 3500, ++done, free.erase(free.begin());
    }
    return done;
}

// "Can we?" for a country that cannot be reached by land: tenths of points over what an attack needs beside its aim. Can::kNoWay: nobody would get there.
int Campaign::overWater(uint8_t n, uint8_t on) const {
    if (!sea || seat(on) < 0) return states::Can::kNoWay;
    const bool peace = !war(on);
    const std::vector<int> free = freeDivisions(n, 4, peace);
    if (free.empty()) return states::Can::kNoWay;
    int best = states::Can::kNoWay, quay = -1;
    double far = 1e18;
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && owner[size_t(c)] == on) if (const double d = ground->metres(c, seat(on)) - 40e3 * p.size; d < far) far = d, quay = c;
    if (quay < 0 || ground->apart(quay, seat(n)) > kFar) return best;
    const Sketch s = weighed(n, considerLanding(n, peace ? std::vector<int>{free[0]} : free, quay, hour + 21 * 24, peace), 0);
    if (!s.ok) return best;
    return std::clamp(s.sum.all() - 100, -900, 900);
}

// ---- Help for a country that has been attacked, and the way back ----------------------------------------------------------------------
// Divisions for a friend whose capital is lost or whose land is full of the enemy, but who still has a harbour he cannot reach soon: allies.cpp sends nobody to a lost front, and here there is another.
// Three at the most, within six weeks, from countries that are not too far; they hold that harbour and what lies about it.
void Campaign::succour() {
    if (!sea || !cabinets) return;
    for (int i : std::vector<int>(at_war_)) if (const auto n = uint8_t(i); n != player && cabinets.power[n] >= 0 && !nations[n].fallen && seat(n) >= 0) for (int o : at_war_) if (const auto host = uint8_t(o); host != n && friends(n, host) && !nations[host].fallen && (nations[n].foes & nations[host].foes) && hour >= nations[host].warSince + 48 && hour < nations[host].warSince + 45 * 24) {
        int16_t share = 0;
        const int to = invaded(host, 0) ? refuge(host, &share) : -1;
        if (to < 0 || share < 120 || ground->byLand(seat(n), to)) continue;
        int there = 0;
        for (auto& u : units) if (u.nation == n && !u.gone_() && big(u)) {
            const navy::Voyage* v = sea.voyage(int(&u - units.data()));
            const int cell = v && !v->home ? quayOf(v->what.to) : u.inField() ? u.cell : -1;
            there += cell >= 0 && law[size_t(cell)] == host;
        }
        if (there >= 3) continue;
        int quay = -1;
        double far = 1e18;
        for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && law[size_t(c)] == host && friends(n, owner[size_t(c)])) {
            bool near = false;
            for (auto& u : units) near |= enemies(n, u.nation) && u.inField() && ground->apart(u.cell, c) <= 10 && ground->byLand(u.cell, c);
            if (const double d = ground->metres(c, to) + 0.3 * ground->metres(c, seat(n)) - 30e3 * p.size; !near && d < far && ground->metres(c, seat(n)) < 2.6e6) far = d, quay = c;        // by the government that goes on
        }
        if (quay < 0) continue;
        int sent = 0;
        for (int k : freeDivisions(n, 3 - there)) {
            const auto r = considerVoyage(k, quay);
            if (!r.ok || r.men > 150 || !orderVoyage(k, quay).ok) continue;
            Unit& u = units[size_t(k)];
            u.detached = hour + 120 * 24, ++sent;               // no staff at home gives it anything else to do
        }
        if (sent) say(Event::Arrives, n, quay, 2, city(n) + " sends " + (sent == 1 ? "a division" : std::to_string(sent) + " divisions") + " to " + nations[host].name + ". They land at " + shoreName(quay), true).other = host;
    }
}
// Whoever is cut off on the other side of the water, or stands in the land of a friend who has given up, is taken away by sea, if there is a way to it.
void Campaign::comesAway() {
    if (!sea) return;
    for (int i : std::vector<int>(at_war_)) if (const auto n = uint8_t(i); n != player && !nations[n].fallen && seat(n) >= 0) {
        const std::vector<uint8_t> home_ = landOf(n, {seat(n)});
        std::map<int, std::vector<int>> all;                    // by the land they stand on
        for (size_t k = 0; k < units.size(); ++k) if (const Unit& u = units[k]; u.nation == n && u.inField() && u.state != State::Mobilising && u.state != State::Away && !home_[size_t(u.cell)] && !ground->byLand(u.cell, seat(n)) && law[size_t(u.cell)] != n && !landingOf(int(k)) && !sea.voyage(int(k))) {
            const uint8_t land = law[size_t(u.cell)];
            if (u.cut >= 36 || (land != n && nations[land].fallen && !enemies(n, land) && !passes(n, owner[size_t(u.cell)]) ) || (nations[land].fallen && friends(n, land))) all[ground->mass.empty() ? 0 : ground->mass[size_t(u.cell)]].push_back(int(k));
        }
        for (auto& [m, list] : all) if (const Sketch s = considerAway(n, list, -1); s.ok) if (const int id = orderLanding(s); id > 0) say(Event::Note, n, s.place, 1, city(n) + " takes its troops off " + landing(id)->at(), true);
    }
}

// ---- Coasts --------------------------------------------------------------------------------------------------------------------
// Landings somebody prepares against it that it has noticed, and how strong they are: tenths of power().
int32_t Campaign::comesOver(uint8_t n, int* about) const {
    int32_t s = 0;
    for (auto& l : landings) if (l.live() && !l.away && (l.known >> n & 1 || l.phase >= Landing::Storms) && (l.foe == n || friends(n, l.foe))) {
        for (auto& p : l.parts) if (!units[size_t(p.unit)].gone_()) s += int32_t(std::lround(10 * potential(units[size_t(p.unit)])));
        if (about) *about = l.place;
    }
    return s;
}
// Divisions the book has for the coast stand near its harbours, the great ones and those nearest to what threatens first; two a day.
void Campaign::coasts() {
    if (!sea || !commanded) return;
    for (int i : std::vector<int>(at_war_)) if (const auto n = uint8_t(i); n != player && !nations[n].fallen && !quiet_[n] && hour >= nations[n].warSince + 14 * 24) {
        const Book* b = bookOf(n);
        const Theatre* shore = nullptr;
        if (b) for (auto& t : b->theatres) if (t.kind == command::Kind::Shore) shore = &t;
        if (!shore || shore->line.wants < b->unit) continue;
        int about = -1;
        comesOver(n, &about);
        std::vector<std::pair<double, int>> posts;
        for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && friends(n, owner[size_t(c)]) && !hostileNear(c, n)) {
            int near = 1 << 20;
            for (int32_t q : shore->cells) near = std::min(near, ground->apart(q, c));
            if (near > 14) continue;
            double stands = 0;
            for (auto& u : units) if (u.inField() && friends(n, u.nation) && big(u)) { const int at_ = u.train != Rail::None && u.target >= 0 ? u.target : u.cell; if (ground->apart(at_, c) <= 5) stands += 1; }
            posts.push_back({p.size * 1.0 + (about >= 0 ? 6.0 / (1 + ground->apart(about, c) / 10.0) : 0) - 4 * stands, c});
        }
        std::sort(posts.rbegin(), posts.rend());
        int sent = 0;
        for (auto& [v, c] : posts) {
            if (sent >= (about >= 0 ? 3 : 1) || v < 1) break;
            if (b->at(shore->id)->now >= shore->line.wants) break;
            Piece best;
            double far = 1e18;
            for (auto& p : loosePieces(n, false)) if (p.hq < 0 || p.units.size() <= 3) {
                const int from = theatreOf(units[size_t(p.units[0])]);
                if (ground->apart(p.cell, c) <= 6 || (from != shore->id && spares(*b, from) < b->unit / 2) || !ground->byLand(p.cell, c)) continue;
                if (from == shore->id && std::any_of(posts.begin(), posts.end(), [&](auto& q) { return ground->apart(q.second, p.cell) <= 5; })) continue;      // it guards one of them already
                if (const double d = ground->metres(p.cell, c); d < far) far = d, best = p;
            }
            if (best.units.empty()) break;
            if (const int went = shift(best, c, n); went > 0) sent += went, say(Event::Note, n, best.cell, 0, (best.hq >= 0 ? hqs[size_t(best.hq)].name : units[size_t(best.units[0])].name) + " goes to guard the coast at " + place(c), true);
            b = bookOf(n), shore = nullptr;
            for (auto& t : b->theatres) if (t.kind == command::Kind::Shore) shore = &t;
            if (!shore) break;
        }
    }
}

// ---- Fleets ----------------------------------------------------------------------------------------------------------------------
// Merchant ships sunk under its flag in thirty days, thousandths of all it has.
int Campaign::bleeds(uint8_t n) const {
    int64_t tons = 0;
    for (size_t k = sea.losses.size(); k-- > 0 && hour - sea.losses[k].hour < 30 * 24;) if (const auto& l = sea.losses[k]; l.kind == navy::Kind::Merchant && l.nation == n) tons += l.tons;
    return int(tons * 1000 / std::max<int64_t>(1, int64_t(sea.book->lift[n]) * 50));       // Book::lift is a fiftieth of its merchant fleet
}

navy::Waters Campaign::aboutLanding(const Landing& l, int reach) const {
    navy::Waters w;
    const navy::Point there{int32_t(ground->mapX(l.place)), int32_t(ground->mapY(l.place))};
    const int near = sea.book->water.nearest(there, 8);
    w.line = {near >= 0 ? sea.book->water.middle(near) : there}, w.reach = reach * 1000, w.name = "the coast " + l.at();
    std::vector<navy::Point> way;
    for (auto& p : l.parts) if (const navy::Voyage* v = sea.voyage(p.unit); v && v->way.size() > way.size() && !v->home) way = v->way;
    for (size_t k = way.size(); k-- > 0 && w.line.size() < 4;) if (navy::apart(way[k], w.line.back()) > 120e3) w.line.push_back(way[k]);
    return w;
}

void Campaign::atSea() {
    if (!sea) return;
    // The player's own too, for his landings and as long as he has not said otherwise: a fleet in his hand is his, the others do what their staffs would do for the army.
    for (int i : std::vector<int>(at_war_)) if (const auto n = uint8_t(i); !nations[n].fallen) {
        const bool his_ = n == player;
        std::vector<int> mine;
        for (size_t f = 0; f < sea.fleets.size(); ++f) if (sea.fleets[f].nation == n && !sea.fleets[f].held) mine.push_back(int(f));
        if (mine.empty()) continue;
        std::vector<std::pair<int, Standing>> given;            // fleet, order
        auto taken = [&](int f) { return std::any_of(given.begin(), given.end(), [&](auto& g) { return g.first == f; }); };
        // The strongest that are free for it, until they are together so many times as strong as what is known there.
        const bool several = std::count_if(landings.begin(), landings.end(), [&](auto& l) { return l.live(); }) > 2;           // of many at one time each has one or two
        auto charge = [&](const Standing& o, double odds, int most, double far = 1e18) {
            if (several) most = std::max(1, most / 2);
            double ours = 0, theirs = 0;
            std::vector<std::pair<int, navy::Navy::Estimate>> could;                // each is asked once: a way over the sea is dear
            for (int f : mine) if (!taken(f) && (sea.fleets[size_t(f)].base < 0 || o.where.off(sea.book->ports[size_t(sea.fleets[size_t(f)].base)].at) < far)) if (auto x = considerFleet(f, o); x.ok) could.push_back({f, std::move(x)});
            for (int k = 0; k < most; ++k) {
                int best = -1;
                navy::Navy::Estimate e;
                for (auto& [f, x] : could) if (!taken(f) && x.ours > (best < 0 ? 0 : e.ours)) best = f, e = x;
                if (best < 0) return;
                given.push_back({best, o}), ours += e.ours, theirs = std::max(theirs, e.theirs);
                if (ours > odds * theirs) return;
            }
        };
        // Our landing, from some days before it sails until the beachhead lives.
        for (auto& l : landings) if (l.live() && friends(n, l.nation) && (l.nation == n || l.phase >= Landing::Sails)) {
            if (l.phase == Landing::Gathers && hour < l.hour - kLead && !l.away && std::none_of(l.parts.begin(), l.parts.end(), [&](auto& p) { return p.is == Landing::Part::Boards; })) continue;
            if (l.phase == Landing::Ashore && !l.away && hour > l.begun + kStays && l.brings >= l.needs) continue;
            Standing o;
            o.what = Work::Landing, o.where = aboutLanding(l, 90), o.risk = Risk::Usual;
            charge(o, 1.1, 3);
            o.what = Work::Battle, o.risk = Risk::Usual;       // and one that stands off, for his
            charge(o, 0.6, 1);
        }
        // His: at sea, on a shore of ours or of a friend's; and what is being prepared against our own.
        const int own = seat(n);
        for (auto& l : landings) if (!his_ && l.live() && enemies(n, l.nation) && (l.foe == n || friends(n, l.foe) || l.away || (own >= 0 && ground->metres(own, l.place) < 1500e3))) {        // on whose shore ever, if it is not at the other end of the world
            bool seen = l.phase >= Landing::Storms;
            for (auto& p : l.parts) if (const navy::Voyage* v = sea.voyage(p.unit)) seen |= v->open() && (v->seen >> n & 1);
            const bool waits_ = !seen && (l.known >> n & 1) && l.foe == n && !l.away && hour > l.hour - 20 * 24;
            if (!seen && !waits_) continue;
            Standing o;
            o.what = Work::Battle, o.where = aboutLanding(l, waits_ ? 160 : 130), o.risk = l.foe == n && seen && !l.away ? Risk::Any : Risk::Usual;
            if (int(given.size()) * 2 <= int(mine.size())) charge(o, 2.0, seen ? 4 : 2, l.foe == n ? 1e18 : 1.4e6);          // for somebody else's shore no fleet leaves its own sea, and half of them stay for theirs
        }
        // What feeds the country.
        auto great_ = [&](int f) {                              // mostly of battleships, carriers and cruisers
            double heavy = 0, all = 0;
            for (auto& q : sea.squadrons) if (q.fleet == f && !q.ships.empty()) for (int k : q.ships) if (const auto& s = sea.ships[size_t(k)]; !s.gone()) all += s.tons, heavy += s.kind <= navy::Kind::Cruiser ? s.tons : 0;
            return heavy * 2 >= all;
        };
        if (!his_ && bleeds(n) >= kBleeds) for (auto& a : adviceAtSea(n)) if (!taken(a.fleet) && !great_(a.fleet) && std::find(mine.begin(), mine.end(), a.fleet) != mine.end() && (a.order.what == Work::Convoys || a.order.what == Work::Hunters || a.order.what == Work::Sweep)) given.push_back({a.fleet, a.order});
        // A fleet that must not be lost.
        double great = 0, left = 0, his = 0;
        for (auto& s : sea.ships) if (s.kind <= navy::Kind::Cruiser) { if (s.nation == n) great += s.tons, left += s.gone() ? 0 : s.tons; else if (enemies(n, s.nation) && !s.gone()) his += s.tons; }
        if (!his_ && great > 40000 && left < great * kHurt && left < his * kWeak) for (int f : mine) if (!taken(f)) {
            if (!great_(f)) continue;
            Standing o;
            o.what = Work::Threat, o.risk = Risk::Careful, given.push_back({f, o});
        }
        for (int f : mine) {
            const Standing* to = nullptr;
            for (auto& [k, o] : given) if (k == f) to = &o;
            const Standing& has = sea.fleets[size_t(f)].order;
            if (!to) { if (has.what != Work::None) sea.leave(f); continue; }
            if (has.what == to->what && has.risk == to->risk && (!to->where || (has.where && navy::apart(has.where.middle(), to->where.middle()) < 40000))) continue;       // as they were
            if (considerFleet(f, *to).ok) sea.assign(f, *to, false);
        }
    }
}

// ---- Aircraft --------------------------------------------------------------------------------------------------------------------
void Campaign::inTheAir() {
    for (int i : std::vector<int>(at_war_)) if (const auto n = uint8_t(i); n != player && !nations[n].fallen) {
        struct Command { int hq; int fighters = 0, bombers = 0, dive = 0; double x = 0, y = 0; int planes = 0; bool taken = false; };
        std::vector<Command> all;                               // whoever has groups directly below it
        for (auto& w : wings) if (w.nation == n && w.air >= 0 && w.planes > 0 && w.cell >= 0 && w.role != Role::Transport && w.role != Role::Recon) {
            auto k = std::find_if(all.begin(), all.end(), [&](auto& c) { return c.hq == w.air; });
            if (k == all.end()) all.push_back({w.air}), k = all.end() - 1;
            (w.role == Role::Fighter ? k->fighters : w.role == Role::Dive ? k->dive : k->bombers) += w.ready, k->x += double(ground->mapX(w.cell)) * w.ready, k->y += double(ground->mapY(w.cell)) * w.ready, k->planes += w.ready;
        }
        if (all.empty()) continue;
        for (auto& c : all) if (c.planes) c.x /= c.planes, c.y /= c.planes;
        std::vector<std::pair<int, AirOrder>> given;
        // So many aircraft of a kind, the nearest commands first, for one work at one place.
        auto charge = [&](Sortie what, int cell, int reach, int need, bool fighters) {
            while (need > 0) {
                Command* best = nullptr;
                double far = 1e18;
                for (auto& c : all) if (!c.taken && (fighters ? c.fighters > c.planes / 2 : c.fighters <= c.planes / 2) && c.planes >= 5) if (const double d = std::hypot(c.x - ground->mapX(cell), c.y - ground->mapY(cell)); d < far && d < 900e3) {
                    AirOrder o;
                    o.what = what, o.cell = cell, o.reach = int16_t(reach);
                    far = d, best = &c;
                }
                if (!best) return;
                AirOrder o;
                o.what = what, o.cell = cell, o.reach = int16_t(reach), best->taken = true, given.push_back({best->hq, o}), need -= best->planes;
            }
        };
        // Home in danger: bombs on its towns in the last days, or a landing against it that is known. As many fighters as he has bombers that reach, and never all.
        int fighters = 0, theirs = 0, raids_ = 0;
        const int home_ = seat(n);
        for (auto& c : all) fighters += c.fighters;
        for (size_t k = bombings.size(); k-- > 0 && hour - bombings[k].hour < kRaids;) raids_ += bombings[k].on == n && law[size_t(bombings[k].cell)] == n;
        int about = -1;
        const bool comes = comesOver(n, &about) > 0 && about >= 0 && law[size_t(about)] == n;
        if (home_ >= 0 && (raids_ >= 2 || comes)) {
            const int at_ = comes ? about : [&] { std::array<double, 2> s{}; double w = 0; for (size_t k = bombings.size(); k-- > 0 && hour - bombings[k].hour < kRaids;) if (bombings[k].on == n) s[0] += ground->x(bombings[k].cell), s[1] += ground->y(bombings[k].cell), ++w; return int(s[1] / w) * ground->w + int(s[0] / w); }();
            for (auto& w : wings) if (enemies(n, w.nation) && (w.role == Role::Bomber || w.role == Role::Dive) && ground->metres(w.cell, at_) < w.reach * 1100.0) theirs += w.ready;
            charge(Sortie::Home, at_, 200, std::min(theirs, fighters * 6 / 10), true);
        }
        // Our own landing: first the airfields round it, or the ships if there are any; from the hour itself the men on the beach. A shore that is worth it and lacks nothing but the sky gets it fought for.
        for (auto& l : landings) if (l.live() && l.nation == n && !l.surprise) {
            if (l.phase == Landing::Gathers && hour < l.hour - 2 * kLead && !l.away) continue;
            if (l.phase == Landing::Ashore && !l.away && hour > l.begun + kStays) continue;
            charge(Sortie::Superiority, l.place, 90, 260, true);
            charge(l.away || l.phase >= Landing::Storms ? Sortie::Support : Sortie::Airfields, l.place, l.phase >= Landing::Storms ? 60 : 180, 300, false);
        }
        for (auto& w : wishes) if (w.nation == n && w.sum < command::Landing::kGoes && w.clear >= command::Landing::kGoes - 60 && std::none_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == n && (r.begun >= 0 || r.hour < hour + 14 * 24); })) {
            charge(Sortie::Airfields, w.place, 160, 700, false), charge(Sortie::Superiority, w.place, 120, 500, true);
        }
        // His: ships and beaches.
        for (auto& l : landings) if (l.live() && enemies(n, l.nation) && (l.phase == Landing::Sails || l.phase >= Landing::Storms)) {
            bool seen = l.phase >= Landing::Storms;
            for (auto& p : l.parts) if (const navy::Voyage* v = sea.voyage(p.unit)) seen |= v->open() && (v->seen >> n & 1);
            if (seen) charge(Sortie::Ports, l.place, 160, l.foe == n ? 400 : 160, false), charge(Sortie::Superiority, l.place, 90, 160, true);
        }
        // Where the army attacks.
        for (auto& r : resolves) if (r.nation == n && r.place >= 0 && r.begun >= 0 && hour < r.begun + 14 * 24) {
            int cell = r.place;
            for (auto& q : hqs) if (q.nation == n && q.level == 2 && q.stance == Stance::Attack && q.cell >= 0 && ground->apart(q.cell, cell) < 20 && !under_[size_t(&q - hqs.data())].empty()) { cell = q.cell; break; }
            int bombers = 0;
            for (auto& c : all) bombers += c.bombers + c.dive;
            charge(Sortie::Support, cell, 110, bombers / 3, false);
        }
        for (auto& c : all) {
            const AirHq& q = airHqs[size_t(c.hq)];
            const AirOrder* to = nullptr;
            for (auto& [k, o] : given) if (k == c.hq) to = &o;
            if (!to) { if (q.held) chargeAir(c.hq, {}); continue; }
            if (q.held && q.order.what == to->what && q.order.cell >= 0 && ground->apart(q.order.cell, to->cell) <= 6) continue;
            chargeAir(c.hq, *to);
        }
    }
}
}  // namespace campaign
