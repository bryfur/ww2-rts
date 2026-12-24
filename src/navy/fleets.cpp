// Fleets: squadrons under one admiral with one order for all of them, a stretch of sea and what is to be done there. What each squadron does within that order is worked out
// here with the rules of staff.cpp: what is known, how strong it is, fuel and harm. A fleet without an order changes nothing at all. docs/sea-and-air.md.
#include "calendar.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include <cmath>
#include <set>

namespace navy {
namespace {
constexpr double kMile = 1852, kPi = 3.14159265358979;
template <class T> T by(Risk r, T careful, T usual, T any) { return r == Risk::Careful ? careful : r == Risk::Usual ? usual : any; }
bool major(Kind k) { return k <= Kind::Destroyer; }
// Strength by what a ship looks like, as Navy::think() has it.
constexpr double kLooks[] = {900, 250, 160, 11, 5, 0, 3, 4, 3, 5, 4, 90, 3, 1};
}  // namespace

const char* words(Charge c) {
    static const char* w[] = {"As its staff sees fit", "Seek battle", "Guard convoys", "Hunt submarines", "Close this sea", "Sink enemy trade", "Lay mines", "Sweep mines", "Cover a landing", "Stay in harbour as a threat"};
    return w[std::min(int(c), int(Charge::kCharges) - 1)];
}

// ---- A stretch of sea -----------------------------------------------------------------------------------------
double Waters::off(Point p) const {
    double best = 1e18;
    if (line.size() == 1) return apart(line[0], p);
    for (size_t i = 0; i + 1 < line.size(); ++i) {
        const double dx = double(line[i + 1].x) - line[i].x, dy = double(line[i + 1].y) - line[i].y, l = dx * dx + dy * dy;
        const double t = l > 0 ? std::clamp(((double(p.x) - line[i].x) * dx + (double(p.y) - line[i].y) * dy) / l, 0.0, 1.0) : 0;
        best = std::min(best, std::hypot(p.x - line[i].x - dx * t, p.y - line[i].y - dy * t));
    }
    return best;
}
Point Waters::middle() const {
    if (line.empty()) return {};
    double all = 0, at = 0;
    for (size_t i = 0; i + 1 < line.size(); ++i) all += apart(line[i], line[i + 1]);
    for (size_t i = 0; i + 1 < line.size(); ++i) {
        const double l = apart(line[i], line[i + 1]);
        if (at + l >= all / 2 && l > 0) { const double t = (all / 2 - at) / l; return {int32_t(line[i].x + (double(line[i + 1].x) - line[i].x) * t), int32_t(line[i].y + (double(line[i + 1].y) - line[i].y) * t)}; }
        at += l;
    }
    return line[0];
}
int Book::sea(Point p) const {
    int best = -1;
    double far = 1;                                             // in shares of its own reach
    for (size_t i = 0; i < seas.size(); ++i) if (const double d = seas[i].off(p) / seas[i].reach; d < far) far = d, best = int(i);
    return best;
}

int64_t Book::built(uint8_t nation, int day) const {
    const int year = calendar::dateOf(day).year;
    const Yard* best = nullptr;                                 // of that year, or the last one known before it
    for (auto& y : yards) if (y.nation == nation && y.year <= year && (!best || y.year > best->year)) best = &y;
    return best ? int64_t(best->tons) * 1000 / 365 : 0;
}

// ---- Who belongs to whom --------------------------------------------------------------------------------------
void Navy::muster() {
    auto takes = [&](const Book::Muster& m, const Squadron& q) {
        const int home = q.station >= 0 ? q.station : q.home;
        for (auto& [what, which] : m.takes) {
            if (what == "all") return true;
            if (home < 0) continue;
            const Port& p = book->ports[size_t(home)];
            if (what == "station" ? p.station : what == "port" ? p.name == which : what == "kind" ? !p.station && which == words(q.kind) : what == "name" ? q.name.rfind(which, 0) == 0 || std::any_of(q.ships.begin(), q.ships.end(), [&](int i) { return ships[size_t(i)].name == which; })
                : what == "sea" ? !p.station && book->basin(p.at) >= 0 && book->basins[size_t(book->basin(p.at))].name == which : what == "away" ? !p.station && p.power != q.nation : false) return true;
        }
        return false;
    };
    auto fleet = [&](uint8_t nation, const std::string& name) { for (size_t i = 0; i < fleets.size(); ++i) if (fleets[i].nation == nation && fleets[i].name == name) return int(i); return -1; };
    if (fleets.empty()) for (auto& m : book->musters) { Fleet f; f.name = m.name, f.admiral = m.admiral, f.nation = m.nation, f.base = m.base; fleets.push_back(std::move(f)); }
    std::array<bool, kNations> listed{};
    for (auto& m : book->musters) listed[m.nation] = true;
    for (Squadron& q : squadrons) {
        if (q.fleet >= 0 || q.ships.empty()) continue;
        for (auto& m : book->musters) if (m.nation == q.nation && takes(m, q)) { q.fleet = int16_t(fleet(q.nation, m.name)); break; }
        if (q.fleet >= 0) continue;
        if (listed[q.nation]) {                                 // a harbour the table does not name: with the fleet whose base is nearest
            double far = 1e18;
            const int home = q.station >= 0 ? q.station : q.home;
            for (size_t i = 0; i < fleets.size() && home >= 0; ++i) if (fleets[i].nation == q.nation && !fleets[i].own && fleets[i].base >= 0) if (const double d = apart(book->ports[size_t(fleets[i].base)].at, book->ports[size_t(home)].at); d < far) far = d, q.fleet = int16_t(i);
            continue;
        }
        int f = fleet(q.nation, "The Fleet");                   // a country without a table has one
        if (f < 0) { Fleet n; n.name = "The Fleet", n.nation = q.nation, f = int(fleets.size()), fleets.push_back(std::move(n)); }
        q.fleet = int16_t(f);
    }
    // Where it is at home: as the table says, or where most of it lies.
    for (size_t i = 0; i < fleets.size(); ++i) if (Fleet& f = fleets[i]; f.base < 0) {
        std::map<int, double> at;
        for (auto& q : squadrons) if (q.fleet == int(i) && !q.ships.empty() && q.home >= 0) at[q.home] += strength(q) + 1;
        double most = 0;
        for (auto& [p, v] : at) if (v > most) most = v, f.base = p;
    }
}
bool Navy::commanded() const {
    return !verdicts.empty() || std::any_of(fleets.begin(), fleets.end(), [](const Fleet& f) { return f.held || f.own || f.order.what != Charge::None; });
}
bool Navy::soundFleets() const {
    bool ok = true;
    for (auto& f : fleets) ok &= f.nation < kNations && f.base >= -1 && f.base < int(book->ports.size()) && f.order.what < Charge::kCharges && f.order.risk < Risk::kRisks && f.order.where.reach >= 0 && (f.order.where.reach == 0 || !f.order.where.line.empty());
    for (auto& q : squadrons) ok &= q.fleet >= -1 && q.fleet < int(fleets.size()) && (q.fleet < 0 || fleets[size_t(q.fleet)].nation == q.nation);
    for (auto& v : verdicts) ok &= v.squadron >= 0 && size_t(v.squadron) < squadrons.size();
    return ok;
}
int Navy::raise(uint8_t nation, const std::string& name, int base) {
    int at = -1;
    both([&](Navy& n) { Fleet f; f.name = name, f.nation = nation, f.base = base, f.own = true; n.fleets.push_back(std::move(f)), at = int(n.fleets.size()) - 1; });
    return at;
}
void Navy::hand(int k, int fleet, bool home) {
    if (k < 0 || size_t(k) >= squadrons.size() || fleet < 0 || size_t(fleet) >= fleets.size() || fleets[size_t(fleet)].nation != squadrons[size_t(k)].nation) return;
    both([&](Navy& n) {
        Squadron& q = n.squadrons[size_t(k)];
        q.fleet = int16_t(fleet), q.held = false;
        const int base = n.fleets[size_t(fleet)].base;
        if (!home || base < 0 || base == (q.station >= 0 ? q.station : q.home)) return;
        Task t;
        t.order = Order::Move, t.port = base;
        q.next = t, q.nextIn = int16_t(q.port < 0 ? 1 : 4), q.why = int16_t(Why::Player);
    });
}
void Navy::layUp(int k, int due) {
    both([&](Navy& n) {
        Ship& a = n.ships[size_t(k)];
        if (a.squadron >= 0) std::erase(n.squadrons[size_t(a.squadron)].ships, int32_t(k));
        a.squadron = -1, a.state = State::Refit, a.due = due;
    });
}
void Navy::secede(const std::vector<uint8_t>& go, uint8_t to) {
    if (std::none_of(go.begin(), go.end(), [](uint8_t g) { return g; })) return;
    both([&](Navy& n) {
        for (size_t k = 0, all = n.squadrons.size(); k < all; ++k) {
            std::vector<int32_t> leave;
            for (int32_t i : n.squadrons[k].ships) if (go[size_t(i)]) leave.push_back(i);
            if (leave.empty()) continue;
            size_t mine = k;
            if (leave.size() < n.squadrons[k].ships.size()) {   // the crews of one harbour do not agree
                Squadron q = n.squadrons[k];
                q.ships = leave, q.name = n.ships[size_t(leave[0])].name, q.kind = n.ships[size_t(leave[0])].kind;
                Squadron& old = n.squadrons[k];
                std::erase_if(old.ships, [&](int32_t i) { return go[size_t(i)] != 0; });
                old.kind = n.ships[size_t(old.ships[0])].kind;
                mine = n.squadrons.size(), n.squadrons.push_back(std::move(q));
            }
            Squadron& q = n.squadrons[mine];
            q.nation = to, q.fleet = -1, q.held = false, q.next = {}, q.nextIn = -1, q.war = -1, q.seen = -1;
            if (!q.sea()) q.task = {};
            for (int32_t i : leave) n.ships[size_t(i)].squadron = int32_t(mine);
        }
        for (size_t i = 0; i < n.ships.size() && i < go.size(); ++i) if (go[i]) n.ships[i].nation = to;
        for (auto& k : n.known) if (!k.empty()) k.resize(n.squadrons.size());
        n.muster();
    });
}
int Navy::detach(const std::vector<int>& list) {
    if (list.empty()) return -1;
    const int from = ships[size_t(list[0])].squadron;
    if (from < 0 || squadrons[size_t(from)].sea() || list.size() >= squadrons[size_t(from)].ships.size()) return from >= 0 && list.size() == squadrons[size_t(from)].ships.size() ? from : -1;
    for (int i : list) if (ships[size_t(i)].squadron != from) return -1;
    int made = -1;
    both([&](Navy& n) {
        Squadron q = n.squadrons[size_t(from)];
        q.ships = list, q.name = n.ships[size_t(list[0])].name, q.task = q.next = {}, q.nextIn = -1, q.path.clear(), q.limit.clear(), q.run.clear(), q.held = false;
        std::sort(q.ships.begin(), q.ships.end(), [&](int a, int b) { return n.ships[size_t(a)].tons > n.ships[size_t(b)].tons; });
        q.kind = n.ships[size_t(q.ships[0])].kind;
        Squadron& old = n.squadrons[size_t(from)];
        std::erase_if(old.ships, [&](int i) { return std::find(list.begin(), list.end(), i) != list.end(); });
        old.kind = n.ships[size_t(old.ships[0])].kind;
        made = int(n.squadrons.size());
        for (int i : list) n.ships[size_t(i)].squadron = made;
        n.squadrons.push_back(std::move(q));
        for (auto& k : n.known) if (!k.empty()) k.resize(n.squadrons.size());
    });
    return made;
}

// Whether a route can come near a stretch of sea at all: its box against the other's.
static bool beside(const Route& r, const Waters& w) {
    Point lo = w.line[0], hi = lo;
    for (Point p : w.line) lo = {std::min(lo.x, p.x), std::min(lo.y, p.y)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.y)};
    return r.hi.x >= lo.x - w.reach && r.lo.x <= hi.x + w.reach && r.hi.y >= lo.y - w.reach && r.lo.y <= hi.y + w.reach;
}

