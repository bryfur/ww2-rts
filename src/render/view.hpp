// The camera, the small amount of matrix arithmetic it needs, and how the chart it looks at bends to the ball of the earth.
#pragma once
#include "map/ball.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

struct Vec3 { float x, y, z; };
struct Mat4 { float m[16]; };                                       // columns

struct Camera {
    double x = 0, y = 0;                                            // the point on the map it looks at
    double dist = 5.0e6;                                            // metres from there
    double yaw = 0;                                                 // 0 looks north
    double tilt = 0;                                                // added to the slope the zoom gives
    double ground = 0;                                              // height of that point, exaggeration included

    static inline double kFov = 0.70;                               // vertical, radians; another lens only for photographs: --lens
    static inline double kLeast = 0.12, kHigh = 6;                  // the flattest look, radians, and how far above the ground the eye stays, metres; photographs are taken by a man on his feet: --stand
    static inline bool world = false;                               // the whole earth is there (world.globe): one may rise until it is a ball
    static inline bool whole = false;                               // a further chart is looked at alone (--chart): every corner of its square, and all of it at once
    static constexpr double kGlobe = 150e3;                         // metres: closer to the globe a town would be a name on one flat colour
    static double highest() { return world ? 1.75e7 : whole ? 1.3e7 : 7.0e6; }
    static double ease(double a, double b, double x) { x = std::clamp((x - a) / (b - a), 0.0, 1.0); return x * x * (3 - 2 * x); }
    // 1: the land is the chart's plane, as everything on it is drawn. 0: a ball. It is flat from below 6,000 km over the chart and the seas and
    // deserts round it, and a ball from 11,000 km or far from the chart.
    // While it goes from chart to chart the land rolls up to a ball and down again on the other plane: `held` goes from 1 to 0 and back.
    static inline double held = 1, shown = 1;                       // shown: how much is still, or already, to be seen of the chart's own land over the globe
    double flat() const {
        if (!world) return 1;
        const int chart = map::chartOf(x);
        const double off = chart ? std::max(0.0, std::hypot(x - map::east(chart), y - 409600) - 6.0e5) : std::hypot(x, y);      // Asia's land reaches into the corners of its square
        return held * level(off);
    }
    double level(double off) const {
        return dist < 6.0e6 && off < 5.6e6 ? 1 : (1 - ease(std::log(6.0e6), std::log(1.1e7), std::log(dist))) * (1 - ease(5.6e6, 7.6e6, off));
    }
    static double pixel(double lines) { return 2 * std::tan(kFov / 2) / lines; }       // radians, on a picture so many lines high
    double pitch() const {                                          // from straight down (far) to a low slant (near)
        double k = std::clamp((std::log10(dist) - 2.6) / (5.9 - 2.6), 0.0, 1.0);
        const double up = world ? ease(std::log(6.0e6), std::log(1.1e7), std::log(dist)) * 0.0708 : 0;       // the ball straight from above
        return std::clamp(0.50 + k * k * (3 - 2 * k) * 1.0 + up + tilt, kLeast, 1.5 + up);
    }
    double exaggeration() const { return 1 + 7 * std::pow(std::clamp((std::log10(dist) - 4.3) / 2.4, 0.0, 1.0), 1.5); }
    // The eye, from the point looked at.
    void eye(double& ex, double& ey, double& ez) const {
        double p = pitch(), c = std::cos(p) * dist;
        ex = x - std::sin(yaw) * c, ey = y - std::cos(yaw) * c, ez = ground + std::sin(p) * dist;
    }
    // Eye at the origin; depth runs from 1 at the near plane to 0 at infinity.
    void matrices(float aspect, Mat4& vp, Mat4& inverse) const {
        double p = pitch(), sy = std::sin(yaw), cy = std::cos(yaw), sp = std::sin(p), cp = std::cos(p);
        double f[3] = {sy * cp, cy * cp, -sp}, r[3] = {cy, -sy, 0}, u[3] = {sy * sp, cy * sp, cp};
        double t = 1 / std::tan(kFov / 2), n = std::clamp(dist * 0.02, 0.5, 20000.0);
        for (int i = 0; i < 3; ++i) {
            vp.m[i * 4 + 0] = float(r[i] * t / aspect), vp.m[i * 4 + 1] = float(-u[i] * t);
            vp.m[i * 4 + 2] = 0, vp.m[i * 4 + 3] = float(f[i]);
        }
        vp.m[12] = vp.m[13] = vp.m[15] = 0, vp.m[14] = float(n);
        // clip (cx, cy, z, 1) back to a direction: z is ignored, since only directions are wanted
        for (int i = 0; i < 3; ++i) inverse.m[i] = float(r[i] * aspect / t), inverse.m[4 + i] = float(-u[i] / t), inverse.m[8 + i] = 0, inverse.m[12 + i] = float(f[i]);
        inverse.m[3] = inverse.m[7] = inverse.m[11] = 0, inverse.m[15] = 1;
    }
    // Direction through a screen point given as -1..1 (x right, y down).
    void ray(double sx, double sy_, double aspect, double d[3]) const {
        double p = pitch(), sy = std::sin(yaw), cy = std::cos(yaw), sp = std::sin(p), cp = std::cos(p), t = std::tan(kFov / 2);
        double f[3] = {sy * cp, cy * cp, -sp}, r[3] = {cy, -sy, 0}, u[3] = {sy * sp, cy * sp, cp};
        for (int i = 0; i < 3; ++i) d[i] = f[i] + r[i] * sx * t * aspect - u[i] * sy_ * t;
    }
    // Map point under a screen point, on the plane through the point looked at. False above the horizon.
    bool pick(double sx, double sy, double aspect, double& mx, double& my) const {
        double d[3], ex, ey, ez;
        ray(sx, sy, aspect, d), eye(ex, ey, ez);
        if (d[2] > -1e-3) return false;
        double t = (ground - ez) / d[2];
        mx = ex + d[0] * t, my = ey + d[1] * t;
        return true;
    }
};

