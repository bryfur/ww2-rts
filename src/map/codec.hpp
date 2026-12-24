// Map file format, shared by the map builder (tools/map/kernels.cpp) and the game.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <zstd.h>

namespace map {

constexpr int kCells = 256;              // height cells along a tile's side
constexpr int kHeightN = kCells + 3;     // stored samples: corners (257) plus a border sample each side
constexpr int kLeaf = 10;                // finest stored level: 32 m heights
constexpr double kRoot = 8192000.0;      // side of level 0, metres
constexpr double kX0 = -4096000.0, kY0 = -3686400.0;   // south-west corner; y is north
constexpr double tileSize(int level) { return kRoot / double(1 << level); }

// Heights: metres = v * 0.1 - 500.
constexpr float kHeightScale = 0.1f, kHeightBase = -500.0f;
constexpr uint16_t kSea = 5000;

// Land cover. A cell holds its two main classes and how much of it is the second (255 = half).
enum Cover : uint8_t { Water, Tree, Shrub, Grass, Crop, Built, Bare, Snow, Wetland, Moss,
                       City,            // paved: streets, yards and squares of a city, and the quays of harbours. Never in the file: World::pave() makes it from the others
                       Turf,            // grass that is mown: under airfields and barracks. Never in the file, and only in tiles for drawing: src/map/plots.cpp
                       Setts,           // stone paving: squares, the ground round a palace, quays. Never in the file, and only in tiles for drawing
                       kCovers };
constexpr int plain(int cover) { return cover == City || cover == Setts ? Built : cover == Turf ? Grass : cover; }           // for those who only ask what stands there

struct Header {
    char magic[8];              // "WW2MAP1\0"
    uint32_t leaf, count;       // finest stored level, number of entries
    uint64_t index;             // file offset of the entries, sorted by key
};
struct Entry {
    uint64_t key;
    uint64_t offset;            // heights, then cover
    uint32_t heightSize, coverSize;
    uint16_t lo, hi;            // height range
    uint16_t coverN;            // cover cells along the side, border included
    uint16_t pad;
};
static_assert(sizeof(Entry) == 32);
constexpr uint64_t key(int level, uint32_t x, uint32_t y) {
    return uint64_t(level) << 48 | uint64_t(y) << 24 | x;
}

inline uint16_t predict(const uint16_t* p, int i, int x, int y, int n) {
    if (!y) return x ? p[i - 1] : 0;
    if (!x) return p[i - n];
    int a = p[i - 1], b = p[i - n], c = p[i - n - 1];
    int lo = a < b ? a : b, hi = a < b ? b : a;
    return uint16_t(c >= hi ? lo : c <= lo ? hi : a + b - c);
}

// Residuals from the median predictor, zigzagged, low bytes then high bytes, zstd.
inline std::vector<uint8_t> encodeHeights(const uint16_t* h, int n, int level) {
    std::vector<uint8_t> raw(size_t(n) * n * 2);
    for (int y = 0, i = 0; y < n; ++y)
        for (int x = 0; x < n; ++x, ++i) {
            int16_t d = int16_t(uint16_t(h[i] - predict(h, i, x, y, n)));
            uint16_t z = uint16_t((uint16_t(d) << 1) ^ uint16_t(d >> 15));
            raw[i] = uint8_t(z);
            raw[size_t(n) * n + i] = uint8_t(z >> 8);
        }
    std::vector<uint8_t> out(ZSTD_compressBound(raw.size()));
    out.resize(ZSTD_compress(out.data(), out.size(), raw.data(), raw.size(), level));
    return out;
}
inline bool decodeHeights(const uint8_t* src, size_t size, uint16_t* h, int n) {
    thread_local std::vector<uint8_t> raw;
    raw.resize(size_t(n) * n * 2);
    if (ZSTD_decompress(raw.data(), raw.size(), src, size) != raw.size()) return false;
    for (int y = 0, i = 0; y < n; ++y)
        for (int x = 0; x < n; ++x, ++i) {
            uint16_t z = uint16_t(raw[i] | raw[size_t(n) * n + i] << 8);
            h[i] = uint16_t(predict(h, i, x, y, n) + uint16_t((z >> 1) ^ uint16_t(-(z & 1))));
        }
    return true;
}
// Cover: the plane of class pairs, then the plane of fractions.
inline std::vector<uint8_t> encodeCover(const uint8_t* pairs, const uint8_t* frac, int n, int level) {
    std::vector<uint8_t> raw(size_t(n) * n * 2);
    std::memcpy(raw.data(), pairs, size_t(n) * n);
    std::memcpy(raw.data() + size_t(n) * n, frac, size_t(n) * n);
    std::vector<uint8_t> out(ZSTD_compressBound(raw.size()));
    out.resize(ZSTD_compress(out.data(), out.size(), raw.data(), raw.size(), level));
    return out;
}

}  // namespace map
