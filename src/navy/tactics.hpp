// A fight between ships, minute by minute, for fight.cpp on the chart and ocean_fight.cpp beyond it. docs/navy.md says where the numbers come from.
#pragma once
#include "navy.hpp"
#include <cmath>

namespace navy {
namespace tactics {
constexpr double kPi = 3.14159265358979, kMile = 1852;
inline double turn(double a) { while (a > kPi) a -= 2 * kPi; while (a < -kPi) a += 2 * kPi; return a; }
inline Point off(Point p, double a, double r) { return {int32_t(std::lround(p.x + std::cos(a) * r)), int32_t(std::lround(p.y + std::sin(a) * r))}; }
inline double bearing(Point a, Point b) { return std::atan2(double(b.y) - a.y, double(b.x) - a.x); }
inline double shell(int mm) { return 45.3 * std::pow(mm / 150.0, 3); }                // kilograms: 45 for 15 cm, 32 for 12.8, 300 for 28, 800 for 38
inline double rounds(int mm) { return mm >= 330 ? 1.6 : mm >= 250 ? 2.2 : mm >= 200 ? 3 : mm >= 145 ? 5.5 : mm >= 115 ? 8 : 10; }         // a minute and gun in a fight; half of what they could on a range
inline int magazine(int mm) { return mm >= 250 ? 100 : mm >= 200 ? 130 : mm >= 145 ? 150 : 180; }        // rounds a gun
// Chance of a shell to hit a ship 110 m long that lies still or steams straight on: with the target's speed (fire()) some 2 or 3 % for heavy guns
// at 15 km, 1 % for destroyers' guns at eight, as in most actions of the war. A target under way is somewhere else when the shells arrive, the more the
// farther, the faster and the smaller it is. In a harbour moles, sheds and other ships hide most of it.
inline double aim(int mm, double range, int most) { return 0.07 * (0.6 + mm / 400.0) * std::exp(-range / (most * 0.30 + mm * 6.0)); }
// Thousandths of a ship's life that a hit costs: some twelve 15 cm shells for a destroyer, forty 20 cm ones for a cruiser. Armour that is not pierced keeps out four fifths.
inline double harm(double kg, int tons) { return 530 * kg / std::pow(double(tons), 0.75); }
}  // namespace tactics
using namespace tactics;

struct Tactics {
    Navy& n;
    const Shore& s;
    struct Party {                                              // a squadron in it
        int squadron = -1, side = 0;
        bool still = false;                                     // in port, or at anchor off a target
        Point at;
        double course = 0;
        int knots = 0;
        double start = 0;                                       // metres on its path when the fight began
        std::vector<Point> track;                               // every minute from `from`
        bool away = false;
        double strong = 0;
    };
    std::vector<Party> all;
    std::vector<int> works;                                     // batteries
    std::vector<int> side;                                      // of each battery
    int from = 0, last = 0;                                     // seconds
    bool any = false, deep = false;                         // deep: beyond the chart, with nothing but water about: ocean_fight.cpp

    int draw(double e, int who, int what, int k) const { const double f = std::floor(e); return int(f) + (n.chance(who, what, k) < e - f); }
    Ship& ship(int i) { return n.will(i); }
    const Class& kind(int i) const { return n.book->classes[size_t(n.ships[size_t(i)].type)]; }

    void blow(Blow::What w, int second, int target, Point at) { n.blows.push_back({w, int16_t(std::clamp(second, 0, 3599)), target, at}); }