// Where places stand in the picture when the land is no longer a plane. Between plane and ball every place is on its way from the one to the other, and
// the point looked at never moves. Positions are metres from that point, x to the right and y up on a screen that is not turned: the chart's axes
// while it is flat, east and north once it is a ball. shaders/globe.glsl does the same.
struct Bend {
    using Dir = map::ball::Dir;
    Dir c, e, n;                            // the point looked at, and east and north there
    int chart = 0;                          // the one that lies flat
    double x = 0, y = 0, flat = 1;
    double turn[2] = {1, 0}, lean[2] = {1, 0};      // cosine and sine: from the chart's axes to these, and from east and north
    double eye[3];                          // from the point looked at
    explicit Bend(const Camera& cam) : chart(map::chartOf(cam.x)), x(cam.x), y(cam.y), flat(cam.flat()) {
        namespace b = map::ball;
        double ex, ey, ez;
        cam.eye(ex, ey, ez), eye[0] = ex - x, eye[1] = ey - y, eye[2] = ez;
        c = b::fromChart(x, y), e = b::unit({-c.y, c.x, 0}), n = b::cross(c, e);
        double nx, ny;
        b::toChart(chart, b::unit(c + n * 1e-4), nx, ny);
        const double north = std::atan2(nx - x, ny - y), a = (1 - flat) * north, l = flat * north;     // how far true north lies to the right of the chart's
        turn[0] = std::cos(a), turn[1] = std::sin(a), lean[0] = std::cos(l), lean[1] = std::sin(l);
    }
    Dir place(Dir u) const {
        namespace b = map::ball;
        const double E = b::kR * b::dot(u, e), N = b::kR * b::dot(u, n), U = b::kR * (b::dot(u, c) - 1);
        Dir p{(E * lean[0] + N * lean[1]) * (1 - flat), (N * lean[0] - E * lean[1]) * (1 - flat), U * (1 - flat)};
        if (flat > 0) {
            double X, Y;
            b::toChart(chart, u, X, Y), X -= x, Y -= y;
            p.x += (X * turn[0] - Y * turn[1]) * flat, p.y += (X * turn[1] + Y * turn[0]) * flat;
        }
        return p;
    }
    // Is it on the side we see? On the ball what lies before the horizon.
    bool seen(Dir u) const {
        namespace b = map::ball;
        const double h = std::max(eye[2], 1.0) + b::kR, edge = b::kR / h;
        return b::dot(u, c) > edge * (1 - flat) * (1 - flat) - 1.2 * flat;
    }
    // The place under a point of the screen, -1..1 with y down. False beside the ball.
    bool pick(const Camera& cam, double sx, double sy, double aspect, Dir& out) const {
        namespace b = map::ball;
        if (flat >= 1) {
            double mx, my;
            if (!cam.pick(sx, sy, aspect, mx, my)) return false;
            return out = b::fromChart(mx, my), true;
        }
        double d[3], f[3], r[3], v[3];
        cam.ray(sx, sy, aspect, d), cam.ray(0, 0, aspect, f), cam.ray(1, 0, 1, r), cam.ray(0, -1, 1, v);
        const double t = std::tan(Camera::kFov / 2);
        for (int i = 0; i < 3; ++i) r[i] = (r[i] - f[i]) / t, v[i] = (v[i] - f[i]) / t;
        auto on = [&](double a, double g) {                         // the place so far to the right and up on a chart of its own round the point looked at
            const double q = std::min(3.99, a * a + g * g), k = std::sqrt(1 - q / 4);
            return b::unit(c * (1 - q / 2) + (e * lean[0] - n * lean[1]) * (a * k) + (e * lean[1] + n * lean[0]) * (g * k));
        };
        auto miss = [&](double a, double g, double& m0, double& m1) {
            const Dir p = place(on(a, g));
            const double q[3] = {p.x - eye[0], p.y - eye[1], p.z - eye[2]};
            const double w = std::max(1.0, q[0] * f[0] + q[1] * f[1] + q[2] * f[2]);
            m0 = (q[0] * r[0] + q[1] * r[1] + q[2] * r[2]) / w - sx * t * aspect, m1 = (q[0] * v[0] + q[1] * v[1] + q[2] * v[2]) / w + sy * t;
        };
        // From where the ray meets the ball, or passes it, home in on the place.
        const double zc = -b::kR - eye[2], dd = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        const double half = d[2] * zc - d[0] * eye[0] - d[1] * eye[1], cc = eye[0] * eye[0] + eye[1] * eye[1] + zc * zc - b::kR * b::kR, disc = half * half - dd * cc;
        if (disc < 0 && flat < 0.02) return false;
        const double s = (half - std::sqrt(std::max(disc, 0.0))) / dd;
        double a = (eye[0] + d[0] * s) / b::kR, g = (eye[1] + d[1] * s) / b::kR, m0, m1;
        if (const double l = std::hypot(a, g); l > 1.35) a *= 1.35 / l, g *= 1.35 / l;
        miss(a, g, m0, m1);
        for (int i = 0; i < 16 && std::hypot(m0, m1) > 1e-6; ++i) {
            constexpr double h = 1e-5;
            double a0, a1, g0, g1;
            miss(a + h, g, a0, a1), miss(a, g + h, g0, g1);
            a0 = (a0 - m0) / h, a1 = (a1 - m1) / h, g0 = (g0 - m0) / h, g1 = (g1 - m1) / h;
            const double det = a0 * g1 - a1 * g0;
            if (std::fabs(det) < 1e-9) return false;
            double da = -(m0 * g1 - m1 * g0) / det, dg = -(a0 * m1 - a1 * m0) / det;
            if (const double l = std::hypot(da, dg); l > 0.3) da *= 0.3 / l, dg *= 0.3 / l;
            a += da, g += dg;
            if (const double l = std::hypot(a, g); l > 1.9) a *= 1.9 / l, g *= 1.9 / l;
            miss(a, g, m0, m1);
        }
        out = on(a, g);
        return std::hypot(m0, m1) < 1e-4 && seen(out);
    }
};

