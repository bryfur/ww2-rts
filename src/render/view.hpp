// The camera, and the small amount of matrix arithmetic it needs.
#pragma once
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
    static double pixel(double lines) { return 2 * std::tan(kFov / 2) / lines; }       // radians, on a picture so many lines high
    double pitch() const {                                          // from straight down (far) to a low slant (near)
        double k = std::clamp((std::log10(dist) - 2.6) / (5.9 - 2.6), 0.0, 1.0);
        return std::clamp(0.50 + k * k * (3 - 2 * k) * 1.0 + tilt, kLeast, 1.5);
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
