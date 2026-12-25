// The inside of cities, as they were built about 1939 (data/map/cores.tsv): closed blocks of tenements along the streets, corner houses at the
// crossings, rows, villas and works; what lay between is paved, not grass.
//
// Real: the streets, and roughly where which kind of quarter was. Invented: every house. The blocks are found from the streets: every bend and crossing
// is a node, and a house front runs along the left side of a street from one corner to the next, cut into as many houses as fit without a gap.
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>
#include <unordered_map>

namespace map {
namespace {
constexpr float kPi = 3.14159265f, kHouse = 15.8f;
float noise(double x, double y, uint32_t s) {                   // -1..1, one knot a unit
    const double fx = std::floor(x), fy = std::floor(y);
    const auto ix = int32_t(fx), iy = int32_t(fy);
    float u = float(x - fx), v = float(y - fy);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    const float a = unit32(mix32(ix, iy, s)), b = unit32(mix32(ix + 1, iy, s)), c = unit32(mix32(ix, iy + 1, s)), d = unit32(mix32(ix + 1, iy + 1, s));
    return 2 * (a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v) - 1;
}
}

void World::readCores(const std::string& all, std::vector<Core>& to) {
    std::istringstream in(all);
    static constexpr const char* names[] = {"old", "inner", "rows", "works", "villas", "square"};
    for (std::string l; std::getline(in, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 8) continue;
        const auto kind = std::find(std::begin(names), std::end(names), c[0]);
        if (kind == std::end(names)) continue;
        Core o;
        o.kind = Core::Kind(kind - names);
        project(chart, std::atof(c[2].c_str()), std::atof(c[3].c_str()), o.x, o.y);
        o.length = std::strtof(c[4].c_str(), nullptr), o.width = std::strtof(c[5].c_str(), nullptr), o.turn = std::strtof(c[6].c_str(), nullptr) * kPi / 180;
        if (!c[7].empty()) o.grid = std::strtof(c[7].c_str(), nullptr) * kPi / 180;
        // Whose houses, if not those of the region around: a region of its own that lies nowhere.
        if (const std::string stem = c.size() > 10 ? c[10] : ""; !stem.empty()) {
            auto r = std::find_if(regions.begin(), regions.end(), [&](auto& a) { return !a.stems.empty() && a.stems[0] == stem; });
            if (r == regions.end() && regions.size() < kMostRegions) {
                Region a;
                a.name = stem + " cities", a.stems = {stem}, a.west = 1, a.east = -1;
                r = regions.insert(regions.end(), std::move(a));
            }
            if (r != regions.end()) o.region = int(r - regions.begin());
        }
        if (o.length > 0 && o.width > 0) to.push_back(o);
    }
}
void World::openCores(const std::string& path) {
    std::string all;
    for (const std::string& p : {path, std::string("data/map/cores_docks.tsv")}) {       // the second by tools/map/harbours_west.py
        std::ifstream f(p, std::ios::binary);
        all.append(std::istreambuf_iterator<char>(f), {});
    }
    if (all.empty()) return;
    add(all.data(), all.size());
    readCores(all, cores_);
    std::ifstream f("data/map/cores_seen.tsv", std::ios::binary);       // for the picture alone, so it is not added
    readCores({std::istreambuf_iterator<char>(f), {}}, seenCores_);
    // Great towns without a row: a round heart, by the people who lived there. The size is a rule of ours, set by Warsaw.
    const size_t listed = cores_.size();
    std::vector<Core> more;
    for (auto& p : places) {
        if (p.people < 60000) continue;
        const float r = 2600 * std::sqrt(float(p.people) / 1.3e6f);
        bool near = false;
        for (size_t i = 0; i < listed && !near; ++i) near = std::hypot(cores_[i].x - p.x, cores_[i].y - p.y) < 6000 + cores_[i].length;
        for (auto& o : more) near |= std::hypot(o.x - p.x, o.y - p.y) < o.length + r;
        if (!near) more.push_back({Core::Inner, p.x, p.y, r, r * 0.8f, 0.4f * float(p.row % 8), NAN, -1});
    }
    cores_.insert(cores_.begin(), more.begin(), more.end()), ruled_ = more.size();
}

void World::openCityHouses(const std::string& path) {
    for (int k : {0, 1}) if (fixtureModels.size() < 255) wall_[k] = int(fixtureModels.size()), fixtureModels.push_back(k ? "Embankment_2" : "Embankment_1");
    std::ifstream f(path);
    for (std::string l; std::getline(f, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 5 || c[0] == "city") continue;
        CityLook o{0, 0, std::strtof(c[3].c_str(), nullptr), 0};
        project(chart, std::atof(c[1].c_str()), std::atof(c[2].c_str()), o.x, o.y);
        auto colour = [&](size_t i) { const auto v = i < c.size() ? uint32_t(std::strtoul(c[i].c_str(), nullptr, 16)) : 0u; return v >> 16 | (v & 0xff00) | (v & 0xff) << 16; };
        if (c.size() > 7 && !c[7].empty()) o.share = uint32_t(std::clamp(std::atoi(c[5].c_str()) * 255 / 100, 0, 255)), o.tile = colour(6), o.slate = colour(7), o.wall = colour(8);
        Region a;
        a.name = c[0], a.west = 1, a.east = -1;                 // it lies nowhere: only whoever asks for the city finds it
        std::istringstream list(c[4]);
        for (std::string s; std::getline(list, s, ',');) a.stems.push_back(s);
        const auto same = std::find_if(regions.begin(), regions.end(), [&](auto& r) { return r.west > r.east && r.stems == a.stems; });      // two towns with the same houses are one region
        o.region = int(same - regions.begin());
        if (same == regions.end()) { if (regions.size() >= kMostRegions) continue; regions.push_back(std::move(a)); }
        cityLooks.push_back(o);
    }
}

std::vector<const World::Core*> World::coresIn(double x0, double y0, double x1, double y1) const {
    std::vector<const Core*> out;
    for (auto& c : cores_) if (const double r = std::max(c.length, c.width); c.x + r > x0 && c.x - r < x1 && c.y + r > y0 && c.y - r < y1) out.push_back(&c);
    return out;
}
// As the picture has them: the quarters of cores_seen.tsv stand over rows and villas, and under all others.
std::vector<const World::Core*> World::coresSeen(double x0, double y0, double x1, double y1) const {
    auto out = coresIn(x0, y0, x1, y1);
    if (seenCores_.empty()) return out;
    const auto at = std::stable_partition(out.begin(), out.end(), [&](auto* c) { return c->kind == Core::Rows || c->kind == Core::Villas || c < cores_.data() + ruled_; });
    std::vector<const Core*> more;
    for (auto& c : seenCores_) if (const double r = std::max(c.length, c.width); c.x + r > x0 && c.x - r < x1 && c.y + r > y0 && c.y - r < y1) more.push_back(&c);
    out.insert(at, more.begin(), more.end());
    return out;
}
const World::Core* World::coreAt(const std::vector<const Core*>& near, double x, double y) {
    for (size_t i = near.size(); i--;) {                        // the last row wins
        const Core& c = *near[i];
        const double dx = x - c.x, dy = y - c.y, u = (dx * std::cos(c.turn) + dy * std::sin(c.turn)) / c.length, v = (dy * std::cos(c.turn) - dx * std::sin(c.turn)) / c.width;
        if (u * u + v * v < 1) return &c;
    }
    return nullptr;
}

// Streets, yards and squares of a city: whatever the land cover shows there that is not water, and not a wood or a meadow some 150 m across.
// As Built for everybody who asks what the ground is, as City for the tiles that are drawn; there the paving behind a quay is City too.
void World::pave(int level, double X, double Y, Tile& t, Cover as) const {
    const double size = tileSize(level), c = size / kCells;
    if (level < 6) return;
    const auto near = as == City ? coresSeen(X - c, Y - c, X + size + c, Y + size + c) : coresIn(X - c, Y - c, X + size + c, Y + size + c);
    bool port = false;
    if (as == City && level >= 12) for (auto& s : shores_) port |= s.quay && s.x1 + 40 > X && s.y1 + 40 > Y && s.x0 - 40 < X + size && s.y0 - 40 < Y + size;
    // For the picture the paved heart runs out in patches along its rim, not at an ellipse.
    const auto about = as == City ? coresSeen(X - 4000, Y - 4000, X + size + 4000, Y + size + 4000) : near;
    if (near.empty() && about.empty() && !port) return;
    // Great squares, and the ground round a palace or a church: stone.
    struct Stone { double x, y; float cs, sn, a, b; };
    std::vector<Stone> stones;
    if (as == City) for (auto* list : {&grounds, &landmarks}) for (auto& g : *list) {
        if (g.bridge || (list == &grounds && !g.model.empty() && g.model[0] != 's')) continue;
        const float more = list == &grounds ? 0.0f : 14.0f, a = g.length / 2 + more, b = g.depth / 2 + more, r = std::hypot(a, b);
        if (g.x + r > X - c && g.y + r > Y - c && g.x - r < X + size + c && g.y - r < Y + size + c) stones.push_back({g.x, g.y, std::cos(g.turn), std::sin(g.turn), a, b});
    }
    auto laid = [&](double x, double y) { for (auto& s : stones) { const double dx = x - s.x, dy = y - s.y; if (std::fabs(dx * s.cs + dy * s.sn) < s.a && std::fabs(dy * s.cs - dx * s.sn) < s.b) return true; } return false; };
    auto park = [&](double x, double y, int main) {             // a wood or a meadow some 150 m across
        const int far = main == Tree ? 110 : 60;
        int open = 0;
        for (auto [a, b] : {std::pair{far, 0}, {-far, 0}, {0, far}, {0, -far}}) { const Cover q = cover(x + a, y + b); open += q != Built && q != Bare && q != Water; }
        return open >= 3;
    };
    auto garden = [&](double x, double y) { for (auto& g : grounds) if (!g.model.empty() && g.model[0] != 's') { const double dx = x - g.x, dy = y - g.y, cs = std::cos(g.turn), sn = std::sin(g.turn); if (std::fabs(dx * cs + dy * sn) < g.length / 2 && std::fabs(dy * cs - dx * sn) < g.depth / 2) return true; } return false; };
    const auto first = seenCores_.data(), last = first + seenCores_.size();
    auto seenOnly = [&](const Core* k) { return k >= first && k < last; };
    std::vector<float> rim;                                     // by cell: 1 at the rim of the nearest heart, 0 in its middle; each heart looks at its own cells only
    if (as == City) for (auto* q : about) if (q->kind <= Core::Inner) {
        const double r = 1.6 * std::max(q->length, q->width), cs = std::cos(q->turn), sn = std::sin(q->turn);
        const int u0 = std::max(0, int((q->x - r - X) / c)), u1 = std::min(kCoverN - 1, int((q->x + r - X) / c) + 1), v0 = std::max(0, int((q->y - r - Y) / c)), v1 = std::min(kCoverN - 1, int((q->y + r - Y) / c) + 1);
        if (u0 > u1 || v0 > v1) continue;
        if (rim.empty()) rim.assign(size_t(kCoverN) * kCoverN, 9.0f);
        for (int v = v0; v <= v1; ++v) for (int u = u0; u <= u1; ++u) {
            const double dx = X + (u - 0.5) * c - q->x, dy = Y + (v - 0.5) * c - q->y;
            float& in = rim[size_t(v) * kCoverN + size_t(u)];
            in = std::min(in, float(std::hypot((dx * cs + dy * sn) / q->length, (dy * cs - dx * sn) / q->width)));
        }
    }
    for (int v = 0; v < kCoverN; ++v) for (int u = 0; u < kCoverN; ++u) {
        uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
        const int main = o[0] & 15;
        if (main == Water || main == Snow) continue;
        const double x = X + (u - 0.5) * c, y = Y + (v - 0.5) * c;
        const Core* k = near.empty() ? nullptr : coreAt(near, x, y);
        if (as == City && main != Built && !(seenOnly(k) && !garden(x, y) && !park(x, y, main))) continue;
        if (port && fromQuay(x, y, 34) < 34) { o[0] = City | City << 4, o[1] = 0; continue; }
        const float in = rim.empty() ? 9.0f : rim[size_t(v) * kCoverN + size_t(u)];
        if (as == City && laid(x, y)) { o[0] = Setts | Setts << 4, o[1] = 0; continue; }
        if (as == City && k && k->kind == Core::Square) { o[0] = Setts | Setts << 4, o[1] = 0; continue; }
        if (as == City && (!k || k->kind <= Core::Rows)) {
            if (in >= 1.6f) continue;
            if (in + 0.16f * noise(x / 700, y / 700, 88) + 0.13f * noise(x / 210, y / 210, 89) + 0.06f * noise(x / 60, y / 60, 90) < 1.06f) o[0] = City | City << 4, o[1] = 0;
            continue;
        }
        if (!k || k->kind == Core::Rows || k->kind == Core::Villas) continue;
        if (main != Built && k->kind == Core::Inner) {          // an old town had no park; where there is one today, it stands on the ruins
            if (park(x, y, main)) continue;
        }
        o[0] = uint8_t(as | as << 4), o[1] = 0;
    }
}

std::vector<World::Front> World::fronts(double X, double Y, double size, const std::vector<const Core*>& near) const {
    std::vector<Front> out;
    // The net of streets, in metres from the tile's corner. It reaches far beyond the tile, so that neighbours cut the same block alike.
    constexpr double kReach = 420;
    struct Edge { float x0, y0, x1, y1, half; };
    std::vector<Edge> raw;
    auto lines = roads(X - kReach, Y - kReach, X + size + kReach, Y + size + kReach, RoadClass::Street);
    if (!laidTowns_.empty()) {
        const double s = tileSize(kNetLevels[0]);
        for (auto y = int64_t(std::floor((Y - kReach - kY0) / s)); y <= int64_t(std::floor((Y + size + kReach - kY0) / s)); ++y) for (auto x = int64_t(std::floor((X - kReach - left) / s)); x <= int64_t(std::floor((X + size + kReach - left) / s)); ++x) {
            const auto more = laid(x, y);
            lines.insert(lines.end(), more->lines.begin(), more->lines.end());
        }
    }
    for (auto& l : lines) {
        if (l.cls == uint8_t(RoadClass::Highway) || l.flags & (kBridge | kTunnel)) continue;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const Edge e{float(l.xy[2 * i] - X), float(l.xy[2 * i + 1] - Y), float(l.xy[2 * i + 2] - X), float(l.xy[2 * i + 3] - Y), l.width / 2};
            const float far = float(size + kReach), low = -float(kReach);
            if (std::max(e.x0, e.x1) < low || std::max(e.y0, e.y1) < low || std::min(e.x0, e.x1) > far || std::min(e.y0, e.y1) > far) continue;
            if (std::hypot(e.x1 - e.x0, e.y1 - e.y0) > 0.5f) raw.push_back(e);
        }
    }
    // Nodes: ends of the pieces, and where two of them cross.
    struct Arm { int to; float angle, half; };
    struct Node { float x, y; std::vector<Arm> arms; };
    std::vector<Node> nodes;
    std::unordered_map<uint64_t, int> at;
    auto node = [&](float x, float y) {
        const int i = int(std::floor(x / 2)), j = int(std::floor(y / 2));
        for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a)
            if (auto it = at.find(uint64_t(uint32_t(i + a)) << 32 | uint32_t(j + b)); it != at.end() && std::hypot(nodes[size_t(it->second)].x - x, nodes[size_t(it->second)].y - y) < 1.5f) return it->second;
        nodes.push_back({x, y, {}});
        return at[uint64_t(uint32_t(i)) << 32 | uint32_t(j)] = int(nodes.size()) - 1;
    };
    // Which pieces may meet: by squares of 64 m.
    const int N = int((size + 2 * kReach) / 64) + 2;
    std::vector<std::vector<int>> bins(size_t(N) * size_t(N));
    auto bin = [&](float v) { return std::clamp(int((v + float(kReach)) / 64), 0, N - 1); };
    std::vector<std::vector<float>> cuts(raw.size());
    std::vector<int> seen(raw.size(), -1);
    for (int k = 0; k < int(raw.size()); ++k) {
        const Edge& e = raw[size_t(k)];
        for (int j = bin(std::min(e.y0, e.y1) - 1); j <= bin(std::max(e.y0, e.y1) + 1); ++j) for (int i = bin(std::min(e.x0, e.x1) - 1); i <= bin(std::max(e.x0, e.x1) + 1); ++i) {
            auto& b = bins[size_t(j) * size_t(N) + size_t(i)];
            for (int m : b) {
                if (seen[size_t(m)] == k) continue;
                seen[size_t(m)] = k;
                const Edge& f = raw[size_t(m)];
                const float ax = e.x1 - e.x0, ay = e.y1 - e.y0, bx = f.x1 - f.x0, by = f.y1 - f.y0, d = ax * by - ay * bx, la = std::hypot(ax, ay), lb = std::hypot(bx, by);
                if (std::fabs(d) < 0.05f * la * lb) continue;
                const float s = ((f.x0 - e.x0) * by - (f.y0 - e.y0) * bx) / d, r = ((f.x0 - e.x0) * ay - (f.y0 - e.y0) * ax) / d;
                const float slack = 5;                          // an end that stops this short of the other street is joined to it, metres
                if (s < -slack / la || s > 1 + slack / la || r < -slack / lb || r > 1 + slack / lb) continue;
                cuts[size_t(k)].push_back(std::clamp(s, 0.0f, 1.0f)), cuts[size_t(m)].push_back(std::clamp(r, 0.0f, 1.0f));
            }
            b.push_back(k);
        }
    }
    for (size_t k = 0; k < raw.size(); ++k) {
        const Edge& e = raw[k];
        auto& c = cuts[k];
        c.push_back(0), c.push_back(1), std::sort(c.begin(), c.end());
        int last = -1;
        for (float s : c) {
            const int n = node(e.x0 + (e.x1 - e.x0) * s, e.y0 + (e.y1 - e.y0) * s);
            if (last >= 0 && n != last) {
                bool twice = false;
                for (auto& a : nodes[size_t(last)].arms) twice |= a.to == n;
                if (!twice) nodes[size_t(last)].arms.push_back({n, 0, e.half}), nodes[size_t(n)].arms.push_back({last, 0, e.half});
            }
            last = n;
        }
    }
    for (auto& n : nodes) {
        for (auto& a : n.arms) a.angle = std::atan2(nodes[size_t(a.to)].y - n.y, nodes[size_t(a.to)].x - n.x);
        std::sort(n.arms.begin(), n.arms.end(), [](auto& a, auto& b) { return a.angle < b.angle; });
    }
    auto between = [](float from, float to) { float d = to - from; while (d <= 0) d += 2 * kPi; while (d > 2 * kPi) d -= 2 * kPi; return d; };     // anticlockwise
    auto kindAt = [&](float x, float y) { return coreAt(near, X + double(x), Y + double(y)); };
    auto pavement = [](Core::Kind k) { return k == Core::Old ? 1.2f : k == Core::Inner ? 3.0f : k == Core::Rows ? 3.5f : k == Core::Villas ? 7.0f : 3.0f; };
    auto straight = [](float a) { return a > 2.5f && a < 3.8f; };
    auto square = [](float a) { return a > 1.34f && a < 1.80f; };                           // 77 to 103 degrees
    // How far from the node, along an arm, the fronts of the two streets meet.
    auto meet = [](float mine, float other, float angle) { return angle > 3.05f || angle < 0.15f ? 0.0f : std::clamp((other + mine * std::cos(angle)) / std::sin(angle), 0.0f, 60.0f); };

    // An island between carriageways or in a square is no block. For the way out of a node by an arm: is there room for houses in the block on its left?
    std::vector<std::vector<int8_t>> roomy(nodes.size());
    for (size_t i = 0; i < nodes.size(); ++i) roomy[i].assign(nodes[i].arms.size(), -1);
    auto block = [&](size_t i, size_t k) {
        if (roomy[i][k] >= 0) return roomy[i][k] > 0;
        std::vector<std::pair<size_t, size_t>> way;
        double area = 0, round = 0, half = 0;
        size_t n = i, a = k;
        do {
            way.push_back({n, a});
            const Node &p = nodes[n], &q = nodes[size_t(p.arms[a].to)];
            const double len = std::hypot(q.x - p.x, q.y - p.y);
            area += (double(p.x) * q.y - double(q.x) * p.y) / 2, round += len, half += len * p.arms[a].half;
            const auto to = size_t(p.arms[a].to);
            size_t in = 0;
            while (in < q.arms.size() && q.arms[in].to != int(n)) ++in;
            if (in == q.arms.size()) break;
            a = (in + q.arms.size() - 1) % q.arms.size(), n = to;
        } while ((n != i || a != k) && way.size() < 60);
        const bool closed = n == i && a == k, small = closed && area > 0 && (area - half < 1300 || 2 * area / round - half / round < 15);
        for (auto [p, q] : way) if (closed || (p == i && q == k)) roomy[p][q] = !small;
        return !small;
    };

    // Corner houses, in the angle between an arm and the next one anticlockwise.
    std::vector<std::vector<uint8_t>> house(nodes.size());
    for (size_t i = 0; i < nodes.size(); ++i) {
        const Node& n = nodes[i];
        house[i].assign(n.arms.size(), 0);
        for (size_t k = 0; k < n.arms.size(); ++k) {
            const Arm &a = n.arms[k], &b = n.arms[(k + 1) % n.arms.size()];
            const float angle = n.arms.size() < 2 ? 2 * kPi : between(a.angle, b.angle);
            if (!square(angle) || !block(i, k)) continue;
            const float mid = a.angle + angle / 2;
            const Core* here = kindAt(n.x + std::cos(mid) * 20, n.y + std::sin(mid) * 20);
            const float set = here && here->kind == Core::Old ? 1.2f : 3.0f, oa = a.half + set, ob = b.half + set, u = meet(oa, ob, angle);
            const float x = n.x + std::cos(a.angle) * u - std::sin(a.angle) * oa + std::cos(mid) * kHouse * 0.7071f, y = n.y + std::sin(a.angle) * u + std::cos(a.angle) * oa + std::sin(mid) * kHouse * 0.7071f;
            const Core* c = kindAt(x, y);
            if (!c || c->kind > Core::Inner) continue;
            house[i][k] = 1;
            if (x > -40 && y > -40 && x < size + 40 && y < size + 40) out.push_back({x, y, mid - kPi / 4, kHouse, 100, c->kind, true, mix32(int32_t(X + x), int32_t(Y + y), 83)});
        }
    }
    const size_t corners = out.size();
    // The arm of `n` that leads to `to`; the next one clockwise from it is where a front on the left goes on.
    auto armTo = [&](int n, int to) { auto& a = nodes[size_t(n)].arms; for (size_t k = 0; k < a.size(); ++k) if (a[k].to == to) return k; return size_t(0); };
    auto corner = [&](int n, size_t incoming, size_t& next) {                                 // the angle on the left when coming in by that arm
        auto& a = nodes[size_t(n)].arms;
        next = (incoming + a.size() - 1) % a.size();
        return a.size() < 2 ? 2 * kPi : between(a[next].angle, a[incoming].angle);
    };
    for (int i = 0; i < int(nodes.size()); ++i) for (size_t k = 0; k < nodes[size_t(i)].arms.size(); ++k) {
        // A front begins here if the angle on its left is not a straight one.
        auto& mine = nodes[size_t(i)].arms;
        const float first = mine.size() < 2 ? 2 * kPi : between(mine[k].angle, mine[(k + 1) % mine.size()].angle);
        if (straight(first) || !block(size_t(i), k)) continue;
        std::vector<int> way{i, mine[k].to};
        std::vector<float> half{mine[k].half};
        size_t in, next;
        float last;
        for (;;) {
            const int n = way.back();
            in = armTo(n, way[way.size() - 2]);
            last = corner(n, in, next);
            if (!straight(last) || way.size() > 400) break;
            half.push_back(nodes[size_t(n)].arms[next].half), way.push_back(nodes[size_t(n)].arms[next].to);
        }
        // What is built here goes by the middle of the front.
        const Node &m0 = nodes[size_t(way[way.size() / 2 - (way.size() == 2)])], &m1 = nodes[size_t(way[way.size() / 2])];
        const Core* c = kindAt((m0.x + m1.x) / 2, (m0.y + m1.y) / 2);
        if (!c || c->kind == Core::Square) continue;
        const float set = pavement(c->kind);
        std::vector<Footprint> line;                            // the front: the street's line moved to its left
        for (size_t s = 0; s < way.size(); ++s) {
            const Node& n = nodes[size_t(way[s])];
            float nx = 0, ny = 0, off = 0, w = 0;
            for (size_t q : {s - 1, s}) if (q < half.size()) {  // s - 1 of 0 is beyond any size
                const Node &a = nodes[size_t(way[q])], &b = nodes[size_t(way[q + 1])];
                const float d = std::hypot(b.x - a.x, b.y - a.y);
                nx -= (b.y - a.y) / d, ny += (b.x - a.x) / d, off += half[q] + set, w += 1;
            }
            const float d = std::hypot(nx, ny), lean = d / w;   // cosine of half the bend
            off = off / w / std::max(0.6f, lean);
            line.push_back({n.x + nx / d * off, n.y + ny / d * off});
        }
        std::vector<float> run{0};
        for (size_t s = 1; s < line.size(); ++s) run.push_back(run.back() + std::hypot(line[s].x - line[s - 1].x, line[s].y - line[s - 1].y));
        auto& other = nodes[size_t(way.back())].arms;
        float from = first > 2.5f ? 0 : meet(half[0] + set, mine[(k + 1) % mine.size()].half + set, first), to = run.back() - (last > 2.5f ? 0 : meet(half.back() + set, other[next].half + set, last));
        if (house[size_t(i)][k]) from += kHouse + 0.8f;
        if (last < 2.5f && house[size_t(way.back())][next]) to -= kHouse + 0.8f;
        const float unit = c->kind <= Core::Inner ? kHouse : c->kind == Core::Rows ? 12.3f : c->kind == Core::Villas ? 25.0f : 52.0f;
        const int n = int((to - from) / unit + 0.42f);
        if (n < 1) continue;
        size_t s = 1;
        auto point = [&](float d) { while (s + 1 < run.size() && run[s] < d) ++s; const float q = (d - run[s - 1]) / std::max(0.01f, run[s] - run[s - 1]); return Footprint{line[s - 1].x + (line[s].x - line[s - 1].x) * q, line[s - 1].y + (line[s].y - line[s - 1].y) * q}; };
        Footprint a = point(from);
        for (int h = 0; h < n; ++h) {
            const Footprint b = point(from + (to - from) * float(h + 1) / float(n));
            const float x = (a.x + b.x) / 2, y = (a.y + b.y) / 2;
            if (x > -60 && y > -60 && x < size + 60 && y < size + 60) out.push_back({x, y, std::atan2(b.y - a.y, b.x - a.x), std::hypot(b.x - a.x, b.y - a.y), 480, c->kind, false, mix32(int32_t(std::floor(X + x)), int32_t(std::floor(Y + y)), 84)});
            a = b;
        }
    }
    // How far it is from each front to the street behind.
    for (size_t k = corners; k < out.size(); ++k) {
        Front& f = out[k];
        const float nx = -std::sin(f.turn), ny = std::cos(f.turn), x = f.x + nx * 2, y = f.y + ny * 2;
        for (auto& e : raw) {
            if (nx * (e.x0 - x) + ny * (e.y0 - y) < 0 && nx * (e.x1 - x) + ny * (e.y1 - y) < 0) continue;        // before the house
            const float dx = e.x1 - e.x0, dy = e.y1 - e.y0, d = nx * dy - ny * dx;
            if (std::fabs(d) < 1e-3f) continue;
            const float s = ((e.x0 - x) * dy - (e.y0 - y) * dx) / d, r = ((e.x0 - x) * ny - (e.y0 - y) * nx) / d;
            if (s > 0 && r >= 0 && r <= 1) f.room = std::min(f.room, s + 2 - e.half - 3);
        }
    }
    return out;
}

}  // namespace map