static bool through(const Route& r, const Waters& w) {          // its way leads through that stretch
    for (size_t i = 0; i + 1 < r.way.size(); ++i) for (int j = 0, parts = std::max(1, int(apart(r.way[i], r.way[i + 1]) / 25000)); j <= parts; ++j)
        if (w.has({int32_t(r.way[i].x + (double(r.way[i + 1].x) - r.way[i].x) * j / parts), int32_t(r.way[i].y + (double(r.way[i + 1].y) - r.way[i].y) * j / parts)})) return true;
    return false;
}

// ---- The order ------------------------------------------------------------------------------------------------
bool Navy::suits(const Squadron& q, Charge c) const {
    int asw = 0, mines = 0, guns = 0;
    for (int i : q.ships) if (ships[size_t(i)].fit()) { const Class& t = book->classes[size_t(ships[size_t(i)].type)]; asw += t.asw, mines += t.mines + ships[size_t(i)].mines, guns = std::max<int>(guns, t.guns.calibre); }
    const bool boat = q.kind == Kind::Submarine, slow = q.kind == Kind::Auxiliary || q.kind == Kind::Merchant || q.kind == Kind::Gunboat || q.kind == Kind::Minelayer || q.kind == Kind::Minesweeper;
    switch (c) {
    case Charge::Battle: return major(q.kind) || q.kind == Kind::TorpedoBoat || q.kind == Kind::FastBoat || boat;
    case Charge::Convoys: return !boat && !slow && q.kind != Kind::FastBoat && q.kind != Kind::CoastShip;
    case Charge::Hunters: return !boat && asw > 0 && q.kind != Kind::Battleship;
    case Charge::Blockade: return !boat && !slow && q.kind != Kind::FastBoat;
    case Charge::Raid: return boat || major(q.kind) || q.kind == Kind::TorpedoBoat || q.kind == Kind::FastBoat;
    case Charge::Lay: return mines > 0;
    case Charge::Sweep: return q.kind == Kind::Minesweeper;
    case Charge::Landing: return !boat && (guns >= 100 || asw > 0) && q.kind != Kind::Auxiliary;
    case Charge::Threat: return !boat;
    default: return true;
    }
}

