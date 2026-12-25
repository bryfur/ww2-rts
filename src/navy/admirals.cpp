// What the navies do beyond Europe's chart: forces with one order each, by reasons and never by a date. Once a day a staff looks at what its government has decided, where its armies want to land, what the enemy has and where, and how far
// its own ships can go; it takes the best of what is worth its price. By the hour a force is a way and a clock. Every four hours it is asked who has come near to whom. docs/oceans.md. Shares and sizes are ours.
#include "navy.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace navy {
using map::ball::Dir;
namespace {
constexpr double kDeck = 200, kShore = 450, kEye = 25;          // sea miles at which a carrier's aircraft strike, those of the shore, and at which ships see each other by day
constexpr int kStay = 14 * 24;                                  // hours a force stays where it is wanted, before it is asked again
constexpr double kShoreShare = 0.3;                             // of a country's aircraft out there, those that are of use over the sea
constexpr double kLeash = 3000;                                 // sea miles from its base at which a battle fleet still fights
constexpr int kVenture = 6 * 24;                                // hours a navy takes from one great venture against his forces to the next
constexpr int kSteam = 48;                                      // hours before the first shot by which a force that is to open a war wants to be there, for weather and errors
}  // namespace

int Navy::holds(const Shore& s, int port) const { return s.afar && size_t(port) < s.afar->holds.size() && s.afar->holds[size_t(port)] ? s.afar->holds[size_t(port)] : book->ports[size_t(port)].power; }
const Force* Navy::force(int squadron) const { for (auto& f : ocean.forces) if (std::find(f.squadrons.begin(), f.squadrons.end(), squadron) != f.squadrons.end()) return &f; return nullptr; }
Dir Navy::whereabouts(const Force& f, double second, Dir* ahead) const {
    if (f.phase == Force::There || f.by.empty()) { const Dir d = book->net.points[size_t(f.place)].at; if (ahead) *ahead = d; return d; }
    Net::Way w;
    w.by = f.by;
    for (size_t i = 0; i + 1 < w.by.size(); ++i) w.miles += book->net.link(w.by[i], w.by[i + 1])->miles;
    // Whoever goes for ships in their harbour lets the aircraft go two hundred miles off.
    const double end = f.mark >= 0 && f.phase == Force::Out ? std::max(0.0, w.miles - kDeck) : w.miles;
    return book->net.along(w, end * std::clamp((hour - f.since + second / 3600) / std::max(1, f.until - f.since), 0.0, 1.0), ahead);
}
// Aircraft of the shore that can be over that place: a country's own are shared out over its harbours, most where the enemy is near. Worked out once a day.
int Navy::shoreAir(const Shore& s, uint8_t nation, Dir at) const {
    if (!book->shoreAir[nation]) return 0;
    auto& all = bases_[nation];
    if (all.day != hour / 24) {
        all = {hour / 24, 0, {}};
        for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0 && o.size) if (const uint8_t h = uint8_t(holds(s, int(p))); h == nation || s.allied(nation, h)) {
            double foe = 1e9;
            for (size_t e = 0; e < book->ports.size(); ++e) if (book->ports[e].station && book->ports[e].point >= 0 && s.enemies(nation, uint8_t(holds(s, int(e))))) foe = std::min(foe, double(book->net.straight(o.point, book->ports[e].point)));
            const double w = (1 + o.size) / (1 + foe / 500);
            all.sum += w, all.list.push_back({o.point, w});
        }
    }
    double here = 0;
    for (auto& [point, w] : all.list) if (seaMiles(book->net.points[size_t(point)].at, at) < kShore) here += w;
    return all.sum > 0 ? int(book->shoreAir[nation] * kShoreShare * std::min(1.0, 3 * here / all.sum)) : 0;      // they come together where they are wanted, by a third of all at most
}
// Of all that are at war with him.
int Navy::foesAir(const Shore& s, uint8_t nation, Dir at) const { int n = 0; for (int o = 1; o < kNations; ++o) if (book->shoreAir[size_t(o)] && s.enemies(nation, uint8_t(o))) n += shoreAir(s, uint8_t(o), at); return n; }
bool Navy::able(const Squadron& q) const {
    if (q.ships.empty() || q.station < 0 || q.back >= 0 || q.nextIn >= 0 || q.task.order != Order::Stay || !fit(q) || book->ports[size_t(q.station)].point < 0 || hour < q.rest) return false;
    for (int i : q.ships) if (const Ship& a = ships[size_t(i)]; a.fit() && (a.hull < 750 || a.engine < 750)) return false;
    return true;
}
double Navy::reach(const Squadron& q) const { return miles(q) * double(book->admiralty(q.nation, hour / 24).oilers) / 100 * 0.9; }

