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

// Sources: English Wikipedia, read on 22 December 2026, by article and number of the version. Speeds and ranges stand there unless said otherwise.
//   Rifle       Karabiner 98k, 1390401364: 760 m/s, 4,700 m with the s.S. ball; 7.92x57mm Mauser, 1390125841: 12.8 g at 760
//   Mg34        MG 34, 1387414438: 765 m/s with s.S., 4,700 m. The MG 13 fired the same: taken as equal
//   Wz30        Ciezki karabin maszynowy wz. 30, 1379701953: 845 m/s. Wz28: Rkm wz. 28, 1392446831: 853 m/s. Their ball: 7.92x57mm Mauser, as above,
//               has 9.9 g for the standard cartridge made in Poland between the wars
//   AtRifle     Wz. 35 anti-tank rifle, 1379746812: 1,275 m/s; 7.92x107mm DS, 1282173732: 14.6 g
//   Mortar      8 cm Granatwerfer 34, 1387530940: 3.5 kg, 174 m/s, 2,400 m; Brandt Mle 27/31, 1372083536: 174 m/s
//   Gun20       2 cm KwK 30, 1332475757: Panzergranatpatrone 39, 148 g at 780 m/s
//   Gun37       3.7 cm Pak 36, 1392545013: 745 m/s, 0.685 kg; Bofors 37 mm, 1367505723: 739 to 810 by model and shot. Its shell 0.70 kg: Polish Wikipedia, 37 mm armata przeciwpancerna Bofors, 81083500. One gun for both, in between
//   Gun75Short  7.5 cm KwK 37, 1390104411: 385 m/s, 6,200 m, 6.80 kg
//   Gun75       Canon de 75 modele 1897, 1374298072: 500 m/s, 11,000 m; its shells 5.4 kg (high explosive), 7.24 (shrapnel); 6.2 is ours, between them
//   Gun105      10.5 cm leFH 18, 1390853483: 470 m/s with the greatest charge, 10,675 m, 14.81 kg (high explosive)
// The articles on the leFH 18, the canon de 75, the KwK 37 and the 7.92x57 were read a second time that day for the weights, without the number of the version.
// Still from memory: the speed of the tankette's Hotchkiss, 735 m/s, and that it fired the heavy ball. Hotchkiss Mle 1914, 1379961600, has 724 m/s for the French gun.
// `drag` is ours: set so that the greatest ranges come out as above (test_physics).
const Gun guns[] = {
    /* Rifle      */ {760, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Mg34       */ {765, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Mg13       */ {765, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* Wz30       */ {845, 0.0099f, 0.00792f, 1.15f, 1, false},
    /* Wz28       */ {853, 0.0099f, 0.00792f, 1.15f, 1, false},
    /* Hotchkiss  */ {735, 0.0128f, 0.00792f, 1.05f, 1, false},
    /* AtRifle    */ {1275, 0.0146f, 0.00792f, 1.15f, 1, false},
    /* Mortar     */ {174, 3.5f, 0.081f, 0.85f, 0.38f, true},
    /* Gun20      */ {780, 0.148f, 0.020f, 1.35f, 1, false},
    /* Gun37      */ {770, 0.70f, 0.037f, 1.25f, 1, false},
    /* Gun75Short */ {385, 6.8f, 0.075f, 1.15f, 1, false},
    /* Gun75      */ {500, 6.2f, 0.075f, 1.00f, 1, false},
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
