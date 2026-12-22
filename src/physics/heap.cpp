#include "heap.hpp"
#include <algorithm>
#include <cmath>

namespace physics {
float Heap::at(float x, float y) const {
    const float u = (x - x0) / kCell - 0.5f, v = (y - y0) / kCell - 0.5f;
    if (u < 0 || v < 0 || u >= float(w - 1) || v >= float(h - 1)) return 0;
    const int i = int(u), j = int(v);
    const uint8_t* p = &walk[size_t(j) * size_t(w) + size_t(i)];
    const float s = u - float(i), t = v - float(j), a = float(p[0]) + (float(p[1]) - float(p[0])) * s, b = float(p[w]) + (float(p[w + 1]) - float(p[w])) * s;
    return (a + (b - a) * t) * kStep;
}

Heap heapOf(const std::vector<float>& corners) {
    Heap o;
    if (corners.size() < 9) return o;
    float x1 = -1e9f, y1 = -1e9f;
    o.x0 = o.y0 = 1e9f;
    for (size_t k = 0; k + 2 < corners.size(); k += 3) o.x0 = std::min(o.x0, corners[k]), x1 = std::max(x1, corners[k]), o.y0 = std::min(o.y0, corners[k + 1]), y1 = std::max(y1, corners[k + 1]);
    o.x0 -= 3 * Heap::kCell, o.y0 -= 3 * Heap::kCell;           // room for it to run out in
    o.w = std::clamp(int((x1 - o.x0) / Heap::kCell) + 4, 4, 512), o.h = std::clamp(int((y1 - o.y0) / Heap::kCell) + 4, 4, 512);
    const size_t n = size_t(o.w) * size_t(o.h);
    std::vector<float> top(n, 0);
    // Looked at from above at four places a square: a wall is thinner than one.
    constexpr float kFine = Heap::kCell / 2;
    for (size_t t = 0; t + 8 < corners.size(); t += 9) {
        const float *a = &corners[t], *b = a + 3, *c = a + 6, d = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]);
        if (std::fabs(d) < 1e-6f) continue;
        const int i0 = int((std::min({a[0], b[0], c[0]}) - o.x0) / kFine), i1 = int((std::max({a[0], b[0], c[0]}) - o.x0) / kFine), j0 = int((std::min({a[1], b[1], c[1]}) - o.y0) / kFine), j1 = int((std::max({a[1], b[1], c[1]}) - o.y0) / kFine);
        for (int j = std::max(j0, 0); j <= std::min(j1, 2 * o.h - 1); ++j) for (int i = std::max(i0, 0); i <= std::min(i1, 2 * o.w - 1); ++i) {
            const float x = o.x0 + (float(i) + 0.5f) * kFine, y = o.y0 + (float(j) + 0.5f) * kFine;
            const float p = ((b[0] - x) * (c[1] - y) - (c[0] - x) * (b[1] - y)) / d, q = ((c[0] - x) * (a[1] - y) - (a[0] - x) * (c[1] - y)) / d, r = 1 - p - q;
            if (p < 0 || q < 0 || r < 0) continue;
            float& z = top[size_t(j / 2) * size_t(o.w) + size_t(i / 2)];
            z = std::max(z, p * a[2] + q * b[2] + r * c[2]);
        }
    }
    o.top.resize(n), o.walk.resize(n);
    for (size_t k = 0; k < n; ++k) o.top[k] = uint8_t(std::min(255.0f, top[k] / Heap::kStep));
    std::vector<float> now(n), next(n);
    std::vector<uint8_t> open(n);
    for (size_t k = 0; k < n; ++k) open[k] = top[k] < Heap::kClosed, now[k] = open[k] ? top[k] : 0;
    for (int pass = 0; pass < 2; ++pass) {
        for (int j = 0; j < o.h; ++j) for (int i = 0; i < o.w; ++i) {
            float sum = 0, much = 0;
            for (int v = -1; v <= 1; ++v) for (int u = -1; u <= 1; ++u) {
                const int x = i + u, y = j + v;
                const float m = float((2 - std::abs(u)) * (2 - std::abs(v)));
                if (x < 0 || y < 0 || x >= o.w || y >= o.h) { much += m; continue; }       // level ground outside
                if (const size_t k = size_t(y) * size_t(o.w) + size_t(x); open[k] || pass) sum += m * now[k], much += m;
            }
            next[size_t(j) * size_t(o.w) + size_t(i)] = much > 0 ? sum / much : 0;
        }
        now.swap(next);
    }
    for (size_t k = 0; k < n; ++k) o.walk[k] = uint8_t(std::min(255.0f, now[k] / Heap::kStep + 0.5f));
    for (int j = 0; j < o.h; ++j) for (int i = 0; i < o.w; ++i) if (top[size_t(j) * size_t(o.w) + size_t(i)] > 0.7f) {
        const Heap::Stub s{o.x0 + (float(i) + 0.5f) * Heap::kCell, o.y0 + (float(j) + 0.5f) * Heap::kCell};
        if (std::none_of(o.stubs.begin(), o.stubs.end(), [&](const Heap::Stub& q) { return std::hypot(q.x - s.x, q.y - s.y) < 1.2f; })) o.stubs.push_back(s);
    }
    return o;
}
}  // namespace physics
