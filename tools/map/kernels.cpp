// The map builder's inner loops, called from build.py through ctypes.
#include "../../src/map/codec.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <queue>
using namespace map;

extern "C" {

// Halve a cover grid. Each output cell keeps the two classes with the most area.
void reduce_cover(const uint8_t* p, const uint8_t* f, int n, uint8_t* op, uint8_t* of) {
    int m = n / 2;
    for (int y = 0; y < m; ++y)
        for (int x = 0; x < m; ++x) {
            int w[16] = {};
            for (int k = 0; k < 4; ++k) {
                size_t i = size_t(2 * y + (k >> 1)) * n + 2 * x + (k & 1);
                w[p[i] & 15] += 510 - f[i];
                w[p[i] >> 4] += f[i];
            }
            int a = 0;
            for (int c = 1; c < 16; ++c) if (w[c] > w[a]) a = c;
            int b = a ? 0 : 1;
            for (int c = 0; c < 16; ++c) if (c != a && w[c] > w[b]) b = c;
            size_t o = size_t(y) * m + x;
            if (!w[b]) b = a;
            op[o] = uint8_t(a | b << 4);
            of[o] = a == b ? 0 : uint8_t(std::min(255, w[b] * 510 / (w[a] + w[b])));
        }
}

// Halve a grid of corner samples: weights 1 2 1 around every even sample. (n odd or even; m samples from `off`.)
void reduce_height(const uint16_t* h, int n, int off, uint16_t* o, int m) {
    for (int y = 0; y < m; ++y)
        for (int x = 0; x < m; ++x) {
            const uint16_t* c = h + size_t(2 * y + off) * n + 2 * x + off;
            int s = 4 * c[0] + 2 * (c[-1] + c[1] + c[-n] + c[n]) + c[-n - 1] + c[-n + 1] + c[n - 1] + c[n + 1];
            o[size_t(y) * m + x] = uint16_t((s + 8) >> 4);
        }
}

// Write tiles of one level from a block. Heights start `hm` samples before the block, cover `cm` cells before.
// Tiles that are flat sea are left out. Appends to the two files and returns the number written, or -1.
int write_tiles(const char* data, const char* index, int level, int tx, int ty, int tiles,
                const uint16_t* h, int hn, int hm, const uint8_t* p, const uint8_t* f, int cn, int cm, int zl) {
    FILE* fd = fopen(data, "ab");
    FILE* fi = fopen(index, "ab");
    if (!fd || !fi) return -1;
    fseek(fd, 0, SEEK_END);
    uint64_t at = ftell(fd);
    int cells = (cn - 2 * cm) / tiles, N = cells + 2, written = 0;
    std::vector<uint16_t> th(kHeightN * kHeightN);
    std::vector<uint8_t> tp(size_t(N) * N), tf(size_t(N) * N);
    for (int j = 0; j < tiles; ++j)
        for (int i = 0; i < tiles; ++i) {
            uint16_t lo = 65535, hi = 0;
            for (int y = 0; y < kHeightN; ++y) {
                const uint16_t* s = h + size_t(hm - 1 + j * kCells + y) * hn + hm - 1 + i * kCells;
                std::memcpy(&th[size_t(y) * kHeightN], s, kHeightN * 2);
                auto [a, b] = std::minmax_element(s, s + kHeightN);
                lo = std::min(lo, *a), hi = std::max(hi, *b);
            }
            bool sea = lo == kSea && hi == kSea;
            for (int y = 0; y < N; ++y) {
                size_t s = size_t(cm - 1 + j * cells + y) * cn + cm - 1 + i * cells;
                std::memcpy(&tp[size_t(y) * N], p + s, N);
                std::memcpy(&tf[size_t(y) * N], f + s, N);
            }
            if (sea) sea = std::all_of(tp.begin(), tp.end(), [](uint8_t v) { return v == 0; });
            if (sea) continue;
            auto a = encodeHeights(th.data(), kHeightN, zl);
            auto b = encodeCover(tp.data(), tf.data(), N, zl);
            Entry e{key(level, tx + i, ty + j), at, uint32_t(a.size()), uint32_t(b.size()), lo, hi, uint16_t(N), 0};
            if (fwrite(a.data(), 1, a.size(), fd) != a.size() || fwrite(b.data(), 1, b.size(), fd) != b.size() ||
                fwrite(&e, sizeof e, 1, fi) != 1) { fclose(fd), fclose(fi); return -1; }
            at += a.size() + b.size();
            ++written;
        }
    int bad = fclose(fd) | fclose(fi);
    return bad ? -1 : written;
}

// ---- Land cover of 1939 (build.py, `history`)
static uint32_t mixed(int32_t x, int32_t y, uint32_t s) {
    uint32_t h = uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u ^ s * 0xcb1ab31fu;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u;
    return h ^ h >> 15;
}
static float smooth(double x, double y, uint32_t s) {                   // 0..1, one knot per unit, the same for every block
    double fx = std::floor(x), fy = std::floor(y);
    auto ix = int32_t(fx), iy = int32_t(fy);
    float u = float(x - fx), v = float(y - fy);
    u = u * u * (3 - 2 * u), v = v * v * (3 - 2 * v);
    auto k = [&](int i, int j) { return float(mixed(ix + i, iy + j, s) >> 8) * (1.0f / 16777216.0f); };
    float a = k(0, 0), b = k(1, 0), c = k(0, 1), d = k(1, 1);
    return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}

// c: n x n cover cells of `r` metres, south-west corner (x0, y0), changed in place. The other grids are q times coarser:
// then, now: land use in 1939 and 2019 (1 town, 2 crop, 3 pasture, 4 forest, 5 rough grass, 6 bare, 0 none);
// town: distance to the nearest town over its size in 1939, times 64; core: 1 near the middle of a place;
// keep: 1 where the woods of today stay;
// cleared: how surely loose trees on farmland are later growth, per cent; built: built-up share in 1975, per cent; peat: 1 on peat, 2 on peat drained since the war; back: what to put where houses go.
static struct { float young = 0.62f; int old = 4; bool all = false; } houses;
// For a land where the villages have grown much since: the lower `young`, the fewer of the houses outside towns and villages stay; those stay where more than `old` per cent was built up in 1975.
// And what is built up closely far from any town of then is new.
void scattered(float young, int old) { houses.young = young, houses.old = old, houses.all = true; }

void history(uint8_t* c, int n, double x0, double y0, double r, int q, const uint8_t* then, const uint8_t* now, const uint8_t* town, const uint8_t* core,
             const uint8_t* built, const uint8_t* peat, const uint8_t* back, const uint8_t* cleared, const uint8_t* keep, int64_t* tally) {
    const int m = n / q;
    auto around = [&](uint8_t kind) {                                               // share of a class now, within some 300 m
        std::vector<float> one(size_t(m) * m, 0), out(size_t(m) * m, 0);
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (c[size_t(y) * n + x] == kind) one[size_t(y / q) * m + x / q] += 1.0f / float(q * q);
        for (int y = 0; y < m; ++y) for (int x = 0; x < m; ++x) {
            float s = 0; int k = 0;
            for (int j = std::max(0, y - 2); j <= std::min(m - 1, y + 2); ++j) for (int i = std::max(0, x - 2); i <= std::min(m - 1, x + 2); ++i) s += one[size_t(j) * m + i], ++k;
            out[size_t(y) * m + x] = s / float(k);
        }
        return out;
    };
    const auto wide = around(Built), woods = around(Tree), meadow = around(Grass);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            uint8_t& v = c[size_t(y) * n + x];
            if (v == Water || v == Snow) continue;
            const double px = x0 + (x + 0.5) * r, py = y0 + (y + 0.5) * r;
            // The coarse grids are read a little to one side, so their squares do not show.
            const float n1 = smooth(px / 640, py / 640, 71), n2 = smooth(px / 640, py / 640, 72), n3 = smooth(px / 90, py / 90, 73), n4 = smooth(px / 210, py / 210, 74);
            const int i = std::clamp(int(x / q + (n1 - 0.5f) * 900 / (r * q) + (n3 - 0.5f) * 1.5f), 0, m - 1), j = std::clamp(int(y / q + (n2 - 0.5f) * 900 / (r * q) + (n4 - 0.5f) * 1.5f), 0, m - 1);
            const size_t k = size_t(y / q) * m + x / q, w = size_t(j) * m + i;
            // Nearer reading for what follows single towns: about 100 m either way.
            const size_t e = size_t(std::clamp(int(float(y) / q + (n4 - 0.5f) * 2.4f), 0, m - 1)) * m + size_t(std::clamp(int(float(x) / q + (n3 - 0.5f) * 1.6f + (n1 - 0.5f) * 1.6f), 0, m - 1));
            const float t = float(town[k]) / 64 + 0.22f * (n4 - 0.5f);
            const uint8_t was = v;
            const bool suburb = t > 0.95f && (t < 3.7f || (houses.all && wide[e] > 0.24f)) && wide[e] > 0.16f && !core[e] && float(built[e]) < 30 + 90 * (t - 0.95f);
            if (v == Built) {
                bool stays = !suburb;
                if (!suburb && !core[e] && t > 1.05f && built[e] < houses.old && n3 > houses.young) stays = false;       // some of the scattered houses are new
                if (!stays) v = back[e];
            } else if (suburb && (v == Tree || v == Grass || v == Shrub || v == Bare) && wide[e] > 0.2f && n4 > 0.16f) v = back[e];         // gardens and parks between them
            if (v != Built) {
                const uint8_t a = then[w], b = now[w];
                const bool loose = woods[e] < 0.72f && n1 * 0.55f + n4 * 0.45f < float(cleared[e]) / 100;            // strips and patches overgrown since
                // The history has the right amount in roughly the right place. Unbroken forest is the least likely to be new.
                const bool grown = b == 4 && n4 > 0.13f && !keep[k] && (woods[e] < 0.86f || smooth(px / 2600, py / 2600, 75) < 0.36f);
                if (v == Tree && a == 2 && ((loose && !keep[k]) || grown)) v = Crop;
                else if (v == Tree && (a == 3 || a == 5) && (grown || (loose && !keep[k] && n3 > 0.55f))) v = a == 3 ? Grass : Shrub;
                else if ((v == Crop || v == Grass || v == Shrub) && a == 4 && b != 4 && b && !keep[k] && n4 > 0.13f) v = Tree;
                else if ((v == Grass || v == Shrub) && a == 2 && ((b != 2 && b) || loose) && meadow[e] < 0.62f && n4 > 0.25f) v = Crop;
                if (peat[w] && v == Crop) v = Grass;
                if (peat[w] == 2 && v == Grass && n4 * 0.6f + n1 * 0.4f > 0.38f) v = Wetland;
            }
            if (v != was) ++tally[was * 16 + v];
        }
}

