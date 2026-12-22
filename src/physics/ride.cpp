#include "ride.hpp"
#include <algorithm>

namespace physics {
namespace {
constexpr float kPi = 3.14159265f;

// A body on springs with dampers: how far it has gone towards where it is pushed, t seconds after the push began.
float step(const Chassis& c, float t) {
    if (t <= 0) return 0;
    const float w = 2 * kPi * c.beat, d = std::sqrt(1 - c.calm * c.calm);
    return 1 - std::exp(-c.calm * w * t) * (std::cos(w * d * t) + c.calm / d * std::sin(w * d * t));
}
// And the swing after a blow, 1 at its first height.
float ring(const Chassis& c, float t) {
    if (t <= 0) return 0;
    const float w = 2 * kPi * c.beat, d = std::sqrt(1 - c.calm * c.calm), top = std::atan2(d, c.calm) / (w * d);
    auto at = [&](float s) { return std::exp(-c.calm * w * s) * std::sin(w * d * s); };
    return at(t) / at(top);
}
}  // namespace

Stand standOf(const Chassis& c, const Pose& p, float size, const Height& ground) {
    const float cy = std::cos(p.yaw), sy = std::sin(p.yaw), f = c.front * size, r = c.rear * size, h = c.half * size, long_ = std::max(f - r, 0.3f), mid = (f + r) / 2;
    float z[3][2];                                              // front, middle, rear; left, right
    const float x[3] = {f, mid, r};
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) {
        const float y = k ? -h : h;
        z[i][k] = ground(p.x + cy * x[i] - sy * y, p.y + sy * x[i] + cy * y);
    }
    const float up = std::clamp((z[0][0] + z[0][1] - z[2][0] - z[2][1]) / 2 / long_, -1.2f, 1.2f);        // metres in a metre
    const float side = std::clamp((z[0][0] + z[1][0] + z[2][0] - z[0][1] - z[1][1] - z[2][1]) / 3 / (2 * h), -1.0f, 1.0f);
    const float mean = (z[0][0] + z[0][1] + z[1][0] + z[1][1] + z[2][0] + z[2][1]) / 6;
    // It bears on the highest points; soft earth gives way by a hand's breadth.
    float over = 0;
    for (int i = 0; i < 3; ++i) for (int k = 0; k < 2; ++k) over = std::max(over, z[i][k] - (mean + up * (x[i] - mid) + side * (k ? -h : h)));
    Stand s;
    s.z = mean - up * mid + std::max(0.0f, over - 0.05f * size);
    // The plane z = up * ahead + side * left, as a normal.
    const float gx = up * cy - side * sy, gy = up * sy + side * cy, l = 1 / std::sqrt(1 + gx * gx + gy * gy);
    s.nx = -gx * l, s.ny = -gy * l, s.lean = {std::atan(up), std::atan(side), 0};
    return s;
}

// Springs are taken to be so stiff that braking as hard as it can, 4 m/s in a second, dips a lorry by three degrees.
Lean swing(const Chassis& c, std::span<const Push> pushes, std::span<const Kick> kicks) {
    Lean l;
    const float give = 0.013f * std::clamp(c.tall / std::max(c.front - c.rear, 1.0f) * 1.6f, 0.4f, 1.8f), over = 0.013f * std::clamp(c.tall / std::max(2 * c.half, 0.8f) * 0.8f, 0.4f, 1.8f);
    for (const Push& p : pushes) {
        const float k = step(c, p.ago) - step(c, p.ago - p.lasts);
        l.up += give * p.ahead * k, l.roll += over * p.left * -k;
    }
    for (const Kick& p : kicks) {
        const float k = ring(c, p.ago);
        l.up += give * 3.2f * p.ahead * k, l.roll -= over * 3.2f * p.left * k;       // a blow of 1 m/s swings it as a push of three
    }
    l.up = std::clamp(l.up, -0.11f, 0.11f), l.roll = std::clamp(l.roll, -0.11f, 0.11f);
    return l;
}
float kickOf(float calibre, float speed, float kilos, float tonnes) {
    (void)calibre;
    return std::min(kilos * speed * 1.5f / (tonnes * 1000), 1.2f);                    // the powder's gases weigh in with half the shell
}