// So many squadrons put to sea together. sails: not before that hour.
Force* Navy::send(const Shore& s, uint8_t nation, Charge what, const std::vector<int>& list, int place, int mark, int stays, int lands) {
    if (list.empty()) return nullptr;
    const int base = squadrons[size_t(list[0])].station;
    Force f;
    const auto w = book->net.way(book->ports[size_t(base)].point, place, shutOut(&s, nation));
    if (!w) return nullptr;
    int fast = 99;
    for (int k : list) fast = std::min(fast, knots(squadrons[size_t(k)], false));
    fast = std::max(9, fast + (what == Charge::Battle || what == Charge::Landing ? 3 : 0));
    f.id = ++ocean.ids, f.nation = nation, f.what = what, f.base = int16_t(base), f.place = int16_t(place), f.mark = int16_t(mark), f.since = hour, f.until = std::max(hour + 1, hour + w.takes(fast)), f.stays = stays, f.lands = int16_t(lands), f.by = w.by;
    for (int k : list) f.squadrons.push_back(k), squadrons[size_t(k)].station = base;
    ocean.forces.push_back(std::move(f));
    return &ocean.forces.back();
}
void Navy::turnHome(const Shore& s, Force& f) {
    if (f.phase == Force::Back) return;
    // The nearest harbour of a friend where it can be fuelled and mended; its own first.
    const Dir at = whereabouts(f, 0);
    const int from = f.phase == Force::There ? f.place : book->net.nearest(at, false);
    int best = -1;
    double least = 1e18;
    Net::Way way;
    for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0 && o.size >= 2 && s.lets(f.nation, uint8_t(holds(s, int(p))))) if (const auto w = book->net.way(from, o.point, shutOut(&s, f.nation)))
        if (const double v = (w.miles + 300) * (int(p) == f.base ? 0.6 : o.size >= 4 ? 1.0 : 1.3) * (1 + foesAir(s, f.nation, book->net.points[size_t(o.point)].at) / 60.0); v < least) least = v, best = int(p), way = w;
    if (best < 0) { best = f.base; if (!(way = book->net.way(from, book->ports[size_t(best)].point))) return; }
    int fast = 99;
    for (int k : f.squadrons) if (fit(squadrons[size_t(k)])) fast = std::min(fast, std::max(8, knots(squadrons[size_t(k)], false)));
    f.phase = Force::Back, f.place = int16_t(from), f.base = int16_t(best), f.since = hour, f.until = hour + std::max(1, way.takes(std::min(fast, 30))), f.by = way.by, f.mark = -1;
}

void Navy::burn(uint8_t nation, const std::vector<int32_t>& list, double miles_) {
    const double less = 100.0 / std::max<int>(50, book->admiralty(nation, hour / 24).oilers);
    double tons = 0;
    for (int k : list) for (int i : squadrons[size_t(k)].ships) if (ships[size_t(i)].fit()) { Ship& a = ships[size_t(i)]; a.miles = std::max(0, a.miles - int(miles_ * less)), tons += 0.0023 * std::pow(double(a.tons), 0.53) * miles_; }       // tons for a mile: a battleship 0.6, a cruiser 0.3, a destroyer 0.13
    ocean.burnt[nation] += int32_t(tons);
}

