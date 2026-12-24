// A river inside a paved city has quays: a clean line in place of the land cover's ragged one, the ground behind it as high as a street, and a wall down to the water, laid in pieces
// (models Embankment_1 and _2). For the picture alone. Real: where the river runs and how wide it is, both to some ten metres: its line from the network, its width from the land cover, evened out
// along the line. That every bank in a city's heart has a wall is a rule of ours.
#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace map {
namespace {
constexpr double kStreet = 5.5;                                 // of the paving over the water, metres
constexpr double kReach = 110;                                  // so far from the water's edge anything changes
constexpr double kPiece = 12, kBlock = 512;                     // length of a piece of wall; the walls are laid out by squares of this side, so that every tile finds the same ones
uint16_t heightOf(double m) { return uint16_t(std::lround((m - kHeightBase) / kHeightScale)); }
}  // namespace

// How far a place is from the water's edge, on the land above 0, metres, and how high the water lies there. By squares of `g`, with a margin of kReach round the box.
struct World::Banks {
    double x0, y0, g;
    int n;
    std::vector<float> from, level;
    float at(const std::vector<float>& v, double x, double y) const {
        const double u = std::clamp((x - x0) / g, 0.0, n - 1.001), w = std::clamp((y - y0) / g, 0.0, n - 1.001);
        const int i = int(u), j = int(w);
        const auto a = float(u - i), b = float(w - j);
        const float* p = &v[size_t(j) * size_t(n) + size_t(i)];
        return (p[0] * (1 - a) + p[1] * a) * (1 - b) + (p[n] * (1 - a) + p[n + 1] * a) * b;
    }
};

