// The map builder's inner loops, called from build.py through ctypes.
#include "../../src/map/codec.hpp"
#include <algorithm>
#include <cstdio>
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
}