void Navy::oceans(const Shore& s) {
    if (!s.afar || !book->net) return;
    if (ocean.lanes.size() != book->sealanes.size()) ocean.lanes.resize(book->sealanes.size());
    // Since when who is at war with whom; what was there when the war of this file began is old.
    if (!ocean.open || hour % 24 == 0 || std::any_of(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.mark >= 0 && hour >= f.until - 1; })) {
        std::vector<uint8_t> who;
        for (auto& q : squadrons) if (q.station >= 0 && !q.ships.empty() && std::find(who.begin(), who.end(), q.nation) == who.end()) who.push_back(q.nation);
        for (size_t i = 0; i < who.size(); ++i) for (size_t j = i + 1; j < who.size(); ++j) {
            const uint8_t a = std::min(who[i], who[j]), b = std::max(who[i], who[j]);
            const auto w = std::find_if(ocean.wars.begin(), ocean.wars.end(), [&](auto& q) { return q.a == a && q.b == b; });
            if (s.enemies(a, b) && w == ocean.wars.end()) ocean.wars.push_back({a, b, ocean.open ? hour : hour - 1000}); else if (!s.enemies(a, b) && w != ocean.wars.end()) ocean.wars.erase(w);
        }
        ocean.open = true;
    }
    // Harbours at work, once a day.
    if (hour % 24 == 5) {
        for (size_t k = 0; k < squadrons.size(); ++k) if (Squadron& q = squadrons[k]; q.station >= 0 && q.back < 0 && !q.ships.empty() && !force(int(k))) {
            const int size = book->ports[size_t(q.station)].size;
            for (int i : q.ships) if (Ship& a = ships[size_t(i)]; a.fit()) {
                const Class& c = book->classes[size_t(a.type)];
                a.miles = std::min(c.range, a.miles + c.range / 3), a.shells = int16_t(std::min(1000, a.shells + 400)), a.small = int16_t(std::min(1000, a.small + 400)), a.torpedoes = int16_t(std::max<int>(a.torpedoes, c.torpedoes)), a.charges = 1000, a.flood = 0;
                const int step = (size >= 4 ? 10 : size == 3 ? 6 : 2) / (a.tons > 8000 ? 2 : 1);        // as in Europe's yards: a wrecked destroyer in some four months, a battleship in a year
                a.hull = int16_t(std::min(1000, a.hull + step)), a.engine = int16_t(std::min(1000, a.engine + step)), a.guns = int16_t(std::min(1000, a.guns + step));
            }
            // Whoever finds the enemy in his harbour goes, if he can; what cannot sail is lost with it.
            if (const int h = holds(s, q.station); h && s.enemies(q.nation, uint8_t(h))) {
                int to = -1, least = 1 << 30;
                for (size_t p = 0; p < book->ports.size(); ++p) if (book->ports[p].station && book->ports[p].point >= 0 && s.lets(q.nation, uint8_t(holds(s, int(p))))) if (const auto w = book->net.way(book->ports[size_t(q.station)].point, book->ports[p].point); w && w.miles < least) least = w.miles, to = int(p);
                if (to >= 0 && least < reach(q)) { Task t; t.order = Order::Move, t.port = to, q.task = t, q.why = int16_t(Why::BaseLost); }
                else for (int i : std::vector<int32_t>(q.ships)) if (!ships[size_t(i)].gone()) { const Dir d = book->net.points[size_t(book->ports[size_t(q.station)].point)].at; double x, y; map::ball::toChart(0, d, x, y); give(i, State::Scuttled, Cause::Scuttled, uint8_t(h), {int32_t(x), int32_t(y)}, 600, "scuttled at " + book->ports[size_t(q.station)].name); }
            }
        }
        for (auto& d : ocean.decks) if (const Ship& a = ships[size_t(d.ship)]; a.squadron >= 0 && !force(a.squadron)) d.planes = int16_t(std::min<int>(book->classes[size_t(a.type)].planes, d.planes + 6));
        std::erase_if(ocean.decks, [&](auto& d) { return ships[size_t(d.ship)].gone() || d.planes >= book->classes[size_t(ships[size_t(d.ship)].type)].planes; });
    }
    for (Force& f : ocean.forces) {
        std::erase_if(f.squadrons, [&](int k) { return squadrons[size_t(k)].ships.empty() || squadrons[size_t(k)].nation != f.nation || !fit(squadrons[size_t(k)]); });
        if (f.squadrons.empty() || hour < f.until) continue;
        double way = 0;
        for (size_t i = 0; i + 1 < f.by.size(); ++i) way += book->net.link(f.by[i], f.by[i + 1])->miles;
        if (f.phase == Force::Out) {
            // Before the first shot of a war it waits out of sight for the hour.
            if (f.mark >= 0) if (const uint8_t h = uint8_t(holds(s, f.mark)); !s.enemies(f.nation, h)) {
                int due = -1;
                for (auto& d : s.afar->dues) if (d.by == f.nation && d.on == h) due = d.hour;
                if (due >= hour - 24) { burn(f.nation, f.squadrons, f.by.size() > 1 ? way : 0), f.by = {f.place}, f.since = hour, f.until = std::max(hour + 1, due); continue; }
            }
            burn(f.nation, f.squadrons, way), f.phase = Force::There, f.since = hour, f.until = hour + f.stays;
            if (f.mark >= 0) strikeAt(s, f);
        } else if (f.phase == Force::There) turnHome(s, f);
        else {
            burn(f.nation, f.squadrons, way);
            for (int k : f.squadrons) { Squadron& q = squadrons[size_t(k)]; q.station = q.home = f.base, q.rest = hour + 72; for (int i : q.ships) ships[size_t(i)].home = f.base; }
            f.squadrons.clear();
        }
    }
    std::erase_if(ocean.forces, [](const Force& f) { return f.squadrons.empty(); });
    if (hour % 4 == 2) encounters(s);
    if (hour % 24 == 6) prowlers(s), admirals(s);
}

// Aircraft against ships in their harbour, once there.
void Navy::strikeAt(const Shore& s, Force& f) {
    const int port = f.mark;
    f.mark = -1;
    const int h = holds(s, port);
    if (!h || !s.enemies(f.nation, uint8_t(h))) return turnHome(s, f);          // the war has not come, or he has gone
    std::vector<int> there;
    for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.station == port && q.back < 0 && s.enemies(f.nation, q.nation) && !force(int(k)) && fit(q)) there.push_back(int(k));
    const Dir at = book->net.points[size_t(book->ports[size_t(port)].point)].at;
    bool fresh = false;                                         // whether that war is younger than a day and a half
    for (int k : there) for (auto& w : ocean.wars) fresh |= ((w.a == f.nation && w.b == squadrons[size_t(k)].nation) || (w.b == f.nation && w.a == squadrons[size_t(k)].nation)) && w.hour >= hour - 36;
    if (there.empty()) { double x, y; map::ball::toChart(0, at, x, y); tell(600, {int32_t(x), int32_t(y)}, f.nation, uint8_t(h), 1, "Our aircraft find no ships at " + book->ports[size_t(port)].name, f.squadrons[0], -1, true); return turnHome(s, f); }
    battle(s, f.squadrons, there, at, true, fresh, 0, shoreAir(s, squadrons[size_t(there[0])].nation, at), false);
    turnHome(s, f);
}

