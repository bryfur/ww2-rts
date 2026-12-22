#include "shapes.hpp"
#include <algorithm>
#include <cmath>
#include <initializer_list>
using namespace map;

namespace {
enum Material { Wall1 = 1, Roof, Dark, Boards, Blank, Stone };          // wall with windows, roof, chimney, timber, wall without windows, masonry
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
}
