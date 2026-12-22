#include "drive.hpp"
#include <algorithm>
#include <functional>

namespace physics {
namespace {
constexpr float kPi = 3.14159265f, kStep = 0.5f;
float wrap(float a) { return std::fabs(a) <= kPi ? a : std::remainder(a, 2 * kPi); }
float len(float x, float y) { return std::sqrt(x * x + y * y); }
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
    out.steps.assign(1, {p.x, p.y, p.yaw, 0}), out.length = out.reverse = 0;
    const float whole = at.back(), step = whole > 40 ? 2 * kStep : kStep;       // a long way in longer steps: nobody sees them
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
            const float q = len(g[i].x + dx * k - p.x, g[i].y + dy * k - p.y);
            if (a >= s && q < best) best = q, where = a, piece = i;
        }
        s = where;
        const Point2 to = point(std::min(whole, s + look)), end = g.back();
        const float left = len(end.x - p.x, end.y - p.y), off = wrap(std::atan2(to.y - p.y, to.x - p.x) - p.yaw);
        if (left < step || (whole - s < 0.2f && std::fabs(off) > 1.5f)) break;
        if (d.spins && std::fabs(off) > 0.6f) {                 // on the spot
            const float turn = std::clamp(off, -0.2f, 0.2f);
            p.yaw += turn, out.length += std::fabs(turn) * kTurn;
            out.steps.push_back({p.x, p.y, p.yaw, out.length});
            continue;
        }
        const float ahead = std::max(len(to.x - p.x, to.y - p.y), step), curve = std::clamp(2 * std::sin(std::clamp(off, -1.57f, 1.57f)) / ahead, -1 / bend, 1 / bend);
        p.yaw += curve * step / 2, p.x += std::cos(p.yaw) * step, p.y += std::sin(p.yaw) * step, p.yaw += curve * step / 2;
        out.length += step, out.steps.push_back({p.x, p.y, p.yaw, out.length});
        if (step > kStep || n % 2 == 0) worst = std::min(worst, room(p.x, p.y, d.half + 0.5f));
    }
    // The last steps are bent so that it ends where it should.
    const Point2 end = g.back();
    const float ex = end.x - p.x, ey = end.y - p.y, miss = len(ex, ey), over = std::min(out.length, std::max(6.0f, miss * 8));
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
            const float way = len(b.x - a.x, b.y - a.y);
            l += way > 0.02f ? way : std::fabs(wrap(b.yaw - a.yaw)) * kTurn;
            b.at = l;
        }
        out.length = l;
    }
    return miss > 2.5f ? -miss : worst;
}