void Navy::encounters(const Shore& s) {
    for (size_t a = 0; a < ocean.forces.size(); ++a) for (size_t b = a + 1; b < ocean.forces.size(); ++b) {
        Force &f = ocean.forces[a], &g = ocean.forces[b];
        if (f.squadrons.empty() || g.squadrons.empty() || !s.enemies(f.nation, g.nation) || (f.fought >= 0 && hour - f.fought < 20) || (g.fought >= 0 && hour - g.fought < 20)) continue;       // a day to find each other again
        const Dir x = whereabouts(f, 1800), y = whereabouts(g, 1800);
        const double far = seaMiles(x, y);
        if (far > kShore) continue;
        auto boats = [&](const Force& q) { return squadrons[size_t(q.squadrons[0])].kind == Kind::Submarine; };
        if (boats(f) && boats(g)) continue;
        if (boats(f) || boats(g)) {                             // she waits where they have to pass
            Force &u = boats(f) ? f : g, &o = boats(f) ? g : f;
            if (far < 60) lurk(s, u, o, whereabouts(o, 1800));
            continue;
        }
        auto decks = [&](const Force& q) { int n = 0; for (int k : q.squadrons) for (int i : squadrons[size_t(k)].ships) n += planes(i); return n; };
        const int da = decks(f), db = decks(g), sa = shoreAir(s, f.nation, y), sb = shoreAir(s, g.nation, x);
        // How likely one of them finds the other in these four hours: aircraft look far, ships as far as the eye.
        double find = far < kEye ? 0.45 : far < 90 ? 0.05 : 0;
        for (const int n : {da, db}) if (n > 8 && far < kDeck) find = 1 - (1 - find) * (1 - std::min(0.35, 0.08 + n / 900.0));
        for (const int n : {sa, sb}) if (n > 10) find = 1 - (1 - find) * (1 - std::min(0.18, 0.02 + n / 1200.0));
        if (chance(f.id, 220, g.id) > find) continue;
        const bool reach_ = far < kDeck || far < kEye;
        const int result = battle(s, f.squadrons, g.squadrons, y, false, false, sa, sb, reach_);
        f.fought = g.fought = hour, f.seen.add(g.nation), g.seen.add(f.nation);
        auto lost = [&](Force& q) { double ok = 0, all = 0; for (int k : q.squadrons) for (int i : squadrons[size_t(k)].ships) { const Ship* w = &ships[size_t(i)]; for (auto& [n, z] : after_) if (n == i) w = &z; all += w->tons, ok += w->gone() ? 0 : w->tons * w->hull / 1000.0; } return 1 - ok / std::max(1.0, all); };
        if (result < 0 || lost(f) > 0.3) { if (f.lands >= 0 && result < 0) ocean.failed.push_back({f.nation, f.lands}); turnHome(s, f); }
        if (result > 0 || lost(g) > 0.3) { if (g.lands >= 0 && result > 0) ocean.failed.push_back({g.nation, g.lands}); turnHome(s, g); }
    }
}
// Submarines at a place where warships pass.
void Navy::lurk(const Shore& s, Force& u, Force& o, Dir at) {
    int boats = 0;
    for (int k : u.squadrons) boats += fit(squadrons[size_t(k)]);
    const auto& mine = book->admiralty(u.nation, hour / 24);
    if (chance(u.id, 221, o.id) > 0.012 * boats * mine.boats / 100) return;
    std::vector<int> targets;
    for (int k : o.squadrons) for (int i : squadrons[size_t(k)].ships) if (ships[size_t(i)].fit() && ships[size_t(i)].tons > 3000) targets.push_back(i);
    if (targets.empty()) return;
    const int i = targets[size_t(chance(u.id, 222, o.id) * float(targets.size())) % targets.size()];
    const int hits = 1 + (chance(u.id, 223, o.id) < 0.45f) + (chance(u.id, 224, o.id) < 0.2f);
    torpedo(s, u.nation, i, hits, at);
}