// There, some time on the spot and back, on nine tenths of its fuel; the way by sea is longer than the line, a seventh in the mean. The small submarines were out for some ten days, at five or six knots:
// they stay within 900 km of where they are, whatever their tanks would do [ours]. So those of 250 tons are not sent to the ocean.
bool Navy::reaches(const Squadron& q, const Waters& w, Point here) const {
    const Class& c = book->classes[size_t(ships[size_t(q.ships[0])].type)];
    const double off = std::max(0.0, w.off(here) - w.reach);
    if (q.kind == Kind::Submarine && !(c.range > 5000 && c.torpedoes > 8) && off > 900000 && q.port >= 0) return false;
    return off * 1.15 / kMile * 2.2 <= c.range;
}

std::vector<Navy::Lane> Navy::lanes(const Waters& w, uint8_t nation, bool his, const Shore& s) const {
    std::vector<Lane> out;
    if (!w) return out;
    for (size_t k = 0; k < book->routes.size() && k < traffic.size(); ++k) {
        const Route& r = book->routes[k];
        if (r.ships <= 0 || r.way.size() < 2 || r.kind == Route::Ferry || !beside(r, w) || traffic[k].why == uint8_t(Stop::War) || traffic[k].why == uint8_t(Stop::Lost)) continue;
        bool counts = false;
        for (int e = 0; e < 2; ++e) if (const uint8_t n = r.ends[e] >= 0 ? holder(s, book->ports[size_t(r.ends[e])]) : r.nations[e]) counts |= his ? s.enemies(nation, n) : s.allied(nation, n);
        if (his) for (uint8_t f : r.flags) counts |= s.enemies(nation, f);
        if (!counts) continue;
        for (size_t i = 0; i + 1 < r.way.size(); ++i) {
            const double l = apart(r.way[i], r.way[i + 1]);
            const int parts = std::max(1, int(l / 25000));
            for (int j = 0; j < parts; ++j) {
                const double t = (j + 0.5) / parts;
                const Point p{int32_t(r.way[i].x + (double(r.way[i + 1].x) - r.way[i].x) * t), int32_t(r.way[i].y + (double(r.way[i + 1].y) - r.way[i].y) * t)};
                if (w.has(p) && book->water.open(p)) out.push_back({p, std::max(1, r.ships * std::max<int>(50, traffic[k].open) / 1000)});
            }
        }
    }
    return out;
}
int Navy::trade(const Waters& w, uint8_t nation, bool his, const Shore& s, int* heavy, int* any, bool own) const {
    int all = 0, whole = 0;
    double weight = 0;
    if (w) for (size_t k = 0; k < book->routes.size() && k < traffic.size(); ++k) {
        const Route& r = book->routes[k];
        if (r.ships <= 0 || r.kind == Route::Ferry || !beside(r, w) || traffic[k].why == uint8_t(Stop::War) || traffic[k].why == uint8_t(Stop::Lost)) continue;
        bool counts = false;
        for (int e = 0; e < 2; ++e) if (const uint8_t n = r.ends[e] >= 0 ? holder(s, book->ports[size_t(r.ends[e])]) : r.nations[e]) counts |= his ? s.enemies(nation, n) : own ? n == nation : s.allied(nation, n);
        if ((counts || any) && through(r, w)) whole += 2 * r.ships * traffic[k].open / 1000;
        if (counts && through(r, w)) all += 2 * r.ships * traffic[k].open / 1000, weight += 2.0 * r.ships * traffic[k].open / 1000 * r.tons / 4500; // there and back
    }
    if (heavy) *heavy = int(weight);
    if (any) *any = whole;
    return all;
}
Point Navy::post(const Waters& w, const std::vector<Lane>& on, int who, int every) const {
    const int when = hour / std::max(1, every);
    if (!on.empty()) {
        double all = 0;
        for (auto& l : on) all += std::sqrt(double(l.ships));
        double x = lot(who, 160, when) * all;
        for (auto& l : on) if ((x -= std::sqrt(double(l.ships))) <= 0) return l.at;
        return on.back().at;
    }
    double length = 0;
    for (size_t i = 0; i + 1 < w.line.size(); ++i) length += apart(w.line[i], w.line[i + 1]);
    for (int n = 0; n < 16; ++n) {
        Point p = w.line[0];
        double at = lot(who, 161, when * 16 + n) * length;
        for (size_t i = 0; i + 1 < w.line.size(); ++i) { const double l = apart(w.line[i], w.line[i + 1]); if (at <= l && l > 0) { p = {int32_t(w.line[i].x + (double(w.line[i + 1].x) - w.line[i].x) * at / l), int32_t(w.line[i].y + (double(w.line[i + 1].y) - w.line[i].y) * at / l)}; break; } at -= l; }
        const double a = lot(who, 162, when * 16 + n) * 2 * kPi, r = std::sqrt(lot(who, 163, when * 16 + n)) * w.reach * 0.7;
        const Point q{int32_t(p.x + std::cos(a) * r), int32_t(p.y + std::sin(a) * r)};
        if (book->water.open(q)) return q;
    }
    const int near = book->water.nearest(w.middle(), 60);
    return near >= 0 ? book->water.middle(near) : w.middle();
}

