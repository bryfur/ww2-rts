// What ships, guns on the shore, mines and aircraft do to one another. A fight is worked out minute by minute within the hour that is laid
// out; its salvoes and hits are kept for whoever watches, and booked when the hour is over. docs/navy.md says where the numbers come from.
#include "tactics.hpp"
#include <cmath>

namespace navy {
void Navy::meetings(const Shore& s) {
    const int count = int(squadrons.size());
    std::vector<uint8_t> busy(size_t(count), 0);
    std::vector<Point> at(static_cast<size_t>(count));
    std::vector<int> field;                                     // who can meet anybody: nations at war, ships that can fight, on the map
    for (int k = 0; k < count; ++k) if (const Squadron& q = squadrons[size_t(k)]; s.war(q.nation) && q.station < 0 && fit(q) && !(q.port >= 0 && q.kind == Kind::Submarine)) { const Pose p = lead(k, 0); at[size_t(k)] = {int32_t(p.x), int32_t(p.y)}, field.push_back(k); }
    struct Contact { int second, a, b; };                       // b < 0: a battery, -1 - index
    std::vector<Contact> found;
    // Where each is, twelve times in the hour, worked out when it is asked for.
    std::vector<int32_t> page(size_t(count), -1);
    std::vector<std::array<Point, 12>> way;
    auto where = [&](int k, int step) {
        int32_t& p = page[size_t(k)];
        if (p < 0) { p = int32_t(way.size()), way.emplace_back(); for (int t = 0; t < 12; ++t) { const Pose x = lead(k, t * 300); way.back()[size_t(t)] = {int32_t(x.x), int32_t(x.y)}; } }
        return way[size_t(p)][size_t(step)];
    };
    const int opens = hour == s.first() ? s.firstMinute() * 60 : 0;           // nobody fires before the war begins
    for (int a : field) {
        const Squadron& q = squadrons[size_t(a)];
        if (q.kind == Kind::Submarine) continue;
        if (q.sea()) for (int b : field) if (b != a && std::abs(at[size_t(a)].x - at[size_t(b)].x) < 150000 && s.enemies(q.nation, squadrons[size_t(b)].nation) && squadrons[size_t(b)].kind != Kind::Submarine) {
            const Squadron& o = squadrons[size_t(b)];
            if (!q.sea() || (o.sea() && b < a) || apart(at[size_t(a)], at[size_t(b)]) > 150000) continue;
            if (!o.sea() && q.task.order != Order::Strike) continue;      // ships in harbour are left alone by whoever only passes
            for (int t = opens / 300 * 300; t <= 3300; t += 300) {
                const Point p = where(a, t / 300), r = where(b, t / 300);
                const double d = apart(p, r);
                if (d > 24000) continue;
                const double clear = std::min(sight(p, hour), 24000) * (dark(p, t) ? 0.25 : 1.0);
                if (d < clear * (!o.sea() ? 0.75 : 1.0)) { found.push_back({std::max(t, opens + 60), a, b}); break; }
            }
        }
        if (q.sea()) for (size_t b = 0; b < batteries.size(); ++b) if (const Battery& w = batteries[b]; !w.given && w.left > 60 && w.shells > 0 && s.enemies(q.nation, w.nation) && apart(at[size_t(a)], w.at) < 100000)
            for (int t = opens / 300 * 300; t <= 3300; t += 300) if (const Point p = where(a, t / 300); apart(p, w.at) < std::min(Tactics::reach(w), double(sight(p, hour))) && !dark(p, t)) { found.push_back({std::max(t, opens + 60), a, -1 - int(b)}); break; }
    }
    std::stable_sort(found.begin(), found.end(), [](const Contact& a, const Contact& b) { return a.second < b.second; });
    for (const Contact& c : found) {
        if (busy[size_t(c.a)] || (c.b >= 0 && busy[size_t(c.b)])) continue;
        Tactics t{*this, s, {}, {}, {}, 0, 0, false};
        auto enter = [&](int k, int side) {
            const Squadron& q = squadrons[size_t(k)];
            Tactics::Party p;
            p.squadron = k, p.side = side, p.still = !q.sea(), p.knots = q.knots;
            t.all.push_back(p), busy[size_t(k)] = 1;
        };
        enter(c.a, 0);
        if (c.b >= 0) enter(c.b, 1);
        const Pose x = lead(c.a, c.second);
        const Point here{int32_t(x.x), int32_t(x.y)};
        const uint8_t na = squadrons[size_t(c.a)].nation, nb = c.b >= 0 ? squadrons[size_t(c.b)].nation : batteries[size_t(-1 - c.b)].nation;
        // Whoever is within sight joins in; ships in a harbour only where the others have come for it.
        for (int k : field) if (!busy[size_t(k)] && squadrons[size_t(k)].kind != Kind::Submarine) {
            const Squadron& q = squadrons[size_t(k)];
            const Pose y = lead(k, c.second);
            const double d = std::hypot(y.x - x.x, y.y - x.y);
            if (d > (q.sea() ? 16000 : 13000)) continue;
            const bool with = s.allied(q.nation, na) && s.enemies(q.nation, nb), against = s.allied(q.nation, nb) && s.enemies(q.nation, na);
            if (with && q.sea()) enter(k, 0);
            else if (against && (q.sea() || (c.b >= 0 && !squadrons[size_t(c.b)].sea() && q.task.order != Order::Support))) enter(k, 1);
        }
        for (size_t b = 0; b < batteries.size(); ++b) if (const Battery& w = batteries[b]; !w.given && w.left > 60 && apart(w.at, here) < Tactics::reach(w) + 4000) {
            if (s.enemies(w.nation, na)) t.works.push_back(int(b)), t.side.push_back(1);
            else if (s.enemies(w.nation, nb) && s.allied(w.nation, na)) t.works.push_back(int(b)), t.side.push_back(0);
        }
        t.run(c.second);
    }
    // Submarines: a chance for each target that passes, and then the hunt.
    for (int a : field) if (const Squadron& u = squadrons[size_t(a)]; u.kind == Kind::Submarine && u.sea()) for (int b : field) {
        const Squadron& o = squadrons[size_t(b)];
        if (!o.sea() || std::abs(at[size_t(a)].x - at[size_t(b)].x) > 90000 || !s.enemies(u.nation, o.nation) || apart(at[size_t(a)], at[size_t(b)]) > 90000) continue;
        double near = 1e18; int when = 0;
        for (int t = 0; t < 12; ++t) if (const double d = apart(where(a, t), where(b, t)); d < near) near = d, when = t * 300 + 30;
        if (when < opens) continue;
        if (near > 9000) continue;
        const bool night = dark(at[size_t(a)], when);
        Tactics t{*this, s, {}, {}, {}, 0, 0, false};
        int boat = -1, asw = 0;
        for (int i : u.ships) if (ships[size_t(i)].fit() && !will(i).gone()) boat = i;
        if (boat < 0) continue;
        std::vector<int> targets;
        for (int i : o.ships) if (ships[size_t(i)].fit() && !will(i).gone()) targets.push_back(i), asw += book->classes[size_t(ships[size_t(i)].type)].asw;
        if (targets.empty()) continue;
        if (o.kind != Kind::Submarine && ships[size_t(targets[0])].tons > 500 && will(boat).torpedoes > 0 && near < 6000) {
            // To come within a kilometre or two of a warship at 15 knots needs luck. How much was set by the number of attacks and not by what they sank: naval-history.net tells of a
            // dozen by British submarines from September to December 1939, half of them at surface ships, and of the U-boats some twenty at warships.
            if (chance(a, 60, b) < 0.004 * (o.knots > 20 ? 0.5 : 1.2) * (night ? 1.3 : 1)) {
                const int mark = targets[size_t(chance(a, 61, b) * float(targets.size())) % targets.size()];
                const int spread = std::min<int>(will(boat).torpedoes, ships[size_t(mark)].tons > 5000 ? 4 : 2);
                will(boat).torpedoes = int16_t(will(boat).torpedoes - spread);
                const Pose y = this->at(mark, when), x = lead(a, when);
                const Point p{int32_t(y.x), int32_t(y.y)};
                const int hits = std::min(3, t.draw(spread * 0.06 * (o.knots > 20 ? 0.6 : 1.2) * std::pow(book->classes[size_t(ships[size_t(mark)].type)].length / 150.0, 2), a, 62, b));
                Salvo v;
                v.what = Salvo::Torpedo, v.second = int16_t(when), v.by = boat, v.at = mark, v.x = p, v.calibre = 533, v.shots = uint8_t(spread), v.hits = uint8_t(hits), v.flight = 900;
                salvoes.push_back(v);
                for (int h = 0; h < hits; ++h) t.hurt(mark, 800, 0, true, u.nation, Cause::Torpedo, p, std::min(3599, when + 90), 700 + h);
                if (!hits) tell(when, p, u.nation, o.nation, 0, ships[size_t(boat)].name + " attacks " + ships[size_t(mark)].name + " without success", a, boat, true);
                squadrons[size_t(a)].seen = hour;
                (void)x;
            }
        }
        // Hunters listen: a boat that has just fired is found by half of them.
        const double heard = std::min(0.6, asw * (o.task.order == Order::Hunt ? 0.022 : 0.008) * (squadrons[size_t(a)].seen == hour ? 6 : 1) * (near < 5000 ? 1 : 0.4) * double(craft[o.nation].finds) * double(o.task.order == Order::Hunt ? craft[o.nation].hunts : 1.0f));
        if (asw > 0 && chance(b, 63, a) < heard) {
            const Pose x = lead(a, when);
            const Point p{int32_t(x.x), int32_t(x.y)};
            const float luck = chance(b, 64, a);                // one attack in eighty sinks the boat, one in ten harms her. Set by the boats lost: 24 in ten months, 15 of them by ships alone (US Navy, Antisubmarine Warfare in World War II, chapter 1)
            Salvo v;
            v.what = Salvo::Charge, v.by = targets[0], v.at = boat, v.x = p, v.shots = 5, v.calibre = 0;
            for (int k = 0; k < 6; ++k) v.second = int16_t(std::min(3590, when + 120 + k * 90)), v.x = off(p, k, 150 + 60 * k), salvoes.push_back(v);
            if (luck < 0.012f * craft[o.nation].finds * (o.task.order == Order::Hunt ? craft[o.nation].hunts : 1.0f)) t.hurt(boat, 5000, 0, true, o.nation, Cause::Charges, p, std::min(3599, when + 300), 800);
            else if (luck < 0.10f) { Ship& x2 = will(boat); x2.hull = int16_t(std::max(100, x2.hull - 120 - int(chance(b, 65, a) * 350))), x2.engine = int16_t(std::max(200, x2.engine - int(chance(b, 66, a) * 400))); tell(when, p, u.nation, o.nation, 1, ships[size_t(boat)].name + " is damaged by depth charges " + place(p), a, boat, true); }
            if (auto& files = known[o.nation]; size_t(a) < files.size()) files[size_t(a)] = {hour, p, -1, 1, uint8_t(Kind::Submarine), 0};      // none yet in the first hour of its war
        }
    }
}

// Guns for the land war, and against works: from sea or from a berth, as Schleswig-Holstein began it.
void Navy::bombard(const Shore& s) {
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        if (q.task.order != Order::Support || !s.war(q.nation) || q.station >= 0) continue;
        if (std::any_of(clashes.begin(), clashes.end(), [&](const Clash& c) { return std::find(c.squadrons.begin(), c.squadrons.end(), k) != c.squadrons.end(); })) continue;
        // The army goes forward there, or it is the first morning: then with all they may spare, else a seventh of it to keep heads down.
        const bool pressed = hour == s.first() || std::any_of(s.needs.begin(), s.needs.end(), [&](const Need& n) { return n.nation == q.nation && n.worth >= 600 && apart(n.at, q.task.at) < 4000; });
        Tactics t{*this, s, {}, {}, {}, 0, 0, false};
        for (int i : q.ships) {
            if (!ships[size_t(i)].fit() || will(i).gone()) continue;
            Ship& a = will(i);
            const Class& c = book->classes[size_t(a.type)];
            for (int size = 0; size < 2; ++size) {
                const Guns& g = size ? c.second : c.guns;
                int16_t& store = size ? a.small : a.shells;
                if (g.number <= 0 || g.calibre < 75 || store < 60) continue;
                const Pose p = at(i, 1800);
                const double range = apart({int32_t(p.x), int32_t(p.y)}, q.task.at);
                if (range > g.range) continue;
                // A few aimed salvoes a gun and hour, not what the breech allows: 90 heavy and 407 medium shells are told of Westerplatte (Military Wiki, which does not
                // say clearly for how long; we take it for the first day). The medium ones from one side of the ship. By night a tenth, and the less the emptier the magazines [the shares are ours].
                const bool night = dark(q.task.at, 1800);
                const double each = (g.calibre > 200 ? 2.9 : size ? 4.8 : 7.0) * (night ? 0.1 : 1) * (pressed ? 1 : 0.15) * (0.3 + store * 0.0007) * (0.5 + chance(i, 70, size));
                const int shells = t.draw(g.number * each, i, 71, size);
                if (!shells) continue;
                store = int16_t(std::max(0, store - t.draw(1000.0 * shells / (g.number * magazine(g.calibre)), i, 72, size)));
                // The first morning begins when the war does; else in the quarters of an hour the army has asked for.
                const int start = hour == s.first() ? s.firstMinute() * 60 + 120 : int(chance(i, 73, hour / 3) * 1200), length = std::min(3540 - start, 1500 + int(chance(i, 74) * 900));
                if (length < 60) continue;
                const int volleys = std::max(1, shells / std::max(1, int(g.number) / 2));
                for (int v = 0; v < volleys; ++v) {
                    Salvo b;
                    b.second = int16_t(start + length * v / volleys + int(chance(i, 75, v * 2 + size) * 15)), b.by = i, b.at = -1, b.calibre = g.calibre, b.shots = uint8_t(std::min(250, std::max(1, shells / volleys))), b.flight = int16_t(std::min(900.0, range / 45));
                    b.x = off(q.task.at, chance(i, 76, v * 2 + size) * 2 * kPi, (60 + range * 0.02) * chance(i, 77, v * 2 + size));
                    salvoes.push_back(b);
                }
                falls.push_back({q.nation, q.task.at, g.calibre, shells, k, int16_t(start), int16_t(start + length)});
                for (size_t w = 0; w < batteries.size(); ++w) if (!batteries[w].given && s.enemies(q.nation, batteries[w].nation) && apart(batteries[w].at, q.task.at) < 500) {
                    Battery& b = stays(int(w));
                    b.left = int16_t(std::max(0, b.left - t.draw(shells * 1.6 * std::pow(shell(g.calibre) / 45, 0.6) / std::max<int>(1, b.guns.number), i, 78, size)));
                }
            }
        }
    }
}

