// What the commands of the navies do with their squadrons. Every three hours each looks at what it knows, at what its plan of the war says
// (data/navy/plans.tsv: a first inclination with a weight) and at what there is to do, and takes what seems worth most. Nothing happens
// here because a date has come, and nobody knows more than his own reports.
#include "calendar.hpp"
#include "navy.hpp"
#include <cmath>

namespace navy {
namespace {
bool major(Kind k) { return k <= Kind::Destroyer; }
// Hours at sea after which a squadron wants its port again. Ours.
int patience(Kind k) { return k == Kind::FastBoat ? 14 : k == Kind::Battleship || k == Kind::Carrier ? 120 : k == Kind::Cruiser ? 110 : k == Kind::Destroyer ? 66 : 60; }
}  // namespace

void Navy::set(int k, const Task& t, Why w, int delay) {
    Squadron& q = squadrons[size_t(k)];
    if (q.nextIn >= 0 ? q.next == t : q.task == t) { q.why = int16_t(w); return; }
    q.next = t, q.nextIn = int16_t(std::max(0, delay)), q.why = int16_t(w);
}

void Navy::staffs(const Shore& s) {
    // Where the enemy's strength is, as each command believes: by sea.
    const size_t seas = book->basins.size();
    if (hour % 12 == 6 || needs_.empty()) {
        needs_.assign(size_t(kNations), std::vector<int32_t>(seas, 0));
        std::vector<double> whole(size_t(kNations), 0.0);       // of each navy, wherever it is
        for (auto& q : squadrons) if (!q.ships.empty()) whole[q.nation] += strength(q);
        for (int n = 1; n < kNations; ++n) {
            if (!s.war(uint8_t(n))) continue;
            for (auto& q : squadrons) if (!q.ships.empty() && q.station < 0 && q.home >= 0 && !s.lets(uint8_t(n), q.nation)) {
                const Port& p = book->ports[size_t(q.home)];     // a navy knows in which harbours the other's fleet is at home
                // A strong neutral is watched as well: Italy's fleet kept a British one in the Mediterranean while she was at peace. Two fifths [ours]; and strong is who has a
                // fifth of one's own ships. Spain's four cruisers draw nobody away from his coast.
                if (!s.enemies(uint8_t(n), q.nation) && whole[q.nation] < 0.2 * whole[size_t(n)]) continue;
                if (const int b = book->basin(p.at); b >= 0) needs_[size_t(n)][size_t(b)] += int32_t(strength(q) * (s.enemies(uint8_t(n), q.nation) ? 1 : 0.4));
            }
        }
    }
    shared_.assign(size_t(kNations), {});
    for (auto& q : squadrons) if (Shared& v = shared_[q.nation]; q.war >= 0 && (v.war < 0 || q.war < v.war)) v.war = q.war;
    for (int n = 1; n < kNations; ++n) if (s.war(uint8_t(n))) {
        Shared& v = shared_[size_t(n)];
        v.mine.assign(seas, 0);
        for (auto& e : book->ports) if (!e.station && e.size >= 3 && s.enemies(uint8_t(n), holder(s, e))) v.theirs.push_back(e.at);
        // Who has orders for another harbour counts there already, or the whole fleet would answer one call.
        for (auto& o : squadrons) if (!o.ships.empty() && o.station < 0 && o.home >= 0 && s.allied(uint8_t(n), o.nation)) {
            const Task& t = o.nextIn >= 0 ? o.next : o.task;
            const int to = t.order == Order::Move && t.port >= 0 && !book->ports[size_t(t.port)].station ? t.port : o.home;
            if (book->ports[size_t(to)].station) continue;
            if (const int b = book->basin(book->ports[size_t(to)].at); b >= 0) v.mine[size_t(b)] += strength(o);
        }
    }
    for (int k = 0; k < int(squadrons.size()); ++k) if (const Squadron& q = squadrons[size_t(k)]; !q.ships.empty() && q.station < 0) {
        const bool first = hour == s.first();
        if (first || (hour + k) % 3 == 0 || (q.sea() && q.task.order == Order::Stay && q.path.size() < 2)) think(s, k);
    }
}

void Navy::think(const Shore& s, int k) {
    Squadron& q = squadrons[size_t(k)];
    const uint8_t me = q.nation;
    const bool war = s.war(me);
    if (!war) q.war = -1;
    else if (q.war < 0) q.war = hour;
    const Point here = q.port >= 0 ? book->ports[size_t(q.port)].at : along(q, q.gone);

    // First what cannot wait: a base that is lost, fuel, damage. The player's squadrons see to that themselves as well.
    int hull = 1000, engine = 1000, shells = 1000;
    bool mined = false;
    for (int i : q.ships) if (const Ship& a = ships[size_t(i)]; a.fit()) hull = std::min<int>(hull, a.hull), engine = std::min<int>(engine, a.engine), shells = std::min<int>(shells, a.shells), mined |= a.mines > 0;
    if (!fit(q)) return;
    const bool lost = q.home < 0 || !friendly(s, me, q.home);
    if (q.home >= 0 && lost && q.task.order != Order::Escape && q.task.order != Order::Move) {
        const int near = haven(s, k, false);
        if (near >= 0 && !s.fallen[me] && holder(s, book->ports[size_t(near)]) == me) { Task t; t.order = Order::Move, t.port = near; set(k, t, Why::BaseLost, 0); q.home = near; return; }
        // No port of its own left. The long way to a friend, if ship and fuel are good for it and the captain dares; else a neutral's.
        double way = 1e18;
        if (near >= 0) { Water::Ship a; a.shut = shut(s, me), a.draught = 30, a.length = 80; const auto p = book->water.way(here, book->ports[size_t(near)].lane.empty() ? book->ports[size_t(near)].at : book->ports[size_t(near)].lane.front(), a); way = 0; for (size_t i = 0; i + 1 < p.size(); ++i) way += apart(p[i], p[i + 1]); if (p.empty()) way = 1e18; }
        const bool can = near >= 0 && way / 1852 < miles(q) * 0.8 && hull > 650 && engine > 600;
        const bool dares = lot(q.ships[0], 100, 0) < 0.55f;  // two of five did
        // A submarine at sea does not go because the land behind it is lost: it stays out while it can.
        if (q.sea() && q.kind == Kind::Submarine && hull > 600 && engine > 600 && miles(q) > book->classes[size_t(ships[size_t(q.ships[0])].type)].range * 45 / 100 && hour - q.sailed < 24 * 12) return;
        Task t;
        t.order = Order::Escape, t.port = can && dares ? near : haven(s, k, true);
        if (t.port < 0) t.port = near;
        if (t.port >= 0 && (q.port < 0 || q.kind == Kind::Submarine || major(q.kind) || chance(k, 101) < 0.05f)) set(k, t, Why::BaseLost, 0);
        return;
    }
    if (q.held) return;
    if (q.nextIn >= 0) return;                                  // an order is on its way
    const Class& c = book->classes[size_t(ships[size_t(q.ships[0])].type)];
    const int out = q.sea() && q.sailed >= 0 ? hour - q.sailed : 0;
    const bool ocean = q.kind == Kind::Submarine && c.range > 5000 && c.torpedoes > 8;       // a boat for the ocean, not one of the small ones
    if (q.task.order == Order::Escape || q.task.order == Order::Move) return;
    // A submarine of a navy that is all but beaten in its sea does not come home when the great harbour is gone, or when it is badly hurt: it
    // tries to reach a friend, or puts in with a neutral while it still can.
    if (war && q.kind == Kind::Submarine && q.war >= 0 && hour - q.war > (q.sea() ? 96 : 60)) {
        const int sea_ = q.home >= 0 ? book->basin(book->ports[size_t(q.home)].at) : -1;
        double theirs = sea_ >= 0 && !needs_.empty() ? needs_[me][size_t(sea_)] : 0, mine = 10;
        for (auto& o : squadrons) if (o.nation == me && !o.ships.empty() && o.home >= 0 && book->basin(book->ports[size_t(o.home)].at) == sea_) mine += strength(o);
        bool great = false;
        for (auto& p : book->ports) great |= !p.station && p.size >= 3 && holder(s, p) == me && book->basin(p.at) == sea_;
        const bool worn = hull < 750 || engine < 700 || miles(q) < c.range * 45 / 100 || hour - q.sailed > 24 * 9;
        // The harbour itself under the enemy's guns: nobody mends a boat there.
        bool shelled = false;
        if (q.home >= 0) for (int k_ = 0; k_ < 16; ++k_) { const Point h = book->ports[size_t(q.home)].at; shelled |= s.enemies(me, s.owner({h.x + int32_t(std::cos(k_ * 0.3927) * (k_ & 1 ? 25000 : 12000)), h.y + int32_t(std::sin(k_ * 0.3927) * (k_ & 1 ? 25000 : 12000))})); }
        great &= !shelled;
        if (sea_ >= 0 && book->basin(here) == sea_ && theirs > 5 * mine && (q.sea() ? (!great && (worn || hull < 600)) || (hull < 350 && apart(here, book->ports[size_t(q.home)].at) > 700000) : shelled && hull > 450 && engine > 450)) {
            const bool dares = hull > 700 && engine > 700 && miles(q) > 1400 && lot(q.ships[0], 100, 0) < 0.6f;
            int friendPort = -1;
            double far = 1e18;
            for (size_t p = 0; dares && p < book->ports.size(); ++p) if (const Port& e = book->ports[p]; !e.station && e.size >= 3 && holder(s, e) != me && s.allied(me, holder(s, e))) if (const double d = apart(e.at, here); d < far) far = d, friendPort = int(p);
            Task t;
            t.order = Order::Escape, t.port = friendPort >= 0 ? friendPort : haven(s, k, true);
            if (t.port >= 0 && q.port >= 0) q.rest = std::min(q.rest, hour + 6);        // as it is, and tonight
            if (t.port >= 0) return set(k, t, great ? Why::Harm : Why::BaseLost, 0);
        }
    }
    const Fleet* fleet = charged(q);                             // its fleet has an order: fleets.cpp
    if (q.sea() && q.task.order != Order::Stay) {
        const double back = apart(here, book->ports[size_t(q.home)].at) / 1852 * 1.5;
        const int more = !fleet ? 0 : fleet->order.risk == Risk::Careful ? 120 : fleet->order.risk == Risk::Any ? -250 : 0;        // what harm it bears
        if (hull < 700 + more || engine < 650 + more) return set(k, {}, Why::Harm, 0);
        if (miles(q) < back + c.range * 12 / 100) return set(k, {}, Why::Fuel, 0);
        if (q.kind == Kind::Submarine && ships[size_t(q.ships[0])].torpedoes <= 0 && c.torpedoes > 0 && q.task.order != Order::Lay) return set(k, {}, Why::Fuel, 0);
        if (shells < 200 && q.kind != Kind::Submarine) return set(k, {}, Why::Fuel, 0);
        // Dönitz's war log for autumn 1939: ocean boats were out for 33 days in the mean, 20 to 44, the last week of it on the way home. The small ones for some ten days [ours].
        const int stay = q.kind == Kind::Submarine ? 24 * ((ocean ? 18 : 6) + int((ocean ? 16 : 7) * lot(q.ships[0], 132, q.sailed / 24))) : patience(q.kind);
        if (out > stay && q.task.order != Order::Lay && q.task.order != Order::Support && !(q.task.order == Order::Escort && q.task.squadron < -1)) return set(k, {}, Why::Home, 0);
    }
    if (q.task.order == Order::Escort && q.task.squadron < -1) return;      // a convoy is not left alone

    if (q.sea() && q.task.order == Order::Stay && q.path.size() > 1 && hour != s.first()) return;        // on its way home: that stands
    if (fleet && !lost && serve(s, k, *fleet, hull, engine, mined)) return;

    struct Idea { Task task; Why why; double value; };
    std::vector<Idea> ideas;
    auto idea = [&](Order o, Point at, int reach, Why w, double value, int port = -1, int squadron = -1) { Task t; t.order = o, t.at = at, t.reach = reach, t.port = port, t.squadron = squadron; ideas.push_back({t, w, value}); };
    // To lie in port is always possible, and does the ships good.
    double lie = 26 + (hour < q.rest ? 1000 : 0) + (1000 - std::min(hull, engine)) * 0.12;
    if (q.kind == Kind::Auxiliary || q.kind == Kind::Merchant) lie += 60;
    ideas.push_back({{}, war ? Why::Home : Why::Peace, lie});

    for (const Plan& p : book->plans) if (p.nation == me && (q.name.rfind(p.squadron, 0) == 0 || (q.ships.size() == 1 && ships[size_t(q.ships[0])].name.rfind(p.squadron, 0) == 0))) {
        const bool now = p.when == Plan::War ? s.enemies(me, p.against) : (s.threats[me] >> p.against & 1) || s.enemies(me, p.against);
        if (!now) continue;
        const int since = q.war >= 0 ? hour - q.war : 0;
        if (since < p.from || since > p.until) continue;
        Task t = p.task;
        t.until = 0;
        if (t.order == Order::Lay && !mined) continue;
        if (t.order == Order::Escort) {                         // the one the line above it names: whoever lays mines for this navy
            for (size_t o = 0; o < squadrons.size(); ++o) if (int(o) != k && squadrons[o].nation == me && (squadrons[o].task.order == Order::Lay || (squadrons[o].nextIn >= 0 && squadrons[o].next.order == Order::Lay))) t.squadron = int(o);
            if (t.squadron < 0) continue;
        }
        if ((t.order == Order::Escape || t.order == Order::Move) && (t.port < 0 || q.home == t.port || !friendly(s, me, t.port))) continue;
        // Support is wanted while there is somebody to fire at.
        if (t.order == Order::Support && !s.enemies(me, s.owner(t.at))) { bool there = false; for (auto& n : s.needs) there |= n.nation == me && apart(n.at, t.at) < 4000; if (!there && since > 6) continue; }
        ideas.push_back({t, Why::Plan, p.weight * 1.0});
    }
    const int sea = book->basin(here);
    if (war && !lost) {
        const Port& home = book->ports[size_t(q.home)];
        const double ours = strength(q);
        const auto& files = known[me];
        // How much of the strength in a sea is the enemy's, and how near his harbours one would be: nobody but submarines goes there lightly.
        const std::vector<double>& mine = shared_[me].mine;
        auto share = [&](int b) { return b < 0 || needs_.empty() ? 0.0 : needs_[me][size_t(b)] / (10.0 + needs_[me][size_t(b)] + mine[size_t(b)]); };
        auto danger = [&](Point p) {
            double near = 1e18;
            for (Point e : shared_[me].theirs) if (std::abs(e.x - p.x) < 1200000) near = std::min(near, apart(e, p) / 1852);
            // The weaker one fears the other's fleet there; everybody fears the mines, aircraft and submarines of a coast, the more the more a ship is worth.
            const int b = book->basin(p);
            const double much = b < 0 || needs_.empty() ? 0 : needs_[me][size_t(b)] / (needs_[me][size_t(b)] + 200.0);
            const double dear = q.kind == Kind::Battleship || q.kind == Kind::Carrier ? 95 : q.kind == Kind::Cruiser ? 70 : 50;
            return 60 * share(b) * std::exp(-near / 70) + dear * much * std::exp(-near / 120);
        };
        // Enemy ships he knows of: to be met at sea, or caught in their harbour.
        if ((major(q.kind) && c.knots >= 20) || q.kind == Kind::TorpedoBoat || q.kind == Kind::FastBoat) for (size_t o = 0; o < files.size() && o < squadrons.size(); ++o) {
            const Sight& f = files[o];
            if (f.hour < 0 || !s.enemies(me, squadrons[o].nation) || f.kind == uint8_t(Kind::Submarine)) continue;
            const int age = hour - f.hour;
            const bool port = f.flags & Sight::Port;
            if (age > (port ? 48 : 8)) continue;
            const double d = apart(here, f.at) / 1852;
            if (d > 320 || (f.flags & Sight::Peace && !port)) continue;
            // What it is worth he judges by its kind and number; what guards it by the guns on the shore he knows.
            static const double kinds[] = {900, 250, 160, 11, 5, 0, 3, 4, 3, 5, 4, 90, 3, 1};
            double theirs = kinds[std::min<int>(f.kind, 13)] * std::max<int>(1, f.ships);
            for (auto& b : batteries) if (!b.given && b.left > 100 && s.enemies(me, b.nation) && apart(b.at, f.at) < b.guns.range * 0.8) theirs += 9 * b.guns.number * std::pow(b.guns.calibre / 150.0, 2) * (port ? 1 : 0.5);
            if (q.kind <= Kind::Cruiser && theirs < 60 && !port) continue;             // too large for so little
            if (port) {                                         // and whoever else lies in that harbour
                bool first = true;
                for (size_t x = 0; x < files.size() && first; ++x) if (x != o && files[x].hour >= 0 && (files[x].flags & Sight::Port) && s.enemies(me, squadrons[x].nation) && apart(files[x].at, f.at) < 7000) first &= x > o, theirs += kinds[std::min<int>(files[x].kind, 13)] * std::max<int>(1, files[x].ships);
                if (!first) continue;                           // looked at already
            }
            const double odds = ours / std::max(0.5, theirs);
            if (odds < (port ? 0.45 : 0.9)) continue;
            const double value = 24 + 16 * std::min(1.5, odds) + 4 * std::log2(1 + theirs) - d * 0.12 - age * 1.0 - danger(f.at);
            if (port) { int at_ = -1; for (size_t p = 0; p < book->ports.size(); ++p) if (!book->ports[p].station && apart(book->ports[p].at, f.at) < 8000) at_ = int(p); if (at_ >= 0 && s.enemies(me, holder(s, book->ports[size_t(at_)]))) idea(Order::Strike, f.at, 0, Why::Enemy, value - 8, at_); }
            else idea(Order::Patrol, f.at, 25000, Why::Enemy, value);
        }
        // Troopships that have been seen: worth more than any warship of their size, to a cruiser as to a submarine that can be there in time.
        if (c.knots >= 20 || q.kind == Kind::Submarine) for (auto& v : voyages) if (v.open() && s.enemies(me, v.what.nation) && (v.seen >> me & 1) && hour - v.seenHour < 12) {
            // Headed off where it will be when he can be there, by the course that was reported; off a shore they lie for days. A submarine does not go far for them.
            const Convoy t{kTroops, v.id, false};
            const int most = q.kind == Kind::Submarine ? 6 : v.leg == Voyage::Landing ? std::min(40, v.until - hour) : 18;
            for (int h = 1; h <= most; ++h) {
                const Pose p = station(t, std::clamp(made(t, hour + h), 0.0, v.line.length), 0);
                const Point there{int32_t(p.x), int32_t(p.y)};
                if (apart(here, there) * 1.1 / 1852 > h * c.knots * (q.kind == Kind::Submarine ? 0.5 : 0.75)) continue;
                idea(Order::Patrol, there, 15000, Why::Enemy, 72 - h * 1.2 - danger(there) * (q.kind == Kind::Submarine ? 0 : 0.7));
                break;
            }
        }
        // His own army on an open shore: ships that are near lie off it until everybody is on land.
        if (q.kind == Kind::Destroyer || q.kind == Kind::Cruiser || q.kind == Kind::TorpedoBoat || q.kind == Kind::Escort) for (auto& v : voyages) if (v.leg == Voyage::Landing && v.what.shore && s.allied(me, v.what.nation)) if (const double d = apart(here, v.what.to) / 1852; d < 120) {
            const int w = book->water.nearest(v.what.to, 6);
            if (w >= 0) idea(Order::Patrol, book->water.middle(w), 8000, Why::Land, 72 - d * 0.2);
        }
        // Who is much the weaker in his sea does not show himself by day.
        const double open = std::max(0.0, share(sea) - 0.6) / 0.4 * (dark(here, 1800) ? 5 : 45);
        if (q.kind != Kind::Submarine) for (auto& i : ideas) if (i.task.order != Order::Stay && i.task.order != Order::Escape && i.task.order != Order::Move) i.value -= open;
        const size_t judged = ideas.size();
        // Guns for the army: whoever has them and is not needed for the fleet. Heavy old ships first; destroyers when nothing better offers.
        if (c.guns.calibre >= 100 && q.kind != Kind::Submarine) for (auto& n : s.needs) if (s.allied(me, n.nation)) {
            const double d = apart(here, n.at) / 1852;
            if (d > 250 || (major(q.kind) && c.knots > 25 && d > 120)) continue;
            const bool old = c.knots < 22 && c.guns.calibre >= 200;
            const double value = (old ? 62 : q.kind == Kind::Gunboat ? 45 : q.kind == Kind::Destroyer ? 34 : 20) + std::min(25.0, n.worth / 40.0) - d * 0.1 - danger(n.at) * 0.5;
            idea(Order::Support, n.at, 0, Why::Land, value);
        }
        // Submarines before his own coast, and mines.
        if (q.kind == Kind::Escort || q.kind == Kind::Minesweeper || q.kind == Kind::TorpedoBoat || q.kind == Kind::Destroyer) {
            for (size_t o = 0; o < files.size(); ++o) if (const Sight& f = files[o]; f.hour >= 0 && f.kind == uint8_t(Kind::Submarine) && s.enemies(me, squadrons[o].nation) && hour - f.hour < 24 && !(f.flags & Sight::Port)) if (const double d = apart(here, f.at) / 1852; d < 150) idea(Order::Hunt, f.at, 15000, Why::Enemy, 52 - d * (major(q.kind) ? 0.12 : 0.35) - (hour - f.hour) * 0.6 - danger(f.at));
            if (q.kind == Kind::Minesweeper) for (auto& m : mines) if (m.left > 0 && (m.known >> me & 1) && s.enemies(me, m.nation) && (!m.magnetic || sweepable())) if (const double d = apart(here, m.a) / 1852; d < 200) idea(Order::Sweep, {(m.a.x + m.b.x) / 2, (m.a.y + m.b.y) / 2}, 8000, Why::Mines, 58 - d * 0.08);
        }
        if (q.kind == Kind::Submarine && q.sea() && q.task.order != Order::Stay) {       // stays out while it can
            // Where nothing comes by a captain does not stay for ever: he goes and looks for the way they take.
            if (q.task.order == Order::Raid && hour % 24 / 3 == k % 8 && lot(k, 144, hour / 24) < 0.3f) if (const Point p = hunting(s, me, q.task.at); (p.x || p.y) && apart(p, q.task.at) > 20000) {
                Task t = q.task;
                t.at = p, t.reach = 25000;
                ideas.push_back({t, Why::Trade, 70});
            }
            ideas.push_back({q.task, Why(q.why), 50});
        }
        else if (q.sea() && q.task.order == Order::Lay && mined) ideas.push_back({q.task, Why(q.why), 66 + open * 0.8});            // mines on deck are laid, or brought home when somebody is in the way
        // Submarines go where the enemy's harbours are.
        if (q.kind == Kind::Submarine && !(q.sea() && q.task.order != Order::Stay)) {
            int best = -1; double v = 0;
            const int base = book->basin(home.at);
            for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& e = book->ports[p]; !e.station && e.size >= 3 && s.enemies(me, holder(s, e))) { const double d = apart(home.at, e.at) / 1852; const int b = book->basin(e.at); if (d > c.range * 0.3 || (b >= 0 && b != base && (book->basins[size_t(b)].closed || (base >= 0 && book->basins[size_t(base)].closed == 2)))) continue; if (const double w = e.size * (0.5 + lot(k, 102, int(p) + hour / 48 * 512)) / (1 + d / 900) * (ocean && b >= 0 && book->basins[size_t(b)].name == "Atlantic" ? 4 : 1); w > v) v = w, best = int(p); }
            // Large boats go out into the ocean where they can reach it: "the Channel as operations area must be reserved for small boats", and boats close to the coast "were less
            // successful than those in remote sea areas" (Dönitz's war log, October 1939).
            // Off the ways that lead there, clear of the harbours themselves and of narrow water, where the hunters are.
            const double far = ocean ? 450000 : 160000;
            for (int n = 0; best >= 0 && n < 28; ++n) {
                const Point e = book->ports[size_t(best)].lane.empty() ? book->ports[size_t(best)].at : book->ports[size_t(best)].lane.front();
                const int w = book->water.nearest({e.x + int32_t((lot(k, 103, n + hour / 24 * 16) - 0.5f) * 2 * far), e.y + int32_t((lot(k, 104, n + hour / 24 * 16) - 0.5f) * 2 * far)}, 3);
                if (w < 0) continue;
                const Point m = book->water.middle(w);
                bool clear = true;
                for (auto& o : book->ports) clear &= o.station || apart(o.at, m) > far * 0.3 || !s.enemies(me, holder(s, o));
                if (!clear || (ocean && n < 20 && (book->basin(m) < 0 || book->basins[size_t(book->basin(m))].name != "Atlantic"))) continue;
                idea(Order::Raid, m, 45000, Why::Trade, 48);
                break;
            }
        }
        // Mines before the enemy's harbours: small submarines at any time, destroyers in the long nights of winter. How often was set by the number of fields:
        // submarines laid some thirty in the four months, destroyers eight or nine.
        if (q.port >= 0 && c.mines > 0 && hull > 850 && (q.kind == Kind::Submarine ? lot(k, 110, hour / 48) < 0.14 + 0.22 * std::min(1.0, (hour - std::max(0, q.war)) / 1800.0) : q.kind == Kind::Destroyer && c.knots >= 33 && does(me, Conduct::ShipMines) && (calendar::monthOf(hour / 24) % 12 >= 9 || calendar::monthOf(hour / 24) % 12 <= 1) && ours > 15 && lot(k, 110, hour / 72) < 0.10f)) {
            int best = -1; double v = 0;
            for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& e = book->ports[p]; !e.station && e.size >= 3 && s.enemies(me, holder(s, e))) { const double d = apart(home.at, e.at) / 1852; const int b = book->basin(e.at); if (d > std::min(q.kind == Kind::Submarine ? 900 : 340, c.range * 3 / 10) || (b >= 0 && b != sea && book->basins[size_t(b)].closed)) continue; if (const double w = (0.4 + lot(k, 111, int(p) + hour / 72 * 512)) * e.size; w > v) v = w, best = int(p); }
            // On the ways that lead there; and by night, so that who rules the sea by day is feared less.
            if (best >= 0) if (const Point p = fairway(best, k); (p.x || p.y) && (q.kind == Kind::Submarine || [&] { const double there = hour % 24 + 3 + apart(home.at, p) * 1.15 / 1852 / (c.knots * 0.8); return there > 21 && there < 26.5; }())) idea(Order::Lay, p, 0, Why::Mines, 66 + (q.kind == Kind::Destroyer ? open * 0.8 : 0));
        }
        // Otherwise the sea before its own port: two ships' companies of three keep watch, the third rests.
        if (q.kind != Kind::Battleship && q.kind != Kind::Carrier && q.kind != Kind::Submarine && q.kind != Kind::CoastShip && q.kind != Kind::Minelayer && sea >= 0 && !needs_.empty() && needs_[me][size_t(sea)] > 0) {
            const Point mouth = home.lane.empty() ? home.at : home.lane.front();
            const double r = q.kind == Kind::FastBoat ? 25000 : q.kind == Kind::Cruiser ? 90000 : 50000;
            const double a = lot(k, 105, hour / 96) * 6.2832;
            if (const int w = book->water.nearest({int32_t(mouth.x + std::cos(a) * r), int32_t(mouth.y + std::sin(a) * r)}, 15); w >= 0) idea(q.kind == Kind::Escort || q.kind == Kind::Minesweeper ? Order::Hunt : Order::Patrol, book->water.middle(w), int(r / 2), Why::Home, (lot(k, 106, hour / 72) < 0.55f ? 36 : 18) * (1.15 - share(sea)));
        }
        // To another sea, where his navy is weaker against what is there. Seldom, and only what counts.
        if (major(q.kind) && q.port >= 0 && (hour / 24 + k) % 5 == 0 && (hour + k * 7) % 24 < 3 && sea >= 0 && !needs_.empty()) {
            auto want = [&](size_t b, double more) { return needs_[me][b] / (20 + mine[b] + more); };
            // Which harbour there: where the navy is at home already, before any trading port, however large.
            int best = -1;
            double most = 0;
            for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& e = book->ports[p]; !e.station && e.size >= 3 && holder(s, e) == me && int(p) != q.home) if (const int b = book->basin(e.at); b >= 0 && b != sea && book->basins[size_t(b)].closed != 1 && want(size_t(b), 0) > 0.6 && want(size_t(b), ours) > 1.6 * want(size_t(sea), 0)) {        // only where the enemy is not far the weaker already: the coast one leaves has ships to guard
                double here_ = e.size;
                for (auto& o : squadrons) if (o.nation == me && o.home == int(p) && !o.ships.empty()) here_ += strength(o);
                if (here_ > most) most = here_, best = int(p);
            }
            // One squadron at a time: the next looks again when this one's order counts.
            if (best >= 0) { auto& there = shared_[me].mine[size_t(book->basin(book->ports[size_t(best)].at))]; there += ours; }
            if (best >= 0) idea(Order::Move, book->ports[size_t(best)].at, 0, Why::Enemy, 58, best);
        }
        if (q.kind != Kind::Submarine) for (size_t i = judged; i < ideas.size(); ++i) if (ideas[i].task.order != Order::Move) ideas[i].value -= open;
    } else if (!war && !lost) {
        // Peace: a day at sea now and then, by daylight, before its own port.
        const Port& home = book->ports[size_t(q.home)];
        const Point mouth = home.lane.empty() ? home.at : home.lane.front();
        if (q.port >= 0 && hour % 24 >= 5 && hour % 24 <= 9 && q.kind != Kind::Auxiliary && lot(k, 107, hour / 24) < 0.05f) { const double a = lot(k, 108, hour / 24) * 6.2832; if (const int w = book->water.nearest({int32_t(mouth.x + std::cos(a) * 40000), int32_t(mouth.y + std::sin(a) * 40000)}, 12); w >= 0) idea(Order::Train, book->water.middle(w), 20000, Why::Peace, 60); }
        if (q.sea() && q.task.order == Order::Train && out < 30) idea(Order::Train, q.task.at, q.task.reach, Why::Peace, 40);
        if (q.sea() && q.task.order != Order::Train && q.task.order != Order::Stay && out < 60) ideas.push_back({q.task, Why::Peace, 50});
    }
    // What it is about already has the advantage: orders cost time, and nobody likes to be sent back and forth.
    for (auto& i : ideas) if (i.task.order == q.task.order && q.task.order != Order::Stay && (apart(i.task.at, q.task.at) < 60000 || i.task.port == q.task.port)) i.value += 12;
    for (auto& i : ideas) if (i.task.order != Order::Stay) i.value += (lot(q.ships[0], 109, int(i.task.order) + hour / 24 * 16) - 0.5f) * 14;
    size_t best = 0;
    for (size_t i = 1; i < ideas.size(); ++i) if (ideas[i].value > ideas[best].value) best = i;
    const Idea& w = ideas[best];
    if (w.task.order == Order::Stay && q.port >= 0) { q.task = {}, q.why = int16_t(w.why); return; }
    if (w.task.order == q.task.order && w.task.port == q.task.port && apart(w.task.at, q.task.at) < 6000) { q.why = int16_t(w.why); return; }
    // Steam is up in ships that expect a war; others need some hours. Submarines and boats are quick.
    const int steam = q.port < 0 ? 1 : w.why == Why::Plan ? 0 : major(q.kind) ? 3 : 1;
    if (w.task.order == Order::Support && q.sea() && q.path.size() < 2) q.path.clear(), q.limit.clear(), q.path = {here}, q.limit = {0}, q.gone = 0;
    set(k, w.task, w.why, steam);
}
}  // namespace navy
