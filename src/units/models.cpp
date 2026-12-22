#include "models.hpp"
#include "packed.hpp"
#include <tuple>

namespace units {
namespace {
constexpr float kHalfTurn = 3.14159265f;
Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(Vec3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float length(Vec3 a) { return std::sqrt(dot(a, a)); }
Vec3 unit(Vec3 a) { return a * (1 / (length(a) + 1e-9f)); }
Vec3 mix(Vec3 a, Vec3 b, float k) { return a * (1 - k) + b * k; }

// ---- Colours ----
const Vec3 fieldGrey{0.38f, 0.40f, 0.34f}, stoneGrey{0.42f, 0.43f, 0.43f}, steelHelmet{0.27f, 0.29f, 0.26f}, leather{0.15f, 0.12f, 0.10f};
const Vec3 khaki{0.48f, 0.42f, 0.27f}, khakiDark{0.40f, 0.35f, 0.23f}, polishHelmet{0.35f, 0.33f, 0.21f}, brownBelt{0.31f, 0.21f, 0.14f};
const Vec3 skin{0.82f, 0.62f, 0.49f}, wood{0.42f, 0.28f, 0.17f}, gunmetal{0.19f, 0.20f, 0.21f}, canvas{0.52f, 0.50f, 0.40f};
const Vec3 panzer{0.33f, 0.35f, 0.37f}, panzerBrown{0.35f, 0.29f, 0.25f}, track{0.33f, 0.31f, 0.29f}, rubber{0.17f, 0.17f, 0.17f}, white{0.93f, 0.93f, 0.90f};
const Vec3 soviet{0.33f, 0.38f, 0.23f}, gymnast{0.44f, 0.42f, 0.27f}, breeches{0.38f, 0.36f, 0.24f}, soviethat{0.31f, 0.34f, 0.22f}, greatcoat{0.45f, 0.40f, 0.33f};
const Vec3 olive{0.35f, 0.38f, 0.23f}, sand{0.68f, 0.60f, 0.40f}, darkBrown{0.35f, 0.25f, 0.18f}, earth{0.40f, 0.33f, 0.24f};

struct Builder {
    std::vector<Vertex>& v;
    float height = 1.7f;                            // for the darkening towards the ground
    uint32_t part = 0;
    Vec3 paint = panzer;                            // of the wheels of a tracked vehicle
    float ax = 0, az = 0;                           // the axle of what turns
    Vec3 at{0, 0, 0};                               // added to everything
    void axle(float x, float z) { part = kWheel, ax = x, az = z; }
    void tri(Vec3 a, Vec3 b, Vec3 c, Vec3 col, Vec3 centre) {
        Vec3 n = unit(cross(b - a, c - a));
        if (dot(n, (a + b + c) * (1 / 3.0f) - centre) < 0) n = n * -1;
        for (Vec3 p : {a, b, c}) {
            float shade = 0.70f + 0.30f * std::clamp((p.z + at.z) / height, 0.0f, 1.0f);
            v.push_back({p + at, n, col * shade, part, ax, az});
        }
    }
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 col, Vec3 centre) { tri(a, b, c, col, centre), tri(a, c, d, col, centre); }
    // A box whose top may be smaller than, or shifted from, its bottom.
    void block(float x0, float x1, float y0, float y1, float z0, float X0, float X1, float Y0, float Y1, float z1, Vec3 col, bool floor = false) {
        Vec3 b[4] = {{x0, y0, z0}, {x1, y0, z0}, {x1, y1, z0}, {x0, y1, z0}}, t[4] = {{X0, Y0, z1}, {X1, Y0, z1}, {X1, Y1, z1}, {X0, Y1, z1}};
        Vec3 c{(x0 + x1 + X0 + X1) / 4, (y0 + y1 + Y0 + Y1) / 4, (z0 + z1) / 2};
        for (int i = 0; i < 4; ++i) quad(b[i], b[(i + 1) % 4], t[(i + 1) % 4], t[i], col, c);
        quad(t[0], t[1], t[2], t[3], col, c);
        if (floor) quad(b[0], b[1], b[2], b[3], col, c);
    }
    void box(float x0, float x1, float y0, float y1, float z0, float z1, Vec3 col, bool floor = false) { block(x0, x1, y0, y1, z0, x0, x1, y0, y1, z1, col, floor); }
    // An outline seen from the side, given width.
    void prism(std::initializer_list<std::pair<float, float>> side, float y0, float y1, Vec3 col) {
        std::vector<Vec3> p;
        Vec3 m{0, (y0 + y1) / 2, 0};
        for (auto& [x, z] : side) p.push_back({x, 0, z}), m.x += x / float(side.size()), m.z += z / float(side.size());
        for (size_t i = 0; i < p.size(); ++i) {
            Vec3 a = p[i], b = p[(i + 1) % p.size()];
            quad({a.x, y0, a.z}, {b.x, y0, b.z}, {b.x, y1, b.z}, {a.x, y1, a.z}, col, m);
            for (float y : {y0, y1}) tri({m.x, y, m.z}, {a.x, y, a.z}, {b.x, y, b.z}, col, m);
        }
    }
    void tube(Vec3 a, Vec3 b, float ra, float rb, int n, Vec3 col, bool caps = true) {
        Vec3 d = unit(b - a), u = unit(std::fabs(d.z) < 0.9f ? cross(d, {0, 0, 1}) : cross(d, {1, 0, 0})), w = cross(d, u), m = (a + b) * 0.5f;
        for (int i = 0; i < n; ++i) {
            float s = 2 * kHalfTurn * float(i) / float(n), t = 2 * kHalfTurn * float(i + 1) / float(n);
            Vec3 p = u * std::cos(s) + w * std::sin(s), q = u * std::cos(t) + w * std::sin(t);
            quad(a + p * ra, a + q * ra, b + q * rb, b + p * rb, col, m);
            if (caps) tri(a, a + p * ra, a + q * ra, col, m), tri(b, b + p * rb, b + q * rb, col, m);
        }
    }
    void wheel(float x, float y, float z, float r, float w, int n, Vec3 tyre, Vec3 hub) {
        axle(x, z);
        tube({x, y - w / 2, z}, {x, y + w / 2, z}, r, r, n, tyre);
        float s = y < 0 ? -1.0f : 1.0f;
        tube({x, y, z}, {x, y + s * (w / 2 + 0.02f), z}, r * 0.55f, r * 0.45f, n, hub);
        for (int i = 0; i < 3 && n > 6; ++i) {                                      // holes in the rim show that it turns
            float a = 2 * kHalfTurn * float(i) / 3, o = y + s * (w / 2 + 0.03f);
            auto p = [&](float t, float k) { return Vec3{x + std::cos(t) * r * k, o, z + std::sin(t) * r * k}; };
            quad(p(a - 0.35f, 0.42f), p(a + 0.35f, 0.42f), p(a + 0.5f, 0.2f), p(a - 0.5f, 0.2f), hub * 0.35f, {x, y, z});
        }
        part = 0;
    }
    void spoked(float x, float y, float r, int n, Vec3 col) {                       // a wooden gun or cart wheel, on the ground
        axle(x, r);
        for (int i = 0; i < n; ++i) {
            float s = 2 * kHalfTurn * float(i) / float(n), t = 2 * kHalfTurn * float(i + 1) / float(n);
            auto p = [&](float a, float k, float o) { return Vec3{x + std::cos(a) * r * k, y + o, r + std::sin(a) * r * k}; };
            for (float o : {-0.04f, 0.04f}) quad(p(s, 1, o), p(t, 1, o), p(t, 0.84f, o), p(s, 0.84f, o), col, {x, y, r});
            quad(p(s, 1, -0.04f), p(t, 1, -0.04f), p(t, 1, 0.04f), p(s, 1, 0.04f), col, {x, y, r});
            if (i % 2 == 0) quad(p(s - 0.09f, 0.86f, 0), p(s + 0.09f, 0.86f, 0), p(s + 0.5f, 0.1f, 0), p(s - 0.5f, 0.1f, 0), col, {x, y - 1, r});
        }
        part = 0;
    }
    void dome(Vec3 c, float r, float h, int n, Vec3 col, float flat = 0.55f) {
        for (int i = 0; i < n; ++i) {
            float s = 2 * kHalfTurn * float(i) / float(n), t = 2 * kHalfTurn * float(i + 1) / float(n);
            auto p = [&](float a, float k, float z) { return c + Vec3{std::cos(a) * r * k, std::sin(a) * r * k, z}; };
            quad(p(s, 1, 0), p(t, 1, 0), p(t, 0.78f, h * flat), p(s, 0.78f, h * flat), col, c);
            tri(p(s, 0.78f, h * flat), p(t, 0.78f, h * flat), c + Vec3{0, 0, h}, col, c);
        }
    }
    void cross_(float x, float y, float z, float s, bool side, float lean = 0) {   // on a wall leaning in by so much a metre
                           // the plain white cross of September 1939
        const float w = s * 0.17f;
        auto q = [&](float a0, float a1, float b0, float b1) {
            const float in = (side ? y : x) < 0 ? lean : -lean;
            if (side) quad({x + a0, y + in * b0, z + b0}, {x + a1, y + in * b0, z + b0}, {x + a1, y + in * b1, z + b1}, {x + a0, y + in * b1, z + b1}, white, {x, 0, z});
            else quad({x + in * b0, y + a0, z + b0}, {x + in * b0, y + a1, z + b0}, {x + in * b1, y + a1, z + b1}, {x + in * b1, y + a0, z + b1}, white, {0, y, z});
        };
        q(-s / 2, s / 2, -w, w), q(-w, w, -s / 2, s / 2);
    }
    void patch(float x0, float x1, float z0, float z1, float y, Vec3 col) {         // camouflage on both sides
        for (float s : {-1.0f, 1.0f}) {
            Vec3 m{(x0 + x1) / 2, 0, (z0 + z1) / 2};
            quad({x0, s * y, z0 + (z1 - z0) * 0.3f}, {x0 + (x1 - x0) * 0.4f, s * y, z0}, {x1, s * y, z1 - (z1 - z0) * 0.4f}, {x0 + (x1 - x0) * 0.6f, s * y, z1}, col, m);
        }
    }

    // ---- Men -----------------------------------------------------------------------------------------------------
    // Parts: 0 body, 1 head, 2-3 left arm, 4-5 right arm, 6-7 left leg, 8-9 right leg, 10 weapon.
    // What men wore in September 1939, from memory of photographs: German field grey; Polish khaki with the wz. 31 helmet,
    // puttees and a pack; Polish cavalry with the crested French helmet, high boots and a sabre; Soviet summer dress with the
    // wide SSh-36 helmet and a rolled greatcoat; Soviet cavalry in the pointed cloth cap, with boots and sabre.
    enum Hat { Stahlhelm, Wz31, Adrian, Ssh36, Budenovka };
    struct Dress { Vec3 coat, legs, shins, boots, strap, hat; Hat kind; bool pack, roll, sabre; };
    static const Dress& dress(int k) {
        static const Dress all[] = {
            {fieldGrey, stoneGrey, leather, leather, leather, steelHelmet, Stahlhelm, true, false, false},
            {khaki, khakiDark, khakiDark * 1.12f, brownBelt, brownBelt, polishHelmet, Wz31, true, false, false},
            {khaki, khakiDark, brownBelt, brownBelt, brownBelt, polishHelmet * 1.05f, Adrian, false, false, true},
            {gymnast, breeches, breeches * 0.85f, leather, brownBelt, soviethat, Ssh36, false, true, false},
            {gymnast * 1.05f, breeches, leather, leather, brownBelt, greatcoat, Budenovka, false, false, true}};
        return all[k];
    }
    void soldier(int which, int weapon, bool near) {
        const Dress& d = dress(which);
        const bool german = which == 0;
        const Vec3 coat = d.coat, legs = d.legs, hat = d.hat, boots = d.boots, strap = d.strap;
        height = 1.5f;
        part = 0;
        block(-0.13f, 0.13f, -0.20f, 0.20f, 0.80f, -0.11f, 0.12f, -0.15f, 0.15f, 1.02f, coat, true);       // skirt of the tunic
        block(-0.11f, 0.12f, -0.15f, 0.15f, 1.02f, -0.13f, 0.13f, -0.22f, 0.22f, 1.44f, coat);
        if (near) {
            block(-0.13f, 0.14f, -0.17f, 0.17f, 1.00f, -0.13f, 0.14f, -0.17f, 0.17f, 1.05f, strap);
            if (d.pack) box(-0.27f, -0.12f, -0.13f, 0.13f, 1.08f, 1.38f, german ? Vec3{0.40f, 0.31f, 0.22f} : Vec3{0.50f, 0.42f, 0.27f});
            box(-0.20f, -0.05f, -0.26f, -0.12f, 0.84f, 1.00f, german ? canvas : legs);                      // bread bag
            for (float s : {-1.0f, 1.0f}) box(0.10f, 0.17f, s * 0.11f - 0.045f, s * 0.11f + 0.045f, 0.98f, 1.07f, strap);      // pouches
            if (d.roll) tube({0.13f, 0.20f, 1.42f}, {0.10f, -0.20f, 1.02f}, 0.055f, 0.055f, 5, greatcoat), tube({-0.14f, 0.20f, 1.42f}, {-0.14f, -0.20f, 1.02f}, 0.055f, 0.055f, 5, greatcoat);
            if (d.sabre) tube({0.10f, 0.20f, 1.00f}, {-0.42f, 0.27f, 0.42f}, 0.022f, 0.018f, 4, leather);
            if (which == 2) quad({0.14f, 0.18f, 1.40f}, {0.14f, 0.12f, 1.43f}, {0.15f, -0.16f, 1.06f}, {0.15f, -0.18f, 1.10f}, strap, {0, 0, 1.2f});        // bandolier
        }
        part = 1;
        if (near) {
            block(-0.05f, 0.06f, -0.05f, 0.05f, 1.42f, -0.05f, 0.06f, -0.05f, 0.05f, 1.52f, skin);
            block(-0.08f, 0.09f, -0.07f, 0.07f, 1.50f, -0.10f, 0.11f, -0.085f, 0.085f, 1.67f, skin, true);
            if (d.kind == Stahlhelm) {
                block(-0.17f, 0.17f, -0.145f, 0.145f, 1.60f, -0.13f, 0.12f, -0.115f, 0.115f, 1.68f, hat, true);    // the brim comes down over the ears
                dome({0, 0, 1.67f}, 0.135f, 0.115f, 7, hat);
            } else if (d.kind == Wz31) dome({0, 0, 1.62f}, 0.145f, 0.17f, 7, hat, 0.6f);
            else if (d.kind == Budenovka) tube({0, 0, 1.60f}, {0, 0, 1.70f}, 0.125f, 0.115f, 7, hat), tube({0, 0, 1.70f}, {-0.01f, 0, 1.90f}, 0.115f, 0.02f, 7, hat), box(0.09f, 0.17f, -0.06f, 0.06f, 1.62f, 1.64f, hat);
            else {
                const float brim = d.kind == Ssh36 ? 0.205f : 0.175f;
                tube({0.01f, 0, 1.605f}, {0, 0, 1.655f}, brim, 0.14f, 8, hat), dome({0, 0, 1.65f}, 0.138f, 0.14f, 7, hat, 0.6f);
                box(-0.10f, 0.09f, -0.014f, 0.014f, 1.76f, 1.825f, hat * 0.9f);                      // crest
            }
        } else block(-0.12f, 0.12f, -0.10f, 0.10f, 1.45f, -0.09f, 0.09f, -0.08f, 0.08f, d.kind == Budenovka ? 1.86f : 1.76f, hat);
        for (int s : {0, 1}) {
            const float y = s ? -1.0f : 1.0f;
            part = uint32_t(2 + s * 2);
            block(-0.05f, 0.05f, y * 0.21f - 0.045f, y * 0.21f + 0.045f, 1.12f, -0.065f, 0.065f, y * 0.21f - 0.055f, y * 0.21f + 0.055f, 1.44f, coat);
            part++;
            block(-0.04f, 0.04f, y * 0.21f - 0.035f, y * 0.21f + 0.035f, 0.90f, -0.05f, 0.05f, y * 0.21f - 0.045f, y * 0.21f + 0.045f, 1.13f, coat);
            if (near) box(-0.04f, 0.05f, y * 0.21f - 0.035f, y * 0.21f + 0.035f, 0.81f, 0.90f, skin, true);
            part = uint32_t(6 + s * 2);
            block(-0.075f, 0.075f, y * 0.10f - 0.065f, y * 0.10f + 0.065f, 0.46f, -0.09f, 0.10f, y * 0.10f - 0.085f, y * 0.10f + 0.085f, 0.92f, legs);
            part++;
            block(-0.055f, 0.055f, y * 0.10f - 0.05f, y * 0.10f + 0.05f, 0.05f, -0.07f, 0.075f, y * 0.10f - 0.065f, y * 0.10f + 0.065f, 0.47f, near ? d.shins : mix(d.shins, legs, 0.4f));
            if (near) block(-0.06f, 0.20f, y * 0.10f - 0.05f, y * 0.10f + 0.05f, 0.0f, -0.06f, 0.08f, y * 0.10f - 0.045f, y * 0.10f + 0.045f, 0.10f, boots);
        }
        part = 10;                                                                  // grip at the origin, muzzle along x
        height = 0.01f;
        if (weapon == 1) {
            block(-0.36f, 0.10f, -0.02f, 0.02f, -0.07f, -0.36f, 0.10f, -0.02f, 0.02f, 0.03f, wood, true);
            box(0.10f, 0.55f, -0.02f, 0.02f, -0.02f, 0.035f, wood, true), box(0.55f, 0.76f, -0.012f, 0.012f, 0, 0.025f, gunmetal, true);
        } else if (weapon == 2) {
            block(-0.36f, -0.08f, -0.03f, 0.03f, -0.09f, -0.36f, -0.08f, -0.025f, 0.025f, 0.03f, german ? leather : wood, true);
            box(-0.08f, 0.35f, -0.035f, 0.035f, -0.03f, 0.06f, gunmetal, true), box(0.35f, 0.88f, -0.025f, 0.025f, -0.005f, 0.045f, gunmetal, true);
            if (near) {
                if (german) tube({0.05f, 0.03f, 0}, {0.05f, 0.15f, 0}, 0.075f, 0.075f, 6, gunmetal);        // drum
                else box(0.02f, 0.10f, -0.02f, 0.02f, -0.20f, 0, gunmetal, true);
                for (float s : {-1.0f, 1.0f}) tube({0.78f, 0, 0}, {0.80f, s * 0.14f, -0.27f}, 0.012f, 0.012f, 3, gunmetal, false);
            }
        }
        part = 0;
    }
    // Parts: 0 body, 1 neck, 2 head, 3-4 left front, 5-6 right front, 7-8 left hind, 9-10 right hind, 11 tail.
    void horse(bool near) {
        const Vec3 coat{0.37f, 0.265f, 0.19f}, dark{0.17f, 0.12f, 0.10f};
        height = 1.4f;
        const int n = near ? 7 : 5;
        part = 0;
        tube({-0.62f, 0, 1.30f}, {0.02f, 0, 1.24f}, 0.29f, 0.30f, n, coat), tube({0.02f, 0, 1.24f}, {0.62f, 0, 1.30f}, 0.30f, 0.27f, n, coat);
        tube({-0.62f, 0, 1.30f}, {-0.84f, 0, 1.28f}, 0.29f, 0.12f, n, coat), tube({0.62f, 0, 1.30f}, {0.80f, 0, 1.30f}, 0.27f, 0.12f, n, coat);
        if (near) block(-0.25f, 0.22f, -0.28f, 0.28f, 1.36f, -0.20f, 0.16f, -0.12f, 0.12f, 1.60f, {0.36f, 0.33f, 0.22f});           // saddle and blanket
        part = 1;
        tube({0.60f, 0, 1.36f}, {1.02f, 0, 1.88f}, 0.20f, 0.11f, n - 1, coat);
        if (near) block(0.42f, 0.56f, -0.02f, 0.02f, 1.50f, 0.86f, 0.98f, -0.02f, 0.02f, 2.02f, dark);
        part = 2;
        tube({0.94f, 0, 1.93f}, {1.36f, 0, 1.62f}, 0.115f, 0.065f, n - 1, coat);
        if (near) for (float s : {-1.0f, 1.0f}) tri({0.93f, s * 0.07f, 1.98f}, {1.00f, s * 0.05f, 1.98f}, {0.95f, s * 0.07f, 2.12f}, coat, {0.95f, 0, 1.9f});
        for (int k = 0; k < 4; ++k) {
            const float y = k % 2 ? -0.15f : 0.15f, x = k < 2 ? 0.52f : -0.60f;
            part = uint32_t(3 + k * 2);
            block(x - 0.06f, x + 0.06f, y - 0.055f, y + 0.055f, 0.58f, x - 0.13f, x + 0.13f, y - 0.09f, y + 0.09f, 1.20f, coat);
            part++;
            block(x - 0.06f, x + 0.07f, y - 0.05f, y + 0.05f, 0.0f, x - 0.045f, x + 0.045f, y - 0.04f, y + 0.04f, 0.60f, mix(coat, dark, 0.7f));
        }
        part = 11;
        block(-0.90f, -0.80f, -0.05f, 0.05f, 0.75f, -0.88f, -0.80f, -0.035f, 0.035f, 1.42f, dark);
        part = 0;
    }

    // ---- Vehicles ------------------------------------------------------------------------------------------------
    void tracks(float x0, float x1, float inner, float outer, float h, float low, bool near, int wheels, float r) {
        for (float s : {-1.0f, 1.0f}) {
            float a = s * inner, b = s * outer;
            const std::pair<float, float> rim[6] = {{x0 + 0.05f, h * 0.45f}, {x0 + 0.55f, 0}, {x1 - 0.75f, 0}, {x1, h * low}, {x1 - 0.12f, h}, {x0 + 0.25f, h * 0.96f}};
            prism({rim[0], rim[1], rim[2], rim[3], rim[4], rim[5]}, std::min(a, b) + 0.01f, std::max(a, b) - 0.01f, track * 0.8f);
            float round = 0, gone = 0;
            for (int i = 0; i < 6; ++i) round += std::hypot(rim[(i + 1) % 6].first - rim[i].first, rim[(i + 1) % 6].second - rim[i].second);
            const float fit = std::round(round / 0.26f) * 0.26f / round;                // a whole number of links
            for (int i = 0; i < 6; ++i) {
                auto [px, pz] = rim[i];
                auto [qx, qz] = rim[(i + 1) % 6];
                const float l = std::hypot(qx - px, qz - pz);
                const size_t from = v.size();
                quad({px, a, pz}, {qx, a, qz}, {qx, b, qz}, {px, b, pz}, track, {(x0 + x1) / 2, (a + b) / 2, h / 2});
                for (size_t k = from; k < v.size(); ++k) v[k].part = kTread, v[k].ax = (gone + std::hypot(v[k].p.x - px, v[k].p.z - pz)) * fit;
                gone += l;
            }
            if (!near) continue;
            for (int i = 0; i < wheels; ++i) {
                float x = x0 + 0.62f + (x1 - x0 - 1.45f) * float(i) / float(wheels - 1);
                axle(x, r + 0.04f);
                tube({x, s * (outer - 0.01f), r + 0.04f}, {x, s * (outer + 0.05f), r + 0.04f}, r, r * 0.92f, 8, rubber), tube({x, s * outer, r + 0.04f}, {x, s * (outer + 0.07f), r + 0.04f}, r * 0.6f, r * 0.4f, 6, paint);
            }
            float zf = h * low + 0.02f, zr = h * 0.55f;
            axle(x1 - 0.28f, zf);
            tube({x1 - 0.28f, s * outer, zf}, {x1 - 0.28f, s * (outer + 0.05f), zf}, 0.24f, 0.18f, 8, paint);
            axle(x0 + 0.30f, zr);
            tube({x0 + 0.30f, s * outer, zr}, {x0 + 0.30f, s * (outer + 0.05f), zr}, 0.22f, 0.16f, 8, paint);
            part = 0;
        }
    }
    // A tank from its measures: length, width, track width, track height, wheels and their radius, then the upper hull.
    struct Tank { float l, w, belt, top; int wheels; float r; Vec3 c; float x0, x1, deck, lean, back; };
    void tank(const Tank& t, bool near) {
        const float h = t.l / 2, o = t.w / 2, i = o - t.belt;
        height = t.deck;
        paint = t.c;
        tracks(-h, h, i, o, t.top, 0.62f, near, t.wheels, t.r);
        prism({{-h + 0.05f, t.top * 0.5f}, {-h + 0.4f, 0.36f}, {h - 0.6f, 0.36f}, {h + 0.02f, t.top * 0.66f}, {t.x1 + 0.15f, t.top * 1.04f}, {-h - 0.02f, t.top * 1.04f}}, -i, i, t.c);
        for (float s : {-1.0f, 1.0f}) box(-h, h - 0.35f, s > 0 ? i : -o - 0.02f, s > 0 ? o + 0.02f : -i, t.top + 0.02f, t.top + 0.05f, t.c);
        block(t.x0, t.x1, -o + 0.08f, o - 0.08f, t.top + 0.05f, t.x0 + 0.04f, t.x1 - 0.22f, -o + 0.08f + t.lean, o - 0.08f - t.lean, t.deck, t.c);
        block(-h + 0.08f, t.x0, -i - 0.05f, i + 0.05f, t.top + 0.02f, -h + 0.25f, t.x0, -i + 0.05f, i - 0.05f, t.back, t.c * 0.95f);
        if (near) {
            box(t.x1 - 0.12f, t.x1 - 0.03f, 0.18f, 0.55f, t.deck - 0.28f, t.deck - 0.14f, gunmetal);
            for (float s : {-1.0f, 1.0f}) tube({-h + 0.3f, s * (o - 0.14f), t.top + 0.15f}, {-h + 1.1f, s * (o - 0.14f), t.top + 0.15f}, 0.08f, 0.08f, 6, {0.36f, 0.27f, 0.22f});
            box(0.1f, 0.8f, o - 0.18f, o - 0.02f, t.top + 0.05f, t.top + 0.15f, wood);
        }
        paint = panzer;
    }
    struct Turret { float front, back, w, h, lean; float gun, cal; float mg; Vec3 c; bool round; float cupola; };      // mg: its place to the left of the gun, 0 for none
    void turret(const Turret& t, bool near) {
        height = t.h * 0.8f;
        if (t.round) tube({0, 0, 0}, {0, 0, t.h}, t.w, t.w * (1 - t.lean), near ? 10 : 7, t.c);
        else block(-t.back, t.front, -t.w, t.w, 0, -t.back * (1 - t.lean * 0.6f), t.front * (1 - t.lean), -t.w * (1 - t.lean), t.w * (1 - t.lean), t.h, t.c);
        if (t.round && t.back > t.w) block(-t.back, 0, -t.w * 0.6f, t.w * 0.6f, t.h * 0.15f, -t.back, 0, -t.w * 0.6f, t.w * 0.6f, t.h * 0.9f, t.c, true);      // a box behind, for the wireless
        const float z = t.h * 0.5f, f = t.round ? t.w * 0.9f : t.front * 0.9f;
        tube({f - 0.1f, 0, z}, {t.gun, 0, z}, t.cal, t.cal * 0.8f, near ? 6 : 4, gunmetal);
        if (near) box(f - 0.05f, f + 0.16f, -t.w * 0.4f, t.w * 0.4f, z - t.h * 0.25f, z + t.h * 0.25f, t.c * 0.8f), box(-t.back * 0.4f, 0.1f, -t.w * 0.45f, t.w * 0.45f, t.h, t.h + 0.05f, t.c * 0.92f);
        if (t.mg != 0) tube({f, t.mg, z}, {f + 0.42f, t.mg, z}, 0.025f, 0.02f, 4, gunmetal);
        if (t.cupola > 0) tube({-t.back * 0.45f, 0, t.h}, {-t.back * 0.45f, 0, t.h + t.cupola}, 0.30f, 0.27f, 8, t.c);
    }
    void turretCross(float x, float y, float z, float lean) { for (float s : {-1.0f, 1.0f}) cross_(x, s * y, z, 0.32f, true, lean); }
    void sidePatches(float x0, float x1, float z0, float z1, float y) { patch(x0, x0 + (x1 - x0) * 0.4f, z0, z1, y, sand), patch(x0 + (x1 - x0) * 0.5f, x1, z0, z1, y, darkBrown); }
    void ba10(bool near) {                                      // BA-10: 4.66 by 2.07 by 2.21, on six wheels
        height = 1.6f;
        block(0.55f, 2.3f, -0.55f, 0.55f, 0.55f, 0.55f, 2.2f, -0.42f, 0.42f, 1.15f, soviet, true);
        block(-2.3f, 0.65f, -0.90f, 0.90f, 0.62f, -2.2f, 0.35f, -0.78f, 0.78f, 1.55f, soviet, true);
        for (float s : {-1.0f, 1.0f}) {
            for (float x : {1.6f, -0.95f, -1.85f}) wheel(x, s * 0.82f, 0.42f, 0.42f, x > 0 ? 0.2f : 0.34f, near ? 9 : 6, rubber, soviet);
            if (near) box(1.1f, 2.15f, s * 0.82f - 0.14f, s * 0.82f + 0.14f, 0.88f, 0.94f, soviet), box(-2.35f, -0.45f, s * 0.86f - 0.16f, s * 0.86f + 0.16f, 0.90f, 0.96f, soviet);
        }
    }
    void panzer1(bool near, bool command) {                     // Ausf. B, 4.42 by 2.06 by 1.72
        height = 1.3f;
        tracks(-2.1f, 2.1f, 0.74f, 1.03f, 0.86f, 0.62f, near, 5, 0.25f);
        prism({{-2.05f, 0.45f}, {-1.7f, 0.30f}, {1.6f, 0.30f}, {2.15f, 0.58f}, {1.25f, 0.92f}, {-2.1f, 0.95f}}, -0.74f, 0.74f, panzer);
        for (float s : {-1.0f, 1.0f}) box(-2.1f, 1.7f, s > 0 ? 0.74f : -1.03f, s > 0 ? 1.03f : -0.74f, 0.87f, 0.90f, panzer);
        if (command) {
            block(-0.95f, 1.0f, -0.92f, 0.92f, 0.90f, -0.9f, 0.70f, -0.80f, 0.80f, 1.55f, panzer);
            tube({-0.25f, 0.1f, 1.55f}, {-0.25f, 0.1f, 1.78f}, 0.32f, 0.30f, 8, panzer);
            if (near) tube({-0.9f, -0.85f, 0.95f}, {-0.9f, -0.85f, 2.9f}, 0.02f, 0.01f, 3, gunmetal, false);
            for (float s : {-1.0f, 1.0f}) cross_(-0.1f, s * 0.88f, 1.2f, 0.42f, true, 0.185f);
        } else {
            block(-0.75f, 1.15f, -0.92f, 0.92f, 0.90f, -0.70f, 0.85f, -0.78f, 0.78f, 1.32f, panzer);
            for (float s : {-1.0f, 1.0f}) cross_(-0.2f, s * 0.868f, 1.1f, 0.34f, true, 0.333f);
        }
        block(-2.0f, -0.80f, -0.70f, 0.70f, 0.92f, -1.9f, -0.80f, -0.60f, 0.60f, 1.14f, panzer);                           // engine deck
        if (near) {
            for (float s : {-1.0f, 1.0f}) tube({-1.9f, s * 0.9f, 1.02f}, {-1.2f, s * 0.9f, 1.02f}, 0.09f, 0.09f, 6, {0.36f, 0.27f, 0.22f});
            box(0.2f, 0.7f, -1.0f, -0.80f, 0.90f, 1.02f, wood), box(0.95f, 1.02f, 0.25f, 0.62f, 1.05f, 1.18f, gunmetal);
        }
    }
    void panzer1Turret(bool near) {
        height = 0.3f;
        block(-0.52f, 0.50f, -0.52f, 0.52f, 0, -0.42f, 0.30f, -0.38f, 0.38f, 0.38f, panzer);
        for (float y : {-0.12f, 0.12f}) tube({0.38f, y, 0.20f}, {0.86f, y, 0.20f}, 0.022f, 0.022f, 4, gunmetal);
        if (near) box(0.34f, 0.50f, -0.24f, 0.24f, 0.10f, 0.30f, gunmetal), box(-0.28f, 0.10f, -0.22f, 0.22f, 0.38f, 0.42f, panzer), cross_(-0.49f, 0, 0.17f, 0.24f, false, 0.263f);
    }
    void panzer2(bool near) {                                   // Ausf. C, 4.81 by 2.22 by 1.99
        height = 1.4f;
        tracks(-2.35f, 2.35f, 0.78f, 1.10f, 0.95f, 0.60f, near, 5, 0.29f);
        prism({{-2.3f, 0.5f}, {-1.9f, 0.34f}, {1.75f, 0.34f}, {2.25f, 0.60f}, {2.15f, 0.88f}, {1.35f, 1.02f}, {-2.35f, 1.0f}}, -0.78f, 0.78f, panzer);
        for (float s : {-1.0f, 1.0f}) box(-2.3f, 1.9f, s > 0 ? 0.78f : -1.11f, s > 0 ? 1.11f : -0.78f, 0.96f, 1.0f, panzer);
        block(-1.0f, 1.30f, -1.0f, 1.0f, 1.0f, -0.95f, 1.12f, -0.90f, 0.90f, 1.38f, panzer);
        block(-2.25f, -1.0f, -0.85f, 0.85f, 1.0f, -2.1f, -1.0f, -0.75f, 0.75f, 1.24f, panzerBrown);
        for (float s : {-1.0f, 1.0f}) cross_(0.1f, s * 0.965f, 1.19f, 0.32f, true, 0.263f);
        if (near) box(-0.9f, 0.6f, 1.0f, 1.10f, 1.02f, 1.12f, wood), box(1.22f, 1.30f, 0.25f, 0.65f, 1.14f, 1.28f, gunmetal), tube({-2.2f, -0.98f, 1.12f}, {-1.3f, -0.98f, 1.12f}, 0.10f, 0.10f, 6, {0.36f, 0.27f, 0.22f});
    }
    void panzer2Turret(bool near) {
        height = 0.4f;
        block(-0.85f, 0.72f, -0.68f, 0.68f, 0, -0.62f, 0.52f, -0.50f, 0.50f, 0.46f, panzer);
        tube({0.55f, -0.10f, 0.25f}, {1.55f, -0.10f, 0.25f}, 0.032f, 0.022f, 5, gunmetal), tube({0.55f, 0.18f, 0.25f}, {0.95f, 0.18f, 0.25f}, 0.02f, 0.02f, 4, gunmetal);
        if (near) box(0.55f, 0.74f, -0.34f, 0.34f, 0.12f, 0.38f, gunmetal), box(-0.45f, 0.05f, -0.30f, 0.30f, 0.46f, 0.51f, panzer), cross_(-0.76f, 0, 0.21f, 0.28f, false, 0.5f);
    }
    void panzer4(bool near) {                                   // Ausf. C, 5.92 by 2.83 by 2.68
        height = 1.8f;
        tracks(-2.8f, 2.85f, 1.03f, 1.41f, 1.12f, 0.62f, near, 8, 0.235f);
        prism({{-2.7f, 0.65f}, {-2.3f, 0.42f}, {2.1f, 0.42f}, {2.75f, 0.75f}, {2.6f, 1.05f}, {1.5f, 1.22f}, {-2.8f, 1.20f}}, -1.03f, 1.03f, panzer);
        for (float s : {-1.0f, 1.0f}) box(-2.8f, 2.5f, s > 0 ? 1.03f : -1.42f, s > 0 ? 1.42f : -1.03f, 1.14f, 1.18f, panzer);
        box(-1.35f, 1.42f, -1.40f, 1.40f, 1.18f, 1.72f, panzer);
        block(-2.7f, -1.35f, -1.15f, 1.15f, 1.18f, -2.55f, -1.35f, -1.05f, 1.05f, 1.62f, panzerBrown);
        cross_(0.2f, 1.41f, 1.45f, 0.42f, true), cross_(0.2f, -1.41f, 1.45f, 0.42f, true);
        if (near) {
            box(1.40f, 1.47f, 0.35f, 0.95f, 1.42f, 1.58f, gunmetal), tube({1.42f, -0.65f, 1.48f}, {1.72f, -0.65f, 1.48f}, 0.03f, 0.03f, 4, gunmetal);
            tube({-2.75f, -0.8f, 1.0f}, {-2.75f, 0.8f, 1.0f}, 0.14f, 0.14f, 7, {0.36f, 0.27f, 0.22f});
            for (float x : {-1.6f, -0.4f, 0.8f}) for (float s : {-1.0f, 1.0f}) tube({x, s * 1.40f, 0.98f}, {x, s * 1.46f, 0.98f}, 0.11f, 0.09f, 6, panzer);
        }
    }
    void panzer4Turret(bool near) {
        height = 0.7f;
        block(-1.0f, 0.95f, -0.86f, 0.86f, 0, -0.85f, 0.72f, -0.66f, 0.66f, 0.62f, panzer);
        tube({0.75f, 0, 0.32f}, {2.15f, 0, 0.32f}, 0.075f, 0.065f, 6, gunmetal);
        tube({-0.62f, 0, 0.62f}, {-0.62f, 0, 0.88f}, 0.32f, 0.30f, 8, panzer);
        if (near) box(0.72f, 1.02f, -0.36f, 0.36f, 0.12f, 0.52f, panzerBrown), box(-1.25f, -0.92f, -0.5f, 0.5f, 0.08f, 0.44f, panzer), cross_(-0.2f, 0.778f, 0.30f, 0.34f, true, 0.323f), cross_(-0.2f, -0.778f, 0.30f, 0.34f, true, 0.323f);
    }
    void car222(bool near) {                                    // the light armoured car: 4.8 by 1.95 by 1.7
        height = 1.3f;
        block(-2.2f, 2.1f, -0.55f, 0.55f, 0.48f, -2.35f, 2.35f, -0.85f, 0.85f, 0.95f, panzer, true);
        block(-2.35f, 2.35f, -0.85f, 0.85f, 0.95f, -1.35f, 0.55f, -0.50f, 0.50f, 1.52f, panzer);
        for (float x : {-1.42f, 1.42f}) for (float s : {-1.0f, 1.0f}) {
            wheel(x, s * 0.82f, 0.44f, 0.44f, 0.25f, near ? 9 : 6, rubber, panzer);
            if (near) block(x - 0.62f, x + 0.62f, std::min(s * 0.62f, s * 0.98f), std::max(s * 0.62f, s * 0.98f), 0.82f, x - 0.42f, x + 0.42f, std::min(s * 0.62f, s * 0.98f), std::max(s * 0.62f, s * 0.98f), 1.0f, panzerBrown);
        }
        for (float s : {-1.0f, 1.0f}) cross_(-0.4f, s * 0.736f, 1.16f, 0.32f, true, 0.614f);
    }
    void car222Turret(bool) {
        height = 0.3f;
        tube({0, 0, 0}, {0, 0, 0.42f}, 0.62f, 0.44f, 8, panzer, false);
        tube({0, 0, 0.08f}, {0, 0, 0.30f}, 0.45f, 0.40f, 8, gunmetal);
        tube({0.3f, -0.10f, 0.32f}, {1.35f, -0.10f, 0.34f}, 0.03f, 0.022f, 5, gunmetal), tube({0.3f, 0.12f, 0.32f}, {0.9f, 0.12f, 0.33f}, 0.022f, 0.022f, 4, gunmetal);
    }
    void tks(bool near, bool early) {                                       // 2.56 by 1.76 by 1.33
        height = 1.1f;
        tracks(-1.25f, 1.25f, 0.58f, 0.80f, 0.66f, 0.55f, near, 4, 0.17f);
        prism({{-1.2f, 0.35f}, {-0.9f, 0.25f}, {0.9f, 0.25f}, {1.28f, 0.45f}, {1.0f, 0.72f}, {-1.2f, 0.72f}}, -0.58f, 0.58f, olive);
        for (float s : {-1.0f, 1.0f}) box(-1.2f, 1.15f, s > 0 ? 0.58f : -0.88f, s > 0 ? 0.88f : -0.58f, 0.68f, 0.72f, olive);
        block(-1.1f, 0.78f, -0.72f, 0.72f, 0.72f, -0.95f, 0.55f, -0.62f, 0.62f, 1.30f, olive);
        patch(-0.9f, -0.1f, 0.78f, 1.25f, 0.71f, sand), patch(0.0f, 0.55f, 0.80f, 1.2f, 0.71f, darkBrown);
        quad({-0.8f, -0.5f, 1.305f}, {-0.1f, -0.6f, 1.305f}, {0.1f, 0.1f, 1.305f}, {-0.6f, 0.3f, 1.305f}, sand, {0, 0, 1});
        tube({0.62f, -0.28f, 1.02f}, {1.22f, -0.28f, 1.02f}, 0.035f, 0.03f, 5, gunmetal);
        if (early) block(0.78f, 1.02f, -0.45f, -0.10f, 0.72f, 0.62f, 0.72f, -0.42f, -0.14f, 1.22f, olive);          // the TK-3 has a box round its gun, the TKS a ball
        else if (near) tube({0.64f, -0.28f, 1.02f}, {0.80f, -0.28f, 1.02f}, 0.14f, 0.10f, 6, olive);
        if (near) box(0.70f, 0.80f, 0.12f, 0.45f, 1.02f, 1.14f, gunmetal);
    }
    void wz34(bool near) {                                      // 3.62 by 1.91 by 2.21, on a Citroen chassis
        height = 1.6f;
        block(0.55f, 1.75f, -0.50f, 0.50f, 0.55f, 0.55f, 1.70f, -0.38f, 0.38f, 1.22f, olive, true);
        block(-1.7f, 0.65f, -0.80f, 0.80f, 0.62f, -1.6f, 0.50f, -0.72f, 0.72f, 1.52f, olive, true);
        patch(-1.4f, -0.2f, 0.75f, 1.40f, 0.79f, sand), patch(-0.2f, 0.5f, 0.70f, 1.35f, 0.79f, darkBrown);
        for (float s : {-1.0f, 1.0f}) {
            wheel(1.25f, s * 0.68f, 0.38f, 0.38f, 0.16f, near ? 9 : 6, rubber, olive), wheel(-1.05f, s * 0.72f, 0.42f, 0.42f, 0.22f, near ? 9 : 6, rubber, olive);
            if (near) box(0.85f, 1.7f, s * 0.68f - 0.13f, s * 0.68f + 0.13f, 0.80f, 0.86f, darkBrown);
        }
    }
    void wz34Turret(bool near) {
        height = 0.5f;
        tube({0, 0, 0}, {0, 0, 0.55f}, 0.62f, 0.52f, 8, olive);
        tube({0.45f, 0, 0.28f}, {1.25f, 0, 0.28f}, 0.045f, 0.035f, 5, gunmetal);
        if (near) patch(-0.4f, 0.2f, 0.1f, 0.5f, 0.57f, sand);
    }
    void truck(bool near, Vec3 panzer, Vec3 cloth, bool open = false) {       // a three-ton Opel, about 6 by 2.3 by 2.2; others are much alike
        height = 1.7f;
        box(-2.9f, 2.7f, -0.45f, 0.45f, 0.58f, 0.76f, gunmetal, true);
        block(1.45f, 2.85f, -0.50f, 0.50f, 0.76f, 1.45f, 2.75f, -0.38f, 0.38f, 1.42f, panzer);
        block(0.35f, 1.55f, -0.88f, 0.88f, 0.76f, 0.45f, 1.30f, -0.80f, 0.80f, 2.12f, panzer);
        box(-2.95f, 0.30f, -1.12f, 1.12f, 0.95f, 1.45f, panzer, true);
        if (open) for (float z : {1.46f}) box(-2.8f, 0.2f, -0.95f, 0.95f, z, z + 0.12f, cloth);
        else {
            prism({{-2.9f, 1.45f}, {0.25f, 1.45f}, {0.25f, 2.35f}, {-2.9f, 2.35f}}, -1.05f, 1.05f, cloth);
            block(-2.9f, 0.25f, -1.05f, 1.05f, 2.35f, -2.9f, 0.25f, -0.6f, 0.6f, 2.62f, cloth);
        }
        for (float s : {-1.0f, 1.0f}) {
            wheel(1.95f, s * 0.78f, 0.45f, 0.45f, 0.22f, near ? 9 : 6, rubber, panzer), wheel(-1.75f, s * 0.86f, 0.45f, 0.45f, 0.40f, near ? 9 : 6, rubber, panzer);
            if (near) block(1.40f, 2.60f, std::min(s * 0.5f, s * 0.95f), std::max(s * 0.5f, s * 0.95f), 0.86f, 1.65f, 2.35f, std::min(s * 0.5f, s * 0.95f), std::max(s * 0.5f, s * 0.95f), 1.0f, panzer);
        }
        if (near) quad({1.50f, -0.7f, 1.55f}, {1.50f, 0.7f, 1.55f}, {1.34f, 0.7f, 2.0f}, {1.34f, -0.7f, 2.0f}, {0.25f, 0.30f, 0.33f}, {0.9f, 0, 1.5f});
    }
    void halfTrack(bool near) {                                 // a tractor for guns, Sd.Kfz. 11: 5.5 by 2 by 2.2
        height = 1.6f;
        paint = panzer;
        for (float s : {-1.0f, 1.0f}) {
            wheel(1.95f, s * 0.80f, 0.42f, 0.42f, 0.2f, near ? 9 : 6, rubber, panzer);
            const std::pair<float, float> rim[6] = {{-2.55f, 0.35f}, {-2.1f, 0}, {0.15f, 0}, {0.75f, 0.42f}, {0.6f, 0.78f}, {-2.35f, 0.72f}};
            prism({rim[0], rim[1], rim[2], rim[3], rim[4], rim[5]}, s * 0.88f - 0.16f, s * 0.88f + 0.16f, track * 0.85f);
            for (int i = 0; near && i < 6; ++i) axle(-2.05f + float(i) * 0.42f, 0.34f), tube({-2.05f + float(i) * 0.42f, s * 1.02f, 0.34f}, {-2.05f + float(i) * 0.42f, s * 1.08f, 0.34f}, 0.32f, 0.29f, 9, i % 2 ? rubber : panzer);
            part = 0;
            if (near) block(1.4f, 2.55f, std::min(s * 0.55f, s * 0.95f), std::max(s * 0.55f, s * 0.95f), 0.88f, 1.6f, 2.35f, std::min(s * 0.55f, s * 0.95f), std::max(s * 0.55f, s * 0.95f), 1.0f, panzer);
        }
        block(1.1f, 2.6f, -0.52f, 0.52f, 0.7f, 1.1f, 2.45f, -0.38f, 0.38f, 1.42f, panzer, true);
        box(-2.6f, 1.15f, -0.95f, 0.95f, 0.78f, 1.38f, panzer, true);
        for (float x : {0.55f, -0.45f, -1.45f}) box(x - 0.18f, x + 0.2f, -0.85f, 0.85f, 1.38f, 1.52f, wood), box(x - 0.24f, x - 0.18f, -0.85f, 0.85f, 1.38f, 1.85f, panzerBrown);
    }
    void wagon(bool near) {                                     // the army's horse cart, drawn by two
        height = 1.2f;
        const Vec3 board{0.40f, 0.36f, 0.26f};
        block(-1.7f, 1.4f, -0.55f, 0.55f, 0.65f, -1.8f, 1.5f, -0.72f, 0.72f, 1.10f, board, true);
        prism({{-1.7f, 1.1f}, {0.9f, 1.1f}, {0.7f, 1.65f}, {-1.5f, 1.65f}}, -0.62f, 0.62f, canvas);
        for (float s : {-1.0f, 1.0f}) spoked(-1.1f, s * 0.82f, 0.55f, near ? 10 : 6, wood), spoked(1.05f, s * 0.82f, 0.45f, near ? 10 : 6, wood);
        tube({1.4f, 0, 0.6f}, {4.0f, 0, 0.8f}, 0.04f, 0.03f, 4, wood);
    }
    void kitchen(bool near) {                                   // the field kitchen, on a limber
        height = 1.2f;
        for (float s : {-1.0f, 1.0f}) spoked(-0.95f, s * 0.78f, 0.58f, near ? 10 : 6, wood), spoked(1.05f, s * 0.78f, 0.52f, near ? 10 : 6, wood);
        tube({-1.0f, 0, 0.75f}, {-1.0f, 0, 1.45f}, 0.55f, 0.58f, near ? 9 : 6, gunmetal), tube({-1.0f, 0, 1.45f}, {-1.0f, 0, 1.52f}, 0.60f, 0.45f, near ? 9 : 6, panzerBrown);
        tube({-0.35f, 0, 1.0f}, {-0.35f, 0, 2.35f}, 0.09f, 0.08f, 6, gunmetal);
        box(0.5f, 1.6f, -0.5f, 0.5f, 0.72f, 1.25f, {0.40f, 0.36f, 0.26f}, true), tube({-1.0f, 0, 0.6f}, {4.0f, 0, 0.8f}, 0.05f, 0.035f, 4, wood);
    }
    void bicycle(bool near) {
        height = 0.8f;
        for (float x : {-0.55f, 0.55f}) {
            axle(x, 0.34f);
            const int n = near ? 12 : 6;
            for (int i = 0; i < n; ++i) {
                const float a = 2 * kHalfTurn * float(i) / float(n), b = 2 * kHalfTurn * float(i + 1) / float(n);
                quad({x + std::cos(a) * 0.34f, 0, 0.34f + std::sin(a) * 0.34f}, {x + std::cos(b) * 0.34f, 0, 0.34f + std::sin(b) * 0.34f}, {x + std::cos(b) * 0.29f, 0, 0.34f + std::sin(b) * 0.29f}, {x + std::cos(a) * 0.29f, 0, 0.34f + std::sin(a) * 0.29f}, rubber, {x, 9, 0.34f});
            }
            part = 0;
        }
        for (auto [a, b] : {std::pair{Vec3{-0.55f, 0, 0.34f}, Vec3{-0.15f, 0, 0.85f}}, {Vec3{0.05f, 0, 0.32f}, Vec3{-0.15f, 0, 0.85f}}, {Vec3{0.05f, 0, 0.32f}, Vec3{0.42f, 0, 0.82f}}, {Vec3{-0.15f, 0, 0.80f}, Vec3{0.42f, 0, 0.82f}}, {Vec3{0.55f, 0, 0.34f}, Vec3{0.40f, 0, 0.98f}}}) tube(a, b, 0.02f, 0.02f, 4, gunmetal, false);
        tube({0.36f, -0.26f, 1.0f}, {0.36f, 0.26f, 1.0f}, 0.015f, 0.015f, 4, gunmetal), box(-0.28f, -0.04f, -0.07f, 0.07f, 0.87f, 0.92f, leather);
    }
    void cart(bool near) {                                      // taczanka: a light cart with a machine gun
        height = 1.1f;
        block(-1.5f, 1.3f, -0.5f, 0.5f, 0.62f, -1.6f, 1.4f, -0.65f, 0.65f, 1.05f, khakiDark, true);
        for (float s : {-1.0f, 1.0f}) spoked(-0.95f, s * 0.75f, 0.52f, near ? 10 : 6, wood), spoked(0.95f, s * 0.75f, 0.42f, near ? 10 : 6, wood);
        tube({1.3f, 0, 0.6f}, {3.6f, 0, 0.8f}, 0.04f, 0.03f, 4, wood);
        box(0.7f, 1.0f, -0.5f, 0.5f, 1.05f, 1.15f, wood);
        tube({-1.1f, 0, 1.35f}, {-2.0f, 0, 1.35f}, 0.05f, 0.04f, 5, gunmetal), box(-1.3f, -0.9f, -0.12f, 0.12f, 1.05f, 1.3f, gunmetal);
    }
    void limber(bool near) {
        height = 1.1f;
        for (float s : {-1.0f, 1.0f}) spoked(0, s * 0.75f, 0.65f, near ? 10 : 6, wood);
        box(-0.45f, 0.5f, -0.55f, 0.55f, 0.75f, 1.35f, khakiDark, true), tube({-0.8f, 0, 0.62f}, {3.0f, 0, 0.8f}, 0.05f, 0.04f, 4, wood);
    }
    void motorcycle(bool near) {                                // with sidecar
        height = 0.9f;
        const int n = near ? 9 : 6;
        for (float x : {-0.68f, 0.68f}) wheel(x, 0, 0.33f, 0.33f, 0.09f, n, rubber, panzer);
        wheel(-0.35f, -1.12f, 0.33f, 0.33f, 0.09f, n, rubber, panzer);
        block(-0.75f, 0.45f, -0.10f, 0.10f, 0.35f, -0.70f, 0.30f, -0.08f, 0.08f, 0.82f, panzer);
        tube({0.68f, 0, 0.35f}, {0.45f, 0, 1.0f}, 0.04f, 0.04f, 4, panzer), tube({0.42f, -0.35f, 1.0f}, {0.42f, 0.35f, 1.0f}, 0.02f, 0.02f, 4, gunmetal);
        block(-0.75f, 0.80f, -0.98f, -0.45f, 0.38f, -0.80f, 0.55f, -1.02f, -0.42f, 0.78f, panzer, true);
        if (near) wheel(-0.86f, -0.72f, 0.68f, 0.30f, 0.09f, n, rubber, panzer);
    }

    // ---- Guns ----------------------------------------------------------------------------------------------------
    // The muzzle points along x; a towed gun has its trail closed and is drawn turned round.
    void atGun(bool near, bool towed, bool german, Vec3 c, float barrel = 1.35f) {
        height = 0.9f;
        for (float s : {-1.0f, 1.0f}) {
            wheel(0, s * 0.72f, 0.36f, 0.36f, 0.14f, near ? 9 : 6, rubber, c);
            tube({0.05f, s * 0.12f, 0.42f}, towed ? Vec3{-2.1f, s * 0.05f, 0.35f} : Vec3{-1.85f, s * 1.0f, 0.06f}, 0.05f, 0.04f, 4, c);
        }
        for (float s : {-1.0f, 1.0f}) quad({0.22f, s * 0.05f, 0.28f}, {0.16f, s * 0.80f, 0.28f}, {-0.02f, s * 0.72f, german ? 1.02f : 1.10f}, {0.08f, s * 0.05f, german ? 1.08f : 1.10f}, c, {-1, 0, 0.6f});
        tube({-0.55f, 0, 0.68f}, {barrel, 0, 0.72f}, 0.045f, 0.035f, near ? 6 : 4, gunmetal), box(-0.75f, -0.25f, -0.08f, 0.08f, 0.56f, 0.76f, gunmetal, true);
    }
    void fieldGun(bool near, bool towed, bool heavy) {
        height = 1.3f;
        const Vec3 c = heavy ? panzer : olive;
        const float r = heavy ? 0.62f : 0.66f, h = heavy ? 1.05f : 0.98f;
        for (float s : {-1.0f, 1.0f}) {
            if (heavy) wheel(0, s * 0.95f, r, r, 0.16f, near ? 12 : 7, rubber, c);
            else spoked(0, s * 0.76f, r, near ? 12 : 7, khakiDark);
            if (heavy) tube({0, s * 0.18f, 0.66f}, towed ? Vec3{-3.3f, s * 0.08f, 0.5f} : Vec3{-3.0f, s * 1.35f, 0.08f}, 0.10f, 0.07f, 4, c);
            quad({0.35f, s * 0.12f, 0.45f}, {0.30f, s * (heavy ? 0.85f : 0.68f), 0.45f}, {0.12f, s * (heavy ? 0.85f : 0.68f), 1.50f}, {0.18f, s * 0.12f, 1.62f}, c, {-1, 0, 1});
        }
        if (!heavy) block(-2.6f, -0.1f, -0.16f, 0.16f, towed ? 0.42f : 0.0f, -2.6f, 0.0f, -0.12f, 0.12f, towed ? 0.60f : 0.72f, c, true);
        const float e = heavy ? 0.30f : 0.16f;                  // the barrel's slope
        const Vec3 b{-0.75f, 0, h - 0.75f * e}, m{heavy ? 1.9f : 2.1f, 0, h + (heavy ? 1.9f : 2.1f) * e};
        tube(b, m, heavy ? 0.12f : 0.085f, heavy ? 0.085f : 0.06f, near ? 7 : 5, c), tube(b + Vec3{0.1f, 0, -0.17f}, mix(b, m, 0.72f) + Vec3{0, 0, -0.17f}, 0.08f, 0.07f, 5, gunmetal);
        box(-0.95f, -0.55f, -0.15f, 0.15f, h - 0.42f, h + 0.02f, gunmetal, true);
    }
    // Any other gun: wheels, trail, barrel (how far the muzzle is in front of the wheels, its radius, its slope), shield.
    struct Piece { float r, track; bool spokes, split; float trail, barrel, cal, z, slope, shieldW, shieldH; Vec3 c; };
    void piece(const Piece& g, bool near, bool towed) {
        height = 1.3f;
        for (float s : {-1.0f, 1.0f}) {
            if (g.spokes) spoked(0, s * g.track, g.r, near ? 12 : 7, g.c * 0.9f);
            else wheel(0, s * g.track, g.r, g.r, 0.15f, near ? 12 : 7, rubber, g.c);
            if (g.split) tube({0, s * 0.16f, g.r + 0.05f}, towed ? Vec3{-g.trail, s * 0.07f, 0.5f} : Vec3{-g.trail * 0.93f, s * g.trail * 0.42f, 0.08f}, 0.095f, 0.07f, 4, g.c);
            if (g.shieldW > 0) quad({0.32f, s * 0.12f, g.z - 0.5f}, {0.28f, s * g.shieldW, g.z - 0.5f}, {0.10f, s * g.shieldW, g.z - 0.5f + g.shieldH}, {0.15f, s * 0.12f, g.z - 0.45f + g.shieldH}, g.c, {-1, 0, g.z});
        }
        if (!g.split) block(-g.trail, -0.05f, -0.17f, 0.17f, towed ? 0.42f : 0.0f, -g.trail, 0.0f, -0.12f, 0.12f, towed ? 0.60f : g.r + 0.05f, g.c, true);
        tube({0, -g.track, g.r}, {0, g.track, g.r}, 0.06f, 0.06f, 5, g.c);
        const float slope = towed ? 0 : g.slope, rear = -0.55f - g.cal * 3;
        const Vec3 b{rear, 0, g.z + rear * slope}, m{g.barrel, 0, g.z + g.barrel * slope};
        tube(b, m, g.cal * 1.35f, g.cal, near ? 7 : 5, g.c), tube(b + Vec3{0.1f, 0, -g.cal * 1.8f}, mix(b, m, 0.62f) + Vec3{0, 0, -g.cal * 1.8f}, g.cal * 0.9f, g.cal * 0.8f, 5, gunmetal);
        box(rear - 0.18f, rear + 0.25f, -g.cal * 1.7f, g.cal * 1.7f, b.z - g.cal * 2.2f, b.z + g.cal * 1.5f, gunmetal, true);
    }
    void flak(int kind, bool near, bool towed) {                // 0: German 20 mm; 1: Bofors 40 mm; 2: Soviet 76 mm
        height = 1.2f;
        const Vec3 c = kind == 0 ? panzer : kind == 1 ? olive : soviet;
        const float up = towed ? 0.35f : 0;
        if (kind == 0) {
            for (int k = 0; k < 3; ++k) { const float a = 2.1f * float(k); tube({0, 0, 0.28f + up}, {std::cos(a) * 0.95f, std::sin(a) * 0.95f, 0.05f + up}, 0.06f, 0.06f, 4, c); }
            if (towed) for (float s : {-1.0f, 1.0f}) wheel(0, s * 0.8f, 0.36f, 0.36f, 0.14f, near ? 9 : 6, rubber, c);
            if (towed) tube({0, 0, 0.45f}, {-1.9f, 0, 0.45f}, 0.05f, 0.04f, 4, c);
        } else {
            const float l = kind == 1 ? 2.0f : 1.7f;
            box(-l, l, -0.14f, 0.14f, 0.18f + up, 0.36f + up, c, true);
            if (!towed) box(-0.14f, 0.14f, -1.6f, 1.6f, 0.14f, 0.32f, c, true);
            for (float x : {-l + 0.3f, l - 0.3f}) tube({x, -0.75f, 0.38f}, {x, 0.75f, 0.38f}, 0.05f, 0.05f, 4, c);
            for (float x : {-l + 0.3f, l - 0.3f}) for (float s : {-1.0f, 1.0f}) wheel(x, s * 0.75f, 0.38f, 0.38f, 0.16f, near ? 9 : 6, rubber, c);
            if (towed) tube({-l, 0, 0.55f}, {-l - 1.3f, 0, 0.5f}, 0.05f, 0.04f, 4, c);
        }
        const float z = (kind == 0 ? 0.75f : 1.15f) + up, slope = towed ? 0.0f : kind == 0 ? 0.35f : kind == 1 ? 0.45f : 0.6f, len = kind == 0 ? 1.35f : kind == 1 ? 2.3f : 3.1f, cal = kind == 0 ? 0.03f : kind == 1 ? 0.045f : 0.075f;
        tube({0, 0, 0.25f + up}, {0, 0, z}, 0.22f, 0.14f, near ? 7 : 5, c);
        tube({-0.6f, 0, z - 0.6f * slope}, {len, 0, z + len * slope}, cal * 1.4f, cal, near ? 6 : 4, gunmetal), box(-0.75f, -0.1f, -0.12f, 0.12f, z - 0.35f, z + 0.05f, c, true);
        if (kind == 1) tube({len, 0, z + len * slope}, {len + 0.22f, 0, z + (len + 0.22f) * slope}, 0.05f, 0.10f, 6, gunmetal);
        if (kind != 2) for (float s : {-1.0f, 1.0f}) quad({0.3f, s * 0.1f, z - 0.3f}, {0.25f, s * 0.65f, z - 0.3f}, {0.1f, s * 0.6f, z + 0.45f}, {0.15f, s * 0.1f, z + 0.5f}, c, {-1, 0, z});
    }
    void maxim(bool near) {                                     // on its little wheels, with a shield
        height = 0.5f;
        for (float s : {-1.0f, 1.0f}) spoked(0, s * 0.26f, 0.22f, near ? 8 : 5, soviet), quad({0.16f, s * 0.03f, 0.22f}, {0.16f, s * 0.26f, 0.22f}, {0.10f, s * 0.26f, 0.70f}, {0.10f, s * 0.03f, 0.70f}, soviet, {-1, 0, 0.4f});
        tube({0, 0, 0.25f}, {-0.75f, 0, 0.03f}, 0.03f, 0.03f, 4, soviet), box(-0.35f, 0.1f, -0.05f, 0.05f, 0.38f, 0.52f, gunmetal, true);
        tube({0.1f, 0, 0.46f}, {0.85f, 0, 0.46f}, 0.055f, 0.055f, near ? 6 : 4, soviet);
    }
    void hmg(bool near, bool german) {
        height = 0.4f;
        Vec3 pivot{0, 0, 0.42f};
        for (Vec3 f : {Vec3{0.45f, 0.36f, 0}, Vec3{0.45f, -0.36f, 0}, Vec3{-0.65f, 0, 0}}) tube(pivot, f, 0.03f, 0.025f, 3, german ? panzer : olive, false);
        box(-0.35f, 0.20f, -0.05f, 0.05f, 0.42f, 0.54f, gunmetal, true);
        tube({0.2f, 0, 0.48f}, {0.85f, 0, 0.48f}, german ? 0.03f : 0.055f, german ? 0.025f : 0.055f, near ? 6 : 4, gunmetal);
        if (near) box(-0.12f, 0.08f, -0.28f, -0.10f, 0.05f, 0.24f, german ? panzer : olive);
    }
    void smallMortar(bool near) {                               // 50 mm, held by one man
        height = 0.4f;
        box(-0.14f, 0.14f, -0.12f, 0.12f, 0, 0.05f, gunmetal), tube({-0.05f, 0, 0.05f}, {0.22f, 0, 0.50f}, 0.035f, 0.035f, near ? 6 : 4, gunmetal);
    }
    void mortar(bool near) {
        height = 0.6f;
        box(-0.42f, -0.02f, -0.24f, 0.24f, 0, 0.06f, gunmetal);
        tube({-0.22f, 0, 0.08f}, {0.32f, 0, 1.12f}, 0.055f, 0.055f, near ? 7 : 4, gunmetal);
        for (float s : {-1.0f, 1.0f}) tube({0.22f, 0, 0.88f}, {0.62f, s * 0.30f, 0}, 0.02f, 0.02f, 3, gunmetal, false);
    }

    // ---- The armoured train --------------------------------------------------------------------------------------
    void bogies(float half, bool near, std::initializer_list<float> xs, float r) {
        for (float x : xs) for (float s : {-1.0f, 1.0f}) axle(x, r + 0.15f), tube({x, s * 0.70f, r + 0.15f}, {x, s * 0.82f, r + 0.15f}, r, r, near ? 9 : 5, gunmetal);
        part = 0;
        box(-half, half, -1.35f, 1.35f, 0.72f, 0.95f, gunmetal, true);
    }
    void stripes(float half, float y, float z0, float z1) {
        patch(-half * 0.9f, -half * 0.35f, z0, z1, y, sand), patch(-half * 0.25f, half * 0.2f, z0, z1, y, darkBrown), patch(half * 0.35f, half * 0.85f, z0, z1, y, sand);
    }
    void trainGuns(bool near) {
        height = 2.4f;
        bogies(5.2f, near, {-4.0f, -2.6f, 2.6f, 4.0f}, 0.42f);
        block(-5.2f, 5.2f, -1.42f, 1.42f, 0.55f, -5.1f, 5.1f, -1.42f, 1.42f, 2.05f, olive);
        block(-1.7f, 1.7f, -1.42f, 1.42f, 2.05f, -1.6f, 1.6f, -1.1f, 1.1f, 3.05f, olive);
        tube({0, 0, 3.05f}, {0, 0, 3.55f}, 0.55f, 0.5f, 8, olive);
        stripes(5.0f, 1.43f, 0.8f, 2.0f);
        if (near) for (float x : {-2.2f, 0.0f, 2.2f}) for (float s : {-1.0f, 1.0f}) tube({x, s * 1.4f, 1.6f}, {x, s * 1.95f, 1.6f}, 0.05f, 0.05f, 5, gunmetal);
    }
    void trainTurret(bool near) {
        height = 1;
        tube({0, 0, 0}, {0, 0, 0.95f}, 1.25f, 1.10f, 10, olive), tube({0, 0, 0.95f}, {0, 0, 1.15f}, 1.10f, 0.5f, 10, olive);
        tube({1.0f, 0, 0.52f}, {2.9f, 0, 0.62f}, 0.10f, 0.075f, 6, gunmetal);
        if (near) patch(-0.6f, 0.5f, 0.1f, 0.9f, 1.18f, sand);
    }
    void trainAssault(bool near) {
        height = 2.4f;
        bogies(4.6f, near, {-3.4f, -2.2f, 2.2f, 3.4f}, 0.42f);
        block(-4.6f, 4.6f, -1.45f, 1.45f, 0.55f, -4.5f, 4.5f, -1.45f, 1.45f, 2.55f, olive);
        block(-4.5f, 4.5f, -1.45f, 1.45f, 2.55f, -4.3f, 4.3f, -0.9f, 0.9f, 3.0f, olive);
        stripes(4.4f, 1.46f, 0.8f, 2.5f);
        tube({2.6f, 0, 3.0f}, {2.6f, 0, 3.5f}, 0.5f, 0.45f, 8, olive);
        for (float s : {-1.0f, 1.0f}) quad({-0.5f, s * 1.465f, 0.8f}, {0.5f, s * 1.465f, 0.8f}, {0.5f, s * 1.465f, 2.3f}, {-0.5f, s * 1.465f, 2.3f}, darkBrown, {0, 0, 1.5f});
        if (near) tube({-3.5f, 0, 2.9f}, {-3.5f, 0, 5.2f}, 0.03f, 0.02f, 3, gunmetal, false);
    }
    void trainEngine(bool near) {
        height = 2.4f;
        bogies(5.0f, near, {-3.8f, -2.2f, -0.6f, 1.0f, 3.4f}, 0.55f);
        block(-5.0f, 5.0f, -1.40f, 1.40f, 0.55f, -4.9f, 4.7f, -1.30f, 1.30f, 2.7f, olive);
        block(-1.5f, 4.7f, -1.30f, 1.30f, 2.7f, -1.5f, 4.5f, -0.6f, 0.6f, 3.35f, olive), block(-4.9f, -1.5f, -1.30f, 1.30f, 2.7f, -4.8f, -1.6f, -1.1f, 1.1f, 3.55f, olive);
        stripes(4.6f, 1.38f, 0.9f, 2.6f);
        tube({3.6f, 0, 3.3f}, {3.6f, 0, 3.95f}, 0.30f, 0.34f, 8, gunmetal);
    }
    void trainFlat(bool near) {
        height = 2;
        bogies(4.2f, near, {-2.9f, 2.9f}, 0.42f);
        box(-4.2f, 4.2f, -1.35f, 1.35f, 0.95f, 1.10f, wood);
        for (float x : {-2.5f, 0.3f, 2.2f}) box(x, x + 1.6f, -0.9f, 0.9f, 1.1f, 1.5f, mix(wood, gunmetal, 0.4f));           // rails and sleepers
    }

    // ---- On the ground -------------------------------------------------------------------------------------------
    void berm(float r, float h, float w, float from, float to, int n, bool near) {      // earth thrown up in an arc
        height = 0.01f;
        for (int i = 0; i < n; ++i) {
            float s = from + (to - from) * float(i) / float(n), t = from + (to - from) * float(i + 1) / float(n);
            auto p = [&](float a, float k, float z) { return Vec3{std::cos(a) * k, std::sin(a) * k, z}; };
            float hs = h * (i == 0 ? 0.35f : 1), ht = h * (i == n - 1 ? 0.35f : 1);
            quad(p(s, r + w, -0.25f), p(t, r + w, -0.25f), p(t, r, ht), p(s, r, hs), earth, {0, 0, -1}), quad(p(s, r - w * 0.7f, -0.1f), p(t, r - w * 0.7f, -0.1f), p(t, r, ht), p(s, r, hs), earth * 0.8f, p((s + t) / 2, r, -1));
        }
        (void)near;
    }
    void crater(bool near) {                                    // radius 1; mostly a dark patch with a raised rim
        height = 0.01f;
        const int n = near ? 9 : 6;
        for (int i = 0; i < n; ++i) {
            float s = 2 * kHalfTurn * float(i) / float(n), t = 2 * kHalfTurn * float(i + 1) / float(n);
            auto k = [&](int j) { return 0.85f + 0.3f * float((j % n * 7) % 5) / 5; };
            auto p = [&](float a, float q, float z) { return Vec3{std::cos(a) * q, std::sin(a) * q, z}; };
            tri({0, 0, 0.05f}, p(s, 0.6f, 0.13f), p(t, 0.6f, 0.13f), earth * 0.55f, {0, 0, -1});
            quad(p(s, 0.6f, 0.13f), p(t, 0.6f, 0.13f), p(t, k(i + 1), 0.10f), p(s, k(i), 0.10f), earth * 0.80f, {0, 0, -1});
            quad(p(s, k(i), 0.10f), p(t, k(i + 1), 0.10f), p(t, 1.5f * k(i + 1), -0.12f), p(s, 1.5f * k(i), -0.12f), earth * 1.0f, {0, 0, -1});
        }
    }
    // A wing or tail surface between two chords, dark above and pale below.
    void surface(Vec3 a, Vec3 b, Vec3 c, Vec3 d, float thick, Vec3 above, Vec3 below) {      // root front, root rear, tip rear, tip front
        const Vec3 up{0, 0, thick}, m = (a + b + c + d) * 0.25f;
        quad(a + up, b + up, c + up, d + up, above, m), quad(a - up, b - up, c - up, d - up, below, m);
        quad(a + up, d + up, d - up, a - up, above, m), quad(b + up, c + up, c - up, b - up, above, m), quad(d + up, c + up, c - up, d - up, above, m);
    }
    void ju87(bool near) {                                      // Ju 87 B: 11.1 m long, 13.8 m across, its wings bent, its wheels in trousers
        height = 0.01f;
        const Vec3 green{0.29f, 0.35f, 0.26f}, dark{0.21f, 0.26f, 0.21f}, blue{0.58f, 0.68f, 0.74f}, glass{0.45f, 0.55f, 0.60f};
        const int n = near ? 8 : 5;
        tube({-0.6f, 0, 0}, {2.6f, 0, -0.05f}, 0.72f, 0.66f, n, green), tube({2.6f, 0, -0.05f}, {4.1f, 0, -0.12f}, 0.66f, 0.42f, n, dark), tube({-6.6f, 0, 0.25f}, {-0.6f, 0, 0}, 0.16f, 0.72f, n, green);
        if (near) block(2.7f, 4.0f, -0.32f, 0.32f, -0.95f, 2.5f, 4.0f, -0.38f, 0.38f, -0.4f, dark, true);                       // the radiator under the nose
        block(-2.3f, 1.3f, -0.42f, 0.42f, 0.5f, -1.9f, 0.7f, -0.30f, 0.30f, 1.15f, glass);
        for (float s : {-1.0f, 1.0f}) {
            const Vec3 a{1.9f, s * 0.5f, -0.35f}, b{-1.5f, s * 0.5f, -0.35f}, c{-1.45f, s * 2.3f, -0.85f}, d{1.75f, s * 2.3f, -0.85f}, e{-1.0f, s * 6.9f, 0.15f}, f{0.75f, s * 6.9f, 0.15f};
            surface(a, b, c, d, 0.13f, green, blue), surface(d, c, e, f, 0.09f, dark, blue);
            if (near) {
                const Vec3 w = mix(mix(c, e, 0.62f), mix(d, f, 0.62f), 0.5f) + Vec3{0, 0, 0.115f};                        // the cross on the wing
                for (auto [k, col, up] : {std::tuple{1.0f, white, 0.0f}, {0.62f, gunmetal, 0.02f}}) for (bool along : {false, true}) {
                    const float l = 0.62f * (along ? 1.0f : k * 0.42f), o = 0.62f * (along ? k * 0.42f : 1.0f);
                    quad(w + Vec3{l, -o, up - o * s * 0.22f}, w + Vec3{-l, -o, up - o * s * 0.22f}, w + Vec3{-l, o, up + o * s * 0.22f}, w + Vec3{l, o, up + o * s * 0.22f}, col, {w.x, w.y, -9});
                }
            }
            block(-0.2f, 1.6f, s * 2.3f - 0.20f, s * 2.3f + 0.20f, -2.05f, -0.4f, 1.5f, s * 2.3f - 0.16f, s * 2.3f + 0.16f, -0.85f, green, true);
            surface({-5.2f, s * 0.1f, 0.35f}, {-6.6f, s * 0.1f, 0.35f}, {-6.5f, s * 2.4f, 0.35f}, {-5.6f, s * 2.4f, 0.35f}, 0.05f, green, blue);
            if (near) cross_(-3.2f, s * 0.47f, 0.12f, 0.62f, true);
        }
        prism({{-5.3f, 0.4f}, {-6.7f, 0.3f}, {-6.8f, 1.75f}, {-6.0f, 1.8f}}, -0.05f, 0.05f, dark);
        tube({4.1f, 0, -0.12f}, {4.6f, 0, -0.12f}, 0.30f, 0.05f, n, dark);
        part = kScrew, ax = 0, az = -0.12f;
        for (int i = 0; i < 3; ++i) {
            const float t = 2 * kHalfTurn * float(i) / 3, c = std::cos(t), s = std::sin(t);
            quad({4.25f, -s * 0.14f, -0.12f + c * 0.14f}, {4.3f, c * 1.65f - s * 0.1f, -0.12f + s * 1.65f + c * 0.1f}, {4.3f, c * 1.65f + s * 0.1f, -0.12f + s * 1.65f - c * 0.1f}, {4.25f, s * 0.14f, -0.12f - c * 0.14f}, gunmetal, {0, 0, 0});
        }
        part = 0;
    }
    void bomb() {
        height = 0.01f;
        const Vec3 c{0.30f, 0.33f, 0.31f};
        tube({-0.5f, 0, 0}, {0.45f, 0, 0}, 0.19f, 0.19f, 6, c), tube({0.45f, 0, 0}, {0.85f, 0, 0}, 0.19f, 0.03f, 6, c), tube({-1.05f, 0, 0}, {-0.5f, 0, 0}, 0.05f, 0.19f, 6, c);
        for (int i = 0; i < 2; ++i) quad({-1.1f, i ? 0.26f : 0, i ? 0 : 0.26f}, {-0.7f, i ? 0.26f : 0, i ? 0 : 0.26f}, {-0.7f, i ? -0.26f : 0, i ? 0 : -0.26f}, {-1.1f, i ? -0.26f : 0, i ? 0 : -0.26f}, c, {0, -1, -1});
    }
    void crates() {
        height = 0.6f;
        const Vec3 wood{0.40f, 0.34f, 0.23f};
        box(-0.5f, 0.1f, -0.35f, 0.35f, 0, 0.3f, wood), box(-0.45f, 0.05f, -0.3f, 0.3f, 0.3f, 0.6f, wood * 1.1f), box(0.25f, 0.8f, -0.2f, 0.5f, 0, 0.3f, wood * 0.9f);
    }
    void stack() {                                              // rifles stood together
        height = 0.8f;
        for (int i = 0; i < 5; ++i) { float a = 2 * kHalfTurn * float(i) / 5; tube({std::cos(a) * 0.4f, std::sin(a) * 0.4f, 0}, {-std::cos(a) * 0.05f, -std::sin(a) * 0.05f, 1.15f}, 0.03f, 0.015f, 3, i % 2 ? wood : gunmetal, false); }
    }
};

// ---- Poses ----------------------------------------------------------------------------------------------------------
struct Mat { Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}; };                              // columns
Vec3 operator*(const Mat& m, Vec3 v) { return m.x * v.x + m.y * v.y + m.z * v.z; }
Mat operator*(const Mat& a, const Mat& b) { return {a * b.x, a * b.y, a * b.z}; }
Mat pitch(float a) { return {{std::cos(a), 0, -std::sin(a)}, {0, 1, 0}, {std::sin(a), 0, std::cos(a)}}; }     // positive leans forward
Mat roll(float a) { return {{1, 0, 0}, {0, std::cos(a), std::sin(a)}, {0, -std::sin(a), std::cos(a)}}; }
Mat yaw(float a) { return {{std::cos(a), std::sin(a), 0}, {-std::sin(a), std::cos(a), 0}, {0, 0, 1}}; }
Bone bone(const Mat& r, Vec3 from, Vec3 to) {                   // turns about `from`, then moves it to `to`
    Vec3 t = to - r * from;
    return {{r.x.x, r.y.x, r.z.x, t.x, r.x.y, r.y.y, r.z.y, t.y, r.x.z, r.y.z, r.z.z, t.z}};
}
// Two straight pieces from a to b, bending towards `hint`. Each hangs straight down from its pivot at rest.
void limb(Bone* out, Vec3 restA, Vec3 restJoint, Vec3 a, Vec3 b, float l1, float l2, Vec3 hint, Vec3 front) {
    Vec3 d = b - a;
    float l = std::clamp(length(d), std::fabs(l1 - l2) + 0.01f, l1 + l2 - 0.002f);
    d = unit(d);
    float k = (l1 * l1 + l * l - l2 * l2) / (2 * l), h = std::sqrt(std::max(0.0f, l1 * l1 - k * k));
    Vec3 joint = a + d * k + unit(hint - d * dot(hint, d)) * h, end = a + d * l;
    auto turn = [&](Vec3 p, Vec3 q) {
        Mat m;
        m.z = unit(p - q), m.y = unit(cross(m.z, front)), m.x = cross(m.y, m.z);
        return m;
    };
    out[0] = bone(turn(a, joint), restA, a), out[1] = bone(turn(joint, end), restJoint, joint);
}

struct Pose {                                                   // a man; positions in his own space
    Vec3 root{0, 0, 0.90f};                                     // the hips
    float lean = 0, tip = 0, twist = 0, nod = 0;
    Vec3 handL{0.08f, 0.24f, 0.85f}, handR{0.08f, -0.24f, 0.85f};
    Vec3 footL{0, 0.11f, 0}, footR{0, -0.11f, 0}, kneeL{1, 0, 0.1f}, kneeR{1, 0, 0.1f}, elbows{-0.6f, 0, -0.6f};
    Vec3 gun{-0.17f, -0.05f, 1.15f}, aim{0.1f, 0.2f, 1};        // slung on the back
    bool hold = false;                                          // hands follow the weapon
};
Pose mix(const Pose& a, const Pose& b, float k) {
    Pose p = k < 0.5f ? a : b;
    auto m = [&](Vec3 Pose::* f) { p.*f = mix(a.*f, b.*f, k); };
    m(&Pose::root), m(&Pose::handL), m(&Pose::handR), m(&Pose::footL), m(&Pose::footR), m(&Pose::kneeL), m(&Pose::kneeR), m(&Pose::elbows), m(&Pose::gun), m(&Pose::aim);
    auto f = [&](float Pose::* q) { p.*q = a.*q * (1 - k) + b.*q * k; };
    f(&Pose::lean), f(&Pose::tip), f(&Pose::twist), f(&Pose::nod);
    return p;
}
void solve(const Pose& p, Bone* b) {
    const Vec3 hips{0, 0, 0.90f}, neck{0, 0, 1.45f};
    Mat t = yaw(p.twist) * pitch(p.lean) * roll(p.tip);
    auto body = [&](Vec3 v) { return p.root + t * (v - hips); };
    b[0] = bone(t, hips, p.root), b[1] = bone(t * pitch(p.nod - p.lean * 0.55f), neck, body(neck));
    Mat g;
    g.x = unit(p.aim), g.y = unit(cross(std::fabs(g.x.z) > 0.9f ? Vec3{-1, 0, 0} : Vec3{0, 0, 1}, g.x)), g.z = cross(g.x, g.y);
    b[10] = bone(g, {0, 0, 0}, p.gun), b[11] = b[0];
    Vec3 front = t * Vec3{1, 0, 0};
    for (int s = 0; s < 2; ++s) {
        const float y = s ? -1.0f : 1.0f;
        Vec3 hand = p.hold ? (s ? p.gun + g * Vec3{-0.05f, -0.02f, -0.03f} : p.gun + g * Vec3{0.36f, 0.02f, -0.02f}) : s ? p.handR : p.handL;
        Vec3 e{p.elbows.x, p.elbows.y + y * 0.5f, p.elbows.z};
        limb(b + 2 + s * 2, {0, y * 0.21f, 1.42f}, {0, y * 0.21f, 1.12f}, body({0, y * 0.21f, 1.41f}), hand, 0.30f, 0.27f, e, front);
        limb(b + 6 + s * 2, {0, y * 0.10f, 0.92f}, {0, y * 0.10f, 0.46f}, body({0, y * 0.10f, 0.91f}), s ? p.footR : p.footL, 0.46f, 0.46f, s ? p.kneeR : p.kneeL, front);
    }
}
Pose walking(float a, float stride, float lift, float height, float lean, bool armed) {
    Pose p;
    auto foot = [&](float q) { return Vec3{-stride * std::cos(q), 0, std::max(0.0f, std::sin(q)) * lift}; };
    p.footL = foot(a) + Vec3{0, 0.10f, 0}, p.footR = foot(a + kHalfTurn) + Vec3{0, -0.10f, 0};
    p.root = {0, 0, height + 0.02f * std::cos(2 * a)}, p.lean = lean;
    p.handL = {0.05f + 0.24f * std::cos(a), 0.25f, 0.92f}, p.handR = {0.05f - 0.24f * std::cos(a), -0.25f, 0.92f};
    if (armed) p.hold = true, p.gun = {0.20f, -0.14f, 1.02f + (height - 0.88f)}, p.aim = {0.55f, 0.70f, 0.42f};
    return p;
}
Pose posture(Clip c, float a) {                                 // a runs from 0 to 2 pi over the clip
    Pose p;
    const float breath = std::sin(a);
    switch (c) {
    case Stand: p.root.x = 0.015f * breath, p.footL = {0.05f, 0.16f, 0}, p.footR = {-0.05f, -0.14f, 0}, p.twist = 0.12f * breath, p.hold = true, p.gun = {0.18f, -0.18f, 0.98f}, p.aim = {0.35f, 0.55f, 0.75f}; break;
    case Observe: p.footL = {0.10f, 0.15f, 0}, p.footR = {-0.08f, -0.14f, 0}, p.handL = {0.16f, 0.07f, 1.60f}, p.handR = {0.16f, -0.07f, 1.60f}, p.twist = 0.35f * breath; break;
    case March: p = walking(a, 0.36f, 0.14f, 0.87f, 0.06f, false); break;
    case Advance: p = walking(a, 0.38f, 0.16f, 0.84f, 0.20f, true); break;
    case Run: p = walking(a, 0.55f, 0.32f, 0.76f, 0.55f, true), p.gun = {0.42f, -0.14f, 0.92f}; break;
    case Kneel: p.root = {0, 0, 0.50f}, p.lean = 0.15f, p.footL = {0.38f, 0.14f, 0}, p.footR = {-0.45f, -0.12f, 0.08f}, p.kneeR = {1, 0, -1}, p.hold = true, p.gun = {0.27f, -0.10f, 1.02f}, p.aim = {1, 0, 0.0f}; break;
    case Prone: p.root = {-0.35f, 0, 0.13f}, p.lean = 1.28f, p.nod = -0.45f, p.footL = {-1.22f, 0.28f, 0.05f}, p.footR = {-1.22f, -0.24f, 0.05f}, p.kneeL = {0, 0.5f, 1}, p.kneeR = {0, -0.5f, 1}, p.elbows = {0.3f, 0, -1}, p.hold = true, p.gun = {0.42f, -0.08f, 0.34f}, p.aim = {1, 0, 0}; break;
    case Hug: p.root = {-0.35f, 0, 0.10f}, p.lean = 1.50f, p.nod = 0.25f, p.footL = {-1.22f, 0.20f, 0.05f}, p.footR = {-1.15f, -0.30f, 0.05f}, p.kneeL = {0, 0.5f, 1}, p.kneeR = {0, -0.5f, 1}, p.handL = {0.42f, 0.20f, 0.06f}, p.handR = {0.40f, -0.20f, 0.06f}, p.elbows = {0.3f, 0, 0}, p.gun = {0.35f, -0.40f, 0.06f}, p.aim = {1, 0.1f, 0}; break;
    case SitDown: p.root = {0, 0, 0.12f}, p.lean = 0.10f + 0.03f * breath, p.footL = {0.62f, 0.16f, 0}, p.footR = {0.55f, -0.18f, 0}, p.kneeL = p.kneeR = {0.2f, 0, 1}, p.hold = true, p.gun = {0.25f, -0.18f, 0.52f}, p.aim = {0.15f, 1, 0.25f}; break;
    case Ride: p.root = {0, 0, 1.66f + 0.035f * std::cos(2 * a)}, p.lean = 0.08f, p.footL = {0.10f, 0.34f, 0.86f}, p.footR = {0.10f, -0.34f, 0.86f}, p.kneeL = {1, 0.4f, 0}, p.kneeR = {1, -0.4f, 0}, p.handL = {0.42f, 0.07f, 1.78f}, p.handR = {0.40f, -0.07f, 1.78f}, p.gun = {-0.18f, -0.05f, 1.92f}; break;
    case Drive: p.root = {-0.15f, 0, 0.86f}, p.lean = 0.22f, p.footL = {0.12f, 0.20f, 0.30f}, p.footR = {0.12f, -0.20f, 0.30f}, p.handL = {0.40f, 0.30f, 1.02f}, p.handR = {0.40f, -0.30f, 1.02f}, p.gun = {-0.32f, -0.05f, 1.12f}; break;
    case HandsUp: p.root.x = 0.01f * breath, p.footL = {0.04f, 0.13f, 0}, p.footR = {-0.03f, -0.13f, 0}, p.nod = 0.25f, p.handL = {0.06f, 0.26f, 1.86f}, p.handR = {0.06f, -0.26f, 1.86f}, p.elbows = {0.2f, 0, 0}; break;
    case Captive: p = walking(a, 0.33f, 0.12f, 0.87f, 0.10f, false), p.nod = 0.3f, p.handL = {0.02f, 0.13f, 1.72f}, p.handR = {0.02f, -0.13f, 1.72f}, p.elbows = {0.1f, 0, -0.1f}; break;
    case Pedal: {
        auto foot = [&](float q) { return Vec3{0.05f + 0.16f * std::cos(q), 0, 0.34f + 0.16f * std::sin(q)}; };
        p.root = {-0.16f, 0, 0.98f}, p.lean = 0.35f, p.footL = foot(-a) + Vec3{0, 0.10f, -0.05f}, p.footR = foot(-a + kHalfTurn) + Vec3{0, -0.10f, -0.05f}, p.handL = {0.36f, 0.22f, 1.02f}, p.handR = {0.36f, -0.22f, 1.02f}, p.gun = {-0.34f, -0.05f, 1.2f};
        break;
    }
    case Serve: p.root = {0, 0, 0.45f}, p.lean = 0.28f, p.footL = {0.30f, 0.16f, 0}, p.footR = {-0.42f, -0.14f, 0.08f}, p.kneeR = {1, 0, -1}, p.handL = {0.48f, 0.12f, 0.72f}, p.handR = {0.48f, -0.12f, 0.74f}, p.gun = {-0.22f, -0.05f, 0.7f}; break;
    case Load: p.root = {0, 0, 0.82f}, p.lean = 0.45f + 0.18f * breath, p.footL = {0.28f, 0.14f, 0}, p.footR = {-0.22f, -0.14f, 0}, p.handL = {0.58f, 0.10f, 0.95f + 0.1f * breath}, p.handR = {0.50f, -0.10f, 0.92f + 0.1f * breath}, p.gun = {-0.20f, -0.05f, 1.1f}; break;
    default: break;
    }
    return p;
}
Pose lying(Clip c) {
    Pose p;
    if (c == FallBack_) p.root = {-0.2f, 0, 0.12f}, p.lean = -1.52f, p.nod = -0.6f, p.footL = {0.68f, 0.24f, 0.03f}, p.footR = {0.55f, -0.30f, 0.03f}, p.kneeL = {0, 0.4f, 1}, p.kneeR = {0, -0.2f, 1}, p.handL = {-0.75f, 0.72f, 0.04f}, p.handR = {-0.35f, -0.62f, 0.04f}, p.elbows = {0, 0, -0.2f}, p.gun = {0.1f, -0.85f, 0.05f}, p.aim = {0.8f, 0.5f, 0};
    else if (c == FallFront) p.root = {0.1f, 0, 0.12f}, p.lean = 1.55f, p.nod = 0.5f, p.footL = {-0.78f, 0.22f, 0.03f}, p.footR = {-0.70f, -0.20f, 0.03f}, p.kneeL = {0, 0.6f, 0.4f}, p.kneeR = {0, -0.6f, 0.4f}, p.handL = {1.0f, 0.35f, 0.04f}, p.handR = {0.25f, -0.55f, 0.04f}, p.elbows = {0, 0, 0.1f}, p.gun = {0.7f, -0.55f, 0.05f}, p.aim = {1, -0.6f, 0};
    else p.root = {0, 0, 0.17f}, p.lean = 1.45f, p.tip = 1.2f, p.nod = 0.4f, p.footL = {-0.40f, 0.35f, 0.05f}, p.footR = {-0.62f, 0.05f, 0.05f}, p.kneeL = {0.5f, 0.8f, 0}, p.kneeR = {0.7f, 0.5f, 0}, p.handL = {0.55f, 0.50f, 0.06f}, p.handR = {0.75f, 0.25f, 0.06f}, p.elbows = {0, 0.3f, 0}, p.gun = {0.3f, 0.9f, 0.05f}, p.aim = {1, 0.3f, 0};
    return p;
}

void horsePose(Clip c, float a, Bone* b) {
    float stride = 0, lift = 0, neck = 0, head = 0, bob = 0, gait[4] = {0, 0, 0, 0};           // left front, right front, left hind, right hind
    if (c == HorseWalk) stride = 0.34f, lift = 0.16f, bob = 0.015f, gait[0] = 0.25f, gait[1] = 0.75f, gait[2] = 0, gait[3] = 0.5f;
    if (c == HorseTrot) stride = 0.48f, lift = 0.28f, bob = 0.05f, gait[1] = gait[2] = 0.5f;
    if (c == HorseGallop) stride = 0.72f, lift = 0.36f, bob = 0.08f, neck = 0.25f, gait[0] = 0.60f, gait[1] = 0.45f, gait[2] = 0.10f, gait[3] = 0;
    if (c == HorseStand) neck = 0.35f + 0.55f * std::sin(a), head = -0.15f;
    float down = c == HorseFall ? std::min(1.0f, a / 5.2f) : 0;
    down *= down;
    const Vec3 mid{0, 0, 1.26f};
    Vec3 root{0, 0, 1.24f + bob * std::cos((c == HorseGallop ? 1.0f : 2.0f) * a)};
    Mat t = pitch(c == HorseGallop ? 0.07f * std::sin(a) : 0) * roll(down * 1.45f);
    root.z = root.z * (1 - down) + 0.30f * down;
    auto body = [&](Vec3 v) { return root + t * (v - mid); };
    const Vec3 n{0.60f, 0, 1.40f}, h{1.00f, 0, 1.90f};
    Mat tn = t * pitch(neck + 0.05f * std::sin(2 * a) + down * 0.5f), th = tn * pitch(head);
    b[0] = bone(t, mid, root), b[1] = bone(tn, n, body(n)), b[2] = bone(th, h, body(n) + tn * (h - n));
    b[11] = bone(t * pitch(0.15f + stride * 0.6f), {-0.82f, 0, 1.40f}, body({-0.82f, 0, 1.40f}));
    for (int k = 0; k < 4; ++k) {
        const float y = k % 2 ? -0.15f : 0.15f, x = k < 2 ? 0.52f : -0.60f, q = a + gait[k] * 2 * kHalfTurn;
        Vec3 foot{x - stride * std::cos(q), y, std::max(0.0f, std::sin(q)) * lift};
        if (down > 0) foot = mix(foot, Vec3{x + (k < 2 ? 0.25f : -0.2f), -0.95f, 0.08f + 0.1f * float(k % 2)}, down);
        limb(b + 3 + k * 2, {x, y, 1.18f}, {x, y, 0.60f}, body({x, y, 1.18f}), foot, 0.58f, 0.60f, {k < 2 ? 1.0f : -1.0f, 0, 0.1f}, t * Vec3{1, 0, 0});
    }
}
}  // namespace