Navy::Estimate Navy::consider(int fleet, const Standing& o, const Shore& s) const {
    Estimate e;
    if (fleet < 0 || size_t(fleet) >= fleets.size()) return e.no = "there is no such fleet", e;
    const Fleet& f = fleets[size_t(fleet)];
    const bool stays = o.what == Charge::Threat || o.what == Charge::None;
    if (!stays && !o.where) return e.no = "choose a stretch of sea", e;
    const Point goal = o.where ? o.where.middle() : Point{};
    double far = 1e18;
    int from = -1;
    for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.fleet == fleet && !q.ships.empty()) {
        const int n = fit(q);
        e.all += n;
        if (q.station >= 0 || !n || !suits(q, o.what)) { ++e.other; continue; }
        const Point here = q.port >= 0 ? book->ports[size_t(q.port)].at : along(q, q.gone);
        const double d = stays ? 0 : std::max(0.0, o.where.off(here) - o.where.reach);
        if (!stays && !reaches(q, o.where, here)) { ++e.other; continue; }       // it could not come back
        e.fit += n, ++e.squadrons, e.ours += strength(q);
        if (d < far) far = d, from = int(k);
    }
    if (!e.squadrons) return e.no = e.all ? "none of its ships can do that there" : "it has no ships", e;
    if (stays) { e.ok = true; return e; }
    const Squadron& q = squadrons[size_t(from)];
    Water::Ship a;
    for (int i : q.ships) if (const Ship& x = ships[size_t(i)]; x.fit()) { const Class& c = book->classes[size_t(x.type)]; a.length = std::max(a.length, c.length), a.draught = std::max(a.draught, c.draught); }
    a.shut = shut(s, f.nation);
    const auto avoid = shun(s, f.nation, a.draught);
    a.avoid = &avoid;
    const Point go = q.port >= 0 ? (book->ports[size_t(q.port)].lane.empty() ? book->ports[size_t(q.port)].at : book->ports[size_t(q.port)].lane.front()) : along(q, q.gone);
    Point to = goal;
    if (!book->water.open(to)) { const int near = book->water.nearest(to, 60); if (near < 0) return e.no = "there is no water there", e; to = book->water.middle(near); }
    e.way = book->water.way(go, to, a);
    if (e.way.empty()) return e.no = "there is no way there by sea", e;
    double l = 0;
    for (size_t i = 0; i + 1 < e.way.size(); ++i) l += apart(e.way[i], e.way[i + 1]);
    l = std::max(0.0, l - o.where.reach);
    const Class& c = book->classes[size_t(ships[size_t(q.ships[0])].type)];
    e.hours = int((q.port >= 0 ? std::max(3, q.rest - hour) : 1) + l / kMile / std::max(1, knots(q, false)));
    e.trips = std::max(0, int((c.range * 0.8 - 2 * l / kMile) / std::max(1, knots(q, false))));
    const bool guards = o.what == Charge::Convoys || o.what == Charge::Hunters || o.what == Charge::Sweep || o.what == Charge::Landing;
    e.ships = trade(o.where, f.nation, !guards, s, nullptr, &e.any);
    if (f.nation < known.size()) for (size_t k = 0; k < known[f.nation].size() && k < squadrons.size(); ++k) if (const Sight& x = known[f.nation][k]; x.hour >= 0 && s.enemies(f.nation, squadrons[k].nation) && o.where.has(x.at, 60000)) {
        if (Kind(x.kind) == Kind::Submarine) e.boats += !(x.flags & Sight::Port) && hour - x.hour < 120;
        else if ((x.flags & Sight::Port) || hour - x.hour < 48) e.theirs += kLooks[std::min<int>(x.kind, 13)] * std::max<int>(1, x.ships);
    }
    for (auto& m : mines) if (m.left > 0 && m.known.has(f.nation) && s.enemies(f.nation, m.nation) && o.where.has(m.a)) ++e.fields, e.magnetic += unswept(m);
    e.ok = true;
    return e;
}
void Navy::assign(int fleet, const Standing& o, bool his) {
    if (fleet < 0 || size_t(fleet) >= fleets.size()) return;
    both([&](Navy& n) {
        Fleet& f = n.fleets[size_t(fleet)];
        if (!his && f.held) return;
        if (!(f.order == o)) f.since = n.hour, f.count = {};
        f.order = o, f.held = his || f.held;
        // Who has a word of its own from the player keeps it; the others look at the new order at once, those in harbour when they are ready.
        for (size_t k = 0; k < n.squadrons.size(); ++k) if (Squadron& q = n.squadrons[k]; q.fleet == fleet && !q.held && q.nextIn >= 0 && q.next.order != Order::Move) q.nextIn = -1;
    });
}
void Navy::leave(int fleet) {
    if (fleet >= 0 && size_t(fleet) < fleets.size()) both([&](Navy& n) { Fleet& f = n.fleets[size_t(fleet)]; f.order = {}, f.held = false, f.since = -1, f.count = {}; });
}

