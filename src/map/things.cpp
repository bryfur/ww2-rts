// What stands on the ground up close: woods, single trees, avenues, hedges, dry walls, and the buildings of villages and
// towns along their streets. Everything follows from the place alone, so it comes out the same each time.
//
// Real: where woods, roads, rivers, churches, mills and castles are, and roughly where houses stood. Invented: each
// house, tree, field and hedge, and the rules below for which kind goes where.
#include "world.hpp"
#include <cmath>
#include <unordered_set>

namespace map {

std::vector<Pillbox> pillboxes(const Fort& f) {
    std::vector<Pillbox> out;
    if (f.xy.size() < 2) return out;
    const double deep = f.width * 1000;
    const auto seed = int32_t(f.xy[0]);
    int n = 0;
    auto one = [&](double px, double py, float turn) {
        const uint32_t h = mix32(seed, n++, 69);
        out.push_back({px, py, turn + (unit32(h) - 0.5f) * 0.6f, 0.8f + 0.5f * unit32(h * 31), uint8_t(h >> 24)});
    };
    if (f.kind != Fort::Line) {
        for (int i = 0; i < int(f.strength); ++i) { const uint32_t h = mix32(seed, i, 70); const float a = unit32(h) * 6.2832f, r = float(deep) * 0.5f * std::sqrt(unit32(h * 31)); one(f.xy[0] + r * std::cos(a), f.xy[1] + r * std::sin(a), a); }
        return out;
    }
    const double step = 1000 / f.strength;
    double next = step / 2;
    for (size_t i = 0; i + 3 < f.xy.size(); i += 2) {
        const double dx = f.xy[i + 2] - f.xy[i], dy = f.xy[i + 3] - f.xy[i + 1], len = std::hypot(dx, dy);
        for (; next < len; next += step) {
            const uint32_t h = mix32(seed, n, 71);
            const double off = (unit32(h) - 0.5) * deep, along = next + (unit32(h * 31) - 0.5) * step;
            one(f.xy[i] + dx / len * along - dy / len * off, f.xy[i + 1] + dy / len * along + dx / len * off, float(std::atan2(dy, dx)));
        }
        next -= len;
    }
    return out;
}

namespace {

float smooth(double x, double y, uint32_t s) {                  // 0..1, one knot per unit
    double fx = std::floor(x), fy = std::floor(y);
    auto ix = int32_t(fx), iy = int32_t(fy);
    float u = float(x - fx), v = float(y - fy);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    float a = unit32(mix32(ix, iy, s)), b = unit32(mix32(ix + 1, iy, s)), c = unit32(mix32(ix, iy + 1, s)), d = unit32(mix32(ix + 1, iy + 1, s));
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
constexpr float kPi = 3.14159265f;

// Ground taken by buildings, in cells of 2 m, with a margin so houses next to the tile's edge count too.
struct Taken {
    static constexpr int M = 24, N = 512 + 2 * M;
    std::vector<uint8_t> cells = std::vector<uint8_t>(size_t(N) * N, 0);
    template <class F> void each(float x, float y, float turn, float w, float d, F f) const {      // a rectangle around (x, y), metres in the tile
        const float r = std::hypot(w, d) / 2, far = float(N - M) * 2;
        if (x + r < -2 * M || y + r < -2 * M || x - r > far || y - r > far) return;
        const float c = std::cos(turn), s = std::sin(turn);
        for (int j = int((y - r) / 2) + M; j <= int((y + r) / 2) + M; ++j) for (int i = int((x - r) / 2) + M; i <= int((x + r) / 2) + M; ++i) {
            if (i < 0 || j < 0 || i >= N || j >= N) continue;
            const float u = (float(i - M) + 0.5f) * 2 - x, v = (float(j - M) + 0.5f) * 2 - y;
            if (std::fabs(u * c + v * s) <= w / 2 && std::fabs(-u * s + v * c) <= d / 2) if (!f(size_t(j) * N + size_t(i))) return;
        }
    }
    bool free(float x, float y, float turn, float w, float d) const {
        // Most that is in the way is met at once by looking at a few points inside.
        const float c = std::cos(turn), s = std::sin(turn);
        for (auto [a, b] : {std::pair{0.0f, 0.0f}, {-0.3f, -0.3f}, {0.3f, -0.3f}, {0.3f, 0.3f}, {-0.3f, 0.3f}}) if (std::min(w, d) > 9 && at(x + a * w * c - b * d * s, y + a * w * s + b * d * c)) return false;
        bool ok = true; each(x, y, turn, w, d, [&](size_t k) { return ok = !cells[k]; }); return ok; }
    void take(float x, float y, float turn, float w, float d) { each(x, y, turn, w, d, [&](size_t k) { cells[k] = 1; return true; }); }
    // An open place: no house comes there, but trees do, once it is lifted.
    void lay(float x, float y, float turn, float w, float d) { each(x, y, turn, w, d, [&](size_t k) { if (!cells[k]) cells[k] = 2; return true; }); }
    void lift() { for (uint8_t& c : cells) if (c == 2) c = 0; }
    bool at(float x, float y) const { int i = int(x / 2) + M, j = int(y / 2) + M; return i >= 0 && j >= 0 && i < N && j < N && cells[size_t(j) * N + size_t(i)]; }
};
}  // namespace

void World::placeThings(int level, uint32_t tx, uint32_t ty, Tile& t, const Plots* plots, const std::vector<uint64_t>* ruins) const {
    const auto size = float(tileSize(level));
    const double ox = tx * tileSize(level), oy = ty * tileSize(level), X = left + ox, Y = kY0 + oy;       // ox, oy: counted from the map's corner, never below 0
    std::vector<Thing> kinds[kThingKinds];
    const Look here = look(X + size / 2, Y + size / 2);
    const Style style = here.style();
    uint8_t home = region(X + size / 2, Y + size / 2);
    const CityLook* own = cityLook(X + size / 2, Y + size / 2, size / 2);
    if (own) home = uint8_t(own->region);
    const bool silesia = home < regions.size() && regions[home].stems[0] == "Silesian";
    auto cellAt = [&](float x, float y) {
        int i = std::clamp(int(x / size * kCells) + 1, 0, kCoverN - 1), j = std::clamp(int(y / size * kCells) + 1, 0, kCoverN - 1);
        return size_t(j) * kCoverN + size_t(i);
    };
    auto coverAt = [&](float x, float y) { return t.cover[cellAt(x, y) * 2] & 15; };
    const float cell = size / kCells;
    auto edge = [&](LineKind k, float x, float y) { return (float(t.lines[cellAt(x, y) * 4 + k]) * (float(kLineReach + kLineInside) / 255.0f) - kLineInside) * cell; };     // metres to the edge of the nearest road, ...
    auto put = [&](ThingKind k, float x, float y, float scale, float turn, uint8_t tint, int variant = -1) {
        if (x < 0 || y < 0 || x >= size || y >= size) return;
        float fx = x / size * kCells + 1, fy = y / size * kCells + 1;
        int i = std::clamp(int(fx), 0, kHeightN - 2), j = std::clamp(int(fy), 0, kHeightN - 2);
        fx -= float(i), fy -= float(j);
        const uint16_t* p = &t.height[size_t(j) * kHeightN + size_t(i)];
        float a = p[0] + (p[1] - p[0]) * fx, b = p[kHeightN] + (p[kHeightN + 1] - p[kHeightN]) * fx;
        kinds[k].push_back({uint16_t(x / size * 65535), uint16_t(y / size * 65535), (a + (b - a) * fy) * kHeightScale + kHeightBase,
                            uint8_t(std::clamp(scale * 128, 1.0f, 255.0f)), uint8_t(int(std::floor(turn / (2 * kPi) * 256 + 0.5f)) & 255), tint, uint8_t(k),
                            home, uint8_t(variant < 0 ? mix32(int32_t(ox + x), int32_t(oy + y), 72) >> 24 : uint32_t(variant)), 0, uint8_t(style)});
    };
    Taken taken;
    auto inside = [&](float x, float y, float m) { return x > -m && y > -m && x < size + m && y < size + m; };
    // A building: checks the ground, takes it, and puts it up. `gap` widens the footprint for the check.
    auto build = [&](ThingKind k, float x, float y, float turn, float scale, uint8_t tint, float gap) {
        const Footprint z = footprint(k);
        if (!inside(x, y, 40) || !taken.free(x, y, turn, z.x * scale + gap, z.y * scale + gap)) return false;
        if (inside(x, y, 0)) {
            const float r = std::min(z.x, z.y) * scale / 2 + 0.5f;
            if (edge(Road, x, y) < r || edge(Rail, x, y) < r + 5 || edge(River, x, y) < r + 2 || coverAt(x, y) == Water) return false;
            for (float a : {-0.5f, 0.5f}) for (float b : {-0.5f, 0.5f}) if (const float u = a * z.x * scale, v = b * z.y * scale; coverAt(x + u * std::cos(turn) - v * std::sin(turn), y + u * std::sin(turn) + v * std::cos(turn)) == Water) return false;
        }
        taken.take(x, y, turn, z.x * scale, z.y * scale);
        put(k, x, y, scale, turn, tint);
        return true;
    };

    // The first 140 m behind a quay are the harbour's: no homes there, only what the table puts there.
    bool port = false;
    for (auto& s : shores_) port |= s.quay && s.x1 + 200 > X && s.y1 + 200 > Y && s.x0 - 200 < X + size && s.y0 - 200 < Y + size;
    auto docks = [&](float x, float y) { if (!port) return false; const double d = fromQuay(X + x, Y + y, 140); return d < 140; };

    std::vector<std::shared_ptr<const Chunk>> near;
    if (net_.count) {
        const double side = tileSize(kNetLevels[0]);
        for (auto j = int64_t(std::floor((Y - 60 - kY0) / side)); j <= int64_t(std::floor((Y + size + 60 - kY0) / side)); ++j)
            for (auto i = int64_t(std::floor((X - 60 - left) / side)); i <= int64_t(std::floor((X + size + 60 - left) / side)); ++i) { near.push_back(chunk(kNetLevels[0], i, j)); if (auto l = laid(i, j); !l->lines.empty()) near.push_back(std::move(l)); }
    }
    if (net_.count) for (auto& b : bridges(X - 300, Y - 300, X + size + 300, Y + size + 300, 6)) taken.take(float(b.x - X), float(b.y - Y), b.turn, b.length + 8, b.width + 5);
    for (auto& w : works) if (std::fabs(w.x - X - size / 2) < size * 3.2 && std::fabs(w.y - Y - size / 2) < size * 3.2) for (auto& y : yards(w)) taken.take(float(w.x - X) + y.x, float(w.y - Y) + y.y, float(y.eighth) * kPi / 4, 400, 270);    // drawn by src/render/bridges.cpp
    for (auto& b : bases) if (!b.port && std::fabs(b.x - X - size / 2) < size * 1.4 && std::fabs(b.y - Y - size / 2) < size * 1.4) {
        const float r = b.reach() * 0.86f;                      // nothing grows on an airfield
        for (int k = 0; k < 4; ++k) taken.take(float(b.x - X), float(b.y - Y), float(k) * kPi / 4, 2.0f * r, 0.8f * r);
    }
    // Buildings known by name, then the churches, mills and castles of the network: they stand where they stand.
    for (size_t i = 0; i < landmarks.size(); ++i) {
        const Landmark& m = landmarks[i];
        const auto x = float(m.x - X), y = float(m.y - Y);
        const float w = std::max(m.length + 8, 1.8f * m.clear), d = std::max(m.depth + 8, 1.8f * m.clear), reach = std::hypot(w, d) / 2;       // clear: from the middle
        if (m.bridge || !stands(m) || !inside(x, y, reach)) continue;
        taken.take(x, y, m.turn, w, d);
        const size_t before = kinds[Monument].size();
        put(Monument, x, y, 1, m.turn, 0, int(i & 255));
        if (kinds[Monument].size() == before) continue;
        Thing& t = kinds[Monument].back();                      // a long front shows a turn of a degree
        const float turns = m.turn / (2 * kPi), step = std::floor(turns * 256);
        t.region = uint8_t(i >> 8), t.turn = uint8_t(int(step) & 255), t.tint = uint8_t(std::clamp((turns * 256 - step) * 256, 0.0f, 255.0f));
    }
    for (auto& m : grounds) if (std::fabs(m.x - X - size / 2) < size / 2 + m.length && std::fabs(m.y - Y - size / 2) < size / 2 + m.length) taken.lay(float(m.x - X), float(m.y - Y), m.turn, m.length, m.depth);
    for (auto& c : near) for (auto& s : c->sites) {
        const auto x = float(s.x - X), y = float(s.y - Y);
        if (!inside(x, y, 40)) continue;
        const uint32_t h = mix32(int32_t(s.x), int32_t(s.y), 60);
        const float turn = (s.kind == SiteKind::Mosque ? -0.9f : 0.0f) + (unit32(h) - 0.5f) * 0.5f;        // churches face east
        const float scale = 0.6f + 0.35f * unit32(h * 31);
        ThingKind k = s.kind == SiteKind::Mosque ? Mosque : s.kind == SiteKind::Castle ? Castle : s.kind == SiteKind::Synagogue ? Synagogue : s.kind == SiteKind::Watermill ? Watermill
                    // Post mills on the plains from Brandenburg to the Volga, tower mills elsewhere.
                    : s.kind == SiteKind::Windmill ? (style == Style::Polish || style == Style::Russian || (style == Style::German && h & 1) ? PostMill : Windmill)
                    : style == Style::Russian ? EastChurch : Church;
        if (s.kind == SiteKind::Village || s.kind == SiteKind::Town) continue;
        if (here.asia() && k != Mosque) {                       // today's churches there are mostly later ones; the Philippines' are old. European mills and castles there are none
            double lon, lat;
            unproject(s.x, s.y, lon, lat);
            if (k != Church || lon < 116.9 || lat < 5 || lat > 19.5) continue;
        }
        if (!taken.free(x, y, turn, 8, 8)) continue;
        const Footprint z = footprint(k);
        taken.take(x, y, turn, z.x * scale + 4, z.y * scale + 4);
        put(k, x, y, k == Church || k == EastChurch || k == Castle ? scale : 1, turn, uint8_t(h >> 24));
    }

    // Harbours: the quays first, or a shed would keep them away.
    for (auto& f : fixtures) {
        const auto x = float(f.x - X), y = float(f.y - Y);
        if (!inside(x, y, std::max(f.length, f.across) / 2 + 30)) continue;
        taken.take(x, y, f.turn, f.length + 2, f.across + (f.on == 0 ? 16.0f : 4.0f));
        if (!inside(x, y, 0) || x >= size || y >= size) continue;
        const size_t before = kinds[Fixture].size();
        put(Fixture, x, y, 1, f.turn, 128, 0);
        if (kinds[Fixture].size() == before) continue;
        Thing& t_ = kinds[Fixture].back();
        t_.region = f.model;
        if (f.on != 1) t_.z = f.on == 0 ? kPaving : 0;
    }

    if (wall_[0] >= 0) for (auto& e : embankments(X, Y, size)) {
        const auto x = float(e.x - X), y = float(e.y - Y);
        taken.take(x, y, e.turn, 13, 14);
        const size_t before = kinds[Fixture].size();
        put(Fixture, std::clamp(x, 0.0f, size - 0.01f), std::clamp(y, 0.0f, size - 0.01f), 1, e.turn, 128, 0);
        if (kinds[Fixture].size() > before) kinds[Fixture].back().region = uint8_t(wall_[e.dice % 15 == 0]), kinds[Fixture].back().z = e.z + 0.04f;
    }

    // Bunkers of the fortified lines: as many as there were, but each one's place is made up.
    for (auto& f : forts) {
        const float done = built(f);                            // of what stood in 1939
        if (f.state == Fort::Old || f.strength <= 0 || done <= 0) continue;
        double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
        for (size_t i = 0; i < f.xy.size(); i += 2) x0 = std::min(x0, f.xy[i]), x1 = std::max(x1, f.xy[i]), y0 = std::min(y0, f.xy[i + 1]), y1 = std::max(y1, f.xy[i + 1]);
        const double deep = f.width * 1000;
        if (x1 + deep < X || x0 - deep > X + size || y1 + deep < Y || y0 - deep > Y + size) continue;
        for (auto& b : pillboxes(f)) if (done >= 1 || unit32(mix32(int32_t(b.x), int32_t(b.y), 87)) < done) {
            const size_t had = kinds[Bunker].size();
            if (build(Bunker, float(b.x - X), float(b.y - Y), b.turn, b.scale, b.seed, 2) && ruins && kinds[Bunker].size() > had && std::binary_search(ruins->begin(), ruins->end(), placeId(b.x, b.y))) kinds[Bunker].back().state = 1;
        }
    }

    // A town hall in each town, a manor by one village in four, a station where the railway passes a place. Where exactly is made up.
    const auto places = net_.count ? sites(X - 1700, Y - 1700, X + size + 1700, Y + size + 1700) : std::vector<Site>{};
    for (auto& p : places) {
        const uint32_t h = mix32(int32_t(p.x), int32_t(p.y), 73);
        const auto px = float(p.x - X), py = float(p.y - Y);
        if (p.kind == SiteKind::Town && inside(px, py, 150)) {
            const float turn = std::round(smooth((ox + px) / 400, (oy + py) / 400, 66) * 8) * 0.39f;
            bool up = false;
            for (int k = 0; k < 40 && !up; ++k) { const float a = float(k) * 2.4f, r = 14 * std::sqrt(float(k)); up = build(TownHall, px + r * std::cos(a), py + r * std::sin(a), turn, 1, uint8_t(h >> 24), 3); }
        }
        if (p.kind == SiteKind::Village && !(h & 3) && style != Style::Russian && inside(px, py, 450)) {
            const float a = unit32(h * 7) * 6.28f, r = 170 + 200 * unit32(h * 31), x = px + r * std::cos(a), y = py + r * std::sin(a);
            if (inside(x, y, 0) && coverAt(x, y) != Built && build(Manor, x, y, a + kPi / 2, 1, uint8_t(h >> 24), 14))
                for (int k = 0; k < 22; ++k) {                  // its park
                    const uint32_t g = mix32(int32_t(h), k, 74);
                    const float b = unit32(g) * 6.28f, q = 20 + 38 * unit32(g * 31), u = x + q * std::cos(b), v = y + q * std::sin(b);
                    if (inside(u, v, 0) && !taken.at(u, v) && edge(Road, u, v) > 3 && edge(Rail, u, v) > 7 && coverAt(u, v) != Water) put(k % 3 ? Lime : Broadleaf, u, v, 0.8f + 0.3f * unit32(g * 5), unit32(g * 3) * 6.28f, uint8_t(g >> 24));
                }
        }
    }
    if (net_.count && !railBeds(X - 260, Y - 260, X + size + 260, Y + size + 260).empty()) for (auto& p : places) {
        if (!(p.kind == SiteKind::Town || (p.kind == SiteKind::Village && p.people >= 900))) continue;
        double best = 1500, bx = 0, by = 0, ux = 1, uy = 0;
        for (auto& l : railBeds(p.x - best, p.y - best, p.x + best, p.y + best)) for (size_t i = 0; i + 1 < l.size(); ++i) {
            const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], dx = l.xy[2 * i + 2] - ax, dy = l.xy[2 * i + 3] - ay, m = dx * dx + dy * dy, k = m > 0 ? std::clamp(((p.x - ax) * dx + (p.y - ay) * dy) / m, 0.0, 1.0) : 0;
            const double qx = ax + k * dx, qy = ay + k * dy, d = std::hypot(p.x - qx, p.y - qy);
            if (m > 1 && d < best) best = d, bx = qx, by = qy, ux = dx / std::sqrt(m), uy = dy / std::sqrt(m);
        }
        if (best >= 1500) continue;
        if ((p.x - bx) * -uy + (p.y - by) * ux < 0) ux = -ux, uy = -uy;             // the place lies to the left of the line
        const auto h = uint8_t(mix32(int32_t(p.x), int32_t(p.y), 75) >> 24);
        // At `along` metres down the line and `off` to its left. The side with the platform is the +y side.
        auto by_ = [&](ThingKind k, float along, float off) {
            const Footprint z = footprint(k);
            const auto x = float(bx + ux * along - uy * off - X), y = float(by + uy * along + ux * off - Y);
            const float turn = std::atan2(float(uy), float(ux)) + (off > 0 ? kPi : 0);
            if (!inside(x, y, 40) || !taken.free(x, y, turn, z.x + 2, z.y)) return;
            if (inside(x, y, 0) && (coverAt(x, y) == Water || edge(Road, x, y) < z.y / 2 || edge(Rail, x, y) < z.y / 2)) return;
            taken.take(x, y, turn, z.x, z.y), put(k, x, y, 1, turn, h);
        };
        by_(Station, 0, 13), by_(GoodsShed, 48, 12), by_(SignalBox, -140, 7), by_(SignalBox, 170, -7);
        if (p.people >= 4000) by_(WaterTower, -62, 16);
    }