// The great rivers in a square of europe.net: points every 20 m along each, how far the water reaches to the left and to the right of it there, and how high it lies.
std::shared_ptr<const std::vector<World::Bank>> World::chunkBanks(int64_t x, int64_t y) const {
    const uint64_t k = uint64_t(x) << 32 | uint64_t(uint32_t(y));
    {
        std::lock_guard lock(bankMutex_);
        if (auto it = bankCache_.find(k); it != bankCache_.end()) return it->second;
    }
    auto out = std::make_shared<std::vector<Bank>>();
    const auto c = chunk(kNetLevels[0], x, y);
    constexpr double kStep = 20;
    for (auto& l : c->lines) {
        if (l.kind != River || l.width < 25 || l.flags & kTunnel || l.size() < 2) continue;
        // Only where it passes a city's heart: the rest of the land has no quays.
        double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
        for (size_t i = 0; i < l.size(); ++i) x0 = std::min(x0, l.xy[2 * i]), x1 = std::max(x1, l.xy[2 * i]), y0 = std::min(y0, l.xy[2 * i + 1]), y1 = std::max(y1, l.xy[2 * i + 1]);
        const auto hearts = coresSeen(x0 - 300, y0 - 300, x1 + 300, y1 + 300);
        if (hearts.empty()) continue;
        std::vector<double> run{0};
        for (size_t i = 1; i < l.size(); ++i) run.push_back(run.back() + std::hypot(l.xy[2 * i] - l.xy[2 * i - 2], l.xy[2 * i + 1] - l.xy[2 * i - 1]));
        const int n = std::max(1, int(std::lround(run.back() / kStep)));
        Bank b;
        size_t at = 1;
        for (int q = 0; q <= n; ++q) {
            const double w = run.back() * q / n;
            while (at + 1 < run.size() && run[at] < w) ++at;
            const double t = std::clamp((w - run[at - 1]) / std::max(1e-6, run[at] - run[at - 1]), 0.0, 1.0);
            b.points.push_back({l.xy[2 * at - 2] + (l.xy[2 * at] - l.xy[2 * at - 2]) * t, l.xy[2 * at - 1] + (l.xy[2 * at + 1] - l.xy[2 * at - 1]) * t, 0, 0, 0});
        }
        auto& p = b.points;
        const auto N = int(p.size());
        // How wide: along the square to the line, to the last water before two squares of land.
        const float half = l.width / 2;
        std::vector<float> wide[2], high(p.size());
        for (int i = 0; i < N; ++i) {
            const auto &a = p[size_t(std::max(0, i - 2))], &z = p[size_t(std::min(N - 1, i + 2))];
            const double len = std::hypot(z.x - a.x, z.y - a.y) + 1e-9, nx = -(z.y - a.y) / len, ny = (z.x - a.x) / len;
            for (int s : {0, 1}) {
                float last = 0;
                int dry = 0;
                for (float d = 6; d < half * 2.2f + 20 && dry < 4; d += 6) { const double m = s ? -d : d; if (cover(p[size_t(i)].x + nx * m, p[size_t(i)].y + ny * m) == Water) last = d + 3, dry = 0; else ++dry; }
                wide[s].push_back(std::clamp(last, half * 0.6f, half * 1.35f));
            }
            high[size_t(i)] = height(p[size_t(i)].x, p[size_t(i)].y);
        }
        // Evened out: the middle one of what lies within 100 m, which passes over a bridge or a barge, then the mean of those.
        auto even = [&](std::vector<float>& v, int reach, double part) {
            std::vector<float> m(v.size()), few;
            for (int i = 0; i < N; ++i) {
                few.clear();
                for (int j = std::max(0, i - reach); j <= std::min(N - 1, i + reach); ++j) few.push_back(v[size_t(j)]);
                const auto q = size_t(double(few.size() - 1) * part);
                std::nth_element(few.begin(), few.begin() + long(q), few.end()), m[size_t(i)] = few[q];
            }
            for (int i = 0; i < N; ++i) {
                double sum = 0, all = 0;
                for (int j = std::max(0, i - reach); j <= std::min(N - 1, i + reach); ++j) { const double w = 1 + std::cos(3.14159265 * (j - i) / (reach + 1)); sum += w * double(m[size_t(j)]), all += w; }
                v[size_t(i)] = float(sum / all);
            }
        };
        even(wide[0], 6, 0.5), even(wide[1], 6, 0.5), even(high, 14, 0.25);
        for (int i = 0; i < N; ++i) p[size_t(i)].left = wide[0][size_t(i)], p[size_t(i)].right = wide[1][size_t(i)], p[size_t(i)].z = high[size_t(i)];
        // And the line itself, for it has corners.
        for (int round = 0; round < 3; ++round) for (int i = 1; i + 1 < N; ++i) p[size_t(i)].x = (p[size_t(i - 1)].x + 2 * p[size_t(i)].x + p[size_t(i + 1)].x) / 4, p[size_t(i)].y = (p[size_t(i - 1)].y + 2 * p[size_t(i)].y + p[size_t(i + 1)].y) / 4;
        out->push_back(std::move(b));
    }
    std::lock_guard lock(bankMutex_);
    if (bankCache_.size() > 400) bankCache_.clear();
    return bankCache_[k] = out;
}

