// Roads, rivers, rail beds, crossings and landmarks: the file made by tools/map/net.cpp (format, reading and writing).
// It comes from OpenStreetMap and falls under the ODbL, so nothing in here goes into any other data file.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <zstd.h>

namespace map {

enum class RoadClass : uint8_t { Highway, Main, Secondary, Minor, Street, Track, Count };
enum class Surface : uint8_t { Concrete, Asphalt, Setts, Macadam, Dirt, Count };       // macadam: rolled broken stone
enum LineFlag : uint8_t { kBridge = 1, kTunnel = 2, kAvenue = 4, kFrontage = 8, kNarrow = 16, kSeasonal = 32, kCanal = 64 };
enum class CrossingKind : uint8_t {
    RoadBridge,             // a road over water
    RailBridge,             // a railway over water
    Ford,                   // a road through water
    Level,                  // road and railway at the same height
    RoadOverRail, RailOverRoad,
    Count
};
enum class SiteKind : uint8_t { Church, Mosque, Synagogue, Windmill, Watermill, Castle, Village, Town, Count };

// One line, in map metres. `z` (height above sea) is there for rail beds only; everything else lies on the ground.
struct Line {
    uint8_t kind = 0;                   // LineKind: River, Rail (its bed), Road, or Erased
    uint8_t cls = 0;                    // RoadClass for roads
    uint8_t surface = 0, flags = 0;
    uint8_t town = 0;                   // what the road runs through: 0 open country, 1 village, 2 small town, 3 town, 4 city, 5 heart of a city
    uint8_t opened = 0;                 // of motorways: the quarter, 1 for the first of 1933; 0: always there. In the file it stands in `town`
    float width = 0;                    // metres
    float start = 0;                    // metres from the start of the whole line to this piece of it
    uint32_t id = 0;                    // the same for all pieces of one line
    std::vector<double> xy;
    std::vector<float> z;
    size_t size() const { return xy.size() / 2; }
};
struct Crossing {
    double x, y;
    CrossingKind kind;
    uint8_t cls;                        // RoadClass of the road; for RailBridge 0
    float length, width;                // of the deck, metres
    float turn;                         // direction of the upper line, radians anticlockwise from east
    uint8_t opened = 0;                 // as of the motorway it belongs to; not in the file
};
struct Site { double x, y; SiteKind kind; uint32_t people; };
struct Chunk { std::vector<Line> lines; std::vector<Crossing> crossings; std::vector<Site> sites; };

struct NetHeader { char magic[8]; uint32_t count, pad; uint64_t index; };        // "WW2NET3\0"
struct NetEntry { uint64_t key, offset; uint32_t size, raw; };                    // key as in codec.hpp
static_assert(sizeof(NetEntry) == 24);
constexpr int kNetLevels[3] = {10, 7, 4};       // squares of everything; of main and secondary roads and rivers; of main roads

namespace netio {
inline void var(std::vector<uint8_t>& o, uint64_t v) { while (v > 127) o.push_back(uint8_t(v | 128)), v >>= 7; o.push_back(uint8_t(v)); }
inline void sig(std::vector<uint8_t>& o, int64_t v) { var(o, uint64_t(v) << 1 ^ uint64_t(v >> 63)); }
inline uint64_t var(const uint8_t*& p, const uint8_t* e) {
    uint64_t v = 0;
    for (int s = 0; p < e && s < 64; s += 7) { uint8_t b = *p++; v |= uint64_t(b & 127) << s; if (b < 128) break; }
    return v;
}
inline int64_t sig(const uint8_t*& p, const uint8_t* e) { uint64_t v = var(p, e); return int64_t(v >> 1) ^ -int64_t(v & 1); }
inline int64_t dm(double v) { return int64_t(v * 10 + (v < 0 ? -0.5 : 0.5)); }
}  // namespace netio

// Positions are kept in decimetres from the square's corner (x0, y0).
inline std::vector<uint8_t> encodeChunk(const Chunk& c, double x0, double y0, size_t& raw) {
    using namespace netio;
    std::vector<uint8_t> o;
    var(o, c.lines.size());
    for (auto& l : c.lines) {
        for (uint8_t b : {l.kind, l.cls, l.surface, l.flags, l.town}) o.push_back(b);
        var(o, uint64_t(dm(l.width))), var(o, uint64_t(l.start)), var(o, l.id), var(o, l.size() << 1 | !l.z.empty());
        int64_t x = 0, y = 0, z = 0;
        for (size_t i = 0; i < l.size(); ++i) {
            int64_t a = dm(l.xy[2 * i] - x0), b = dm(l.xy[2 * i + 1] - y0);
            sig(o, a - x), sig(o, b - y), x = a, y = b;
            if (!l.z.empty()) { int64_t h = dm(l.z[i]); sig(o, h - z), z = h; }
        }
    }
    var(o, c.crossings.size());
    for (auto& s : c.crossings) {
        o.push_back(uint8_t(s.kind)), o.push_back(s.cls);
        sig(o, dm(s.x - x0)), sig(o, dm(s.y - y0)), var(o, uint64_t(dm(s.length))), var(o, uint64_t(dm(s.width))), sig(o, int64_t(s.turn * 1000));
    }
    var(o, c.sites.size());
    for (auto& s : c.sites) o.push_back(uint8_t(s.kind)), sig(o, dm(s.x - x0)), sig(o, dm(s.y - y0)), var(o, s.people);
    raw = o.size();
    std::vector<uint8_t> z(ZSTD_compressBound(o.size()));
    z.resize(ZSTD_compress(z.data(), z.size(), o.data(), o.size(), 15));
    return z;
}
inline bool decodeChunk(const uint8_t* src, size_t size, size_t raw, double x0, double y0, Chunk& c) {
    using namespace netio;
    std::vector<uint8_t> b(raw);
    if (ZSTD_decompress(b.data(), raw, src, size) != raw) return false;
    const uint8_t *p = b.data(), *e = p + raw;
    auto byte = [&] { return p < e ? *p++ : uint8_t(0); };
    c.lines.resize(std::min<size_t>(var(p, e), raw));
    for (auto& l : c.lines) {
        l.kind = byte(), l.cls = byte(), l.surface = byte(), l.flags = byte(), l.town = byte();
        l.width = float(var(p, e)) / 10, l.start = float(var(p, e)), l.id = uint32_t(var(p, e));
        size_t n = var(p, e);
        bool high = n & 1;
        n = std::min(n >> 1, raw);
        l.xy.resize(2 * n), l.z.resize(high ? n : 0);
        int64_t x = 0, y = 0, z = 0;
        for (size_t i = 0; i < n; ++i) {
            x += sig(p, e), y += sig(p, e), l.xy[2 * i] = x0 + double(x) / 10, l.xy[2 * i + 1] = y0 + double(y) / 10;
            if (high) z += sig(p, e), l.z[i] = float(z) / 10;
        }
    }
    c.crossings.resize(std::min<size_t>(var(p, e), raw));
    for (auto& s : c.crossings) {
        s.kind = CrossingKind(byte()), s.cls = byte();
        s.x = x0 + double(sig(p, e)) / 10, s.y = y0 + double(sig(p, e)) / 10;
        s.length = float(var(p, e)) / 10, s.width = float(var(p, e)) / 10, s.turn = float(sig(p, e)) / 1000;
    }
    c.sites.resize(std::min<size_t>(var(p, e), raw));
    for (auto& s : c.sites) s.kind = SiteKind(byte()), s.x = x0 + double(sig(p, e)) / 10, s.y = y0 + double(sig(p, e)) / 10, s.people = uint32_t(var(p, e));
    return p == e;
}

}  // namespace map