Models::Models() {
    Builder b{vertices};
    for (int m = 0; m < kModels; ++m) for (int far = 0; far < 2; ++far) {
        const bool near = !far;
        auto first = uint32_t(vertices.size());
        b.part = 0, b.at = {0, 0, 0};
        if (man(Model(m))) b.soldier(m / 3, m % 3 == 2 ? 0 : m % 3 + 1, near);
        else switch (Model(m)) {
        case Horse: case HorseDraught: b.horse(near); break;
        case Pz1: b.panzer1(near, false); break;
        case PzCommand: b.panzer1(near, true); break;
        case Pz1Turret: b.panzer1Turret(near); break;
        case Pz2: b.panzer2(near); break;
        case Pz2Turret: b.panzer2Turret(near); break;
        case Pz4: b.panzer4(near); break;
        case Pz4Turret: b.panzer4Turret(near); break;
        case Car222: b.car222(near); break;
        case Car222Turret: b.car222Turret(near); break;
        case Tks: b.tks(near, false); break;
        case Wz34: b.wz34(near); break;
        case Wz34Turret: b.wz34Turret(near); break;
        // Measures from the usual tables, from memory; rounded.
        case Pz3: b.tank({5.4f, 2.91f, 0.38f, 1.0f, 6, 0.26f, panzer, -1.1f, 1.5f, 1.62f, 0.05f, 1.45f}, near), b.turretCross(0.2f, 1.36f, 1.33f, 0.09f); break;
        case Pz3Turret: b.turret({0.85f, 1.0f, 0.82f, 0.60f, 0.24f, 1.75f, 0.04f, 0.22f, panzer, false, 0.24f}, near); if (near) b.turretCross(-0.2f, 0.73f, 0.28f, 0.33f); break;
        case Pz35: b.tank({4.9f, 2.1f, 0.33f, 0.95f, 8, 0.19f, panzer, -0.7f, 1.35f, 1.50f, 0.03f, 1.40f}, near), b.turretCross(0.2f, 0.98f, 1.24f, 0.06f); break;
        case Pz35Turret: b.turret({0.7f, 0.75f, 0.68f, 0.52f, 0.12f, 1.55f, 0.035f, 0.30f, panzer, true, 0.20f}, near); break;
        case Pz38: b.tank({4.6f, 2.14f, 0.32f, 0.92f, 4, 0.38f, panzer, -0.75f, 1.30f, 1.46f, 0.03f, 1.38f}, near), b.turretCross(0.2f, 1.0f, 1.20f, 0.06f); break;
        case Pz38Turret: b.turret({0.7f, 0.95f, 0.70f, 0.52f, 0.12f, 1.60f, 0.035f, 0.28f, panzer, true, 0.20f}, near); break;
        case Tk3: b.tks(near, true); break;
        case Tp7: b.tank({4.6f, 2.4f, 0.30f, 0.88f, 8, 0.17f, olive, -0.95f, 1.15f, 1.42f, 0.10f, 1.52f}, near), b.sidePatches(-0.8f, 0.8f, 0.95f, 1.38f, 1.13f); break;
        case Tp7Turret: b.turret({0.72f, 1.05f, 0.66f, 0.55f, 0.18f, 1.75f, 0.035f, -0.26f, olive, false, 0}, near); break;
        case VickersTwin: case Vickers47: b.tank({4.56f, 2.41f, 0.30f, 0.86f, 8, 0.17f, olive, -0.85f, 1.05f, 1.38f, 0.08f, 1.36f}, near), b.sidePatches(-0.7f, 0.7f, 0.92f, 1.34f, 1.15f); break;
        case VickersTwinTurret: b.turret({0.5f, 0.5f, 0.50f, 0.55f, 0.06f, 0.95f, 0.045f, 0, olive, true, 0}, near); break;
        case Vickers47Turret: b.turret({0.7f, 0.95f, 0.68f, 0.52f, 0.12f, 1.35f, 0.045f, -0.24f, olive, true, 0}, near); break;
        case T26: b.tank({4.62f, 2.44f, 0.30f, 0.86f, 8, 0.17f, soviet, -0.9f, 1.05f, 1.40f, 0.05f, 1.36f}, near); break;
        case T26Turret: b.turret({0.75f, 1.15f, 0.70f, 0.55f, 0.10f, 1.80f, 0.035f, -0.22f, soviet, true, 0}, near); break;
        case Bt7: b.tank({5.66f, 2.29f, 0.30f, 0.95f, 4, 0.40f, soviet, -0.6f, 1.05f, 1.42f, 0.20f, 1.40f}, near); break;
        case Bt7Turret: b.turret({0.75f, 1.15f, 0.72f, 0.58f, 0.22f, 1.85f, 0.035f, -0.22f, soviet, true, 0}, near); break;
        case T28: b.tank({7.44f, 2.87f, 0.40f, 1.05f, 12, 0.17f, soviet, -1.5f, 1.7f, 1.75f, 0.03f, 1.55f}, near); break;
        case T28Turret: b.turret({1.0f, 1.45f, 0.95f, 0.62f, 0.06f, 1.65f, 0.075f, -0.4f, soviet, true, 0}, near); break;
        case T28Small: b.turret({0.45f, 0.45f, 0.42f, 0.45f, 0.06f, 0.85f, 0.025f, 0, soviet, true, 0}, near); break;
        case T37: b.tank({3.75f, 2.1f, 0.28f, 0.72f, 4, 0.24f, soviet, -0.9f, 0.95f, 1.20f, 0.04f, 1.10f}, near); break;
        case T37Turret: b.turret({0.5f, 0.5f, 0.46f, 0.42f, 0.06f, 0.95f, 0.025f, 0, soviet, true, 0}, near); break;
        case Ba10: b.ba10(near); break;
        case Ba10Turret: b.turret({0.7f, 0.95f, 0.66f, 0.55f, 0.12f, 1.75f, 0.035f, -0.22f, soviet, true, 0}, near); break;
        case GermanTruck: b.truck(near, panzer, {0.44f, 0.45f, 0.38f}); break;
        case PolishTruck: b.truck(near, olive, {0.50f, 0.47f, 0.35f}); break;
        case SovietTruck: b.truck(near, soviet, wood, true); break;
        case HalfTrack: b.halfTrack(near); break;
        case Bicycle: b.bicycle(near); break;
        case Wagon: b.wagon(near); break;
        case Kitchen: b.kitchen(near); break;
        case PolishCart: b.cart(near); break;
        case Motorcycle: b.motorcycle(near); break;
        case Limber: b.limber(near); break;
        case Pak36: case Pak36Tow: b.atGun(near, towed(Model(m)), true, panzer); break;
        case Bofors37: case Bofors37Tow: b.atGun(near, towed(Model(m)), false, olive); break;
        case At45: case At45Tow: b.atGun(near, towed(Model(m)), false, soviet, 1.6f); break;
        case Field75: case Field75Tow: b.fieldGun(near, towed(Model(m)), false); break;
        case Howitzer105: case Howitzer105Tow: b.fieldGun(near, towed(Model(m)), true); break;
        case German75: case German75Tow: b.piece({0.64f, 0.76f, true, false, 2.5f, 2.0f, 0.055f, 0.98f, 0.18f, 0.66f, 1.05f, panzer}, near, towed(Model(m))); break;
        case InfGun75: case InfGun75Tow: b.piece({0.44f, 0.62f, false, false, 1.6f, 0.75f, 0.055f, 0.72f, 0.28f, 0.62f, 0.75f, panzer}, near, towed(Model(m))); break;
        case InfGun150: case InfGun150Tow: b.piece({0.55f, 0.82f, false, false, 2.6f, 1.2f, 0.10f, 0.95f, 0.50f, 0.80f, 1.0f, panzer}, near, towed(Model(m))); break;
        case Mountain75: case Mountain75Tow: b.piece({0.42f, 0.55f, false, true, 1.9f, 1.2f, 0.055f, 0.70f, 0.32f, 0.50f, 0.75f, panzer}, near, towed(Model(m))); break;
        case Gun105: case Gun105Tow: b.piece({0.65f, 1.0f, false, true, 3.8f, 4.0f, 0.085f, 1.20f, 0.28f, 0, 0, panzer}, near, towed(Model(m))); break;
        case Howitzer150: case Howitzer150Tow: b.piece({0.65f, 1.0f, false, true, 3.8f, 2.9f, 0.115f, 1.20f, 0.40f, 0, 0, panzer}, near, towed(Model(m))); break;
        case Howitzer100: case Howitzer100Tow: b.piece({0.65f, 0.78f, true, false, 2.7f, 1.4f, 0.075f, 1.00f, 0.35f, 0.70f, 1.05f, olive}, near, towed(Model(m))); break;
        case Howitzer155: case Howitzer155Tow: b.piece({0.68f, 0.82f, true, false, 3.0f, 1.5f, 0.115f, 1.05f, 0.42f, 0.72f, 1.05f, olive}, near, towed(Model(m))); break;
        case Regimental76: case Regimental76Tow: b.piece({0.52f, 0.68f, false, false, 2.0f, 0.85f, 0.055f, 0.85f, 0.18f, 0.62f, 0.95f, soviet}, near, towed(Model(m))); break;
        case Field76: case Field76Tow: b.piece({0.55f, 0.80f, false, true, 3.1f, 3.0f, 0.05f, 1.00f, 0.22f, 0.75f, 0.95f, soviet}, near, towed(Model(m))); break;
        case Howitzer122: case Howitzer122Tow: b.piece({0.62f, 0.76f, true, false, 2.4f, 1.1f, 0.085f, 1.00f, 0.38f, 0.70f, 1.05f, soviet}, near, towed(Model(m))); break;
        case Howitzer152: case Howitzer152Tow: b.piece({0.70f, 0.82f, true, false, 2.9f, 1.4f, 0.11f, 1.05f, 0.40f, 0.72f, 1.05f, soviet}, near, towed(Model(m))); break;
        case Flak20: case Flak20Tow: b.flak(0, near, towed(Model(m))); break;
        case Flak40: case Flak40Tow: b.flak(1, near, towed(Model(m))); break;
        case Flak76: case Flak76Tow: b.flak(2, near, towed(Model(m))); break;
        case GermanHmg: b.hmg(near, true); break;
        case PolishHmg: b.hmg(near, false); break;
        case SovietHmg: b.maxim(near); break;
        case Mortar50: b.smallMortar(near); break;
        case Mortar: b.mortar(near); break;
        case TrainGuns: b.trainGuns(near); break;
        case TrainTurret: b.trainTurret(near); break;
        case TrainAssault: b.trainAssault(near); break;
        case TrainEngine: b.trainEngine(near); break;
        case TrainFlat: b.trainFlat(near); break;
        case Foxhole: b.berm(0.95f, 0.26f, 0.42f, -1.3f, 1.3f, near ? 6 : 3, near); break;
        case GunPit: b.berm(2.6f, 0.55f, 0.75f, -1.9f, 1.9f, near ? 10 : 6, near); break;
        case Crater: b.crater(near); break;
        case Crates: b.crates(); break;
        case ArmsStack: b.stack(); break;
        case Ju87: b.ju87(near); break;
        case Bomb: b.bomb(); break;
        default: break;
        }
        range[m][far] = {first, uint32_t(vertices.size()) - first};
    }

    bones.resize(size_t(kClips) * kFrames * kParts);
    for (int c = 0; c < kClips; ++c) for (int f = 0; f < kFrames; ++f) {
        Bone* out = &bones[(size_t(c) * kFrames + size_t(f)) * kParts];
        const float a = 2 * kHalfTurn * float(f) / kFrames;
        if (c == Still) for (int k = 0; k < kParts; ++k) out[k] = bone({}, {0, 0, 0}, {0, 0, 0});
        else if (c == FallBack_ || c == FallFront || c == FallSide) {
            float k = std::min(1.0f, float(f) / 11);
            Pose from = posture(Run, 0.8f);
            from.hold = false;
            solve(mix(from, lying(Clip(c)), k * k), out);
        } else if (c >= HorseStand) horsePose(Clip(c), a, out);
        else solve(posture(Clip(c), a), out);
    }
}

