// The hour at sea: who sails where, who comes home, what is told. Fights are in fight.cpp, decisions in staff.cpp.
#include "map/weather.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include <cmath>

namespace navy {
namespace {
constexpr double kMile = 1852, kPi = 3.14159265358979;
constexpr int kLaneKnots = 9;                                   // in harbours and their channels
double turn(double a) { while (a > kPi) a -= 2 * kPi; while (a < -kPi) a += 2 * kPi; return a; }
}  // namespace

const char* words(Kind k) {
    static const char* w[] = {"battleship", "aircraft carrier", "cruiser", "destroyer", "torpedo boat", "submarine", "motor torpedo boat", "escort", "minesweeper", "minelayer", "gunboat", "coast defence ship", "auxiliary", "merchant ship"};
    return w[std::min(int(k), int(Kind::kKinds) - 1)];
}
const char* words(Order o) {
    static const char* w[] = {"in port", "exercises", "on patrol", "hunting submarines", "watching a harbour", "shelling the coast", "attacking a harbour", "laying mines", "sweeping mines", "escorting", "moving to another port", "breaking out", "raiding trade"};
    return w[std::min(int(o), int(Order::kOrders) - 1)];
}
const char* words(Why k) {
    static const char* w[] = {"", "peace", "as the admirals planned", "the army needs its guns", "enemy ships were sighted", "for the minefields", "to protect trade", "to guard home waters", "short of fuel", "damaged", "its port is lost", "the enemy is too strong there", "by order"};
    return w[std::min(int(k), int(Why::kWhys) - 1)];
}
const char* words(Cause c) {
    static const char* w[] = {"by gunfire", "by torpedo", "by a mine", "by bombs", "by depth charges", "scuttled", "interned", "taken"};
    return w[int(c)];
}

float Navy::lot(int who, int purpose, int k) const { return roll(0x5ea, who, purpose, k); }
float Navy::chance(int who, int purpose, int k) const { return roll(uint32_t(hour), who, purpose, k); }
float Navy::roll(uint32_t when, int who, int purpose, int k) const {
    uint64_t h = seed_ * 0x9e3779b97f4a7c15ull ^ (uint64_t(when) << 32 | uint32_t(who)) * 0xbf58476d1ce4e5b9ull ^ (uint64_t(uint32_t(purpose + 7000)) << 32 | uint32_t(k)) * 0x94d049bb133111ebull;
    h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull, h ^= h >> 27, h *= 0x94d049bb133111ebull, h ^= h >> 31;
    return float(h >> 40) / 16777216.0f;
}

// ---- Small questions ------------------------------------------------------------------------------------------
int Navy::fit(const Squadron& q) const { int n = 0; for (int i : q.ships) n += ships[size_t(i)].fit(); return n; }
int Navy::knots(const Squadron& q, bool full) const {
    double least = 99;
    for (int i : q.ships) if (const Ship& s = ships[size_t(i)]; s.fit()) {
        const Class& c = book->classes[size_t(s.type)];
        const double most = c.knots * (0.25 + 0.75 * s.engine / 1000) * (1 - 0.4 * s.flood / 1000);
        least = std::min(least, full ? most : std::min<double>(most, std::max(c.cruise, s.kind == Kind::Submarine ? 8 : 11)));
    }
    return least > 90 ? 0 : std::max(2, int(least));
}
int Navy::length(const Squadron& q) const { return std::max(0, fit(q) - 1) * gap(q.kind); }
int Navy::miles(const Squadron& q) const { int m = 1 << 30; for (int i : q.ships) if (ships[size_t(i)].fit()) m = std::min(m, ships[size_t(i)].miles); return m; }
double Navy::worth(const Ship& s) const {
    if (!s.fit()) return 0;
    const Class& c = book->classes[size_t(s.type)];
    // Shell weight goes with the third power of the calibre, what armour keeps out with its thickness. A destroyer with five 12.7 cm guns is about 10.
    auto value = [](const Guns& g) { const double k = g.calibre / 127.0; return g.number * k * k * std::sqrt(k); };
    return (value(c.guns) + 0.5 * value(c.second) + 0.5 * (s.kind == Kind::Submarine ? 0 : c.tubes)) * (1 + c.belt / 150.0) * s.guns / 1000 * (0.3 + 0.7 * s.hull / 1000);
}
double Navy::strength(const Squadron& q) const { double all = 0; for (int i : q.ships) all += worth(ships[size_t(i)]); return all; }
std::string Navy::place(Point p) const {
    if (!elsewhere_.empty()) return elsewhere_;
    int best = -1;
    double far = 1e18;
    for (size_t i = 0; i < book->ports.size(); ++i) if (!book->ports[i].station) if (const double d = apart(book->ports[i].at, p) * (book->ports[i].size < 3 ? 1.3 : 1); d < far) far = d, best = int(i);
    if (best < 0) return "at sea";
    const Port& o = book->ports[size_t(best)];
    const double d = apart(o.at, p);
    if (d < 4000) return "at " + o.name;
    if (d < 25000) return "off " + o.name;
    static const char* way[] = {"east", "north-east", "north", "north-west", "west", "south-west", "south", "south-east"};
    const double a = std::atan2(double(p.y) - o.at.y, double(p.x) - o.at.x);
    const int miles = int(d / kMile);
    return std::to_string(miles < 50 ? (miles + 2) / 5 * 5 : (miles + 5) / 10 * 10) + " miles " + way[int(std::lround(a / (kPi / 4))) & 7] + " of " + o.name;
}
bool Navy::friendly(const Shore& s, uint8_t nation, int port) const {
    const Port& p = book->ports[size_t(port)];
    if (p.station) return p.name == "Atlantic Ocean" || (p.power && s.lets(nation, p.power));
    return s.lets(nation, holder(s, p));
}
// The sea is cut into squares of 150 km, each with one sight for an hour. Fog and haze come by squares of 300 km and by half days.
static constexpr int kMist = 150000;
static int mist(double v) { return int(std::floor(v / kMist)); }
int Navy::clear(int x, int y, int h) const {
    // Twelve sea miles from a destroyer's bridge in clear weather; haze and fog are commonest from April to July. The shares are ours.
    double m = 24000;
    const float luck = lot(((x >> 1) + 100) * 1000 + (y >> 1) + 100, 1, h / 12);
    if (weather()) {
        const map::Sky k = weather()->broad(h + 0.5, (x + 0.5) * kMist, (y + 0.5) * kMist);        // the mean: one shower over the middle is not the weather of the square
        if (k.snowing()) m = 3000;
        else if (k.rain > 1.5f) m = 5000;
        else if (k.rain > 0.3f) m = 10000;
        else if (k.cloud > 0.8f) m = 18000;
    }
    return int(luck < 0.04f ? std::min(m, 1500.0) : luck < 0.16f ? std::min(m, 9000.0) : m);
}
int Navy::sight(Point p, int h) const {
    if (clearHour_ != h) clearHour_ = h, clear_.clear();
    const int x = mist(p.x), y = mist(p.y), area = (x + 100) * 1000 + y + 100;
    for (auto& [a, m] : clear_) if (a == area) return m;
    clear_.push_back({area, clear(x, y, h)});
    return clear_.back().second;
}
// The same for the eye: 15 km on either side of the squares' borders, and the first ten minutes of an hour, lead over from one to the other.
float Navy::seen(double x, double y, double second) const {
    auto ease = [](double t) { t = std::clamp(t, 0.0, 1.0); return t * t * (3 - 2 * t); };
    const double u = x / kMist - 0.5, v = y / kMist - 0.5;      // from middle to middle
    const int ax = int(std::floor(u)), ay = int(std::floor(v));
    const double fx = ease((u - ax - 0.5) * kMist / 30000 + 0.5), fy = ease((v - ay - 0.5) * kMist / 30000 + 0.5);
    auto at = [&](int h) {
        double m = 0;
        for (int k = 0; k < 4; ++k) if (const double w = (k & 1 ? fx : 1 - fx) * (k & 2 ? fy : 1 - fy); w > 0) m += w * std::log(double(clear(ax + (k & 1), ay + (k >> 1), h)));
        return m;
    };
    const double now = ease(second / 600);
    return float(std::exp(now >= 1 ? at(hour) : at(hour) * now + at(hour - 1) * (1 - now)));
}
bool Navy::dark(Point p, double second) const {
    double lon, lat;
    map::unproject(p.x, p.y, lon, lat);
    float height, way;
    map::Weather::sunAt(hour + second / 3600, lon, lat, height, way);
    return height < -0.10f;
}
void Navy::tell(int second, Point at, uint8_t nation, uint8_t other, int weight, std::string text, int squadron, int ship, bool secret) {
    coming.push_back({hour, int16_t(second), at, nation, other, int8_t(weight), secret, squadron, ship, std::move(text)});
}
Ship& Navy::will(int i) {
    for (auto& [k, s] : after_) if (k == i) return s;
    after_.push_back({i, ships[size_t(i)]});
    return after_.back().second;
}
Battery& Navy::stays(int i) {
    for (auto& [k, s] : works_) if (k == i) return s;
    works_.push_back({i, batteries[size_t(i)]});
    return works_.back().second;
}
void Navy::give(int i, State end, Cause cause, uint8_t by, Point at, int second, const std::string& fate) {
    Ship& s = will(i);
    if (s.gone()) return;
    s.state = end, s.endHour = hour, s.endSecond = int16_t(second), s.end = at, s.cause = cause, s.fate = fate, s.hull = end <= State::Sunk ? int16_t(0) : s.hull;
    s.shallow = book->water.nearest(at, 1) < 0 || s.berth >= 0;
    losses.push_back({hour, s.nation, by, s.kind, s.tons, i, uint8_t(cause)});
}

// ---- Along a path ---------------------------------------------------------------------------------------------
double Navy::span(const Squadron& q) const { double l = 0; for (size_t i = 0; i + 1 < q.path.size(); ++i) l += apart(q.path[i], q.path[i + 1]); return l; }
Point Navy::along(const Squadron& q, double way) const {
    if (q.path.empty()) return q.port >= 0 ? book->ports[size_t(q.port)].at : q.station >= 0 ? book->ports[size_t(q.station)].at : Point{};
    for (size_t i = 0; i + 1 < q.path.size(); ++i) {
        const double l = apart(q.path[i], q.path[i + 1]);
        if (way <= l && l > 0) { const double k = std::max(0.0, way) / l; return {int32_t(std::lround(q.path[i].x + (double(q.path[i + 1].x) - q.path[i].x) * k)), int32_t(std::lround(q.path[i].y + (double(q.path[i + 1].y) - q.path[i].y) * k))}; }
        way -= l;
    }
    return q.path.back();
}
int Navy::tail(const Squadron& q) const {
    double most = 0;
    int k = 0;
    for (int i : q.ships) if (const Ship& s = ships[size_t(i)]; s.fit()) {
        double d = k++ * gap(q.kind);
        if (q.task.port >= 0 && !q.path.empty()) { const Pose b = berth(i, q.task.port); d += std::hypot(b.x - q.path.back().x, b.y - q.path.back().y); }
        most = std::max(most, d);
    }
    return int(most);
}

static Pose moored(const Class& c, const Berth& b) {
    const double off = b.side * (c.beam / 2.0 + 0.6);          // beside a quay the ship lies half her beam off its edge
    return {b.at.x + std::sin(b.heading) * off, b.at.y - std::cos(b.heading) * off, b.heading, 0, true};
}

Pose Navy::lead(int q, double second) const { const Squadron& k = squadrons[size_t(q)]; for (int i : k.ships) if (ships[size_t(i)].fit()) return at(i, second); const Point p = along(k, k.gone); return {double(p.x), double(p.y)}; }

bool Navy::there(int i) const {
    const Ship& s = ships[size_t(i)];
    if (s.gone()) return s.shallow || (s.endHour >= hour - 1 && s.state == State::Sunk);
    if (s.state == State::Building) return false;
    if (s.squadron >= 0) return squadrons[size_t(s.squadron)].station < 0;
    return s.home >= 0 && !book->ports[size_t(s.home)].station;
}

Pose Navy::berth(int i, int port) const {
    const Ship& s = ships[size_t(i)];
    const Port& p = book->ports[size_t(port)];
    if (s.berth >= 0 && size_t(s.berth) < p.berths.size() && (s.home == port || s.squadron < 0)) return moored(book->classes[size_t(s.type)], p.berths[size_t(s.berth)]);
    // No room at a quay or a buoy we know of: somewhere in the roads, by the end of the lane.
    const Point at = p.lane.empty() ? p.at : p.lane[p.lane.size() / 2];
    return {double(at.x + (i * 37 % 9 - 4) * 90), double(at.y + (i * 53 % 7 - 3) * 90), float(i % 6), 0, true};
}
Pose Navy::astern(int i, double second, double metres) const {
    const Ship& s = ships[size_t(i)];
    const Class& c = book->classes[size_t(s.type)];
    auto berth = [&](int port) { return this->berth(i, port); };
    for (auto& [k, w] : after_) if (k == i && w.gone() && !s.gone() && second > w.endSecond) { Pose p = astern(i, w.endSecond, metres); p.speed = 0; return p; }        // it goes no farther
    if (s.gone()) return {double(s.end.x), double(s.end.y), float(i % 31) * 0.2f, 0, false};
    if (s.squadron < 0) return berth(s.home);
    const Squadron& q = squadrons[size_t(s.squadron)];
    if (q.port >= 0 || q.path.empty()) return berth(q.port >= 0 ? q.port : std::max(0, q.home));
    double way = q.gone, speed = 0;
    for (size_t k = 0; k + 1 < q.run.size(); ++k) if (second <= q.run[k + 1].second || k + 2 == q.run.size()) {
        const Knot &a = q.run[k], &b = q.run[k + 1];
        const double t = b.second > a.second ? std::clamp((second - a.second) / double(b.second - a.second), 0.0, 1.0) : 1;
        way = a.way + (b.way - a.way) * t, speed = b.second > a.second && second < b.second ? double(b.way - a.way) / (b.second - a.second) : 0;
        break;
    }
    int place = 0;
    for (int o : q.ships) { if (o == i) break; place += ships[size_t(o)].fit(); }
    way -= double(place) * gap(q.kind) + metres;
    const double all = span(q);
    auto between = [&](const Pose& b, Point p, double share, bool in) {       // from the berth to the lane, or from the lane to the berth
        const double e = share * share * (3 - 2 * share), dx = in ? b.x - p.x : p.x - b.x, dy = in ? b.y - p.y : p.y - b.y;
        Pose r{p.x + (b.x - p.x) * e, p.y + (b.y - p.y) * e, float(std::atan2(dy, dx)), float(speed), false};
        r.heading = b.heading + float(turn(r.heading - b.heading) * std::min(1.0, (1 - share) * 4));
        return r;
    };
    if (way < 0 && s.home >= 0 && !book->ports[size_t(s.home)].station) {
        // It has not cast off, or is on its way to the lane.
        const Port& o = book->ports[size_t(s.home)];
        const int from = !o.lane.empty() && std::any_of(o.lane.begin(), o.lane.end(), [&](Point p) { return p == q.path.front(); }) ? s.home : -1;
        if (from >= 0) { const Pose b = berth(from); const double d = std::max(1.0, std::hypot(b.x - q.path.front().x, b.y - q.path.front().y)); return way <= -d ? b : between(b, q.path.front(), -way / d, false); }
    }
    if (way > all && q.task.port >= 0 && !book->ports[size_t(q.task.port)].station) {
        const Pose b = berth(q.task.port);
        const double d = std::max(1.0, std::hypot(b.x - q.path.back().x, b.y - q.path.back().y));
        return way >= all + d ? b : between(b, q.path.back(), (way - all) / d, true);
    }
    // A mean over three ship's lengths rounds the corners of the path.
    const double w = std::min(400.0, c.length * 1.5);
    double x = 0, y = 0;
    for (int k = -2; k <= 2; ++k) { const Point p = along(q, std::clamp(way + k * w / 2, 0.0, all)); x += p.x / 5.0, y += p.y / 5.0; }
    const Point a = along(q, std::clamp(way - w, 0.0, all)), b = along(q, std::clamp(way + w, 0.0, all));
    const float heading = a == b ? 0 : std::atan2(float(b.y - a.y), float(b.x - a.x));
    return {x, y, heading, float(speed), false};
}
std::vector<Point> Navy::ahead(int k) const {
    const Squadron& q = squadrons[size_t(k)];
    if (!q.sea() || q.path.empty()) return {};
    std::vector<Point> out{along(q, q.gone)};
    double l = 0;
    for (size_t i = 0; i < q.path.size(); ++i) { if (i) l += apart(q.path[i - 1], q.path[i]); if (l > q.gone) out.push_back(q.path[i]); }
    return out;
}

// ---- Sailing --------------------------------------------------------------------------------------------------
void Navy::moor(int i, int port) {
    Ship& s = ships[size_t(i)];
    s.berth = -1, s.home = int16_t(port);
    const Port& p = book->ports[size_t(port)];
    const int length = book->classes[size_t(s.type)].length;
    std::vector<uint8_t> taken(p.berths.size(), 0);
    for (auto& o : ships) if (&o != &s && o.home == port && o.berth >= 0 && size_t(o.berth) < taken.size() && (!o.gone() || o.shallow)) taken[size_t(o.berth)] = 1;
    int best = -1, waste = 1 << 30;
    for (size_t k = 0; k < p.berths.size(); ++k) {
        const Berth& b = p.berths[k];
        if (taken[k] || b.length < length || (!b.keeps.empty() && b.keeps != s.name)) continue;
        // Quays for destroyers and larger; boats go together wherever there is room.
        const int w = b.keeps == s.name ? -1 : b.length - length + (b.side ? 0 : 100 + int(k) * 3) + (s.kind == Kind::Submarine || s.tons < 300 ? 60 : 0);
        if (w < waste) waste = w, best = int(k);
    }
    s.berth = int16_t(best);
}

void Navy::bend(Squadron& q, Point to, uint8_t limit) const {
    const size_t n = q.path.size();
    if (n >= 2 && book->water.open(q.path.back())) {
        const Point p = q.path[n - 1], o = q.path[n - 2];
        const double r = q.kind == Kind::Battleship || q.kind == Kind::Carrier ? 900 : q.kind == Kind::Cruiser ? 700 : q.kind == Kind::FastBoat ? 250 : 450;
        double way = std::atan2(double(p.y) - o.y, double(p.x) - o.x);
        double off = turn(std::atan2(double(to.y) - p.y, double(to.x) - p.x) - way);
        if (std::fabs(off) > 0.5 && apart(p, to) > 3 * r) {
            const double side = off > 0 ? 1 : -1;
            double x = p.x, y = p.y;
            for (int k = 0; k < 20 && std::fabs(off) > 0.3; ++k) {
                way += side * 0.3, x += std::cos(way) * r * 0.3, y += std::sin(way) * r * 0.3;
                off = turn(std::atan2(to.y - y, to.x - x) - way);
                q.path.push_back({int32_t(x), int32_t(y)}), q.limit.push_back(limit);
            }
        }
    }
    if (q.path.empty() || !(q.path.back() == to)) q.path.push_back(to), q.limit.push_back(limit);
}

uint64_t Navy::shut(const Shore& s, uint8_t nation) const {
    uint64_t out = 0;
    for (size_t i = 0; i < book->water.passages.size() && i < 64; ++i) {
        const Passage& p = book->water.passages[i];
        for (auto& o : p.owners) for (int n = 1; n < here_; ++n) if (book->nations[size_t(n)] == o) {
            const bool gate = s.enemies(uint8_t(n), nation) || (o == "Germany" && nation != n && !s.allied(uint8_t(n), nation) && s.war(uint8_t(n)));
            const bool turks = o == "Turkey" && n != nation && s.war(nation) && !s.allied(uint8_t(n), nation);
            if ((gate || turks) && !s.fallen[size_t(n)]) out |= 1ull << i;
        }
    }
    return out;
}
std::vector<std::pair<Point, int>> Navy::shun(const Shore& s, uint8_t nation, int draught) const {
    std::vector<std::pair<Point, int>> out;
    if (draught > 10) for (auto& m : mines) if (m.left > 0 && (s.allied(nation, m.nation) || m.known.has(nation))) { const double l = apart(m.a, m.b); for (double k = 0; k <= l; k += 4000) out.push_back({{int32_t(m.a.x + (double(m.b.x) - m.a.x) * k / std::max(1.0, l)), int32_t(m.a.y + (double(m.b.y) - m.a.y) * k / std::max(1.0, l))}, 3000}); }
    for (auto& w : book->narrows) for (uint8_t o : w.owners) if (s.enemies(nation, o) && !s.fallen[o]) { out.push_back({w.at, w.radius}); break; }
    for (auto& b : batteries) if (!b.given && b.left > 200 && s.enemies(nation, b.nation)) out.push_back({b.at, std::min(b.guns.range, 20000)});
    return out;
}

bool Navy::head(const Shore& s, int k, Point to, int port) {
    Squadron& q = squadrons[size_t(k)];
    const Port* out = q.port >= 0 ? &book->ports[size_t(q.port)] : nullptr;
    const Port* in = port >= 0 ? &book->ports[size_t(port)] : nullptr;
    std::vector<Point> path;
    std::vector<uint8_t> limit;
    double gone = 0;
    if (out) {
        Point berth = out->lane.empty() ? out->at : out->lane.back();
        for (int i : q.ships) if (const Ship& a = ships[size_t(i)]; a.fit() && a.berth >= 0 && size_t(a.berth) < out->berths.size()) { berth = out->berths[size_t(a.berth)].at; break; }
        size_t near = 0;
        for (size_t i = 0; i < out->lane.size(); ++i) if (apart(out->lane[i], berth) < apart(out->lane[near], berth)) near = i;
        for (size_t i = near + 1; i-- > 0;) path.push_back(out->lane[i]), limit.push_back(kLaneKnots);
        if (path.empty()) path.push_back(out->at), limit.push_back(0);
        int place = 0;                                          // everybody has to come there first, each behind the one before him
        double before = 1;
        for (int i : q.ships) if (ships[size_t(i)].fit()) { const Pose b = this->berth(i, q.port); before = std::max(before, std::hypot(b.x - path[0].x, b.y - path[0].y) - place++ * gap(q.kind)); }
        gone = -before;
    } else {                                                    // what lies behind it stays, as far as its line reaches
        const double keep = length(q) + 80000;                 // and all it has made in this hour
        double l = 0;
        for (size_t i = 0; i < q.path.size(); ++i) {
            if (i) l += apart(q.path[i - 1], q.path[i]);
            if (l >= q.gone) break;
            if (q.gone - l < keep || (i + 1 < q.path.size() && l + apart(q.path[i], q.path[i + 1]) > q.gone - keep)) path.push_back(q.path[i]), limit.push_back(q.limit[i]);
        }
        const Point here = along(q, q.gone);
        if (path.empty() || !(path.back() == here)) path.push_back(here), limit.push_back(0);
        for (size_t i = 0; i + 1 < path.size(); ++i) gone += apart(path[i], path[i + 1]);
    }
    Water::Ship a;
    a.length = 0, a.draught = 0;
    for (int i : q.ships) if (const Ship& o = ships[size_t(i)]; o.fit()) { const Class& c = book->classes[size_t(o.type)]; a.length = std::max(a.length, c.length), a.draught = std::max(a.draught, c.draught); }
    a.shut = shut(s, q.nation);
    const auto avoid = shun(s, q.nation, a.draught);
    a.avoid = &avoid;
    std::vector<int> used;
    // Close in and out of one harbour there is no sea to cross.
    const Point goal = in && !in->lane.empty() ? in->lane.front() : to;
    std::vector<Point> way;
    // Inside a harbour the lane is the only way out: a squadron that is in one at sea goes back to its mouth first.
    {
        uint64_t key = 1469598103934665603ull;
        auto add = [&](uint64_t v) { key = (key ^ v) * 1099511628211ull, key ^= key >> 29; };
        add(uint32_t(path.back().x)), add(uint32_t(path.back().y)), add(uint32_t(goal.x)), add(uint32_t(goal.y)), add(uint64_t(a.length) << 32 | uint32_t(a.draught)), add(a.shut);
        for (auto& [p, r] : avoid) add(uint64_t(uint32_t(p.x)) << 32 | uint32_t(p.y)), add(uint64_t(r));
        if (ways_.size() > 3000) ways_.clear();
        auto [it, fresh] = ways_.try_emplace(key);
        if (fresh) it->second.first = book->water.way(path.back(), goal, a, &it->second.second);
        way = it->second.first, used = it->second.second;
    }
    if (way.empty()) return false;
    Squadron n = q;
    n.path = std::move(path), n.limit = std::move(limit), n.gone = int32_t(gone);
    for (size_t i = 1; i < way.size(); ++i) {
        uint8_t slow = 0;
        for (int p : used) { const Passage& g = book->water.passages[size_t(p)]; if (g.knots && std::find(g.way.begin(), g.way.end(), way[i]) != g.way.end() && !(g.way.front() == way[i] && i && std::find(g.way.begin(), g.way.end(), way[i - 1]) == g.way.end())) slow = uint8_t(g.knots); }
        if (slow) n.path.push_back(way[i]), n.limit.push_back(slow);
        else bend(n, way[i], 0);
    }
    if (in) for (size_t i = 0; i < in->lane.size(); ++i) if (!(in->lane[i] == n.path.back())) n.path.push_back(in->lane[i]), n.limit.push_back(kLaneKnots);
    q = std::move(n);
    if (out) q.port = -1, q.sailed = hour;
    return true;
}

// Where its guns, its mines or its eyes are wanted. Called when it has no way left, or has a new task.
void Navy::sail(const Shore& s, int k) {
    Squadron& q = squadrons[size_t(k)];
    const Task& t = q.task;
    if (q.station >= 0 || !fit(q)) return;
    auto home = [&] {
        const int p = q.home >= 0 && (friendly(s, q.nation, q.home)) ? q.home : haven(s, k, false);
        if (p < 0) return false;
        if (q.port == p) return true;
        q.task.port = p;
        return head(s, k, book->ports[size_t(p)].at, p);
    };
    switch (t.order) {
    case Order::Stay:
        if (q.port < 0 || q.port != q.home) home();
        return;
    case Order::Move: case Order::Escape:
        if (t.port >= 0 && q.port != t.port) { if (!head(s, k, book->ports[size_t(t.port)].station ? gateTo(s, q, t.port) : book->ports[size_t(t.port)].at, t.port)) q.task = {}, q.why = int16_t(Why::None); }
        return;
    case Order::Support: {
        int range = 0;
        for (int i : q.ships) if (ships[size_t(i)].fit()) { const Class& c = book->classes[size_t(ships[size_t(i)].type)]; range = std::max(range, std::max(c.guns.range, c.second.range)); }
        const Point here = q.port >= 0 ? [&] { const Pose p = lead(k, 0); return Point{int32_t(p.x), int32_t(p.y)}; }() : along(q, q.gone);
        if (apart(here, t.at) < range * 0.8) { if (q.port < 0) q.path = {here}, q.limit = {0}, q.gone = 0; return; }
        // The nearest water from which the guns reach, out of the way of guns on the shore if there is such.
        double best = 1e18;
        Point to{};
        for (int ring = 3; ring <= 7; ++ring) for (int a = 0; a < 24; ++a) {
            const Point p{int32_t(t.at.x + std::cos(a * kPi / 12) * range * ring / 10), int32_t(t.at.y + std::sin(a * kPi / 12) * range * ring / 10)};
            if (!book->water.open(p)) continue;
            double v = apart(p, here) + std::fabs(ring - 6) * 1500;
            for (auto& b : batteries) if (!b.given && b.left > 100 && s.enemies(q.nation, b.nation) && apart(b.at, p) < b.guns.range) v += 25000;
            if (v < best) best = v, to = p;
        }
        if (best > 1e17 || !head(s, k, to, -1)) q.task = {}, q.why = 0;
        return;
    }
    case Order::Strike: {
        const Point p = t.port >= 0 ? book->ports[size_t(t.port)].at : t.at;
        const int sea = book->water.nearest(p);
        if (sea < 0) return;
        Point to = book->water.middle(sea);                     // some ten kilometres off, on open water
        double best = 1e18;
        for (int a = 0; a < 24; ++a) { const Point o{int32_t(p.x + std::cos(a * kPi / 12) * 11000), int32_t(p.y + std::sin(a * kPi / 12) * 11000)}; if (book->water.open(o)) if (const double d = apart(o, along(q, q.gone)); d < best) best = d, to = o; }
        head(s, k, to, -1);
        return;
    }
    case Order::Escort:
        if (t.squadron < -1) { if (q.port >= 0) shepherd(s, k); return; }
        if (t.squadron >= 0 && size_t(t.squadron) < squadrons.size()) {
            const Squadron& o = squadrons[size_t(t.squadron)];
            if (o.port >= 0) { if (q.port < 0 && q.port != o.port) { q.task.port = o.port; head(s, k, book->ports[size_t(o.port)].at, o.port); } return; }
            if (o.path.empty() || o.station >= 0) return;
            const Point to = o.path.back();
            head(s, k, to, o.task.port >= 0 && (o.task.order == Order::Move || o.task.order == Order::Stay || o.task.order == Order::Escape) ? o.task.port : -1);
        }
        return;
    case Order::Lay:
        head(s, k, t.at, -1);
        return;
    default: {                                                  // up and down about the place
        const Point here = along(q, q.gone);
        const double r = t.reach * 0.75, line = int(lot(k, 2, hour / 24) * 8) * kPi / 8, off = std::cos(line) * (double(here.x) - t.at.x) + std::sin(line) * (double(here.y) - t.at.y), a = off > 0 ? line + kPi : line;       // along one line for a day, to its farther end
        bool hot = false;
        for (int n = 0; n < 8; ++n) {
            const double b = a + n * kPi / 4;
            const Point p{int32_t(t.at.x + std::cos(b) * r), int32_t(t.at.y + std::sin(b) * r)};
            if (!book->water.open(p) || (q.sea() && apart(p, here) < t.reach * 0.4)) continue;
            bool fire = false;                                  // not under guns on the shore
            for (auto& o : batteries) fire |= !o.given && o.left > 100 && s.enemies(q.nation, o.nation) && apart(o.at, p) < std::min(o.guns.range * 0.8, 17000.0) + 1500;
            hot |= fire;
            if (fire) continue;
            if (head(s, k, p, -1)) return;
        }
        if (hot && !q.held) { q.task = {}, q.why = int16_t(Why::TooStrong), q.rest = hour + 12; if (q.sea()) home(); return; }          // nothing to be done there but be shot at
        if (const int near = book->water.nearest(t.at); near >= 0) head(s, k, book->water.middle(near), -1);
        return;
    }
    }
}

void Navy::lay(const Shore& s, int k) {
    Squadron& q = squadrons[size_t(k)];
    q.run.clear(), q.knots = 0;
    if (!q.sea() || q.path.empty()) return;
    const bool in = q.task.port >= 0 && !book->ports[size_t(q.task.port)].station && apart(q.path.back(), book->ports[size_t(q.task.port)].lane.empty() ? q.path.back() : book->ports[size_t(q.task.port)].lane.back()) < 10;
    const int full = knots(q, true), easy = knots(q, false);
    int speed = q.task.order == Order::Escape || q.task.order == Order::Strike || (q.task.order == Order::Lay && q.kind == Kind::Destroyer) ? full * 4 / 5 : q.task.order == Order::Move || q.task.order == Order::Lay || (q.task.order == Order::Escort && q.task.squadron < -1) ? std::max(easy, full * 3 / 5) : q.task.order == Order::Support ? std::min(full, 12) : easy;
    if (q.kind == Kind::Submarine && s.war(q.nation)) speed = std::min(speed, 7);      // under water by day: the mean of both
    if (q.task.order == Order::Escort && q.task.squadron >= 0) speed = std::min(full, std::max(speed, int(squadrons[size_t(q.task.squadron)].knots)));
    // Whoever leaves port does so within the first half hour.
    int second = q.sailed == hour ? int(chance(k, 4) * 1500) : 0;
    double way = q.gone;
    q.run.push_back({0, q.gone});
    if (second) q.run.push_back({second, q.gone});
    for (int legs = 0; legs < 40 && second < 3600; ++legs) {
        double l = 0;
        size_t i = 1;
        while (i < q.path.size() && l + apart(q.path[i - 1], q.path[i]) <= way + 0.5) l += apart(q.path[i - 1], q.path[i]), ++i;
        const double all = l;
        if (i >= q.path.size()) {                               // at the end of the way
            if (in) {
                for (int o : q.ships) if (ships[size_t(o)].fit() && (ships[size_t(o)].berth < 0 || ships[size_t(o)].home != q.task.port)) moor(o, q.task.port);
                const double end = all + tail(q), v = kLaneKnots * kMile / 3600;
                const int left = 3600 - second;
                const int need = int((end - way) / v) + 1;
                way = std::min(end, way + v * left), second += std::min(left, need);
                q.run.push_back({second, int32_t(way)});
                if (second < 3600) q.run.push_back({3600, int32_t(way)});
                break;
            }
            const bool goes = q.task.order == Order::Patrol || q.task.order == Order::Hunt || q.task.order == Order::Block || q.task.order == Order::Sweep || q.task.order == Order::Raid || q.task.order == Order::Train
                // Whoever has been in a fight has lost the way he had, and looks for it again.
                || q.task.order == Order::Stay || q.task.order == Order::Move || q.task.order == Order::Escape || q.task.order == Order::Lay;
            if (!goes) { q.run.push_back({3600, int32_t(way)}); break; }
            // The next leg is bent on from here.
            const auto run = q.run;
            const int32_t was = q.gone;
            q.gone = int32_t(all);
            const size_t before = q.path.size();
            sail(s, k);
            // head() has dropped what lay far behind: the hour's marks move with it.
            const int32_t shift = q.gone - int32_t(all);
            q.run = run;
            for (auto& n : q.run) n.way += shift;
            q.gone = was + shift, way = all + shift;
            if (q.path.size() == before && shift == 0 && span(q) <= way + 1) { q.run.push_back({3600, int32_t(way)}); break; }
            continue;
        }
        const double end = l + apart(q.path[i - 1], q.path[i]);
        const int v = q.limit[i] ? std::min<int>(speed, q.limit[i]) : speed;
        const double fast = std::max(1, v) * kMile / 3600;
        const int need = std::max(1, int((end - way) / fast));
        if (second + need >= 3600) way += fast * (3600 - second), second = 3600;
        else way = end, second += need;
        q.knots = int16_t(std::max<int>(q.knots, v));
        q.run.push_back({second, int32_t(way)});
    }
    if (q.run.back().second < 3600) q.run.push_back({3600, q.run.back().way});
}

void Navy::pack(int k) {
    Squadron& q = squadrons[size_t(k)];
    const double keep = length(q) + 6000;
    double l = 0;
    size_t drop = 0;
    for (size_t i = 0; i + 1 < q.path.size(); ++i) { l += apart(q.path[i], q.path[i + 1]); if (q.gone - l > keep) drop = i + 1; else break; }
    if (!drop) return;
    double cut = 0;
    for (size_t i = 0; i < drop; ++i) cut += apart(q.path[i], q.path[i + 1]);
    q.path.erase(q.path.begin(), q.path.begin() + long(drop)), q.limit.erase(q.limit.begin(), q.limit.begin() + long(drop));
    q.gone -= int32_t(cut);
}

int Navy::haven(const Shore& s, int k, bool neutral) const {
    const Squadron& q = squadrons[size_t(k)];
    const Point here = q.port >= 0 ? book->ports[size_t(q.port)].at : along(q, q.gone);
    int best = -1;
    double far = 1e18;
    for (size_t i = 0; i < book->ports.size(); ++i) {
        const Port& p = book->ports[i];
        if (p.station || int(i) == q.port) continue;
        const uint8_t o = holder(s, p);
        if (!o || s.enemies(q.nation, o)) continue;
        const bool ours = o == q.nation, friends = s.lets(q.nation, o);
        if (neutral ? friends || s.war(o) : !friends) continue;
        // To a friend's port only when there is none of one's own near by.
        if (const double d = apart(p.at, here) * (ours ? 1 : 1.6) * (neutral ? 0.6 + 0.8 * lot(k, 9, int(i)) : 1) + (p.size < 2 ? 60000 : 0); d < far) far = d, best = int(i);
    }
    return best;
}

// ---- The hour -------------------------------------------------------------------------------------------------
void Navy::begin(const Shore& s) {
    seed_ = s.seed, hour = s.hour;
    known.assign(kNations, {}), atFirst.clear();
    for (auto& p : book->ports) atFirst.push_back(s.owner(p.at));
    for (size_t i = 0; i < ships.size(); ++i) {
        Ship& a = ships[i];
        if (a.state == State::Building || a.home < 0 || book->ports[size_t(a.home)].station) continue;
        if (a.squadron < 0 || squadrons[size_t(a.squadron)].port >= 0) moor(int(i), a.home);
    }
    for (auto& q : squadrons) if (q.sea() && !q.path.empty()) if (q.task.port < 0) q.task.until = 0;
    enlist(), look(s), muster();
}

int Navy::add(Ship s) { both([&](Navy& n) { n.ships.push_back(s); }); return int(ships.size()) - 1; }
void Navy::promise(int k, int due) { both([&](Navy& n) { n.ships[size_t(k)].due = due; }); }
void Navy::drop(int k, State end, const std::string& fate) { both([&](Navy& n) { Ship& a = n.ships[size_t(k)]; a.state = end, a.endHour = n.hour, a.fate = fate, a.due = -1; }); }
void Navy::recast(int k, int type, Kind kind) { both([&](Navy& n) { Ship& a = n.ships[size_t(k)]; const Class& c = n.book->classes[size_t(type)]; a.type = int16_t(type), a.kind = kind, a.miles = c.range, a.torpedoes = int16_t(c.torpedoes); for (auto& o : n.ships) if (o.kind == kind && o.look >= 0) { a.look = o.look; if (o.nation == a.nation) break; } }); }
void Navy::reread(std::shared_ptr<const Book> b) { both([&](Navy& n) { n.book = b; }); }
void Navy::join(const Shore& s) {
    if (hour % 24 != 5 && hour > 5) return;
    for (size_t i = 0; i < ships.size(); ++i) {
        Ship& a = ships[i];
        if ((a.state != State::Building && a.state != State::Refit) || a.due < 0 || a.due > hour) continue;
        const bool fresh = a.state == State::Building;
        const uint8_t holds = book->ports[size_t(a.home)].station ? a.nation : holder(s, book->ports[size_t(a.home)]);
        if (!s.lets(a.nation, holds)) { if (s.enemies(a.nation, holds)) a.state = State::Taken, a.endHour = hour, a.fate = "taken in the yard"; else a.due = hour + 24 * 30; continue; }
        a.state = State::Ready;
        if (a.berth < 0 && !book->ports[size_t(a.home)].station) moor(int(i), a.home);
        // To others of its kind in that port, else a squadron of its own.
        int to = -1;
        if (a.kind != Kind::Submarine && a.kind != Kind::Battleship && a.kind != Kind::Carrier) for (size_t k = 0; k < squadrons.size() && to < 0; ++k) if (const Squadron& q = squadrons[k]; q.nation == a.nation && q.kind == a.kind && q.port == a.home && fit(q) > 0 && fit(q) < 5) to = int(k);
        if (to < 0) {
            Squadron q;
            q.name = a.name, q.nation = a.nation, q.kind = a.kind, q.home = a.home;
            if (book->ports[size_t(a.home)].station) q.station = a.home; else q.port = a.home;
            squadrons.push_back(std::move(q)), to = int(squadrons.size()) - 1;
        }
        squadrons[size_t(to)].ships.push_back(int32_t(i)), a.squadron = to;
        if (squadrons[size_t(to)].fleet < 0) muster();
        const Point p = book->ports[size_t(a.home)].at;
        tell(0, p, a.nation, 0, a.kind <= Kind::Cruiser ? 1 : 0, a.name + (fresh ? " joins the fleet" : " has left the dockyard"), to, int(i), true);
    }
    // Ports that have changed hands: whoever lies there and cannot sail is lost with them.
    for (size_t i = 0; i < ships.size(); ++i) {
        Ship& a = ships[i];
        if (a.gone() || a.home < 0 || a.state == State::Building || book->ports[size_t(a.home)].station || (a.squadron >= 0 && squadrons[size_t(a.squadron)].port < 0)) continue;
        const Point p = book->ports[size_t(a.home)].at;
        const uint8_t o = holder(s, book->ports[size_t(a.home)]);
        if (!o || !s.enemies(a.nation, o)) continue;
        const bool sunk = chance(int(i), 5) < 0.7f;             // most crews had the time for it: Hel, Gdynia, later Cherbourg and Toulon
        give(int(i), sunk ? State::Scuttled : State::Taken, sunk ? Cause::Scuttled : Cause::Taken, o, p, 0, sunk ? "scuttled at " + book->ports[size_t(a.home)].name : "taken at " + book->ports[size_t(a.home)].name);
        tell(0, p, a.nation, o, a.kind <= Kind::Destroyer ? 2 : 1, a.name + (sunk ? " is scuttled at " : " is captured at ") + book->ports[size_t(a.home)].name, a.squadron, int(i));
    }
}


void Navy::plan(const Shore& s) {
    if (!*this) return;
    here_ = kFar;
    for (auto& a : ships) if (a.nation >= here_ && (a.squadron < 0 ? a.home >= 0 && !book->ports[size_t(a.home)].station : squadrons[size_t(a.squadron)].station < 0)) here_ = a.nation + 1;       // whoever has ships on this chart
    if (!anew_) {                                               // what decide() goes back to; kept only while a warship of ours can meet somebody
        was_.reset();
        if (s.player && s.war(s.player) && std::any_of(squadrons.begin(), squadrons.end(), [&](const Squadron& q) { return q.nation == s.player && q.sea() && q.kind != Kind::Submarine && !q.ships.empty(); })) was_ = light();
        wasFor_ = s.hour;
    }
    hour = s.hour, seed_ = s.seed, friends_ = s.friends;
    before = {std::move(salvoes), std::move(blows)};
    salvoes.clear(), blows.clear(), clashes.clear(), falls.clear(), coming.clear(), after_.clear(), works_.clear(), shot.clear();
    join(s);
    for (size_t i = 0; i < batteries.size(); ++i) if (Battery& b = batteries[i]; !b.given && !s.stands(b.unit, b.nation, b.at)) b.given = true;
    if (s.weighed) shy.assign(s.shy.begin(), s.shy.end());
    staffs(s);
    if (!book->routes.empty()) escorts(s);
    for (size_t k = 0; k < squadrons.size(); ++k) {
        Squadron& q = squadrons[k];
        if (q.ships.empty()) continue;
        if (q.nextIn >= 0 && q.nextIn-- <= 0) {
            if (q.station >= 0 && q.next.order == Order::Move && q.next.port >= 0) if (const Course c = onward(int(k), q.next.port, s)) cross(int(k), c), q.next.at = c.gate;       // a new journey, from where it is
            q.nextIn = -1, q.task = q.next;
            if (q.sea()) pack(int(k)), sail(s, int(k));
        }
        if (q.station >= 0) {                                   // beyond the map
            if (q.back >= 0 && hour >= q.back) {
                q.back = -1, std::erase_if(ocean.crossings, [&](auto& c) { return c.squadron == int(k); });
                if (q.task.order == Order::Move && q.task.port >= 0 && q.task.port != q.station && !book->ports[size_t(q.task.port)].station) {
                    q.path = {q.task.at == Point{} ? book->ports[size_t(q.station)].at : q.task.at}, q.limit = {0}, q.gone = 0, q.station = -1, q.sailed = hour;
                    head(s, int(k), book->ports[size_t(q.task.port)].at, q.task.port);
                } else if (q.task.order == Order::Move && q.task.port >= 0 && book->ports[size_t(q.task.port)].station) {
                    q.station = q.home = q.task.port;
                    for (int i : q.ships) ships[size_t(i)].home = int16_t(q.station);
                    tell(1800, book->ports[size_t(q.station)].at, q.nation, 0, q.nation < kFar, q.name + " has arrived at " + book->ports[size_t(q.station)].name, int(k), -1, true), q.task = {};
                }
            } else if (q.back < 0 && q.task.order == Order::Move && q.task.port >= 0 && q.task.port != q.station) if (const Course c = onward(int(k), q.task.port, s)) cross(int(k), c), q.task.at = c.gate;
        }
        if (q.port >= 0 && q.task.order != Order::Stay && hour >= q.rest && hour >= q.task.from) {
            if (q.task.order == Order::Lay) for (int i : q.ships) if (Ship& a = ships[size_t(i)]; a.fit()) a.mines = std::max(a.mines, std::min(int16_t(book->classes[size_t(a.type)].mines), int16_t(q.kind == Kind::Submarine ? 9 : 999)));      // taken on board for the occasion
            sail(s, int(k));
        }
        else if (q.sea() && q.path.size() < 2) sail(s, int(k));
        if (q.port >= 0 || !shepherd(s, int(k))) lay(s, int(k));
    }
    minefields(s);
    meetings(s);
    bombard(s);
    raids(s);
    trade(s);
    oceans(s);
    std::stable_sort(salvoes.begin(), salvoes.end(), [](const Salvo& a, const Salvo& b) { return a.second < b.second; });
    std::stable_sort(blows.begin(), blows.end(), [](const Blow& a, const Blow& b) { return a.second < b.second; });
    std::stable_sort(coming.begin(), coming.end(), [](const News& a, const News& b) { return a.second < b.second; });
    look(s);
}

void Navy::settle(const Shore& s) {
    if (!*this) return;
    tally();
    for (auto& [i, a] : after_) { const int16_t berth = ships[size_t(i)].berth, home = ships[size_t(i)].home; ships[size_t(i)] = a, ships[size_t(i)].berth = berth, ships[size_t(i)].home = home; }
    for (auto& [i, b] : works_) { Battery& o = batteries[size_t(i)]; b.pits = o.pits, b.facing = o.facing, o = b; }       // which are not in a save
    if (hour % 24 == 0) std::erase_if(mines, [](const Mines& m) { return m.left <= 0; });
    after_.clear(), works_.clear();
    for (size_t k = 0; k < squadrons.size(); ++k) {
        Squadron& q = squadrons[k];
        std::erase_if(q.ships, [&](int i) { return ships[size_t(i)].gone(); });
        if (q.ships.empty()) { q.path.clear(), q.limit.clear(), q.run.clear(), q.held = false; continue; }
        if (!q.sea() || q.run.empty()) continue;
        const double made = q.run.back().way - q.run.front().way;
        q.gone = q.run.back().way;
        int place = 0;
        for (int i : q.ships) if (Ship& a = ships[size_t(i)]; a.fit()) {
            const Class& c = book->classes[size_t(a.type)];
            const double fast = std::max(1.0, double(q.knots) / c.cruise);        // fuel for a mile rises with the square of the speed
            a.miles = std::max(0, a.miles - int(made / kMile * (0.4 + 0.6 * fast * fast)) - (chance(i, 6) < 0.5f));
            if (q.gone - place * gap(q.kind) > 0 && q.gone < span(q) && a.berth >= 0 && a.home != q.task.port) a.berth = -1;
            if (q.gone - place * gap(q.kind) > 0 && hour - q.sailed < 2 && q.gone < span(q) - 1) a.berth = -1;
            ++place;
        }
        const double all = span(q);
        if (q.task.port >= 0 && book->ports[size_t(q.task.port)].station && q.gone + 1 >= all && book->gate(q.path.back()) >= 0) arrive(s, int(k));
        else if (q.task.port >= 0 && q.gone + 1 >= all + (book->ports[size_t(q.task.port)].station ? 0 : tail(q)) && apart(q.path.back(), book->ports[size_t(q.task.port)].lane.empty() ? book->ports[size_t(q.task.port)].at : book->ports[size_t(q.task.port)].lane.back()) < 9000) arrive(s, int(k));
        else if (q.task.order == Order::Lay && q.gone + 1 >= all) {
            // Along the line; the harbour's side of it is known to its own navy.
            int n = 0;
            for (int i : q.ships) n += ships[size_t(i)].mines, ships[size_t(i)].mines = 0;
            // Without a plan that says so: a few kilometres across the fairway, whichever way that runs.
            const double a = chance(int(k), 10) * kPi, l = 1500 + std::min(3000, n * 40);
            Point to{int32_t(q.task.at.x + std::cos(a) * l), int32_t(q.task.at.y + std::sin(a) * l)};
            for (auto& p : book->plans) if (p.nation == q.nation && p.task.order == Order::Lay && p.task.at == q.task.at) to = p.to;
            if (n > 0) {
                Nations told{q.nation};                        // neutrals are warned of it, and friends
                for (int o = 1; o < here_; ++o) if (!s.enemies(q.nation, uint8_t(o))) told.add(o);
                mines.push_back({q.nation, q.task.at, to, (q.kind == Kind::Submarine || q.kind == Kind::Destroyer) && chance(int(k), 11) * 100 < book->conduct[q.nation][size_t(Conduct::Magnetic)], int16_t(std::min(n, 30000)), int16_t(std::min(n, 30000)), hour, told, false});
                if (charged(q)) fleets[size_t(q.fleet)].count.mines += n;
                coming.push_back({hour, 3000, q.task.at, q.nation, 0, 1, true, int32_t(k), -1, q.name + ": " + std::to_string(n) + " mines laid " + this->place(q.task.at)});
            }
            q.task = {}, q.why = int16_t(Why::Home), sail(s, int(k));
        }
        pack(int(k));
    }
    news.insert(news.end(), coming.begin(), coming.end());
    coming.clear(), clashes.clear(), falls.clear(), shot.clear();
}

void Navy::arrive(const Shore& s, int k) {
    Squadron& q = squadrons[size_t(k)];
    const int p = q.task.port;
    const Port& port = book->ports[size_t(p)];
    const Order was = q.task.order;
    const bool visit = was == Order::Move && q.task.until == kVisit && p != q.home && !port.station && !s.war(q.nation);
    const int gate = port.station && !q.path.empty() ? book->gate(q.path.back()) : -1;
    q.path.clear(), q.limit.clear(), q.run.clear(), q.gone = 0, q.knots = 0;
    if (port.station) {
        q.station = p, q.back = hour + port.miles / std::max(8, knots(q, false)), q.home = p, q.task = {};
        const auto shut_ = shutOut(&s, q.nation);
        const Point from = gate >= 0 ? book->gates[size_t(gate)].at : port.at;
        int near = gate;
        if (near < 0) for (size_t g = 0; g < book->gates.size(); ++g) if (near < 0 || apart(book->gates[g].at, from) < apart(book->gates[size_t(near)].at, from)) near = int(g);
        if (Course c; near >= 0 && port.point >= 0) if ((c.way = book->net.way(book->gates[size_t(near)].point, port.point, shut_))) cross(k, c);
        return;
    }
    q.port = p;
    const uint8_t holds = holder(s, port);
    if (s.war(q.nation) && holds && !s.lets(q.nation, holds) && !s.enemies(q.nation, holds)) {       // more than a day in a neutral's port, and he keeps the ship
        for (int i : q.ships) {
            Ship& a = ships[size_t(i)];
            if (a.gone()) continue;
            a.state = State::Interned, a.endHour = hour, a.fate = "interned at " + port.name, a.squadron = -1;
            losses.push_back({hour, a.nation, holds, a.kind, a.tons, i, uint8_t(Cause::Interned)});
            tell(3500, port.at, a.nation, holds, a.kind <= Kind::Destroyer || a.kind == Kind::Submarine ? 2 : 1, a.name + " is interned at " + port.name, k, i);
            const Pose b = berth(i, p);                         // not at(): that asks a ship that is gone where she ended
            a.end = {int32_t(b.x), int32_t(b.y)}, a.shallow = true;
        }
        q.ships.clear();
        return;
    }
    if ((was == Order::Move && !visit) || was == Order::Escape) q.home = p;
    if (was != Order::Escort) q.task = {};
    // Fuel, shells and small repairs. A destroyer coals in some ten hours, a battleship in a day; large harbours are quicker. Invented.
    int worst = 1000, empty = 0;
    for (int i : q.ships) if (const Ship& a = ships[size_t(i)]; a.fit()) worst = std::min({worst, int(a.hull), int(a.engine), int(a.guns)}), empty = std::max(empty, 1000 - a.miles * 1000 / std::max(1, book->classes[size_t(a.type)].range));
    // Between two patrols an ocean boat lay in port for 32 days in the mean, 17 to 57 (Dönitz's war log, 20 cases of autumn 1939); a small one for some twelve [ours].
    const int was_ = q.sailed >= 0 ? hour - q.sailed : 0;
    q.rest = hour + (q.kind == Kind::Submarine && s.war(q.nation) && was_ > 48 ? 24 * (book->classes[size_t(ships[size_t(q.ships[0])].type)].torpedoes > 8 ? 17 + int(30 * lot(q.ships[0], 145, hour / 24)) : 8 + int(8 * lot(q.ships[0], 145, hour / 24))) : 4) + empty / 60 + (worst < 900 ? (1000 - worst) / 3 : 0);
    q.sailed = -1;
    if (visit) {                                                // five days, and home again by the same order: in peace nobody else would send her
        guests.push_back({k, p}), q.held = false, q.rest = std::max(q.rest, hour + 5 * 24);
        if (q.home >= 0 && q.home != p) q.task.order = Order::Move, q.task.port = q.home, q.task.until = kVisit;
        return;
    }
    if (was == Order::Move || was == Order::Escape) tell(3500, port.at, q.nation, 0, s.war(q.nation) && q.kind <= Kind::Destroyer ? 1 : 0, q.name + " has arrived at " + port.name, k, -1, true);
}

// In port: fuel, shells, and hands on what is broken.
static void mend(Ship& a, const Class& c, int size, bool more) {
    a.miles = std::min(c.range, a.miles + c.range / 14), a.shells = int16_t(std::min(1000, a.shells + 60)), a.small = int16_t(std::min(1000, a.small + 80)), a.charges = int16_t(std::min(1000, a.charges + 100));
    if (a.torpedoes < c.torpedoes) ++a.torpedoes;
    a.flood = int16_t(std::max(0, a.flood - 60));
    // A shipyard gives a wrecked destroyer back in some four months, a battleship in a year. Invented; Leberecht Maass was a week in hand for one hit.
    const int step = (size >= 3 ? 2 : size == 2 ? 1 : 0) + (more && size >= 2);
    a.hull = int16_t(std::min(1000, a.hull + (a.tons > 8000 ? step - 1 : step))), a.engine = int16_t(std::min(1000, a.engine + step)), a.guns = int16_t(std::min(1000, a.guns + step));
}

// ---- Who knows what -------------------------------------------------------------------------------------------
void Navy::look(const Shore& s) {
    // Harbours at work, once an hour as well.
    for (auto& q : squadrons) if (q.port >= 0) for (int i : q.ships) if (ships[size_t(i)].fit()) mend(ships[size_t(i)], book->classes[size_t(ships[size_t(i)].type)], friendly(s, q.nation, q.port) ? book->ports[size_t(q.port)].size : 1, hasty[q.nation] && hour % 2);
    std::vector<Point> where(squadrons.size());
    std::vector<uint8_t> here(squadrons.size(), 0);
    for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; !q.ships.empty() && q.station < 0 && fit(q)) { const Pose p = lead(int(k), 1800); where[k] = {int32_t(p.x), int32_t(p.y)}, here[k] = 1; }
    for (int n = 1; n < here_; ++n) {
        if (!s.war(uint8_t(n)) && n != s.player) continue;
        auto& files = known[size_t(n)];
        std::vector<int> eyes;                                  // who looks for it
        for (size_t o = 0; o < squadrons.size(); ++o) if (here[o] && s.allied(uint8_t(n), squadrons[o].nation) && s.war(uint8_t(n))) eyes.push_back(int(o));
        std::vector<Point> ours;
        for (auto& p : book->ports) if (!p.station && s.allied(uint8_t(n), holder(s, p))) ours.push_back(p.at);
        std::vector<const Planes*> wings;
        for (auto& p : s.planes) if (s.allied(uint8_t(n), p.nation)) wings.push_back(&p);
        const bool first = files.empty();
        files.resize(squadrons.size());
        for (size_t k = 0; k < squadrons.size(); ++k) {
            const Squadron& q = squadrons[k];
            Sight& f = files[k];
            if (q.ships.empty()) { f.hour = -1; continue; }
            if (!here[k] || (s.war(uint8_t(n)) && !first && !s.enemies(uint8_t(n), q.nation)) || s.allied(uint8_t(n), q.nation)) continue;
            auto note = [&](uint8_t flags) {
                const Pose p = lead(int(k), 1800);
                f.hour = hour, f.at = where[k], f.heading = p.speed > 1 ? int16_t((int(std::lround(p.heading * 57.29578)) + 360) % 360) : int16_t(-1), f.ships = uint8_t(std::min(200, fit(q))), f.kind = uint8_t(q.kind), f.flags = uint8_t(flags | (q.port >= 0 ? Sight::Port : 0));
            };
            // In peace the attachés count masts; who has just come under the files of a war keeps what they said.
            if (first || !s.war(uint8_t(n))) { if (q.port >= 0 && (first || hour % 24 == 12)) note(Sight::Peace | Sight::Named); if (!s.war(uint8_t(n))) continue; }
            if (!s.enemies(uint8_t(n), q.nation)) continue;
            const bool night = dark(where[k], 1800);
            const int clear = sight(where[k], hour);
            const bool low = q.kind == Kind::Submarine;
            bool seen = false, close = false;
            const double eye = low ? (night ? 2000 : 1500) : std::min<double>(clear, q.kind == Kind::FastBoat ? 9000 : 24000) * (night ? 0.22 : 1);
            for (int o : eyes) if (std::abs(where[size_t(o)].x - where[k].x) < 25000) if (const double d = apart(where[size_t(o)], where[k]); d < eye) { seen = true, close = d < 9000; if (close) break; }
            for (auto& b : batteries) if (!b.given && s.allied(uint8_t(n), b.nation) && apart(b.at, where[k]) < eye) seen = true;
            if (!seen && !low) for (Point p : ours) if (apart(p, where[k]) < std::min(eye, 15000.0)) { seen = true; break; }
            if (!seen && !night && clear > 6000) for (const Planes* w : wings) if (const Planes& p = *w; std::abs(p.at.x - where[k].x) < p.reach * 1000 && std::abs(p.at.y - where[k].y) < p.reach * 1000) if (const double d = apart(p.at, where[k]) / 1000; d < p.reach) {
                // A group that looks for ships near its field finds one in port on most days; far out at sea in one of ten. Ours.
                const double c = (low ? 0.01 : q.port >= 0 ? 0.10 : 0.05) * std::sqrt(p.planes / 20.0) * (1.2 - d / p.reach);
                if (chance(int(k) * 64 + n, 8, p.group) < c) { seen = true; break; }
            }
            if (seen) note(uint8_t(close || (f.flags & Sight::Named) ? Sight::Named : 0));
        }
    }
}
bool Navy::sees(uint8_t nation, int k, const Shore& s, Sight& out) const {
    const Squadron& q = squadrons[size_t(k)];
    if (q.ships.empty()) return false;
    if (s.allied(nation, q.nation)) {
        if (q.station >= 0) return false;
        const Pose p = lead(k, 0);
        out = {hour, {int32_t(p.x), int32_t(p.y)}, int16_t(-1), uint8_t(fit(q)), uint8_t(q.kind), uint8_t(Sight::Named | (q.port >= 0 ? Sight::Port : 0))};
        return true;
    }
    if (nation >= known.size() || size_t(k) >= known[nation].size()) return false;
    out = known[nation][size_t(k)];
    return out.hour >= 0 && (hour - out.hour < 72 || (out.flags & (Sight::Peace | Sight::Port)));
}