    // One shell, bomb or torpedo of so many kilograms has hit.
    void hurt(int target, double kg, int pierce, bool below, uint8_t by, Cause cause, Point at, int second, int k) {
        Ship& t = ship(target);
        if (t.gone()) return;
        const Class& c = kind(target);
        double h = harm(kg, t.tons);
        if (!below) {
            const int plate = cause == Cause::Bombs ? c.deck : c.belt;
            if (plate > pierce) h *= 0.2;
        }
        const double luck = 0.4 + 1.2 * n.chance(target, 40, k);
        h *= luck;
        t.hull = int16_t(std::max(0.0, t.hull - h));
        // Where it struck decides what stops working.
        const float where = n.chance(target, 41, k);
        if (where < 0.30f) t.engine = int16_t(std::max(0.0, t.engine - h * 1.1));
        else if (where < 0.65f) t.guns = int16_t(std::max(0.0, t.guns - h * 1.3));
        if (below || where > 0.85f) t.flood = int16_t(std::min(2000.0, t.flood + h * (below ? 0.9 : 0.5)));
        t.dead = int16_t(std::min<int>(c.men, t.dead + draw(c.men * h / 1000 * 0.35, target, 42, k)));
        blow(cause == Cause::Mine ? Blow::Mine : cause == Cause::Torpedo ? Blow::Torpedoed : cause == Cause::Bombs ? Blow::Bombed : Blow::Hit, second, target, at);
        if (h > 160 && !below) blow(Blow::Fire, second, target, at), t.burns = std::max(t.burns, n.hour * 60 + second / 60 + 15 + int(n.chance(target, 54, k) * 90));
        if (t.hull > 0 && t.flood < 1000) return;
        static const char* how[] = {"sunk by gunfire", "torpedoed", "mined", "bombed", "sunk by depth charges"};
        n.give(target, State::Sunk, cause, by, at, second, std::string(how[std::min(int(cause), 4)]) + ", " + n.place(at));
        blow(Blow::Sunk, std::min(3599, second + 60 + int(n.chance(target, 43) * 1200)), target, at);
        n.tell(second, at, t.nation, by, t.kind <= Kind::Cruiser ? 3 : t.kind <= Kind::Submarine || t.kind == Kind::Minelayer || t.kind == Kind::CoastShip ? 2 : 1, t.name + (cause == Cause::Mine ? " strikes a mine and sinks " : cause == Cause::Bombs ? " is sunk by aircraft " : cause == Cause::Torpedo ? " is torpedoed and sinks " : " is sunk ") + n.place(at), n.ships[size_t(target)].squadron, target);
    }

    // The guns of one size of a shooter for twenty seconds. target: a ship, or -2 - battery.
    void fire(int by, uint8_t nation, const Guns& g, double bearing_, int skill, int16_t& store, Point from_, int target, Point to, int size, double speed, double seen, int second, int k, bool harbour = false) {
        const double range = apart(from_, to);
        if (g.number <= 0 || g.calibre <= 0 || range > g.range || store <= 0) return;
        const double shots = g.number * bearing_ * rounds(g.calibre) / 3;
        const int fired = draw(shots, by + 5000, 44, k);
        if (!fired) return;
        store = int16_t(std::max(0, store - draw(1000.0 * fired / (std::max<int>(1, g.number) * magazine(g.calibre)), by + 5000, 45, k)));
        double p = aim(g.calibre, range, g.range) * std::sqrt(size / 110.0) * seen * (0.4 + skill / 800.0) * (harbour ? 0.3 : speed > 5 ? 1 / (1 + range / 5400 * speed / 25 * std::min(1.0, 110.0 / size)) : 1.5);
        Salvo v;
        v.what = Salvo::Gun, v.second = int16_t(std::clamp(second, 0, 3599)), v.by = by, v.at = target, v.calibre = g.calibre, v.shots = uint8_t(std::min(fired, 250));
        v.flight = int16_t(std::min(900.0, range / 45));        // a mean of 450 m a second
        int hits = 0;
        if (target <= -2) {                                     // a gun pit is a small thing: what lies close keeps heads down
            Battery& b = n.stays(-2 - target);
            const double e = fired * 0.0016 * std::pow(shell(g.calibre) / 45, 0.6) * std::exp(-range / 18000) * 1000 * (1.3 - b.dug / 1000.0);
            b.left = int16_t(std::max(0, b.left - draw(e / std::max<int>(1, b.guns.number), -target, 46, k)));
            if (b.left <= 60 && n.batteries[size_t(-2 - target)].left > 60) b.left = 0, blow(Blow::Silenced, second, target, b.at), n.tell(second, b.at, b.nation, nation, 1, b.name + " is silenced");
        } else {
            hits = draw(fired * p, by + 5000, 47, k);
            const double pierce = g.calibre * 1.15 * std::max(0.25, 1 - range / (g.range * 1.35));
            for (int h = 0; h < std::min(hits, 12); ++h) hurt(target, shell(g.calibre), int(pierce), false, nation, Cause::Guns, to, std::min(3599, second + v.flight / 10), k * 16 + h);
        }
        // Where it falls: short, over or beside, closer the better the shooting.
        const double wide = hits ? 25 : 60 + range * 0.012;
        v.x = off(to, n.chance(by + 5000, 48, k) * 2 * kPi, wide * (0.3 + n.chance(by + 5000, 49, k))), v.hits = uint8_t(std::min(hits, 250));
        n.salvoes.push_back(v), any = true;
    }