bool turretOf(Model hull, int k, Mount& out) {
    switch (hull) {
    case Pz1: out = {Pz1Turret, {0.12f, -0.18f, 1.32f}}; return k == 0;
    case Pz2: out = {Pz2Turret, {0.18f, 0.12f, 1.38f}}; return k == 0;
    case Pz4: out = {Pz4Turret, {0.10f, 0, 1.72f}}; return k == 0;
    case Car222: out = {Car222Turret, {-0.35f, 0, 1.50f}}; return k == 0;
    case Pz3: out = {Pz3Turret, {0.15f, 0, 1.62f}}; return k == 0;
    case Pz35: out = {Pz35Turret, {0.30f, 0, 1.50f}}; return k == 0;
    case Pz38: out = {Pz38Turret, {0.30f, 0.05f, 1.46f}}; return k == 0;
    case Tp7: out = {Tp7Turret, {0.15f, 0.22f, 1.42f}}; return k == 0;
    case VickersTwin: out = {VickersTwinTurret, {0.25f, k ? -0.55f : 0.55f, 1.38f}}; return k < 2;
    case Vickers47: out = {Vickers47Turret, {0.15f, 0.22f, 1.38f}}; return k == 0;
    case T26: out = {T26Turret, {0.15f, 0.25f, 1.40f}}; return k == 0;
    case Bt7: out = {Bt7Turret, {0.30f, 0, 1.42f}}; return k == 0;
    case T28: out = k == 0 ? Mount{T28Turret, {-0.1f, 0, 1.75f}} : Mount{T28Small, {1.55f, k == 1 ? 0.72f : -0.72f, 1.35f}}; return k < 3;
    case T37: out = {T37Turret, {0.10f, -0.35f, 1.20f}}; return k == 0;
    case Ba10: out = {Ba10Turret, {-0.95f, 0, 1.55f}}; return k == 0;
    case Wz34: out = {Wz34Turret, {-0.45f, 0, 1.52f}}; return k == 0;
    case TrainGuns: out = {TrainTurret, {k ? -3.4f : 3.4f, 0, 2.05f}}; return k < 2;
    default: return false;
    }
}
const ActIs& actIs(uint8_t act) {
    static const ActIs all[] = {{"", Still}, {"Eat", SitDown}, {"LieDown", Prone}, {"LieDown.1", Prone}, {"Talk", Stand}, {"Talk.2", Stand}, {"Sleep", SitDown},
        {"Sentry", Stand}, {"Warm", Kneel}, {"Groom", Stand}, {"Dig", Stand}, {"PullGun", Advance}, {"RideTrot", Ride}, {"RideGallop", Ride}, {"HorseGraze", HorseStand}, {"CleanRifle", SitDown}, {"Mend", SitDown}, {"Write", SitDown},
        {"GetUp", Run}, {"GoProne", Prone}, {"KneelUp", Kneel}, {"KneelDown", Kneel}, {"HmgFire", Serve}, {"HmgFeed", Serve}, {"MortarLay", Serve}, {"MortarDrop", Serve}, {"Load", Load},
        {"CarryHeavy", March}, {"HmgSetMount", Kneel}, {"HmgSetGun", Kneel}, {"HmgSetBelt", Kneel}, {"Crawl", Hug}, {"Flinch", Prone}, {"Duck", Kneel}, {"RaiseArm", Stand}};
    static_assert(sizeof all / sizeof *all == kActs);
    return all[act < kActs ? act : 0];
}
const std::vector<Post>& (*crewPosts)(Model, uint16_t) = [](Model, uint16_t) -> const std::vector<Post>& { static const std::vector<Post> none; return none; };
bool (*packedMuzzle)(Model, uint16_t, uint32_t, float, int, Vec3&, bool&, float) = nullptr;
Vec3 muzzleAt(Model hull, uint16_t look, uint32_t who, float aim, int weapon, bool& turns, float lift) {
    if (Vec3 own; packedMuzzle && packedMuzzle(hull, look, who, aim, weapon, own, turns, lift)) return own;
    const int turret = hull == TrainGuns ? weapon : 0;
    Mount on;
    if (turns = turretOf(hull, turret, on); !turns) return muzzleOf(hull);
    const Vec3 m = muzzleOf(on.turret);
    return {on.at.x + std::cos(aim) * m.x - std::sin(aim) * m.y, on.at.y + std::sin(aim) * m.x + std::cos(aim) * m.y, on.at.z + m.z};
}
Vec3 muzzleOf(Model m) {
    switch (m) {
    case Pz1Turret: return {0.9f, 0, 0.2f};
    case Pz2Turret: return {1.6f, -0.1f, 0.25f};
    case Pz4Turret: return {2.2f, 0, 0.32f};
    case Car222Turret: return {1.4f, -0.1f, 0.34f};
    case Wz34Turret: return {1.3f, 0, 0.28f};
    case TrainTurret: return {2.95f, 0, 0.62f};
    case Pz3Turret: return {1.8f, 0, 0.30f};
    case Pz35Turret: case Pz38Turret: return {1.6f, 0, 0.26f};
    case Tp7Turret: case T26Turret: case Bt7Turret: case Ba10Turret: return {1.85f, 0, 0.28f};
    case VickersTwinTurret: case T28Small: case T37Turret: return {0.97f, 0, 0.25f};
    case Vickers47Turret: return {1.4f, 0, 0.26f};
    case T28Turret: return {1.7f, 0, 0.31f};
    case At45: return {1.65f, 0, 0.72f};
    case German75: return {2.05f, 0, 1.34f};
    case InfGun75: return {0.8f, 0, 0.93f};
    case InfGun150: return {1.25f, 0, 1.55f};
    case Mountain75: return {1.25f, 0, 1.08f};
    case Gun105: return {4.05f, 0, 2.32f};
    case Howitzer150: return {2.95f, 0, 2.36f};
    case Howitzer100: case Howitzer155: return {1.5f, 0, 1.6f};
    case Regimental76: return {0.9f, 0, 1.0f};
    case Field76: return {3.05f, 0, 1.66f};
    case Howitzer122: return {1.15f, 0, 1.42f};
    case Howitzer152: return {1.45f, 0, 1.61f};
    case Flak20: return {1.4f, 0, 1.22f};
    case Flak40: return {2.5f, 0, 2.27f};
    case Flak76: return {3.15f, 0, 3.01f};
    case SovietHmg: return {0.9f, 0, 0.46f};
    case Mortar50: return {0.24f, 0, 0.52f};
    case Tk3: case Tks: return {1.25f, -0.28f, 1.02f};
    case TrainAssault: return {3.1f, 0, 3.3f};
    case Pak36: case Bofors37: return {1.4f, 0, 0.72f};
    case Field75: return {2.15f, 0, 1.32f};
    case Howitzer105: return {1.95f, 0, 1.63f};
    case GermanHmg: case PolishHmg: return {0.9f, 0, 0.48f};
    case Mortar: return {0.34f, 0, 1.15f};
    default: return {0, 0, 0};
    }
}
}  // namespace units
