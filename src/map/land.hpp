// The look of the country: building styles, how fields lie, hedges and walls, and the shape of single fields. The shader
// (shaders/fields.glsl) draws the same fields; the two must agree to the last bit of the hash.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace map {

enum class Style : uint8_t { German, French, Polish, South, North, British, Alpine, Russian };
enum class Layout : uint8_t { Strips, Open, Small, Huge, Paddy, Narrow };          // long strips; larger open fields; small closed ones; collective farms; plots of rice; the strips of northern China
enum class Divider : uint8_t { None, Hedges, Walls };
struct Look {
    uint8_t bits = 0, conifer = 110;
    // 128 is set where the land is farmed as Asia does it (data/world/farming_asia.tsv): then 1 | 2 are the tint, 4 only half of the blocks are paddy, 8 | 16 narrow strips, paddy
    // or small dry fields, 32 | 64 when the rice stands in water. The shader reads the same byte: shaders/terrain_land.glsl.
    bool asia() const { return bits & 128; }
    Style style() const { return !asia() ? Style(bits & 7) : (bits & 3) == 1 ? Style::South : (bits & 3) == 2 ? Style::Russian : Style::German; }
    Layout layout() const { const int k = bits >> 3 & 3; return !asia() ? Layout(k) : k == 0 ? Layout::Narrow : k == 1 ? Layout::Paddy : Layout::Small; }
    Divider divider() const { return asia() ? Divider::None : Divider(bits >> 5 & 3); }
    int water() const { return asia() ? bits >> 5 & 3 : -1; }
    float most() const { return bits & 4 ? 0.52f : 0.86f; }         // of its blocks are paddy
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
constexpr float kFields[6][5] = {{620, 16, 75, 170, 420}, {760, 45, 170, 180, 480}, {430, 55, 130, 90, 200}, {1500, 240, 620, 700, 1400}, {330, 13, 34, 26, 78}, {700, 14, 36, 130, 340}};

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

// Asia's fields: the same as riceOn() and dryOn() in shaders/fields.glsl. What stands there, how high (metres), and of rice how far it is: 0 planted, 1 closed over the water, 2 ripe.
struct Asian { enum Kind : uint8_t { Earth, Flood, Rice, Stubble, Young, Corn, Leaves } kind = Earth; float high = 0, far = 0; };
inline Asian asian(uint32_t field, uint32_t block, const Look& look, float month) {
    const float v = unit32(field * 7919u);
    const auto turn = [](float m) { return m < 1 ? m + 12 : m >= 13 ? m - 12 : m; };
    const auto rise = [](float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); };
    const int water = look.water();
    if (look.layout() == Layout::Paddy && unit32(block * 88339u) < look.most()) {
        const float m = turn(month - 1.0f * (unit32(block * 5647u) - 0.5f) - 0.45f * (v - 0.5f) - (water == 3 ? 5.0f : 0.0f));
        float flood = 5.6f, plant = 6.3f, close = 7.8f, ripe = 9.6f, cut = 10.3f;
        if (water == 1) { if (m < 6.6f) flood = 2.7f, plant = 3.4f, close = 4.7f, ripe = 6.1f, cut = 6.6f; else flood = 6.6f, plant = 7.2f, close = 8.5f, ripe = 10.3f, cut = 10.9f; }
        else if (water >= 2) flood = 6.2f, plant = 7.2f, close = 8.8f, ripe = 11.2f, cut = 12.1f;
        if (m >= flood && m < plant) return {Asian::Flood};
        if (m >= plant && m < cut) { const float far = m < close ? (m - plant) / (close - plant) : 1 + std::clamp((m - close) / (ripe - close), 0.0f, 1.0f); return {Asian::Rice, 0.16f + 0.80f * rise(0, 1, far), far}; }
        if (water == 0 && unit32(field * 6151u) < 0.42f) {
            if (m > 10.9f || m < 3) return {Asian::Young, 0.08f};
            if (m < 5.5f) return {Asian::Corn, 0.12f + 0.85f * rise(3, 4.6f, m), rise(4.6f, 5.4f, m)};
            return {};
        }
        return {water >= 2 && m > 1.5f && m < flood && unit32(field * 911u) < 0.4f ? Asian::Earth : Asian::Stubble, 0.10f};
    }
    const float u = unit32(field), m = turn(month - 0.5f * (v - 0.5f));
    if (water != 0 || look.layout() == Layout::Small) {
        if (u < 0.55f) return m >= 6.8f && m < 11 ? Asian{m < 7.4f ? Asian::Young : Asian::Corn, 1.3f * rise(6.8f, 8.8f, m) + 0.06f, rise(9.7f, 10.7f, m)} : m >= 11 || m < 2 ? Asian{Asian::Stubble, 0.12f} : Asian{};
        if (u < 0.85f) return m >= 11.2f || m < 1.6f ? Asian{Asian::Young, 0.12f} : m < 4 ? Asian{Asian::Corn, 0.3f + 0.5f * rise(1.6f, 2.6f, m), rise(2.4f, 3.4f, m)} : m < 5.5f ? Asian{Asian::Stubble, 0.10f} : Asian{};
        return {Asian::Young, 0.15f};
    }
    if (u < 0.52f) {
        if (m >= 10.4f || m < 3.2f) return {Asian::Young, 0.06f};
        if (m < 6.4f) return {Asian::Corn, 0.12f + 0.85f * rise(3.2f, 5.2f, m), rise(5.0f, 6.0f, m)};
        if (m < 6.9f) return {Asian::Stubble, 0.12f};
        if (m < 9.6f && unit32(field * 311u) < 0.6f) return {m < 7.5f ? Asian::Young : Asian::Leaves, 0.50f * rise(6.9f, 8, m)};
        return {};
    }
    if (u < 0.9f) return m >= 5 && m < 9.4f ? Asian{m < 6 ? Asian::Young : Asian::Corn, 0.08f + (unit32(field * 4211u) < 0.55f ? 2.6f : 1.1f) * rise(5.2f, 7.6f, m), rise(8.2f, 9.2f, m)} : m >= 9.4f && m < 10.8f ? Asian{Asian::Stubble, 0.14f} : Asian{};
    return m > 5.2f && m < 10.2f ? Asian{Asian::Leaves, 0.45f * rise(5.4f, 7, m)} : Asian{};
}

}  // namespace map