// Moves the camera over chart or ball: so many metres to the right and up on a screen that is not turned.
inline void slide(Camera& cam, double right, double up) {
    namespace b = map::ball;
    if (const Bend k(cam); k.flat >= 1) cam.x += right, cam.y += up;
    else {
        const double E = right * k.lean[0] - up * k.lean[1], N = right * k.lean[1] + up * k.lean[0], s = std::hypot(E, N);
        if (s < 1e-6) return;
        const double a = std::min(s / b::kR, 1.0);
        b::toChart(k.chart, b::unit(k.c * std::cos(a) + (k.e * (E / s) + k.n * (N / s)) * std::sin(a)), cam.x, cam.y);
    }
}
// Turns the ball so that place `a` comes to where `b` is now; on the chart, moves it.
inline void carry(Camera& cam, map::ball::Dir a, map::ball::Dir b) {
    namespace m = map::ball;
    const int chart = map::chartOf(cam.x);
    if (cam.flat() >= 1) {
        double ax, ay, bx, by;
        m::toChart(chart, a, ax, ay), m::toChart(chart, b, bx, by), cam.x += ax - bx, cam.y += ay - by;
        return;
    }
    // The turn that brings b to a, done to the point looked at.
    const m::Dir c = m::fromChart(cam.x, cam.y), k = m::cross(b, a);
    const double s = std::sqrt(m::dot(k, k)), q = m::dot(a, b);
    if (s < 1e-12) return;
    const m::Dir w = k * (1 / s);
    m::toChart(chart, m::unit(c * q + m::cross(w, c) * s + w * (m::dot(w, c) * (1 - q))), cam.x, cam.y);
}
// How far a place on the table lies beyond every chart, metres; `asia`: hers is open. There is only the globe there, which knows the land to some kilometres.
inline double offCharts(double x, double y, bool asia) {
    namespace m = map::ball;
    if (Camera::whole || !Camera::world) return 0;
    const m::Dir c = m::fromChart(x, y);
    double lon, lat;
    m::lonLat(c, lon, lat);
    const auto off = [&](double w, double s) { return std::hypot(std::max({w - lon, lon - 60, 0.0}) * std::cos(lat * m::kDeg), std::max({s - lat, lat - 72, 0.0})) * 111195; };
    double d = off(-25, 34);
    if (m::southern) d = std::min(d, off(m::kSouthWest, m::kSouth));
    if (asia && d > 0) m::toChart(1, c, x, y), d = std::min(d, std::max(0.0, -m::within(x, y, lon, lat)));
    return d;
}
// How low the camera may go there: on a chart down to the men, beyond it only as far as the globe still has something to show. The floor rises like a slope behind the chart's edge.
inline double lowest(double x, double y, bool asia) { return std::clamp(offCharts(x, y, asia) * 0.6, 120.0, Camera::kGlobe); }
// Off the poles, where there is no north, and off the one point the chart does not have.
inline void keepOnEarth(Camera& cam) {
    namespace m = map::ball;
    const int chart = map::chartOf(cam.x);
    if (Camera::whole) { cam.x = map::east(chart) + std::clamp(cam.x - map::east(chart), -4.0e6, 4.0e6), cam.y = std::clamp(cam.y, -3.6e6, 4.4e6); return; }
    if (!Camera::world) { cam.x = std::clamp(cam.x, -3.9e6, 3.5e6), cam.y = std::clamp(cam.y, -2.0e6, 2.7e6); return; }
    double lon, lat;
    const m::Dir mid = m::planeOf(chart).mid;
    m::Dir c = m::fromChart(cam.x, cam.y);
    m::lonLat(c, lon, lat);
    if (std::fabs(lat) > 84) m::toChart(chart, m::at(lon, std::copysign(84.0, lat)), cam.x, cam.y), c = m::fromChart(cam.x, cam.y);
    if (const double k = m::dot(c, mid); k < -0.9995) m::toChart(chart, m::unit(c + (c - mid * k) * (0.0316 / std::sqrt(std::max(1e-9, 1 - k * k)))), cam.x, cam.y);
}