// ---- What each squadron does within it ------------------------------------------------------------------------
bool Navy::serve(const Shore& s, int k, const Fleet& f, int hull, int engine, bool mined) {
    Squadron& q = squadrons[size_t(k)];
    const Standing& o = f.order;
    const uint8_t me = q.nation;
    if (!suits(q, o.what) || !s.war(me)) return false;          // in peace they do what they do in peace
    const Class& c = book->classes[size_t(ships[size_t(q.ships[0])].type)];
    const Point here = q.port >= 0 ? book->ports[size_t(q.port)].at : along(q, q.gone);
    const bool out = q.sea(), boat = q.kind == Kind::Submarine;
    auto stay = [&](Why w) {
        if (q.port >= 0) q.task = {}, q.why = int16_t(w);
        else if (q.task.order != Order::Stay) set(k, {}, w, 0);
        return true;
    };
    auto go = [&](Order what, Point at, int reach, Why w, int port = -1) {
        Task t;
        t.order = what, t.at = at, t.reach = reach, t.port = port;
        if (q.task.order == what && q.task.port == port && apart(q.task.at, at) < 6000) { q.why = int16_t(w); return true; }
        if (what == Order::Support && out && q.path.size() < 2) q.path.clear(), q.limit.clear(), q.path = {here}, q.limit = {0}, q.gone = 0;
        set(k, t, w, out ? 1 : major(q.kind) ? 3 : 1);
        return true;
    };
    // It could not come back from there: then its staff has better work for it.
    if (o.what != Charge::Threat && !reaches(q, o.where, here)) return false;
    if (!out) {
        const bool pressed = o.risk == Risk::Any && hull > 600 && engine > 600 && miles(q) > c.range * 6 / 10;
        if (hour < q.rest && !pressed) return stay(Why::Home);
        if (hull < by(o.risk, 850, 750, 500) || engine < by(o.risk, 800, 700, 500)) return stay(Why::Harm);
        // One in two, two in three or all of them are out at a time; those with a convoy are chosen when it sails.
        if (o.what != Charge::Threat && o.what != Charge::Convoys && o.what != Charge::Landing && (hour / 72 + k * 7) % 6 >= by(o.risk, 3, 4, 6)) return stay(Why::Home);
    }
    const auto& files = known[me];
    auto odds = [&](const Sight& x) {
        double ours = 0, theirs = kLooks[std::min<int>(x.kind, 13)] * std::max<int>(1, x.ships);
        for (auto& m : squadrons) if (m.fleet == q.fleet && !m.ships.empty() && m.station < 0 && m.kind != Kind::Submarine) { const Point p = m.port >= 0 ? book->ports[size_t(m.port)].at : along(m, m.gone); if (apart(p, here) < 60000) ours += strength(m); }
        for (auto& b : batteries) if (!b.given && b.left > 100 && s.enemies(me, b.nation) && apart(b.at, x.at) < b.guns.range * 0.8) theirs += 9 * b.guns.number * std::pow(b.guns.calibre / 150.0, 2) * (x.flags & Sight::Port ? 1 : 0.5);
        return ours / std::max(0.5, theirs);
    };
    // An enemy to be met, within the stretch or near it.
    auto prize = [&](double need, double most, int age, bool ports, bool boats) {
        const Sight* best = nullptr;
        double value = 0;
        for (size_t i = 0; i < files.size() && i < squadrons.size(); ++i) {
            const Sight& x = files[i];
            if (x.hour < 0 || !s.enemies(me, squadrons[i].nation) || (Kind(x.kind) == Kind::Submarine) != boats) continue;
            const bool port = x.flags & Sight::Port;
            if ((port && !ports) || hour - x.hour > (port ? 48 : age) || (x.flags & Sight::Peace && !port)) continue;
            const double d = apart(here, x.at);
            if (d > most || (o.where && !o.where.has(x.at, 60000)) || (!boats && odds(x) < need * (port ? 1.2 : 1))) continue;
            if (const double v = 10 + 4 * std::log2(1 + kLooks[std::min<int>(x.kind, 13)] * std::max<int>(1, x.ships)) - d / 40000 - (hour - x.hour) * 0.5; v > value) value = v, best = &x;
        }
        return best;
    };
    // Where it keeps watch: one point for the whole fleet when it looks for the enemy's, else each its own.
    const int crowd = 100000 + q.fleet;
    switch (o.what) {
    case Charge::Battle: {
        if (!boat) if (const Sight* x = prize(by(o.risk, 1.3, 0.85, 0.45), 900000, 12, o.risk != Risk::Careful, false)) {
            if (!(x->flags & Sight::Port)) return go(Order::Patrol, x->at, 25000, Why::Enemy);
            for (size_t p = 0; p < book->ports.size(); ++p) if (!book->ports[p].station && apart(book->ports[p].at, x->at) < 8000 && s.enemies(me, holder(s, book->ports[p]))) return go(Order::Strike, x->at, 0, Why::Enemy, int(p));
        }
        const Point at = boat ? post(o.where, {}, k, 24 * 6) : post(o.where, {}, crowd, 36);
        return go(Order::Patrol, at, boat ? 25000 : 30000, Why::Player);
    }
    case Charge::Convoys: {
        if (q.kind == Kind::Escort || q.kind == Kind::Destroyer || q.kind == Kind::TorpedoBoat) {        // escorts() sends them out to the convoys of that sea
            const bool sail = std::any_of(book->routes.begin(), book->routes.end(), [&](const Route& r) {
                const size_t i = size_t(&r - book->routes.data());
                return traffic[i].convoys >= 0 && traffic[i].open && beside(r, o.where) && std::any_of(r.nations, r.nations + 2, [&](uint8_t n) { return n && s.allied(me, n); }) && through(r, o.where);
            });
            if (sail && (q.kind != Kind::Escort || (hour / 72 + k) % 3)) return stay(Why::Trade);
            return go(Order::Hunt, post(o.where, lanes(o.where, me, false, s), k, 48), 20000, Why::Trade);       // no convoys yet, or too many of us: up and down the lanes
        }
        // The great ones cover the next convoy that comes through.
        double best = 1e18;
        Point to{};
        for (int r = 0; r < int(book->routes.size()); ++r) if (traffic[size_t(r)].convoys >= 0 && traffic[size_t(r)].open) {
            const Convoy c0{r, 0, false};
            if (!ours(s, me, c0)) continue;
            const double every = book->routes[size_t(r)].many() * 730.0 / std::max(1, book->routes[size_t(r)].ships), whole = book->routes[size_t(r)].length / pace(c0) / 3600;
            for (bool back : {false, true}) for (int64_t n = int64_t((hour - whole) / every) - 1; n <= int64_t((hour + 12) / every) + 1; ++n) for (int h : {8, 20}) {
                const Convoy v{r, n, back};
                if (n < 0 || sails(v) < traffic[size_t(r)].convoys || made(v, hour + h) < 0 || made(v, hour + h) > book->routes[size_t(r)].length) continue;
                const Pose p = station(v, made(v, hour + h), 0);
                const Point at{int32_t(p.x), int32_t(p.y)};
                if (o.where.has(at) && book->water.open(at) && apart(at, here) + h * 3000 < best) best = apart(at, here) + h * 3000, to = at;
            }
        }
        if (best > 1e17) return o.risk == Risk::Careful ? stay(Why::Trade) : go(Order::Patrol, post(o.where, lanes(o.where, me, false, s), crowd, 48), 30000, Why::Trade);
        return out && q.task.order == Order::Patrol && o.where.has(q.task.at) && (hour + k) % 12 ? true : go(Order::Patrol, to, 20000, Why::Trade);
    }
    case Charge::Hunters:
        if (const Sight* x = prize(0, 700000, 96, false, true)) return go(Order::Hunt, x->at, 15000, Why::Enemy);
        return go(Order::Hunt, post(o.where, lanes(o.where, me, false, s), k, 60), 25000, Why::Trade);
    case Charge::Blockade: {
        if (o.risk == Risk::Careful) if (const Sight* x = prize(0, 400000, 12, false, false); x && odds(*x) < 0.7) return stay(Why::TooStrong);
        if (const Sight* x = prize(by(o.risk, 1.3, 0.85, 0.45), 400000, 8, false, false)) return go(Order::Patrol, x->at, 25000, Why::Enemy);
        return go(Order::Patrol, post(o.where, lanes(o.where, me, true, s), k, 72), 35000, Why::Trade);
    }
    case Charge::Raid: {
        if (boat && ships[size_t(q.ships[0])].torpedoes <= 0) return stay(Why::Fuel);
        // He knows about where the lanes run, not where today's ships are, and these keep off the lanes of peace: in the ocean he looks for them up to 180 km to either side. Ours: with 90 km the boats of
        // September 1939, all sent to one lane, sank 71 ships in a month where history's sank 41.
        Point at = post(o.where, lanes(o.where, me, true, s), k, 24 * (boat ? 5 : 2));
        const double a = lot(k, 166, hour / 120) * 2 * kPi, r = lot(k, 167, hour / 120) * std::clamp(o.where.reach * 0.6, 40000.0, 180000.0);
        if (const Point off{int32_t(at.x + std::cos(a) * r), int32_t(at.y + std::sin(a) * r)}; book->water.open(off)) at = off;
        return go(Order::Raid, at, 40000, Why::Trade);
    }
    case Charge::Lay: {
        if (out) return q.task.order == Order::Lay && mined ? true : stay(Why::Home);
        // Mines come by rail, and are not without end. German destroyers laid some 2,000 off England from October 1939 to February 1940, in eleven nights [from memory of the usual histories]; the odds are ours.
        if (lot(k, 165, hour / 24) > by(o.risk, 0.06f, 0.12f, 0.25f)) return stay(Why::Mines);
        const Point to = post(o.where, lanes(o.where, me, true, s), k, 24);
        // Who lays them from the deck comes by night, between nine and half past two.
        if (!boat) if (const double there = std::fmod(hour % 24 + 3 + apart(here, to) * 1.15 / kMile / (c.knots * 0.8), 24); there < 21 && there > 2.5) return stay(Why::Mines);
        return go(Order::Lay, to, 0, Why::Mines);
    }
    case Charge::Sweep: {
        const Mines* best = nullptr;
        double near = 1e18;
        for (auto& m : mines) if (m.left > 0 && m.known.has(me) && s.enemies(me, m.nation) && (!m.magnetic || sweepable()) && o.where.has(m.a, 20000)) if (const double d = apart(m.a, here); d < near) near = d, best = &m;
        if (best) return go(Order::Sweep, {(best->a.x + best->b.x) / 2, (best->a.y + best->b.y) / 2}, 8000, Why::Mines);
        return go(Order::Sweep, post(o.where, lanes(o.where, me, false, s), k, 48), 15000, Why::Mines);
    }
    case Charge::Landing: {
        const Voyage* best = nullptr;
        for (auto& v : voyages) if (s.allied(me, v.what.nation) && (o.where.has(v.what.to, 40000) || (v.to >= 0 && o.where.has(book->ports[size_t(v.to)].at, 40000))) && (!best || v.leg > best->leg)) best = &v;
        if (best && best->leg == Voyage::Landing) { const int w = book->water.nearest(best->to >= 0 ? book->ports[size_t(best->to)].at : best->what.to, 8); if (w >= 0) return go(Order::Patrol, book->water.middle(w), 8000, Why::Land); }
        // Guns for whoever stands on that shore.
        if (c.guns.calibre >= 100) {
            const Need* need = nullptr;
            for (auto& n : s.needs) if (s.allied(me, n.nation) && o.where.has(n.at, 40000) && (!need || n.worth > need->worth)) need = &n;
            if (need) return go(Order::Support, need->at, 0, Why::Land);
        }
        if (best && best->leg == Voyage::Sailing && major(q.kind) && q.kind != Kind::Destroyer) {
            const Convoy v{kTroops, best->id, false};
            const Pose p = station(v, std::clamp(made(v, hour + 8), 0.0, best->line.length), 0);
            const Point at{int32_t(p.x), int32_t(p.y)};
            if (book->water.open(at)) return go(Order::Patrol, at, 15000, Why::Land);
        }
        return stay(Why::Land);                                 // with steam up; those who escort are sent by escorts()
    }
    case Charge::Threat:
        if (const Sight* x = prize(by(o.risk, 1.8, 1.3, 0.9), 450000, 6, false, false)) return go(Order::Patrol, x->at, 25000, Why::Enemy);
        return stay(Why::Player);
    default: return false;
    }
}

