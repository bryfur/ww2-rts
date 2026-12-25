// Beyond Europe's chart: ways over the net of data/navy/oceans.tsv, and whoever is under way on them. What leaves the chart goes by a gate; out there it is a list of points and a clock. docs/oceans.md
#include "navy.hpp"
#include <cmath>
#include <set>

namespace navy {
using map::ball::Dir;
namespace {
constexpr double kMile = 1852, kPi = 3.14159265358979;
constexpr int kDearer = 115;                                    // per cent of the usual way by which another gate has to be the shorter one
}  // namespace

int Book::gate(Point p) const { for (size_t i = 0; i < gates.size(); ++i) if (apart(gates[i].at, p) < 9000) return int(i); return -1; }

std::vector<int16_t> Navy::shutOut(const Shore* s, uint8_t nation) const {
    std::vector<int16_t> out;
    if (s && nation) for (size_t i = 0; i < book->net.points.size(); ++i) for (auto& o : book->net.points[i].owners) for (size_t n = 1; n < book->nations.size(); ++n)
        if (book->nations[n] == o && s->enemies(uint8_t(n), nation) && !s->fallen[n]) out.push_back(int16_t(i));
    return out;
}

// starts: the first part of a way each, and the miles of it that are made already: from one end of the leg one is on, and from the other.
Navy::Course Navy::best(const std::vector<std::pair<Net::Way, int>>& starts, int to, const Shore* s, uint8_t nation, int draught, bool unarmed) const {
    const Net& net = book->net;
    const Port& port = book->ports[size_t(to)];
    const auto shut_ = shutOut(s, nation);
    Course out;
    int64_t least = int64_t(1) << 60;
    auto take = [&](int point, Point gate, int chart, int64_t dread) {
        for (auto& [first, made] : starts) if (const Net::Way on = net.way(first.by.back(), point, shut_, draught)) if (const int64_t v = first.miles - made + on.miles + (first.hours + on.hours) * 12 + chart + dread; v < least) {
            least = v, out.gate = gate, out.chart = chart, out.made = made, out.way = first;
            out.way.by.insert(out.way.by.end(), on.by.begin() + 1, on.by.end()), out.way.miles += on.miles, out.way.hours += on.hours;
        }
    };
    if (port.station) { if (port.point >= 0) take(port.point, {}, 0, 0); return out; }
    for (auto& g : book->gates) {
        const double metres = farther(to, g.at, s ? shut(*s, nation) : 0);
        if (metres > 9e8) continue;
        // Where the enemy is the stronger at sea and in the narrows, a steamer goes round Africa.
        int64_t dread = 0;
        if (unarmed && s && s->war(nation)) {
            const Point q = port.lane.empty() ? port.at : port.lane.front();
            for (const double t : {0.25, 0.5, 0.75}) { const auto [ours, his] = masters(nation, {int32_t(g.at.x + (double(q.x) - g.at.x) * t), int32_t(g.at.y + (double(q.y) - g.at.y) * t)}, *s); if (his > ours) dread += int64_t(metres / kMile) * 2; }
        }
        take(g.point, g.at, int(metres / kMile), dread);
    }
    return out;
}
Navy::Course Navy::course(int from, int to, const Shore* s, uint8_t nation, int draught, bool unarmed) const {
    if (from < 0 || to < 0 || from == to) return {};
    const Port &a = book->ports[size_t(from)], &b = book->ports[size_t(to)];
    if (a.station) { if (a.point < 0) return {}; Net::Way w; w.by = {a.point}; return best({{w, 0}}, to, s, nation, draught, unarmed); }
    if (!b.station) return {};                                  // the chart's own affair: Water::way
    Course c = course(to, from, s, nation, draught, unarmed);
    std::reverse(c.way.by.begin(), c.way.by.end());
    return c;
}
Navy::Course Navy::onward(int k, int to, const Shore& s) const {
    const Squadron& q = squadrons[size_t(k)];
    int draught = 0;
    for (int i : q.ships) if (const Ship& a = ships[size_t(i)]; a.fit()) draught = std::max(draught, book->classes[size_t(a.type)].draught);
    if (Abroad a; abroad(k, a) && a.by) {
        // On which leg it is, and how far along it.
        int m = 0;
        for (size_t i = 0; i + 1 < (*a.by).size(); ++i) m += book->net.link((*a.by)[i], (*a.by)[i + 1])->miles;
        m = std::max(0, m - a.left);
        for (size_t i = 0; i + 1 < (*a.by).size(); ++i) {
            const int16_t x = (*a.by)[i], y = (*a.by)[i + 1];
            const int l = book->net.link(x, y)->miles;
            if (m > l && i + 2 < (*a.by).size()) { m -= l; continue; }
            m = std::min(m, l);
            Net::Way go, turn;
            go.by = {x, y}, turn.by = {y, x}, go.miles = turn.miles = l;
            return best({{go, m}, {turn, l - m}}, to, &s, q.nation, draught, false);
        }
    }
    if (const Force* f = force(k)) { Net::Way w; w.by = {f->place}; return best({{w, 0}}, to, &s, q.nation, draught, false); }        // on its post
    return course(q.station, to, &s, q.nation, draught, false);
}
void Navy::cross(int k, const Course& c) {
    Squadron& q = squadrons[size_t(k)];
    std::erase_if(ocean.crossings, [&](auto& o) { return o.squadron == k; });
    for (Force& f : ocean.forces) std::erase(f.squadrons, k);   // it sails by itself from here
    const int fast = std::max(8, knots(q, false));
    q.back = hour + std::max(1, (c.way.miles - c.made + fast - 1) / fast + c.way.hours);
    ocean.crossings.push_back({k, hour, c.made, c.way.by});
}

// The edge of the chart that its station has always had, unless that is shut or another way is much the shorter.
Point Navy::gateTo(const Shore& s, const Squadron& q, int station) const {
    const Port& p = book->ports[size_t(station)];
    int from = q.port >= 0 ? q.port : q.home >= 0 && !book->ports[size_t(q.home)].station ? q.home : -1;
    if (q.port < 0 && !q.path.empty()) { double far = 1e18; const Point here = along(q, q.gone); for (size_t i = 0; i < book->ports.size(); ++i) if (!book->ports[i].station) if (const double d = apart(book->ports[i].at, here); d < far) far = d, from = int(i); }
    if (from < 0 || p.point < 0) return p.at;
    const auto shut_ = shutOut(&s, q.nation);
    const uint64_t closed = shut(s, q.nation);
    int own = -1;
    for (size_t g = 0; g < book->gates.size(); ++g) if (own < 0 || apart(book->gates[g].at, p.at) < apart(book->gates[size_t(own)].at, p.at)) own = int(g);
    auto miles = [&](int g) { const auto w = book->net.way(book->gates[size_t(g)].point, p.point, shut_); const double d = farther(from, book->gates[size_t(g)].at, closed); return !w || d > 9e8 ? 1e9 : w.miles + w.hours * 12 + d / kMile; };
    if (own < 0) return p.at;
    const double usual = miles(own);
    int to = own;
    double least = usual;
    for (int g = 0; g < int(book->gates.size()); ++g) if (const double v = miles(g); v < least) least = v, to = g;
    return usual < 1e9 && least * kDearer > usual * 100 ? p.at : book->gates[size_t(to)].at;
}

bool Navy::abroad(int k, Abroad& out, double second) const {
    const Squadron& q = squadrons[size_t(k)];
    if (q.station < 0 || q.ships.empty()) return false;
    const Port& p = book->ports[size_t(q.station)];
    if (p.point < 0) return false;
    out = {}, out.from = out.to = p.point, out.at = out.ahead = book->net.points[size_t(p.point)].at;
    if (const Force* f = force(k)) {
        out.force = f, out.at = whereabouts(*f, second, &out.ahead), out.arrives = f->until;
        if (f->phase == Force::There || f->by.empty()) return out.from = out.to = f->place, true;
        double all = 0;
        for (size_t i = 0; i + 1 < f->by.size(); ++i) all += book->net.link(f->by[i], f->by[i + 1])->miles;
        out.from = f->by.front(), out.to = f->by.back(), out.by = &f->by, out.left = int(std::lround(all * (1 - std::clamp((hour - f->since + second / 3600) / std::max(1, f->until - f->since), 0.0, 1.0))));
        return true;
    }
    if (q.back < 0) return true;
    for (auto& c : ocean.crossings) if (c.squadron == k && !c.by.empty()) {
        Net::Way w;
        w.by = c.by;
        for (size_t i = 0; i + 1 < c.by.size(); ++i) w.miles += book->net.link(c.by[i], c.by[i + 1])->miles;
        const double share = std::clamp((hour - c.sailed + second / 3600) / std::max(1, q.back - c.sailed), 0.0, 1.0), made = c.made + (w.miles - c.made) * share;
        out.by = &c.by, out.from = c.by.front(), out.to = c.by.back(), out.arrives = q.back, out.left = int(std::lround(w.miles - made));
        out.at = book->net.along(w, made, &out.ahead);
        break;
    }
    return true;
}
std::string Navy::placeAbroad(Dir at) const {
    const Net& net = book->net;
    int best = -1;
    double far = 1e18;
    for (size_t i = 0; i < net.points.size(); ++i) if (net.points[i].kind == Net::Harbour || net.points[i].kind == Net::Narrow) if (const double d = seaMiles(net.points[i].at, at) * (net.points[i].kind == Net::Harbour && net.points[i].size < 2 ? 1.3 : 1); d < far) far = d, best = int(i);
    if (best < 0) return "at sea";
    const auto& o = net.points[size_t(best)];
    const double d = seaMiles(o.at, at);
    const std::string name = (o.name.ends_with("Canal") || o.name.starts_with("Strait") ? "the " : "") + o.name;
    if (d < 25) return "off " + name;
    static const char* way[] = {"east", "north-east", "north", "north-west", "west", "south-west", "south", "south-east"};
    const Dir east = map::ball::unit({-o.at.y, o.at.x, 0}), north = map::ball::cross(o.at, east), v = at - o.at;
    const int miles = int(d) < 100 ? (int(d) + 5) / 10 * 10 : (int(d) + 25) / 50 * 50;
    return std::to_string(miles) + " miles " + way[int(std::lround(std::atan2(map::ball::dot(v, north), map::ball::dot(v, east)) / (kPi / 4))) & 7] + " of " + name;
}

void Navy::clocks() {
    if (!book || !book->net) return;
    std::erase_if(ocean.crossings, [&](auto& c) { return !soundCrossing(c); });       // a way that the table does not have any more
    std::erase_if(ocean.forces, [&](Force& f) {
        auto port = [&](int p, bool must) { return (p >= 0 || !must) && p < int(book->ports.size()) && (p < 0 || book->ports[size_t(p)].station); };
        bool ok = f.phase < Force::kPhases && f.what < Charge::kCharges && f.nation > 0 && f.nation < kNations && f.place >= 0 && port(f.base, true) && port(f.mark, false) && f.until >= f.since;
        for (int32_t k : f.squadrons) ok &= k >= 0 && size_t(k) < squadrons.size() && squadrons[size_t(k)].nation == f.nation && squadrons[size_t(k)].station >= 0;
        for (int16_t p : f.by) ok &= p >= 0;
        for (size_t i = 0; ok && i + 1 < f.by.size(); ++i) ok &= book->net.link(f.by[i], f.by[i + 1]) != nullptr;
        return !ok;
    });
    std::erase_if(ocean.decks, [&](auto& d) { return d.ship < 0 || size_t(d.ship) >= ships.size() || d.planes < 0; });
    std::erase_if(ocean.wars, [](auto& w) { return w.a >= kNations || w.b >= kNations; });
    for (size_t k = 0; k < squadrons.size(); ++k) if (Squadron& q = squadrons[k]; q.station >= 0 && q.back >= 0 && !q.ships.empty() && std::none_of(ocean.crossings.begin(), ocean.crossings.end(), [&](auto& c) { return c.squadron == int(k); })) {
        const bool move = q.task.order == Order::Move && q.task.port >= 0;
        Course c;
        if (move) c = course(q.station, q.task.port);
        else if (const Port& p = book->ports[size_t(q.station)]; p.point >= 0) for (auto& g : book->gates) if (const auto w = book->net.way(g.point, p.point); w && (!c || w.miles < c.way.miles)) c.way = w;
        if (c) ocean.crossings.push_back({int32_t(k), std::min(hour, q.back - c.way.takes(std::max(8, knots(q, false)))), 0, c.way.by});
    }
}
double Navy::tonsNear(uint8_t nation, Dir at, double metres) const {
    double near = 0, far = 0;
    for (size_t k = 0; k < squadrons.size(); ++k) if (const Squadron& q = squadrons[k]; q.nation == nation && q.station >= 0) for (int i : q.ships) if (ships[size_t(i)].fit()) {
        Abroad a;
        (abroad(int(k), a) && map::ball::metres(a.at, at) < metres ? near : far) += ships[size_t(i)].tons;
    }
    for (auto& s : ships) if (s.nation == nation && s.squadron < 0 && !s.gone() && s.state != State::Building) far += s.tons;      // laid up, or in a yard
    return near + far / 3;
}

bool Navy::soundCrossing(const Crossing& c) const {
    bool ok = c.squadron >= 0 && size_t(c.squadron) < squadrons.size() && c.made >= 0 && !c.by.empty() && squadrons[size_t(c.squadron)].station >= 0;
    for (int16_t p : c.by) ok &= p >= 0 && size_t(p) < book->net.points.size();
    for (size_t i = 0; ok && i + 1 < c.by.size(); ++i) ok &= book->net.link(c.by[i], c.by[i + 1]) != nullptr;
    return ok;
}
}  // namespace navy