// The shares of wood and field of another year on a further chart (chart_past.py, `woods`): c as for history(). Per cell of the q times coarser grids: how much of the wood goes (dropped),
// how much of the fields were not tilled yet (wild), how much of what is open was wood (more), 0 to 255 of the whole; what comes instead on slopes, in the plain, and on untilled land; steep: degrees.
void past(uint8_t* c, int n, double x0, double y0, double r, int q, const uint8_t* dropped, const uint8_t* wild, const uint8_t* more, const uint8_t* hills, const uint8_t* flat, const uint8_t* open, const uint8_t* steep) {
    const int m = n / q;
    std::vector<float> one(size_t(m) * m, 0), woods(size_t(m) * m, 0);
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (c[size_t(y) * n + x] == Tree) one[size_t(y / q) * m + x / q] += 1.0f / float(q * q);
    for (int y = 0; y < m; ++y) for (int x = 0; x < m; ++x) {
        float s = 0; int k = 0;
        for (int j = std::max(0, y - 1); j <= std::min(m - 1, y + 1); ++j) for (int i = std::max(0, x - 1); i <= std::min(m - 1, x + 1); ++i) s += one[size_t(j) * m + i], ++k;
        woods[size_t(y) * m + x] = s / float(k);
    }
    // How much is water, and how much bare, round each of the coarser cells: a bridge of today over a great river, a building site in the fields.
    std::vector<float> wet(size_t(m) * m, 0), bare(size_t(m) * m, 0);
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (const uint8_t v = c[size_t(y) * n + x]; v == Water || v == Bare) (v == Water ? wet : bare)[size_t(y / q) * m + x / q] += 1.0f / float(q * q);
    auto around = [&](const std::vector<float>& g, int X, int Y) {
        float s = 0; int k = 0;
        for (int j = std::max(0, Y - 2); j <= std::min(m - 1, Y + 2); ++j) for (int i = std::max(0, X - 2); i <= std::min(m - 1, X + 2); ++i) s += g[size_t(j) * m + i], ++k;
        return s / float(k);
    };
    std::vector<float> wide(size_t(m) * m), sites(size_t(m) * m);
    for (int y = 0; y < m; ++y) for (int x = 0; x < m; ++x) wide[size_t(y) * m + x] = around(wet, x, y), sites[size_t(y) * m + x] = around(bare, x, y);
    auto normal = [](float z) { return 0.5f * std::erfc(-z * 0.70710678f); };            // of patches of three sizes added up, as a share from 0 to 1
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
        uint8_t& v = c[size_t(y) * n + x];
        const size_t near = size_t(y / q) * m + x / q;
        if (v == Built && wide[near] > 0.62f) { v = Water; continue; }
        if (v == Bare && flat[near] == Crop && sites[near] < 0.5f && wide[near] < 0.12f && steep[near] < 14) v = steep[near] < 6 ? uint8_t(Crop) : hills[near];
        if (v != Tree && v != Crop && v != Grass && v != Shrub) continue;
        const double px = x0 + (x + 0.5) * r, py = y0 + (y + 0.5) * r;
        const float a = smooth(px / 5200, py / 5200, 81), b = smooth(px / 1300, py / 1300, 82), d = smooth(px / 330, py / 330, 83), e = smooth(px / 90, py / 90, 84);
        const float z = (0.42f * a + 0.30f * b + 0.20f * d + 0.08f * e - 0.5f) / 0.112f;
        const int i = std::clamp(int(float(x) / q + (d - 0.5f) * 2.4f), 0, m - 1), j = std::clamp(int(float(y) / q + (e - 0.5f) * 2.4f), 0, m - 1);
        const size_t k = size_t(j) * m + i;
        const bool slope = steep[k] > 5 + 3 * e;
        if (v == Tree) {
            if (dropped[k] && normal(z + 1.3f * (woods[size_t(y / q) * m + x / q] - 0.75f) + (slope ? 0.6f : -0.6f)) * 255 < float(dropped[k])) v = slope ? hills[k] : flat[k];
        } else if (v == Crop) {
            if (wild[k] && normal(z) * 255 < float(wild[k])) v = open[k] != Tree || normal((0.5f * b + 0.3f * d + 0.2f * e - 0.5f) / 0.125f) * 255 < float(more[k]) ? open[k] : uint8_t(Shrub);
            if (v == Wetland && b * 0.6f + d * 0.4f > 0.55f) v = Grass;
        } else if (more[k] && normal(z) * 255 < float(more[k])) v = Tree;
        if (v == Shrub && d * 0.6f + e * 0.4f > 0.56f) v = Grass;               // never one of them alone
        else if (v == Grass && slope && dropped[k] && d * 0.5f + e * 0.5f > 0.66f) v = Shrub;
    }
}

