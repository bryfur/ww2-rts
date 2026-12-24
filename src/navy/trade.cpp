// Merchant ships. Nobody keeps a list of them: how many sail on a route is known, and where the how manieth of them is at any second
// follows from that. What the war does to them is kept: routes that stop, and those that were sunk.
#include "calendar.hpp"
#include "map/weather.hpp"
#include "navy.hpp"
#include <bit>
#include <cmath>

namespace navy {
namespace {
constexpr double kHunters = 10;                                 // squadrons on the stations of the Atlantic in September 1939, about
constexpr double kMile = 1852, kMonth = 730;                    // hours
uint32_t mix(uint32_t a, uint32_t b) { uint32_t h = a * 0x9e3779b1u ^ (b + 0x7f4a7c15u) * 0x85ebca77u; h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
float part(uint32_t h) { return float(h >> 8) / 16777216.0f; }
}  // namespace

const char* words(Stop s) {
    static const char* w[] = {"open", "closed by ice", "the two countries are at war", "stopped by the blockade", "a harbour is lost", "too dangerous"};
    return w[std::min(int(s), int(Stop::kStops) - 1)];
}

// Convoys. Every so many departures of a route leave in one hour instead, in columns, as soon as convoys are ordered: those already on
// their way finish it alone.
double Navy::sails(const Convoy& c) const {
    if (c.route == kTroops) { for (auto& v : voyages) if (v.id == c.number) return v.sails; return 1e9; }
    const Route& r = book->routes[size_t(c.route)];
    return (double(c.number) + part(mix(uint32_t(c.route) * 2 + c.back, 77))) * r.many() * kMonth / std::max(1, r.ships);
}
Pose Navy::station(const Convoy& c, double way, double port) const {
    const Route& r = line(c);
    if (r.way.size() < 2) return {};
    const double at = c.back ? r.length - way : way;
    size_t i = size_t(std::upper_bound(r.along.begin(), r.along.end(), at) - r.along.begin());
    i = std::clamp<size_t>(i, 1, r.way.size() - 1);
    const double from = r.along[i - 1], l = std::max(1.0, r.along[i] - from), k = at - from;
    // The whole convoy has one way of its own beside the lane.
    const double own = 2 * part(mix(uint32_t(c.number) * 2 + c.back, 78 + uint32_t(c.route))) - 1;
    auto angle = [&](size_t j) { const auto a = r.beside(j - 1, own), b = r.beside(j, own); return std::atan2(b.second - a.second, b.first - a.first); };
    auto wide = [&](size_t j) { return book->water.open(r.way[j - 1]) && book->water.open(r.way[j]) ? 1.0 : 0.25; };
    auto ease = [](double t) { t = std::clamp(t, 0.0, 1.0); return t * t * (3 - 2 * t); };
    // Bends are taken within two kilometres before and behind them, and columns close up before narrow water within five.
    double a = angle(i), w = wide(i);
    const double bend = std::min(2000.0, l / 2), close = std::min(5000.0, l / 2);
    auto blend = [&](size_t o, double off, double span, double& v, double other, bool turn) { (void)o; if (off < span) { double d = other - v; if (turn) d = std::remainder(d, 6.283185307179586); v += d * 0.5 * (1 - ease(off / span)); } };
    const double a0 = a, w0 = w;
    if (i > 1) { double v = a0; blend(i, k, bend, v, angle(i - 1), true), a = v; v = w0, blend(i, k, close, v, wide(i - 1), false), w = v; }
    if (i + 1 < r.way.size() && l - k < std::max(bend, close)) { double v = a; if (l - k < bend) v = a0, blend(i, l - k, bend, v, angle(i + 1), true), a = v; if (l - k < close) v = w0, blend(i, l - k, close, v, wide(i + 1), false), w = v; }
    const auto p = r.beside(i - 1, own), q = r.beside(i, own);
    const double t = k / l, side = (c.back ? -port : port) * w;
    Pose o;
    o.x = p.first + (q.first - p.first) * t - std::sin(a) * side, o.y = p.second + (q.second - p.second) * t + std::cos(a) * side;
    o.heading = float(c.back ? std::remainder(a + 3.141592653589793, 6.283185307179586) : a), o.speed = float(pace(c));
    return o;
}
bool Navy::guarded(const Convoy& c, double hours) const {
    const Route& r = line(c);
    if (r.way.size() < 2) return false;
    const double way = made(c, hours), off = r.home != c.back ? r.length - way : way;       // from the end where the escorts lie
    if (way <= -3000 || way >= r.length - 3000) return false;
    if (off < r.escorted) return true;
    // Farther out only where a fleet has been told to guard them.
    for (auto& f : fleets) if (f.order.what == Charge::Convoys && f.order.where && !r.way.empty()) { const Pose p = station(c, std::clamp(way, 0.0, r.length), 0); if (f.order.where.has({int32_t(p.x), int32_t(p.y)})) for (uint8_t n : r.nations) if (n && (n == f.nation || friends_[f.nation].has(n))) return true; }
    return false;
}

// `number` counts the departures of a route from the calendar's first hour; hours: now, from there. route -1 when she is not under way.
Merchant Navy::merchant(int route, int64_t number, bool back, double hours) const {
    const Route& r = book->routes[size_t(route)];
    Merchant m;
    const uint32_t h = mix(uint32_t(route) * 2 + back, uint32_t(number));
    const double every = kMonth / std::max(1, r.ships), left = (double(number) + 0.8 * part(h)) * every;
    m.speed = float(r.knots * (0.85 + 0.3 * part(mix(h, 1))) * kMile / 3600);
    if (const int32_t since = traffic[size_t(route)].convoys; since >= 0) {
        const int many = r.many(), rows = (many + r.columns - 1) / r.columns;
        const Convoy c{route, number / many, back};
        if (number >= 0 && sails(c) >= since) {
            const int place = int(number % many), column = place % r.columns, row = place / r.columns;
            const double way = made(c, hours) - row * kAstern;
            (void)rows;
            if (way < 0 || way > r.length) return m;
            const Pose p = station(c, way, (column - (r.columns - 1) * 0.5) * kColumns);
            m.x = p.x, m.y = p.y, m.heading = p.heading, m.speed = p.speed, m.convoy = int32_t(c.number);
            // Outward bound they part where the escorts turn back, each to a way of her own.
            if (r.leaves > 0 && r.home == back && way > r.leaves) {
                const double at = back ? r.length - way : way;
                size_t i = std::clamp<size_t>(size_t(std::upper_bound(r.along.begin(), r.along.end(), at) - r.along.begin()), 1, r.way.size() - 1);
                const double k = (at - r.along[i - 1]) / std::max(1.0, r.along[i] - r.along[i - 1]), own = 2 * part(mix(h, 2)) - 1, apart_ = std::clamp((way - r.leaves) / 200000, 0.0, 1.0), e = apart_ * apart_ * (3 - 2 * apart_);
                const auto a = r.beside(i - 1, own), b = r.beside(i, own);
                m.x += (a.first + (b.first - a.first) * k - m.x) * e, m.y += (a.second + (b.second - a.second) * k - m.y) * e, m.convoy = -1;
            }
            m.route = route, m.number = int(number), m.back = back;
            m.tons = int32_t(r.tons * (0.5 + 1.1 * part(mix(h, 3)))), m.flag = r.flags[mix(h, 4) % r.flags.size()], m.look = r.looks[mix(h, 5) % 3];
            return m;
        }
    }
    const double way = (hours - left) * 3600 * m.speed;
    if (way < 0 || way > r.length) return m;
    const double at = back ? r.length - way : way;
    size_t i = size_t(std::upper_bound(r.along.begin(), r.along.end(), at) - r.along.begin());
    i = std::clamp<size_t>(i, 1, r.way.size() - 1);
    const double k = std::clamp((at - r.along[i - 1]) / std::max(1.0, r.along[i] - r.along[i - 1]), 0.0, 1.0), own = 2 * part(mix(h, 2)) - 1;
    const auto a = r.beside(i - 1, own), b = r.beside(i, own);
    const double dx = b.first - a.first, dy = b.second - a.second;
    m.x = a.first + dx * k, m.y = a.second + dy * k;
    m.heading = std::atan2(float(back ? -dy : dy), float(back ? -dx : dx));
    m.route = route, m.number = int(number), m.back = back;
    m.tons = int32_t(r.tons * (0.5 + 1.1 * part(mix(h, 3)))), m.flag = r.flags[mix(h, 4) % r.flags.size()], m.look = r.looks[mix(h, 5) % 3];
    return m;
}

void Navy::merchants(Point p, double reach, double second, std::vector<Merchant>& out) const {
    const double hours = hour + second / 3600;
    for (int k = 0; k < int(book->routes.size()); ++k) {
        const Route& r = book->routes[size_t(k)];
        if (r.ships <= 0 || !traffic[size_t(k)].open || p.x + reach < r.lo.x || p.y + reach < r.lo.y || p.x - reach > r.hi.x || p.y - reach > r.hi.y) continue;
        // The part of the way that lies near: only who left at the right time can be on it.
        double from = 1e18, to = -1;
        for (size_t i = 0; i + 1 < r.way.size(); ++i) {
            const double dx = double(r.way[i + 1].x) - r.way[i].x, dy = double(r.way[i + 1].y) - r.way[i].y, l = dx * dx + dy * dy, t = l > 0 ? std::clamp(((double(p.x) - r.way[i].x) * dx + (double(p.y) - r.way[i].y) * dy) / l, 0.0, 1.0) : 0;
            const double off = std::hypot(p.x - r.way[i].x - dx * t, p.y - r.way[i].y - dy * t);
            const double wide = reach + 4000 + std::max({r.room[i].left, r.room[i].right, r.room[i + 1].left, r.room[i + 1].right});
            if (off >= wide) continue;
            const double at = r.along[i] + t * (r.along[i + 1] - r.along[i]), half = std::sqrt(wide * wide - off * off);
            from = std::min(from, std::max(r.along[i], at - half)), to = std::max(to, std::min(r.along[i + 1], at + half));
        }
        if (to < 0) continue;
        const double every = kMonth / r.ships, slow = r.knots * 0.85 * kMile, fast = r.knots * 1.15 * kMile;
        for (bool back : {false, true}) {
            const double a = back ? r.length - to : from, b = back ? r.length - from : to;       // metres since she sailed
            const int more = traffic[size_t(k)].convoys >= 0 ? r.many() : 0;       // who waits for a convoy, or sails before her own time
            for (int64_t n = int64_t((hours - b / slow) / every) - 1 - more; n <= int64_t((hours - a / fast) / every) + 1 + more; ++n) {
                // Of a route that has been cut only so many of a thousand sail.
                if (int(mix(uint32_t(k) * 977 + back, uint32_t(n)) % 1000) >= traffic[size_t(k)].open) continue;
                const Merchant m = merchant(k, n, back, hours);
                if (m.route < 0 || std::hypot(m.x - p.x, m.y - p.y) > reach) continue;
                bool lost = false;
                for (auto& g : gone) lost |= g.route == k && g.number == m.number && g.back == back;
                if (!lost) out.push_back(m);
            }
        }
    }
    for (auto& v : voyages) if (v.leg != Voyage::Gathering) for (int i = 0; i < v.ships; ++i) if (!(v.sunk >> i & 1)) if (const Merchant m = steamer(v, i, hours); std::hypot(m.x - p.x, m.y - p.y) <= reach) out.push_back(m);
}

bool Navy::does(uint8_t nation, Conduct c) const {
    const int days = book->conduct[nation][size_t(c)];
    return days >= 0 && nation < shared_.size() && shared_[nation].war >= 0 && hour - shared_[nation].war >= days * 24;
}
Point Navy::fairway(int port, int who) const {
    const Port& e = book->ports[size_t(port)];
    const Point mouth = e.lane.empty() ? e.at : e.lane.front();
    // Every stretch of a route within 45 km counts by the ships on it.
    struct Part { Point a, b; double most; };
    std::vector<Part> parts;
    double all = 0;
    for (size_t k = 0; k < book->routes.size(); ++k) {
        const Route& r = book->routes[k];
        if (!traffic[k].open || r.ships <= 0 || mouth.x + 45000 < r.lo.x || mouth.y + 45000 < r.lo.y || mouth.x - 45000 > r.hi.x || mouth.y - 45000 > r.hi.y) continue;
        for (size_t i = 0; i + 1 < r.way.size(); ++i) {
            const Point m{(r.way[i].x + r.way[i + 1].x) / 2, (r.way[i].y + r.way[i + 1].y) / 2};
            if (apart(m, mouth) > 45000 || !book->water.open(m)) continue;
            parts.push_back({r.way[i], r.way[i + 1], all += r.ships * std::sqrt(apart(r.way[i], r.way[i + 1]))});
        }
    }
    if (parts.empty()) return {};
    const double x = lot(who, 133, hour / 72) * all;
    for (auto& p : parts) if (p.most >= x) { const double k = lot(who, 134, hour / 72); return {int32_t(p.a.x + (double(p.b.x) - p.a.x) * k), int32_t(p.a.y + (double(p.b.y) - p.a.y) * k)}; }
    return {};
}

Point Navy::hunting(const Shore& s, uint8_t nation, Point from) const {
    Point best{};
    double far = 250000;
    for (size_t k = 0; k < book->routes.size(); ++k) {
        const Route& r = book->routes[k];
        bool his = false;
        for (uint8_t n : r.nations) his |= n && s.enemies(nation, n);
        if (!his || !traffic[k].open || r.ships < 40 || from.x + far < r.lo.x || from.y + far < r.lo.y || from.x - far > r.hi.x || from.y - far > r.hi.y) continue;
        for (size_t i = 0; i + 1 < r.way.size(); ++i) {
            const double dx = double(r.way[i + 1].x) - r.way[i].x, dy = double(r.way[i + 1].y) - r.way[i].y, l = dx * dx + dy * dy, t = l > 0 ? std::clamp(((double(from.x) - r.way[i].x) * dx + (double(from.y) - r.way[i].y) * dy) / l, 0.0, 1.0) : 0;
            const Point p{int32_t(r.way[i].x + dx * t), int32_t(r.way[i].y + dy * t)};
            if (const double d = apart(p, from); d < far && book->water.open(p)) far = d, best = p;
        }
    }
    return best;
}

int Navy::flow(const std::string& id) const {
    if (book) for (size_t k = 0; k < book->routes.size() && k < traffic.size(); ++k) if (book->routes[k].id == id) {
        auto share = [&](size_t i) { const Traffic& t = traffic[i]; const int sails = t.why == uint8_t(Stop::Ice) ? 1000 : t.open; return t.passed > 0 ? int64_t(sails) * std::max(0, t.passed - t.sunk) / t.passed : int64_t(sails); };
        int64_t all = share(k) * book->routes[k].ships, ships_ = book->routes[k].ships;
        for (size_t i = k + 1; i < book->routes.size(); ++i) if (book->routes[i].id == id + "~") all += share(i) * book->routes[i].ships, ships_ += book->routes[i].ships;       // who sails there alone
        return ships_ > 0 ? int(all / ships_) : int(share(k));
    }
    return -1;
}

Navy::Missing Navy::missing(const std::string& id) const {
    int64_t waits = 0, stopped = 0, sunk = 0, ships_ = 0;
    if (book) for (size_t k = 0; k < book->routes.size() && k < traffic.size(); ++k) if (book->routes[k].id == id || book->routes[k].id == id + "~") {
        const Traffic& t = traffic[k];
        const int64_t many = book->routes[k].ships, sails = t.why == uint8_t(Stop::Ice) ? 1000 : t.open;
        ships_ += many, (t.why == uint8_t(Stop::Danger) ? waits : stopped) += (1000 - sails) * many;
        if (t.passed > 0) sunk += sails * std::min(t.sunk, t.passed) / t.passed * many;
    }
    return ships_ ? Missing{int(waits / ships_), int(stopped / ships_), int(sunk / ships_)} : Missing{};
}

bool Navy::prey(const Shore& s, uint8_t hunter, const Merchant& m) const {
    if (s.enemies(hunter, m.flag)) return true;
    if (m.route >= int(book->routes.size())) return false;
    // A neutral bound for the enemy counts as his from the first weeks on, more and more; one that has nothing to do with him is let go.
    const Route& r = book->routes[size_t(m.route)];
    bool enemy = false;
    // It is whoever holds the harbour now that has the cargo; beyond the map, whose trade it is.
    for (int e = 0; e < 2; ++e) { const uint8_t n = r.ends[e] >= 0 ? holder(s, book->ports[size_t(r.ends[e])]) : r.nations[e]; enemy |= n && s.enemies(hunter, n); }
    return enemy && !s.allied(hunter, m.flag) && chance(m.number, 120, m.route) < 0.6f;
}

void Navy::sink(const Merchant& m, uint8_t by, Cause c, int second, const std::string& who, int squadron) {
    if (m.route == kTroops) hit(m, c);
    else gone.push_back({m.route, m.number, hour, m.back}), ++traffic[size_t(m.route)].sunk;
    losses.push_back({hour, m.flag, by, Kind::Merchant, m.tons, -1, uint8_t(c)});
    if (squadron >= 0 && charged(squadrons[size_t(squadron)])) { auto& n = fleets[size_t(squadrons[size_t(squadron)].fleet)].count; ++n.merchants, n.tons += m.tons; if (c == Cause::Taken) ++n.stopped; }
    if (m.convoy >= 0 && m.route != kTroops) for (auto& f : fleets) if (f.order.what == Charge::Convoys && f.order.where.has({int32_t(m.x), int32_t(m.y)}) && foes_[by].has(f.nation)) ++f.count.missed;
    // Her wireless says where it happened, and by what.
    if (squadron >= 0 && squadrons[size_t(squadron)].kind == Kind::Submarine) for (size_t n = 1; n < known.size(); ++n) if (known[n].size() > size_t(squadron) && foes_[by].has(n)) { Sight& f = known[n][size_t(squadron)]; f.hour = hour, f.at = {int32_t(m.x), int32_t(m.y)}, f.ships = 1, f.kind = uint8_t(Kind::Submarine), f.flags = 0; }
    const Point at{int32_t(m.x), int32_t(m.y)};
    blows.push_back({c == Cause::Mine ? Blow::Mine : c == Cause::Torpedo ? Blow::Torpedoed : Blow::Hit, int16_t(second), -1, at});
    static const std::array<std::pair<const char*, const char*>, 16> peoples = {{{"United Kingdom", "British"}, {"Germany", "German"}, {"Norway", "Norwegian"}, {"Sweden", "Swedish"}, {"Denmark", "Danish"}, {"Netherlands", "Dutch"}, {"France", "French"}, {"Finland", "Finnish"}, {"Poland", "Polish"}, {"Greece", "Greek"}, {"Belgium", "Belgian"}, {"Italy", "Italian"}, {"Soviet Union", "Soviet"}, {"Estonia", "Estonian"}, {"Latvia", "Latvian"}, {"Spain", "Spanish"}}};
    std::string flag = m.flag ? book->nations[m.flag] : "";
    for (auto& [a, b] : peoples) if (flag == a) flag = b;
    if (m.route == kTroops) {
        for (auto& v : voyages) if (v.id == m.convoy) {
            const std::string whose = " carrying troops of " + v.what.name, how = c == Cause::Mine ? "sunk by mines " : "sunk by " + who + " ";
            for (auto& n : coming) if (n.nation == m.flag && n.text.find(whose) != std::string::npos && (n.text.find(how) != std::string::npos || (c == Cause::Mine && n.text.find("sunk by a mine ") != std::string::npos))) {        // several of one hour are one report
                n.text = std::to_string((n.text[0] == 'A' ? 1 : std::atoi(n.text.c_str())) + 1) + " ships" + whose + " are " + how + place(n.at);
                return;
            }
            tell(second, at, m.flag, by, 2, "A ship" + whose + " is " + (c == Cause::Mine ? "sunk by a mine " : how) + place(at), squadron);
        }
        return;
    }
    tell(second, at, by, m.flag, 0, "A " + flag + (flag.empty() ? "" : " ") + "ship of " + std::to_string(m.tons / 100 * 100) + " tons " + (m.convoy >= 0 ? "in convoy " : "") + "is " + (c == Cause::Mine ? "sunk by a mine " : (c == Cause::Taken ? "taken by " : "sunk by ") + who + " ") + place(at), squadron);
}

std::vector<Navy::Sailing> Navy::convoys() const {
    std::vector<Sailing> out;
    for (int k = 0; k < int(book->routes.size()) && k < int(traffic.size()); ++k) {
        const Route& r = book->routes[size_t(k)];
        const int32_t since = traffic[size_t(k)].convoys;
        if (since < 0 || !traffic[size_t(k)].open || r.ships <= 0) continue;
        const double every = r.many() * kMonth / r.ships, whole = r.length / pace({k, 0, false}) / 3600;
        for (bool back : {false, true}) for (int64_t n = int64_t((hour - whole) / every) - 2; n <= int64_t(hour / every) + 1; ++n) {
            const Convoy c{k, n, back};
            const double way = made(c, hour);
            if (n < 0 || sails(c) < since || way < 0 || way > r.length || (r.leaves > 0 && r.home == back && way > r.leaves)) continue;
            Sailing v;
            v.name = r.names[back] + " to " + r.names[!back], v.at = station(c, way, 0), v.code = code(c), v.nations[0] = r.nations[0], v.nations[1] = r.nations[1];
            for (int i = 0; i < r.many(); ++i) v.ships += int(mix(uint32_t(k) * 977 + back, uint32_t(n * r.many() + i)) % 1000) < traffic[size_t(k)].open;
            for (auto& g : gone) v.ships -= g.route == k && g.back == back && g.number / r.many() == n;
            for (auto& q : squadrons) if (q.sea() && q.task.order == Order::Escort && q.task.squadron == v.code) v.escorts += fit(q);
            if (v.ships > 0) out.push_back(std::move(v));
        }
    }
    for (auto& y : voyages) if (y.leg == Voyage::Sailing) {
        const Convoy c{kTroops, y.id, false};
        Sailing v;
        v.name = y.what.name, v.at = station(c, std::clamp(made(c, hour), 0.0, y.line.length), 0), v.code = code(c), v.nations[0] = y.what.nation, v.ships = y.ships - std::popcount(y.sunk);
        for (auto& q : squadrons) if (q.sea() && q.task.order == Order::Escort && q.task.squadron == v.code) v.escorts += fit(q);
        out.push_back(std::move(v));
    }
    return out;
}
bool Navy::ours(const Shore& s, uint8_t nation, const Convoy& c) const {
    if (c.route == kTroops) { for (auto& v : voyages) if (v.id == c.number) return s.allied(nation, v.what.nation); return false; }
    if (c.route < 0 || c.route >= int(book->routes.size())) return false;
    for (uint8_t o : book->routes[size_t(c.route)].nations) if (o && s.allied(nation, o)) return true;
    return false;
}
int32_t Navy::convoyNear(Point at, double reach, Nations friends, std::string* name) const {
    std::vector<Merchant> near;
    merchants(at, reach, 0, near);
    const Merchant* best = nullptr;
    auto known_ = [&](const Merchant& m) {                      // only his own side's: where the enemy's are nobody has told him
        if (m.route == kTroops) { for (auto& v : voyages) if (v.id == m.convoy) return bool(friends.has(v.what.nation)); return false; }
        const auto& n = book->routes[size_t(m.route)].nations;
        return (n[0] && friends.has(n[0])) || (n[1] && friends.has(n[1]));
    };
    for (auto& m : near) if (m.convoy >= 0 && known_(m) && (!best || std::hypot(m.x - at.x, m.y - at.y) < std::hypot(best->x - at.x, best->y - at.y))) best = &m;
    if (!best) return 0;
    if (best->route == kTroops) { if (name) for (auto& v : voyages) if (v.id == best->convoy) *name = "the troopships of " + v.what.name; return code({kTroops, best->convoy, false}); }
    if (name) *name = "the convoy from " + book->routes[size_t(best->route)].names[best->back] + " to " + book->routes[size_t(best->route)].names[!best->back];
    return code({best->route, best->convoy, best->back});
}
std::string Navy::convoyed(const Squadron& q) const {
    if (q.task.order != Order::Escort || q.task.squadron >= -1) return "";
    const Convoy c = convoy(q.task.squadron);
    if (c.route == kTroops) { for (auto& v : voyages) if (v.id == c.number) return "the troopships of " + v.what.name; return ""; }
    const Route& r = book->routes[size_t(c.route)];
    return "a convoy from " + r.names[c.back] + " to " + r.names[!c.back];
}

double Navy::overland(const Shore& s, uint8_t nation, Point a, Point b) const {
    const int n = int(apart(a, b) / 40000);
    double d = 0;
    for (int i = 1; i < n; ++i) {
        const Point p{int32_t(a.x + (double(b.x) - a.x) * i / n), int32_t(a.y + (double(b.y) - a.y) * i / n)};
        if (!book->water.sea(book->water.at(p))) if (const uint8_t o = s.owner(p); o && !s.lets(nation, o)) d += 40000;
    }
    return d;
}

double Navy::farther(int port, Point p, uint64_t shut) const {
    const int w = book->water.nearest({int32_t(std::lround(p.x / 40000.0) * 40000), int32_t(std::lround(p.y / 40000.0) * 40000)}, 12);
    if (w < 0) return 1e9;
    const auto [i, fresh] = far_.try_emplace({port, w, shut}, 1e9);
    if (!fresh) return i->second;
    const Port& e = book->ports[size_t(port)];
    Water::Ship a;
    a.shut = shut;
    const auto way = book->water.way(e.lane.empty() ? e.at : e.lane.front(), book->water.middle(w), a);
    if (way.size() < 2) return i->second;
    double d = 0;
    for (size_t k = 0; k + 1 < way.size(); ++k) d += apart(way[k], way[k + 1]);
    return i->second = d;
}

void Navy::escorts(const Shore& s) {
    // Finds one more squadron for a convoy that needs it: ours, idle, sound, the nearest; sloops and old destroyers before the fleet's. only: of that fleet, whose order it is.
    auto send = [&](const Convoy& c, const uint8_t (&nations)[2], int most, double near, int only = -1) {
        int has = 0;
        for (auto& q : squadrons) has += q.task.order == Order::Escort && q.task.squadron == code(c);
        if (has >= most) return;
        const Route& r = line(c);
        const Pose m = station(c, std::clamp(made(c, hour + 8), 0.0, r.length), 0);
        const Point meet{int32_t(m.x), int32_t(m.y)};
        int best = -1;
        double far = only >= 0 ? 1100000 : has ? near : 480000;
        std::vector<std::pair<double, int>> some;               // by the straight line
        for (int j = 0; j < int(squadrons.size()); ++j) {
            const Squadron& q = squadrons[size_t(j)];
            if (q.held || q.port < 0 || q.task.order != Order::Stay || q.nextIn >= 0 || hour < q.rest || !(q.kind == Kind::Escort || q.kind == Kind::Destroyer || q.kind == Kind::TorpedoBoat) || !fit(q) || knots(q, true) < 14) continue;
            if (only >= 0 ? q.fleet != only : charged(q) && charged(q)->order.what != Charge::Convoys && !(charged(q)->order.what == Charge::Landing && c.route == kTroops)) continue;       // it has something else to do
            bool ours = false;
            for (uint8_t o : nations) ours |= o && s.war(q.nation) && s.allied(q.nation, o);
            if (!ours || miles(q) < 900) continue;
            bool sound = true;
            for (int i : q.ships) sound &= !ships[size_t(i)].fit() || (ships[size_t(i)].hull > 800 && ships[size_t(i)].engine > 750);
            if (const double d = apart(book->ports[size_t(q.port)].at, meet) + (q.kind == Kind::Escort ? 0 : knots(q, true) > 35 ? 180000 : 60000); sound && d < far) some.push_back({d, j});
        }
        std::sort(some.begin(), some.end());
        for (auto& [d, j] : some) if (d < far) {                // a straight line from Glasgow to the Forth is short, the way by sea leads round Scotland
            const Squadron& q = squadrons[size_t(j)];
            const double extra = d - apart(book->ports[size_t(q.port)].at, meet), way = extra + farther(q.port, meet, shut(s, q.nation));
            if (way < far) far = way, best = j;
        }
        if (best < 0) return;
        Squadron& q = squadrons[size_t(best)];
        q.task = {}, q.task.order = Order::Escort, q.task.squadron = code(c), q.why = int16_t(Why::Trade), q.task.from = has;
    };
    // First those whose fleet has been told to: every convoy that comes through its stretch of sea, with more of them the more that sea is worth to him.
    for (size_t i = 0; i < fleets.size(); ++i) if (const Fleet& f = fleets[i]; (f.order.what == Charge::Convoys || f.order.what == Charge::Landing) && s.war(f.nation)) {
        const int most = f.order.risk == Risk::Careful ? 2 : f.order.risk == Risk::Usual ? 3 : 4;
        for (auto& v : voyages) if (v.leg == Voyage::Sailing || (v.leg == Voyage::Loading && v.sails - hour <= 12)) if (f.order.where.has(v.what.to, 40000) || (v.to >= 0 && f.order.where.has(book->ports[size_t(v.to)].at, 40000))) { const uint8_t n[2] = {v.what.nation, 0}; send({kTroops, v.id, false}, n, most + 1, 0, int(i)); }
        if (f.order.what == Charge::Convoys) for (int k = 0; k < int(book->routes.size()); ++k) {
            const Route& r = book->routes[size_t(k)];
            const int32_t since = traffic[size_t(k)].convoys;
            if (since < 0 || !traffic[size_t(k)].open || !ours(s, f.nation, {k, 0, false})) continue;
            const double every = r.many() * kMonth / std::max(1, r.ships), whole = r.length / pace({k, 0, false}) / 3600;
            for (bool back : {false, true}) for (int64_t n = int64_t((hour - whole) / every) - 1; n <= int64_t((hour + 12) / every) + 1; ++n) {
                const Convoy c{k, n, back};
                if (n < 0 || sails(c) < since || !guarded(c, hour + 10)) continue;
                const Pose p = station(c, std::clamp(made(c, hour + 10), 0.0, r.length), 0);
                if (f.order.where.has({int32_t(p.x), int32_t(p.y)}, 60000) && (!guarded(c, hour) || made(c, hour) < 60000 || hour % 12 == int(i) % 12)) send(c, r.nations, most, 0, int(i));
            }
        }
    }
    // Troops before all else; then the convoys proper; colliers and the like have what is left.
    for (auto& v : voyages) if (v.leg == Voyage::Sailing || (v.leg == Voyage::Loading && v.sails - hour <= 12)) { const uint8_t n[2] = {v.what.nation, 0}; send({kTroops, v.id, false}, n, 2, 400000); }
    for (int turn = 0; turn < 2 * int(book->routes.size()); ++turn) {
        const int k = turn % int(book->routes.size());
        const Route& r = book->routes[size_t(k)];
        if ((r.kind == Route::Convoy || r.kind == Route::Ocean) != (turn < int(book->routes.size()))) continue;
        const int32_t since = traffic[size_t(k)].convoys;
        if (since < 0 || !traffic[size_t(k)].open) continue;
        const double every = r.many() * kMonth / std::max(1, r.ships), whole = r.length / pace({k, 0, false}) / 3600;
        for (bool back : {false, true}) for (int64_t n = int64_t((hour - whole) / every) - 1; n <= int64_t((hour + 12) / every) + 1; ++n) {
            const Convoy c{k, n, back};
            if (n < 0 || sails(c) < since) continue;
            // They are sent when it is about to leave, or will soon be where they go out to meet it.
            if (guarded(c, hour + 10) && (!guarded(c, hour) || made(c, hour) < 60000)) send(c, r.nations, 2, 120000);
        }
    }
}

bool Navy::shepherd(const Shore& s, int k) {
    Squadron& q = squadrons[size_t(k)];
    if (q.task.order != Order::Escort || q.task.squadron >= -1) return false;
    const Convoy c = convoy(q.task.squadron);
    const bool there = c.route == kTroops ? line(c).way.size() > 1 : c.route < int(book->routes.size()) && traffic[size_t(c.route)].convoys >= 0 && traffic[size_t(c.route)].open;
    // Who has been ordered to it by hand goes out to where its escort begins, however far that is; the staffs send somebody when it is near.
    bool soon = guarded(c, hour) || guarded(c, hour + 12);
    for (int h = 2; q.held && !soon && h <= 62; h += 4) soon = guarded(c, hour + h);
    if (q.sea() && c.route != kTroops && guarded(c, hour) && !guarded(c, hour + 1) && charged(q) && !q.task.from) ++fleets[size_t(q.fleet)].count.convoys;       // brought through
    if (!there || !soon || (q.sea() && guarded(c, hour) && !guarded(c, hour + 1))) { q.task = {}, q.why = int16_t(Why::Home); if (q.sea()) sail(s, k); return false; }
    const Route& r = line(c);
    // The first ones go ahead of it, the others on its side towards the enemy's coast, or what is taken for it.
    const double side = q.task.from ? (r.columns * 0.5 * kColumns + 900) : 0, ahead = q.task.from ? -600 : 1500;
    auto place = [&](double hours) { return station(c, std::clamp(made(c, hours) + ahead, 0.0, r.length), side); };
    const Pose end = place(hour + 1.0);
    const double fast = knots(q, true) * 0.9 * 1852;
    if (q.sea()) {
        const Point here = along(q, q.gone);
        const Pose now = place(hour);
        const double off = std::hypot(now.x - here.x, now.y - here.y), way = std::hypot(end.x - here.x, end.y - here.y);
        bool open = true;
        for (int j = 1; j < 8; ++j) open &= book->water.open({int32_t(here.x + (end.x - here.x) * j / 8), int32_t(here.y + (end.y - here.y) * j / 8)});
        if (off < 100 || (way < fast && open)) {                // on station, or there within the hour
            // What lies before it is dropped: from here it goes as the convoy does.
            double l = 0;
            size_t i = 0;
            while (i + 1 < q.path.size() && l + apart(q.path[i], q.path[i + 1]) < q.gone) l += apart(q.path[i], q.path[i + 1]), ++i;
            q.path.resize(std::min(q.path.size(), i + 1)), q.limit.resize(q.path.size());
            if (!(q.path.back() == here)) q.path.push_back(here), q.limit.push_back(0);
            l = span(q), q.gone = int32_t(l);
            q.run.clear(), q.run.push_back({0, q.gone});
            for (int j = 1; j <= 6; ++j) {
                const Pose p = place(hour + j / 6.0);
                const double t = j / 6.0, fade = off < 100 ? 1 : t;      // closing up, the difference shrinks
                const Point to{int32_t(p.x + (here.x - now.x) * (1 - fade) * (off < 100 ? 0 : 1)), int32_t(p.y + (here.y - now.y) * (1 - fade) * (off < 100 ? 0 : 1))};
                if (apart(q.path.back(), to) > 1) l += apart(q.path.back(), to), q.path.push_back(to), q.limit.push_back(0);
                q.run.push_back({j * 600, int32_t(l)});
            }
            q.knots = int16_t(std::max(1.0, (l - q.gone) / 1852 + 0.5));
            return true;
        }
    }
    // On the way to where it will be when they can be there.
    if (q.port >= 0 || q.path.size() < 2 || q.gone + 1 >= span(q) || (hour - q.sailed) % 6 == 5) {
        const Point here = q.port >= 0 ? book->ports[size_t(q.port)].at : along(q, q.gone);
        const double cruise = knots(q, true) * 0.6 * 1852;
        double when = hour + 1.0;
        for (; when < hour + 40; when += 1) { const Pose p = place(when); if (std::hypot(p.x - here.x, p.y - here.y) * 1.25 < cruise * (when - hour)) break; }
        const Pose p = place(when);
        const int near = book->water.nearest({int32_t(p.x), int32_t(p.y)});
        if (near < 0 || !head(s, k, book->water.open({int32_t(p.x), int32_t(p.y)}) ? Point{int32_t(p.x), int32_t(p.y)} : book->water.middle(near), -1)) q.task = {}, q.why = int16_t(Why::Home);
    }
    return false;
}

// Submarines on the ways of trade, step by step: seen, headed off, fired at, hit, sunk. What each step rests on stands beside it; none of these
// numbers was chosen by looking at how many ships are lost in the end.
void Navy::submarines(const Shore& s) {
    // B.d.U.'s war log, 21 January 1940: at least 25 % of all shots were failures of the torpedo, and those were 40.9 % of the shots that brought nothing.
    // So 61 % brought nothing and 39 % struck.
    constexpr float kStrikes = 0.39f;
    // Ours, from no figure: a tramp or tanker struck once sinks in five of six cases; a gun and charges do for an unarmed ship in four of five.
    constexpr float kFatal = 0.83f, kGun = 0.8f;
    // Ours, from speeds: seventeen knots on the surface head off a ship of nine from almost anywhere in sight, if nothing forces the boat under. Near
    // the enemy's coast something mostly does: "boats stationed immediately off the coast were less successful, too much hindered by patrol" (B.d.U., 2 October 1939).
    constexpr float kOpen = 0.7f, kCoast = 0.35f, kConvoy = 0.5f;
    std::vector<Merchant> near;
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        if (q.ships.empty() || !q.sea() || !s.war(q.nation) || q.kind != Kind::Submarine || (q.task.order != Order::Raid && q.task.order != Order::Patrol)) continue;
        if (!does(q.nation, Conduct::Unseen)) continue;
        // Who rules the sea stops ships and searches them; only the weaker one sinks them from below [as the orders were in 1939].
        const Pose p = lead(k, 1800);
        const Point here{int32_t(p.x), int32_t(p.y)};
        const int sea = book->basin(here);
        if (sea >= 0 && q.nation < shared_.size() && size_t(sea) < shared_[q.nation].mine.size() && !needs_.empty() && shared_[q.nation].mine[size_t(sea)] > needs_[q.nation][size_t(sea)]) continue;
        const int boat = q.ships[0];
        const Ship& a_ = ships[size_t(boat)];
        const bool ocean = book->classes[size_t(a_.type)].torpedoes > 8;
        if (!ships[size_t(boat)].fit() || will(boat).gone()) continue;
        // In a gale nobody can stand at the tower's sights or keep a boat at periscope depth: from strength 7 on, a mean of 14 metres a second.
        double wind = 0;
        if (weather()) { const map::Sky w = weather()->at(hour + 0.5, here.x, here.y); wind = std::hypot(w.windX, w.windY); }
        if (wind > 14) continue;
        // Where the enemy's aircraft and patrols come by, a boat is under water by day: it sees what a periscope sees, and nothing on the surface can be overtaken from there.
        // "Strong air activity all around England", "too much hindered by patrol" (B.d.U., 2 October 1939). How far that reaches is ours: 300 km from a harbour that counts.
        bool coast = false;
        for (Point e : shared_[q.nation].theirs) coast |= apart(e, here) < 300000;
        // From a tower four metres above the water: smoke as far as the air is clear, by night a shadow at a few kilometres. A convoy shows farther. Ours.
        const bool night = dark(here, 1800), under = coast && !night;
        const double clear = std::min(20000, sight(here, hour)), eye = night ? 5000 : under ? std::min(8000.0, clear) : clear * 0.9, many = night ? 8000 : under ? eye : eye * 1.3;
        near.clear(), merchants(here, many + 6000, 1800, near);
        std::vector<int32_t> told;                              // convoys met already in this hour
        auto fire = [&](const Merchant& m, int salvo, int n) {  // torpedoes at one ship; true: struck
            Ship& a = will(boat);
            const int shots = std::min<int>(a.torpedoes, m.tons > 4000 ? 2 : 1);
            bool hit = false;
            for (int o = 0; o < shots; ++o) hit |= chance(k, 124, n * 64 + salvo * 8 + o) < kStrikes * craft[q.nation].strikes;
            a.torpedoes = int16_t(a.torpedoes - shots);
            return hit && chance(k, 127, n * 8 + salvo) < kFatal;
        };
        for (const Merchant& m : near) {
            if (will(boat).gone()) break;
            const int second = 200 + int(chance(k, 122, m.number) * 3200);
            if (m.convoy < 0) {
                // One chance for each ship that comes into sight.
                if (std::hypot(m.x - p.x, m.y - p.y) > eye || !prey(s, q.nation, m)) continue;
                const Merchant was = merchant(m.route, m.number, m.back, hour - 0.5);
                if (was.route >= 0 && std::hypot(was.x - p.x, was.y - p.y) <= eye) continue;
                // By prize law she must be stopped, searched and her crew seen into boats. Near the enemy's coast that is "out of the question, owing to the patrols and the
                // proximity of the enemy bases" (B.d.U., October 1939). A neutral has a right to it for longer than an enemy.
                const bool warned = !does(q.nation, Conduct::Unwarned) || !s.war(m.flag);
                if (warned && (coast || night || wind > 10)) continue;      // nor by night, nor when no lifeboat can be put out
                if (chance(k, 121, m.number + m.route * 7) > (under ? kCoast : kOpen)) continue;
                // Where a whole fleet of boats lies on the lanes by order, ships are led round the place as well, once one has been reported there: half of them get clear [ours, as with convoys].
                if (charged(q)) if (const uint8_t whose = m.flag; whose < known.size()) if (const auto& files = known[whose]; size_t(k) < files.size() && files[size_t(k)].hour >= 0 && hour - files[size_t(k)].hour < 96 && apart(files[size_t(k)].at, here) < 200000 && chance(k, 129, m.number) < 0.5f) continue;
                Ship& a = will(boat);
                const bool gun = !night && !coast && a.shells >= 100 && book->classes[size_t(a.type)].guns.number && (a.torpedoes == 0 || chance(k, 123, m.number) < 0.4f);
                if (gun) { a.shells = int16_t(a.shells - 90); if (chance(k, 124, m.number * 64) < kGun) sink(m, q.nation, Cause::Guns, second, a.name, k); }
                else if (a.torpedoes > 0 && fire(m, 0, m.number)) sink(m, q.nation, Cause::Torpedo, second, a.name, k);
                continue;
            }
            const Convoy c{m.route, m.convoy, m.back};
            if (std::find(told.begin(), told.end(), code(c)) != told.end()) continue;
            told.push_back(code(c));
            const Route& r = line(c);
            const double middle = size(c) / std::max<int>(1, r.columns) * kAstern * 0.5;
            const Pose now = station(c, std::clamp(made(c, hour + 0.5) - middle, 0.0, r.length), 0), was = station(c, std::clamp(made(c, hour - 0.5) - middle, 0.0, r.length), 0);
            if (std::hypot(now.x - p.x, now.y - p.y) > many || std::hypot(was.x - p.x, was.y - p.y) <= many || !prey(s, q.nation, m)) continue;
            int by = 0;                                         // ships that watch over it
            for (auto& e : squadrons) if (e.sea() && e.task.order == Order::Escort && e.task.squadron == code(c) && std::hypot(along(e, e.gone).x - now.x, along(e, e.gone).y - now.y) < 20000) by += fit(e);
            // Who has sunk a ship or was seen is on the Admiralty's chart, and convoys are led round the place for some days. Half of them get clear [ours].
            uint8_t whose = 0;
            for (uint8_t n : r.nations) if (n && s.enemies(q.nation, n)) whose = n;
            if (const auto& files = known[whose]; size_t(k) < files.size() && files[size_t(k)].hour >= 0 && hour - files[size_t(k)].hour < 96 && apart(files[size_t(k)].at, here) < 200000 && chance(k, 129, m.convoy) < 0.5f) continue;
            if (ocean) tell(second, here, q.nation, m.flag, 0, a_.name + " sights a convoy " + place(here), k, boat, true);
            if (chance(k, 121, m.convoy + m.route * 7) > kConvoy * (under ? kCoast / kOpen : 1) * (1 - std::min(0.6f, 0.12f * float(by) * craft[whose].guards))) continue;
            // From one place two of its ships can be fired at, seldom more, before it is past.
            int done = 0;
            for (const Merchant& o : near) if (o.route == m.route && o.convoy == m.convoy && o.back == m.back && done < 2 && will(boat).torpedoes > 0 && std::hypot(o.x - now.x, o.y - now.y) < 6000 && chance(k, 128, o.number) < 0.25f) if (fire(o, ++done, o.number)) sink(o, q.nation, Cause::Torpedo, second + done * 40, ships[size_t(boat)].name, k);
            if (done && by && chance(k, 125, m.convoy) < (0.06f + 0.03f * float(std::min(by, 5))) * craft[whose].finds) {
                Ship& a = will(boat);
                a.hull = int16_t(std::max(80, a.hull - 150 - int(chance(k, 126, m.convoy) * 700)));
                tell(std::min(3599, second + 300), here, q.nation, m.flag, 1, a.name + " is damaged by depth charges " + place(here), k, boat, true);
            }
        }
    }
}

void Navy::prowl(const Shore& s) {
    // Mines from the air: a few seaplanes in some nights, against the harbours within their reach. Some 70 mines in the last ten days of November 1939.
    for (int k = 0; k < int(flights.size()); ++k) {
        Flight& f = flights[size_t(k)];
        if (hour % 24 != 22 || f.planes < 3 || !s.war(f.nation) || !does(f.nation, Conduct::AirMines) || s.enemies(f.nation, s.owner(f.at)) || lot(-1000 - k, 135, hour / 24) > 0.10f || sight(f.at, hour) < 5000) continue;
        int best = -1;
        double v = 0;
        for (size_t p = 0; p < book->ports.size(); ++p) if (const Port& e = book->ports[p]; !e.station && e.size >= 3 && s.enemies(f.nation, holder(s, e)) && apart(e.at, f.at) < f.reach * 1000.0) if (const double w = e.size * (0.4 + chance(-1000 - k, 136, int(p))); w > v) v = w, best = int(p);
        if (best < 0) continue;
        const Point at_ = fairway(best, -1000 - k);
        if ((!at_.x && !at_.y) || !dark(at_, 3000)) continue;
        const int n = std::max(1, f.planes / 2) * f.load;
        const double a = chance(-1000 - k, 137) * 6.2832, l = 2500;
        Nations told;
        for (int o = 1; o < here_; ++o) if (o == f.nation || s.allied(f.nation, uint8_t(o))) told.add(o);
        mines.push_back({f.nation, at_, {int32_t(at_.x + std::cos(a) * l), int32_t(at_.y + std::sin(a) * l)}, true, int16_t(n), int16_t(n), hour, told, false});
        tell(3000, at_, f.nation, holder(s, book->ports[size_t(best)]), 1, f.name + ": " + std::to_string(n) + " mines laid by aircraft " + place(at_), -1, -1, true);
        if (chance(-1000 - k, 138) < 0.15f) --f.planes;
    }
    // Bombers that look for merchant ships by day. What they find is mostly small and alone.
    std::vector<Merchant> near;
    for (const Planes& g : s.planes) {
        if (g.planes < 4 || g.torpedo || !does(g.nation, Conduct::AirTrade) || book->routes.empty() || chance(g.group, 139) > 0.35f) continue;
        const Route* on = &book->routes[std::min(book->routes.size() - 1, size_t(chance(g.group, 140) * float(book->routes.size())))];
        if (on->way.size() < 2) continue;
        Point p = on->way[std::min(on->way.size() - 1, size_t(chance(g.group, 141) * float(on->way.size())))];
        if (g.within) for (int n = 1; n < 24 && apart(p, g.about) > g.within; ++n) on = &book->routes[std::min(book->routes.size() - 1, size_t(chance(g.group, 140, n) * float(book->routes.size())))], p = on->way.empty() ? p : on->way[std::min(on->way.size() - 1, size_t(chance(g.group, 141, n) * float(on->way.size())))];
        if (g.within && apart(p, g.about) > g.within) continue;
        if (apart(p, g.at) > g.reach * 1000.0 || dark(p, 1800) || sight(p, hour) < 8000 || overland(s, g.nation, g.at, p) > kDeep) continue;
        near.clear(), merchants(p, 30000, 1800, near);
        int left = std::min<int>(g.planes, 9);
        for (const Merchant& m : near) {
            if (left < 3 || !prey(s, g.nation, m)) continue;
            left -= 3;
            const int second = 300 + int(chance(m.number, 142, m.route) * 3000);
            if (chance(m.number, 143, m.route) < 0.16 * g.quality / 100.0 * std::min(1.0, 2500.0 / m.tons)) sink(m, g.nation, Cause::Bombs, second, "aircraft");
        }
    }
}

void Navy::trade(const Shore& s) {
    for (int n = 0; n < here_; ++n) { foes_[size_t(n)] = s.foes[size_t(n)]; for (int o = 0; o < here_; ++o) if (s.foes[size_t(o)].has(n)) foes_[size_t(n)].add(o); }
    if (book->routes.empty()) return;
    // Every morning what the day has cost the merchant navy of each country, and what its submarines and mines report.
    if (hour % 24 == 7) {
        std::array<std::pair<int, int>, kNations> lost{}, taken{}, bombed{};
        for (size_t i = losses.size(); i-- > 0 && losses[i].hour >= hour - 24;) if (const Loss& l = losses[i]; l.kind == Kind::Merchant) {
            ++lost[l.nation].first, lost[l.nation].second += l.tons;
            if (l.by && l.cause != uint8_t(Cause::Mine)) { auto& t = (l.cause == uint8_t(Cause::Bombs) ? bombed : taken)[l.by]; ++t.first, t.second += l.tons; }
        }
        auto say = [&](int n, const std::pair<int, int>& v, const char* what) { if (v.first) tell(0, kNowhere, uint8_t(n), 0, 1, what + std::to_string(v.first) + (v.first > 1 ? " ships, " : " ship, ") + std::to_string((v.second + 50) / 100 * 100) + " tons", -1, -1, true); };
        for (int n = 1; n < here_; ++n) say(n, lost[size_t(n)], "Our merchant losses since yesterday: "), say(n, taken[size_t(n)], "Sunk by our submarines and raiders since yesterday, by their own count: "), say(n, bombed[size_t(n)], "Sunk at sea by our aircraft since yesterday, by their own count: ");
    }
    if (hour % 24 == 0 || hour == s.first()) {
        std::erase_if(gone, [&](const Gone& g) { return hour - g.hour > 24 * 40; });
        const int month = calendar::monthOf(hour / 24) % 12;
        for (size_t k = 0; k < book->routes.size(); ++k) {
            const Route& r = book->routes[k];
            Traffic& t = traffic[k];
            int open = 1000;
            Stop why = Stop::None;
            auto stop = [&](int most, Stop w) { if (most < open) open = most, why = w; };
            if (!(r.months >> month & 1)) stop(0, Stop::Ice);
            uint8_t now[2];
            for (int e = 0; e < 2; ++e) now[e] = r.ends[e] < 0 ? uint8_t(0) : holder(s, book->ports[size_t(r.ends[e])]);
            if (now[0] && now[1] && s.enemies(now[0], now[1])) stop(0, Stop::War);
            // A harbour with the enemy's squadrons watching before it.
            for (int e = 0; e < 2; ++e) if (now[e] && s.war(now[e])) for (auto& q : squadrons) if (q.task.order == Order::Block && q.sea() && s.enemies(q.nation, now[e]) && apart(q.task.at, book->ports[size_t(r.ends[e])].at) < 90000) stop(0, Stop::Blockade);
            // Who is at war with a stronger navy between him and the oceans: British and French patrols stop what is for Germany, and nine ships
            // in ten do not even try [ours]. Germany did the same to Poland in the Baltic from the first day. Norway's own waters they do not reach.
            for (int e = 0; e < 2; ++e) if (now[e] && s.war(now[e])) {
                double worst = 0;
                for (size_t i = 0; i < r.way.size(); i += 3) {
                    const int b = book->basin(r.way[i]);
                    if (b < 0 || needs_.empty() || book->basins[size_t(b)].name == "Skagerrak") continue;
                    double mine = 20;
                    if (now[e] < shared_.size() && size_t(b) < shared_[now[e]].mine.size()) mine += shared_[now[e]].mine[size_t(b)];
                    worst = std::max(worst, needs_[now[e]][size_t(b)] / (needs_[now[e]][size_t(b)] + mine));
                }
                const bool norway = r.id == "ore_narvik" || r.id == "ger_norway";         // inside the Leads as far as the Skagerrak
                if (worst > 0.6 && !norway) stop(int(1000 * std::max(0.05, (1 - worst) * 0.5)), Stop::Blockade);
                // Ships stay in port for the first days, until convoys are formed and orders are out.
            }
            // A fleet that has been told to close a sea stops what it sees there, whoever is the stronger. Norway's own waters it leaves alone as well.
            for (int e = 0; e < 2; ++e) if (now[e] && s.war(now[e]) && r.id != "ore_narvik" && r.id != "ger_norway") {
                int whose = -1;
                if (const double g = grip(r, now[e], s, &whose); g > 0.05) { fleets[size_t(whose)].count.stopped += int(r.ships * 2 * open / 1000 * g / 30 + 0.5); stop(int(open * (1 - g)), Stop::Blockade); }
            }
            // Convoys, when somebody who sinks ships is at war with whose trade it is.
            if (r.convoys >= 0) {
                int since = -1;
                for (uint8_t n : r.nations) if (n && s.war(n) && n < shared_.size() && shared_[n].war >= 0) since = std::max(since, shared_[n].war + r.convoys * 24);
                if (since < 0) t.convoys = -1;
                else if (t.convoys < 0) t.convoys = std::max(since, hour);
            }
            // At first ships wait for orders and for convoys: "merchant shipping traffic is at a low level", B.d.U. early in September 1939, "it will rise again about the
            // beginning of October". Britain's imports were 2.8 million tons in September 1939, 3.1, 3.5, 3.7 and 3.8 in January, of some 4.6 in peace (Hancock and Gowing, British War
            // Economy, chapter 4): so 600 of 1000 at first and two more each day, to 900, on the ocean; along the coast four weeks of it. Fitted to those five months.
            if (r.convoys >= 0) for (uint8_t n : r.nations) if (n && n < shared_.size() && s.war(n) && shared_[n].war >= 0) stop(r.kind == Route::Ocean ? std::min(900, 600 + (hour - shared_[n].war) / 12) : hour - shared_[n].war < 28 * 24 ? 600 : 1000, Stop::Danger);
            // Many losses, and owners and crews stay at home for a while.
            if (t.passed > 40 && t.sunk * 100 > t.passed * 12) stop(500, Stop::Danger);
            t.passed += r.ships * open / 1000 * 2 / 30, t.open = int16_t(open), t.why = uint8_t(why);
            if (hour / 24 % 30 == 0) t.passed /= 2, t.sunk /= 2;
        }
    }
    submarines(s);
    std::vector<Merchant> near;
    // Mines on the ways: ships that sail over a field. Fields the owners know of are marked or swept round.
    for (size_t i = 0; i < mines.size(); ++i) {
        Mines& f = mines[i];
        if (f.left <= 0) continue;
        const Point middle{(f.a.x + f.b.x) / 2, (f.a.y + f.b.y) / 2};
        const double l = std::max(1.0, apart(f.a, f.b));
        near.clear(), merchants(middle, l / 2 + 4500, 1800, near);
        for (const Merchant& m : near) {
            if (s.allied(f.nation, m.flag)) continue;
            // In an hour she makes some 17 km, so that seven in ten are counted once as they pass; ships on a fairway keep to some 7 km of water, and a line covers so much of it.
            const bool known = f.known.has(m.flag);
            const double over = 0.7 * std::min(1.0, l / 7000);
            // A contact mine is struck by a hull of 16 m and what drags at it; a magnetic one on the bottom goes off some ten metres to either side as well. Ours, from the size of ships.
            const double strikes = 1 - std::pow(1 - std::min(0.5, (f.magnetic ? 36 : 20) / l), int(f.left));
            // A danger that is known is marked and gone round; what cannot be swept for months has buoys and a channel of its own after some days. The few that stray into it are ours, by the fields of autumn 1939 of which it is told what each of them sank:
            // submarines' fields of about nine mines one ship in the mean, none to four; destroyers' of 60 to 290 between two and thirteen (naval-history.net). See out/navy, which prints them.
            if (chance(m.number, 127, int(i)) > over * strikes * (!known ? 1 : !f.magnetic ? 0.02 : hour - f.found < 72 ? 0.04 : 0.004)) continue;
            f.left = int16_t(f.left - 1), ++f.sunk;
            if (f.magnetic && magnetic_ < 0) magnetic_ = hour;
            if (chance(m.number, 128, int(i)) < 0.5f) for (int n = 1; n < here_; ++n) if (!s.enemies(uint8_t(n), m.flag)) f.known.add(n), f.found = f.found < 0 ? hour : f.found;             // then they know, or think of a torpedo
            sink(m, f.nation, Cause::Mine, int(chance(m.number, 129, int(i)) * 3500), "");
        }
    }
    prowl(s);
    if (std::any_of(fleets.begin(), fleets.end(), [](const Fleet& f) { return f.order.what == Charge::Raid || f.order.what == Charge::Blockade; })) cruise(s);
    voyaging(s);
    // Raiders beyond the map. Graf Spee took nine ships in three months, Deutschland two in two. Who is the weaker on the ocean raids, and the other's squadrons on the stations
    // of the Atlantic look for him: found in one of two hundred days by the ten or so that were there at the start, so by more of them sooner. Ours.
    auto atlantic = [&](int port) { const Port& p = book->ports[size_t(port)]; return p.station && p.at.x < 0; };
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        if (q.station < 0 || !s.war(q.nation) || q.ships.empty() || q.kind > Kind::Cruiser || book->ports[size_t(q.station)].name != "Atlantic Ocean") continue;
        double hunters = 0, mates = 0;
        for (auto& o : squadrons) if (o.station >= 0 && !o.ships.empty() && o.kind <= Kind::Cruiser && atlantic(o.station)) {
            const double w = std::min<int>(3, fit(o)) / 3.0 * (book->ports[size_t(o.station)].name == "Atlantic Ocean" ? 2 : 1);
            if (s.enemies(q.nation, o.nation)) hunters += w; else if (s.allied(q.nation, o.nation)) mates += w;
        }
        if (mates > hunters) continue;                          // it is he who looks for others
        const int i = q.ships[0];
        const float luck = chance(k, 130);
        if (luck < 0.075f / 24) { Merchant m; m.route = 0, m.number = -1 - hour, m.tons = 3000 + int32_t(chance(k, 131) * 5000), m.x = book->ports[size_t(q.station)].at.x, m.y = book->ports[size_t(q.station)].at.y; for (int n = 1; n < here_; ++n) if (book->nations[size_t(n)] == "United Kingdom" && s.enemies(q.nation, uint8_t(n))) m.flag = uint8_t(n); if (m.flag) losses.push_back({hour, m.flag, q.nation, Kind::Merchant, m.tons, -2, uint8_t(Cause::Guns)}), tell(1800, book->ports[size_t(q.station)].at, q.nation, m.flag, 0, ships[size_t(i)].name + " has sunk a ship of " + std::to_string(m.tons / 100 * 100) + " tons in the Atlantic", k, i, true); }
        else if (luck > 1 - float(0.005 * hunters / kHunters) / 24) give(i, State::Sunk, Cause::Guns, 0, book->ports[size_t(q.station)].at, 1800, "caught by hunters in the Atlantic"), tell(1800, book->ports[size_t(q.station)].at, q.nation, 0, 3, ships[size_t(i)].name + " has been caught in the Atlantic and is lost", k, i);
    }
}
}  // namespace navy