std::unique_ptr<World::Banks> World::banks(double X, double Y, double size, double g) const {
    const auto hearts = coresSeen(X, Y, X + size, Y + size);
    if (std::none_of(hearts.begin(), hearts.end(), [](auto* c) { return c->kind <= Core::Works; })) return nullptr;
    // How much of each square of the stored cover is water, bridges taken away.
    const double cell = tileSize(leaf_) / 512, wide = kReach + 3 * cell;
    const auto i0 = int64_t(std::floor((X - wide - left) / cell)), j0 = int64_t(std::floor((Y - wide - kY0) / cell));
    const int m = int(std::ceil((size + 2 * wide) / cell)) + 2;
    std::vector<float> share(size_t(m) * size_t(m), 0.0f);
    bool any = false;
    std::shared_ptr<const Leaf> l;
    int64_t lx = INT64_MIN, ly = 0;
    for (int j = 0; j < m; ++j) for (int i = 0; i < m; ++i) {
        const double u = double(i0 + i) / 512, v = double(j0 + j) / 512;
        if (const auto a = int64_t(std::floor(u)), b = int64_t(std::floor(v)); a != lx || b != ly) lx = a, ly = b, l = leafAt(a, b);
        if (!l) continue;
        const int c = int((u - double(lx)) * l->n + 1e-6), d = int((v - double(ly)) * l->n + 1e-6);
        const size_t k = size_t(d + 1) * size_t(l->n + 2) + size_t(c + 1);
        const float second = float(l->frac[k]) / 510.0f, w = ((l->pair[k] & 15) == Water ? 1 - second : 0.0f) + ((l->pair[k] >> 4) == Water ? second : 0.0f);
        share[size_t(j) * size_t(m) + size_t(i)] = w, any |= w > 0.5f;
    }
    auto out = std::make_unique<Banks>();
    out->g = g, out->x0 = X - kReach, out->y0 = Y - kReach, out->n = int(std::ceil((size + 2 * kReach) / g)) + 1;
    const int n = out->n;
    const double side = tileSize(kNetLevels[0]);
    std::vector<float> line(size_t(n) * size_t(n), 1e6f), lineLevel(line.size(), 0.0f);
    bool rivers_ = false;
    for (auto y = int64_t(std::floor((Y - 500 - kY0) / side)); y <= int64_t(std::floor((Y + size + 500 - kY0) / side)); ++y) for (auto x = int64_t(std::floor((X - 500 - left) / side)); x <= int64_t(std::floor((X + size + 500 - left) / side)); ++x)
        for (const auto held = chunkBanks(x, y); auto& b : *held) for (size_t q = 0; q + 1 < b.points.size(); ++q) {
            const auto &a = b.points[q], &z = b.points[q + 1];
            const double far = std::max({a.left, a.right, z.left, z.right}) + kReach, dx = z.x - a.x, dy = z.y - a.y, l2 = dx * dx + dy * dy + 1e-9;
            const int u0 = std::max(0, int(std::floor((std::min(a.x, z.x) - far - out->x0) / g))), u1 = std::min(n - 1, int(std::ceil((std::max(a.x, z.x) + far - out->x0) / g)));
            const int v0 = std::max(0, int(std::floor((std::min(a.y, z.y) - far - out->y0) / g))), v1 = std::min(n - 1, int(std::ceil((std::max(a.y, z.y) + far - out->y0) / g)));
            for (int j = v0; j <= v1; ++j) for (int i = u0; i <= u1; ++i) {
                const double px = out->x0 + i * g - a.x, py = out->y0 + j * g - a.y, t = std::clamp((px * dx + py * dy) / l2, 0.0, 1.0);
                const float d = float(std::hypot(px - dx * t, py - dy * t)), w = dx * py - dy * px > 0 ? a.left + (z.left - a.left) * float(t) : a.right + (z.right - a.right) * float(t);
                float& o = line[size_t(j) * size_t(n) + size_t(i)];
                if (d - w < o) o = d - w, lineLevel[size_t(j) * size_t(n) + size_t(i)] = a.z + (z.z - a.z) * float(t);
                rivers_ = true;
            }
        }
    if (!any && !rivers_) return nullptr;
    for (auto y = int64_t(std::floor((Y - wide - kY0) / side)); y <= int64_t(std::floor((Y + size + wide - kY0) / side)); ++y) for (auto x = int64_t(std::floor((X - wide - left) / side)); x <= int64_t(std::floor((X + size + wide - left) / side)); ++x)
        for (const auto held = chunkBridges(x, y); auto& b : *held) {
            if ((b.kind != CrossingKind::RoadBridge && b.kind != CrossingKind::RailBridge) || b.length < 25) continue;
            const double ux = std::cos(b.turn), uy = std::sin(b.turn);
            for (double s = -b.length / 2; s <= b.length / 2; s += 8) for (double r = -b.width / 2 - 10; r <= b.width / 2 + 10; r += 8) {
                const double px = b.x + ux * s - uy * r, py = b.y + uy * s + ux * r;
                const auto i = int64_t(std::floor((px - left) / cell)) - i0, j = int64_t(std::floor((py - kY0) / cell)) - j0;
                if (i >= 0 && j >= 0 && i < m && j < m && spanned(px, py, ux, uy)) share[size_t(j) * size_t(m) + size_t(i)] = 1;
            }
        }
    // Smoothed by a cubic B-spline: its line of one half is the edge.
    auto soft = [&](double x, double y) {
        const double u = (x - left) / cell - 0.5 - double(i0), v = (y - kY0) / cell - 0.5 - double(j0);
        const int i = int(std::floor(u)), j = int(std::floor(v));
        auto weights = [](float f, float w[4]) { const float q = 1 - f; w[0] = q * q * q / 6, w[1] = (3 * f * f * f - 6 * f * f + 4) / 6, w[2] = (3 * q * q * q - 6 * q * q + 4) / 6, w[3] = f * f * f / 6; };
        float a[4], b[4], sum = 0;
        weights(float(u - i), a), weights(float(v - j), b);
        for (int q = 0; q < 4; ++q) for (int p = 0; p < 4; ++p) sum += a[p] * b[q] * share[size_t(std::clamp(j + q - 1, 0, m - 1)) * size_t(m) + size_t(std::clamp(i + p - 1, 0, m - 1))];
        return sum - 0.5f;
    };
    std::vector<float> f(size_t(n) * size_t(n));
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { const size_t k = size_t(j) * size_t(n) + size_t(i); f[k] = line[k] < 30 ? -0.5f : soft(out->x0 + i * g, out->y0 + j * g); }          // basins and lakes: what no river's line explains
    // Distances: exact enough beside the edge, from the slope there; further off from neighbour to neighbour.
    auto& d = out->from;
    d.assign(f.size(), 1e6f);
    bool edge = false;
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
        const size_t k = size_t(j) * size_t(n) + size_t(i);
        bool cut = false;
        for (auto [a, b] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) if (i + a >= 0 && j + b >= 0 && i + a < n && j + b < n) cut |= (f[k] > 0) != (f[size_t(j + b) * size_t(n) + size_t(i + a)] > 0);
        if (!cut) continue;
        const float e = 2, sx = (soft(out->x0 + i * g + e, out->y0 + j * g) - soft(out->x0 + i * g - e, out->y0 + j * g)) / (2 * e), sy = (soft(out->x0 + i * g, out->y0 + j * g + e) - soft(out->x0 + i * g, out->y0 + j * g - e)) / (2 * e);
        d[k] = std::min(float(g), std::fabs(f[k]) / std::max(1e-4f, std::hypot(sx, sy))), edge = true;
    }
    if (!edge) { if (!rivers_) return nullptr; out->from = std::move(line), out->level = std::move(lineLevel); return out; }
    const float step = float(g), slant = step * 1.41421f;
    auto spread = [&](std::vector<float>& to, std::vector<float>* carry) {
        for (int pass = 0; pass < 2; ++pass) for (int q = 0; q < n * n; ++q) {
            const int k = pass ? n * n - 1 - q : q, i = k % n, j = k / n, s = pass ? 1 : -1;
            for (auto [a, b, c] : {std::tuple{s, 0, step}, {0, s, step}, {s, s, slant}, {-s, s, slant}}) {
                if (i + a < 0 || j + b < 0 || i + a >= n || j + b >= n) continue;
                const size_t p = size_t(j + b) * size_t(n) + size_t(i + a);
                if (to[p] + c < to[size_t(k)]) { to[size_t(k)] = to[p] + c; if (carry) (*carry)[size_t(k)] = (*carry)[p]; }
            }
        }
    };
    spread(d, nullptr);
    for (size_t k = 0; k < d.size(); ++k) if (f[k] > 0) d[k] = -d[k];
    // The water's height: from its middle, where no bank has crept into it, carried to both sides.
    std::vector<float> far(f.size(), 1e6f);
    out->level.assign(f.size(), 0.0f);
    float deepest = 0;
    for (float v : d) deepest = std::min(deepest, v);
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) if (const size_t k = size_t(j) * size_t(n) + size_t(i); d[k] < std::max(-22.0f, deepest * 0.7f)) far[k] = 0, out->level[k] = height(out->x0 + i * g, out->y0 + j * g);
    spread(far, &out->level);
    for (size_t k = 0; k < d.size(); ++k) if (line[k] < d[k]) d[k] = line[k], out->level[k] = lineLevel[k];
    return out;
}