// ---- The player's hand ----------------------------------------------------------------------------------------
Navy::Reply Navy::consider(int k, const Task& t, const Shore& s) const {
    Reply r;
    const Squadron& q = squadrons[size_t(k)];
    if (!fit(q)) return r.no = "none of its ships can sail", r;
    if (q.station >= 0) {                                       // beyond the map: it can be called home, or to another station
        if (t.order != Order::Move || t.port < 0) return r.no = "it is on a distant station and can only be moved to another", r;
        if (t.port == q.station && (q.back < 0 || q.task.order != Order::Move)) return r.no = q.back < 0 ? "it is already there" : "it is already on its way there", r;
        if (q.back >= 0 && q.task.order == Order::Move && t.port == q.task.port) return r.no = "it is already on its way there", r;
        if (!friendly(s, q.nation, t.port)) return r.no = "that port is not open to us", r;
        const Course c = onward(k, t.port, s);
        if (!c) return r.no = "there is no way there by sea", r;
        r.ok = true, r.arrives = 1, r.hours = c.takes(std::max(8, knots(q, false)));
        return r;
    }
    Point to = t.at;
    if (t.order == Order::Move || t.order == Order::Strike || t.order == Order::Escape) { if (t.port < 0) return r.no = "there is no port there", r; to = book->ports[size_t(t.port)].station ? gateTo(s, q, t.port) : book->ports[size_t(t.port)].lane.empty() ? book->ports[size_t(t.port)].at : book->ports[size_t(t.port)].lane.front(); }
    if (t.order == Order::Stay) to = book->ports[size_t(std::max(0, q.home))].lane.empty() ? to : book->ports[size_t(q.home)].lane.front();
    if (t.order == Order::Escort && t.squadron < -1) {          // a convoy: to where it will be when they can be there
        const Convoy c = convoy(t.squadron);
        if (line(c).way.size() < 2 || (c.route != kTroops && traffic[size_t(c.route)].convoys < 0) || !ours(s, q.nation, c)) return r.no = "there is no convoy", r;
        const double go = std::max(1.0, knots(q, true) * 0.6 * kMile);
        double when = hour + 1.0;
        for (; when < hour + 60; when += 1) { const Pose p = station(c, std::clamp(made(c, when), 0.0, line(c).length), 0); const Point here = q.port >= 0 ? book->ports[size_t(q.port)].at : along(q, q.gone); if (std::hypot(p.x - here.x, p.y - here.y) * 1.25 < go * (when - hour - (q.port < 0 ? 0 : std::max(3, q.rest - hour)))) { to = {int32_t(p.x), int32_t(p.y)}; break; } }
        if (when >= hour + 60 || !guarded(c, when)) return r.no = "it cannot get there in time", r;
    }
    if (t.order == Order::Escort && t.squadron >= 0) to = along(squadrons[size_t(t.squadron)], squadrons[size_t(t.squadron)].gone);
    if (t.order == Order::Lay) {                                // in port they are taken on board for the occasion
        int n = 0;
        for (int i : q.ships) if (const Ship& o = ships[size_t(i)]; o.fit()) n += std::max<int>(o.mines, q.port >= 0 ? book->classes[size_t(o.type)].mines : 0);
        if (!n) return r.no = q.port >= 0 ? "it cannot carry mines" : "it has no mines on board", r;
    }
    if (t.order == Order::Move && !friendly(s, q.nation, t.port) && !(t.until == kVisit && !s.war(q.nation) && !s.war(holder(s, book->ports[size_t(t.port)])))) return r.no = "that port is not open to us", r;
    Water::Ship a;
    for (int i : q.ships) if (const Ship& o = ships[size_t(i)]; o.fit()) { const Class& c = book->classes[size_t(o.type)]; a.length = std::max(a.length, c.length), a.draught = std::max(a.draught, c.draught); }
    a.shut = shut(s, q.nation);
    const auto avoid = shun(s, q.nation, a.draught);
    a.avoid = &avoid;
    const Point from = q.port >= 0 ? (book->ports[size_t(q.port)].lane.empty() ? book->ports[size_t(q.port)].at : book->ports[size_t(q.port)].lane.front()) : along(q, q.gone);
    r.way = book->water.way(from, to, a);
    if (r.way.empty()) return r.no = "there is no way there by sea", r;
    double l = 0;
    for (size_t i = 0; i + 1 < r.way.size(); ++i) l += apart(r.way[i], r.way[i + 1]);
    if (l / kMile > miles(q) * 0.45) return r.no = "it does not have the fuel to go that far", r;
    r.ok = true;
    // By radio at once; in port with cold boilers steam takes a few hours: two for boats, six for the large ones. Ours.
    r.arrives = q.port < 0 ? 1 : std::max(q.kind <= Kind::Cruiser ? 6 : q.kind == Kind::FastBoat ? 1 : 3, q.rest - hour);
    r.hours = int(l / kMile / std::max(1, knots(q, false)));
    if (t.order == Order::Move && book->ports[size_t(t.port)].station) {
        const int g = book->gate(to);
        const Net::Way w = g < 0 ? Net::Way{} : book->net.way(book->gates[size_t(g)].point, book->ports[size_t(t.port)].point, shutOut(&s, q.nation));
        r.hours += w ? w.takes(std::max(8, knots(q, false))) : book->ports[size_t(t.port)].miles / std::max(8, knots(q, false));
    }
    return r;
}
Navy::Reply Navy::order(int k, const Task& t, const Shore& s) {
    Reply r = consider(k, t, s);
    if (!r.ok) return r;
    both([&](Navy& n) { Squadron& q = n.squadrons[size_t(k)]; q.held = true, q.next = t, q.nextIn = int16_t(r.arrives), q.why = int16_t(Why::Player), q.rest = std::min(q.rest, n.hour + r.arrives); });
    return r;
}
void Navy::release(int k) { both([&](Navy& n) { n.squadrons[size_t(k)].held = false, n.squadrons[size_t(k)].nextIn = -1, n.squadrons[size_t(k)].why = int16_t(Why::None); }); }
}  // namespace navy