// ---- Trade under such an order --------------------------------------------------------------------------------
double Navy::grip(const Route& r, uint8_t nation, const Shore& s, int* whose) const {
    double through = 1;
    for (size_t i = 0; i < fleets.size(); ++i) if (const Fleet& f = fleets[i]; f.order.what == Charge::Blockade && s.enemies(f.nation, nation)) {
        double passes = 0;                                      // metres of the way within that stretch
        for (size_t j = 0; j + 1 < r.way.size(); ++j) if (f.order.where.has({(r.way[j].x + r.way[j + 1].x) / 2, (r.way[j].y + r.way[j + 1].y) / 2}) || f.order.where.has(r.way[j])) passes += apart(r.way[j], r.way[j + 1]);
        if (passes < 10000) continue;
        int there = 0;
        for (auto& q : squadrons) if (q.fleet == int(i) && q.sea() && q.kind != Kind::Submarine && f.order.where.has(along(q, q.gone), 15000)) ++there;
        if (!there) continue;
        // Each squadron on watch sees some 40 km to either side by day and stops what it sees; a ship under way for a day by three of them hardly gets by [ours].
        const double each = std::min(0.75, 0.25 + passes / 1.5e6);
        through *= std::pow(1 - each, there);
        if (whose) *whose = int(i);
    }
    return 1 - through;
}
void Navy::cruise(const Shore& s) {
    std::vector<Merchant> near;
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        const Fleet* f = charged(q);
        if (!f || (f->order.what != Charge::Raid && f->order.what != Charge::Blockade) || q.kind == Kind::Submarine || !q.sea() || !s.war(q.nation) || !fit(q) || (q.task.order != Order::Raid && q.task.order != Order::Patrol)) continue;
        const Pose p = lead(k, 1800);
        const Point here{int32_t(p.x), int32_t(p.y)};
        near.clear(), merchants(here, std::min(20000, sight(here, hour)) * (dark(here, 1800) ? 0.25 : 1), 1800, near);
        int done = 0;
        const double mine = strength(q);
        for (const Merchant& m : near) {
            if (done >= 2 || m.route >= int(book->routes.size()) || !prey(s, q.nation, m) || chance(k, 170, m.number * 128 + m.route) > 0.35f) continue;
            if (m.convoy >= 0) {                                // not before its escorts are dealt with
                double guard = 0;
                for (auto& e : squadrons) if (e.sea() && e.task.order == Order::Escort && e.task.squadron == code({m.route, m.convoy, m.back}) && apart(along(e, e.gone), here) < 25000) guard += strength(e);
                if (guard > mine * 0.6) continue;
            }
            ++done;
            // A blockade takes the enemy's own ships as prizes; a neutral is searched and sent into port with what she had for him, and no ship is lost.
            if (f->order.what == Charge::Blockade && !s.enemies(q.nation, m.flag)) { gone.push_back({m.route, m.number, hour, m.back}), ++traffic[size_t(m.route)].sunk, ++fleets[size_t(q.fleet)].count.stopped; continue; }
            sink(m, q.nation, f->order.what == Charge::Blockade ? Cause::Taken : Cause::Guns, 300 + int(chance(k, 171, m.number) * 3000), q.name, k);
        }
    }
}