    Point where(const Party& p, int i, double second) const {   // of a ship of it, by the way it has sailed in this fight
        if (p.still) { const Pose q = n.at(i, second); return {int32_t(q.x), int32_t(q.y)}; }
        int place = 0;
        for (int o : n.squadrons[size_t(p.squadron)].ships) { if (o == i) break; place += n.ships[size_t(o)].fit(); }
        return off(p.at, p.course + kPi, place * double(Navy::gap(n.squadrons[size_t(p.squadron)].kind)));
    }
    std::vector<int> fleet(const Party& p) { std::vector<int> v; for (int i : n.squadrons[size_t(p.squadron)].ships) if (n.ships[size_t(i)].fit() && !ship(i).gone()) v.push_back(i); return v; }
    double power(const Party& p) { double v = 0; for (int i : fleet(p)) v += n.worth(ship(i)); return v; }

    // The nearest party of the other side, and how far.
    int foe(const Party& p, double& range) const { int best = -1; range = 1e18; for (size_t i = 0; i < all.size(); ++i) if (all[i].side != p.side) if (const double d = apart(all[i].at, p.at); d < range) range = d, best = int(i); return best; }

    void run(int begin) {
        from = begin;
        for (Party& p : all) {
            const Pose q = n.lead(p.squadron, from);
            p.at = {int32_t(q.x), int32_t(q.y)}, p.course = q.heading, p.track = {p.at}, p.strong = power(p);
            for (const Knot& k : n.squadrons[size_t(p.squadron)].run) if (k.second <= from) p.start = k.way;
            const auto& r = n.squadrons[size_t(p.squadron)].run;
            for (size_t i = 0; i + 1 < r.size(); ++i) if (r[i].second <= from && r[i + 1].second > from) p.start = r[i].way + double(r[i + 1].way - r[i].way) * (from - r[i].second) / (r[i + 1].second - r[i].second);
        }
        double sides[2] = {};
        for (Party& p : all) sides[p.side] += p.strong;
        for (size_t b = 0; b < works.size(); ++b) sides[side[b]] += n.batteries[size_t(works[b])].guns.number * 3.0;
        last = from;
        for (int second = from; second < 3600; second += 60) {
            bool sighted = false;
            for (size_t i = 0; i < all.size(); ++i) step(all[i], second, sides, sighted);
            for (size_t b = 0; b < works.size(); ++b) shore(works[b], side[b], second, sighted);
            if (sighted) last = second;
            if (second - last > 900) break;                     // lost from sight for a quarter of an hour
        }
        close();
    }
    mutable int asked_ = -1;
    mutable bool dark_ = false;
    bool dark(Point p, int second) const { if (!deep) return n.dark(p, second); if (asked_ != second) asked_ = second, dark_ = n.dark(p, second); return dark_; }       // out there it is the same night for all of them
    double seen(Point a, Point b, int second) const {           // how well one can shoot at the other: 0 not at all
        const double clear = (deep ? 22000 : n.sight(b, n.hour)) * (dark(b, second) ? 0.25 : 1.0), d = apart(a, b);
        return d > clear ? 0 : dark(b, second) ? 0.45 : 1;
    }

