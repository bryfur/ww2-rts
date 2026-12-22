#include "drive.hpp"
#include <algorithm>

namespace physics {
namespace {
constexpr float kPi = 3.14159265f, kStep = 0.5f;
float wrap(float a) { return std::remainder(a, 2 * kPi); }
}  // namespace

Pose Drive::pose(float s) const {
    if (steps.empty()) return {0, 0, 0};
    if (s <= 0) return {steps.front().x, steps.front().y, steps.front().yaw};
    if (s >= length) return {steps.back().x, steps.back().y, steps.back().yaw};
    const auto it = std::upper_bound(steps.begin(), steps.end(), s, [](float v, const Step& p) { return v < p.at; });
    const Step &b = *it, &a = *(it - 1);
    const float k = b.at > a.at ? (s - a.at) / (b.at - a.at) : 0;
    return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.yaw + wrap(b.yaw - a.yaw) * k};
}

// It is steered as a man would: towards a point some way ahead on the line he wants to follow. Where that cuts a corner too
// close to a wall he looks less far ahead.
static float follow(const Driver& d, Pose p, const std::vector<Point2>& g, const std::vector<float>& at, float look, float bend, const Room& room, Drive& out) {
    out.steps.assign(1, {p.x, p.y, p.yaw, 0}), out.length = 0;
    const float whole = at.back();
    float s = 0, worst = 1e9f;
    size_t piece = 0;
    auto point = [&](float where) {
        size_t i = 0;
        while (i + 2 < g.size() && at[i + 1] < where) ++i;
        const float l = at[i + 1] - at[i], k = l > 1e-4f ? std::clamp((where - at[i]) / l, 0.0f, 1.0f) : 1;
        return Point2{g[i].x + (g[i + 1].x - g[i].x) * k, g[i].y + (g[i + 1].y - g[i].y) * k};
    };
    const int most = int(whole * 2.2f / kStep) + 60;
    for (int n = 0; n < most; ++n) {
        // How far along the line it is: the nearest point, never going back.
        float best = 1e9f, where = s;
        for (size_t i = piece; i + 1 < g.size() && at[i] < s + 12; ++i) {
            const float dx = g[i + 1].x - g[i].x, dy = g[i + 1].y - g[i].y, l2 = dx * dx + dy * dy;
            const float k = l2 > 1e-6f ? std::clamp(((p.x - g[i].x) * dx + (p.y - g[i].y) * dy) / l2, 0.0f, 1.0f) : 0, a = at[i] + k * (at[i + 1] - at[i]);
            const float q = std::hypot(g[i].x + dx * k - p.x, g[i].y + dy * k - p.y);
            if (a >= s && q < best) best = q, where = a, piece = i;
        }
        s = where;
        const Point2 to = point(std::min(whole, s + look)), end = g.back();
        const float left = std::hypot(end.x - p.x, end.y - p.y), off = wrap(std::atan2(to.y - p.y, to.x - p.x) - p.yaw);
        if (left < kStep || (whole - s < 0.2f && std::fabs(off) > 1.5f)) break;
        if (d.spins && std::fabs(off) > 0.6f) {                 // on the spot
            const float turn = std::clamp(off, -0.2f, 0.2f);
            p.yaw += turn, out.length += std::fabs(turn) * kTurn;
            out.steps.push_back({p.x, p.y, p.yaw, out.length});
            continue;
        }
        const float ahead = std::max(std::hypot(to.x - p.x, to.y - p.y), kStep), curve = std::clamp(2 * std::sin(std::clamp(off, -1.57f, 1.57f)) / ahead, -1 / bend, 1 / bend);
        p.yaw += curve * kStep / 2, p.x += std::cos(p.yaw) * kStep, p.y += std::sin(p.yaw) * kStep, p.yaw += curve * kStep / 2;
        out.length += kStep, out.steps.push_back({p.x, p.y, p.yaw, out.length});
        if (n % 2 == 0) worst = std::min(worst, room(p.x, p.y, d.half + 0.5f));
    }
    // The last steps are bent so that it ends where it should.
    const Point2 end = g.back();
    const float ex = end.x - p.x, ey = end.y - p.y, miss = std::hypot(ex, ey), over = std::min(out.length, std::max(6.0f, miss * 8));
    if (miss > 1e-4f) {
        if (out.steps.size() < 2) out.steps.push_back({end.x, end.y, p.yaw, out.length = std::max(miss, 0.01f)});
        else for (Drive::Step& q : out.steps) {
            const float k = over > 0 ? std::clamp(1 - (out.length - q.at) / over, 0.0f, 1.0f) : 1, e = k * k * (3 - 2 * k);
            q.x += ex * e, q.y += ey * e;
        }
        float l = 0;                                            // and measured again
        for (size_t i = 1; i < out.steps.size(); ++i) {
            const Drive::Step& a = out.steps[i - 1];
            Drive::Step& b = out.steps[i];
            const float way = std::hypot(b.x - a.x, b.y - a.y);
            l += way > 0.02f ? way : std::fabs(wrap(b.yaw - a.yaw)) * kTurn;
            b.at = l;
        }
        out.length = l;
    }
    return miss > 2.5f ? -miss : worst;
}

void plan(const Driver& d, Pose from, const std::vector<Point2>& guide, bool faced, float facing, const Room& room, Drive& out) {
    static thread_local std::vector<Point2> g;
    static thread_local std::vector<float> at;
    static thread_local Drive other;
    g = guide;
    if (g.empty()) g.push_back({from.x, from.y});
    if (g.size() < 2) g.push_back(g[0]);
    g[0] = {from.x, from.y};
    const Point2 end = g.back();
    const float straight = std::hypot(end.x - from.x, end.y - from.y);
    // What cannot turn on the spot comes to its place from behind it, if there is a way.
    if (faced && !d.spins && straight > 3 * d.bend) {
        const Point2 b{end.x - std::cos(facing) * d.bend * 1.5f, end.y - std::sin(facing) * d.bend * 1.5f};
        if (room(b.x, b.y, d.half) >= d.half) {
            while (g.size() > 2 && std::hypot(g[g.size() - 2].x - end.x, g[g.size() - 2].y - end.y) < d.bend * 2) g.erase(g.end() - 2);
            g.insert(g.end() - 1, b);
        }
    }
    at.assign(1, 0);
    for (size_t i = 1; i < g.size(); ++i) at.push_back(at.back() + std::hypot(g[i].x - g[i - 1].x, g[i].y - g[i - 1].y));
    float best = -1e9f;
    for (const float look : {std::max(5.0f, d.bend), 3.5f, 2.2f}) {
        const float w = follow(d, from, g, at, look, d.bend, room, other);
        if (w > best) best = w, std::swap(out, other);
        if (best >= d.half) break;
    }
    if (faced && d.spins && !out.steps.empty()) {               // and turns to where it should face
        Drive::Step p = out.steps.back();
        for (float left = wrap(facing - p.yaw); std::fabs(left) > 0.01f;) {
            const float turn = std::clamp(left, -0.25f, 0.25f);
            p.yaw += turn, left -= turn, p.at += std::fabs(turn) * kTurn, out.steps.push_back(p);
        }
        out.length = p.at;
    }
}
}  // namespace physics
