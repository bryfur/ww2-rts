// Ways over the oceans: data/navy/oceans.tsv.
#include "net.hpp"
#include "table.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <queue>

namespace navy {

bool Net::read(const std::string& folder, std::string& error) {
    const std::string file = folder + "/oceans.tsv";
    Table t;
    if (!t.read(file)) return error = "no " + file, false;
    std::map<std::string, int> number;
    points.clear();
    for (auto& r : t.rows) {
        Point_ p;
        const std::string kind = t.text(r, "kind");
        p.name = t.text(r, "name"), p.power = t.text(r, "power"), p.lon = t.number(r, "lon"), p.lat = t.number(r, "lat"), p.at = map::ball::at(p.lon, p.lat);
        p.kind = kind == "harbour" ? Harbour : kind == "narrow" ? Narrow : kind == "gate" ? Gate : Turn;
        p.size = int(t.number(r, "size")), p.hours = int(t.number(r, "hours")), p.draught = int(std::lround(t.number(r, "draught", 99) * 10));
        for (auto& o : split(t.text(r, "owners"), '|')) if (!o.empty()) p.owners.push_back(o);
        if (!number.emplace(p.name, int(points.size())).second) return error = file + ": " + p.name + " stands there twice", false;
        points.push_back(std::move(p));
    }
    for (size_t i = 0; i < t.rows.size(); ++i) for (auto& name : split(t.text(t.rows[i], "links"), '|')) if (!name.empty()) {
        const auto o = number.find(name);
        if (o == number.end() || o->second == int(i)) return error = file + ": " + points[i].name + " has a way to " + name, false;
        if (link(int(i), o->second)) continue;             // written from both ends
        const int miles = std::max(1, int(std::lround(seaMiles(points[i].at, points[size_t(o->second)].at))));
        points[i].links.push_back({int16_t(o->second), miles, {}}), points[size_t(o->second)].links.push_back({int16_t(i), miles, {}});
    }
    if (Table b; b.read(folder + "/ocean_lanes.tsv")) for (auto& r : b.rows) {
        const auto x = number.find(b.text(r, "from")), y = number.find(b.text(r, "to"));
        if (x == number.end() || y == number.end()) continue;   // a row that has gone since
        std::vector<map::ball::Dir> by;
        for (auto [lon, lat] : places(b.text(r, "by"))) by.push_back(map::ball::at(lon, lat));
        for (int end = 0; end < 2; ++end, std::reverse(by.begin(), by.end())) for (Link& l : points[size_t(end ? y->second : x->second)].links) if (l.to == (end ? x->second : y->second)) {
            double miles = 0;
            map::ball::Dir at = points[size_t(end ? y->second : x->second)].at;
            for (auto& q : by) miles += seaMiles(at, q), at = q;
            l.by = by, l.miles = int(std::lround(miles + seaMiles(at, points[size_t(l.to)].at)));
        }
    }
    straight_.resize(points.size() * points.size());
    for (size_t i = 0; i < points.size(); ++i) for (size_t k = 0; k < points.size(); ++k) straight_[i * points.size() + k] = float(seaMiles(points[i].at, points[k].at));
    return true;
}

int Net::find(const std::string& name) const { for (size_t i = 0; i < points.size(); ++i) if (points[i].name == name) return int(i); return -1; }
const Net::Link* Net::link(int from, int to) const { for (auto& l : points[size_t(from)].links) if (l.to == to) return &l; return nullptr; }
int Net::nearest(map::ball::Dir at, bool harbour) const {
    int best = -1;
    double most = -2;
    for (size_t i = 0; i < points.size(); ++i) if (!harbour || points[i].kind == Harbour) if (const double d = map::ball::dot(points[i].at, at); d > most) most = d, best = int(i);
    return best;
}

Net::Way Net::way(int from, int to, const std::vector<int16_t>& shut, int draught) const {
    Way w;
    const int n = int(points.size());
    if (from < 0 || to < 0 || from >= n || to >= n) return w;
    // By miles, an hour in a lock being worth twelve of them.
    std::vector<int32_t> far(size_t(n), 1 << 30);
    std::vector<int16_t> before(size_t(n), -1);
    std::priority_queue<std::pair<int32_t, int>, std::vector<std::pair<int32_t, int>>, std::greater<>> open;
    far[size_t(to)] = 0, open.push({0, to});                    // from the end, so that the list comes out in order
    while (!open.empty()) {
        const auto [d, k] = open.top();
        open.pop();
        if (d > far[size_t(k)]) continue;
        if (k == from) break;
        const Point_& p = points[size_t(k)];
        if (k != to && (p.draught < draught || std::find(shut.begin(), shut.end(), int16_t(k)) != shut.end())) continue;
        for (auto& l : p.links) if (const int32_t v = d + l.miles + points[size_t(l.to)].hours * 12; v < far[size_t(l.to)]) far[size_t(l.to)] = v, before[size_t(l.to)] = int16_t(k), open.push({v, l.to});
    }
    if (from != to && before[size_t(from)] < 0) return w;
    for (int k = from; k >= 0; k = before[size_t(k)]) {
        w.by.push_back(int16_t(k));
        if (k == to) break;
        w.miles += link(k, before[size_t(k)])->miles;
        if (k != from) w.hours += points[size_t(k)].hours;
    }
    return w;
}

map::ball::Dir Net::along(const Way& w, double miles, map::ball::Dir* ahead) const {
    using namespace map::ball;
    if (w.by.empty()) return {0, 0, 1};
    auto at = [&](double m) {
        Dir a = points[size_t(w.by[0])].at;
        for (size_t i = 0; i + 1 < w.by.size(); ++i) {
            const Link& l = *link(w.by[i], w.by[i + 1]);
            for (size_t k = 0; k <= l.by.size(); ++k) {
                const Dir b = k < l.by.size() ? l.by[k] : points[size_t(l.to)].at;
                const double angle = std::acos(std::clamp(dot(a, b), -1.0, 1.0)), far = angle * kR / 1852;
                if (m <= far) { const double t = far > 0 ? m / far : 0; return angle < 1e-6 ? a : unit(a * std::sin((1 - t) * angle) + b * std::sin(t * angle)); }
                m -= far, a = b;
            }
        }
        return a;
    };
    if (ahead) *ahead = at(miles + 5);
    return at(std::max(0.0, miles));
}
}  // namespace navy
