// Merchant ships. Nobody keeps a list of them: how many sail on a route is known, and where the how manieth of them is at any second
// follows from that. What the war does to them is kept: routes that stop, and those that were sunk.
#include "calendar.hpp"
#include "navy.hpp"
#include <cmath>

namespace navy {
namespace {
constexpr double kMile = 1852, kMonth = 730;                    // hours
uint32_t mix(uint32_t a, uint32_t b) { uint32_t h = a * 0x9e3779b1u ^ (b + 0x7f4a7c15u) * 0x85ebca77u; h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
float part(uint32_t h) { return float(h >> 8) / 16777216.0f; }
}  // namespace

const char* words(Stop s) {
    static const char* w[] = {"open", "shut by ice", "its ends are at war", "stopped by the blockade", "a harbour is lost", "too dangerous"};
    return w[std::min(int(s), int(Stop::kStops) - 1)];
}

// `number` counts the departures of a route from the calendar's first hour; hours: now, from there. route -1 when she is not under way.
Merchant Navy::merchant(int route, int64_t number, bool back, double hours) const {
    const Route& r = book->routes[size_t(route)];
    Merchant m;
    const uint32_t h = mix(uint32_t(route) * 2 + back, uint32_t(number));
    const double every = kMonth / std::max(1, r.ships), left = (double(number) + 0.8 * part(h)) * every;
    m.speed = float(r.knots * (0.85 + 0.3 * part(mix(h, 1))) * kMile / 3600);
    const double way = (hours - left) * 3600 * m.speed;
    if (way < 0 || way > r.length) return m;
    const double at = back ? r.length - way : way;
    size_t i = size_t(std::upper_bound(r.along.begin(), r.along.end(), at) - r.along.begin());
    i = std::clamp<size_t>(i, 1, r.way.size() - 1);
    const Point a = r.way[i - 1], b = r.way[i];
    const double l = std::max(1.0, r.along[i] - r.along[i - 1]), k = std::clamp((at - r.along[i - 1]) / l, 0.0, 1.0);
    // Not one behind the other on a string: each keeps her own distance from the line, less where the water is narrow.
    const double wide = book->water.open(a) && book->water.open(b) ? (part(mix(h, 2)) - 0.5) * 7000 : 0, ease = std::min({1.0, k * l / 15000, (1 - k) * l / 15000});
    const double dx = (double(b.x) - a.x) / l, dy = (double(b.y) - a.y) / l;
    m.x = a.x + dx * k * l - dy * wide * ease, m.y = a.y + dy * k * l + dx * wide * ease;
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
            if (off >= reach + 4000) continue;
            const double at = r.along[i] + t * (r.along[i + 1] - r.along[i]), half = std::sqrt((reach + 4000) * (reach + 4000) - off * off);
            from = std::min(from, std::max(r.along[i], at - half)), to = std::max(to, std::min(r.along[i + 1], at + half));
        }
        if (to < 0) continue;
        const double every = kMonth / r.ships, slow = r.knots * 0.85 * kMile, fast = r.knots * 1.15 * kMile;
        for (bool back : {false, true}) {
            const double a = back ? r.length - to : from, b = back ? r.length - from : to;       // metres since she sailed
            for (int64_t n = int64_t((hours - b / slow) / every) - 1; n <= int64_t((hours - a / fast) / every) + 1; ++n) {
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

bool Navy::prey(const Shore& s, uint8_t hunter, const Merchant& m) const {
    if (s.enemies(hunter, m.flag)) return true;
    // A neutral bound for the enemy counts as his from the first weeks on, more and more; one that has nothing to do with him is let go.
    const Route& r = book->routes[size_t(m.route)];
    bool enemy = false;
    for (uint8_t n : r.nations) enemy |= n && s.enemies(hunter, n);
    return enemy && !s.allied(hunter, m.flag) && chance(m.number, 120, m.route) < 0.6f;
}

void Navy::sink(const Merchant& m, uint8_t by, Cause c, int second, const std::string& who) {
    gone.push_back({m.route, m.number, hour, m.back}), ++traffic[size_t(m.route)].sunk;
    losses.push_back({hour, m.flag, by, Kind::Merchant, m.tons, -1, uint8_t(c)});
    const Point at{int32_t(m.x), int32_t(m.y)};
    blows.push_back({c == Cause::Mine ? Blow::Mine : c == Cause::Torpedo ? Blow::Torpedoed : Blow::Hit, int16_t(second), -1, at});
    static const std::array<std::pair<const char*, const char*>, 16> peoples = {{{"United Kingdom", "British"}, {"Germany", "German"}, {"Norway", "Norwegian"}, {"Sweden", "Swedish"}, {"Denmark", "Danish"}, {"Netherlands", "Dutch"}, {"France", "French"}, {"Finland", "Finnish"}, {"Poland", "Polish"}, {"Greece", "Greek"}, {"Belgium", "Belgian"}, {"Italy", "Italian"}, {"Soviet Union", "Soviet"}, {"Estonia", "Estonian"}, {"Latvia", "Latvian"}, {"Spain", "Spanish"}}};
    std::string flag = m.flag ? book->nations[m.flag] : "";
    for (auto& [a, b] : peoples) if (flag == a) flag = b;
    tell(second, at, by, m.flag, 0, "A " + flag + (flag.empty() ? "" : " ") + "ship of " + std::to_string(m.tons / 100 * 100) + " tons is " + (c == Cause::Mine ? "lost on a mine " : "sunk by " + who + " ") + place(at));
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
        uint64_t told = 0;
        for (int o = 1; o < kNations; ++o) if (o == f.nation || s.allied(f.nation, uint8_t(o))) told |= 1ull << o;
        mines.push_back({f.nation, at_, {int32_t(at_.x + std::cos(a) * l), int32_t(at_.y + std::sin(a) * l)}, true, int16_t(n), int16_t(n), hour, told, false});
        tell(3000, at_, f.nation, holder(s, book->ports[size_t(best)]), 1, f.name + ": " + std::to_string(n) + " mines laid by aircraft " + place(at_), -1, -1, true);
        if (chance(-1000 - k, 138) < 0.15f) --f.planes;
    }
    // Bombers that look for merchant ships by day. What they find is mostly small and alone.
    std::vector<Merchant> near;
    for (const Planes& g : s.planes) {
        if (g.planes < 4 || g.torpedo || !does(g.nation, Conduct::AirTrade) || book->routes.empty() || chance(g.group, 139) > 0.35f) continue;
        const Route& r = book->routes[std::min(book->routes.size() - 1, size_t(chance(g.group, 140) * float(book->routes.size())))];
        if (r.way.size() < 2) continue;
        const Point p = r.way[std::min(r.way.size() - 1, size_t(chance(g.group, 141) * float(r.way.size())))];
        if (apart(p, g.at) > g.reach * 1000.0 || dark(p, 1800) || sight(p, hour) < 8000) continue;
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
    if (book->routes.empty()) return;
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
            // Who is at war with a stronger navy between him and the oceans: British and French patrols stop what is for Germany, and nine ships
            // in ten do not even try. Coasts, the Baltic and Norway's own waters they do not reach.
            for (int e = 0; e < 2; ++e) if (now[e] && s.war(now[e])) {
                double worst = 0;
                for (size_t i = 0; i < r.way.size(); i += 3) {
                    const int b = book->basin(r.way[i]);
                    if (b < 0 || needs_.empty() || book->basins[size_t(b)].closed == 1 || book->basins[size_t(b)].name == "Skagerrak") continue;
                    double mine = 20;
                    if (now[e] < shared_.size() && size_t(b) < shared_[now[e]].mine.size()) mine += shared_[now[e]].mine[size_t(b)];
                    worst = std::max(worst, needs_[now[e]][size_t(b)] / (needs_[now[e]][size_t(b)] + mine));
                }
                const bool norway = r.id == "ore_narvik" || r.id == "ger_norway";         // inside the Leads as far as the Skagerrak
                if (worst > 0.6 && !norway) stop(int(1000 * std::max(0.05, (1 - worst) * 0.5)), Stop::Blockade);
                // Ships stay in port for the first days, until convoys are formed and orders are out.
            }
            // Many losses, and owners and crews stay at home for a while.
            if (t.passed > 40 && t.sunk * 100 > t.passed * 12) stop(500, Stop::Danger);
            t.passed += r.ships * open / 1000 * 2 / 30, t.open = int16_t(open), t.why = uint8_t(why);
            if (hour / 24 % 30 == 0) t.passed /= 2, t.sunk /= 2;
        }
    }
    // Submarines on the ways of trade: a boat sees what passes within some ten kilometres, and gets into a place to fire at one in some of them.
    std::vector<Merchant> near;
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        if (!q.sea() || !s.war(q.nation) || q.kind != Kind::Submarine || (q.task.order != Order::Raid && q.task.order != Order::Patrol)) continue;
        if (!does(q.nation, Conduct::Unseen)) continue;
        // Who rules the sea stops ships and searches them; only the weaker one sinks them from below [as the orders were in 1939].
        const Pose p = lead(k, 1800);
        const int sea = book->basin({int32_t(p.x), int32_t(p.y)});
        if (sea >= 0 && q.nation < shared_.size() && size_t(sea) < shared_[q.nation].mine.size() && !needs_.empty() && shared_[q.nation].mine[size_t(sea)] > needs_[q.nation][size_t(sea)]) continue;
        near.clear(), merchants({int32_t(p.x), int32_t(p.y)}, 11000, 1800, near);
        for (const Merchant& m : near) {
            const int boat = q.ships[0];
            if (!ships[size_t(boat)].fit() || will(boat).gone() || !prey(s, q.nation, m)) continue;
            const bool guarded = book->routes[size_t(m.route)].kind == Route::Convoy || book->routes[size_t(m.route)].kind == Route::Ocean;
            // In the first two weeks everybody sails alone, and nobody zigzags yet. Then convoys are formed: a guarded ship is a quarter as easy to come at as one that sails alone. The shares are ours, fitted to the first four months.
            const bool convoy = guarded && s.war(m.flag) && q.war >= 0 && hour - q.war > 14 * 24;
            if (chance(k, 121, m.number + m.route * 7) > (convoy ? 0.05 : q.war >= 0 && hour - q.war < 14 * 24 ? 0.8 : 0.2)) continue;
            Ship& a = will(boat);
            const int second = 200 + int(chance(k, 122, m.number) * 3200);
            const bool torpedo = a.torpedoes > 0 && (convoy || chance(k, 123, m.number) < 0.65f);
            if (torpedo) a.torpedoes = int16_t(std::max(0, a.torpedoes - (m.tons > 4000 ? 2 : 1)));
            else if (convoy || a.shells < 100 || book->classes[size_t(a.type)].guns.number == 0) continue;
            else a.shells = int16_t(a.shells - 90);
            if (chance(k, 124, m.number) > 0.55f) continue;     // it runs, zigzags, or the torpedo fails: a third of them did then
            sink(m, q.nation, torpedo ? Cause::Torpedo : Cause::Guns, second, a.name);
            if (convoy && chance(k, 125, m.number) < 0.10f) a.hull = int16_t(std::max(80, a.hull - 150 - int(chance(k, 126, m.number) * 700))), tell(second + 60, {int32_t(p.x), int32_t(p.y)}, q.nation, m.flag, 1, a.name + " is damaged by depth charges " + place({int32_t(p.x), int32_t(p.y)}), k, boat, true);
            break;                                              // one in an hour
        }
    }
    // Mines on the ways: ships that sail over a field. Fields the owners know of are marked or swept round.
    for (size_t i = 0; i < mines.size(); ++i) {
        Mines& f = mines[i];
        if (f.left <= 0) continue;
        const Point middle{(f.a.x + f.b.x) / 2, (f.a.y + f.b.y) / 2};
        const double l = std::max(1.0, apart(f.a, f.b));
        near.clear(), merchants(middle, l / 2 + 4500, 1800, near);
        for (const Merchant& m : near) {
            if (s.allied(f.nation, m.flag)) continue;
            // In an hour she makes some 17 km: one in two of those that near crosses the line, somewhere on it or beside it.
            const bool known = f.known >> m.flag & 1;
            const double hit = 0.5 * f.left * (16 + 4) / l * std::min(1.0, l / 9000) * (!known ? 1 : f.magnetic ? 0.3 : 0.03);       // a magnetic field nobody can sweep yet, only shun
            if (chance(m.number, 127, int(i)) > hit) continue;
            f.left = int16_t(f.left - 1);
            if (chance(m.number, 128, int(i)) < (f.magnetic ? 0.12f : 0.5f)) for (int n = 1; n < kNations; ++n) if (!s.enemies(uint8_t(n), m.flag)) f.known |= 1ull << n;       // then they know, or think of a torpedo
            sink(m, f.nation, Cause::Mine, int(chance(m.number, 129, int(i)) * 3500), "");
        }
    }
    prowl(s);
    // Raiders beyond the map. Graf Spee took nine ships in three months, Deutschland two in two; somebody looks for them.
    for (int k = 0; k < int(squadrons.size()); ++k) {
        const Squadron& q = squadrons[size_t(k)];
        if (q.station < 0 || !s.war(q.nation) || q.ships.empty() || book->ports[size_t(q.station)].name != "Atlantic Ocean") continue;
        const int i = q.ships[0];
        const float luck = chance(k, 130);
        if (luck < 0.075f / 24) { Merchant m; m.route = 0, m.number = -1 - hour, m.tons = 3000 + int32_t(chance(k, 131) * 5000), m.x = book->ports[size_t(q.station)].at.x, m.y = book->ports[size_t(q.station)].at.y; for (int n = 1; n < kNations; ++n) if (book->nations[size_t(n)] == "United Kingdom" && s.enemies(q.nation, uint8_t(n))) m.flag = uint8_t(n); if (m.flag) losses.push_back({hour, m.flag, q.nation, Kind::Merchant, m.tons, -2, uint8_t(Cause::Guns)}), tell(1800, book->ports[size_t(q.station)].at, q.nation, m.flag, 0, ships[size_t(i)].name + " has sunk a ship of " + std::to_string(m.tons / 100 * 100) + " tons in the Atlantic", k, i, true); }
        else if (luck > 1 - 0.005f / 24) give(i, State::Sunk, Cause::Guns, 0, book->ports[size_t(q.station)].at, 1800, "caught by hunters in the Atlantic"), tell(1800, book->ports[size_t(q.station)].at, q.nation, 0, 3, ships[size_t(i)].name + " has been caught in the Atlantic and is lost", k, i);
    }
}
}  // namespace navy