void Navy::minefields(const Shore& s) {
    for (int k = 0; k < int(squadrons.size()); ++k) {
        Squadron& q = squadrons[size_t(k)];
        if (!q.sea() || q.run.empty()) continue;
        const bool sweeps = q.task.order == Order::Sweep || (q.task.order == Order::Hunt && q.kind == Kind::Minesweeper);
        for (size_t m = 0; m < mines.size(); ++m) {
            Mines& f = mines[m];
            if (f.left <= 0) continue;
            const double l = std::max(1.0, apart(f.a, f.b));
            if (sweeps && s.enemies(q.nation, f.nation) && apart(q.task.at, {(f.a.x + f.b.x) / 2, (f.a.y + f.b.y) / 2}) < q.task.reach + l) {
                // A field that is known is gone within a week or two. Ours.
                if (f.known.has(q.nation)) {
                    if (!f.magnetic || sweepable()) {
                        const int was = f.left;
                        f.left = int16_t(std::max(0, f.left - std::max(1, f.left * fit(q) / 700)));
                        if (charged(q)) fleets[size_t(q.fleet)].count.swept += was - f.left;
                    }
                }
                else if (chance(k, 80, int(m)) < 0.02f) f.known.add(q.nation), f.found = f.found < 0 ? hour : f.found;
            }
            if (f.known.has(q.nation) && chance(k, 81, int(m)) < 0.98f) continue;                 // goes round it, or through the gap
            // Does the way of this hour cross it?
            for (size_t i = 0; i + 1 < q.path.size(); ++i) {
                const Point a = q.path[i], b = q.path[i + 1];
                const double d = (double(b.x) - a.x) * (double(f.b.y) - f.a.y) - (double(b.y) - a.y) * (double(f.b.x) - f.a.x);
                if (std::fabs(d) < 1) continue;
                const double t = ((double(f.a.x) - a.x) * (double(f.b.y) - f.a.y) - (double(f.a.y) - a.y) * (double(f.b.x) - f.a.x)) / d, u = ((double(f.a.x) - a.x) * (double(b.y) - a.y) - (double(f.a.y) - a.y) * (double(b.x) - a.x)) / d;
                if (t < 0 || t > 1 || u < 0 || u > 1) continue;
                double way = t * apart(a, b);
                for (size_t j = 0; j < i; ++j) way += apart(q.path[j], q.path[j + 1]);
                if (way < q.run.front().way || way > q.run.back().way) continue;
                int second = 0;
                for (size_t j = 0; j + 1 < q.run.size(); ++j) if (way >= q.run[j].way && way <= q.run[j + 1].way) second = q.run[j].second;
                const Point here{int32_t(a.x + (double(b.x) - a.x) * t), int32_t(a.y + (double(b.y) - a.y) * t)};
                Tactics w{*this, s, {}, {}, {}, 0, 0, false};
                for (int o : q.ships) if (ships[size_t(o)].fit() && !will(o).gone()) {
                    const Class& c = book->classes[size_t(ships[size_t(o)].type)];
                    if (c.draught < 18 || q.kind == Kind::Submarine) continue;       // boats pass over them; submarines under them, mostly
                    if (chance(o, 82, int(m) * 100 + int(i)) > f.left * (c.beam + 3) / l) continue;
                    w.hurt(o, 900, 0, true, f.nation, Cause::Mine, here, second, int(m));
                    f.left = int16_t(std::max(0, f.left - 1)), f.known.add(q.nation), f.found = f.found < 0 ? hour : f.found;
                    if (f.magnetic && magnetic_ < 0) magnetic_ = hour;
                    break;                                      // the others stop
                }
            }
        }
    }
}