    // The inside of cities: house fronts without gaps, a corner house at each crossing, yards and wings behind as far as there is room.
    const auto cores = coresSeen(X - 60, Y - 60, X + size + 60, Y + size + 60);
    if (!cores.empty()) {
        Taken street;                                           // no wing across the next street, or over the rails
        for (auto& c : near) for (auto& l : c->lines) if ((l.kind == Road && l.cls <= uint8_t(RoadClass::Street) && !(l.flags & kTunnel)) || l.kind == Rail) for (size_t i = 0; i + 1 < l.size(); ++i) {
            const double dx = l.xy[2 * i + 2] - l.xy[2 * i], dy = l.xy[2 * i + 3] - l.xy[2 * i + 1], len = std::hypot(dx, dy);
            for (double s = 0; s < len; s += 100) { const double m = std::min(100.0, len - s), k = (s + m / 2) / len; street.take(float(l.xy[2 * i] + dx * k - X), float(l.xy[2 * i + 1] + dy * k - Y), float(std::atan2(dy, dx)), float(m) + 1, l.kind == Rail ? 12.0f : l.width + 2); }
        }
        const uint8_t around = home;
        auto lot = [&](ThingKind k, float x, float y, float turn, float scale, uint32_t h) {
            const Footprint z = footprint(k);
            if (docks(x, y) || !street.free(x, y, turn, z.x * scale - 2, z.y * scale - 1)) return false;
            if (inside(x, y, 0) && plain(coverAt(x, y)) != Built) return false;
            return build(k, x, y, turn, scale, uint8_t(h >> 24), -1.5f);
        };
        // Quays are free: no house on the river's side of a street, unless another street lies between.
        auto wet = [&](float x, float y) { return x >= 0 && y >= 0 && x < size && y < size ? coverAt(x, y) == Water || edge(River, x, y) < 0 : cover(X + x, Y + y) == Water; };
        auto wetBehind = [&](const Front& f) {
            if (f.corner) return false;
            const float nx = -std::sin(f.turn), ny = std::cos(f.turn);
            for (float d = 6; d < std::min(85.0f, f.room); d += 7) if (wet(f.x + nx * d, f.y + ny * d)) return true;
            return false;
        };
        const std::vector<Front> all = fronts(X, Y, size, cores);
        for (auto& f : all) {
            const Core* c = coreAt(cores, X + f.x, Y + f.y);
            if (c && c->kind == Core::Square) continue;
            home = c && c->region >= 0 && !own ? uint8_t(c->region) : around;
            if (wetBehind(f)) continue;
            if (f.corner) { lot(Corner, f.x, f.y, f.turn, 1, f.dice); continue; }
            const float nx = -std::sin(f.turn), ny = std::cos(f.turn), r = unit32(f.dice), r1 = unit32(f.dice * 69069u + 7u);
            auto up = [&](ThingKind k, float scale, float back = 0) { const float d = footprint(k).y * scale / 2 + back; return lot(k, f.x + nx * d, f.y + ny * d, f.turn, scale, f.dice); };
            const float scale = std::clamp(f.wide / 15.8f, 0.8f, 1.12f);
            switch (f.kind) {
            case Core::Inner:
                if (r > 0.985f) break;                          // an empty plot
                if (f.room > 74 && up(Lot, scale)) {            // deep plots have one yard behind the other, up to the middle of the block
                    for (int k = 1; k < 7; ++k) {
                        const float deep = 40 * scale * float(k), left = f.room / 2 - deep;
                        if (left > 34 ? !up(Lot, scale, deep) : left < 21 || !up(Lotshort, scale, deep) || true) break;
                    }
                } else if (!(f.room > 44 && up(Lotshort, scale))) up(Tenement, scale);
                break;
            case Core::Old:                                     // one model holds two or three narrow houses; behind them, if there is room, one across the yard
                if (up(Tenement, std::clamp(f.wide / 15.8f, 0.75f, 1.25f)) && f.room > 50 && r1 < 0.7f) up(Tenement, 0.85f, 19);
                break;
            case Core::Rows: if (r < 0.94f) { if (r1 < 0.25f) up(Tenement, std::clamp(f.wide / 15.8f, 0.7f, 0.85f)); else up(TownHouse, std::clamp(f.wide / 12.3f, 0.85f, 1.1f)); if (f.room > 60 && r1 > 0.6f) up(Barn, 0.55f, 18); } break;
            case Core::Villas: if (r < 0.9f) up(Villa, 0.92f + 0.12f * r1, 4 * r1); break;
            default:                                            // works: shoulder to shoulder too, a second row behind, a tenement here and there
                if (r > 0.95f) break;
                if (r1 < 0.16f) { up(f.room > 44 ? Lotshort : Tenement, 1); break; }
                if (up(Factory, std::clamp(f.wide / 52, 0.8f, 1.08f)) && f.room > 74 && r1 < 0.8f) up(Factory, 0.9f, 35);
            }
        }
        // Where a block is so great that houses found room only along its rim, streets are missing: rows of lots on the quarter's own grid.
        for (auto* c : cores) {
            if (c->kind != Core::Inner || std::isnan(c->grid)) continue;
            home = c->region >= 0 && !own ? uint8_t(c->region) : around;
            const double gu = std::cos(c->grid), gv = std::sin(c->grid);
            const float reach = size * 0.75f;
            const double cu = (X + size / 2 - c->x) * gu + (Y + size / 2 - c->y) * gv, cv = (Y + size / 2 - c->y) * gu - (X + size / 2 - c->x) * gv;
            for (auto j = int64_t(std::floor((cv - reach) / 47)); j <= int64_t(std::ceil((cv + reach) / 47)); ++j) for (auto i = int64_t(std::floor((cu - reach) / 15.8)); i <= int64_t(std::ceil((cu + reach) / 15.8)); ++i) {
                if (i % 9 == 0) continue;                       // a street across
                const double u = double(i) * 15.8, v = double(j) * 47 + (j & 1 ? -3.5 : 3.5);         // two and two back to back
                const auto x = float(c->x + u * gu - v * gv - X), y = float(c->y + u * gv + v * gu - Y);
                if (!inside(x, y, 24) || coreAt(cores, X + x, Y + y) != c) continue;
                lot(Lot, x, y, c->grid + (j & 1 ? kPi : 0.0f), 1, mix32(int32_t(i), int32_t(j), 85));
            }
        }
        // What is still empty is filled plot by plot, turned as it fits: yards were seldom more than 15 m across.
        float cx = 0, cy = 0;                                   // the main direction of the streets here, four times its angle
        for (auto& f : all) if (!f.corner && f.x > 0 && f.y > 0 && f.x < size && f.y < size) cx += std::cos(4 * f.turn), cy += std::sin(4 * f.turn);
        const float lie = std::atan2(cy, cx) / 4;
        const auto n = int(size / 16);
        for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
            const float x = (float(i) + 0.5f) * 16, y = (float(j) + 0.5f) * 16;
            if (taken.at(x, y) || street.at(x, y)) continue;
            const Core* c = coreAt(cores, X + x, Y + y);
            if (!c || (c->kind > Core::Inner && c->kind != Core::Works)) continue;
            if (c->kind != Core::Works && (wet(x + 26, y) || wet(x - 26, y) || wet(x, y + 26) || wet(x, y - 26))) continue;
            home = c->region >= 0 && !own ? uint8_t(c->region) : around;
            const uint32_t h = mix32(int32_t(std::floor(X + x)), int32_t(std::floor(Y + y)), 86);
            if (c->kind == Core::Works) {                       // halls in the yards behind, with room for carts and rails between them
                if (i % 4 == 1 && j % 3 == 1 && unit32(h) < 0.7f && street.free(x, y, lie, 60, 38) && taken.free(x, y, lie, 60, 38)) lot(Factory, x, y, lie + (h & 1 ? kPi : 0), 0.8f + 0.2f * unit32(h * 5), h);
                else if (unit32(h * 13) < 0.22f && street.free(x, y, lie, 26, 15) && taken.free(x, y, lie, 26, 15)) lot(unit32(h * 17) < 0.6f ? GoodsShed : TownHouse, x, y, lie + float(h & 3) * kPi / 2, 1, h);      // sheds, the office, the smithy
                continue;
            }
            bool done = false;
            for (ThingKind k : {Lot, Lotshort, Tenement}) {
                if (k == Lot && c->kind == Core::Old) continue;
                for (int q = 0; q < 4 && !done; ++q) { const float turn = lie + float((q + int(h & 3)) & 3) * kPi / 2; const Footprint z = footprint(k); done = street.free(x, y, turn, z.x + 5, z.y + 5) && lot(k, x, y, turn, 1, h * 31 + uint32_t(q)); }
                if (done) break;
            }
        }
        home = around;
    }

