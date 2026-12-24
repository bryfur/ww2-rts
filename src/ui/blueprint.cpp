// Drawings of his own weapons: outlines out of their numbers, so that a longer gun is longer on the paper and a thicker plate is a thicker line. Tanks from the side and from the front, aircraft from above, ships
// from the side and from above. Nothing is reckoned here.
#include "blueprint.hpp"
#include "arsenal/arsenal.hpp"
#include "pen.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace ui {
std::string Outline::text() const {
    std::string s = "own:" + std::to_string(int(kind));
    char n[24];
    for (float x : v) std::snprintf(n, sizeof n, ":%.2f", x), s += n;
    return s;
}
Outline Outline::read(const std::string& s) {
    Outline o;
    size_t at = s.find(':');
    if (at == std::string::npos) return o;
    o.kind = Kind(std::clamp(std::atoi(s.c_str() + at + 1), 0, 2));
    for (auto& x : o.v) { at = s.find(':', at + 1); if (at == std::string::npos) break; x = float(std::atof(s.c_str() + at + 1)); }
    return o;
}
void Outline::follow(const Outline& to, float share) {
    if (kind != to.kind || share >= 1) { *this = to; return; }
    for (size_t i = 0; i < v.size(); ++i) v[i] += (to.v[i] - v[i]) * share;
}