    void step(Party& p, int second, const double (&sides)[2], bool& sighted) {
        const Squadron& q = n.squadrons[size_t(p.squadron)];
        std::vector<int> mine = fleet(p);
        double range;
        const int o = foe(p, range);
        if (mine.empty()) { p.track.push_back(p.at); return; }
        const int minute = second / 60;
        int far = 0, full = 99;
        for (int i : mine) { const Class& c = kind(i); far = std::max(far, c.guns.range); full = std::min(full, std::max(3, int(c.knots * (0.25 + 0.75 * ship(i).engine / 1000) * (1 - 0.4 * ship(i).flood / 1000)))); }
        // Whether to fight on: by the odds, by the task, and by what it has cost so far.
        const double odds = sides[p.side] / std::max(1.0, sides[1 - p.side]);
        double nerve = q.task.order == Order::Strike || q.task.order == Order::Block ? 0.75 : q.task.order == Order::Escort ? 0.6 : q.task.order == Order::Escape || q.task.order == Order::Lay || q.task.order == Order::Raid || q.task.order == Order::Sweep ? 1.8 : 1.0;
        int worst = 1000, shells = 1000;
        for (int i : mine) worst = std::min({worst, int(ship(i).hull), int(ship(i).guns)}), shells = std::min(shells, int(ship(i).shells));
        int bears = 0;
        if (const Fleet* f = n.charged(q)) nerve *= f->order.risk == Risk::Careful ? 1.3 : f->order.risk == Risk::Any ? 0.55 : 1, bears = f->order.risk == Risk::Careful ? 100 : f->order.risk == Risk::Any ? -250 : 0;
        if (odds < nerve || worst < 800 + bears - 250 * std::min(2.0, odds) || shells < 120) p.away = true;
        for (auto& v : n.verdicts) if (v.squadron == p.squadron && n.hour * 3600 + second >= v.hour * 3600 + v.second) p.away = v.away || shells < 40;      // the player has decided
        if (!p.still && o >= 0) {
            const double to = bearing(p.at, all[size_t(o)].at);
            double wish;
            if (p.away) wish = to + kPi;
            else if (range > far * 0.55) wish = to;
            else if (range < far * 0.25) wish = to + kPi * 0.65;
            else wish = to + kPi * 0.5 * (turn(p.course - to) >= 0 ? 1 : -1);                     // broadside on
            // Nobody follows an enemy under the guns of his coast, unless he was sent there.
            if (q.task.order != Order::Strike && q.task.order != Order::Support) for (size_t b = 0; b < works.size(); ++b) if (side[b] != p.side && apart(n.batteries[size_t(works[b])].at, p.at) < reach(n.batteries[size_t(works[b])]) + 2500) wish = bearing(n.batteries[size_t(works[b])].at, p.at);
            p.course += std::clamp(turn(wish - p.course), -1.0, 1.0);
            const double way = full * kMile / 60;
            // Not ashore: the first course to either side that has water under it.
            for (double by : {0.0, 0.5, -0.5, 1.0, -1.0, 1.6, -1.6, 2.4, -2.4, 3.1}) {
                const Point next = off(p.at, p.course + by, way);
                const int sq = n.book->water.at(next);
                if (!deep && !n.book->water.open(next) && !(n.book->water.sea(sq) && apart(n.book->water.middle(sq), next) < 1300)) { if (by < 3) continue; p.track.push_back(p.at); break; }
                if (by != 0) p.course = turn(p.course + by);
                p.at = next, p.track.push_back(p.at);
                break;
            }
            p.knots = full;
        } else if (!p.still && !works.empty()) {                // only guns ashore: out of their reach, unless it has come for them
            const Battery& b = n.batteries[size_t(works[0])];
            const double to = bearing(p.at, b.at);
            const bool stay = q.task.order == Order::Support || q.task.order == Order::Strike;
            if (!stay || p.away) p.course += std::clamp(turn(to + kPi - p.course), -1.0, 1.0);
            const Point next = off(p.at, p.course, (stay && !p.away ? 5 : full) * kMile / 60);
            if (n.book->water.open(next)) p.at = next;
            p.track.push_back(p.at), p.knots = full;
        }
        for (int i : mine) {
            Ship& a = ship(i);
            const Class& c = kind(i);
            const Point at = where(p, i, second);
            // Its mark: the ship of the other side that counts most for its distance.
            int mark = -1; double best = 0, light = 0; const Party* whose = nullptr;
            for (const Party& e : all) if (e.side != p.side) for (int t : fleet(e)) { const Point w = where(e, t, second); const double l = seen(at, w, second); if (l <= 0) continue; const double v = (3 + std::sqrt(double(n.ships[size_t(t)].tons)) / 10) / (4000 + apart(at, w)); if (v > best) best = v, mark = t, light = l, whose = &e; }
            if (mark < 0) for (size_t b = 0; b < works.size(); ++b) if (side[b] != p.side) { const Battery& w = n.stays(works[b]); if (w.left > 60 && w.guns.number && seen(at, w.at, second) > 0 && apart(at, w.at) < std::max(c.guns.range, c.second.range)) mark = -2 - works[b], light = 0.7; }
            if (mark == -1) continue;
            sighted = true;
            const Point to = mark <= -2 ? n.batteries[size_t(-2 - mark)].at : where(*whose, mark, second);
            const double bears = whose && p.away ? 0.45 : p.still ? 0.8 : 0.85, health = a.guns / 1000.0;
            const int size = mark <= -2 ? 40 : kind(mark).length;
            const double fast = whose ? (whose->still ? 0 : whose->knots) : 0;
            const bool harbour = whose && whose->still && n.squadrons[size_t(whose->squadron)].port >= 0;
            for (int t = 0; t < 3; ++t) {
                const int k = minute * 8 + t, sec = second + t * 20 + int(n.chance(i, 50, k) * 14);
                if (a.gone() || (mark >= 0 && ship(mark).gone())) break;
                fire(i, a.nation, c.guns, bears * health, a.skill, a.shells, at, mark, to, size, fast, light, sec, k, harbour);
                fire(i, a.nation, c.second, bears * 0.6 * health, a.skill, a.small, at, mark, to, size, fast, light, sec + 5, k + 4096, harbour);
            }
            // Torpedoes go once in a while, close enough: seven kilometres by day, four by night.
            if (mark >= 0 && a.kind != Kind::Submarine && a.torpedoes > 0 && c.tubes > 0 && !a.gone()) {
                const double d = apart(at, to);
                if (d < (light < 1 ? 4000 : 7000) && n.ships[size_t(mark)].tons > 400 && n.chance(i, 51, minute) < 0.20f) {
                    const int spread = std::min<int>(a.torpedoes, std::max(1, c.tubes / 2));
                    a.torpedoes = int16_t(a.torpedoes - spread);
                    const double p1 = 0.10 * std::exp(-d / 5000) * (fast > 5 ? 1 : 3) * std::sqrt(size / 110.0);
                    const int hits = std::min(3, draw(spread * p1, i, 52, minute));
                    Salvo v;
                    v.what = Salvo::Torpedo, v.second = int16_t(second), v.by = i, v.at = mark, v.x = to, v.calibre = 533, v.shots = uint8_t(spread), v.hits = uint8_t(hits), v.flight = int16_t(std::min(32000.0, d / 18 * 10));
                    n.salvoes.push_back(v);
                    for (int h = 0; h < hits; ++h) hurt(mark, 800, 0, true, a.nation, Cause::Torpedo, to, std::min(3599, second + int(d / 18)), minute * 16 + h + 9000);
                }
            }
        }
    }
    static double reach(const Battery& w) { return std::min(w.guns.range * 0.8, 17000.0); }        // farther off nobody on the shore opens fire at ships under way
    void shore(int b, int side_, int second, bool& sighted) {
        Battery& w = n.stays(b);
        if (w.left <= 60 || w.shells <= 0 || n.dark(w.at, second)) return;
        int mark = -1; double best = 0; Point to{}; double fast = 0;
        for (const Party& e : all) if (e.side != side_) for (int t : fleet(e)) { const Point p = where(e, t, second); const double d = apart(w.at, p); if (d > reach(w) || seen(w.at, p, second) <= 0) continue; if (const double v = 1 / (3000 + d); v > best) best = v, mark = t, to = p, fast = e.still ? 0 : e.knots; }
        if (mark < 0) return;
        sighted = true;
        for (int t = 0; t < 2; ++t) fire(-2 - b, w.nation, w.guns, w.left / 1000.0, 620, w.shells, w.at, mark, to, kind(mark).length, fast, 1, second + t * 30 + int(n.chance(b, 53, second + t) * 20), second / 60 * 8 + t);
    }