// How a river spreads that has left its bed (chart_flood.py): h: heights, w x n cells; q: what flows in at each cell, in and out; pow: how much it keeps to the steepest way (1: spreads
// as widely as it can). Hollows are filled first, so that all runs on; then from the highest cell down each gives its water to its lower neighbours.
void sheet(float* h, double* q, int w, int n, double pow_) {
    const int dx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, dy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    using P = std::pair<float, int>;
    std::priority_queue<P, std::vector<P>, std::greater<P>> open;
    std::vector<uint8_t> seen(size_t(w) * n, 0);
    std::vector<int> order;
    order.reserve(size_t(w) * n);
    for (int y = 0; y < n; ++y) for (int x = 0; x < w; ++x) if (!x || !y || x == w - 1 || y == n - 1) open.push({h[size_t(y) * w + x], y * w + x}), seen[size_t(y) * w + x] = 1;
    while (!open.empty()) {
        const auto [z, i] = open.top();
        open.pop(), order.push_back(i);
        for (int k = 0; k < 8; ++k) {
            const int x = i % w + dx[k], y = i / w + dy[k];
            if (x < 0 || y < 0 || x >= w || y >= n || seen[size_t(y) * w + x]) continue;
            const int j = y * w + x;
            seen[size_t(j)] = 1, h[j] = std::max(h[j], z + 0.0005f), open.push({h[j], j});
        }
    }
    for (size_t o = order.size(); o-- > 0;) {
        const int i = order[o], x = i % w, y = i / w;
        if (q[i] <= 0) continue;
        double give[8], all = 0;
        for (int k = 0; k < 8; ++k) {
            const int a = x + dx[k], b = y + dy[k];
            const double fall = a < 0 || b < 0 || a >= w || b >= n ? 0 : (h[i] - h[b * w + a]) / (k & 1 ? 1.4142 : 1.0);
            all += give[k] = fall > 0 ? std::pow(fall, pow_) : 0;
        }
        if (all > 0) for (int k = 0; k < 8; ++k) if (give[k] > 0) q[(y + dy[k]) * w + x + dx[k]] += q[i] * give[k] / all;
    }
}

