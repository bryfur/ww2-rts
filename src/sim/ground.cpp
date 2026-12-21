#include "sim.hpp"
#include <algorithm>
#include <cmath>
#include <queue>

namespace sim {

Cover Ground::coverAt(int32_t x, int32_t y) const {
    int i = x / cell, j = y / cell;
    return x < 0 || y < 0 || !inside(i, j) ? Open : Cover(cover[at(i, j)]);
}

// Can a man at a see a man at b? Hills block, and so do more than two cells of wood or houses on the way
// (not counting the edge either stands in).
bool Ground::line(int32_t ax, int32_t ay, int32_t bx, int32_t by) const {
    int x0 = ax / cell, y0 = ay / cell, x1 = bx / cell, y1 = by / cell;
    if (!inside(x0, y0) || !inside(x1, y1)) return false;
    int n = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
    if (n <= 2) return true;
    float ha = float(height[at(x0, y0)]) + 22, hb = float(height[at(x1, y1)]) + 18;
    int thick = 0;
    for (int i = 1; i < n; ++i) {
        float k = float(i) / float(n);
        int x = x0 + int(std::lround(float(x1 - x0) * k)), y = y0 + int(std::lround(float(y1 - y0) * k));
        size_t c = at(x, y);
        float ray = ha + (hb - ha) * k, g = height[c];
        if (g > ray) return false;
        if (i <= 2 || i >= n - 2) continue;
        uint8_t v = cover[c];
        if ((v == Wood && g + 130 > ray) || (v == Buildings && g + 55 > ray)) if (++thick > 2) return false;
        if (edge[c] == Bank && g + 20 > ray) return false;
    }
    return true;
}

float Ground::sight(int32_t ax, int32_t ay, int32_t bx, int32_t by) const {
    float dx = float(bx - ax), dy = float(by - ay), d = std::sqrt(dx * dx + dy * dy) + 1;
    auto px = int32_t(-dy / d * 110), py = int32_t(dx / d * 110);
    int n = 0;
    for (int k = -1; k <= 1; ++k) n += line(ax, ay, bx + px * k, by + py * k) || (k && line(ax + px * k, ay + py * k, bx, by));
    return float(n) / 3;
}

// Cheapest way over 64 m squares. Vehicles cannot cross a railway bank except at a crossing.
bool Ground::path(int32_t x0, int32_t y0, int32_t x1, int32_t y1, bool vehicle, std::vector<int32_t>& out) const {
    out.clear();
    const int S = 2, W = w / S, H = h / S, size = cell * S;
    auto clampCell = [&](int32_t v, int n) { return std::clamp(int(v / size), 0, n - 1); };
    int sx = clampCell(x0, W), sy = clampCell(y0, H), gx = clampCell(x1, W), gy = clampCell(y1, H);
    if (sx == gx && sy == gy) { out = {x1, y1}; return true; }
    auto cost = [&](int x, int y) {
        int c = 10;
        bool bank = false, crossing = false;
        for (int j = 0; j < S; ++j) for (int i = 0; i < S; ++i) {
            size_t a = at(x * S + i, y * S + j);
            if (cover[a] == Water) c += vehicle ? 60 : 30;
            if (cover[a] == Wood) c += vehicle ? 7 : 2;
            if (cover[a] == Buildings) c += 1;
            bank |= edge[a] == Bank, crossing |= edge[a] == Crossing;
        }
        if (bank && !crossing) { if (vehicle) return -1; c += 15; }
        return c;
    };
    std::vector<int> best(size_t(W) * size_t(H), INT32_MAX), from(size_t(W) * size_t(H), -1);
    using Node = std::pair<int, int>;
    std::priority_queue<Node, std::vector<Node>, std::greater<>> open;
    int start = sy * W + sx, goal = gy * W + gx;
    best[size_t(start)] = 0, open.push({0, start});
    static const int dx[8] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[8] = {0, 0, 1, -1, 1, -1, 1, -1};
    auto guess = [&](int x, int y) { int a = std::abs(x - gx), b = std::abs(y - gy); return 10 * std::max(a, b) + 4 * std::min(a, b); };
    while (!open.empty()) {
        auto [f, n] = open.top();
        open.pop();
        if (n == goal) break;
        int x = n % W, y = n / W, g = best[size_t(n)];
        if (f > g + guess(x, y)) continue;
        for (int k = 0; k < 8; ++k) {
            int u = x + dx[k], v = y + dy[k];
            if (u < 0 || v < 0 || u >= W || v >= H) continue;
            int c = cost(u, v);
            if (c < 0) continue;
            if (k > 3) {                                        // no slipping through the corner of a bank
                if (vehicle && (cost(x + dx[k], y) < 0 || cost(x, y + dy[k]) < 0)) continue;
                c = c * 14 / 10;
            }
            int m = v * W + u;
            if (g + c < best[size_t(m)]) best[size_t(m)] = g + c, from[size_t(m)] = n, open.push({g + c + guess(u, v), m});
        }
    }
    if (from[size_t(goal)] < 0) return false;
    out = {x1, y1};
    for (int n = from[size_t(goal)]; n != start && n >= 0; n = from[size_t(n)]) out.push_back((n % W) * size + size / 2), out.push_back((n / W) * size + size / 2);
    return true;
}

}  // namespace sim