    // The way it has sailed becomes its path; the rest of the hour it goes on as it was heading, or away.
    void close() {
        bool fresh = false;                                     // a contact after a quiet day is news; the tenth exchange of shots without a hit is not
        for (Party& p : all) {
            Squadron& q = n.squadrons[size_t(p.squadron)];
            if (p.still) continue;
            // Cut the old path where the fight began, then the track.
            double l = 0;
            std::vector<Point> path;
            std::vector<uint8_t> limit;
            const Point here = n.along(q, p.start);
            for (size_t i = 0; i < q.path.size(); ++i) { if (i) l += apart(q.path[i - 1], q.path[i]); if (l >= p.start) break; path.push_back(q.path[i]), limit.push_back(q.limit[i]); }
            path.push_back(here), limit.push_back(0);
            std::vector<Knot> run;
            for (auto& k : q.run) if (k.second < from) run.push_back(k);
            run.push_back({from, int32_t(p.start)});
            double way = p.start;
            int second = from;
            for (size_t i = 1; i < p.track.size(); ++i) {
                way += apart(p.track[i - 1], p.track[i]), second = std::min(3600, from + int(i) * 60);
                path.push_back(p.track[i]), limit.push_back(0), run.push_back({second, int32_t(way)});
            }
            if (second < 3600) {                                // goes on at its ease
                const double on = std::max(6, n.knots(q, false)) * kMile * (3600 - second) / 3600;
                Point next = off(p.at, p.course, on);
                if (n.book->water.open(next)) path.push_back(next), limit.push_back(0), way += on;
                run.push_back({3600, int32_t(way)});
            }
            q.path = std::move(path), q.limit = std::move(limit), q.run = std::move(run), q.knots = int16_t(std::max<int>(q.knots, p.knots));
            fresh |= n.hour - q.seen > 24, q.seen = n.hour;
            if (p.away && (q.task.order == Order::Strike || q.task.order == Order::Block || q.task.order == Order::Patrol || q.task.order == Order::Lay) && !q.held) q.task = {}, q.why = int16_t(Why::TooStrong), q.rest = n.hour + 8;      // breaks off
        }
        if (!any) return;
        Clash c;
        c.from = int16_t(from), c.until = int16_t(std::min(3600, last + 60)), c.at = all[0].at;
        for (Party& p : all) c.squadrons.push_back(p.squadron);
        c.batteries = works, c.name = "fight " + n.place(c.at);
        n.clashes.push_back(c);
        // Told to both sides, by the names of the leaders.
        std::string who[2];
        uint8_t nation[2] = {0, 0};
        for (Party& p : all) if (!nation[p.side]) nation[p.side] = n.squadrons[size_t(p.squadron)].nation, who[p.side] = n.squadrons[size_t(p.squadron)].name;
        for (size_t b = 0; b < works.size(); ++b) if (!nation[side[b]]) nation[side[b]] = n.batteries[size_t(works[b])].nation, who[side[b]] = n.batteries[size_t(works[b])].name;
        bool harm = false;
        for (const Blow& b : n.blows) harm |= b.second >= from && b.what != Blow::Fire;
        if (nation[0] && nation[1] && (fresh || harm)) n.tell(from, c.at, nation[0], nation[1], works.empty() || std::any_of(all.begin(), all.end(), [&](const Party& p) { return p.side == 1; }) ? 1 : 0, who[0] + " exchanges fire with " + who[1] + (n.place(c.at)[0] <= '9' ? ", " : " ") + n.place(c.at), all[0].squadron);
    }
};
}  // namespace navy