// The land cover and the heights of a tile.
void World::shapeBanks(int level, double X, double Y, Tile& t) const {
    if (level < 11 || cores_.empty()) return;
    const double size = tileSize(level), c = size / kCells;
    const auto hearts = coresSeen(X - c, Y - c, X + size + c, Y + size + c);
    if (hearts.empty()) return;
    const auto b = banks(X, Y, size, std::max(4.0, c));
    if (!b) return;
    auto heart = [&](double x, double y) { const Core* k = coreAt(hearts, x, y); return k && k->kind <= Core::Works && !(fromQuay(x, y, 60) < 60); };
    for (int v = 0; v < kCoverN; ++v) for (int u = 0; u < kCoverN; ++u) {
        const double x = X + (u - 0.5) * c, y = Y + (v - 0.5) * c;
        const float d = b->at(b->from, x, y);
        if (d > 60 || !heart(x, y)) continue;
        uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
        const int was = o[0] & 15;
        if (d < 0) o[0] = Water | Water << 4, o[1] = 0;
        else if (d < 13) o[0] = Setts | Setts << 4, o[1] = 0;
        else if (was == Water || was == Bare || was == Wetland) o[0] = City | City << 4, o[1] = 0;
    }
    // The mesh has a corner every four samples: near by the ground begins to fall behind the wall, where its paving hides that, further off at the edge.
    const double fall = level >= kFinest ? 10 : 0;
    for (int j = 0; j < kHeightN; ++j) for (int i = 0; i < kHeightN; ++i) {
        const double x = X + (i - 1) * c, y = Y + (j - 1) * c, d = b->at(b->from, x, y);
        if (d > kReach - 10 || !heart(x, y)) continue;
        uint16_t& h = t.height[size_t(j) * kHeightN + size_t(i)];
        const double water = b->at(b->level, x, y), was = double(h) * kHeightScale + kHeightBase, k = std::clamp((d - 25) / 70, 0.0, 1.0);
        if (d < fall) h = heightOf(d < 0 ? water : std::min(was, water));
        else h = heightOf(std::max(was, water + kStreet + (was - water - kStreet) * k * k * (3 - 2 * k)));
    }
}