// ---- When an hour is booked -----------------------------------------------------------------------------------
Navy::Men Navy::men(int i) const {
    const Ship* at = &ships[size_t(i)];
    for (auto& [k, w] : after_) if (k == i) at = &w;            // it goes down in this very hour
    const Ship& s = *at;
    Men m;
    m.aboard = book->classes[size_t(s.type)].men;
    if (s.kind == Kind::Submarine) m.aboard = std::min(m.aboard, 14 + s.tons / 25);          // 34 in a boat of 500 tons, 57 in one of 1,090
    m.dead = std::min<int>(m.aboard, s.dead);                   // of one that is afloat
    if (s.state != State::Sunk) return m;
    // How many come away from a ship that sinks: by what sank her and how fast, whether others were beside her, and how cold the water was. Ours, from the losses of 1939 to 1941 as the usual histories
    // tell them: Courageous 518 of 1,260 and Royal Oak 835 of 1,234 by torpedoes, Glorious nearly all of 1,200 far from help, Blücher some 300 of 2,000 close to the shore, Hood and Barham blown up.
    double share = s.cause == Cause::Torpedo ? 0.45 : s.cause == Cause::Mine ? 0.35 : s.cause == Cause::Bombs ? 0.35 : 0.5;
    if (s.kind == Kind::Submarine) share = s.cause == Cause::Charges ? 0.85 : 0.8;
    else {
        if ((s.kind == Kind::Battleship || s.kind == Kind::Cruiser) && lot(i, 180, 1) < 0.10f) share = 0.97;       // the magazines
        bool beside = false;
        if (s.squadron >= 0) beside = fit(squadrons[size_t(s.squadron)]) > 0;
        share *= s.shallow ? 0.4 : beside ? 0.75 : 1.35;
        const int month = calendar::monthOf(std::max(0, s.endHour) / 24) % 12;
        double lon, lat;
        map::unproject(s.end.x, s.end.y, lon, lat);
        if ((month >= 10 || month <= 3) && lat > 50) share *= 1.25;
    }
    share = std::clamp(share * (0.65 + 0.7 * lot(i, 181, 1)), 0.03, 0.99);
    m.dead = int(m.aboard * share);
    return m;
}
int Navy::crew(const Loss& l) const {
    if (l.kind != Kind::Merchant) return 0;
    // A tramp of 4,500 tons had some forty men, a large liner more. Of the crews of ships sunk by submarines in 1939 and 1940 about one in four was lost, by mines and guns fewer [rounded from what the British official history gives; the spread is ours].
    const Cause c = Cause(l.cause);
    const double men = 20 + l.tons / 220.0, share = c == Cause::Torpedo ? 0.25 : c == Cause::Mine ? 0.14 : c == Cause::Bombs ? 0.15 : c == Cause::Taken ? 0 : 0.08;
    return int(men * share * 2 * lot(l.hour, 182, l.tons) + 0.5);
}
void Navy::tally() {
    if (!commanded()) return;
    auto of = [&](int squadron) -> Fleet* { return squadron >= 0 && size_t(squadron) < squadrons.size() && charged(squadrons[size_t(squadron)]) ? &fleets[size_t(squadrons[size_t(squadron)].fleet)] : nullptr; };
    std::set<std::pair<int, int>> hit;
    for (auto& [i, a] : after_) if (a.state == State::Sunk && !ships[size_t(i)].gone()) {
        if (Fleet* f = of(a.squadron)) ++f->count.lost;
        for (auto& c : clashes) if (std::find(c.squadrons.begin(), c.squadrons.end(), a.squadron) != c.squadrons.end()) for (int o : c.squadrons) if (squadrons[size_t(o)].nation != a.nation) if (Fleet* f = of(o); f && f->nation != a.nation && hit.insert({squadrons[size_t(o)].fleet, i}).second) ++f->count.warships;
    }
    std::erase_if(verdicts, [&](const Verdict& v) { return hour - v.hour > 3; });
}
std::shared_ptr<Navy> Navy::light() {                           // a copy without what can be found again
    auto ways = std::move(ways_);
    auto far = std::move(far_);
    was_.reset(), ways_.clear(), far_.clear();
    auto c = std::make_shared<Navy>(*this);
    ways_ = std::move(ways), far_ = std::move(far);
    return c;
}
bool Navy::decide(int k, int second, bool away, const Shore& s) {
    if (!was_ || wasFor_ != hour || s.hour != hour || k < 0 || size_t(k) >= squadrons.size()) return false;
    auto said = verdicts;
    std::erase_if(said, [&](const Verdict& v) { return v.squadron == k; });
    said.push_back({k, hour, second, away});
    const auto back = was_;
    Navy n = *back;
    n.ways_ = std::move(ways_), n.far_ = std::move(far_);
    *this = std::move(n);
    was_ = back, wasFor_ = s.hour, verdicts = std::move(said), anew_ = true;
    plan(s);
    anew_ = false;
    return true;
}