// What boats and raiders take on the ways of trade, and what becomes of them there. Once a day.
void Navy::prowlers(const Shore& s) {
    for (size_t l = 0; l < book->sealanes.size(); ++l) {
        const Book::Lane& lane = book->sealanes[l];
        LaneState& now = ocean.lanes[l];
        // Shut: at one end stands an enemy's blockade, or the harbour is his.
        int open = 1000;
        for (int16_t end : {lane.way.by.front(), lane.way.by.back()}) {
            for (size_t p = 0; p < book->ports.size(); ++p) if (book->ports[p].point == end && s.enemies(lane.nation, uint8_t(holds(s, int(p))))) open = 0;
            for (auto& f : ocean.forces) if (f.what == Charge::Blockade && f.phase == Force::There && f.place == end && s.enemies(f.nation, lane.nation)) open = std::min(open, 150);
        }
        now.open = int16_t(open);
        if (!open) continue;
        double guards = 0;
        for (auto& f : ocean.forces) if (f.what == Charge::Convoys && f.phase == Force::There && s.allied(f.nation, lane.nation) && std::find(lane.way.by.begin(), lane.way.by.end(), f.place) != lane.way.by.end()) for (int k : f.squadrons) guards += fit(squadrons[size_t(k)]) * book->admiralty(f.nation, hour / 24).guards / 400.0;
        for (Force& f : ocean.forces) if (f.what == Charge::Raid && f.phase == Force::There && s.enemies(f.nation, lane.nation) && std::find(lane.way.by.begin(), lane.way.by.end(), f.place) != lane.way.by.end()) {
            const auto& m = book->admiralty(f.nation, hour / 24);
            for (int k : f.squadrons) for (int i : squadrons[size_t(k)].ships) if (ships[size_t(i)].fit() && ships[size_t(i)].torpedoes + ships[size_t(i)].shells > 0) {
                const bool boat = squadrons[size_t(k)].kind == Kind::Submarine;
                const double most = (boat ? 0.055 * m.boats / 100 : 0.10) * lane.ships * open / 1000.0 / (lane.ships + 40.0) / (1 + 0.5 * guards);
                const int key = int(l) * 512 + int(i % 512);
                if (chance(i, 230, key) < most) {
                    const uint8_t flag = lane.flags[size_t(chance(i, 231, key) * chance(i, 232, key) * float(lane.flags.size())) % lane.flags.size()];
                    if (!s.enemies(f.nation, flag) && !s.enemies(f.nation, lane.nation)) continue;
                    const int tons = (lane.cargo.starts_with("oil") ? 6000 : 3000) + int(chance(i, 233, key) * 4000);
                    losses.push_back({hour, flag, f.nation, Kind::Merchant, tons, -2, uint8_t(boat ? Cause::Torpedo : Cause::Guns)}), ++now.sunk, now.tons += tons, ++f.merchants;
                }
                if (boat && chance(i, 234, key) < 0.0006 + 0.0025 * guards / (1 + guards)) {
                    double x, y;
                    map::ball::toChart(0, whereabouts(f, 0), x, y);
                    give(i, State::Sunk, Cause::Charges, 0, {int32_t(x), int32_t(y)}, 1200, "lost " + placeAbroad(whereabouts(f, 0)));
                    tell(1200, {int32_t(x), int32_t(y)}, f.nation, 0, 1, ships[size_t(i)].name + " does not answer any more", k, i, true);
                }
            }
        }
    }
}