// Where the guide leads through something: the shortest way round it, over squares of 2 m, keeping away from walls.
static bool around(Point2 from, Point2 to, float half, const Room& room, std::vector<Point2>& out) {
    constexpr float kCell = 2;
    const float margin = 36, x0 = std::min(from.x, to.x) - margin, y0 = std::min(from.y, to.y) - margin;
    const int w = int((std::max(from.x, to.x) + margin - x0) / kCell) + 1, h = int((std::max(from.y, to.y) + margin - y0) / kCell) + 1;
    if (w * h > 24000) return false;
    static thread_local std::vector<float> cost;
    static thread_local std::vector<int> back;
    static thread_local std::vector<int8_t> free;
    cost.assign(size_t(w) * size_t(h), 1e9f), back.assign(cost.size(), -1), free.assign(cost.size(), -1);
    auto cell = [&](Point2 p) { return int((p.y - y0) / kCell) * w + int((p.x - x0) / kCell); };
    auto middle = [&](int c) { return Point2{x0 + (float(c % w) + 0.5f) * kCell, y0 + (float(c / w) + 0.5f) * kCell}; };
    auto dear = [&](int c) {                                    // times the way; 0: closed
        if (free[size_t(c)] < 0) { const Point2 m = middle(c); const float r = room(m.x, m.y, half + 1.5f); free[size_t(c)] = int8_t(r < half * 0.8f ? 0 : r < half + 1 ? 2 : 1); }
        return free[size_t(c)];
    };
    using Open = std::pair<float, int>;
    std::vector<Open> open;
    const int start = cell(from), goal = cell(to);
    auto far = [&](int c) { return kCell * len(float(c % w - goal % w), float(c / w - goal / w)); };
    cost[size_t(start)] = 0, open.push_back({far(start), start});
    while (!open.empty()) {
        std::pop_heap(open.begin(), open.end(), std::greater<>());
        const auto [f, c] = open.back();
        open.pop_back();
        if (c == goal) break;
        if (f > cost[size_t(c)] + far(c) + 1e-3f) continue;
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
            const int x = c % w + i, y = c / w + j, n = y * w + x;
            if ((!i && !j) || x < 0 || y < 0 || x >= w || y >= h) continue;
            const int k = n == goal ? 1 : dear(n);
            if (!k) continue;
            if (const float v = cost[size_t(c)] + kCell * (i && j ? 1.4142f : 1.0f) * float(k); v < cost[size_t(n)] - 1e-4f) cost[size_t(n)] = v, back[size_t(n)] = c, open.push_back({v + far(n), n}), std::push_heap(open.begin(), open.end(), std::greater<>());
        }
    }
    if (back[size_t(goal)] < 0) return false;
    out.assign(1, to);
    for (int c = back[size_t(goal)]; c >= 0 && c != start; c = back[size_t(c)]) out.push_back(middle(c));
    out.push_back(from), std::reverse(out.begin(), out.end());
    // Straight wherever one can see that far.
    std::vector<Point2> kept{out[0]};
    for (size_t i = 0; i + 1 < out.size();) {
        size_t j = out.size() - 1;
        for (; j > i + 1; --j) {
            const float dx = out[j].x - out[i].x, dy = out[j].y - out[i].y, l = len(dx, dy);
            bool clear = true;
            for (float s = 1; s < l && clear; s += 1.5f) clear = room(out[i].x + dx / l * s, out[i].y + dy / l * s, half + 0.3f) >= half;
            if (clear) break;
        }
        kept.push_back(out[i = j]);
    }
    out = std::move(kept);
    return true;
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
    const float straight = len(end.x - from.x, end.y - from.y);
    // A short way to a place behind it is made in reverse.
    const bool backwards = straight < 4 * d.bend + 4 && std::cos(std::atan2(end.y - from.y, end.x - from.x) - from.yaw) < -0.25f;
    if (backwards) from.yaw = wrap(from.yaw + kPi), facing += kPi;
    // What cannot turn on the spot comes to its place from behind it, if there is a way.
    if (faced && !d.spins && straight > 3 * d.bend) {
        const Point2 b{end.x - std::cos(facing) * d.bend * 1.5f, end.y - std::sin(facing) * d.bend * 1.5f};
        if (room(b.x, b.y, d.half) >= d.half) {
            while (g.size() > 2 && len(g[g.size() - 2].x - end.x, g[g.size() - 2].y - end.y) < d.bend * 2) g.erase(g.end() - 2);
            g.insert(g.end() - 1, b);
        }
    }
    at.assign(1, 0);
    for (size_t i = 1; i < g.size(); ++i) at.push_back(at.back() + len(g[i].x - g[i - 1].x, g[i].y - g[i - 1].y));
    float best = -1e9f;
    for (const float look : {std::max(5.0f, d.bend), 3.5f, 2.2f}) {
        const float w = follow(d, from, g, at, look, d.bend, room, other);
        if (w > best) best = w, std::swap(out, other);
        if (best >= d.half) break;
    }
    if (best < 0.2f && room(end.x, end.y, 1) > 0.2f && around({from.x, from.y}, end, d.half, room, g)) {
        at.assign(1, 0);
        for (size_t i = 1; i < g.size(); ++i) at.push_back(at.back() + len(g[i].x - g[i - 1].x, g[i].y - g[i - 1].y));
        for (const float look : {4.0f, 2.2f}) if (const float w = follow(d, from, g, at, look, d.bend, room, other); w > best) best = w, std::swap(out, other);
    }
    if (faced && d.spins && !out.steps.empty()) {               // and turns to where it should face
        Drive::Step p = out.steps.back();
        for (float left = wrap(facing - p.yaw); std::fabs(left) > 0.01f;) {
            const float turn = std::clamp(left, -0.25f, 0.25f);
            p.yaw += turn, left -= turn, p.at += std::fabs(turn) * kTurn, out.steps.push_back(p);
        }
        out.length = p.at;
    }
    // A car before a wall backs off first, and then has room to turn.
    if (!d.spins && best < 0.2f && room(from.x, from.y, 1) > 0) {
        static thread_local Drive on, whole;
        for (const float gone : {5.0f, 9.0f, 13.0f}) for (const float bend : {0.0f, 1.0f, -1.0f}) {
            Pose p = from;
            whole.steps.assign(1, {p.x, p.y, p.yaw, 0});
            float least = 1e9f;
            for (float s = kStep; s <= gone && least > 0.2f; s += kStep) {
                p.yaw -= bend * kStep / d.bend, p.x -= std::cos(p.yaw) * kStep, p.y -= std::sin(p.yaw) * kStep;
                whole.steps.push_back({p.x, p.y, p.yaw, s}), least = std::min(least, room(p.x, p.y, d.half + 0.5f));
            }
            if (least <= std::max(best, 0.2f)) continue;
            g.assign(1, {p.x, p.y});
            if (!around({p.x, p.y}, end, d.half, room, g)) continue;
            at.assign(1, 0);
            for (size_t i = 1; i < g.size(); ++i) at.push_back(at.back() + len(g[i].x - g[i - 1].x, g[i].y - g[i - 1].y));
            for (const float look : {4.0f, 2.2f}) if (const float w = std::min(least, follow(d, p, g, at, look, d.bend, room, on)); w > best) {
                best = w, out.steps = whole.steps, out.reverse = whole.steps.back().at;
                for (size_t i = 1; i < on.steps.size(); ++i) out.steps.push_back(on.steps[i]), out.steps.back().at += out.reverse;
                out.length = out.reverse + on.length;
            }
            if (best >= d.half * 0.8f) break;
        }
    }
    if (backwards) out.reverse = out.length;
    if (backwards) for (Drive::Step& q : out.steps) q.yaw += kPi;
}
}  // namespace physics