Lean follow(const Chassis& c, std::span<const Lean> was) {
    if (was.size() < 2) return {};
    // Each stretch of the past counts by as much of the spring's answer as fell due in it; what is older stands for the rest.
    Lean body, now = was[0];
    float left = 1;
    for (size_t k = 1; k < was.size(); ++k) {
        const float part = step(c, kAgo[k]) - step(c, kAgo[k - 1]), share = k + 1 == was.size() ? left : part;
        const Lean &a = was[k - 1], &b = was[k];
        body.up += share * (a.up + b.up) / 2, body.roll += share * (a.roll + b.roll) / 2, left -= share;
    }
    return {std::clamp(body.up - now.up, -0.12f, 0.12f), std::clamp(body.roll - now.roll, -0.12f, 0.12f), 0};
}

float steerOf(const Chassis& c, float turn, float metres) {
    if (!c.steers || std::fabs(metres) < 0.02f) return 0;
    return std::clamp(std::atan((c.front - c.rear) * turn / metres), -0.6f, 0.6f);
}

Pose drawn(const Chassis& t, Pose own, float hx, float hy, float size) {
    float dx = hx - own.x, dy = hy - own.y, l = std::sqrt(dx * dx + dy * dy);
    const float pole = std::max(0.2f, std::fabs(t.hitch) * size);
    if (l < 0.05f) dx = std::cos(own.yaw), dy = std::sin(own.yaw), l = 1;
    return {hx - dx / l * pole, hy - dy / l * pole, std::atan2(dy, dx)};
}

Ride rideOf(const Chassis& c, const std::function<Pose(float)>& where, float size, const Height& ground, std::span<const Push> pushes, std::span<const Kick> kicks, bool springs) {
    Ride r;
    const Pose now = where(0);
    r.stand = standOf(c, now, size, ground);
    if (!springs) return r;
    Lean was[kLooks] = {r.stand.lean};
    bool moved = false;
    for (size_t k = 1; k < kLooks; ++k) {
        const Pose p = where(kAgo[k]);
        const bool there = std::fabs(p.x - now.x) + std::fabs(p.y - now.y) > 0.01f || std::fabs(p.yaw - now.yaw) > 1e-3f;
        was[k] = there ? standOf(c, p, size, ground).lean : was[0], moved |= there;
        // Earth is not smooth: small bumps and stones that the map does not know, felt only on the way.
        if (there) {
            auto bump = [&](float x, float y) { return std::sin(x * 2.9f + y * 1.3f) * std::sin(y * 2.3f - x * 0.7f); };
            const float side = c.half * size, cy = std::cos(p.yaw), sy = std::sin(p.yaw), rough = c.tracks ? 0.010f : 0.014f;
            was[k].up += rough * bump(p.x + cy * c.front * size, p.y + sy * c.front * size), was[k].roll += rough * bump(p.x - sy * side, p.y + cy * side);
        }
    }
    if (moved) r.body = follow(c, was);
    const Lean s = swing(c, pushes, kicks);
    r.body.up += s.up, r.body.roll += s.roll;
    if (c.steers) {
        const Pose a = where(0.15f), b = where(-0.15f);
        const float way = std::hypot(b.x - a.x, b.y - a.y) / size;
        if (way > 0.05f) r.steer = steerOf(c, std::remainder(b.yaw - a.yaw, 2 * kPi), way);
    }
    return r;
}

float eased(float u, float up, float down) {
    u = std::clamp(u, 0.0f, 1.0f);
    if (up + down > 1) { const float k = 1 / (up + down); up *= k, down *= k; }
    const float v = 1 / (1 - (up + down) / 2);                  // the pace between, so that it gets there in time
    if (u < up) return v * u * u / (2 * up);
    if (u > 1 - down) { const float r = 1 - u; return 1 - v * r * r / (2 * down); }
    return v * (u - up / 2);
}
float easedPace(float u, float up, float down) {
    if (u < 0 || u > 1) return 0;
    if (up + down > 1) { const float k = 1 / (up + down); up *= k, down *= k; }
    const float v = 1 / (1 - (up + down) / 2);
    return u < up ? v * u / up : u > 1 - down ? v * (1 - u) / down : v;
}
}  // namespace physics