// The staffs.
void Navy::admirals(const Shore& s) {
    const auto& net = book->net;
    std::vector<uint8_t> all;                                   // who has ships out there
    std::vector<uint8_t> taken(squadrons.size());
    for (auto& f : ocean.forces) for (int k : f.squadrons) taken[size_t(k)] = 1;
    std::vector<std::vector<int>> idle(kNations);
    for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.station >= 0 && !q.ships.empty()) {
        if (std::find(all.begin(), all.end(), q.nation) == all.end()) all.push_back(q.nation);
        if (!taken[k] && !q.held && able(q)) idle[q.nation].push_back(int(k));
    }
    std::sort(all.begin(), all.end());
    auto pointOf = [&](int port) { return int(book->ports[size_t(port)].point); };
    auto tons = [&](const std::vector<int32_t>& list) { double v = 0; for (int k : list) for (int i : squadrons[size_t(k)].ships) if (ships[size_t(i)].fit()) v += ships[size_t(i)].tons; return v; };
    auto power = [&](const std::vector<int32_t>& list) { double v = 0; for (int k : list) { v += strength(squadrons[size_t(k)]); for (int i : squadrons[size_t(k)].ships) v += planes(i) * 6; } return v; };
    // Enemies who lie within so many miles of a point, or are on their way there and have been seen.
    auto against = [&](uint8_t n, int point, double miles_) {
        double v = 0;
        for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.station >= 0 && q.back < 0 && !taken[k] && !q.ships.empty() && s.enemies(n, q.nation) && q.kind != Kind::Submarine && book->ports[size_t(q.station)].point >= 0) if (net.straight(pointOf(q.station), point) < miles_) v += power({int32_t(k)});
        for (auto& f : ocean.forces) if (s.enemies(n, f.nation) && squadrons[size_t(f.squadrons[0])].kind != Kind::Submarine && (f.seen.has(n) || chance(f.id, 240, n) < 0.3f) && seaMiles(whereabouts(f, 0), net.points[size_t(point)].at) < miles_) v += power(f.squadrons);
        return v;
    };
    auto way = [&](uint8_t n, int k, int point) { return net.way(pointOf(squadrons[size_t(k)].station), point, shutOut(&s, n)).miles; };
    // The nearest that can go there and back, of these kinds, until they are strong enough. All of one base: they sail together.
    auto gather = [&](uint8_t n, int point, double need, bool heavy, bool carriers, int most) {
        std::vector<int32_t> best;
        double bestScore = 0;
        bool haven = false;
        for (size_t p = 0; p < book->ports.size() && !haven; ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0 && o.size >= 3 && s.lets(n, uint8_t(holds(s, int(p)))) && net.straight(o.point, point) < 700) haven = foesAir(s, n, net.points[size_t(o.point)].at) < 40;
        std::vector<int> bases;
        for (int k : idle[n]) if (std::find(bases.begin(), bases.end(), squadrons[size_t(k)].station) == bases.end()) bases.push_back(squadrons[size_t(k)].station);
        for (int base : bases) {
            const auto w = net.way(pointOf(base), point, shutOut(&s, n));
            if (!w && pointOf(base) != point) continue;
            // Without a harbour near it that the enemy's aircraft leave alone nobody keeps great ships four thousand miles from home.
            const bool great = w.miles < kLeash || haven;
            std::vector<int32_t> list;
            double v = 0;
            for (int round = 0; round < 2; ++round) for (int k : idle[n]) {
                const Squadron& q = squadrons[size_t(k)];
                if (q.station != base || q.kind == Kind::Submarine || q.kind > Kind::TorpedoBoat || int(list.size()) >= most || (round == 0) != (q.kind == Kind::Destroyer || q.kind == Kind::Cruiser)) continue;
                if ((q.kind <= Kind::Carrier && !great) || (q.kind == Kind::Battleship && !heavy) || (q.kind == Kind::Carrier && !carriers) || reach(q) < w.miles * 2 + 600) continue;
                if (v >= need && list.size() >= 2) break;
                int same = 0;
                for (int o : list) same += squadrons[size_t(o)].kind == q.kind;
                if (q.kind == Kind::Destroyer && same >= 4) continue;
                list.push_back(k), v += power({k});
            }
            if (list.empty()) continue;
            const double score = std::min(1.0, v / std::max(1.0, need)) / (1 + w.miles / 2500.0);
            if (score > bestScore) bestScore = score, best = std::move(list);
        }
        return best;
    };
    auto off = [&](uint8_t n, const std::vector<int32_t>& list) { for (int k : list) std::erase(idle[n], k), taken[size_t(k)] = 1; };
    for (uint8_t n : all) {
        const auto& how = book->admiralty(n, hour / 24);
        if (idle[n].empty()) continue;
        // ---- The enemy's ships in his harbour, by aircraft: when a war has been decided on and nobody expects it, or later, when it still pays.
        {
            std::vector<int32_t> decks;
            int flying = 0;
            for (int k : idle[n]) if (squadrons[size_t(k)].kind == Kind::Carrier) { int p = 0; for (int i : squadrons[size_t(k)].ships) p += planes(i); if (p > 12) decks.push_back(k); }
            const bool busy = std::count_if(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.nation == n && f.mark >= 0; }) >= 2;
            // Carriers that lie by ones and twos come together first, in the harbour where most of them are, as soon as a war has been resolved on.
            if (const bool plans = std::any_of(s.afar->dues.begin(), s.afar->dues.end(), [&](auto& d) { return d.by == n; }); plans && decks.size() > 1) {
                std::map<int, int> at;
                for (int k : decks) at[squadrons[size_t(k)].station] += book->ports[size_t(squadrons[size_t(k)].station)].size >= 4;
                const auto most = std::max_element(at.begin(), at.end(), [](auto& a, auto& b) { return a.second < b.second; });
                for (int k : std::vector<int32_t>(decks)) if (Squadron& q = squadrons[size_t(k)]; q.station != most->first && way(n, k, pointOf(most->first)) < 1500) q.task.order = Order::Move, q.task.port = most->first, q.why = int16_t(Why::Plan), std::erase(decks, k), off(n, {k});
            }
            double top = 0;
            int mark = -1, when = 0;
            std::vector<int32_t> go;
            if (!decks.empty() && !busy) for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0) {
                const uint8_t h = uint8_t(holds(s, int(p)));
                int due = -1;
                for (auto& d : s.afar->dues) if (d.by == n && d.on == h && (due < 0 || d.hour < due)) due = d.hour;
                const bool war = s.enemies(n, h);
                if (!h || (!war && due < 0) || (war && due < 0 && hour % (24 * 7) != 6)) continue;           // once the war is on the question is put once a week
                double there = 0;                               // tons that are worth it
                for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.station == int(p) && q.back < 0 && !taken[k] && q.kind <= Kind::Cruiser && (q.nation == h || s.allied(q.nation, h))) there += tons({int32_t(k)});
                if (there < 20000) continue;
                if (std::any_of(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.nation == n && f.mark == int(p); })) continue;
                std::vector<int32_t> can;                       // those of one harbour, whichever has most of them
                flying = 0;
                int far = 0;
                for (int first : decks) {
                    std::vector<int32_t> some;
                    int fly = 0, m = 0;
                    for (int k : decks) if (squadrons[size_t(k)].station == squadrons[size_t(first)].station) if (m = way(n, k, o.point); m && reach(squadrons[size_t(k)]) > 2 * m + 600) { some.push_back(k); for (int i : squadrons[size_t(k)].ships) fly += planes(i); }
                    if (fly > flying) flying = fly, can = std::move(some), far = m;
                }
                if (can.empty()) continue;
                const int sails = due < 0 ? hour : due - far / 16 - kSteam;
                if (due >= 0 && hour > due) continue;
                const bool asleep = due >= 0 && hour + far / 16 <= due + 30;
                double his = shoreAir(s, h, net.points[size_t(o.point)].at);
                for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.kind == Kind::Carrier && !q.ships.empty() && q.station >= 0 && q.nation == h) for (int i : q.ships) his += planes(i) * (q.station == int(p) ? 1.0 : 0.3);
                const double hits = flying * 0.5 * (asleep ? 0.36 : 0.17) * how.airmen / 100, sinks = std::min(there * 0.8, hits * 5000);
                const double back = std::min(tons(can), his * 0.5 * 0.105 * book->admiralty(h, hour / 24).airmen / 100 * 2 * 5000 * (asleep ? 0.15 : 1)) + tons(can) * 0.02;       // what his aircraft would sink of ours
                const double score = sinks * how.daring / 100 - back * 1.6 - far * 6;      // the way costs oil, and ships that are missed elsewhere
                if (score > top) top = score, mark = int(p), when = sails, go = can;
            }
            if (mark >= 0 && top > (s.war(n) ? 50000 : 20000) && hour >= when) {
                // Whoever goes along: battleships that keep up, cruisers, destroyers with the oil for it.
                const int base = squadrons[size_t(go[0])].station, far = way(n, go[0], pointOf(mark));
                int big = 0, cruisers = 0, small = 0;
                for (int k : idle[n]) if (const Squadron& q = squadrons[size_t(k)]; q.station == base && reach(q) > 2 * far + 600 && knots(q, true) >= 26) { if (q.kind == Kind::Battleship && big < 2) ++big, go.push_back(k); else if (q.kind == Kind::Cruiser && cruisers < 2) ++cruisers, go.push_back(k); else if (q.kind == Kind::Destroyer && small < 3) ++small, go.push_back(k); }
                if (send(s, n, Charge::Battle, go, pointOf(mark), mark, 1, -1)) off(n, go);
            }
        }
        if (!s.war(n)) {
            // ---- In peace the fleet lies where the quarrel is: a great harbour nearest to him it has to fear, if he can be feared at all.
            if (hour % (24 * 7) != 6) continue;
            int foe = 0, most = 200;
            for (uint8_t o : all) if (o != n) if (const int a = s.afar->alarm(n, o); a > most) most = a, foe = o;
            if (!foe) continue;
            int his = -1, here = -1, to = -1;
            double least = 1e18;
            for (size_t p = 0; p < book->ports.size(); ++p) if (book->ports[p].station && book->ports[p].point >= 0 && book->ports[p].power == foe && (his < 0 || book->ports[p].size > book->ports[size_t(his)].size)) his = int(p);
            for (auto& f : fleets) if (f.nation == n && f.base >= 0 && book->ports[size_t(f.base)].station && book->ports[size_t(f.base)].size >= 4) here = f.base;
            if (his < 0 || here < 0) continue;
            for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0 && o.size >= 4 && holds(s, int(p)) == n) if (const double d = net.straight(o.point, pointOf(his)); d < least && d > 1200) least = d, to = int(p);
            if (to < 0) continue;
            for (int k : idle[n]) if (Squadron& q = squadrons[size_t(k)]; q.station != to && q.kind <= Kind::Destroyer && book->ports[size_t(q.station)].size >= 4 && net.straight(pointOf(q.station), pointOf(his)) > least + 500 && net.straight(pointOf(q.station), pointOf(to)) < 3000) { q.task.order = Order::Move, q.task.port = to, q.why = int16_t(Why::Enemy); }
            continue;
        }
        // ---- Landings of ours to be covered.
        for (auto& l : s.afar->lifts) if (l.by == n || (s.allied(n, l.by) && s.enemies(n, l.on))) {
            if (std::any_of(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.what == Charge::Landing && f.place == l.point && s.allied(n, f.nation) && f.phase != Force::Back; })) continue;
            const double his = against(n, l.point, 1100), need = 60 + his * 1.3;
            const auto list = gather(n, l.point, need, his > 150, his > 100 || shoreAir(s, l.on, net.points[size_t(l.point)].at) > 20, 10);
            if (list.empty() || power(list) * how.daring < his * 70) continue;
            if (send(s, n, Charge::Landing, list, l.point, -1, kStay, l.point)) off(n, list);
        }
        // ---- His, and his forces at sea of which something is known: to be met, if the odds are what this admiral wants.
        struct Goal { int point; double his; };
        std::vector<Goal> goals;
        for (auto& l : s.afar->lifts) if (s.enemies(n, l.by) && s.allied(n, l.on) && chance(l.point, 241, l.by) < 0.5f) goals.push_back({l.point, against(n, l.point, 300)});
        for (auto& f : ocean.forces) if (s.enemies(n, f.nation) && f.seen.has(n) && f.phase == Force::There && squadrons[size_t(f.squadrons[0])].kind != Kind::Submarine) goals.push_back({f.place, power(f.squadrons)});
        for (auto& f : ocean.forces) if (f.nation == n && f.what == Charge::Battle && f.mark < 0 && hour - f.since < kVenture && f.phase != Force::Back) goals.clear();
        for (auto& g : goals) {
            if (std::any_of(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.nation == n && f.place == g.point; })) continue;
            const auto list = gather(n, g.point, std::max(60.0, g.his * 1.2), true, true, 14);
            if (list.empty() || power(list) * how.daring < g.his * 100 * 1.05) continue;
            if (send(s, n, Charge::Battle, list, g.point, -1, 5 * 24, -1)) off(n, list);
            break;                                              // one such venture a day
        }
        // ---- Submarines: on the ways he lives by, else before his harbours. Two in three are out, or on their way.
        int out = 0, boats = 0;
        for (size_t k = 0; k < squadrons.size(); ++k) if (squadrons[k].nation == n && squadrons[k].kind == Kind::Submarine && !squadrons[k].ships.empty() && squadrons[k].station >= 0) ++boats, out += taken[k];
        for (int k : std::vector<int>(idle[n])) if (const Squadron& q = squadrons[size_t(k)]; q.kind == Kind::Submarine && out * 3 < boats * 2) {
            double top = 0;
            int to = -1;
            auto look = [&](int point, double worth) {
                const int m = way(n, k, point);
                if (point == pointOf(q.station) || !m || reach(q) < 2 * m + 1500) return;
                for (auto& f : ocean.forces) if (f.nation == n && f.place == point) worth /= 2;
                worth *= (0.7 + 0.6 * chance(k, 242, point)) / (1 + m / 3000.0);
                if (worth > top) top = worth, to = point;
            };
            for (auto& l : book->sealanes) if (s.enemies(n, l.nation)) for (int16_t p : l.way.by) look(p, l.ships);
            for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0 && o.size >= 4 && s.enemies(n, uint8_t(holds(s, int(p))))) look(o.point, 45);
            if (to >= 0 && send(s, n, Charge::Raid, {k}, to, -1, 30 * 24, -1)) off(n, {k}), ++out;
        }
        // ---- His coast shut, where he has nothing that could prevent it.
        for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& o = book->ports[p]; o.station && o.point >= 0 && s.enemies(n, uint8_t(holds(s, int(p))))) {
            if (std::any_of(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.what == Charge::Blockade && f.place == o.point; }) || against(n, o.point, 800) > 40) continue;
            int best = -1, least = 1200;
            for (int k : idle[n]) if (const Squadron& q = squadrons[size_t(k)]; (q.kind == Kind::Cruiser || q.kind == Kind::Destroyer || q.kind == Kind::TorpedoBoat)) if (const int m = way(n, k, o.point); m < least && reach(q) > 2 * m + 800) least = m, best = k;
            if (best >= 0 && send(s, n, Charge::Blockade, {best}, o.point, -1, 21 * 24, -1)) off(n, {best});
        }
        // ---- Our own ways guarded, where something has been sunk or his boats are at home.
        const bool hunted = std::any_of(ocean.forces.begin(), ocean.forces.end(), [&](auto& f) { return f.what == Charge::Raid && s.enemies(n, f.nation); });
        if (hunted) for (size_t l = 0; l < book->sealanes.size(); ++l) if (const auto& lane = book->sealanes[l]; lane.nation == n || s.allied(n, lane.nation)) {
            int has = 0;
            for (auto& f : ocean.forces) has += f.what == Charge::Convoys && std::find(lane.way.by.begin(), lane.way.by.end(), f.place) != lane.way.by.end();
            if (has * 40 >= lane.ships + ocean.lanes[l].sunk * 10 || chance(int(l), 243, n) * 100 > how.guards * 0.3) continue;
            int best = -1, least = 2500;
            const int16_t mid = lane.way.by[lane.way.by.size() / 2];
            for (int k : idle[n]) if (const Squadron& q = squadrons[size_t(k)]; q.kind == Kind::Destroyer || q.kind == Kind::Escort || q.kind == Kind::TorpedoBoat) if (const int m = way(n, k, mid); m < least && reach(q) > 2 * m + 600) least = m, best = k;
            if (best >= 0 && send(s, n, Charge::Convoys, {best}, mid, -1, 28 * 24, -1)) off(n, {best});
        }
    }
}
}  // namespace navy
