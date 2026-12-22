#include "flight.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <vector>

namespace physics {
namespace {
using sound::Arm;
constexpr float kPull = 9.81f, kSound = 340;
constexpr size_t kArms = size_t(Arm::Count);

// Muzzle speeds, weights and calibres from memory of the usual tables, to be confirmed: 7.92 mm s.S. 12.8 g at 755 m/s, the Polish
// ball somewhat faster; wz. 35 rifle 14.6 g at 1,275; 81 mm mortar 3.5 kg at up to 174; 2 cm KwK 30 780; Pak 36 745 and Bofors 800;
// 7.5 cm KwK 37 6.8 kg at 385; 75 mm wz. 1897 6.2 kg at 530; leFH 18 14.8 kg at 200 to 470 by charge.
// `drag` is ours: set so that the greatest ranges come out as the handbooks have them (test_physics).
const Gun guns[] = {
    /* Rifle      */ {760, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Mg34       */ {755, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Mg13       */ {755, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Wz30       */ {735, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Wz28       */ {853, 0.0100f, 0.00792f, 1.15f, 1, false},
    /* Hotchkiss  */ {735, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* AtRifle    */ {1275, 0.0146f, 0.00792f, 1.15f, 1, false},
    /* Mortar     */ {174, 3.5f, 0.081f, 0.85f, 0.38f, true},
    /* Gun20      */ {780, 0.148f, 0.020f, 1.35f, 1, false},
    /* Gun37      */ {770, 0.70f, 0.037f, 1.25f, 1, false},
    /* Gun75Short */ {385, 6.8f, 0.075f, 1.15f, 1, false},
    /* Gun75      */ {530, 6.2f, 0.075f, 1.00f, 1, false},
    /* Gun105     */ {470, 14.8f, 0.105f, 0.95f, 0.43f, false},
};
static_assert(sizeof guns / sizeof *guns == kArms);

// What the air takes at a speed: small below that of sound, most just above it.
float resistance(float mach) {
    static constexpr float at[][2] = {{0, 0.15f}, {0.8f, 0.16f}, {0.95f, 0.24f}, {1.1f, 0.40f}, {1.4f, 0.38f}, {2, 0.31f}, {3, 0.25f}, {5, 0.21f}};
    size_t i = 0;
    while (i < 6 && mach > at[i + 1][0]) ++i;
    const float k = std::clamp((mach - at[i][0]) / (at[i + 1][0] - at[i][0]), 0.0f, 1.0f);
    return at[i][1] + (at[i + 1][1] - at[i][1]) * k;
}
struct Step { float x = 0, z = 0, vx, vz, t = 0; };
// Until it is down again. `path` may be null.
Step fly(const Gun& g, float speed, float up, std::vector<Step>* path) {
    const float area = 3.14159265f * g.calibre * g.calibre / 4, k = 0.5f * 1.22f * area / g.kilos * g.drag;
    Step s{0, 0, speed * std::cos(up), speed * std::sin(up)};
    const float dt = std::clamp(2 * s.vz / kPull / 160, 0.002f, 0.12f);
    if (path) path->assign(1, s);
    for (int n = 0; n < 4000; ++n) {
        auto pull = [&](float vx, float vz, float& ax, float& az) {
            const float v = std::sqrt(vx * vx + vz * vz), thin = 1 - s.z * 0.00009f, d = k * std::max(thin, 0.4f) * resistance(v / kSound) * v;
            ax = -d * vx, az = -kPull - d * vz;
        };
        float ax, az, bx, bz;
        pull(s.vx, s.vz, ax, az), pull(s.vx + ax * dt / 2, s.vz + az * dt / 2, bx, bz);
        const Step was = s;
        s.x += (s.vx + ax * dt / 2) * dt, s.z += (s.vz + az * dt / 2) * dt, s.vx += bx * dt, s.vz += bz * dt, s.t += dt;
        if (s.z <= 0 && s.vz < 0) {
            const float share = was.z / std::max(was.z - s.z, 1e-6f);
            s = {was.x + (s.x - was.x) * share, 0, was.vx + (s.vx - was.vx) * share, was.vz + (s.vz - was.vz) * share, was.t + dt * share};
            if (path) path->push_back(s);
            break;
        }
        if (path) path->push_back(s);
    }
    return s;
}

constexpr int kRanges = 40, kSteps = 33;
struct Table {
    float most = 0;
    struct Row { Flight f; std::array<Point, kSteps> p; };
    std::array<Row, kRanges> rows;                              // row i: most * ((i + 1) / kRanges)^2
};
float rangeOf(const Table& t, int i) { const float k = float(i + 1) / kRanges; return t.most * k * k; }

Table work(const Gun& g) {
    Table t;
    // The angle that carries farthest, of the full charge.
    float best = 0.6f;
    for (float a = 0.35f; a < 0.95f; a += 0.02f) if (const float x = fly(g, g.speed, a, nullptr).x; x > t.most) t.most = x, best = a;
    std::vector<Step> path;
    for (int i = 0; i < kRanges; ++i) {
        const float want = rangeOf(t, i) * (i + 1 == kRanges ? 0.999f : 1.0f);
        // The smallest charge that carries a fifth further than that: gunners spare the barrel, and shells come down steeper.
        float speed = g.speed;
        for (float c = g.least; c < 0.99f; c += (1 - g.least) / 5) if (fly(g, g.speed * c, best, nullptr).x > want * 1.2f) { speed = g.speed * c; break; }
        float lo = g.steep ? best : 0, hi = g.steep ? 1.53f : best;
        for (int k = 0; k < 24; ++k) { const float mid = (lo + hi) / 2; ((fly(g, speed, mid, nullptr).x < want) != g.steep ? lo : hi) = mid; }
        const Step end = fly(g, speed, (lo + hi) / 2, &path);
        Table::Row& r = t.rows[size_t(i)];
        r.f = {end.t, 0, std::tan((lo + hi) / 2), -end.vz / std::max(end.vx, 1.0f), std::sqrt(end.vx * end.vx + end.vz * end.vz)};
        size_t q = 0;
        for (int k = 0; k < kSteps; ++k) {
            const float when = end.t * float(k) / (kSteps - 1);
            while (q + 2 < path.size() && path[q + 1].t < when) ++q;
            const Step &a = path[q], &b = path[std::min(q + 1, path.size() - 1)];
            const float s = b.t > a.t ? std::clamp((when - a.t) / (b.t - a.t), 0.0f, 1.0f) : 0;
            r.p[size_t(k)] = {(a.x + (b.x - a.x) * s) / end.x, a.z + (b.z - a.z) * s};
        }
        r.p[0] = {0, 0}, r.p[kSteps - 1] = {1, 0};
        for (auto& p : r.p) r.f.top = std::max(r.f.top, p.up);
    }
    return t;
}
const Table& table(Arm a) {
    static std::array<Table, kArms> all;                        // each when it is first wanted: some milliseconds
    static std::array<std::once_flag, kArms> once;
    const size_t i = std::min(size_t(a), kArms - 1);
    std::call_once(once[i], [&] { all[i] = work(guns[i]); });
    return all[i];
}
struct Where { const Table* t; int i; float k, scale; };        // between rows i and i + 1; what is beyond either end is scaled
Where where(Arm a, float metres) {
    const Table& t = table(a);
    metres = std::max(metres, 1.0f);
    const float at = std::sqrt(metres / t.most) * kRanges - 1;
    if (at <= 0) return {&t, 0, 0, metres / rangeOf(t, 0)};
    if (at >= kRanges - 1) return {&t, kRanges - 2, 1, metres / t.most};
    return {&t, int(at), at - float(int(at)), 1};
}
float mixed(float a, float b, float k) { return a + (b - a) * k; }

uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
float chance(uint32_t h, uint32_t n) { return float(scramble(h ^ n * 0x9e3779b1u) >> 8) * (1.0f / 16777216.0f); }
}  // namespace

const Gun& gunOf(Arm a) { return guns[std::min(size_t(a), kArms - 1)]; }
float farthest(Arm a) { return table(a).most; }

Flight flightOf(Arm a, float metres) {
    const Where w = where(a, metres);
    const Flight &p = w.t->rows[size_t(w.i)].f, &q = w.t->rows[size_t(w.i) + 1].f;
    const bool near = w.scale < 1;                              // a shorter shot than any in the table: straight, and as fast
    return {mixed(p.seconds, q.seconds, w.k) * (near ? gunOf(a).steep ? 1 : w.scale : std::min(w.scale, 1.15f)), mixed(p.top, q.top, w.k) * (near ? w.scale * w.scale : w.scale), mixed(p.rise, q.rise, w.k), mixed(p.fall, q.fall, w.k), mixed(p.end, q.end, w.k)};
}
Point pointOf(Arm a, float metres, float u) {
    const Where w = where(a, metres);
    const float at = std::clamp(u, 0.0f, 1.0f) * (kSteps - 1), s = at - float(std::min(int(at), kSteps - 2));
    const auto j = size_t(std::min(int(at), kSteps - 2));
    const auto &p = w.t->rows[size_t(w.i)].p, &q = w.t->rows[size_t(w.i) + 1].p;
    const Point m{mixed(p[j].along, q[j].along, w.k), mixed(p[j].up, q[j].up, w.k)}, n{mixed(p[j + 1].along, q[j + 1].along, w.k), mixed(p[j + 1].up, q[j + 1].up, w.k)};
    const float high = w.scale < 1 && !gunOf(a).steep ? w.scale * w.scale : w.scale;
    return {mixed(m.along, n.along, s), mixed(m.up, n.up, s) * high};
}

Toss tossOf(uint32_t hash, float t, float ring) {
    const float way = 6.2832f * chance(hash, 81), out = 1.6f + 1.8f * chance(hash, 82), lift = 6 + 4.5f * chance(hash, 83), spin = (chance(hash, 84) - 0.5f) * 5;
    const float down = (lift + std::sqrt(lift * lift + 2 * kPull * ring)) / kPull, rest = 0.22f + 0.28f * chance(hash, 85);
    const float u = std::clamp(t / down, 0.0f, 1.0f), a = std::max(0.0f, t - down), hop = std::clamp(a / 0.45f, 0.0f, 1.0f);
    const float gone = out * (std::min(t, down) + 0.3f * hop * (2 - hop)), over = u < 1 ? 0.95f * std::sin(3.1416f * u) + rest * u * u : rest + 0.25f * std::sin(3.1416f * hop) * (1 - hop);
    const float up = u < 1 ? ring + lift * t - kPull * t * t / 2 : 0.35f * 4 * hop * (1 - hop);
    const float lean = way + 1.2f * (chance(hash, 86) - 0.5f);
    return {std::cos(way) * gone, std::sin(way) * gone, std::max(up, 0.0f) + 0.9f * std::sin(over) * u, spin * std::min(t, down), std::cos(lean) * std::sin(over), std::sin(lean) * std::sin(over)};
}

// Shallow and fast ones glance off; most of what misses digs itself in. Shares are ours.
bool glances(Arm a, float metres, uint32_t hash) {
    if (a == Arm::Mortar || a >= Arm::Gun75Short) return false; // these burst
    return flightOf(a, metres).fall < 0.09f && chance(hash, 71) < 0.22f;
}
bool bounceOf(uint32_t hash, float t, Bounce& out) {
    const float life = 0.7f + 1.3f * chance(hash, 72);
    if (t < 0 || t > life) return false;
    const float away = (chance(hash, 73) - 0.5f) * 1.5f, rise = 0.15f + 0.65f * chance(hash, 74) * chance(hash, 75), fast = 110 + 170 * chance(hash, 76);
    const float gone = fast * (1 - std::exp(-0.9f * t)) / 0.9f;  // the air is hard on what tumbles
    out = {gone * std::cos(away) * std::cos(rise), gone * std::sin(away) * std::cos(rise), std::max(0.0f, gone * std::sin(rise) - kPull * t * t / 2)};
    return true;
}
}  // namespace physics
