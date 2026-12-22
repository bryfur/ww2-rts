#include "camp.hpp"
#include "calendar.hpp"
#include "map/parts.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace deploy {
using namespace campaign;
namespace {
constexpr double kPi = 3.14159265358979;
uint32_t mix(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
uint32_t mix(uint32_t a, uint32_t b, uint32_t c = 0) { return mix(mix(mix(a * 0x9e3779b1u + 7) ^ b * 0x85ebca77u) ^ c * 0xc2b2ae3du); }
double unit(uint32_t h) { return double(h >> 8) / 16777216.0; }
Point turned(Point p, Point ahead) { return {ahead.x * p.x - ahead.y * p.y, ahead.y * p.x + ahead.x * p.y}; }        // p: forward and left
double off(Point a, Point b) { return std::hypot(a.x - b.x, a.y - b.y); }
float yawOf(Point d) { return float(std::atan2(d.y, d.x)); }

// Everything of one place, laid out round a middle and along a direction.
struct Layer {
    Camps& out;
    Chart& chart;
    uint32_t seed;
    uint8_t nation;
    Point at, ahead;
    uint32_t n = 0;
    bool clear(Point p) const { const auto c = chart.cover(p.x, p.y); return c != sim::Water && c != sim::Wood && c != sim::Buildings && !chart.road(p.x, p.y) && !chart.barred(p.x, p.y); }
    // `forward`, `left`: metres from the middle; turn: from its direction. Not in a house, a wood or on a road.
    void put(const char* name, double forward, double left, double turn = 0, double loose = 0.06) {
        const uint32_t h = mix(seed, ++n);
        const Point q = turned({forward, left}, ahead), p{at.x + q.x, at.y + q.y};
        if (clear(p)) out.things.push_back({uint64_t(seed) << 32 | n, p, yawOf(ahead) + float(turn + (unit(h) - 0.5) * loose * 2), name, nation});
    }
    void men(Folk f, double forward, double left, int kind = -1, double turn = 0) {
        const Point q = turned({forward, left}, ahead);
        out.crews.push_back({uint64_t(seed) << 32 | 0x80000000u | ++n, {at.x + q.x, at.y + q.y}, turned({std::cos(turn), std::sin(turn)}, ahead), f, kind, nation});
    }
};
// The nearest place to p with room for something so long and so wide, whichever way it lies: most of it open, off the road.
Point roomy(Chart& chart, Point p, double reach, double length, double width) {
    Point best = p;
    double least = 1e18;
    for (int k = 0; k < 90; ++k) {
        const double a = k * 2.399963, d = reach * std::sqrt(k / 90.0);
        const Point q{p.x + std::cos(a) * d, p.y + std::sin(a) * d};
        double cost = d / 15;
        for (int j = -1; j <= 1; ++j) for (int i = -2; i <= 2; ++i) {
            const double x = q.x + i * length / 4, y = q.y + j * width / 2;
            cost += (chart.cover(x, y) == sim::Open ? 0 : 5) + (chart.road(x, y) || chart.barred(x, y) ? 5 : 0);
        }
        if (cost < least) least = cost, best = q;
    }
    return best;
}
}  // namespace

// Of those that are wider than the usual fifteen metres; the figures are from memory, good to a metre or so. The first that is found in the name.
double span(const std::string& plane) {
    static const std::pair<const char*, double> wide[] = {{"TB-3", 41}, {"Farman", 36}, {"F.221", 36}, {"Fw 200", 33}, {"Ju 52", 29}, {"TB-1", 29}, {"R-6", 29}, {"F.VII", 22}, {"Harrow", 27}, {"Virginia", 27}, {"Wellington", 26}, {"Whitley", 26}, {"Do 23", 26}, {"Do 11", 26},
        {"Heyford", 23}, {"LeO 45", 23}, {"LeO", 25}, {"Amiot", 25}, {"SM.81", 24}, {"SM.79", 21}, {"Z.1007", 25}, {"Bloch 131", 20}, {"Bloch 2", 23}, {"MB.2", 23}, {"Potez 54", 22}, {"He 111", 23}, {"Ju 86", 23}, {"Ju 88", 20}, {"Sidestrand", 22}, {"Overstrand", 22},
        {"BR.20", 22}, {"Ca.1", 22}, {"Hampden", 21}, {"Hereford", 21}, {"DB-3", 21}, {"SB", 20}, {"Hudson", 20}, {"Do 17", 18}, {"PZL.37", 18}, {"Anson", 17}, {"Blenheim", 17}, {"Battle", 17}, {"Bf 110", 16}, {"Ca.310", 16}, {"Potez 63", 16}};
    for (auto& [name, metres] : wide) if (plane.find(name) != std::string::npos) return metres;
    return 15;
}

// "6x PZL P.11c, 4x PZL P.11a", "R-5, I-5", "Anson I and Battle I": the type of the k-th of so many. Without numbers each has the same share, the first the most.
static std::string typeOf(const std::string& names, int k, int planes) {
    std::vector<std::pair<int, std::string>> all;
    int sum = 0, said = 0;
    for (size_t at = 0; at < names.size();) {
        const size_t a = names.find(", ", at), b = names.find(" and ", at), end = std::min(a, b), next = end == std::string::npos ? names.size() : end + (end == a ? 2 : 5);
        std::string one = names.substr(at, end == std::string::npos ? end : end - at);
        int n = 0;
        size_t x = 0;
        while (x < one.size() && one[x] >= '0' && one[x] <= '9') ++x;
        if (x && x + 1 < one.size() && one[x] == 'x' && one[x + 1] == ' ') n = std::atoi(one.c_str()), one = one.substr(x + 2);
        if (one.find_first_not_of("IVX") != std::string::npos) all.push_back({n, one}), sum += n, said += n > 0;         // "Vildebeest III, IV": the second is another mark of the first
        at = next;
    }
    if (all.size() < 2) return all.empty() ? names : all[0].second;
    if (said < int(all.size())) return all[size_t(int64_t(k) * int64_t(all.size()) / std::max(1, planes))].second;
    int at = int(int64_t(k) * sum / std::max(1, planes));
    for (auto& [n, one] : all) if ((at -= n) < 0) return one;
    return all.back().second;
}

Camps camps(Chart& chart, const Glimpse& c, const battlefield::Layout& l, const std::vector<Stream>& streams, const std::vector<map::Base>& bases, double reach) {
    Camps out;
    if (c.owner.empty()) return out;
    const Ground& g = *c.ground;
    const Point asked{c.x, c.y};
    auto middle = [&](int cell) { return Point{g.mapX(cell), g.mapY(cell)}; };
    // Beside the road at a square's crossroads, on open ground: `aside` metres from it.
    auto beside = [&](int cell, double aside, uint32_t h, Point& ahead) {
        const Point m = middle(cell), x = chart.crossroads(m.x, m.y);
        const double a = unit(h) * 2 * kPi;
        const Point p = chart.dry(x.x + std::cos(a) * aside, x.y + std::sin(a) * aside, 900, true);
        const double d = std::max(1.0, off(p, x));
        ahead = {(x.x - p.x) / d, (x.y - p.y) / d};
        return p;
    };

    // ---- Airfields
    // Every field of the map takes the groups of its square, the largest first; who finds none lies on a meadow.
    struct Field { Point at; double half; bool sheds; std::vector<const Glimpse::Flock*> groups; uint32_t seed; double axis = 0; };       // axis: of the strip, radians
    std::vector<Field> fields;
    for (auto& f : c.flocks) {
        static const char* const boats[] = {"London", "Do 18", "Stranraer", "He 59", "He 60", "He 115", "Sunderland", "J Wal", "Do Wal", "CAMS", "S.55", "S.62", "Z.501", "Z.506", "MBR", "Scapa", "Southampton", "Perth", "Rangoon", "Saro", "LeO 257"};       // on the water: no field, no picture yet
        if (std::any_of(std::begin(boats), std::end(boats), [&](const char* b) { return f.plane.find(b) != std::string::npos; }) || f.plane.empty()) continue;
        const map::Base* base = nullptr;
        for (auto& b : bases) if (!b.port && g.cellAt(b.x, b.y) == f.cell && (!base || b.size > base->size)) base = &b;
        const uint32_t seed = mix(uint32_t(f.cell), base ? 11 : 12);
        auto it = std::find_if(fields.begin(), fields.end(), [&](const Field& q) { return q.seed == seed; });
        if (it == fields.end()) {
            Field q{base ? Point{base->x, base->y} : middle(f.cell), base ? base->reach() * 0.74 : 330, base != nullptr, {}, seed, 0};
            if (off(q.at, asked) > reach + 6000) continue;
            // What stands in the way of a strip through p that way: from where the run begins to where they are fifty metres up, over its width.
            auto way = [&](Point p, double half, double a) {
                double cost = 0;
                for (double d = -half * 0.9; d < half * 0.85 + 650; d += 30) for (const int side : {-18, 0, 18}) {
                    const auto c = chart.cover(p.x + std::cos(a) * d - std::sin(a) * side, p.y + std::sin(a) * d + std::cos(a) * side);
                    cost += (c == sim::Buildings ? 3 : c == sim::Wood ? 2 : 0) + (d < half * 0.9 && chart.barred(p.x + std::cos(a) * d - std::sin(a) * side, p.y + std::sin(a) * d + std::cos(a) * side) ? 9 : 0);
                }
                return cost;
            };
            // Both ways along it, for the wind blows one way today and the other tomorrow.
            auto strip = [&](Point p, double half, double from, double to, double& best) {
                double least = 1e18;
                for (double a = from; a < to; a += kPi / 18) if (const double c = way(p, half, a) + way(p, half, a + kPi); c < least) least = c, best = a;
                return least;
            };
            if (base) strip(q.at, q.half, -1.2, 1.2, q.axis);   // the sheds stand in the north: nobody flies that way
            else {                                              // the most open ground near the middle of the square, and then where a strip is free
                std::vector<std::pair<double, Point>> places;
                for (int j = -5; j <= 5; ++j) for (int i = -5; i <= 5; ++i) {      // inside its square: the next one may have a field too
                    const Point p{q.at.x + i * 550, q.at.y + j * 550};
                    double w = std::hypot(i, j), low = 1e9, high = -1e9;
                    for (int k = 0; k < 80; ++k) {
                        const double a = k * 2.399963, d = 420 * std::sqrt(k / 80.0);
                        const Point s{p.x + std::cos(a) * d, p.y + std::sin(a) * d};
                        w += (chart.cover(s.x, s.y) == sim::Open ? 0 : 5) + (chart.road(s.x, s.y) || chart.barred(s.x, s.y) ? 9 : 0);
                        const double z = chart.height(s.x, s.y);
                        low = std::min(low, z), high = std::max(high, z);
                    }
                    w += std::max(0.0, high - low - 8) * 3;     // a slope of one in a hundred costs nothing
                    places.push_back({w, p});
                }
                std::stable_sort(places.begin(), places.end(), [](auto& a, auto& b) { return a.first < b.first; });
                double least = 1e18;
                for (size_t k = 0; k < 14; ++k) {
                    double axis = 0;
                    if (const double w = places[k].first + strip(places[k].second, 420, -kPi / 2, kPi / 2, axis); w < least) least = w, q.at = places[k].second, q.axis = axis;
                }
            }
            fields.push_back(q), it = fields.end() - 1;
        }
        it->groups.push_back(&f);
    }
    for (auto& b : bases) if (!b.port && off({b.x, b.y}, asked) < reach + 1000) {        // its hangars, tower, huts and tanks, as src/render/bridges.cpp shapes them for whoever is further off
        const int cell = g.cellAt(b.x, b.y);
        const uint8_t whose = cell >= 0 ? g.home[size_t(cell)] : uint8_t(0);
        const std::string& hangar = l.look(whose < c.names.size() ? c.names[whose] : "").hangar;
        const uint32_t seed = mix(uint32_t(int(b.x)), uint32_t(int(b.y)), 96);
        uint32_t n = 0;
        for (auto& p : map::parts(b, [](float, float) { return 0.0f; })) out.things.push_back({uint64_t(seed) << 32 | ++n, {b.x + p.x, b.y + p.y}, p.turn, (p.kind == map::PartKind::Hangar ? hangar : p.name()) + "_1", whose});
    }
    for (auto& b : bases) if (!b.port && off({b.x, b.y}, asked) < reach + 6000) out.plots.push_back({map::Plot::Field, b.x, b.y, 0, b.reach() * 0.74f + 55, b.reach() * 0.74f + 55});        // whether anybody is there today or not
    for (auto& f : fields) {
        int most = 0;
        double wide = 15;
        for (auto* q : f.groups) for (int k = 0; k < q->planes; ++k) ++most, wide = std::max(wide, span(typeOf(q->plane, k, q->planes)));
        // Room for the widest of them: from further away they are drawn half as large again.
        const double room = std::max(46.0, wide * 1.5 + 11);
        if (!f.sheds) f.half = 330 + std::clamp(most * room / 46 - 30, 0.0, 80.0) * 2.5;       // a meadow is as large as it has to be
        if (!f.sheds) out.plots.push_back({map::Plot::Field, f.at.x, f.at.y, float(f.axis), float(f.half + 40), float(f.half + 40)});
        // Into the wind, as far as the strip lets them: one way or the other, by the day.
        const uint32_t day = uint32_t(c.hour / 24);
        const double wind = f.axis + (mix(f.seed, day, 3) & 1 ? kPi : 0);
        const Point run{std::cos(wind), std::sin(wind)};
        // Parked round the edge, away from one another so that a bomb hits only one, from the east by the south to the west, in rows
        // if there are many; not where the others take off and land.
        std::vector<Point> stands;
        auto over = [&](Point p) {                              // beyond a railway or a stream: nobody taxis across that
            const double d = off(p, f.at);
            for (double s = 0; s < d; s += 25) if (const double x = f.at.x + (p.x - f.at.x) * s / d, y = f.at.y + (p.y - f.at.y) * s / d; chart.barred(x, y) || chart.cover(x, y) == sim::Water) return true;
            return false;
        };
        for (double r = f.half * 0.9; r > 60 && int(stands.size()) < most; r -= room + 4) {
            for (double a = 0.25; a > -kPi - 0.25; a -= room / r) {
                const Point p{f.at.x + std::cos(a) * r, f.at.y + std::sin(a) * r};
                if (std::fabs((p.x - f.at.x) * run.y - (p.y - f.at.y) * run.x) < 42 || chart.road(p.x, p.y) || chart.barred(p.x, p.y) || (!f.sheds && chart.cover(p.x, p.y) != sim::Open) || over(p)) continue;
                stands.push_back(p);
            }
        }
        // Too many for the field as it is: on the open ground round it, and that is kept like the field.
        double out_ = f.half * 0.9;
        for (double r = out_ + room; r < f.half * 1.7 && int(stands.size()) < most; r += room + 4) {
            const size_t had = stands.size();
            for (double a = 0.25; a > -kPi - 0.25; a -= room / r) {
                const Point p{f.at.x + std::cos(a) * r, f.at.y + std::sin(a) * r};
                if (std::fabs((p.x - f.at.x) * run.y - (p.y - f.at.y) * run.x) < 42 || chart.road(p.x, p.y) || chart.barred(p.x, p.y) || chart.cover(p.x, p.y) != sim::Open || over(p)) continue;
                stands.push_back(p);
            }
            if (stands.size() > had) out_ = r;
        }
        if (out_ > f.half) out.plots.push_back({map::Plot::Field, f.at.x, f.at.y, f.sheds ? 0 : float(f.axis), float(out_ + 40), float(out_ + 40)});
        size_t next = 0;
        double deep = f.half - 74;                              // the next row before the sheds, for all groups together
        int before = 0;                                         // machines of other groups
        for (size_t gi = 0; gi < f.groups.size(); ++gi) {
            const Glimpse::Flock& w = *f.groups[gi];
            const uint32_t seed = mix(uint32_t(w.wing), 21);
            Layer q{out, chart, seed, w.nation, f.at, {0, 1}, 0};
            // How often a group flies on a day with a task, and for how long: ours.
            std::vector<std::pair<int, int>> flights;
            if (w.sortie != Sortie::Rest) {
                const int times = w.role == Role::Fighter || w.role == Role::Dive ? 3 : w.role == Role::Recon ? 1 : 2;
                for (int k = 0; k < times; ++k) {
                    const int m = int(day) * 1440 + 330 + int(mix(seed, day, 5) % 60) + k * (780 / times) + before / 2;
                    flights.push_back({m, m + 60 + int(mix(seed, day, uint32_t(k) + 6) % 50)});
                }
            }
            const double beside = std::max(27.0, wide * 1.5 + 6);
            const int across = std::max(3, int(243 / beside));
            const int flying = w.role == Role::Recon ? std::min(3, w.ready) : (w.ready * 4 + 4) / 5;
            int without = 0;
            for (int k = 0; k < w.planes; ++k) {
                // The staff flight and the scouts of a dive bomber group flew the Do 17: written "Do 17P Ju 87B" in the lists.
                const size_t two = w.plane.find("Do 17P Ju 87");
                Plane p{uint64_t(seed) << 32 | uint32_t(k) | 0x40000000u, two == std::string::npos ? typeOf(w.plane, k, w.planes) : k < 3 ? "Do 17P" : w.plane.substr(two + 7), w.nation, {}, {f.at.x - run.x * f.half * 0.85, f.at.y - run.y * f.half * 0.85}, run, 0, k, {}};
                const uint32_t h = mix(seed, uint32_t(k), 9);
                if (k >= w.ready && f.sheds) {                  // being mended before the sheds
                    const int s = k - w.ready;
                    p.stand = {f.at.x + (s % across - (across - 1) / 2.0) * beside + (unit(h) - 0.5) * 5, f.at.y + deep - (s / across) * (beside + 1)};
                    p.yaw = float(-kPi / 2 + (unit(h * 3) - 0.5) * 0.5);
                } else {
                    if (next >= stands.size()) { ++without; continue; }        // no room: they are somewhere else in the square
                    const Point s = stands[next++];
                    p.stand = {s.x + (unit(h) - 0.5) * 9, s.y + (unit(h * 5) - 0.5) * 9};
                    p.yaw = yawOf({f.at.x - s.x, f.at.y - s.y}) + float((unit(h * 7) - 0.5) * 0.7);
                    if (k < flying) p.flights = flights;
                    // Beside every third machine what it takes with it.
                    if (k % 3 == 1) {
                        const Point in{std::cos(p.yaw), std::sin(p.yaw)};
                        Layer at{out, chart, mix(seed, uint32_t(k), 31), w.nation, {p.stand.x - in.x * 14, p.stand.y - in.y * 14}, in, 0};
                        const bool bombs = w.role == Role::Bomber || w.role == Role::Dive;
                        for (int i = 0; i < (bombs ? 5 : 0); ++i) at.put("Bomb", 0, 11 + i * 0.9, 0, 0.02);
                        at.put("Load_Drums", -3, -9), at.put(bombs ? "Crates" : "ShellCases", -4, 7);
                    }
                    if (k % 8 == 2) q.at = p.stand, q.ahead = {std::cos(p.yaw), std::sin(p.yaw)}, q.men(Airmen, -16, 0);
                }
                out.planes.push_back(std::move(p));
            }
            if (without) out.elsewhere.push_back({w.wing, without});
            before += w.planes, deep -= (std::max(0, w.planes - w.ready) + across - 1) / across * (beside + 1);
            // Tents of the crews at the edge, west of the sheds; its lorries beside them.
            const std::string& tent = l.look(w.nation < c.names.size() ? c.names[w.nation] : "").tent;
            q.at = {f.at.x - f.half * 0.98 - 30 - int(gi % 3) * 34, f.at.y + f.half * 0.25 + int(gi / 3) * 60}, q.ahead = {1, 0};
            for (int k = 0; k < std::clamp(w.planes / 4, 3, 9); ++k) q.put(tent.c_str(), -(k / 3) * 11, (k % 3) * 9);
            for (int k = 0; k < 3; ++k) q.put("lorry", 14, k * 5.0);
            q.men(Airmen, -14, -14);
        }
        // Light guns against low attacks, on two sides. Not everybody had them there, but nobody wanted to be without.
        const uint8_t nation = f.groups[0]->nation;
        int gun = -1;
        for (size_t k = 0; k < l.kinds.size() && gun < 0; ++k) if (l.kinds[k].branch == "AntiAir" && l.kinds[k].nation == nation && l.kinds[k].service.empty()) gun = int(k);
        if (gun >= 0) for (int k = 0; k < (before > 25 ? 2 : 1); ++k) {
            Layer q{out, chart, mix(f.seed, uint32_t(k), 41), nation, {f.at.x + (k ? -1 : 1) * (f.half + 190), f.at.y - f.half * 0.35}, {k ? -1.0 : 1.0, 0}, 0};
            q.men(Airmen, 0, 0, gun), q.put("ShellCases", -12, 6), q.put("ShellCases", -13, -5);
        }
        if (f.sheds) {                                          // the store of fuel, beside the tanks the map has there
            Layer q{out, chart, mix(f.seed, 51), nation, {f.at.x - f.half * 0.75, f.at.y + f.half - 70}, {1, 0}, 0};
            for (int k = 0; k < 6; ++k) q.put("Load_Drums", (k % 3) * 4.5, (k / 3) * 4.0);
        }
    }

    // ---- Where the columns load and unload, and where the wounded are taken
    std::vector<uint32_t> done;
    std::vector<Point> camps_;                                  // several divisions share a crossroads: each keeps away from the others
    auto apart = [&](int cell, double aside, uint32_t h, Point& ahead) {
        Point p;
        for (int k = 0; k < 9; ++k) if (p = beside(cell, aside + k * 60, h + uint32_t(k) * 977, ahead); std::none_of(camps_.begin(), camps_.end(), [&](Point q) { return off(p, q) < 130; })) break;
        return camps_.push_back(p), p;
    };
    auto once = [&](uint32_t id) { if (std::find(done.begin(), done.end(), id) != done.end()) return false; done.push_back(id); return true; };
    for (auto& s : streams) {
        if (s.cells.size() < 2) continue;
        const int first = s.cells.front(), last = s.cells.back();
        if (s.kind == Stream::Supply && off(middle(first), asked) < reach + 5000 && once(mix(uint32_t(first), s.nation, 61))) {
            const Point m = middle(first), rail = chart.station(m.x, m.y), road = chart.street(rail.x, rail.y, 2500);
            const Point yard = roomy(chart, {(rail.x + road.x) / 2, (rail.y + road.y) / 2}, 600, 90, 40);
            const double d = std::max(1.0, off(yard, rail));
            const Point in{(rail.x - yard.x) / d, (rail.y - yard.y) / d};       // towards the line
            Layer q{out, chart, mix(uint32_t(first), s.nation, 62), s.nation, yard, {-in.y, in.x}, 0};
            static const char* const goods[] = {"Crates", "Load_Sacks", "Load_Drums", "ShellCases", "Crates", "Load_Boxes", "ShellBaskets", "Load_Sacks"};
            for (int k = 0; k < 28; ++k) q.put(goods[mix(q.seed, uint32_t(k / 4)) % 8], (k % 14 - 6.5) * 6, (k / 14) * -5.0);
            q.men(Railmen, 0, -14), q.men(Labour, 30, -12);
        }
        if (s.kind == Stream::Supply && off(middle(last), asked) < reach + 3000 && once(mix(uint32_t(s.unit), 63))) {
            Point ahead;
            const Point p = apart(last, 230, mix(uint32_t(s.unit), 64), ahead);
            Layer q{out, chart, mix(uint32_t(s.unit), 65), s.nation, p, ahead, 0};
            for (int k = 0; k < 18; ++k) q.put(k % 6 < 3 ? "ShellBaskets" : k % 6 < 5 ? "ShellCases" : "Crates", (k / 6) * -14.0, (k % 6 - 2.5) * 8);       // in stacks, apart, for the same reason as the aircraft
            for (int k = 0; k < 4; ++k) q.put("Load_Drums", -60, k * 5.0 - 7);
            q.put("CamoNet", -14, 0), q.put("CamoNet", 0, 16);
            q.men(Labour, 12, 0);
        }
        if (s.kind == Stream::Wounded && s.cells.size() >= 3 && off(middle(last), asked) < reach + 3000 && once(mix(uint32_t(s.unit), 66))) {
            Point ahead;
            const Point p = apart(last, 160, mix(uint32_t(s.unit), 67), ahead);
            Layer q{out, chart, mix(uint32_t(s.unit), 68), s.nation, p, ahead, 0};
            for (int k = 0; k < 10; ++k) q.put(l.look(s.nation < c.names.size() ? c.names[s.nation] : "").tent.c_str(), (k / 5) * -16.0, (k % 5 - 2) * 11);
            for (int k = 0; k < 3; ++k) q.put("ambulance", 16, (k - 1) * 7.0);
            q.men(Nurses, 8, 0);
        }
    }

    // ---- Heavy batteries that wait for a task, near the staff that has them, in position and with their shells
    for (auto& s : c.heavies) {
        const Point m = middle(s.cell);
        if (off(m, asked) > reach + 5000) continue;
        const uint32_t seed = mix(uint32_t(s.troop), 81);
        const std::string mm = std::to_string(s.calibre) + " mm";
        int kind = -1;
        for (size_t i = 0; i < l.kinds.size(); ++i) if (const auto& q = l.kinds[i]; q.branch == "Artillery" && q.nation == s.nation && q.service.empty() && (kind < 0 || (q.weapons.find(mm) != std::string::npos && l.kinds[size_t(kind)].weapons.find(mm) == std::string::npos))) kind = int(i);
        if (kind < 0) continue;
        const double a = unit(seed) * 2 * kPi, len = s.facing & 1 ? 1.41421356 : 1;
        const Point ahead{kDx[s.facing] / len, kDy[s.facing] / len}, at = roomy(chart, {m.x + std::cos(a) * 1500, m.y + std::sin(a) * 1500}, 1400, 300, 120);
        const int n = std::clamp((s.guns + 2) / 4, 1, 9);
        for (int i = 0; i < n; ++i) {
            Layer q{out, chart, mix(seed, uint32_t(i)), s.nation, at, ahead, 0};
            const Point p = turned({-(i / 3) * 330.0, (i % 3 - 1) * 260.0}, ahead);
            q.at = roomy(chart, {at.x + p.x, at.y + p.y}, 120, 110, 40);
            q.men(Airmen, 0, 0, kind);
            for (int g = 0; g < 4; ++g) q.put("ShellBaskets", -14, (g - 1.5) * 32), q.put("ShellCases", -17, (g - 1.5) * 32 + 3);
        }
    }

    // ---- Barracks. The houses stand whoever has left them; what is done there goes by the hour and the day: barracks.cpp has the companies that march out.
    const int day = c.hour >= 0 ? c.hour / 24 : 0, hour = c.hour - day * 24;
    const calendar::Date date = calendar::dateOf(day);
    const bool young = date.month >= 11 || date.month <= 2;
    // In peace a staff works in a house of its garrison: a division's before the staff's house of its own barracks nearest to where the war has it, that of a corps or an army in the
    // nearest of any division within eight kilometres that has none yet. Which house it was is not looked up.
    std::map<const battlefield::Quarter*, int> offices;         // and how many cars stand before it
    auto peace = [&](uint8_t nation) { return !c.side(nation); };             // Glimpse has sides only of those at war
    auto ofHome = [&](const Glimpse::Home& h) -> const std::vector<battlefield::Quarter>* {
        if (!h.own.empty()) return &h.own;
        const auto it = l.quarters.find(h.id);
        return it == l.quarters.end() ? nullptr : &it->second;
    };
    auto nearest = [&](Point p, const std::vector<battlefield::Quarter>& all, const battlefield::Quarter*& best, double& least) {
        for (auto& w : all) if (const double d = off({w.x, w.y}, p) + w.place * 0.01; d < least && !offices.count(&w)) least = d, best = &w;
    };
    for (auto& h : c.homes) if (const auto* all = ofHome(h); all && h.cell >= 0 && peace(h.nation)) {
        const battlefield::Quarter* best = nullptr;
        double least = 1e18;
        nearest(middle(h.cell), *all, best, least);
        if (best) offices[best] = 2;
    }
    std::vector<uint8_t> housed(c.staffs.size(), 0);
    for (size_t i = 0; i < c.staffs.size(); ++i) if (const auto& s = c.staffs[i]; peace(s.nation)) {
        const battlefield::Quarter* best = nullptr;
        double least = 8000;
        for (auto& h : c.homes) if (h.nation == s.nation) if (const auto* all = ofHome(h)) nearest(middle(s.cell), *all, best, least);
        if (best) offices[best] = 2 + s.level, housed[i] = 1;
    }
    const Folk office = hour >= 8 && hour < 18 ? Office : Watch;
    auto yard = [&](const std::string& id, const battlefield::Quarter& w) {
        if (std::fabs(w.x - asked.x) > reach + 6000 || std::fabs(w.y - asked.y) > reach + 6000) return;
        const Chart::Yard y = chart.yard(w.x, w.y, w.place);
        if (off(y.at, asked) > reach) return;
        const auto home = std::find_if(c.homes.begin(), c.homes.end(), [&](const Glimpse::Home& q) { return q.id == id; });
        const int cell = g.cellAt(y.at.x, y.at.y);
        const uint8_t whose = cell >= 0 ? g.home[size_t(cell)] : uint8_t(0), nation = home != c.homes.end() ? home->nation : whose;
        const std::string land = whose < c.names.size() ? c.names[whose] : "";
        const uint32_t seed = mix(uint32_t(int(y.at.x)), uint32_t(int(y.at.y)), 95);
        const battlefield::Layout::Look& look = l.look(land);
        const std::string& style = unit(seed) * 100 < look.share ? look.fresh : look.old;
        const bool motors = w.job == "tanks" || w.job == "anti_tank" || (home != c.homes.end() && home->motor), horse = !motors && (w.job == "guns" || w.job == "scouts" || (home != c.homes.end() && home->horse));
        const auto& rests = l.restsOf(home != c.homes.end() && home->nation < c.names.size() ? c.names[home->nation] : land);
        const bool away = home != c.homes.end() && battlefield::Layout::inCamp(rests, w, day);
        const auto off_ = battlefield::Layout::dayOff(rests, day);
        const bool morning = hour >= 8 && hour < 12, work = off_ != battlefield::Layout::Off && (morning || (hour >= 14 && hour < 17 && off_ == battlefield::Layout::Work));
        Layer q{out, chart, seed, nation, y.at, y.ahead, 0};
        auto lay = [&](Layer& at, const char* plan, auto each) {
            const auto it = l.plans.find(plan);
            if (it == l.plans.end() || it->second.empty()) return;
            double f0 = 1e9, f1 = -1e9, l0 = 1e9, l1 = -1e9;
            for (auto& p : it->second) f0 = std::min(f0, p.forward), f1 = std::max(f1, p.forward), l0 = std::min(l0, p.left), l1 = std::max(l1, p.left);
            const Point m = turned({(f0 + f1) / 2, (l0 + l1) / 2}, at.ahead);
            out.plots.push_back({map::Plot::Yard, at.at.x + m.x, at.at.y + m.y, yawOf(at.ahead), float((f1 - f0) / 2 + 8), float((l1 - l0) / 2 + 8)});
            for (auto& p : it->second) {
                std::string name = p.model;
                if (name.rfind("HOUSE_", 0) == 0) name = style + name.substr(5);
                at.put(name.c_str(), p.forward, p.left, p.turn, 0), each(p);
            }
        };
        const auto staff = offices.find(&w);
        auto works = [&](Layer& at, double forward, double left) {          // before its door: the sentries, the cars to one side, the rider's motorcycle to the other
            at.men(office, forward, left);
            for (int k = 0; k < staff->second; ++k) at.put("staff car", forward + 5, left + 9 + k * 6.5, kPi / 2);
            at.put("motorcycle", forward + 3, left - 8, kPi / 2);
        };
        const bool lives = home != c.homes.end(), beasts = hour == 6 || hour == 11 || hour == 17;       // fed and groomed three times a day, on Sundays too
        lay(q, motors ? "motor" : horse ? "horse" : "foot", [&](const battlefield::Piece& p) {
            if (!lives) return;
            if (staff != offices.end() && !away && p.model == "HOUSE_2") works(q, p.forward + 9, p.left);
            const Point front{std::sin(p.turn), -std::cos(p.turn)}, side{std::cos(p.turn), std::sin(p.turn)};
            if (p.model == "HorseRail_1" && beasts) q.men(Grooms, p.forward, p.left, -1, p.turn - kPi / 2);
            if (p.model != "BarracksGarage_1" || !motors) return;
            for (int k = 0; k < 4; ++k) {                       // some stand before the doors, the others are inside
                const bool tank = w.job == "tanks" && home->tanks > 0;
                q.put(tank ? (land == "Germany" ? "Panzer I" : land == "Poland" ? "TK-3" : "lorry") : "lorry", p.forward + front.x * 15 + side.x * (k * 13.0 - 20), p.left + front.y * 15 + side.y * (k * 13.0 - 20), p.turn - kPi / 2);
            }
            if (work) q.men(Mechanics, p.forward + front.x * 22, p.left + front.y * 22, -1, p.turn - kPi / 2);
        });
        // One rifle range for three battalions, straight out behind the houses, where nothing stands for four hundred metres; one magazine for a town, further off.
        const Point out_{-y.ahead.x, -y.ahead.y};
        bool range = w.place % 3 == 0 && w.job == "line";
        for (int k = 0; k < 12 && range; ++k) { const double d = 175 + k * 33; range = chart.cover(y.at.x + out_.x * d, y.at.y + out_.y * d) == sim::Open && !chart.road(y.at.x + out_.x * d, y.at.y + out_.y * d); }
        Layer r{out, chart, mix(seed, 3), nation, {y.at.x + out_.x * 175, y.at.y + out_.y * 175}, out_, 0};
        if (range) lay(r, "range", [](const battlefield::Piece&) {});
        if (w.place == 0) {
            Layer m{out, chart, mix(seed, 4), nation, roomy(chart, {y.at.x + out_.x * 900, y.at.y + out_.y * 900}, 450, 130, 130), y.ahead, 0};
            lay(m, "ammunition", [](const battlefield::Piece&) {});
            if (lives) m.men(Gate, 66, 0);
        }
        if (!lives) return;                                     // empty, or nobody may look
        q.men(Gate, horse || motors ? 160 : 142, 0);
        if (staff != offices.end() && away) {                   // with its regiment under canvas, before the three tents that camp() puts there
            const auto* all = ofHome(*home);
            const Chart::Yard t = campOf(chart, *all, w);
            Layer s{out, chart, mix(seed, 5), nation, t.at, t.ahead, 0};
            works(s, 97, 0);
        }
        if (!work || away) return;
        // Recruits by squads, three to six on the square; from March on one or two, the others are in the field.
        const uint32_t today = mix(seed, uint32_t(day), uint32_t(hour / 6));
        for (int k = 0; k < (young ? 3 + int(today % 3) : 1 + int(today % 2)); ++k) q.men(Squad, 40 - (k / 2) * 34.0, k % 2 ? -11 : 11);
        if (range && today / 7 % (young ? 2 : 3) == 0) r.men(Marksmen, -3, 0);
    };
    for (auto& [id, list] : l.quarters) for (auto& w : list) yard(id, w);
    for (auto& h : c.homes) for (auto& w : h.own) yard(h.id, w);

    // ---- Summer camps: a regiment under canvas, each battalion a block of four rows, the kitchens behind them. The lay-out is ours.
    auto camp = [&](const Glimpse::Home& h, const std::vector<battlefield::Quarter>& all) {
        const std::string country = h.nation < c.names.size() ? c.names[h.nation] : "";
        const auto& rests = l.restsOf(country);
        for (auto& w : all) if (battlefield::Layout::inCamp(rests, w, day)) {
            if (std::fabs(w.x - asked.x) > reach + 9000 || std::fabs(w.y - asked.y) > reach + 9000) continue;
            const Chart::Yard y = campOf(chart, all, w);
            if (off(y.at, asked) > reach) continue;
            const int b = w.number % 3;
            Layer q{out, chart, mix(uint32_t(int(y.at.x)), uint32_t(int(y.at.y)), 97 + uint32_t(b)), h.nation, y.at, y.ahead, 0};
            const std::string& tent = l.look(country).tent;
            const double left = (b - 1) * 68.0;
            for (int row = 0; row < 4; ++row) for (int k = 0; k < 8; ++k) q.put(tent.c_str(), 45 - row * 30.0, left + (k - 3.5) * 7, 0, 0.03);
            q.put("field kitchen", -78, left - 8, kPi / 2), q.put("Crates", -82, left + 4), q.put(h.motor ? "lorry" : "horse wagon", -90, left + 14, kPi / 2);
            if (hour == 6 || hour == 11 || hour == 12 || hour == 17 || hour == 18) q.men(Labour, -70, left);          // cooks, and those who carry
            if (b) continue;
            q.put("Flagpole_1", 78, 0);
            for (int k = 0; k < 3; ++k) q.put(tent.c_str(), 92, (k - 1) * 12.0);           // the staff
            q.men(Gate, 104, 22);
            out.plots.push_back({map::Plot::Field, y.at.x, y.at.y, yawOf(y.ahead), 112, 112});
        }
    };
    for (auto& h : c.homes) if (h.own.empty()) { if (const auto it = l.quarters.find(h.id); it != l.quarters.end()) camp(h, it->second); } else camp(h, h.own);

    // ---- Headquarters: in the houses of the largest village near by, with their cars before them
    for (size_t i = 0; i < c.staffs.size(); ++i) {
        const auto& s = c.staffs[i];
        if (housed[i]) continue;
        // In a square of its own if there is one next to it, off the line: among a division's foxholes and billets nobody would find it.
        auto cost = [&](int cell) {
            const int i = c.at(cell);
            if (i < 0 || !g.land[size_t(cell)] || !c.friends(s.nation, c.owner[size_t(i)])) return 1000;
            int n = 0;
            for (auto& t : c.troops) n += !t.taken && t.cell == cell;
            const auto* side = c.side(s.nation);
            return n * 10 + (side && side->threat[size_t(i)] ? 25 : 0);
        };
        int at = s.cell, least = cost(s.cell);
        for (int d = 0; d < 8 && least > 0; ++d) if (const int q = g.step(s.cell, d); q >= 0 && cost(q) < least) at = q, least = cost(q);
        const Point m = middle(at);
        if (off(m, asked) > reach + 5000) continue;
        const auto homes = chart.villages(m.x - 3500, m.y - 3500, m.x + 3500, m.y + 3500);
        const uint32_t seed = mix(uint32_t(s.hq), 71);
        const Point h = homes.empty() ? m : homes[seed % std::min<size_t>(homes.size(), 3)], road = chart.street(h.x, h.y, 800);
        Layer q{out, chart, seed, s.nation, roomy(chart, road, 260, 40, 24), {1, 0}, 0};
        if (peace(s.nation)) {                                  // no barracks near: a house of the town, and nobody camps before it
            Point house = road, door = road;
            double near = 1e9;
            for (int k = 1; k < 260 && near > 1e8; ++k) {       // the nearest house to the street, and where one steps out of it towards the street
                const double a = k * 2.399963, d = 140 * std::sqrt(k / 260.0);
                if (const Point p{road.x + std::cos(a) * d, road.y + std::sin(a) * d}; chart.cover(p.x, p.y) == sim::Buildings) house = p, near = d;
            }
            if (near > 1e8) house = {road.x + 12, road.y};
            const double long_ = std::max(1.0, off(house, road));
            const Point ahead{(road.x - house.x) / long_, (road.y - house.y) / long_};
            for (double d = 0; d <= long_; d += 1) if (door = {house.x + ahead.x * d, house.y + ahead.y * d}; chart.cover(door.x, door.y) != sim::Buildings) break;
            Layer o{out, chart, seed, s.nation, {door.x + ahead.x * 1.5, door.y + ahead.y * 1.5}, ahead, 0};
            o.men(office, 0, 0);
            for (int k = 0; k < 1 + s.level; ++k) o.put("staff car", 3, 9 + k * 6.5, kPi / 2);
            o.put("motorcycle", 2, -8, kPi / 2);
            continue;
        }
        for (int k = 0; k < 3 + s.level * 2; ++k) q.put("staff car", (k % 5) * 6.5, (k / 5) * 9.0, kPi / 2);
        for (int k = 0; k < 2; ++k) q.put("motorcycle", -8 - k * 2.5, 2, kPi / 2);
        q.men(Clerks, 0, 14);
        if (s.level > 1) q.men(Clerks, 30, 18);
    }
    return out;
}

// Taxiing 7 m/s, off the ground at 35, away at up to 70 with a climb of one in ten; back at 45 and one in fourteen. About right for all of them.
bool where(const Plane& p, double seconds, Flown& o) {
    o = {p.stand, p.yaw, 0, 0, 0};
    constexpr double kTaxi = 7, kRun = 15, kGrip = 2.4, kGlide = 95, kRoll = 14;
    const double taxi = off(p.stand, p.start) / kTaxi;
    const float along = yawOf(p.ahead);
    for (auto& [out, back] : p.flights) {
        const double a = seconds - (out * 60.0 + p.turn * 22), b = seconds - (back * 60.0 + p.turn * 30);
        if (a < 0) return true;
        auto drive = [&](Point from, Point to, double t) {      // straight across the grass, turning over the first and last seconds
            const double way = std::max(1.0, off(from, to)), s = std::min(way, t * kTaxi), all = way / kTaxi;
            o.at = {from.x + (to.x - from.x) * s / way, from.y + (to.y - from.y) * s / way}, o.yaw = yawOf({to.x - from.x, to.y - from.y});
            return all;
        };
        auto bend = [](float from, float to, double t) { float d = std::remainder(to - from, float(2 * kPi)); return from + d * float(std::clamp(t, 0.0, 1.0)); };
        if (a < taxi) {
            drive(p.stand, p.start, a);
            const float way = o.yaw;
            o.yaw = a < 4 ? bend(p.yaw, way, a / 4) : bend(way, along, (a - taxi + 3) / 3);
            return true;
        }
        if (const double r = a - taxi; b < -kGlide) {
            double s, z = 0;
            if (r < kRun) s = kGrip * r * r / 2, o.pitch = r < 6 ? 0.12f * float(1 - r / 6) : r > kRun - 2 ? 0.1f * float((r - kRun + 2) / 2) : 0.001f;      // the tail comes up as it gains way
            else {
                const double f = r - kRun, v = kGrip * kRun;
                s = kGrip * kRun * kRun / 2 + v * f + std::min(f, 40.0) * std::min(f, 40.0) * 0.42 + std::max(0.0, f - 40) * 33, z = (s - kGrip * kRun * kRun / 2) * 0.1 * std::min(1.0, f / 8), o.pitch = 0.1f;
            }
            if (s > 9000) return false;
            o.at = {p.start.x + p.ahead.x * s, p.start.y + p.ahead.y * s}, o.yaw = along, o.z = float(z);
            return true;
        }
        if (b < 0) {
            const double s = 60 + b * 45;                       // sixty metres inside the edge it touches down
            o.at = {p.start.x + p.ahead.x * s, p.start.y + p.ahead.y * s}, o.yaw = along, o.z = float(-b * 45 / 14 * std::min(1.0, -b / 6 + 0.15)), o.pitch = b > -5 ? 0.09f : -0.03f;
            return true;
        }
        const double roll = 60 + 45 * std::min(b, kRoll) - 45 / kRoll * std::min(b, kRoll) * std::min(b, kRoll) / 2;
        const Point stop{p.start.x + p.ahead.x * (60 + 45 * kRoll / 2), p.start.y + p.ahead.y * (60 + 45 * kRoll / 2)};
        if (b < kRoll) { o.at = {p.start.x + p.ahead.x * roll, p.start.y + p.ahead.y * roll}, o.yaw = along, o.pitch = 0.001f; return true; }
        const double home = off(stop, p.stand) / kTaxi;
        if (b < kRoll + home) {
            drive(stop, p.stand, b - kRoll);
            const float way = o.yaw;
            o.yaw = b - kRoll < 3 ? bend(along, way, (b - kRoll) / 3) : bend(way, p.yaw, (b - kRoll - home + 4) / 4);
            return true;
        }
        o = {p.stand, p.yaw, 0, 0, 0};
    }
    return true;
}
}  // namespace deploy