// The pieces of wall whose middles lie in the box.
std::vector<World::Piece> World::embankments(double X, double Y, double size) const {
    std::vector<Piece> out;
    for (auto by = int64_t(std::floor((Y - kY0) / kBlock)); double(by) * kBlock + kY0 < Y + size; ++by) for (auto bx = int64_t(std::floor((X - left) / kBlock)); double(bx) * kBlock + left < X + size; ++bx) {
        const double x0 = left + double(bx) * kBlock, y0 = kY0 + double(by) * kBlock, g = 8;
        const auto b = banks(x0, y0, kBlock, g);
        if (!b) continue;
        const auto hearts = coresSeen(x0, y0, x0 + kBlock, y0 + kBlock);
        // The line of the edge through squares of 8 m, as pieces from side to side of each with the water on their right; then joined end to end.
        constexpr int N = int(kBlock) / 8;
        struct End { double x, y; int next = -1; bool begun = false; };
        std::unordered_map<uint64_t, int> known;                // by the side of a square it crosses
        std::vector<End> ends;
        auto d = [&](int i, int j) { const float v = b->at(b->from, x0 + i * g, y0 + j * g); return v == 0 ? 1e-3f : v; };
        auto crossing = [&](int i, int j, bool up) {            // of the side from corner i, j to the next one in x, or in y
            const uint64_t k = uint64_t(up) << 40 | uint64_t(uint32_t(i)) << 20 | uint32_t(j);
            if (auto it = known.find(k); it != known.end()) return it->second;
            const float p = d(i, j), q = d(i + !up, j + up), s = p / (p - q);
            ends.push_back({x0 + (i + (up ? 0 : s)) * g, y0 + (j + (up ? s : 0)) * g});
            return known[k] = int(ends.size()) - 1;
        };
        for (int j = 0; j < N; ++j) for (int i = 0; i < N; ++i) {
            // Round the square anticlockwise: where one goes from land into water the line leaves the land on its left.
            const float c[4] = {d(i, j), d(i + 1, j), d(i + 1, j + 1), d(i, j + 1)};
            int in[2], outs[2], a = 0, z = 0;
            for (int k = 0; k < 4; ++k) {
                const float p = c[k], q = c[(k + 1) & 3];
                if ((p > 0) == (q > 0)) continue;
                const int e = k == 0 ? crossing(i, j, false) : k == 1 ? crossing(i + 1, j, true) : k == 2 ? crossing(i, j + 1, false) : crossing(i, j, true);
                if (p > 0) in[a++] = e; else outs[z++] = e;
            }
            for (int k = 0; k < a && k < z; ++k) ends[size_t(in[k])].next = outs[k], ends[size_t(outs[k])].begun = true;
        }
        std::vector<uint8_t> done(ends.size(), 0);
        for (int ring = 0; ring < 2; ++ring) for (size_t s = 0; s < ends.size(); ++s) {
            if (done[s] || ends[s].next < 0 || (!ring && ends[s].begun)) continue;
            std::vector<double> xy, run{0};
            for (int k = int(s); k >= 0 && !done[size_t(k)]; k = ends[size_t(k)].next) {
                done[size_t(k)] = 1, xy.push_back(ends[size_t(k)].x), xy.push_back(ends[size_t(k)].y);
                if (ring && ends[size_t(k)].next == int(s)) { xy.push_back(ends[s].x), xy.push_back(ends[s].y); break; }
            }
            for (size_t k = 2; k + 1 < xy.size(); k += 2) run.push_back(run.back() + std::hypot(xy[k] - xy[k - 2], xy[k + 1] - xy[k - 1]));
            const double len = run.back();
            if (len < 6 || (ring && len < 160)) continue;       // a pond or a barge has no quays
            const int n = std::max(1, int(std::ceil(len / (kPiece * 0.97))));
            size_t at = 1;
            auto point = [&](double w, double& x, double& y) {
                while (at + 1 < run.size() && run[at] < w) ++at;
                const double q = std::clamp((w - run[at - 1]) / std::max(1e-6, run[at] - run[at - 1]), 0.0, 1.0);
                x = xy[2 * at - 2] + (xy[2 * at] - xy[2 * at - 2]) * q, y = xy[2 * at - 1] + (xy[2 * at + 1] - xy[2 * at - 1]) * q;
            };
            double px, py;
            point(0, px, py);
            for (int k = 0; k < n; ++k) {
                double qx, qy;
                point(len * (k + 1) / n, qx, qy);
                const double mx = (px + qx) / 2, my = (py + qy) / 2, L = std::hypot(qx - px, qy - py) + 1e-9, nx = (qy - py) / L, ny = -(qx - px) / L;       // towards the water, on the right of the way
                px = qx, py = qy;
                if (mx < X || my < Y || mx >= X + size || my >= Y + size) continue;
                const Core* c = coreAt(hearts, mx, my);
                if (!c || c->kind > Core::Works || fromQuay(mx, my, 60) < 60) continue;
                out.push_back({mx - nx * kPiece / 2, my - ny * kPiece / 2, float(std::atan2(nx, -ny)), float(b->at(b->level, mx, my) + kStreet), mix32(int32_t(mx - left), int32_t(my - kY0), 92)});
            }
        }
    }
    return out;
}
}  // namespace map
