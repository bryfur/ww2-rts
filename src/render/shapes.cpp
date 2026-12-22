#include "shapes.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
using namespace map;

namespace {
enum Material { Wall1 = 1, Roof, Dark, Boards, Blank, Stone, Steel, Way, Rust, Smoke, Coal };     // wall with windows, roof, chimney, timber, wall without windows, masonry; iron, the road on a bridge, rails, smoke, heaps of coal and slag
Vec3 sub(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 cross(Vec3 u, Vec3 w) { return {u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x}; }
float dot3(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 norm(Vec3 a) { float l = std::sqrt(dot3(a, a)) + 1e-9f; return {a.x / l, a.y / l, a.z / l}; }

struct Builder {
    std::vector<ShapeVertex>& v;
    // ---- trees
    void tri(Vec3 a, Vec3 b, Vec3 c, Vec3 col, Vec3 centre, float round, float swayFrom, float height) {
        Vec3 n = norm(cross(sub(b, a), sub(c, a))), mid{(a.x + b.x + c.x) / 3, (a.y + b.y + c.y) / 3, (a.z + b.z + c.z) / 3};
        if (dot3(n, sub(mid, centre)) < 0) n = {-n.x, -n.y, -n.z};
        for (Vec3 p : {a, b, c}) {
            Vec3 o = norm(sub(p, centre));
            Vec3 q{n.x * (1 - round) + o.x * round, n.y * (1 - round) + o.y * round, n.z * (1 - round) + o.z * round};
            float shade = 0.55f + 0.45f * std::clamp(p.z / height, 0.0f, 1.0f);       // darker towards the ground
            v.push_back({p, q, {col.x * shade, col.y * shade, col.z * shade}, std::max(0.0f, p.z - swayFrom)});
        }
    }
    static float rough(int i, int j) { return unit32(mix32(i, j, 90)) - 0.5f; }
    // Drooping skirts of branches, one above the other.
    void skirt(float r, float z0, float z1, int n, Vec3 c, float height, int seed) {
        for (int i = 0; i < n; ++i) {
            auto rim = [&](int k) { k %= n; float a = 6.28318f * (float(k) + 0.35f * rough(k, seed)) / float(n), q = r * (1 + 0.28f * rough(k, seed + 1)); return Vec3{q * std::cos(a), q * std::sin(a), z0 + 0.7f * rough(k, seed + 2)}; };
            tri(rim(i), rim(i + 1), {0, 0, z1}, c, {0, 0, z0 + (z1 - z0) * 0.15f}, 0.4f, 3, height);
        }
    }
    void post(float r, float z1, int n, Vec3 c, float x = 0, float y = 0) {
        for (int i = 0; i < n; ++i) {
            float a = 6.28318f * float(i) / float(n), b = 6.28318f * float(i + 1) / float(n);
            Vec3 p{x + r * std::cos(a), y + r * std::sin(a), -0.6f}, q{x + r * std::cos(b), y + r * std::sin(b), -0.6f}, s{x + 0.7f * (p.x - x), y + 0.7f * (p.y - y), z1}, t{x + 0.7f * (q.x - x), y + 0.7f * (q.y - y), z1};
            tri(p, q, s, c, {x, y, z1 / 2}, 0.3f, 99, 1), tri(q, t, s, c, {x, y, z1 / 2}, 0.3f, 99, 1);
        }
    }
    // A lumpy ball of leaves: rings of points pushed in and out.
    void crown(Vec3 at, float rx, float rz, int n, int rings, Vec3 c, float height, int seed) {
        auto point = [&](int ring, int i) {
            if (ring == 0) return Vec3{at.x, at.y, at.z - rz * 0.75f};
            if (ring == rings + 1) return Vec3{at.x, at.y, at.z + rz};
            i = (i % n + n) % n;
            float e = -0.85f + 1.75f * float(ring) / float(rings + 1), k = std::sqrt(std::max(0.05f, 1 - e * e)) * (1 + 0.34f * rough(i + ring * 16, seed));
            float a = 6.28318f * (float(i) + 0.5f * float(ring & 1)) / float(n);
            return Vec3{at.x + rx * k * std::cos(a), at.y + rx * k * std::sin(a), at.z + rz * (e + 0.2f * rough(i + ring * 16, seed + 7))};
        };
        for (int r = 0; r <= rings; ++r) for (int i = 0; i < n; ++i) {
            Vec3 a = point(r, i), b = point(r, i + 1), d = point(r + 1, r & 1 ? i + 1 : i), e = point(r + 1, r & 1 ? i : i - 1);
            float w = 1 + 0.16f * rough(i, seed + r + 20);      // leaf masses differ a little in tone
            Vec3 q{c.x * w, c.y * w, c.z * w};
            if (r > 0) tri(a, b, d, q, at, 0.72f, 3, height);
            if (r < rings) tri(a, d, e, q, at, 0.72f, 3, height);
        }
    }
    // ---- buildings
    void face(std::initializer_list<Vec3> p, int mat, Vec3 centre, bool sides = true) {        // a flat convex face; u runs level, v up
        auto* q = p.begin();
        const size_t n = p.size();
        Vec3 m = norm(cross(sub(q[1], q[0]), sub(q[2], q[0]))), mid{0, 0, 0};
        for (size_t i = 0; i < n; ++i) mid.x += q[i].x / float(n), mid.y += q[i].y / float(n), mid.z += q[i].z / float(n);
        if (dot3(m, sub(mid, centre)) < 0) m = {-m.x, -m.y, -m.z};
        Vec3 along = std::fabs(m.z) > 0.999f ? Vec3{1, 0, 0} : norm({-m.y, m.x, 0}), up = cross(m, along);
        if (up.z < 0) up = {-up.x, -up.y, -up.z};
        auto put = [&](Vec3 a) { v.push_back({a, m, {float(mat), dot3(a, along), sides ? a.z : dot3(a, up)}, -1}); };
        for (size_t i = 1; i + 1 < n; ++i) put(q[0]), put(q[i]), put(q[i + 1]);
    }
    void box(float x0, float y0, float x1, float y1, float z0, float z1, int mat, bool lid = true, int ends = 0) {
        Vec3 c{(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2};
        for (float y : {y0, y1}) face({{x0, y, z0}, {x1, y, z0}, {x1, y, z1}, {x0, y, z1}}, mat, c);
        for (float x : {x0, x1}) face({{x, y0, z0}, {x, y1, z0}, {x, y1, z1}, {x, y0, z1}}, ends ? ends : mat, c);
        if (lid) face({{x0, y0, z1}, {x1, y0, z1}, {x1, y1, z1}, {x0, y1, z1}}, Roof, c, false);
    }
    // A house with a ridge along x (hip: how far the roof is drawn in at the ends).
    void house(float w, float d, float eaves, float ridge, int wall, float over = 0.4f, float hip = 0, int gable = 0, float x = 0, float y = 0) {
        const float a = w / 2, b = d / 2;
        const Vec3 c{x, y, eaves * 0.6f};
        box(x - a, y - b, x + a, y + b, -1.5f, eaves, wall, false);
        const float drop = over * (ridge - eaves) / b;
        for (float s : {-1.0f, 1.0f}) {
            face({{x - a - over, y + s * (b + over), eaves - drop}, {x + a + over, y + s * (b + over), eaves - drop}, {x + a + over - hip, y, ridge}, {x - a - over + hip, y, ridge}}, Roof, c, false);
            if (hip > 0) face({{x + s * (a + over), y - b - over, eaves - drop}, {x + s * (a + over), y + b + over, eaves - drop}, {x + s * (a + over - hip), y, ridge}}, Roof, c, false);
            else face({{x + s * a, y - b, eaves}, {x + s * a, y + b, eaves}, {x + s * a, y, ridge - 0.15f}}, gable ? gable : wall, c);
        }
    }
    void drum(float x, float y, float r0, float r1, float z0, float z1, int n, int mat, bool lid) {      // a round tower, stack or tank
        for (int i = 0; i < n; ++i) {
            const float a = 6.28318f * float(i) / float(n), c = 6.28318f * float(i + 1) / float(n);
            face({{x + r0 * std::cos(a), y + r0 * std::sin(a), z0}, {x + r0 * std::cos(c), y + r0 * std::sin(c), z0}, {x + r1 * std::cos(c), y + r1 * std::sin(c), z1}, {x + r1 * std::cos(a), y + r1 * std::sin(a), z1}}, mat, {x, y, (z0 + z1) / 2});
            if (lid) face({{x + r1 * std::cos(a), y + r1 * std::sin(a), z1}, {x + r1 * std::cos(c), y + r1 * std::sin(c), z1}, {x, y, z1 + r1 * 0.12f}}, mat, {x, y, z0}, false);
        }
    }
    // Smoke: lumps that the vertex shader sends up and along with time. The material holds which lump, u and v hold its place.
    void smoke(float x, float y, float z, float r, float dark) {
        const int lumps = 9;
        for (int k = 0; k < lumps; ++k) {
            const size_t from = v.size();
            crown({0, 0, 0}, r, r, 6, 2, {1, 1, 1}, 1e-3f, 200 + k);
            for (size_t i = from; i < v.size(); ++i) {
                const Vec3 p = v[i].p;                          // the place of the stack goes into the vertex, the lump's own shape into its colour
                v[i].n = p, v[i].p = {x, y, z}, v[i].c = {100 + float(k) / lumps, dark, r}, v[i].sway = -2;
            }
        }
    }
    void beam(Vec3 a, Vec3 c, float w, float h, int mat) {      // a bar between two points, w across and h high
        const Vec3 d = norm(sub(c, a)), s = std::fabs(d.z) > 0.98f ? Vec3{1, 0, 0} : norm(cross({0, 0, 1}, d)), u = cross(d, s), m{(a.x + c.x) / 2, (a.y + c.y) / 2, (a.z + c.z) / 2};
        auto at = [&](Vec3 p, float i, float j) { return Vec3{p.x + s.x * w / 2 * i + u.x * h / 2 * j, p.y + s.y * w / 2 * i + u.y * h / 2 * j, p.z + s.z * w / 2 * i + u.z * h / 2 * j}; };
        static const float r[5][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
        for (int k = 0; k < 4; ++k) face({at(a, r[k][0], r[k][1]), at(c, r[k][0], r[k][1]), at(c, r[k + 1][0], r[k + 1][1]), at(a, r[k + 1][0], r[k + 1][1])}, mat, m, false);
        face({at(a, -1, -1), at(a, 1, -1), at(a, 1, 1), at(a, -1, 1)}, mat, m, false), face({at(c, -1, -1), at(c, 1, -1), at(c, 1, 1), at(c, -1, 1)}, mat, m, false);
    }
    void chimney(float x, float y, float z0, float z1, float r = 0.4f) { box(x - r, y - r, x + r, y + r, z0, z1, Dark); }
    void spire(float x, float y, float r, float z0, float z1, int n = 4) {
        for (int i = 0; i < n; ++i) {
            float a = 6.28318f * (float(i) + 0.5f) / float(n), b = 6.28318f * (float(i) + 1.5f) / float(n);
            face({{x + r * std::cos(a), y + r * std::sin(a), z0}, {x + r * std::cos(b), y + r * std::sin(b), z0}, {x, y, z1}}, Roof, {x, y, z0}, false);
        }
    }
    void dome(float x, float y, float r, float z0) {            // a drum and an onion
        const float ring[][2] = {{0.8f, 0}, {0.8f, 1.6f}, {1.15f, 2.4f}, {1.0f, 3.2f}, {0.35f, 4.2f}, {0.0f, 5.4f}};
        const int n = 8;
        for (int k = 0; k + 1 < 6; ++k) for (int i = 0; i < n; ++i) {
            float a = 6.28318f * float(i) / float(n), b = 6.28318f * float(i + 1) / float(n);
            auto p = [&](int j, float t) { return Vec3{x + r * ring[j][0] * std::cos(t), y + r * ring[j][0] * std::sin(t), z0 + r * ring[j][1]}; };
            if (k == 4) face({p(k, a), p(k, b), p(k + 1, a)}, k ? Roof : Blank, {x, y, z0 + r * 2}, false);
            else face({p(k, a), p(k, b), p(k + 1, b), p(k + 1, a)}, k ? Roof : Blank, {x, y, z0 + r * 2}, false);
        }
    }
};
}  // namespace

void makeShapes(std::vector<ShapeVertex>& out, ShapeRange (&range)[kThingKinds][2]) {
    Builder b{out};
    auto shape = [&](ThingKind k, auto&& near, auto&& far) {
        for (int lod = 0; lod < 2; ++lod) {
            auto first = uint32_t(out.size());
            if (lod) far(); else near();
            range[k][lod] = {first, uint32_t(out.size()) - first};
        }
    };
    const Vec3 spruce{0.17f, 0.27f, 0.15f}, pine{0.24f, 0.34f, 0.20f}, leaf{0.25f, 0.33f, 0.14f}, birch{0.33f, 0.39f, 0.18f}, poplar{0.27f, 0.35f, 0.15f}, olive{0.38f, 0.41f, 0.29f}, bush{0.26f, 0.33f, 0.15f};
    const Vec3 bark{0.33f, 0.26f, 0.20f}, red{0.52f, 0.33f, 0.22f}, white{0.72f, 0.70f, 0.66f};
    shape(Spruce, [&] { b.post(0.24f, 4, 3, bark); for (int i = 0; i < 5; ++i) b.skirt(3.1f - 0.55f * float(i), 1.6f + 2.6f * float(i), 6.0f + 2.75f * float(i), 8, spruce, 17, i * 5); },
                  [&] { b.skirt(3.0f, 1.4f, 9.5f, 5, spruce, 17, 3), b.skirt(1.9f, 7.0f, 17, 4, spruce, 17, 9); });
    shape(Pine, [&] { b.post(0.26f, 11, 4, red), b.crown({0.3f, 0, 12.6f}, 2.7f, 2.6f, 7, 2, pine, 15.5f, 31), b.crown({-1.0f, 0.7f, 10.4f}, 1.9f, 1.3f, 5, 1, pine, 15.5f, 37), b.crown({0.9f, -0.8f, 9.2f}, 1.6f, 1.0f, 5, 1, pine, 15.5f, 43); },
                [&] { b.post(0.26f, 11, 3, red), b.crown({0, 0, 12.2f}, 2.7f, 2.9f, 5, 1, pine, 15.5f, 31); });
    shape(Broadleaf, [&] { b.post(0.34f, 5, 4, bark), b.crown({0, 0, 8.4f}, 4.0f, 4.3f, 8, 3, leaf, 13, 41), b.crown({1.9f, 1.2f, 6.4f}, 2.6f, 2.5f, 6, 2, leaf, 13, 47), b.crown({-1.7f, 0.9f, 6.9f}, 2.4f, 2.3f, 6, 2, leaf, 13, 53); },
                     [&] { b.crown({0, 0, 7.6f}, 4.4f, 5.0f, 6, 2, leaf, 13, 41); });
    shape(Birch, [&] { b.post(0.17f, 6.5f, 4, white), b.crown({0, 0, 9.0f}, 2.1f, 4.2f, 7, 3, birch, 13, 61), b.crown({0.8f, 0.5f, 6.2f}, 1.4f, 1.9f, 5, 1, birch, 13, 67); },
                 [&] { b.post(0.17f, 5.5f, 3, white), b.crown({0, 0, 8.6f}, 2.2f, 4.4f, 5, 2, birch, 13, 61); });
    shape(Poplar, [&] { b.post(0.3f, 3, 4, bark), b.crown({0, 0, 11.5f}, 1.9f, 10.0f, 7, 4, poplar, 21, 71); }, [&] { b.crown({0, 0, 11.3f}, 2.0f, 10.2f, 5, 2, poplar, 21, 71); });
    shape(Olive, [&] { b.post(0.3f, 2.4f, 4, bark), b.crown({0, 0, 3.6f}, 2.5f, 1.9f, 7, 2, olive, 5.5f, 73), b.crown({1.2f, -0.7f, 3.1f}, 1.5f, 1.2f, 5, 1, olive, 5.5f, 79); }, [&] { b.crown({0, 0, 3.4f}, 2.6f, 2.0f, 5, 1, olive, 5.5f, 73); });
    shape(Bush, [&] { b.crown({0, 0, 0.9f}, 2.1f, 1.7f, 6, 2, bush, 2.2f, 83); }, [&] { b.crown({0, 0, 0.9f}, 2.2f, 1.8f, 4, 1, bush, 2.2f, 83); });
    auto wall = [&] { b.box(-2.6f, -0.35f, 2.6f, 0.35f, -0.8f, 1.2f, Stone, false), b.face({{-2.6f, -0.35f, 1.2f}, {2.6f, -0.35f, 1.2f}, {2.6f, 0.35f, 1.2f}, {-2.6f, 0.35f, 1.2f}}, Stone, {0, 0, 0}, false); };
    shape(Wall, wall, wall);

    shape(Cottage, [&] { b.house(11.5f, 7, 2.9f, 6.6f, Wall1, 0.55f, 0.9f), b.chimney(1.6f, 0, 5.6f, 7.6f); }, [&] { b.house(11.5f, 7, 2.9f, 6.6f, Wall1, 0.5f); });
    shape(Barn, [&] { b.house(17, 9, 3.6f, 8.2f, Boards, 0.5f), b.box(-2, -4.75f, 2, -4.5f, -1, 3.2f, Dark, false); }, [&] { b.house(17, 9, 3.6f, 8.2f, Boards, 0.5f); });
    shape(TownHouse, [&] { b.house(12.3f, 10, 6.4f, 10.6f, Wall1, 0.25f), b.chimney(4.6f, 1.2f, 8.5f, 11.6f, 0.45f), b.chimney(-4.8f, -1, 8.5f, 11.4f, 0.45f); }, [&] { b.house(12.3f, 10, 6.4f, 10.6f, Wall1, 0.25f); });
    shape(Tenement, [&] { b.house(15.8f, 13, 14.6f, 18.4f, Wall1, 0.3f, 0, Blank), b.chimney(6.8f, 2.2f, 16, 20, 0.6f), b.chimney(-6.8f, -2.2f, 16, 20, 0.6f), b.chimney(0, 0.6f, 18, 19.8f, 0.5f); }, [&] { b.house(15.8f, 13, 14.6f, 18.4f, Wall1, 0.3f, 0, Blank); });
    // The nave runs along x here; things.cpp turns it. Tower at the west end.
    auto church = [&](bool near) {
        b.house(26, 11, 9, 16, Stone, 0.3f, 0, Stone, 2, 0);
        b.box(-17.5f, -3.4f, -10.7f, 3.4f, -1.5f, 22, Stone, false), b.spire(-14.1f, 0, 5.0f, 22, 38, 4);
        if (near) b.house(6, 6.5f, 6.5f, 10.5f, Stone, 0.2f, 0, Stone, 17, 0), b.house(7, 17, 6, 10, Stone, 0.2f, 1.5f, 0, 7, 0);
    };
    shape(Church, [&] { church(true); }, [&] { church(false); });
    auto eastern = [&](bool near) {
        b.box(-7, -7, 7, 7, -1.5f, 9.5f, Blank), b.dome(0, 0, 3.0f, 9.5f), b.box(-19, -3, -13, 3, -1.5f, 17, Blank), b.dome(-16, 0, 2.2f, 17), b.house(8, 8, 6, 9, Blank, 0.2f, 0, 0, -10, 0);
        if (near) for (float x : {-5.0f, 5.0f}) for (float y : {-5.0f, 5.0f}) b.dome(x, y, 1.3f, 9.5f);
    };
    shape(EastChurch, [&] { eastern(true); }, [&] { eastern(false); });
    auto factory = [&](bool near) {
        b.box(-25, -14, 12, 10, -1.5f, 6.5f, Wall1, true);
        for (int i = 0; i < 6; ++i) {                           // saw-tooth roof
            const float x = -25 + 6.17f * float(i);
            b.face({{x, -14, 6.5f}, {x, 10, 6.5f}, {x, 10, 9.6f}, {x, -14, 9.6f}}, Wall1, {x + 3, 0, 5}), b.face({{x, -14, 9.6f}, {x, 10, 9.6f}, {x + 6.17f, 10, 6.5f}, {x + 6.17f, -14, 6.5f}}, Roof, {x + 3, 0, 5}, false);
            if (near) for (float y : {-14.0f, 10.0f}) b.face({{x, y, 6.5f}, {x + 6.17f, y, 6.5f}, {x, y, 9.6f}}, Blank, {x + 2, 0, 7});
        }
        b.house(12, 26, 11, 13.5f, Wall1, 0.2f, 0, Wall1, 19, -1);
        for (int i = 0; i < 8; ++i) {
            float a = 6.28318f * float(i) / 8, c = 6.28318f * float(i + 1) / 8;
            b.face({{16 + 1.7f * std::cos(a), 16 + 1.7f * std::sin(a), -1}, {16 + 1.7f * std::cos(c), 16 + 1.7f * std::sin(c), -1}, {16 + 1.0f * std::cos(c), 16 + 1.0f * std::sin(c), 34}, {16 + 1.0f * std::cos(a), 16 + 1.0f * std::sin(a), 34}}, Dark, {16, 16, 10});
        }
    };
    shape(Factory, [&] { factory(true); }, [&] { factory(false); });
    auto mill = [&] {
        for (int i = 0; i < 8; ++i) {
            float a = 6.28318f * float(i) / 8, c = 6.28318f * float(i + 1) / 8;
            b.face({{4 * std::cos(a), 4 * std::sin(a), -1}, {4 * std::cos(c), 4 * std::sin(c), -1}, {2.6f * std::cos(c), 2.6f * std::sin(c), 12}, {2.6f * std::cos(a), 2.6f * std::sin(a), 12}}, Boards, {0, 0, 5});
        }
        b.spire(0, 0, 3.0f, 12, 15, 8);
        for (int i = 0; i < 4; ++i) {                           // sails, standing still
            const float a = 0.5f + 1.5708f * float(i), c = std::cos(a), s = std::sin(a);
            auto p = [&](float r, float w) { return Vec3{r * c - w * s, -4.2f, 11.6f + r * s + w * c}; };
            b.face({p(1, -0.2f), p(11, -0.2f), p(11, 1.7f), p(2, 1.7f)}, Boards, {0, 0, 11.6f}), b.face({p(1, -0.2f), p(11, -0.2f), p(11, 1.7f), p(2, 1.7f)}, Boards, {0, -9, 11.6f});
        }
    };
    shape(Windmill, mill, mill);
    auto castle = [&](bool near) {
        b.house(30, 10, 11, 16, Wall1, 0.3f, 2, 0, 0, 10), b.house(10, 24, 11, 16, Wall1, 0.3f, 2, 0, -14, -2), b.box(9, -13, 16, -6, -1.5f, 21, Stone, false), b.spire(12.5f, -9.5f, 5.4f, 21, 28, 4);
        if (near) b.box(-10, -15, 9, -13.6f, -1.5f, 5, Stone, true), b.spire(-19, 15, 4.5f, 16, 24, 6);
    };
    auto bunker = [&] {
        b.box(-5, -3.6f, 5, 4, -2, 2.4f, Stone, false), b.face({{-5.6f, -4.2f, 2.4f}, {5.6f, -4.2f, 2.4f}, {5.6f, 4.6f, 2.4f}, {-5.6f, 4.6f, 2.4f}}, Stone, {0, 0, 0}, false), b.box(-5.6f, -4.2f, 5.6f, 4.6f, 2.0f, 2.9f, Stone, false);
        b.face({{-5.6f, -4.2f, 2.9f}, {5.6f, -4.2f, 2.9f}, {5.6f, 4.6f, 2.9f}, {-5.6f, 4.6f, 2.9f}}, Stone, {0, 0, 0}, false);
        for (float x : {-2.6f, 2.6f}) b.face({{x - 0.9f, -3.66f, 0.9f}, {x + 0.9f, -3.66f, 0.9f}, {x + 0.9f, -3.66f, 1.4f}, {x - 0.9f, -3.66f, 1.4f}}, Dark, {0, 0, 1});
        b.spire(3.2f, 1.6f, 0.9f, 2.9f, 3.9f, 6);
    };
    shape(Bunker, bunker, bunker);
    shape(Castle, [&] { castle(true); }, [&] { castle(false); });
    for (int k = Stable; k < kThingKinds; ++k) for (int lod = 0; lod < 2; ++lod) range[k][lod] = kindInfo(ThingKind(k)).like == kThingKinds ? ShapeRange{0, 0} : range[kindInfo(ThingKind(k)).like][lod];     // until their models are there
}

void makeBridge(const Bridge& br, std::vector<ShapeVertex>& out, float down) {
    const size_t first = out.size();
    Builder b{out};
    const bool rail = br.kind == CrossingKind::RailBridge || br.kind == CrossingKind::RailOverRoad, gone = br.state == BridgeState::Blown || br.state == BridgeState::Military;
    const float L = br.length, W = br.width / 2 + (rail ? 0.2f : 0.5f), clear = std::max(0.8f, br.deck - br.below), foot = -clear - 2.5f;
    const int n = br.spans;
    const float span = L / float(n);
    const bool timber = br.type == BridgeType::Timber, stone = br.type == BridgeType::StoneArch || br.type == BridgeType::Slab, truss = br.type == BridgeType::Truss, concrete = br.type == BridgeType::Concrete;
    const float thick = timber ? 0.35f : stone ? 0.7f : truss ? 0.8f : concrete ? 0.9f : 0.5f;
    const int body = timber ? Boards : stone || concrete ? Stone : Steel, top = rail ? Boards : timber ? Boards : Way;
    // Spans that are down: the middle third, at least one.
    const int lost = gone ? std::max(1, n / 3) : 0, l0 = (n - lost) / 2, l1 = l0 + lost;

    auto deck = [&](float x0, float x1) {
        b.box(x0, -W, x1, W, -thick, 0, body, false);
        b.face({{x0, -W, 0.02f}, {x1, -W, 0.02f}, {x1, W, 0.02f}, {x0, W, 0.02f}}, top, {0, 0, -1}, false);
        if (rail) for (float y : {-0.72f, 0.72f}) b.box(x0, y - 0.05f, x1, y + 0.05f, 0.02f, 0.2f, Rust, false), b.face({{x0, y - 0.05f, 0.2f}, {x1, y - 0.05f, 0.2f}, {x1, y + 0.05f, 0.2f}, {x0, y + 0.05f, 0.2f}}, Rust, {0, 0, -1}, false);
        for (float s : {-1.0f, 1.0f}) {
            const float y = s * (W - 0.15f);
            if (stone || concrete) b.box(x0, y - 0.17f, x1, y + 0.17f, 0, 0.95f, Stone, false), b.face({{x0, y - 0.17f, 0.95f}, {x1, y - 0.17f, 0.95f}, {x1, y + 0.17f, 0.95f}, {x0, y + 0.17f, 0.95f}}, Stone, {0, 0, 0}, false);
            else if (!truss) {                                  // a hand rail on posts
                const int m = std::max(1, int((x1 - x0) / (timber ? 2.4f : 2.0f)));
                for (int i = 0; i <= m; ++i) { const float x = x0 + (x1 - x0) * float(i) / float(m); b.beam({x, y, 0}, {x, y, 1.0f}, 0.1f, 0.1f, body); }
                b.beam({x0, y, 1.0f}, {x1, y, 1.0f}, 0.1f, 0.12f, body), b.beam({x0, y, 0.5f}, {x1, y, 0.5f}, 0.07f, 0.07f, body);
            }
        }
    };
    auto under = [&](float x0, float x1) {                      // what carries one span
        const float len = x1 - x0;
        if (br.type == BridgeType::StoneArch) {
            const float rise = std::min(clear * 0.85f, len * 0.42f), spring = -thick - rise - 0.1f;
            const int k = 10;
            auto arch = [&](int i) { const float t = float(i) / float(k), x = x0 + 0.8f + (len - 1.6f) * t; return Vec3{x, 0, spring + rise * std::sqrt(std::max(0.0f, 1 - (2 * t - 1) * (2 * t - 1)))}; };
            for (int i = 0; i < k; ++i) {
                const Vec3 p = arch(i), q = arch(i + 1);
                for (float y : {-W, W}) b.face({{p.x, y, p.z}, {q.x, y, q.z}, {q.x, y, -thick}, {p.x, y, -thick}}, Stone, {p.x, 0, p.z}, false);
                b.face({{p.x, -W, p.z}, {q.x, -W, q.z}, {q.x, W, q.z}, {p.x, W, p.z}}, Stone, {p.x, 0, p.z + 5}, false);
            }
            for (float x : {x0, x1 - 0.8f}) b.box(x, -W, x + 0.8f, W, foot, -thick, Stone, false);
        } else if (truss) {
            const float h = std::clamp(len / 7.5f, 5.5f, 10.0f);
            const int m = std::max(4, int(std::lround(len / h)));
            for (float y : {-W - 0.3f, W + 0.3f}) {
                b.beam({x0, y, -0.2f}, {x1, y, -0.2f}, 0.5f, 0.7f, Steel);
                auto top_ = [&](int i) { return Vec3{x0 + len * float(i) / float(m), y, h * (i == 1 || i == m - 1 ? 0.82f : 1)}; };
                b.beam({x0, y, 0}, top_(1), 0.45f, 0.45f, Steel), b.beam({x1, y, 0}, top_(m - 1), 0.45f, 0.45f, Steel);
                for (int i = 1; i < m; ++i) {
                    const Vec3 t = top_(i);
                    b.beam({t.x, y, 0}, t, 0.3f, 0.3f, Steel);
                    if (i + 1 < m) b.beam(t, top_(i + 1), 0.45f, 0.45f, Steel), i * 2 < m ? b.beam(t, {x0 + len * float(i + 1) / float(m), y, 0}, 0.25f, 0.25f, Steel) : b.beam({t.x, y, 0}, top_(i + 1), 0.25f, 0.25f, Steel);
                }
            }
            for (int i = 1; i < m; ++i) { const float x = x0 + len * float(i) / float(m), z = h * (i == 1 || i == m - 1 ? 0.82f : 1); b.beam({x, -W - 0.3f, z}, {x, W + 0.3f, z}, 0.3f, 0.35f, Steel); }
        } else if (timber) for (float y : {-W * 0.7f, 0.0f, W * 0.7f}) b.beam({x0, y, -thick - 0.15f}, {x1, y, -thick - 0.15f}, 0.25f, 0.3f, Boards);
        else if (br.type == BridgeType::Girder) for (float y : {-W + 0.3f, W - 0.3f}) b.beam({x0, y, -thick - len * 0.03f}, {x1, y, -thick - len * 0.03f}, 0.4f, 0.3f + len * 0.06f, Steel);
        else if (concrete) for (float y : {-W * 0.6f, W * 0.6f}) b.beam({x0, y, -thick - 0.5f}, {x1, y, -thick - 0.5f}, 0.7f, 1.0f, Stone);
    };
    // Piers between the spans, and the walls the ends rest on.
    for (int i = 1; i < n; ++i) {
        const float x = -L / 2 + span * float(i), cap = i > l0 && i < l1 ? -thick + (thick - clear + 0.5f) * down * down : -thick;       // piers under what fell are stumps
        if (timber) {
            for (float y : {-W * 0.8f, 0.0f, W * 0.8f}) b.beam({x, y * 1.15f, foot}, {x, y, cap}, 0.3f, 0.3f, Boards);
            if (cap > -clear) b.beam({x, -W, -thick - 0.4f}, {x, W, -thick - 0.4f}, 0.3f, 0.3f, Boards), b.beam({x, -W * 0.85f, -clear * 0.8f - 0.3f}, {x, W * 0.85f, -thick - 0.5f}, 0.15f, 0.2f, Boards);
        } else {
            const float t = truss ? 1.7f : br.type == BridgeType::StoneArch ? 0.9f : 0.8f;
            b.box(x - t, -W - 0.8f, x + t, W + 0.8f, foot, cap, Stone, true);
            if (clear > 2.5f) for (float s : {-1.0f, 1.0f}) b.face({{x - t, s * (W + 0.8f), foot}, {x, s * (W + 2.2f), foot}, {x, s * (W + 2.2f), -clear + 1.6f}, {x - t, s * (W + 0.8f), -clear + 1.6f}}, Stone, {x, 0, foot}), b.face({{x + t, s * (W + 0.8f), foot}, {x, s * (W + 2.2f), foot}, {x, s * (W + 2.2f), -clear + 1.6f}, {x + t, s * (W + 0.8f), -clear + 1.6f}}, Stone, {x, 0, foot});    // cutwaters
        }
        if (br.state == BridgeState::Prepared) for (float s : {-1.0f, 1.0f}) b.box(x - 0.5f, s * W * 0.6f - 0.35f, x + 0.5f, s * W * 0.6f + 0.35f, -thick - 0.75f, -thick - 0.1f, Dark);
    }
    if (br.state == BridgeState::Prepared && n == 1) for (float x : {-L * 0.3f, L * 0.3f}) for (float s : {-1.0f, 1.0f}) b.box(x - 0.45f, s * W * 0.7f - 0.3f, x + 0.45f, s * W * 0.7f + 0.3f, 0, 0.5f, Dark);
    for (float s : {-1.0f, 1.0f}) b.box(s * L / 2 - (s < 0 ? 2.5f : 0), -W - 0.3f, s * L / 2 + (s < 0 ? 0 : 2.5f), W + 0.3f, foot, -0.05f, timber ? Boards : Stone, false),
        b.face({{s * L / 2, -W - 0.3f, 0}, {s * (L / 2 + 2.5f), -W - 0.3f, 0}, {s * (L / 2 + 2.5f), W + 0.3f, 0}, {s * L / 2, W + 0.3f, 0}}, rail || timber ? Boards : Way, {0, 0, -9}, false);
    for (int i = 0; i < n; ++i) {
        const float x0 = -L / 2 + span * float(i), x1 = x0 + span;
        if (i < l0 || i >= l1) {
            if (br.state == BridgeState::Damaged && i == n / 2) {       // a hole blown or burnt in one span
                const float a = x0 + span * 0.42f, c = x0 + span * 0.58f;
                deck(x0, a), deck(c, x1);
                b.box(a, W * 0.35f, c, W, -thick, 0, body, false), b.face({{a, W * 0.35f, 0.02f}, {c, W * 0.35f, 0.02f}, {c, W, 0.02f}, {a, W, 0.02f}}, top, {0, 0, -1}, false);
            } else deck(x0, x1);
            under(x0, x1);
            continue;
        }
        // Fallen, or on its way: it breaks in the middle, and each half goes down as a whole, hanging from its end or following the pier. Stone lies there as rubble.
        const float m = (x0 + x1) / 2, low = -clear - 0.4f, fall = down * down;
        if (stone && !rail && down >= 1) {
            for (int k = 0; k < 6; ++k) { const float x = x0 + span * (0.15f + 0.14f * float(k)), r = 0.9f + unit32(mix32(i, k, 92)) * 1.4f, y = (unit32(mix32(k, i, 93)) - 0.5f) * W; b.beam({x - r, y, -clear - 0.6f}, {x + r, y + r * 0.5f, -clear + 0.5f}, r * 1.5f, r, Stone); }
        } else for (int side = 0; side < 2; ++side) {
            const size_t from = out.size();
            side ? deck(m, x1) : deck(x0, m), side ? under(m, x1) : under(x0, m);
            const bool held = side ? i == l1 - 1 : i == l0;
            const float end = side ? x1 : x0, high = held ? -0.2f * fall : (low + 1) * fall, slope = std::atan2(low * fall - high, span / 2), roll = (side ? -0.10f : 0.13f) * fall * (unit32(mix32(i, side, 94)) + 0.5f);
            const float ca = std::cos(slope), sa = std::sin(slope), cr = std::cos(roll), sr = std::sin(roll);
            for (size_t k = from; k < out.size(); ++k) for (Vec3* q : {&out[k].p, &out[k].n}) {
                const bool point = q == &out[k].p;
                Vec3 v = *q;
                if (point) v.x -= end;
                v = {v.x, v.y * cr - v.z * sr, v.y * sr + v.z * cr};
                const float ahead = side ? -v.x : v.x, x = ahead * ca - v.z * sa, z = ahead * sa + v.z * ca;
                *q = {side ? -x : x, v.y, z};
                if (point) q->x += end, q->z += high;
            }
        }
    }
    if (br.state == BridgeState::Military) {                    // planks on boats, a little downstream
        const float y = W + 9, z = -clear + 0.75f;
        const int m = std::max(2, int(L / 5));
        for (int i = 0; i < m; ++i) { const float x = -L / 2 + L * (float(i) + 0.5f) / float(m); b.box(x - 0.85f, y - 3.8f, x + 0.85f, y + 3.8f, -clear - 0.35f, z - 0.25f, Dark, false), b.face({{x - 0.85f, y - 3.8f, z - 0.3f}, {x + 0.85f, y - 3.8f, z - 0.3f}, {x + 0.85f, y + 3.8f, z - 0.3f}, {x - 0.85f, y + 3.8f, z - 0.3f}}, Boards, {0, y, -9}, false); }
        b.beam({-L / 2 - 1, y, z}, {L / 2 + 1, y, z}, 3.4f, 0.22f, Boards);
        for (float s : {-1.0f, 1.0f}) b.beam({s * (L / 2 + 1), y, z}, {s * (L / 2 + 9), y, std::max(z, -1.0f)}, 3.4f, 0.22f, Boards), b.beam({-L / 2, y + s * 1.8f, z + 0.25f}, {L / 2, y + s * 1.8f, z + 0.25f}, 0.15f, 0.2f, Boards);
    }
    const float c = std::cos(br.turn), s = std::sin(br.turn);
    for (size_t i = first; i < out.size(); ++i) for (Vec3* q : {&out[i].p, &out[i].n}) *q = {q->x * c - q->y * s, q->x * s + q->y * c, q->z};
}

void makeWork(const Work& w, const std::function<float(float, float)>& ground, std::vector<ShapeVertex>& out) {
    Builder b{out};
    const uint32_t seed = mix32(int32_t(w.x), int32_t(w.y), 95);
    int turn = 0;
    auto dice = [&] { return unit32(mix32(int32_t(seed), turn++, 96)); };
    // Puts what `make` builds around (0, 0, 0) on the ground at (x, y).
    float ox = 0, oy = 0;                                       // the greatest works are several such yards side by side
    auto place = [&](float x, float y, auto&& make) {
        const size_t from = out.size();
        make();
        x += ox, y += oy;
        const float z = ground(x, y);
        for (size_t i = from; i < out.size(); ++i) out[i].p.x += x, out[i].p.y += y, out[i].p.z += z;
    };
    const float live = float(w.output) / 100;
    const bool ruin = w.damage >= 40;
    auto stack = [&](float x, float y, float h, float r, float dark) { place(x, y, [&] { const float top = ruin && dice() < float(w.damage) / 130 ? h * 0.35f : h; b.drum(0, 0, r, r * 0.62f, -2, top, 8, Dark, false); if (top == h && dice() < live) b.smoke(0, 0, h + 1, r * 1.5f + 2, dark); }); };
    auto hall = [&](float x, float y, float l, float d, float h) { place(x, y, [&] {
        if (dice() < float(w.damage) / 110) { b.box(-l / 2, -d / 2, l / 2, d / 2, -2, h * (0.25f + 0.3f * dice()), Dark, false); for (int i = 0; i < 6; ++i) { const float u = (dice() - 0.5f) * l, v = (dice() - 0.5f) * d; b.beam({u, v, 0}, {u + 8 * (dice() - 0.5f), v + 8 * (dice() - 0.5f), h * dice()}, 0.4f, 0.5f, Steel); } return; }
        b.box(-l / 2, -d / 2, l / 2, d / 2, -2, h, Wall1, false);
        const int n = std::max(2, int(l / 11));
        for (int i = 0; i < n; ++i) {                           // saw-tooth roofs, lit from the north
            const float x0 = -l / 2 + l * float(i) / float(n), x1 = x0 + l / float(n);
            b.face({{x0, -d / 2, h}, {x0, d / 2, h}, {x0, d / 2, h + 3.4f}, {x0, -d / 2, h + 3.4f}}, Wall1, {x0 + 3, 0, h - 2});
            b.face({{x0, -d / 2, h + 3.4f}, {x0, d / 2, h + 3.4f}, {x1, d / 2, h}, {x1, -d / 2, h}}, Roof, {x0 + 3, 0, h - 2}, false);
            for (float y : {-d / 2, d / 2}) b.face({{x0, y, h}, {x1, y, h}, {x0, y, h + 3.4f}}, Blank, {x0 + 3, 0, h});
        }
    }); };
    auto tank = [&](float x, float y, float r, float h) { place(x, y, [&] { const bool gone = dice() < float(w.damage) / 100; b.drum(0, 0, r, r, -1, gone ? h * 0.3f : h, 14, Steel, !gone); }); };
    auto heap = [&](float x, float y, float r, float h) { place(x, y, [&] { b.drum(0, 0, r, r * 0.25f, -1, h, 9, Coal, true); }); };
    auto column = [&](float x, float y, float r, float h) { place(x, y, [&] { b.drum(0, 0, r, r, -1, h, 7, Steel, true); }); };
    const int size = std::clamp(2 + w.share / 90, 2, 6), yards = std::clamp(1 + w.share / 170, 1, 4);
    for (int yard = 0; yard < yards; ++yard) {
    ox = yard & 1 ? 390.0f : 0.0f, oy = yard & 2 ? -270.0f : 0.0f;
    switch (w.kind) {
    case Work::Steelworks:
        for (int i = 0; i < size; ++i) place(-150 + 42 * float(i), 60, [&] {          // blast furnaces with their stoves
            b.drum(0, 0, 6.5f, 5, -2, 16, 9, Dark, false), b.drum(0, 0, 5, 3, 16, 31, 9, Steel, true), b.beam({-22, 0, 0}, {-2, 0, 33}, 3, 2, Steel), b.beam({0, 0, 34}, {14, 0, 26}, 2, 2, Steel);
            for (int k = 0; k < 3; ++k) b.drum(14 + 7 * float(k), 12, 3, 3, -2, 25, 8, Steel, true);
            if (dice() < live) b.smoke(0, 0, 34, 7, 0.45f);
        });
        for (int i = 0; i < size; ++i) stack(-140 + 48 * float(i), 25, 52 + 14 * dice(), 2.4f, 0.75f);
        for (int i = 0; i < size; ++i) hall(-120 + 62 * float(i % 4), -25 - 48 * float(i / 4), 56, 40, 11);
        heap(130, 90, 34, 17), heap(165, 40, 26, 12);
        break;
    case Work::Mines: case Work::OreMines:
        for (int i = 0; i < std::min(3, size); ++i) place(-90 + 85 * float(i), 10, [&] {      // winding towers
            for (float s : {-1.0f, 1.0f}) { b.beam({-4, s * 4, 0}, {0, s * 2, 30}, 0.8f, 0.8f, Steel), b.beam({4, s * 4, 0}, {0, s * 2, 30}, 0.8f, 0.8f, Steel), b.beam({24, s * 4, 0}, {2, s * 2, 28}, 0.9f, 0.9f, Steel); b.drum(s * 0.1f, 0, 0.1f, 0.1f, 29, 30, 4, Steel, false); }
            b.box(-3, -3, 3, 3, 27, 28, Steel, true), b.box(-7, -6, 7, 6, -2, 9, Wall1, true), b.house(20, 13, 9, 13, Wall1, 0.3f, 0, Wall1, 36, 0);
        });
        for (int i = 0; i < 2; ++i) stack(-60 + 90 * float(i), -35, 42 + 8 * dice(), 2.0f, 0.8f);
        hall(20, -55, 60, 26, 9), heap(120, -40, 48, w.kind == Work::Mines ? 34.0f : 20.0f), heap(-140, -60, 30, 15);
        break;
    case Work::Synthetic: case Work::Refinery: case Work::Buna: case Work::Powder:
        for (int i = 0; i < size * 3; ++i) tank(-160 + 30 * float(i % 6), 70 + 30 * float(i / 6), 8.5f + 3 * dice(), 9 + 3 * dice());
        for (int i = 0; i < 4 + size * 2; ++i) column(-70 + 13 * float(i % 8), 20 + 13 * float(i / 8), 1.6f + dice(), 16 + 16 * dice());
        if (w.kind != Work::Refinery) for (int i = 0; i < size; ++i) stack(60 + 26 * float(i), -10, 80 + 25 * dice(), 3.4f, 0.55f);
        else for (int i = 0; i < 3; ++i) stack(60 + 30 * float(i), 0, 45, 1.6f, 0.6f);
        for (int i = 0; i < size; ++i) hall(-130 + 72 * float(i % 4), -55 - 46 * float(i / 4), 62, 34, 10);
        break;
    default:
        for (int i = 0; i < size + 3; ++i) hall(-140 + 78 * float(i % 4), 60 - 58 * float(i / 4), 70, 48, 8 + 4 * dice());
        for (int i = 0; i < 1 + size / 2; ++i) stack(-100 + 70 * float(i), 96, 45 + 12 * dice(), 2.2f, 0.7f);
        place(150, 10, [&] { b.house(16, 44, 14, 17, Wall1, 0.2f); });
    }
    }
}

void makeAirfield(const Base& f, const std::function<float(float, float)>& ground, std::vector<ShapeVertex>& out) {
    Builder b{out};
    auto place = [&](float x, float y, auto&& make) {
        const size_t from = out.size();
        make();
        const float z = ground(x, y);
        for (size_t i = from; i < out.size(); ++i) out[i].p.x += x, out[i].p.y += y, out[i].p.z += z;
    };
    const float edge = f.reach() * 0.74f;
    const int sheds = f.size * 2;
    for (int i = 0; i < sheds; ++i) place((float(i) - float(sheds - 1) / 2) * 58, edge - 14 * std::fabs(float(i) - float(sheds - 1) / 2) * 0.3f, [&] {
        // A shed with a bowed roof and a wide door to the south.
        const float w = 22, d = 17, h = 6;
        b.box(-w, -d, w, d, -2, h, Boards, false);
        const int n = 8;
        auto arc = [&](int k) { const float a = 3.14159f * float(k) / float(n); return Vec3{-w * 1.03f * std::cos(a), 0, h + 4.6f * std::sin(a)}; };
        for (int k = 0; k < n; ++k) {
            const Vec3 p = arc(k), q = arc(k + 1);
            b.face({{p.x, -d - 0.6f, p.z}, {q.x, -d - 0.6f, q.z}, {q.x, d + 0.6f, q.z}, {p.x, d + 0.6f, p.z}}, Roof, {0, 0, h - 3}, false);
            for (float y : {-d, d}) b.face({{p.x, y, h}, {q.x, y, h}, {q.x, y, q.z}, {p.x, y, p.z}}, Boards, {0, 0, h});
        }
        b.box(-w + 3, -d - 0.15f, w - 3, -d, -1, h - 0.4f, Dark, false);
    });
    place(float(sheds) * 29 + 26, edge - 30, [&] { b.box(-7, -6, 7, 6, -2, 7, Wall1, true), b.box(-4, -4, 4, 4, 7, 11, Wall1, true), b.beam({0, 0, 11}, {0, 0, 19}, 0.2f, 0.2f, Steel); });
    for (int i = 0; i < 2 + f.size; ++i) place(-float(sheds) * 29 - 30 - 22 * float(i % 3), edge + 6 - 16 * float(i / 3), [&] { b.house(17, 7, 2.8f, 5, Boards, 0.3f); });
    place(-float(sheds) * 29 - 40, edge - 46, [&] { b.drum(0, 0, 4, 4, -1, 5, 10, Steel, true), b.drum(11, 0, 4, 4, -1, 5, 10, Steel, true); });         // fuel
}