// Aircraft against ships that are known of. Who flies is the land war's to say (Shore::planes); what comes of it is worked out here.
void Navy::raids(const Shore& s) {
    if (hour == s.first()) return;                              // the first hour belongs to others
    for (const Planes& g : s.planes) {
        if (g.planes < 4 || g.nation >= known.size() || known[g.nation].empty()) continue;
        const auto& files = known[g.nation];
        int mark = -1;
        double best = 0;
        for (size_t k = 0; k < squadrons.size() && k < files.size(); ++k) {
            const Sight& f = files[k];
            const Squadron& q = squadrons[k];
            if (f.hour < 0 || !s.enemies(g.nation, q.nation) || q.ships.empty() || !fit(q) || q.station >= 0 || q.kind == Kind::Submarine) continue;
            const int age = hour - f.hour;
            if (age > ((f.flags & Sight::Port) ? 48 : 3)) continue;
            // A ship at her quay lies in a town. In September 1939 the Luftwaffe had orders to leave British ones alone there, and did.
            const uint8_t town = q.port >= 0 ? holder(s, book->ports[size_t(q.port)]) : q.nation;
            if ((f.flags & Sight::Port) && (!s.enemies(g.nation, town) || (!g.within && g.nation < shy.size() && shy[g.nation].has(town)))) continue;        // nor in a neutral's
            const double d = apart(g.at, f.at) / 1000;
            if (d > g.reach || (g.within && apart(g.about, f.at) > g.within)) continue;
            double value = 0;
            for (int i : q.ships) if (ships[size_t(i)].fit()) value += std::sqrt(double(ships[size_t(i)].tons));
            value *= 1.2 - d / g.reach;
            if (value > best) best = value, mark = int(k);
        }
        if (mark < 0 || dark(files[size_t(mark)].at, 1800) != g.night || sight(files[size_t(mark)].at, hour) < 8000) continue;
        const Squadron& q = squadrons[size_t(mark)];
        // A group that has ships within reach flies against them about once a day; more for a prize.
        if (chance(g.group, 90, mark) > (g.within ? 0.10 : 0.015 + 0.05 * std::min(1.2, best / 70))) continue;      // who is ordered to, on most days
        const int second = 300 + int(chance(g.group, 91) * 2700);
        const Pose where = lead(mark, second);
        const Point here{int32_t(where.x), int32_t(where.y)};
        if (apart(here, files[size_t(mark)].at) > 60000) continue;             // found the sea empty
        std::vector<int> targets;
        double flak = 0;
        for (int i : q.ships) if (ships[size_t(i)].fit() && !will(i).gone()) targets.push_back(i), flak += book->classes[size_t(ships[size_t(i)].type)].flak;
        // Others lying close by shoot as well, and are bombed as well.
        for (size_t k = 0; k < squadrons.size(); ++k) if (int(k) != mark && squadrons[k].nation == q.nation && squadrons[k].station < 0 && fit(squadrons[k])) if (const Pose o = lead(int(k), second); std::hypot(o.x - where.x, o.y - where.y) < 4000) for (int i : squadrons[k].ships) if (ships[size_t(i)].fit() && !will(i).gone() && targets.size() < 12) targets.push_back(i), flak += book->classes[size_t(ships[size_t(i)].type)].flak;
        if (targets.empty()) continue;
        std::stable_sort(targets.begin(), targets.end(), [&](int a, int b) { return ships[size_t(a)].tons > ships[size_t(b)].tons; });
        const int come = std::min<int>(g.planes, 33);
        Tactics t{*this, s, {}, {}, {}, 0, 0, false};
        int hits = 0;
        for (int p = 0; p < come; ++p) {
            const int i = targets[std::min(targets.size() - 1, size_t(chance(g.group, 92, p) * chance(g.group, 93, p) * float(targets.size())))];
            if (will(i).gone()) continue;
            const Class& c = book->classes[size_t(ships[size_t(i)].type)];
            const Pose at_ = at(i, second);
            const Point w{int32_t(at_.x), int32_t(at_.y)};
            const bool still = at_.speed < 2;
            // One bomb. Of 33 dive bombers over moving ships on 1 September none hit, and most near misses told; two days later a dozen put four into Wicher at her berth.
            const double base = g.torpedo && !still ? 0.05 : g.dive ? (still ? 0.10 : 0.022) : (still ? 0.02 : 0.005);
            const double hit = base * std::sqrt(c.length / 110.0) * g.quality / 100.0 / (1 + flak / 90) * (g.night ? 0.35 : 1);
            const float luck = chance(g.group, 94, p);
            const int sec = std::min(3590, second + p * 12);
            Salvo v;
            v.what = g.torpedo && !still ? Salvo::Torpedo : Salvo::Bomb, v.second = int16_t(sec), v.by = -1, v.at = i, v.calibre = 250, v.shots = 1, v.hits = luck < hit, v.x = luck < hit ? w : off(w, chance(g.group, 95, p) * 2 * kPi, 25 + 90 * chance(g.group, 96, p)), v.flight = 30;
            salvoes.push_back(v);
            if (luck < hit) ++hits, t.hurt(i, g.torpedo && !still ? 700 : 260, g.dive ? 60 : 45, g.torpedo && !still, g.nation, g.torpedo && !still ? Cause::Torpedo : Cause::Bombs, w, sec, 1000 + p);
            else if (luck < hit * 4) t.hurt(i, 30, 200, true, g.nation, Cause::Bombs, w, sec, 1100 + p);     // close alongside: sprung plates, jammed rudders
        }
        const int down = t.draw(come * std::min(0.12, flak / 1500 + 0.006), g.group, 97, mark);
        if (down) shot.push_back({g.group, int16_t(down)});
        clashes.push_back({int16_t(second), int16_t(std::min(3600, second + come * 12)), here, {mark}, {}, "air attack " + place(here)});
        tell(second, here, q.nation, g.nation, hits ? 1 : 0, std::to_string(come) + " aircraft attack " + q.name + (place(here)[0] <= '9' ? ", " : " ") + place(here) + (hits ? ": " + std::to_string(hits) + (hits > 1 ? " hits" : " hit") : ""), mark);
    }
}
}  // namespace navy