// Shift patches drawn on coarser cells about a little, so their steps do not show. Cells without a value stay so, and lend none.
void jitter(uint8_t* c, int n, double x0, double y0, double r) {
    int top = n, end = 0;
    for (int y = 0; y < n; ++y) if (std::any_of(c + size_t(y) * n, c + size_t(y + 1) * n, [](uint8_t v) { return v != 0; })) top = std::min(top, y), end = y + 1;
    if (top >= end) return;
    const std::vector<uint8_t> from(c, c + size_t(n) * n);
    for (int y = top; y < end; ++y) for (int x = 0; x < n; ++x) {
        uint8_t& v = c[size_t(y) * n + x];
        if (!v) continue;
        const double px = x0 + (x + 0.5) * r, py = y0 + (y + 0.5) * r;
        const int j = y + int(std::lround((smooth(px / 150, py / 150, 11) - 0.5f) * 9 + (smooth(px / 50, py / 50, 12) - 0.5f) * 4));
        const int i = x + int(std::lround((smooth(px / 150, py / 150, 13) - 0.5f) * 9 + (smooth(px / 50, py / 50, 14) - 0.5f) * 4));
        if (uint8_t m = from[size_t(std::clamp(j, 0, n - 1)) * n + std::clamp(i, 0, n - 1)]) v = m;
    }
}
// The other way round: a stored tile, heights 259 a side, then classes and shares 258 a side. 0: well.
int read_tile(const uint8_t* bytes, int heights, int cover, uint16_t* h, uint8_t* c) {
    const size_t n = size_t(map::kCells + 2) * size_t(map::kCells + 2) * 2;
    return map::decodeHeights(bytes, size_t(heights), h, map::kHeightN) && ZSTD_decompress(c, n, bytes + heights, size_t(cover)) == n ? 0 : 1;
}
}
