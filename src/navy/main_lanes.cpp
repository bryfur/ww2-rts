// lanes [--data DIR] [--check] [--port NAME]: writes data/navy/lanes.tsv, the ways into harbours and through passages on the map's own
// water with places to anchor beside them, and data/navy/europe.sea, the grid of the sea. Again after every change of the map or of ports.tsv, passages.tsv.
#include "map/world.hpp"
#include "table.hpp"
#include "water.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>
using namespace navy;

static Point at(double lon, double lat) { double x, y; map::project(0, lon, lat, x, y); return {int32_t(std::lround(x)), int32_t(std::lround(y))}; }
static double off(Point p, Point a, Point b) {                   // metres from a line
    const double dx = double(b.x) - a.x, dy = double(b.y) - a.y, l = dx * dx + dy * dy, t = l > 0 ? std::clamp(((double(p.x) - a.x) * dx + (double(p.y) - a.y) * dy) / l, 0.0, 1.0) : 0;
    return std::hypot(p.x - a.x - dx * t, p.y - a.y - dy * t);
}
static void thin(const std::vector<Point>& p, size_t a, size_t b, double by, std::vector<Point>& out) {        // a is in it already
    double far = 0;
    size_t at = a;
    for (size_t i = a + 1; i < b; ++i) if (const double d = off(p[i], p[a], p[b]); d > far) far = d, at = i;
    if (far > by) thin(p, a, at, by, out), thin(p, at, b, by, out);
    else out.push_back(p[b]);
}
static std::string row(const std::vector<Point>& p) {
    std::string s;
    for (auto& q : p) { double lon, lat; map::unproject(q.x, q.y, lon, lat); char b[48]; snprintf(b, sizeof b, "%s%.5f %.5f", s.empty() ? "" : ";", lon, lat), s += b; }
    return s;
}

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", error, only;
    bool check = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--check") check = true;
        else if (a == "--data" && i + 1 < argc) data = argv[++i];
        else if (a == "--port" && i + 1 < argc) only = argv[++i];
        else return fprintf(stderr, "lanes [--data DIR] [--check] [--port NAME]\n"), 2;
    }
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    using Clock = std::chrono::steady_clock;
    const auto t = Clock::now();
    Water sea;
    sea.read(world);
    printf("the sea from the tiles: %.1f s\n", std::chrono::duration<double>(Clock::now() - t).count());
    if (check) { Water file; const auto u = Clock::now(); file.read(world, {"data/navy/europe.sea"}); const double s = std::chrono::duration<double>(Clock::now() - u).count(); printf("from the file: %.2f s\n", s); return s > 0.5; }
    if (!sea.store(world, "data/navy/europe.sea")) return fprintf(stderr, "cannot write data/navy/europe.sea\n"), 1;

    struct Job { std::string kind, name; std::vector<Point> through; std::vector<Point> way, anchors; };
    std::vector<Job> jobs;
    Table bases, ports, passages;
    if (!bases.read("data/map/bases.tsv") || !ports.read("data/navy/ports.tsv") || !passages.read("data/navy/passages.tsv")) return fprintf(stderr, "run it where data/ is\n"), 1;
    for (auto& r : passages.rows) if (passages.text(r, "kind") == "way") { Job j{"passage", passages.text(r, "name"), {}, {}, {}}; for (auto [x, y] : places(passages.text(r, "points"))) j.through.push_back(at(x, y)); jobs.push_back(j); }
    for (auto* f : {&bases, &ports}) for (auto& r : f->rows) if (f->text(r, "kind") == "port") jobs.push_back({"port", f->text(r, "name"), {at(f->number(r, "lon"), f->number(r, "lat"))}, {}, {}});
    std::atomic<size_t> next{0};
    std::vector<std::thread> pool;
    for (int k = 0; k < 5; ++k) pool.emplace_back([&] { for (size_t i; (i = next++) < jobs.size();) {
        Job& j = jobs[i];
        if (!only.empty() && j.name != only) continue;
        auto open = [&](Point p) { const int s = sea.at(p); return sea.sea(s) && apart(sea.middle(s), p) < 700; };
        std::vector<Point> way;
        if (j.kind == "passage") {
            for (size_t k = 0; k + 1 < j.through.size(); ++k) {
                const Point to = j.through[k + 1];
                auto leg = thread(world, way.empty() ? j.through[k] : way.back(), [&](Point p) { return apart(p, to) < 700; }, int(apart(j.through[k], to)) + 20000);
                if (leg.empty()) { printf("%s: no way on leg %zu\n", j.name.c_str(), k); break; }
                way.insert(way.end(), leg.begin() + (way.empty() ? 0 : 1), leg.end());
            }
        } else {
            for (int reach : {40000, 90000, 170000}) if (way = thread(world, j.through[0], open, reach); !way.empty()) break;
            std::reverse(way.begin(), way.end());               // from the sea in
        }
        if (way.size() < 2) { printf("%s: NO WAY\n", j.name.c_str()); continue; }
        j.way.push_back(way[0]), thin(way, 0, way.size() - 1, 45, j.way);
        if (j.kind == "passage") continue;
        // Places to anchor: water all round, off the lane, the nearest to the harbour first.
        auto wet = [&](Point p, int r) { for (int k = 0; k < 16; ++k) if (world.cover(p.x + r * std::cos(k * 0.3927), p.y + r * std::sin(k * 0.3927)) != map::Water) return false; return world.cover(p.x, p.y) == map::Water; };
        std::vector<std::pair<double, Point>> found;
        double along = 0;
        for (size_t k = way.size(); k-- > 0 && along < 16000;) {
            if (k + 1 < way.size()) along += apart(way[k], way[k + 1]);
            if (k % 4) continue;
            for (int ring = 1; ring <= 6; ++ring) for (int a = 0; a < 12; ++a) {
                const double r = 180.0 + 250 * ring;
                found.push_back({along + r * 1.5, {int32_t(way[k].x + r * std::cos(a * 0.5236)), int32_t(way[k].y + r * std::sin(a * 0.5236))}});
            }
        }
        std::stable_sort(found.begin(), found.end(), [](auto& a, auto& b) { return a.first < b.first; });
        for (auto& [d, p] : found) {
            if (j.anchors.size() >= 24) break;
            bool ok = true;
            for (auto& o : j.anchors) ok &= apart(o, p) > 620;
            for (size_t k = 0; k + 1 < j.way.size() && ok; ++k) ok &= off(p, j.way[k], j.way[k + 1]) > 240;
            if (ok && wet(p, 230)) j.anchors.push_back(p);
        }
    } });
    for (auto& t : pool) t.join();
    if (!only.empty()) { for (auto& j : jobs) if (!j.way.empty()) printf("%s\t%s\t%s\t%s\n", j.kind.c_str(), j.name.c_str(), row(j.way).c_str(), row(j.anchors).c_str()); return 0; }
    FILE* f = fopen("data/navy/lanes.tsv", "w");
    if (!f) return 1;
    fprintf(f, "# Written by out/lanes (src/navy/main_lanes.cpp) from the map's water; do not edit. lane: lon lat pairs, a port's from the sea in. anchors: water all round for 230 m, the nearest first.\nkind\tname\tlane\tanchors\n");
    int bad = 0;
    for (auto& j : jobs) { if (j.way.empty()) { ++bad; continue; } fprintf(f, "%s\t%s\t%s\t%s\n", j.kind.c_str(), j.name.c_str(), row(j.way).c_str(), row(j.anchors).c_str()); }
    // The ways of trade, on the grid alone: what passes through a strait does so by its passage.
    {
        std::vector<Passage> through;
        for (auto& r : passages.rows) if (passages.text(r, "kind") == "way") for (auto& j : jobs) if (j.kind == "passage" && j.name == passages.text(r, "name") && !j.way.empty()) { Passage p; p.name = j.name, p.length = int(passages.number(r, "length", 999)), p.draught = int(passages.number(r, "draught", 99) * 10), p.knots = int(passages.number(r, "knots")), p.hours = int(passages.number(r, "hours")), p.way = j.way; through.push_back(p); }
        sea.join(std::move(through));
        Table routes;
        if (!routes.read("data/oob/sea_routes.tsv")) return fprintf(stderr, "no data/oob/sea_routes.tsv\n"), 1;
        auto gate = [&](const std::string& name) {              // where it comes onto the map
            for (auto& r : ports.rows) if (ports.text(r, "kind") == "station" && ports.text(r, "name") == name) return at(ports.number(r, "lon"), ports.number(r, "lat"));
            return at(-24, 47);                                 // the Americas
        };
        int lost = 0;
        for (auto& r : routes.rows) {
            auto end = [&](const char* name, const char* lat, const char* lon) {
                const std::string n = routes.text(r, name);
                if (routes.text(r, lat).empty()) for (auto& p : ports.rows) if (ports.text(p, "kind") == "port" && ports.text(p, "name") == n) return at(ports.number(p, "lon"), ports.number(p, "lat"));
                return routes.text(r, lat).empty() ? gate(n) : at(routes.number(r, lon), routes.number(r, lat));
            };
            const Point a = end("from", "from_lat", "from_lon"), b = end("to", "to_lat", "to_lon");
            // From quay to quay by the lanes of the nearest harbours.
            auto lane = [&](Point p) { const Job* best = nullptr; double far = 30000; for (auto& j : jobs) if (j.kind == "port" && !j.way.empty()) if (const double d = apart(j.way.back(), p); d < far) far = d, best = &j; return best; };
            const Job *la = lane(a), *lb = lane(b);
            Water::Ship ship;
            ship.length = 130, ship.draught = routes.text(r, "kind") == "ferry" || routes.text(r, "kind") == "coast" ? 45 : 70;
            const Point from = la ? la->way.front() : a, to = lb ? lb->way.front() : b;
            const auto sea_ = sea.way(from, to, ship);
            if (sea_.empty()) { printf("no way for %s\n", routes.text(r, "id").c_str()), ++lost; continue; }
            std::vector<Point> way;
            if (la) way.assign(la->way.rbegin(), la->way.rend());
            for (Point p : sea_) if (way.empty() || !(way.back() == p)) way.push_back(p);
            if (lb) for (Point p : lb->way) if (!(way.back() == p)) way.push_back(p);
            fprintf(f, "route\t%s\t%s\t\n", routes.text(r, "id").c_str(), row(way).c_str());
        }
        bad += lost;
    }
    fclose(f);
    printf("%zu ways, %d without; %.0f s\n", jobs.size() - size_t(bad), bad, std::chrono::duration<double>(Clock::now() - t).count());
    return 0;
}