    // Along the streets. How closely depends on the kind of place the road runs through.
    std::vector<uint8_t> town(64 * 64, 0);                      // the greatest Line::town near each 16 m square
    struct Step { const Line* l; };
    for (auto& c : near) for (auto& l : c->lines) {
        if (l.kind != Road) continue;
        double run = l.start;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const auto x0 = float(l.xy[2 * i] - X), y0 = float(l.xy[2 * i + 1] - Y), x1 = float(l.xy[2 * i + 2] - X), y1 = float(l.xy[2 * i + 3] - Y);
            const float len = std::hypot(x1 - x0, y1 - y0);
            const double from = run;
            run += len;
            if (len < 0.5f || std::max(x0, x1) < -60 || std::max(y0, y1) < -60 || std::min(x0, x1) > size + 60 || std::min(y0, y1) > size + 60) continue;
            const float ux = (x1 - x0) / len, uy = (y1 - y0) / len, turn = std::atan2(uy, ux);
            if (l.town) for (float s = 0; s < len; s += 12) for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) {
                int u = int((x0 + ux * s) / 16) + a, v = int((y0 + uy * s) / 16) + b;
                if (u >= 0 && v >= 0 && u < 64 && v < 64) town[size_t(v * 64 + u)] = std::max(town[size_t(v * 64 + u)], l.town);
            }
            // Crosses and shrines by the roads of catholic and orthodox country outside the villages.
            if (!l.town && l.cls >= uint8_t(RoadClass::Secondary) && !(l.flags & (kBridge | kTunnel)) && (style == Style::Polish || style == Style::Alpine || (style == Style::French && l.id % 3 == 0) || (style == Style::German && l.id % 4 == 0)))
                for (auto n = int64_t(std::ceil(from / 700)); double(n) * 700 < from + len; ++n) {
                    const uint32_t h = mix32(int32_t(l.id), int32_t(n), 76);
                    const float side = h & 1 ? 1.0f : -1.0f, off = side * (l.width / 2 + 3), s = float(double(n) * 700 - from), x = x0 + ux * s - uy * off, y = y0 + uy * s + ux * off;
                    if (unit32(h) < 0.4f && inside(x, y, 0) && !taken.at(x, y) && coverAt(x, y) != Water && edge(Road, x, y) > 1 && edge(Rail, x, y) > 6) put(Cross, x, y, 1, turn + (side > 0 ? 0 : kPi), uint8_t(h >> 24));
                }
            // Trees along the road.
            if (l.flags & kAvenue && !(l.flags & (kBridge | kTunnel))) {
                const float step = style == Style::French ? 10.0f : 13.0f;
                const ThingKind k = style == Style::French && (l.id & 3) ? Poplar : (style == Style::Polish || style == Style::Russian) && (l.id & 1) ? Birch : l.id % 5 < 3 ? Lime : Broadleaf;
                for (auto n = int64_t(std::ceil(from / step)); double(n) * step < from + len; ++n) for (int side : {-1, 1}) {
                    const auto s = float(double(n) * step - from), off = float(side) * (l.width / 2 + 2.2f), x = x0 + ux * s - uy * off, y = y0 + uy * s + ux * off;
                    const uint32_t h = mix32(int32_t(l.id), int32_t(n * 2 + (side > 0)), 61);
                    if (!inside(x, y, 0) || unit32(h) > 0.88f || coverAt(x, y) == Tree || coverAt(x, y) == Water || edge(Road, x, y) < 1.4f || edge(Rail, x, y) < 6) continue;
                    put(k, x, y, 0.75f + 0.25f * unit32(h * 7), unit32(h * 13) * 6.28f, uint8_t(h >> 24));
                }
            }
            if (l.cls == uint8_t(RoadClass::Highway) || l.flags & (kBridge | kTunnel) || (l.cls == uint8_t(RoadClass::Track) && l.town > 1)) continue;
            const int T = l.town;
            const float step = T >= 5 ? 16 : T == 4 ? 16 : T == 3 ? 12.5f : T == 2 ? 15 : style == Style::Polish || style == Style::Russian ? 22 : 25;
            for (auto n = int64_t(std::ceil(from / step)); double(n) * step < from + len; ++n) for (int side : {-1, 1}) {
                const uint32_t h = mix32(int32_t(l.id), int32_t(n * 2 + (side > 0)), 62), block = mix32(int32_t(l.id), int32_t(n / 6 * 2 + (side > 0)), 63);
                const float r0 = unit32(h), r1 = unit32(h * 1103515245u + 12345u), r2 = unit32(h * 69069u + 7u);
                const auto s = float(double(n) * step - from);
                ThingKind k = Cottage;
                float set = 0, scale = 1;                       // from the road's edge to the house front
                if (T >= 5) k = Tenement, set = 2.5f, scale = 1.0f;
                else if (T == 4) k = unit32(block) < 0.5f ? Tenement : TownHouse, set = k == Tenement ? 2.5f : 4, scale = k == Tenement ? 0.95f : 1.05f;
                else if (T == 3) k = unit32(block) < 0.12f ? Tenement : TownHouse, set = 2 + 3 * unit32(block * 5), scale = 1.0f;
                else if (T == 2) k = unit32(block) < 0.45f ? TownHouse : Cottage, set = 3 + 3 * r1, scale = 0.9f + 0.2f * r2;
                else set = 5 + 7 * r1, scale = 0.85f + 0.3f * r2;
                if ((T == 1 || T == 2) && k == Cottage) {       // one house in so many is the school, the inn, the fire station
                    const float u = unit32(mix32(int32_t(h), T, 77));
                    if (u < 0.030f) k = u < 0.010f ? School : u < 0.022f ? Inn : FireStation, scale = 1;
                }
                // Villages in the east stand gable to the street, on narrow plots.
                const bool gable = T <= 1 && k == Cottage && (style == Style::Polish || style == Style::Russian || silesia || (style == Style::German && block & 1));
                const Footprint z = footprint(k);
                const float deep = (gable ? z.x : z.y) * scale;
                const float off = float(side) * (l.width / 2 + set + deep / 2), along = s + (T <= 2 ? (r2 - 0.5f) * step * 0.4f : 0);
                const float x = x0 + ux * along - uy * off, y = y0 + uy * along + ux * off;
                if (!inside(x, y, 24) || docks(x, y) || (!cores.empty() && coreAt(cores, X + x, Y + y))) continue;
                // Is this built-up ground? The land cover knows to some 10 m; looked at only inside the tile.
                bool built = false, wood = false, crop = false;
                for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) { int q = coverAt(std::clamp(x + float(a) * 13, 0.0f, size - 1), std::clamp(y + float(b) * 13, 0.0f, size - 1)); built |= plain(q) == Built, wood |= q == Tree, crop |= q == Crop; }
                float p = T >= 4 ? 0.96f : T == 3 ? 0.88f : T == 2 ? (built ? 0.85f : 0.45f) : T == 1 ? (built ? 0.8f : l.flags & kFrontage ? 0.22f : 0.04f) : built ? 0.65f : 0.0f;
                if (T >= 2 && !built) p *= crop ? 0.35f : wood ? 0.45f : 0.75f;
                if (T <= 1 && !built && wood) p = 0;
                if (r0 > p) continue;
                float dir = turn + (side > 0 ? 0 : kPi) + (gable ? kPi / 2 : 0) + (T <= 1 ? (r1 - 0.5f) * 0.12f : 0);
                if (!build(k, x, y, dir, scale, uint8_t(h >> 24), T >= 3 ? -1.5f : 2.0f)) continue;
                const float back = float(side) * (l.width / 2 + set + deep);
                auto behind = [&](ThingKind w, float extra, float shift, float turned, float sc) {
                    const float o = back + float(side) * extra;
                    return build(w, x0 + ux * (along + shift) - uy * o, y0 + uy * (along + shift) + ux * o, dir + turned, sc, uint8_t(h >> 16), 1);
                };
                if (T >= 4 && r1 < 0.6f) behind(k == Tenement ? Tenement : TownHouse, 20, 0, kPi, 0.8f);                    // courtyards
                else if (T == 3 && r1 < 0.4f) behind(Barn, 14, 2, 0, 0.6f);
                else if (T <= 2 && k == Cottage && r1 < (T == 2 ? 0.45f : 0.75f)) {
                    behind(Barn, 14 + 6 * r2, 4 * (r2 - 0.5f), gable ? kPi / 2 : r2 < 0.5f ? kPi / 2 : 0, 0.65f + 0.35f * r2);
                    // The rest of the farm, round the yard between house and barn.
                    const uint32_t g = mix32(int32_t(h), T, 78);
                    const float hand = g & 1 ? 1.0f : -1.0f;
                    if (unit32(g * 3) < (T == 2 ? 0.25f : 0.55f)) behind(Stable, 9, hand * 9.5f, kPi / 2, 0.9f);
                    if (unit32(g * 5) < 0.6f) behind(Yard, 4.5f, 0, 0, 1);
                    if (unit32(g * 7) < 0.35f) behind(Well, 3, -hand * 6, 0, 1);
                    if (unit32(g * 11) < 0.35f) behind(Shed, 9, -hand * 7, kPi / 2, 1);
                    if (T <= 1 && unit32(g * 13) < 0.4f) behind(Rick, 29, hand * 5, 0, 1);
                }
                if (T <= 2 && unit32(block * 7) < 0.55f && l.cls != uint8_t(RoadClass::Track))          // a fence to the road, with a gate
                    for (int a = 0; a < 4; ++a) {
                        const float o = float(side) * (l.width / 2 + 1.4f), m = along + (float(a) - 1.5f) * 5, u = x0 + ux * m - uy * o, v = y0 + uy * m + ux * o;
                        if (a != int(h >> 9 & 3) && inside(u, v, 0) && !taken.at(u, v) && edge(Road, u, v) > 0.7f && edge(Rail, u, v) > 5 && edge(River, u, v) > 1.5f) put(Fence, u, v, 1, turn + (side > 0 ? 0 : kPi), uint8_t(block >> 24), int(block >> 16 & 255));
                    }
                if (T <= 2 && r2 < 0.6f)                        // a few fruit trees in the garden
                    for (int a = 0; a < 6; ++a) {
                        const uint32_t g = mix32(int32_t(h), a, 64);
                        const float o = back + float(side) * (9 + 26 * unit32(g)), m = along + (unit32(g * 17) - 0.5f) * step, u = x0 + ux * m - uy * o, v = y0 + uy * m + ux * o;
                        if (inside(u, v, 0) && !taken.at(u, v) && edge(Road, u, v) > 3 && edge(Rail, u, v) > 7 && edge(River, u, v) > 2) put(Broadleaf, u, v, 0.33f + 0.22f * unit32(g * 5), unit32(g * 3) * 6.28f, uint8_t(g >> 24));
                    }
            }
        }
    }
    auto townAt = [&](float x, float y) { return town[size_t(std::clamp(int(y / 16), 0, 63) * 64 + std::clamp(int(x / 16), 0, 63))]; };

    // Works and warehouses on the edge of towns, then houses that stand away from any road.
    const int W = 5;
    for (int j = 0; j < W; ++j) for (int i = 0; i < W; ++i) {
        const uint32_t h = mix32(int32_t(tx * W + uint32_t(i)), int32_t(ty * W + uint32_t(j)), 65);
        const float x = (float(i) + 0.25f + 0.5f * unit32(h)) / W * size, y = (float(j) + 0.25f + 0.5f * unit32(h * 31)) / W * size;
        const int T = townAt(x, y);
        if ((T == 3 || T == 4) && unit32(h * 7) < 0.3f && coverAt(x, y) == Built) build(Factory, x, y, std::round(smooth(ox / 400 + i, oy / 400 + j, 66) * 8) * 0.39f, 0.7f + 0.3f * unit32(h * 13), uint8_t(h >> 24), 2);
    }
    const int H = 38;                                                                       // about 27 m apart
    for (int j = 0; j < H; ++j) for (int i = 0; i < H; ++i) {
        const uint32_t h = mix32(int32_t(tx * H + uint32_t(i)), int32_t(ty * H + uint32_t(j)), 50), g = mix32(int32_t(h), j, 51);
        const float x = (float(i) + 0.2f + 0.6f * unit32(h)) / H * size, y = (float(j) + 0.2f + 0.6f * unit32(g)) / H * size;
        if (coverAt(x, y) != Built || docks(x, y) || coreAt(cores, X + x, Y + y)) continue;
        const int T = townAt(x, y);
        // Round the great works the land cover's buildings are sheds and halls, not homes.
        bool plant = false;
        for (auto& w : works) plant |= std::hypot(w.x + 150 - X - x, w.y - 80 - Y - y) < 1100;
        if (plant) { if (unit32(g * 7) < 0.13f) build(Factory, x, y, smooth(ox / 900, oy / 900, 66) * 1.5f, 0.6f + 0.5f * unit32(g * 13), uint8_t(h >> 24), 4); continue; }
        if (unit32(g * 7) > (net_.count ? (T >= 4 ? 0.7f : 0.38f) : 0.72f)) continue;
        if (T == 0 && unit32(g * 11) > 0.12f && later(X + x, Y + y)) continue;             // a farm here and there
        const float turn = smooth((ox + x) / 380, (oy + y) / 380, 52) * 6.28f + (g & 1 ? kPi / 2 : 0);
        build(T >= 5 ? Tenement : T >= 3 ? TownHouse : unit32(h * 3) < 0.35f ? Barn : Cottage, x, y, turn, 0.8f + 0.25f * unit32(g * 13), uint8_t(h >> 24), 2);
    }

    // Willows and alders along the brooks.
    if (style != Style::South) for (auto& c : near) for (auto& l : c->lines) {
        if (l.kind != River || l.width > 30 || l.flags & (kCanal | kTunnel)) continue;
        double run = l.start;
        for (size_t i = 0; i + 1 < l.size(); ++i) {
            const auto x0 = float(l.xy[2 * i] - X), y0 = float(l.xy[2 * i + 1] - Y), x1 = float(l.xy[2 * i + 2] - X), y1 = float(l.xy[2 * i + 3] - Y);
            const float len = std::hypot(x1 - x0, y1 - y0);
            const double from = run;
            run += len;
            if (len < 0.5f || std::max(x0, x1) < -20 || std::max(y0, y1) < -20 || std::min(x0, x1) > size + 20 || std::min(y0, y1) > size + 20) continue;
            const float ux = (x1 - x0) / len, uy = (y1 - y0) / len;
            for (auto n = int64_t(std::ceil(from / 10)); double(n) * 10 < from + len; ++n) {
                const uint32_t h = mix32(int32_t(l.id), int32_t(n), 79);
                const float s = float(double(n) * 10 - from), off = (h & 1 ? 1.0f : -1.0f) * (l.width / 2 + 1.6f + 2 * unit32(h * 5)), x = x0 + ux * s - uy * off, y = y0 + uy * s + ux * off;
                if (!inside(x, y, 0) || smooth((ox + x) / 260, (oy + y) / 260, 80) + 0.35f * unit32(h) < 0.62f) continue;
                const int c0 = coverAt(x, y);
                if ((c0 != Crop && c0 != Grass && c0 != Wetland && c0 != Shrub) || taken.at(x, y) || edge(Road, x, y) < 2 || edge(Rail, x, y) < 7) continue;
                const bool alder = style == Style::North || style == Style::Alpine || smooth((ox + x) / 900, (oy + y) / 900, 81) < 0.5f;
                put(alder ? Alder : Willow, x, y, 0.75f + 0.35f * unit32(h * 7), unit32(h * 13) * 6.28f, uint8_t(h >> 24));
            }
        }
    }

    // Hedges and dry walls round the fields, with a tree here and there.
    const Divider divider = here.divider();
    if (divider != Divider::None) {
        const int N = divider == Divider::Hedges ? 320 : 256;
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
            const uint32_t h = mix32(int32_t(tx * uint32_t(N) + uint32_t(i)), int32_t(ty * uint32_t(N) + uint32_t(j)), 67);
            const float x = (float(i) + unit32(h)) / N * size, y = (float(j) + unit32(h * 31)) / N * size;
            const int c = coverAt(x, y);
            if (c != Crop && c != Grass) continue;
            const Field f = fieldAt(X + x, Y + y, here.layout());
            if (f.edge > (divider == Divider::Walls ? 1.0f : 1.1f) || edge(Road, x, y) < 1.5f || edge(Rail, x, y) < 5 || edge(River, x, y) < 1.5f || taken.at(x, y)) continue;
            if (smooth((ox + x) / 170, (oy + y) / 170, 68) < 0.24f) continue;               // gaps, and hedges grubbed up
            if (divider == Divider::Walls) put(Wall, x, y, 0.9f + 0.3f * unit32(h * 5), f.turn, uint8_t(h >> 24));
            else if (unit32(h * 11) < 0.045f) put(Broadleaf, x, y, 0.65f + 0.35f * unit32(h * 5), unit32(h * 3) * 6.28f, uint8_t(h >> 24));
            else put(Hedge, x, y, 0.85f + 0.35f * unit32(h * 5), f.turn, uint8_t(h >> 24));          // a piece of 5 m along the field's edge
        }
    }

    // Where there are no hedges something grows on the baulks all the same: brambles and sloes, a wild pear or cherry; much of it in some places and none for half a mile in others.
    if (divider == Divider::None && here.layout() != Layout::Huge && !here.asia()) {
        const int N = 256;
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
            const uint32_t h = mix32(int32_t(tx * uint32_t(N) + uint32_t(i)), int32_t(ty * uint32_t(N) + uint32_t(j)), 69);
            const float x = (float(i) + unit32(h)) / N * size, y = (float(j) + unit32(h * 31)) / N * size, lush = smooth((ox + x) / 150, (oy + y) / 150, 70);
            if (unit32(h * 7) > 1.5f * (lush - 0.42f)) continue;
            const int c = coverAt(x, y);
            if (c != Crop && c != Grass) continue;
            const Field f = fieldAt(X + x, Y + y, here.layout());
            if (f.edge > 0.8f || edge(Road, x, y) < 1.5f || edge(Rail, x, y) < 5 || edge(River, x, y) < 1.5f || taken.at(x, y)) continue;
            const float u = unit32(h * 11);
            put(u < 0.66f ? Thicket : u < 0.90f ? Bush : Broadleaf, x, y, u < 0.66f ? 0.45f + 0.45f * unit32(h * 5) : u < 0.90f ? 0.55f + 0.45f * unit32(h * 5) : 0.40f + 0.42f * unit32(h * 5), unit32(h * 3) * 6.28f, uint8_t(h >> 24));
        }
    }

    // Woods, and single trees elsewhere: one candidate per square of a grid.
    taken.lift();
    const int G = 136;                                                                      // about 7.5 m apart
    const float needles = float(here.conifer) / 255;
    for (int j = 0; j < G; ++j) for (int i = 0; i < G; ++i) {
        const uint32_t h = mix32(int32_t(tx * uint32_t(G) + uint32_t(i)), int32_t(ty * uint32_t(G) + uint32_t(j)), 40), g = mix32(int32_t(h), i, 41);
        const float x = (float(i) + unit32(h)) / G * size, y = (float(j) + unit32(g)) / G * size;
        const int c = coverAt(x, y);
        // Undergrowth: thickets at the edge of woods, fern and dead wood inside, reeds where the ground is wet.
        const uint32_t low = mix32(int32_t(g), i, 82);
        if (!taken.at(x, y) && edge(Road, x, y) > 1.5f && edge(Rail, x, y) > 6 && edge(River, x, y) > 0.5f) {
            const float u = unit32(low);
            auto beside = [&](float d, Cover q) { return coverAt(std::max(x - d, 0.0f), y) == q || coverAt(std::min(x + d, size - 1), y) == q || coverAt(x, std::max(y - d, 0.0f)) == q || coverAt(x, std::min(y + d, size - 1)) == q; };
            if (c == Tree && u < 0.4f) {
                const bool rim = beside(12, Crop) || beside(12, Grass) || beside(12, Shrub);
                if (rim || u < 0.09f) put(rim ? Thicket : Fern, x, y, 0.8f + 0.4f * unit32(low * 5), unit32(low * 3) * 6.28f, uint8_t(low >> 24));
            } else if ((c == Wetland && u < 0.22f) || ((c == Grass || c == Crop) && u < 0.35f && beside(9, Water))) put(Reed, x, y, 0.8f + 0.4f * unit32(low * 5), unit32(low * 3) * 6.28f, uint8_t(low >> 24));
        }
        if (c != Tree && docks(x, y)) continue;                  // no shade trees among the cranes
        const float p = c == Tree ? 0.92f : c == Shrub ? 0.30f : c == Crop ? 0.007f : c == Grass ? 0.007f : c == Built ? 0.045f : c == City ? 0.02f : c == Wetland ? 0.06f : c == Moss ? 0.01f : 0.0f;
        if (unit32(mix32(int32_t(g), j, 42)) >= p || edge(Rail, x, y) < 8 || edge(Road, x, y) < 1.8f || edge(River, x, y) < 0.8f || taken.at(x, y)) continue;
        if (c == Crop && fieldAt(X + x, Y + y, here.layout()).edge > 2) continue;           // nobody ploughs round a tree
        const double wx = ox + x, wy = oy + y;
        const float hm = float(t.height[cellAt(x, y) / kCoverN * kHeightN + cellAt(x, y) % kCoverN]) * kHeightScale + kHeightBase;
        // Stands of one kind, some hundreds of metres across; needles gain with height above the sea.
        const float stand = smooth(wx / 700, wy / 700, 43) * 0.55f + smooth(wx / 160, wy / 160, 44) * 0.25f + unit32(h * 31 + g) * 0.2f;
        const float want = std::clamp(needles + (style == Style::Alpine || (hm > 800 && !here.asia()) ? (hm - 700) / 900 : 0.0f), 0.0f, 0.97f);
        const bool needle = stand < 0.16f + 0.68f * want && ((townAt(x, y) < 2 && (cores.empty() || !coreAt(cores, X + x, Y + y))) || unit32(g * 9) < 0.12f) && (c == Tree || c == Moss || unit32(g * 3) < 0.12f);      // single trees are seldom conifers
        float s = (0.72f + 0.5f * unit32(g ^ h)) * (c == Tree ? 1.0f : c == Shrub || c == Wetland ? 0.5f : 0.75f);
        s *= std::clamp(1.35f - hm / 3200, 0.4f, 1.0f);                                      // smaller towards the tree line
        ThingKind k;
        if (needle) {
            // Pine on the sands of the north European plain and by the Mediterranean, spruce on the hills and in the north.
            const bool pine = style == Style::South || (hm < 330 && style != Style::Alpine && smooth(wx / 2300, wy / 2300, 45) < (style == Style::Polish || style == Style::German ? 0.72f : 0.45f));
            k = pine ? Pine : Spruce;
        } else if (style == Style::South && c != Tree && !here.asia()) k = Olive, s = 0.8f + 0.3f * unit32(g);
        else if (c == Shrub) k = Bush, s = 1.2f;
        else k = unit32(g * 5) < (style == Style::Russian || style == Style::North ? 0.55f : style == Style::Polish ? 0.22f : 0.08f) || c == Wetland ? Birch : Broadleaf;
        put(k, x, y, s, unit32(h * 5) * 6.28f, uint8_t(g >> 24));
    }

    // Stooks on the stubble and haycocks on the meadows: by the rule of shaders/terrain.frag, tilled() and sheaves(), so that the drawn dark spots
    // lie under them. They stand for some weeks only; the months go with each, and whoever draws them hides them at other times.
    const std::string& stem = home < regions.size() ? regions[home].stems[0] : std::string("Polish");
    const bool racks = stem == "Carpathian" || stem == "Alpine" || stem == "Nordic";
    for (int hay = here.asia() ? 2 : 0; hay < 2; ++hay) {       // in Asia the sheaves are carried to the threshing floor at once
        const float w = hay ? 11.0f : 9.0f, d = hay ? 11.0f : 13.0f;
        const auto n = int(size / 4.5f);                        // finer than the cells, so that every one is met; its middle is then worked out exactly
        std::unordered_set<uint64_t> met;
        for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
            const float x0 = (float(i) + 0.5f) / float(n) * size, y0 = (float(j) + 0.5f) / float(n) * size;
            if (coverAt(x0, y0) != (hay ? Grass : Crop)) continue;
            const Field f = fieldAt(X + x0, Y + y0, here.layout());
            const float gx = std::floor(f.across / w), gy = std::floor(f.along / d);
            const float du = (gx + 0.5f) * w - f.across, dv = (gy + 0.5f) * d - f.along, c = std::cos(f.lie), s = std::sin(f.lie);
            const float x = x0 + c * du - s * dv, y = y0 + s * du + c * dv;         // the middle of the cell
            if (x < 0 || y < 0 || x >= size || y >= size || !met.insert(uint64_t(uint32_t(int(x * 4))) << 32 | uint32_t(int(y * 4))).second) continue;
            const Field q = fieldAt(X + x, Y + y, here.layout());
            if (hay ? unit32(q.id * 911u) >= 0.33f || here.layout() == Layout::Huge : unit32(q.id) >= 0.64f) continue;
            const uint32_t h = mix32(int32_t(gx), int32_t(gy), q.id);
            if (unit32(h) < 0.25f || q.edge < 2 || coverAt(x, y) != (hay ? Grass : Crop) || edge(Road, x, y) < 2 || edge(Rail, x, y) < 4 || edge(River, x, y) < 3 || taken.at(x, y)) continue;
            const Tilth corn = tilth(q.id, style);
            const float v = corn.shift, cut = (hay ? unit32(q.id * 1933u) < 0.6f ? 6.2f : 8.6f : corn.cut) - v;
            const float gone = hay ? cut + (cut + v < 7 ? 1.2f : 0.6f) : corn.carted - v;
            const ThingKind k = !hay ? Stook : racks && unit32(q.id * 77u) < 0.8f ? Hayrack : Haycock;
            put(k, x, y, 0.9f + 0.2f * unit32(h * 5), q.lie + kPi / 2, uint8_t(h >> 24));
            kinds[k].back().region = uint8_t(std::clamp(cut * 16, 16.0f, 255.0f)), kinds[k].back().style = uint8_t(std::clamp(gone * 16, 16.0f, 255.0f));
        }
    }

    if (plots) for (int k = 0; k < kThingKinds; ++k) if (k != Monument && k != Fixture) std::erase_if(kinds[k], [&](const Thing& q) { return cleared(*plots, X + q.x / 65535.0 * size, Y + q.y / 65535.0 * size); });
    t.things.clear();
    size_t room = kThingMost;
    for (bool plants : {false, true}) for (int k = kThingKinds; k--;) if (kindInfo(ThingKind(k)).plant == plants && k != Fern && k != Reed && k != Thicket && k != Stook && k != Haycock && k != Hayrack) {     // buildings before trees, should there ever be too many
        if (kinds[k].size() > room) kinds[k].resize(room);
        room -= kinds[k].size();
    }
    for (int k : {int(Stook), int(Hayrack), int(Haycock), int(Thicket), int(Reed), int(Fern)}) { if (kinds[k].size() > room) kinds[k].resize(room); room -= kinds[k].size(); }
    for (int k = 0; k < kThingKinds; ++k) {
        t.count[k] = uint32_t(kinds[k].size());
        t.things.insert(t.things.end(), kinds[k].begin(), kinds[k].end());
    }
}

}  // namespace map
