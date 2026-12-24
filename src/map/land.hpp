// The look of the country: building styles, how fields lie, hedges and walls, and the shape of single fields. The shader
// (shaders/fields.glsl) draws the same fields; the two must agree to the last bit of the hash.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace map {

enum class Style : uint8_t { German, French, Polish, South, North, British, Alpine, Russian };
enum class Layout : uint8_t { Strips, Open, Small, Huge };          // long strips; larger open fields; small closed ones; collective farms
enum class Divider : uint8_t { None, Hedges, Walls };
struct Look {
    uint8_t bits = 0, conifer = 110;
    Style style() const { return Style(bits & 7); }
    Layout layout() const { return Layout(bits >> 3 & 3); }
    Divider divider() const { return Divider(bits >> 5 & 3); }
};

inline uint32_t mix32(int32_t x, int32_t y, uint32_t s) {
    uint32_t h = uint32_t(x) * 0x8da6b343u ^ uint32_t(y) * 0xd8163841u ^ s * 0xcb1ab31fu;
    h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u;
    return h ^ h >> 15;
}
// The number of a place, metres: works are known by where they were built. sim::placeId() is the same, and the test of garrisons compares them.
inline uint64_t placeId(double x, double y) { return uint64_t(uint32_t(int32_t(std::lround(x)))) << 32 | uint32_t(int32_t(std::lround(y))); }
inline float unit32(uint32_t h) { return float(h >> 8) * (1.0f / 16777216.0f); }

// Sizes by layout, metres: side of a block of fields, width of a field (least, most), length (least, most). Ours.
constexpr float kFields[4][5] = {{620, 16, 75, 170, 420}, {760, 45, 170, 180, 480}, {430, 55, 130, 90, 200}, {1500, 240, 620, 700, 1400}};

// Metres to the nearest edge; direction of that edge, radians; the field's own number; place across and along its rows, and which way across is, radians; the number of its block; metres across to the middle line of the strip, 40 at most.
struct Field { float edge, turn; uint32_t id; float across, along, lie; uint32_t block; float aside; };
inline Field fieldAt(double wx, double wy, Layout layout) {
    const float* k = kFields[int(layout)];
    const int32_t C = int32_t(k[0]);
    const auto cx = int32_t(std::floor(wx / C)), cy = int32_t(std::floor(wy / C));
    const auto px = float(wx - double(cx) * C), py = float(wy - double(cy) * C);
    float best = 1e9f, next = 1e9f, rx = 0, ry = 0, nx = 0, ny = 0;
    uint32_t id = 0;
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        uint32_t h = mix32(cx + i, cy + j, 7);
        float qx = (float(i) + unit32(h) * 0.8f + 0.1f) * float(C), qy = (float(j) + unit32(h * 1664525u + 1013904223u) * 0.8f + 0.1f) * float(C);
        float x = px - qx, y = py - qy, d = std::max(std::fabs(x), std::fabs(y)) * 0.6f + std::sqrt(x * x + y * y) * 0.4f;
        if (d < best) next = best, nx = rx, ny = ry, best = d, id = h, rx = x, ry = y;
        else if (d < next) next = d, nx = x, ny = y;
    }
    const float a = unit32(id * 69069u) * 3.1416f, c = std::cos(a), s = std::sin(a), sway = unit32(id * 9973u) * 6.2832f;
    float u = c * rx + s * ry, v = -s * rx + c * ry;
    {                                                           // the borders sway by a metre or so, and the rows with them
        const float du = 0.9f * std::sin(v * 0.041f + sway) + 0.35f * std::sin(v * 0.127f + 2 * sway), dv = 0.8f * std::sin(u * 0.057f + sway) + 0.3f * std::sin(u * 0.171f + 3 * sway);
        u += du, v += dv;
    }
    const float w = unit32(id * 40503u), wide = k[1] + (k[2] - k[1]) * std::pow(w, 1.7f), len = k[3] + (k[4] - k[3]) * unit32(id * 30011u);
    const float x = u / wide, sx = std::floor(x);
    const float y = v / len + unit32(mix32(int32_t(sx), int32_t(id & 0xffff), 9)) * 0.6f, sy = std::floor(y);
    const float ex = std::min(x - sx, 1 - x + sx) * wide, ey = std::min(y - sy, 1 - y + sy) * len, eb = (next - best) * 0.5f;
    Field f;
    f.across = u, f.along = v, f.lie = a, f.block = id, f.aside = std::clamp((0.5f - (x - sx)) * wide, -40.0f, 40.0f);
    f.edge = std::min({ex, ey, eb}), f.id = mix32(int32_t(sx) + int32_t(id & 0xfff) * 64, int32_t(sy), id);
    f.turn = f.edge == ex ? a + 1.5708f : f.edge == ey ? a : std::atan2(ry - ny, rx - nx) + 1.5708f;
    return f;
}

// What grows on a field and when it is worked. The same numbers as grownOn() in shaders/fields.glsl: change both. Months as FrameData::season, 9.5 the middle of September.
enum class Crop_ : uint8_t { WinterCorn, SummerCorn, Roots, Fallow };          // rye and wheat; oats and barley; potatoes and beet; clover and grass
struct Tilth {
    Crop_ crop;
    float shift;                        // this field is so much ahead of the year, months: add it to the month before you compare
    float cut = 0, carted = 0, plough = 0;          // corn: harvest, stooks off the field, plough (winter corn is sown at once)
    float skimmed = 99;                 // the plough has gone over its stubble once, shallow
};
inline Tilth tilth(uint32_t field, Style style) {
    const float u = unit32(field), r = unit32(field * 53u), late = unit32(field * 71u);
    Tilth t{u < 0.44f ? Crop_::WinterCorn : u < 0.64f ? Crop_::SummerCorn : u < 0.86f ? Crop_::Roots : Crop_::Fallow, (style == Style::South ? 0.8f : style == Style::North ? -0.6f : 0.0f) + 0.5f * (unit32(field * 7919u) - 0.5f)};
    if (u < 0.64f) {
        t.cut = u < 0.44f ? 7.9f : 8.2f + 1.1f * r, t.plough = u < 0.44f ? 9.3f + 0.7f * late : t.cut + 0.3f + 0.6f * late;
        if (u < 0.44f && unit32(field * 311u) < 0.33f) t.skimmed = 8.3f + 0.7f * r;
        t.carted = std::min({t.cut + 0.5f + 0.9f * r, t.plough, t.skimmed});
    } else if (u < 0.86f) t.cut = 9.9f, t.plough = 10.5f;       // lifted from the end of September
    return t;
}

}  // namespace map