namespace {
// A line with a small mark at each end and what it measures over it.
void measure(Pen& q, float ax, float ay, float bx, float by, const std::string& says, bool below = true) {
    q.line(ax, ay, bx, by, 0.6f);
    const float t = 3 * q.p.s / q.k;
    if (std::abs(ax - bx) > std::abs(ay - by)) q.line(ax, ay - t, ax, ay + t, 0.6f), q.line(bx, by - t, bx, by + t, 0.6f), q.p.sign(q.x0 + (ax + bx) / 2 * q.k, q.y0 - ay * q.k + (below ? 13 : -4) * q.p.s, says, 11, q.ink, Centre);
    else q.line(ax - t, ay, ax + t, ay, 0.6f), q.line(bx - t, by, bx + t, by, 0.6f), q.p.sign(q.x0 + ax * q.k + 5 * q.p.s, q.y0 - (ay + by) / 2 * q.k + 4 * q.p.s, says, 11, q.ink);
}
std::string metres(float m) { return say("%.1f m", m); }

void tankSide(Pen& q, const Outline& o) {
    const auto& v = o.v;
    const float L = v[Outline::Length], H = v[Outline::Height], b = v[Outline::Barrel], bore = std::max(0.03f, v[Outline::Calibre] / 1000), plate = std::max(1.0f, v[Outline::Front] / 1000 * q.k * 1.7f / q.w);
    const float slope = std::clamp(v[Outline::Slope], 0.0f, 1.0f), tur = std::clamp(v[Outline::Turret], 0.0f, 1.0f), belt = 0.045f + 0.05f * v[Outline::Gear];
    const float t = H * 0.40f, y = H * (0.60f + 0.04f * slope);                 // top of the tracks, and of the hull
    // Running gear: the belt, its two ends, wheels and rollers.
    const float r = t * 0.5f;
    for (float in : {0.0f, belt}) q.line(r, t - in, L - r * 1.1f, t - in), q.line(r * 0.9f, in, L - r * 1.3f, in), q.arc(r, r, r - in, 1.5708f, 4.7124f, 1, 18), q.line(L - r * 1.3f, in, L - r * 0.18f - in, t * 0.42f), q.arc(L - r * 1.1f, t - r * 0.92f, r * 0.92f - in, -0.35f, 1.5708f, 1, 14);
    const bool large = slope > 0.5f && L < 6.4f;
    const int n = large ? 5 : std::clamp(int(L / 0.80f + 0.5f), 4, 8);
    const float from = r * 2.05f, to = L - r * 2.35f, step = (to - from) / float(std::max(1, n - 1)), wr = std::min(large ? t * 0.40f : t * 0.31f, step * 0.47f);
    for (int i = 0; i < n; ++i) { const float x = from + step * float(i); q.ring(x, belt + wr, wr, 1, 24), q.ring(x, belt + wr, wr * 0.30f, 0.8f, 12); if (!large && i % 2 == 0 && i + 1 < n) q.ring(x + step, t - belt - t * 0.10f, t * 0.085f, 0.8f, 12); }
    for (float x : {r, L - r * 1.1f}) { const float ry = x < L / 2 ? r : t - r * 0.92f, rr = (x < L / 2 ? r : r * 0.92f) - belt * 1.6f; q.ring(x, ry, rr * 0.92f, 0.9f, 20), q.ring(x, ry, rr * 0.35f, 0.8f, 12); for (int i = 0; i < 6; ++i) { const float a = 1.0472f * float(i); q.line(x + rr * 0.35f * std::cos(a), ry + rr * 0.35f * std::sin(a), x + rr * 0.85f * std::cos(a), ry + rr * 0.85f * std::sin(a), 0.6f); } }
    // The hull: its front plate is as thick as what he has ordered.
    const float nose = L - r * 0.35f, brow = L * (0.80f - 0.10f * slope), low = t * 0.55f;
    q.shape({{L * 0.02f, t}, {L * (0.03f + 0.03f * slope), y}, {brow - 0.02f, y}}, false);
    if (slope > 0.5f) q.line(brow, y, nose, t * 1.02f, plate), q.line(nose, t * 1.02f, nose - r * 0.7f, low, std::max(1.0f, plate * 0.8f));
    else q.line(brow, y, brow + 0.05f, t * 1.18f, plate), q.line(brow + 0.05f, t * 1.18f, nose, t * 1.02f, std::max(1.0f, plate * 0.5f)), q.line(nose, t * 1.02f, nose - r * 0.5f, low, plate);
    q.fill(L * 0.05f, t, brow, y, 0.09f), q.line(L * 0.06f, y - H * 0.05f, L * 0.24f, y - H * 0.05f, 0.7f);         // deck over the engine
    for (int i = 0; i < 4; ++i) q.line(L * (0.07f + 0.04f * float(i)), y - H * 0.05f, L * (0.09f + 0.04f * float(i)), y, 0.6f);
    const float cx = L * 0.50f, half = std::max(0.35f, v[Outline::Ring] / 2);
    float face, gy;                                            // where the gun comes out
    if (tur > 0.5f) {
        const float a = cx - half - 0.22f, e = cx + half + 0.16f, top = H - 0.12f;
        q.shape({{a, y + 0.02f}, {a + 0.10f + 0.16f * slope, top}, {e - 0.16f - 0.30f * slope, top}, {e, y + 0.02f}}, false);
        q.line(e - 0.16f - 0.30f * slope, top, e, y + 0.02f, std::max(1.0f, plate * 0.9f)), q.fill(a + 0.12f, y, e - 0.28f, top, 0.11f), q.line(cx - half, y, cx + half, y, 2.0f);
        q.shape({{cx - half * 0.62f, top}, {cx - half * 0.60f, H}, {cx - half * 0.05f, H}, {cx - half * 0.03f, top}}, false), q.line(cx - half * 0.55f, H - 0.05f, cx - half * 0.08f, H - 0.05f, 0.6f);
        face = e - 0.10f - 0.12f * slope, gy = y + (top - y) * 0.50f;
    } else {
        const float a = L * 0.20f, e = L * 0.70f, top = H * 0.86f;
        q.shape({{a, y}, {a + 0.12f, top}, {e - 0.12f, top}}, false), q.line(e - 0.12f, top, e + 0.14f, y, plate), q.fill(a + 0.12f, y, e - 0.10f, top, 0.11f), q.line(a + 0.35f, top, a + 0.42f, top + 0.10f), q.line(a + 0.42f, top + 0.10f, a + 0.85f, top + 0.10f), q.line(a + 0.85f, top + 0.10f, a + 0.92f, top);
        face = e + 0.02f, gy = y + (top - y) * 0.42f;
    }
    const float th = std::max(bore * 0.95f, 1.2f / q.k), m = th * 1.9f, end = face + 0.18f + b;
    q.shape({{face - 0.05f, gy + m}, {face + 0.22f, gy + m * 0.8f}, {face + 0.22f, gy - m * 0.8f}, {face - 0.05f, gy - m}});
    const float step1 = face + 0.18f + b * 0.42f;               // the barrel gets thinner once
    q.line(face + 0.20f, gy + th * 0.68f, step1, gy + th * 0.62f), q.line(face + 0.20f, gy - th * 0.68f, step1, gy - th * 0.62f), q.line(step1, gy + th * 0.62f, step1, gy - th * 0.62f, 0.8f), q.line(step1, gy + th * 0.5f, end, gy + th * 0.44f), q.line(step1, gy - th * 0.5f, end, gy - th * 0.44f);
    if (b > 3.0f && v[Outline::Calibre] > 60) q.shape({{end, gy + th * 0.85f}, {end + 0.34f, gy + th * 0.85f}, {end + 0.34f, gy - th * 0.85f}, {end, gy - th * 0.85f}}), q.line(end + 0.12f, gy + th * 0.85f, end + 0.12f, gy - th * 0.85f, 0.8f); else q.line(end, gy + th * 0.5f, end, gy - th * 0.5f);
}
float muzzle(const Outline& o) {                                // how far the gun stands out before the hull's nose
    const auto& v = o.v;
    const float L = v[Outline::Length], tur = v[Outline::Turret], face = tur > 0.5f ? L * 0.50f + std::max(0.35f, v[Outline::Ring] / 2) + 0.06f : L * 0.72f;
    return std::max(0.0f, face + 0.18f + v[Outline::Barrel] + (v[Outline::Barrel] > 3 && v[Outline::Calibre] > 60 ? 0.34f : 0) - L);
}
void tankFront(Pen& q, const Outline& o, float at) {
    const auto& v = o.v;
    const float W = v[Outline::Width], H = v[Outline::Height], t = H * 0.40f, tw = W * (0.135f + 0.045f * v[Outline::Gear]), y = H * 0.61f, slope = std::clamp(v[Outline::Slope], 0.0f, 1.0f), c = at + W / 2;
    const float shade = 0.07f + std::min(0.30f, v[Outline::Front] / 420);
    for (float x : {at, at + W - tw}) { q.shape({{x, 0.02f}, {x, t}, {x + tw, t}, {x + tw, 0.02f}}); for (int i = 1; i < 6; ++i) q.line(x, t * float(i) / 6, x + tw, t * float(i) / 6, 0.6f); }
    q.shape({{at + tw, t * 0.52f}, {at + tw, t}, {at + W - tw, t}, {at + W - tw, t * 0.52f}}, false), q.line(at + tw, t * 0.52f, at + W - tw, t * 0.52f), q.fill(at + tw, t * 0.52f, at + W - tw, t, shade);
    const float in = W * (0.05f + 0.10f * slope);
    q.shape({{at + W * 0.02f, t}, {at + in, y}, {at + W - in, y}, {at + W * 0.98f, t}}, false), q.fill(at + in, t, at + W - in, y, shade);
    q.shape({{at + W * 0.60f, t + (y - t) * 0.35f}, {at + W * 0.60f, t + (y - t) * 0.72f}, {at + W * 0.80f, t + (y - t) * 0.72f}, {at + W * 0.80f, t + (y - t) * 0.35f}}, true, 0.8f), q.ring(at + W * 0.24f, t + (y - t) * 0.52f, W * 0.035f, 0.8f, 14);
    const float bore = std::max(0.03f, v[Outline::Calibre] / 1000);
    if (v[Outline::Turret] > 0.5f) {
        const float half = std::min(W * 0.46f, std::max(0.35f, v[Outline::Ring] / 2) + 0.14f), top = H - 0.12f, gy = y + (top - y) * 0.5f;
        q.shape({{c - half, y}, {c - half + 0.10f + 0.12f * slope, top}, {c + half - 0.10f - 0.12f * slope, top}, {c + half, y}}, false), q.fill(c - half + 0.1f, y, c + half - 0.1f, top, shade);
        q.shape({{c - half * 0.45f, top}, {c - half * 0.42f, H}, {c + half * 0.12f, H}, {c + half * 0.15f, top}}, false), q.shape({{c - 0.32f, gy + 0.17f}, {c + 0.32f, gy + 0.17f}, {c + 0.32f, gy - 0.17f}, {c - 0.32f, gy - 0.17f}}, true, 1.2f), q.ring(c, gy, bore * 0.85f, 1.3f, 18), q.ring(c, gy, bore * 0.5f, 1, 14);
    } else {
        const float top = H * 0.86f, gy = y + (top - y) * 0.42f, gx = c + W * 0.06f;
        q.shape({{at + W * 0.12f, y}, {at + W * 0.18f, top}, {at + W * 0.82f, top}, {at + W * 0.88f, y}}, false), q.fill(at + W * 0.18f, y, at + W * 0.82f, top, shade), q.shape({{gx - 0.30f, gy + 0.18f}, {gx + 0.30f, gy + 0.18f}, {gx + 0.34f, gy - 0.18f}, {gx - 0.34f, gy - 0.18f}}, true, 1.2f), q.ring(gx, gy, bore * 0.85f, 1.3f, 18), q.ring(gx, gy, bore * 0.5f, 1, 14);
    }
}
// ---- Aircraft, from above, the nose up ------------------------------------------------------------------------
void planeAbove(Pen& q, const Outline& o) {
    const auto& v = o.v;
    const float S = v[Outline::Span], L = v[Outline::Body], c = S / 2, area = v[Outline::Wing], engines = std::round(v[Outline::Engines]);
    const bool single = engines < 1.5f || std::abs(engines - 3) < 0.5f;
    const float f = std::max(0.42f, L * (S > 14 ? 0.055f : 0.052f)), chord = area / S, root = chord * 1.35f, tip = chord * 0.60f, y = L * (single ? 0.60f : 0.58f), power = std::max(300.0f, v[Outline::Power]);
    const float cowl = 0.24f + 0.00020f * power;                // a stronger engine has a deeper cowling
    q.shape({{c - (single ? cowl : f), L * 0.88f}, {c - f, L * 0.66f}, {c - f, L * 0.45f}, {c - f * 0.35f, L * 0.05f}, {c, 0}, {c + f * 0.35f, L * 0.05f}, {c + f, L * 0.45f}, {c + f, L * 0.66f}, {c + (single ? cowl : f), L * 0.88f}, {c + f * 0.35f, L * (single ? 0.97f : 0.99f)}, {c - f * 0.35f, L * (single ? 0.97f : 0.99f)}});
    for (float m : {-1.0f, 1.0f}) {
        q.shape({{c + m * f, y + root * 0.55f}, {c + m * S * 0.46f, y + tip * 0.55f}, {c + m * S * 0.5f, y + tip * 0.15f}, {c + m * S * 0.5f, y - tip * 0.25f}, {c + m * S * 0.45f, y - tip * 0.55f}, {c + m * f, y - root * 0.45f}}, false);
        q.line(c + m * S * 0.28f, y - root * 0.30f, c + m * S * 0.46f, y - tip * 0.28f, 0.6f), q.line(c + m * f * 1.4f, y - root * 0.28f, c + m * S * 0.26f, y - root * 0.24f, 0.6f);
        q.shape({{c + m * f * 0.4f, L * 0.15f}, {c + m * S * 0.165f, L * 0.125f}, {c + m * S * 0.17f, L * 0.055f}, {c + m * f * 0.3f, L * 0.045f}}, false);
        // Petrol in the wings, as much as he has ordered.
        const float fuel = std::clamp(v[Outline::Tanks], 0.0f, 3.0f), w = S * (0.05f + 0.035f * std::min(fuel, 2.0f));
        const uint32_t ink = q.ink;
        q.ink = alpha(ink, 0.55f), q.shape({{c + m * (f + 0.15f), y + root * 0.22f}, {c + m * (f + 0.15f + w), y + root * 0.18f}, {c + m * (f + 0.15f + w), y - root * 0.14f}, {c + m * (f + 0.15f), y - root * 0.16f}}, true, 0.8f), q.ink = ink;
    }
    const int n = int(engines + 0.5f);
    for (int i = 0; i < n; ++i) {
        const bool mid = single && i == 0;
        const int out = single ? i - 1 : i;
        const float side = mid ? 0 : out % 2 ? 1.0f : -1.0f, x = c + side * S * (n <= 3 ? 0.165f : out < 2 ? 0.13f : 0.255f), nose = mid ? L * 0.98f : y + root * 0.95f;
        if (!mid) q.shape({{x - cowl, y - root * 0.35f}, {x - cowl, nose - 0.35f}, {x - cowl * 0.4f, nose}, {x + cowl * 0.4f, nose}, {x + cowl, nose - 0.35f}, {x + cowl, y - root * 0.35f}}, false);
        const float blade = std::min(1.75f, 1.15f + power * 0.0003f);
        q.line(x - blade, nose + 0.05f, x + blade, nose + 0.05f, 0.9f), q.ring(x, nose + 0.05f, 0.14f, 1, 10);
        for (float e : {0.35f, 0.7f}) q.line(x - cowl * 0.9f, nose - e, x + cowl * 0.9f, nose - e, 0.5f);
    }
    // Guns: barrels out of the wings and the nose, by the weight of their fire.
    const int guns = std::clamp(int(v[Outline::Guns] / 11 + 0.5f), 1, 5);
    for (int i = 0; i < guns; ++i) for (float m : {-1.0f, 1.0f}) { const float x = c + m * (i == 0 ? f * 0.45f : S * (0.16f + 0.035f * float(i))), base = i == 0 ? L * 0.86f : y + root * (0.52f - 0.10f * float(i)); q.line(x, base, x, base + (i == 0 ? L * 0.05f : 0.75f), 1.6f); }
    q.ring(c, y - root * 0.10f, f * 0.62f, 0.9f, 18), q.line(c - f * 0.5f, y - root * 0.10f, c + f * 0.5f, y - root * 0.10f, 0.6f);         // the canopy
    if (v[Outline::Armour] > 0.5f) q.line(c - f * 0.72f, y - root * 0.10f - f * 0.95f, c + f * 0.72f, y - root * 0.10f - f * 0.95f, 2.4f);
    if (v[Outline::Armour] > 1.5f) for (float m : {-1.0f, 1.0f}) q.line(c + m * f * 0.86f, y - root * 0.55f, c + m * f * 0.86f, L * 0.84f, 2.0f);
    const int bombs = std::clamp(int(v[Outline::Bombs] / (S > 14 ? 500 : 125) + 0.5f), 0, 8);
    for (int i = 0; i < bombs; ++i) { const float x = c + (float(i % 4) - (float(std::min(bombs, 4)) - 1) / 2) * f * 0.42f, by = y - root * 0.75f - 0.75f * float(i / 4); q.shape({{x - 0.09f, by}, {x - 0.09f, by + 0.4f}, {x, by + 0.55f}, {x + 0.09f, by + 0.4f}, {x + 0.09f, by}}, true, 0.8f); }
    if (v[Outline::Tanks] > 2.5f) q.shape({{c - 0.24f, y - root * 0.2f}, {c - 0.24f, y + root * 0.45f}, {c, y + root * 0.7f}, {c + 0.24f, y + root * 0.45f}, {c + 0.24f, y - root * 0.2f}, {c, y - root * 0.45f}}, true, 0.8f);       // the one to drop
    q.fill(c - f, L * 0.45f, c + f, L * 0.66f, 0.08f);
}
// ---- Ships ----------------------------------------------------------------------------------------------------
struct Turret { float x; bool up, ahead; };                     // parts of her length from the stern; above the one before it; it looks towards the bow
std::vector<Turret> turretsOf(int n) {
    static const Turret all[] = {{0.80f, false, true}, {0.17f, false, false}, {0.725f, true, true}, {0.245f, true, false}, {0.655f, false, true}, {0.32f, false, false}};
    std::vector<Turret> out;
    for (int i = 0; i < std::min(n, 6); ++i) out.push_back(all[i]);
    return out;
}
void shipSide(Pen& q, const Outline& o) {
    const auto& v = o.v;
    const float L = v[Outline::Long], bore = v[Outline::Bore] / 1000;
    const int kind = int(v[Outline::What] + 0.5f), turrets = int(v[Outline::Turrets] + 0.5f), funnels = std::max(1, int(v[Outline::Funnels] + 0.5f));
    if (kind == arsenal::Submarine) {
        const float d = std::max(4.0f, L * 0.075f), w = d * 0.55f;                  // the water stands at w
        q.shape({{0, w * 0.9f}, {L * 0.10f, w * 1.25f}, {L * 0.90f, w * 1.32f}, {L, w * 1.18f}, {L * 0.97f, w * 0.45f}, {L * 0.82f, 0}, {L * 0.15f, 0}, {L * 0.03f, w * 0.5f}}), q.fill(L * 0.10f, 0, L * 0.90f, w * 1.25f, 0.09f);
        q.shape({{L * 0.45f, w * 1.28f}, {L * 0.455f, w * 2.35f}, {L * 0.55f, w * 2.35f}, {L * 0.58f, w * 1.30f}}, false), q.line(L * 0.505f, w * 2.35f, L * 0.505f, w * 3.3f), q.line(L * 0.525f, w * 2.35f, L * 0.525f, w * 2.9f, 0.8f), q.line(L * 0.02f, w * 0.45f, L * 0.02f, w * 0.05f), q.line(L * 0.08f, w * 0.18f, L * 0.02f, w * 0.18f, 0.8f);
        if (turrets) q.line(L * 0.66f, w * 1.32f, L * 0.66f, w * 1.60f), q.line(L * 0.64f, w * 1.62f, L * 0.72f, w * 1.78f, 1.4f);
        for (int i = 0; i < std::min(6, int(v[Outline::Tubes] + 0.5f)); ++i) q.line(L * 0.90f, w * (0.40f + 0.13f * float(i)), L * 0.965f, w * (0.40f + 0.13f * float(i)), 0.8f);
        q.line(-L * 0.03f, w, L * 1.03f, w, 0.6f);
        return;
    }
    if (kind == Outline::Craft) {                               // flat, with a ramp instead of a bow
        const float d = L * 0.022f, h = L * 0.062f;
        q.line(-L * 0.03f, d, L * 1.03f, d, 0.6f);
        q.shape({{0, h * 1.15f}, {0, d * 0.4f}, {L * 0.05f, 0}, {L * 0.80f, 0}, {L * 0.96f, d * 1.1f}, {L * 0.985f, h * 1.5f}, {L * 0.90f, h * 1.12f}, {L * 0.24f, h}, {L * 0.24f, h * 1.15f}}), q.fill(L * 0.04f, 0, L * 0.88f, h, 0.09f);
        q.line(L * 0.965f, d * 1.1f, L * 0.99f, h * 1.5f, 1.8f), q.line(L * 0.86f, h * 1.12f, L * 0.86f, h * 1.9f, 0.8f), q.line(L * 0.86f, h * 1.9f, L * 0.98f, h * 1.45f, 0.6f);        // the ramp and what holds it
        q.shape({{L * 0.06f, h * 1.15f}, {L * 0.06f, h * 2.1f}, {L * 0.14f, h * 2.1f}, {L * 0.15f, h * 1.15f}}, false), q.fill(L * 0.06f, h * 1.15f, L * 0.145f, h * 2.1f, 0.12f), q.line(L * 0.085f, h * 2.1f, L * 0.085f, h * 3.0f);
        q.line(L * 0.19f, h * 1.15f, L * 0.19f, h * 1.6f), q.line(L * 0.175f, h * 1.6f, L * 0.225f, h * 1.95f, 1.3f);         // one gun against aircraft
        for (float x : {0.34f, 0.52f, 0.70f}) {                 // three tanks under the hatches, their turrets above them
            q.shape({{L * x, h * 1.02f}, {L * (x + 0.01f), h * 1.42f}, {L * (x + 0.095f), h * 1.42f}, {L * (x + 0.11f), h * 1.02f}}, false, 0.8f), q.shape({{L * (x + 0.03f), h * 1.42f}, {L * (x + 0.035f), h * 1.72f}, {L * (x + 0.075f), h * 1.72f}, {L * (x + 0.08f), h * 1.42f}}, false, 0.8f), q.line(L * (x + 0.078f), h * 1.58f, L * (x + 0.125f), h * 1.62f, 0.9f);
        }
        return;
    }
    if (kind == Outline::Steamer) {
        const float d = L * 0.055f, h = L * 0.095f;
        q.line(-L * 0.03f, d, L * 1.03f, d, 0.6f);
        q.shape({{0, h * 1.12f}, {L * 0.02f, d}, {L * 0.05f, 0}, {L * 0.95f, 0}, {L * 0.975f, d}, {L, h * 1.22f}, {L * 0.90f, h * 1.18f}, {L * 0.89f, h}, {L * 0.12f, h}, {L * 0.11f, h * 1.12f}}), q.fill(L * 0.04f, 0, L * 0.96f, h, 0.09f);
        q.shape({{L * 0.41f, h}, {L * 0.41f, h * 1.75f}, {L * 0.59f, h * 1.75f}, {L * 0.59f, h}}, false), q.shape({{L * 0.52f, h * 1.75f}, {L * 0.52f, h * 2.15f}, {L * 0.58f, h * 2.15f}, {L * 0.585f, h * 1.75f}}, false), q.fill(L * 0.41f, h, L * 0.59f, h * 1.75f, 0.12f);
        for (int i = 0; i < 6; ++i) q.ring(L * (0.43f + 0.028f * float(i)), h * 1.4f, L * 0.0045f, 0.7f, 8);
        q.shape({{L * 0.455f, h * 1.75f}, {L * 0.45f, h * 2.9f}, {L * 0.495f, h * 2.9f}, {L * 0.50f, h * 1.75f}}, false), q.line(L * 0.452f, h * 2.6f, L * 0.496f, h * 2.6f, 1.6f);
        for (float x : {0.25f, 0.75f}) { q.line(L * x, h, L * x, h * 3.3f, 1.2f); for (float m : {-1.0f, 1.0f}) q.line(L * x, h * 1.25f, L * (x + m * 0.105f), h * 2.35f, 0.9f), q.line(L * x, h * 3.0f, L * (x + m * 0.105f), h * 2.35f, 0.5f); }
        for (float x : {0.42f, 0.545f}) q.shape({{L * x, h * 1.85f}, {L * (x + 0.005f), h * 1.70f}, {L * (x + 0.03f), h * 1.70f}, {L * (x + 0.035f), h * 1.85f}}, true, 0.8f);        // boats
        return;
    }
    const float free = L * (kind == arsenal::Carrier ? 0.060f : kind <= arsenal::LightCruiser ? 0.036f : 0.034f), deep = L * (kind <= arsenal::Carrier ? 0.036f : 0.030f), deck = deep + free;
    q.line(-L * 0.03f, deep, L * 1.03f, deep, 0.6f);           // the water
    if (kind == arsenal::Carrier) {
        q.shape({{L * 0.03f, deep * 1.2f}, {L * 0.05f, 0}, {L * 0.90f, 0}, {L * 0.95f, deep}, {L * 0.985f, deck * 0.92f}}, false), q.shape({{0, deck}, {L, deck}, {L * 0.985f, deck * 0.92f}, {L * 0.02f, deck * 0.92f}}, true, 1.4f), q.line(L * 0.03f, deep * 1.2f, L * 0.02f, deck * 0.92f), q.fill(L * 0.05f, 0, L * 0.94f, deck * 0.92f, 0.08f);
        for (int i = 0; i < 9; ++i) q.shape({{L * (0.12f + 0.085f * float(i)), deck * 0.62f}, {L * (0.12f + 0.085f * float(i)), deck * 0.80f}, {L * (0.165f + 0.085f * float(i)), deck * 0.80f}, {L * (0.165f + 0.085f * float(i)), deck * 0.62f}}, true, 0.6f);
        q.shape({{L * 0.50f, deck}, {L * 0.505f, deck + L * 0.052f}, {L * 0.60f, deck + L * 0.052f}, {L * 0.61f, deck}}, false), q.shape({{L * 0.525f, deck + L * 0.052f}, {L * 0.52f, deck + L * 0.085f}, {L * 0.565f, deck + L * 0.085f}, {L * 0.565f, deck + L * 0.052f}}, false), q.line(L * 0.585f, deck + L * 0.052f, L * 0.585f, deck + L * 0.12f), q.fill(L * 0.505f, deck, L * 0.60f, deck + L * 0.052f);
        const int planes = std::min(8, int(v[Outline::Deck] / 10 + 0.5f));
        for (int i = 0; i < planes; ++i) { const float x = L * (0.06f + 0.05f * float(i)); q.line(x, deck + L * 0.008f, x + L * 0.030f, deck + L * 0.012f, 1.6f), q.line(x + L * 0.022f, deck + L * 0.004f, x + L * 0.022f, deck + L * 0.022f, 0.8f); }
        for (float x : {0.10f, 0.90f}) q.line(L * x, deck * 0.90f, L * (x + (x < 0.5f ? -0.03f : 0.03f)), deck * 1.0f, 1.2f);
        return;
    }
    q.shape({{0, deck * 0.96f}, {L * 0.01f, deep}, {L * 0.05f, 0}, {L * 0.92f, 0}, {L * 0.965f, deep}, {L, deck * 1.16f}}, false), q.line(0, deck * 0.96f, L * 0.62f, deck), q.line(L * 0.62f, deck, L, deck * 1.16f), q.fill(L * 0.04f, 0, L * 0.955f, deck, 0.08f);
    const float belt = v[Outline::Belt];
    if (belt > 1) { const float h = std::max(1.0f, belt / 1000 * q.k * 3.2f / q.w); q.line(L * 0.22f, deep * 0.98f, L * 0.78f, deep * 0.98f, h); }           // the belt at the water, as thick as he has ordered
    const float base = deck, tall = L * (kind <= arsenal::LightCruiser ? 0.062f : 0.040f);
    const bool small = kind >= arsenal::Destroyer;
    q.shape({{L * 0.545f, base}, {L * 0.55f, base + tall}, {L * 0.605f, base + tall}, {L * 0.625f, base + tall * 0.45f}, {L * 0.645f, base}}, false), q.fill(L * 0.55f, base, L * 0.605f, base + tall, 0.11f), q.line(L * 0.575f, base + tall, L * 0.575f, base + tall * (small ? 2.5f : 2.0f)), q.line(L * 0.560f, base + tall * 1.55f, L * 0.590f, base + tall * 1.55f, 0.8f);
    if (!small) q.shape({{L * 0.33f, base}, {L * 0.335f, base + tall * 0.55f}, {L * 0.40f, base + tall * 0.55f}, {L * 0.41f, base}}, false), q.line(L * 0.37f, base + tall * 0.55f, L * 0.37f, base + tall * 1.7f);
    for (int i = 0; i < funnels; ++i) { const float x = L * (0.50f - 0.075f * float(i)), h = tall * (small ? 0.95f : 1.05f); q.shape({{x - L * 0.018f, base}, {x - L * 0.022f, base + h}, {x + L * 0.016f, base + h}, {x + L * 0.020f, base}}, false), q.line(x - L * 0.022f, base + h * 0.85f, x + L * 0.016f, base + h * 0.85f, 0.8f); }
    const float r = std::max(L * 0.010f, bore * 9.5f + 1.0f);
    for (auto& t : turretsOf(turrets)) {
        const float x = L * t.x, y = (t.x > 0.62f ? deck + (t.x - 0.62f) / 0.38f * deck * 0.16f : deck * (0.96f + 0.04f * t.x / 0.62f)) + (t.up ? r * 0.95f : 0), f = t.ahead ? 1.0f : -1.0f, h = r * 0.75f;
        if (t.up) q.line(x - r * 0.8f, y - r * 0.95f, x - r * 0.8f, y), q.line(x + r * 0.8f, y - r * 0.95f, x + r * 0.8f, y);
        q.shape({{x - f * r, y}, {x - f * r * 0.95f, y + h}, {x + f * r * 0.55f, y + h}, {x + f * r, y + h * 0.35f}, {x + f * r, y}}, true, 1.2f), q.line(x + f * r * 0.8f, y + h * 0.5f, x + f * (r * 0.8f + bore * 42), y + h * 0.5f + bore * 2.5f, std::max(1.2f, bore * q.k * 1.1f / q.w));
    }
    const int flak = std::min(6, int(v[Outline::Flak] / (small ? 4 : 14) + 0.5f));
    for (int i = 0; i < flak; ++i) { const float x = L * (0.42f + 0.045f * float(i)); q.line(x, base + tall * 0.18f, x + L * 0.012f, base + tall * 0.42f, 0.9f); }
    if (small && v[Outline::Tubes] > 0) for (int i = 0; i < 1 + (v[Outline::Tubes] > 5); ++i) { const float x = L * (0.30f + 0.09f * float(i)); q.shape({{x, base + L * 0.004f}, {x, base + L * 0.012f}, {x + L * 0.055f, base + L * 0.012f}, {x + L * 0.055f, base + L * 0.004f}}, true, 0.9f); }
}
void shipPlan(Pen& q, const Outline& o, float y) {             // from above, her middle line at y
    const auto& v = o.v;
    const float L = v[Outline::Long], b = v[Outline::Beam] / 2, bore = v[Outline::Bore] / 1000;
    const int kind = int(v[Outline::What] + 0.5f);
    if (kind == Outline::Craft) {
        q.shape({{0, y - b}, {L * 0.90f, y - b}, {L * 0.985f, y - b * 0.72f}, {L * 0.985f, y + b * 0.72f}, {L * 0.90f, y + b}, {0, y + b}}), q.line(L * 0.96f, y - b * 0.74f, L * 0.96f, y + b * 0.74f, 1.6f);
        q.shape({{L * 0.27f, y - b * 0.66f}, {L * 0.88f, y - b * 0.66f}, {L * 0.88f, y + b * 0.66f}, {L * 0.27f, y + b * 0.66f}}, true, 0.8f), q.shape({{L * 0.06f, y - b * 0.4f}, {L * 0.145f, y - b * 0.4f}, {L * 0.145f, y + b * 0.4f}, {L * 0.06f, y + b * 0.4f}});
        for (float x : {0.34f, 0.52f, 0.70f}) q.shape({{L * x, y - b * 0.42f}, {L * (x + 0.11f), y - b * 0.42f}, {L * (x + 0.11f), y + b * 0.42f}, {L * x, y + b * 0.42f}}, true, 0.8f), q.ring(L * (x + 0.055f), y, b * 0.24f, 0.8f, 12), q.line(L * (x + 0.07f), y, L * (x + 0.125f), y, 0.9f);
        return;
    }
    // How broad she is, from the stern on: cut off or round behind, full amidships, pointed in front.
    auto wide = [&](float t) { return kind == arsenal::Carrier ? b * (t < 0.04f ? 0.8f : t > 0.93f ? 0.95f - (t - 0.93f) * 5 : 1.0f) : b * (t < 0.30f ? (kind == arsenal::Submarine ? 0.30f : 0.60f) + (kind == arsenal::Submarine ? 0.70f : 0.40f) * std::sin(t / 0.30f * 1.5708f) : t > 0.56f ? std::pow(std::max(0.0f, 1 - std::pow((t - 0.56f) / 0.44f, 1.9f)), 0.8f) : 1.0f); };
    const int n = 26;
    for (float m : {-1.0f, 1.0f}) for (int i = 0; i < n; ++i) { const float t0 = float(i) / float(n), t1 = float(i + 1) / float(n); q.line(L * t0, y + m * wide(t0), L * t1, y + m * wide(t1)); }
    q.line(0, y - wide(0), 0, y + wide(0));
    if (kind == arsenal::Carrier) {
        for (int i = 0; i < 12; ++i) q.line(L * (0.05f + 0.076f * float(i)), y, L * (0.085f + 0.076f * float(i)), y, 0.8f);
        q.shape({{L * 0.50f, y - b * 0.62f}, {L * 0.50f, y - b * 0.96f}, {L * 0.61f, y - b * 0.96f}, {L * 0.61f, y - b * 0.62f}}, true, 1.1f);
        for (float x : {0.18f, 0.72f}) q.shape({{L * x, y - b * 0.3f}, {L * x, y + b * 0.3f}, {L * (x + 0.05f), y + b * 0.3f}, {L * (x + 0.05f), y - b * 0.3f}}, true, 0.8f);
        return;
    }
    if (kind == Outline::Steamer) {
        for (float x : {0.15f, 0.29f, 0.64f, 0.78f}) q.shape({{L * x, y - b * 0.42f}, {L * (x + 0.075f), y - b * 0.42f}, {L * (x + 0.075f), y + b * 0.42f}, {L * x, y + b * 0.42f}}, true, 0.9f);
        q.shape({{L * 0.41f, y - b * 0.72f}, {L * 0.59f, y - b * 0.72f}, {L * 0.59f, y + b * 0.72f}, {L * 0.41f, y + b * 0.72f}}), q.ring(L * 0.475f, y, L * 0.02f, 1, 14);
        return;
    }
    if (kind == arsenal::Submarine) { q.shape({{L * 0.45f, y - b * 0.5f}, {L * 0.45f, y + b * 0.5f}, {L * 0.57f, y + b * 0.4f}, {L * 0.57f, y - b * 0.4f}}); return; }
    const float in = 0.06f;
    for (float m : {-1.0f, 1.0f}) if (v[Outline::Belt] > 1) q.line(L * 0.22f, y + m * b * (1 - in), L * 0.74f, y + m * b * (1 - in), std::max(1.0f, v[Outline::Belt] / 1000 * q.k * 1.8f / q.w));
    q.shape({{L * 0.545f, y - b * 0.42f}, {L * 0.545f, y + b * 0.42f}, {L * 0.64f, y + b * 0.28f}, {L * 0.64f, y - b * 0.28f}});
    for (int i = 0; i < std::max(1, int(v[Outline::Funnels] + 0.5f)); ++i) q.ring(L * (0.50f - 0.075f * float(i)), y, std::min(b * 0.34f, L * 0.02f), 1, 16);
    const float r = std::max(L * 0.010f, bore * 9.5f + 1.0f);
    const int guns = std::max(1, int(v[Outline::PerTurret] + 0.5f));
    for (auto& t : turretsOf(int(v[Outline::Turrets] + 0.5f))) {
        const float x = L * t.x, f = t.ahead ? 1.0f : -1.0f, w = std::min(b * 0.55f, r * (0.5f + 0.22f * float(guns)));
        q.shape({{x - f * r, y - w * 0.8f}, {x - f * r, y + w * 0.8f}, {x + f * r * 0.8f, y + w}, {x + f * r * 0.8f, y - w}}, true, 1.1f);
        for (int i = 0; i < guns; ++i) { const float o_ = guns == 1 ? 0 : w * 1.4f * (float(i) / float(guns - 1) - 0.5f); q.line(x + f * r * 0.8f, y + o_, x + f * (r * 0.8f + bore * 42), y + o_, std::max(1.0f, bore * q.k * 0.9f / q.w)); }
    }
}
}  // namespace