// ---- What is worth doing --------------------------------------------------------------------------------------
std::vector<Navy::Advice> Navy::counsel(uint8_t nation, const Shore& s) const {
    std::vector<std::pair<double, Advice>> all;
    const bool war = s.war(nation);
    std::vector<uint8_t> taken(fleets.size());
    for (size_t i = 0; i < fleets.size(); ++i) taken[i] = fleets[i].nation != nation || fleets[i].order.what != Charge::None;
    // A sea behind narrows (basins.tsv) is for those who have their harbour in it, as for the staffs: nobody is told to send the Home Fleet into the Baltic.
    auto shutOut = [&](int fleet, const Waters& w) {
        const int there = book->basin(w.middle());
        if (there < 0 || !book->basins[size_t(there)].closed) return false;
        for (auto& q : squadrons) if (q.fleet == fleet && !q.ships.empty() && q.station < 0 && q.home >= 0 && book->basin(book->ports[size_t(q.home)].at) == there) return false;
        return true;
    };
    auto best = [&](const Waters& w, Charge c, bool boats) {    // the fleet with most ships for it within reach, that has no order yet; boats: a fleet of submarines, for the order goes to all it has
        int found = -1;
        double most = 0;
        for (size_t i = 0; i < fleets.size(); ++i) if (!taken[i] && !shutOut(int(i), w)) {
            double v = 0, whole = 0, under = 0;
            for (auto& q : squadrons) if (q.fleet == int(i) && !q.ships.empty() && q.station < 0 && q.home >= 0) {
                whole += fit(q), under += q.kind == Kind::Submarine ? fit(q) : 0;
                if (!suits(q, c) || (boats && q.kind != Kind::Submarine) || (c == Charge::Convoys && q.kind <= Kind::Cruiser)) continue;          // convoys are for the small ones: whose fleet is mostly that comes first; mines are laid in one night, as near as the staffs would go for it
                if (const double d = std::max(0.0, w.off(book->ports[size_t(q.home)].at) - w.reach) / 1852; d < (c == Charge::Lay && q.kind != Kind::Submarine ? 340 : 600)) v += double(fit(q)) / (1 + d / 120);
            }
            if (boats && under < whole / 2) continue;
            v *= v > 0 ? 0.3 + v / whole : 0;
            if (v > most) most = v, found = int(i);
        }
        return most >= 1.5 ? found : -1;
    };
    // The enemy's own coast is his: mines, aircraft and small craft close it to surface ships, unless next to nothing of his is in that sea. There nobody hunts his submarines, and the blockade is kept farther out, as in
    // both wars. His coast is where a great harbour of his is within 450 km, and the nearest of ours and our friends a third farther off than that [ours].
    std::vector<Point> havens;
    for (auto& p : book->ports) if (!p.station && p.size >= 3 && s.allied(nation, holder(s, p))) havens.push_back(p.at);
    auto coast = [&](const Waters& w) {
        if (!war || nation >= shared_.size()) return false;
        const int b = book->basin(w.middle());
        if (b >= 0 && size_t(b) < shared_[nation].mine.size() && nation < needs_.size() && size_t(b) < needs_[nation].size() && shared_[nation].mine[size_t(b)] > 8.0 * needs_[nation][size_t(b)]) return false;
        double his = 450000, mine = 1e18;
        for (Point p : shared_[nation].theirs) his = std::min(his, apart(p, w.middle()));
        for (Point p : havens) mine = std::min(mine, apart(p, w.middle()));
        return his < 450000 && mine > his * 1.33;
    };
    // A sea at a friend's door is his to guard, if he has a fleet: where a harbour of his is nearer by a third than any of ours, only cargoes of our own harbours call for our ships. Paris does not send its first escorts
    // into the Irish Sea.
    std::vector<uint8_t> sails(kNations);
    for (auto& f : fleets) if (f.nation < kNations) sails[f.nation] = 1;
    auto afar = [&](const Waters& w) {
        double mine = 1e18, his = 1e18;
        for (auto& p : book->ports) if (!p.station && p.size >= 2) {
            const uint8_t n = holder(s, p);
            if (n == nation) mine = std::min(mine, apart(p.at, w.middle()));
            else if (n < kNations && sails[n] && s.allied(nation, n)) his = std::min(his, apart(p.at, w.middle()));
        }
        return his * 1.33 < mine;
    };
    for (const Waters& w : book->seas) {
        Advice a;
        a.order.where = w, a.own = afar(w);
        int heavy = 0;                                          // counted by what they carry: a tanker is worth four colliers
        const int ours_ = trade(w, nation, false, s, &heavy, nullptr, a.own), b = book->basin(w.middle());
        int guards = 0;
        for (auto& q : squadrons) if (s.allied(nation, q.nation) && q.sea() && (q.task.order == Order::Escort || q.task.order == Order::Hunt || q.task.order == Order::Patrol) && q.kind != Kind::Submarine && w.has(along(q, q.gone))) guards += fit(q);
        for (auto& f : fleets) if (s.allied(nation, f.nation) && f.order.what != Charge::None && f.order.where && w.has(f.order.where.middle())) guards += 100;
        if (war && nation < known.size()) for (size_t k = 0; k < known[nation].size() && k < squadrons.size(); ++k) if (const Sight& x = known[nation][k]; x.hour >= 0 && Kind(x.kind) == Kind::Submarine && !(x.flags & Sight::Port) && hour - x.hour < 120 && s.enemies(nation, squadrons[k].nation) && w.has(x.at)) ++a.boats;
        for (auto& m : mines) a.fields += m.left > 0 && m.known.has(nation) && s.enemies(nation, m.nation) && !unswept(m) && w.has(m.a);
        a.ships = ours_, a.guards = guards;
        auto offer = [&](Charge c, double value, bool boats = false) { a.order.what = c, a.fleet = best(w, c, boats); if (a.fleet >= 0 && value > 8) all.push_back({value, a}); };
        if (guards < 100) {
            if (a.boats && !coast(w)) offer(Charge::Hunters, 10 + 9 * std::min(a.boats, 5) + heavy / 60.0 - guards);
            else if (heavy > 80) offer(Charge::Convoys, heavy / 25.0 - guards * 1.5);
            if (a.fields && ours_ > 40) offer(Charge::Sweep, 12 + 6 * std::min(a.fields, 4) + ours_ / 100.0);
        }
        if (!war) continue;
        const int theirs = trade(w, nation, true, s);
        a.ships = theirs;
        // The stronger one in that sea closes it; the weaker one sinks what he can with submarines, and lays mines with what is fast. Nobody is told to send his few great ships off the other's coast.
        const bool stronger = b >= 0 && nation < shared_.size() && size_t(b) < shared_[nation].mine.size() && !needs_.empty() && shared_[nation].mine[size_t(b)] > needs_[nation][size_t(b)];
        if (guards < 100 && theirs > 60) { if (stronger && !coast(w)) offer(Charge::Blockade, theirs / 22.0); else if (!stronger) offer(Charge::Raid, theirs / 22.0, true), offer(Charge::Lay, theirs / 30.0); }
    }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first > b.first; });
    std::vector<Advice> out;
    for (auto& [v, a] : all) if (!taken[size_t(a.fleet)]) { taken[size_t(a.fleet)] = 1, out.push_back(a); if (out.size() >= 3) break; }
    return out;
}
}  // namespace navy