// sheet: on squared paper with its measures, from both sides; `was`: what it was made from, pale behind it. Else the side alone.
void Ui::blueprint(Paint& p, Rect r, const Outline& o, uint32_t ink, bool sheet, const Outline* was) {
    const float s = p.s, l = std::max(1.0f, s), W = r.x1 - r.x0, H = r.y1 - r.y0;
    if (sheet) {
        p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(ink, 0.05f));
        const float step = 14 * s;
        for (float x = r.x0 + step; x < r.x1; x += step) p.t.box(x, r.y0, x + l, r.y1, alpha(ink, 0.06f));
        for (float y = r.y0 + step; y < r.y1; y += step) p.t.box(r.x0, y, r.x1, y + l, alpha(ink, 0.06f));
        p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(ink, 0.45f));
    }
    Pen q{p};
    q.ink = ink, q.w = std::max(1.0f, (sheet ? 1.35f : 1.1f) * s);
    if (o.kind == Outline::Tank) {
        const float L = o.v[Outline::Length], h = o.v[Outline::Height], w = o.v[Outline::Width], out = muzzle(o), gap = 1.5f, whole = sheet ? L + std::max(out, 1.0f) + gap + w : L + out;
        // One scale for all of them on the great sheet, so that a small one looks small; a tank fills it, a Panzer I does not.
        q.k = sheet ? std::min((W - 90 * s) / std::max(whole, 8.8f), (H - 58 * s) / std::max(h, 2.2f)) : std::min(W * 0.94f / whole, H * 0.94f / h);
        q.x0 = r.x0 + (W - whole * q.k) / 2 - (sheet ? 10 * s : 0), q.y0 = sheet ? r.y1 - 32 * s : r.y1 - (H - h * q.k) / 2;
        if (sheet) p.t.line(r.x0 + 14 * s, q.y0, r.x1 - 14 * s, q.y0, l, alpha(ink, 0.5f));
        if (was && sheet) { Pen g = q; g.ink = alpha(ink, 0.17f), g.w = std::max(1.0f, s); tankSide(g, *was); }
        tankSide(q, o);
        if (!sheet) return;
        const float at = L + std::max(out, 1.0f) + gap;
        tankFront(q, o, at);
        Pen m = q;
        m.ink = alpha(ink, 0.85f), m.w = l;
        measure(m, 0, -9 * s / q.k, L + out, -9 * s / q.k, metres(L + out));
        measure(m, at, -9 * s / q.k, at + w, -9 * s / q.k, metres(w));
        measure(m, at + w + 9 * s / q.k, 0, at + w + 9 * s / q.k, h, metres(h));
        // What the plate is, with a line to it.
        const float fx = q.x0 + L * 0.93f * q.k, fy = q.y0 - h * 0.40f * q.k, tx = q.x0 + (L + std::max(out, 1.0f) * 0.55f + 0.3f) * q.k, ty = q.y0 - h * 0.20f * q.k;
        p.t.line(fx, fy, tx - 2 * s, ty - 4 * s, l, alpha(ink, 0.6f)), p.sign(tx, ty, say("%d mm", int(std::lround(o.v[Outline::Front]))), 12.5f, ink);
    } else if (o.kind == Outline::Plane) {
        const float S = std::max(5.0f, o.v[Outline::Span]), L = o.v[Outline::Body];
        q.k = std::min((W - (sheet ? 60 : 6) * s) / S, (H - (sheet ? 62 : 6) * s) / L);
        if (sheet) q.k = std::min(q.k, (H - 62 * s) / 8.6f);
        q.x0 = r.x0 + (W - S * q.k) / 2, q.y0 = r.y1 - (H - L * q.k) / 2 + (sheet ? 4 * s : 0);
        if (was && sheet) { Pen g = q; g.ink = alpha(ink, 0.17f), g.w = std::max(1.0f, s); planeAbove(g, *was); }
        planeAbove(q, o);
        if (!sheet) return;
        Pen m = q;
        m.ink = alpha(ink, 0.85f), m.w = l;
        measure(m, 0, -10 * s / q.k, S, -10 * s / q.k, metres(S));
    } else if (o.kind == Outline::Ship) {
        const float L = std::max(20.0f, o.v[Outline::Long]), B = o.v[Outline::Beam], up = L * 0.20f;           // she and her masts
        const bool both = sheet && H > 120 * s;
        q.k = std::min((W - (sheet ? 56 : 8) * s) / (sheet ? std::max(L * 1.06f, 60.0f) : L * 1.06f), (H - (sheet ? 44 : 6) * s) / (up + (both ? B * 1.5f + L * 0.03f : 0)));
        q.x0 = r.x0 + (W - L * q.k) / 2, q.y0 = both ? r.y1 - 22 * s - (B * 1.35f + L * 0.02f) * q.k : r.y1 - (H - up * q.k) / 2;
        if (was && sheet) { Pen g = q; g.ink = alpha(ink, 0.17f), g.w = std::max(1.0f, s); shipSide(g, *was); }
        shipSide(q, o);
        if (!both) return;
        shipPlan(q, o, -(B * 0.62f + L * 0.02f));
        Pen m = q;
        m.ink = alpha(ink, 0.85f), m.w = l;
        measure(m, 0, -(B * 1.28f + L * 0.02f), L, -(B * 1.28f + L * 0.02f), say("%.0f m", L));
    }
}
}  // namespace ui
