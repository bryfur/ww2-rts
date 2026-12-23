#include "roads.hpp"
#include <algorithm>
#include <cmath>
#include <queue>

namespace units {
namespace {
float dist(Spot a, Spot b) { return std::hypot(a.x - b.x, a.y - b.y); }
float onto(Spot q, Spot a, Spot b, Spot& at) {                  // the nearest point of a piece, and how far that is
    const float dx = b.x - a.x, dy = b.y - a.y, u = std::clamp(((q.x - a.x) * dx + (q.y - a.y) * dy) / (dx * dx + dy * dy + 1e-6f), 0.0f, 1.0f);
    at = {a.x + dx * u, a.y + dy * u};
    return dist(q, at);
}
}  // namespace

// ---- A way ------------------------------------------------------------------------------------------------------------
void Way::add(Spot q, float h) {
    if (p.empty()) { p.push_back(q), at.push_back(0), half.push_back(h); return; }
    const float l = dist(p.back(), q);
    if (l < 0.05f) return;
    half.back() = h;                                            // of the piece that begins there
    p.push_back(q), at.push_back(at.back() + l), half.push_back(h);
}
void Way::join(const Way& o) { for (size_t i = 0; i < o.p.size(); ++i) add(o.p[i], i ? o.half[i - 1] : o.half[0]); }
void Way::cut(float from, float to) {
    if (empty()) return;
    from = std::max(from, 0.0f), to = std::min(to, length());
    Way o;
    if (to - from < 0.1f) { *this = o; return; }
    o.add(point(from), width(from));
    for (size_t i = 0; i < p.size(); ++i) if (at[i] > from && at[i] < to) o.add(p[i], half[i ? i - 1 : 0]);
    o.add(point(to), width(to));
    *this = std::move(o);
}
void Way::turn() {
    Way o;
    for (size_t i = p.size(); i-- > 0;) o.add(p[i], half[i]);
    *this = std::move(o);
}
size_t Way::piece(float s) const {
    const auto i = size_t(std::upper_bound(at.begin(), at.end(), s) - at.begin());
    return std::clamp<size_t>(i ? i - 1 : 0, 0, p.size() - 2);
}
Spot Way::point(float s, float* heading) const {
    if (empty()) return p.empty() ? Spot{0, 0} : p[0];
    const size_t i = piece(s);
    const float l = at[i + 1] - at[i], ux = (p[i + 1].x - p[i].x) / l, uy = (p[i + 1].y - p[i].y) / l;
    if (heading) {                                              // turning into a bend within a few metres, as vehicles do
        const float in = s - at[i], bend = std::min(6.0f, l / 2);
        float a = std::atan2(uy, ux);
        auto half = [&](size_t k, float w) { const float b = std::atan2(p[k + 1].y - p[k].y, p[k + 1].x - p[k].x); a += std::remainder(b - a, 6.2831853f) * 0.5f * w; };
        if (in < bend && i > 0) half(i - 1, std::clamp(1 - in / bend, 0.0f, 1.0f));
        else if (l - in < bend && i + 2 < p.size()) half(i + 1, std::clamp(1 - (l - in) / bend, 0.0f, 1.0f));
        *heading = a;
    }
    return {p[i].x + ux * (s - at[i]), p[i].y + uy * (s - at[i])};
}
float Way::nearest(Spot q, float from, float to, float* off, float within) const {
    float best = 1e9f, s = from;
    for (size_t i = piece(from); i + 1 < p.size() && at[i] <= to; ++i) {
        // From a corner so far off the way cannot come near before it has gone that far.
        if (within < 1e8f) if (const float free = dist(q, p[i]) - within - 0.1f; free > at[i + 1] - at[i]) {
            const float on = at[i] + free;
            if (on >= length()) break;
            i = piece(on);
            if (at[i] > to) break;
        }
        Spot u;
        onto(q, p[i], p[i + 1], u);
        const float a = std::clamp(at[i] + dist(p[i], u), from, to), d = dist(q, point(a));
        if (d < best) best = d, s = a;
    }
    if (off) *off = best;
    return s;
}

// ---- What there is ------------------------------------------------------------------------------------------------------
template <class F> void Roads::around(float x0, float y0, float x1, float y1, F f) const {
    const int i0 = std::max(0, int(x0 / kCell)), i1 = std::min(w_ - 1, int(x1 / kCell)), j0 = std::max(0, int(y0 / kCell)), j1 = std::min(h_ - 1, int(y1 / kCell));
    for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) f(size_t(j) * size_t(w_) + size_t(i));
}

void Roads::read(const map::World& world, double x, double y, float w, float h) {
    pieces_.clear(), decks_.clear(), known_ = false;
    w_ = int(w / kCell) + 1, h_ = int(h / kCell) + 1;
    std::vector<std::pair<uint32_t, uint32_t>> in, over;        // cell, number
    auto cells = [&](std::vector<std::pair<uint32_t, uint32_t>>& to, float x0, float y0, float x1, float y1, uint32_t n) { around(x0, y0, x1, y1, [&](size_t c) { to.push_back({uint32_t(c), n}); }); };
    for (const map::Line& l : world.roads(x, y, x + double(w), y + double(h))) for (size_t i = 0; i + 1 < l.size(); ++i) {
        const Spot a{float(l.xy[2 * i] - x), float(l.xy[2 * i + 1] - y)}, b{float(l.xy[2 * i + 2] - x), float(l.xy[2 * i + 3] - y)};
        if (dist(a, b) < 0.1f || std::max(a.x, b.x) < 0 || std::max(a.y, b.y) < 0 || std::min(a.x, b.x) > w || std::min(a.y, b.y) > h) continue;
        cells(in, std::min(a.x, b.x) - 16, std::min(a.y, b.y) - 16, std::max(a.x, b.x) + 16, std::max(a.y, b.y) + 16, uint32_t(pieces_.size()));
        pieces_.push_back({a, b, l.width / 2, l.cls, l.id});
    }
    for (const map::Bridge& b : world.bridges(x, y, x + double(w), y + double(h))) {
        if (b.kind == map::CrossingKind::RailBridge || b.kind == map::CrossingKind::RailOverRoad || b.state == map::BridgeState::Blown) continue;
        const Deck d{float(b.x - x), float(b.y - y), std::cos(b.turn), std::sin(b.turn), b.length / 2, b.width / 2 + 0.6f, b.deck, 0};
        const float r = d.l + d.w + 14;
        cells(over, d.x - r, d.y - r, d.x + r, d.y + r, uint32_t(decks_.size())), decks_.push_back(d);
    }
    auto sort = [&](std::vector<std::pair<uint32_t, uint32_t>>& from, std::vector<uint32_t>& first, std::vector<uint32_t>& list) {
        std::sort(from.begin(), from.end());
        first.assign(size_t(w_) * size_t(h_) + 1, 0), list.clear();
        for (auto& [c, n] : from) ++first[c + 1], list.push_back(n);
        for (size_t i = 1; i < first.size(); ++i) first[i] += first[i - 1];
    };
    sort(in, first_, list_), sort(over, dfirst_, dlist_);
    known_ = true;
}

float Roads::deck(float x, float y, float ground) const {
    if (x < 0 || y < 0 || x >= float(w_) * kCell || y >= float(h_) * kCell || dfirst_.empty()) return ground;
    const size_t c = size_t(y / kCell) * size_t(w_) + size_t(x / kCell);
    for (uint32_t k = dfirst_[c]; k < dfirst_[c + 1]; ++k) {
        const Deck& d = decks_[dlist_[k]];
        const float dx = x - d.x, dy = y - d.y, a = std::fabs(dx * d.c + dy * d.s) - d.l, b = std::fabs(dy * d.c - dx * d.s) - d.w;
        if (b > 1.2f || a > 10) continue;
        ground += (std::max(d.z, ground) - ground) * std::clamp(1 - a / 10, 0.0f, 1.0f) * std::clamp(1 - b / 1.2f, 0.0f, 1.0f);       // and a ramp of 10 m at either end
    }
    return ground;
}

bool Roads::near(Spot q, float reach, Spot& on, float* half, float* heading) const {
    if (!known_) return false;
    float best = reach;
    const Piece* of = nullptr;
    around(q.x - reach, q.y - reach, q.x + reach, q.y + reach, [&](size_t c) {
        for (uint32_t k = first_[c]; k < first_[c + 1]; ++k) {
            Spot u;
            if (const float d = onto(q, pieces_[list_[k]].a, pieces_[list_[k]].b, u); d < best) best = d, on = u, of = &pieces_[list_[k]];
        }
    });
    if (!of) return false;
    if (half) *half = of->half;
    if (heading) *heading = std::atan2(of->b.y - of->a.y, of->b.x - of->a.x);
    return true;
}

// ---- Finding it ---------------------------------------------------------------------------------------------------------
// The cheapest line over squares of 12 m within 300 m of the guide; then every square on a road becomes a point on that road.
bool Roads::lead(const sim::Ground& g, Spot from, const std::vector<Spot>& guide, bool toRoad, Way& out) const {
    constexpr float G = 12, kReach = 300;
    if (!known_ || guide.empty()) return false;
    std::vector<Spot> line{from};
    for (Spot q : guide) if (dist(line.back(), q) > 1) line.push_back(q);
    if (line.size() < 2) return false;
    float x0 = from.x, y0 = from.y, x1 = x0, y1 = y0;
    for (Spot q : line) x0 = std::min(x0, q.x), y0 = std::min(y0, q.y), x1 = std::max(x1, q.x), y1 = std::max(y1, q.y);
    x0 -= kReach, y0 -= kReach, x1 += kReach, y1 += kReach;
    const int W = int((x1 - x0) / G) + 1, H = int((y1 - y0) / G) + 1;
    if (W * H > 90000) return false;
    static thread_local std::vector<float> off, cost, sum;      // from the guide; of a square; from the start
    static thread_local std::vector<int> road, back;            // the piece of road on a square, or -1
    const auto n = size_t(W) * size_t(H);
    off.assign(n, 1e9f), cost.assign(n, 0), sum.assign(n, 1e9f), road.assign(n, -1), back.assign(n, -1);
    auto cell = [&](Spot q) { return size_t(std::clamp(int((q.y - y0) / G), 0, H - 1)) * size_t(W) + size_t(std::clamp(int((q.x - x0) / G), 0, W - 1)); };
    auto centre = [&](size_t c) { return Spot{x0 + (float(c % size_t(W)) + 0.5f) * G, y0 + (float(c / size_t(W)) + 0.5f) * G}; };
    for (size_t k = 0; k + 1 < line.size(); ++k) {
        const Spot a = line[k], b = line[k + 1];
        const int i0 = std::max(0, int((std::min(a.x, b.x) - kReach - x0) / G)), i1 = std::min(W - 1, int((std::max(a.x, b.x) + kReach - x0) / G)), j0 = std::max(0, int((std::min(a.y, b.y) - kReach - y0) / G)), j1 = std::min(H - 1, int((std::max(a.y, b.y) + kReach - y0) / G));
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
            Spot u;
            const size_t c = size_t(j) * size_t(W) + size_t(i);
            off[c] = std::min(off[c], onto(centre(c), a, b, u));
        }
    }
    static thread_local std::vector<uint32_t> seen;
    seen.clear();
    around(x0, y0, x1, y1, [&](size_t c) { for (uint32_t k = first_[c]; k < first_[c + 1]; ++k) seen.push_back(list_[k]); });
    std::sort(seen.begin(), seen.end()), seen.erase(std::unique(seen.begin(), seen.end()), seen.end());
    for (uint32_t k : seen) {
        const Piece& r = pieces_[k];
        const float l = dist(r.a, r.b);
        const int m = int(l / (G * 0.5f)) + 1;
        for (int q = 0; q <= m; ++q) {
            const float u = float(q) / float(m), x = r.a.x + (r.b.x - r.a.x) * u, y = r.a.y + (r.b.y - r.a.y) * u;
            if (x < x0 || y < y0 || x >= x1 || y >= y1) continue;
            int& at = road[cell({x, y})];
            if (at < 0 || r.cls < pieces_[size_t(at)].cls) at = int(k);        // the better one
        }
    }
    for (size_t c = 0; c < n; ++c) {
        if (off[c] > kReach) { cost[c] = -1; continue; }
        const Spot q = centre(c);
        const auto what = g.inside(int(q.x) / g.cell, int(q.y) / g.cell) && q.x >= 0 && q.y >= 0 ? g.coverAt(int32_t(q.x), int32_t(q.y)) : sim::Open;
        const bool bank = q.x >= 0 && q.y >= 0 && g.inside(int(q.x) / g.cell, int(q.y) / g.cell) && g.edge[g.at(int(q.x) / g.cell, int(q.y) / g.cell)] == sim::Bank;
        const float d = off[c] / 220;
        cost[c] = (road[c] >= 0 ? pieces_[size_t(road[c])].cls >= uint8_t(map::RoadClass::Track) ? 1.25f : 1.0f : what == sim::Water ? 40.0f : what == sim::Wood ? 5.0f : what == sim::Buildings ? 4.5f : 3.0f) + (bank && road[c] < 0 ? 8.0f : 0.0f) + d * d * 0.6f;
    }
    // To the end of the guide; or, on the way to somewhere further, to a road near it.
    const size_t start = cell(from), end = cell(line.back());
    std::priority_queue<std::pair<float, size_t>, std::vector<std::pair<float, size_t>>, std::greater<>> open;
    sum[start] = 0, open.push({0, start});
    size_t goal = n;
    float best = 1e9f;
    while (!open.empty()) {
        const auto [s, c] = open.top();
        open.pop();
        if (s > sum[c]) continue;
        if (s > best) break;
        const float left = dist(centre(c), line.back());
        if (c == end || (toRoad && road[c] >= 0 && left < 170)) if (const float t = s + left * (c == end ? 0 : 2.6f); t < best) best = t, goal = c;
        const int x = int(c % size_t(W)), y = int(c / size_t(W));
        for (int k = 0; k < 8; ++k) {
            static constexpr int dx[] = {1, -1, 0, 0, 1, 1, -1, -1}, dy[] = {0, 0, 1, -1, 1, -1, 1, -1};
            const int u = x + dx[k], v = y + dy[k];
            if (u < 0 || v < 0 || u >= W || v >= H) continue;
            const size_t m = size_t(v) * size_t(W) + size_t(u);
            if (cost[m] < 0) continue;
            const float t = s + (cost[c] + cost[m]) * 0.5f * G * (k < 4 ? 1.0f : 1.41421f);
            if (t < sum[m]) sum[m] = t, back[m] = int(c), open.push({t, m});
        }
    }
    if (goal == n) return false;
    std::vector<size_t> steps;
    for (size_t c = goal;; c = size_t(back[c])) { steps.push_back(c); if (back[c] < 0) break; }
    std::reverse(steps.begin(), steps.end());
    struct Point { Spot q; float half; };
    std::vector<Point> pts{{from, 0}};
    auto known = [&](Spot q) { Spot on; float half = 0; return near(q, 3, on, &half) ? half : 0.0f; };
    pts[0].half = known(from);
    uint32_t last = 0;
    for (size_t i = 0; i < steps.size(); ++i) {
        const Spot q = centre(steps[i]);
        if (road[steps[i]] < 0) { if (i % 3 == 0 && i + 1 < steps.size()) pts.push_back({q, 0}); continue; }
        // On which road? Rather go on along the one it is on.
        float at = 1e9f;
        Point p{q, 0};
        uint32_t id = 0;
        around(q.x, q.y, q.x, q.y, [&](size_t c) {
            for (uint32_t k = first_[c]; k < first_[c + 1]; ++k) {
                const Piece& r = pieces_[list_[k]];
                Spot u;
                const float d = onto(q, r.a, r.b, u) + (r.id == last ? 0 : 3) + float(r.cls) * 0.3f;
                if (d < at) at = d, p = {u, r.half}, id = r.id;
            }
        });
        if (at < 16) pts.push_back(p), last = id;
        else pts.push_back({q, 0});
    }
    if (goal == end) pts.push_back({line.back(), known(line.back())});
    // Squares are coarser than roads: take out what goes back on itself, then straighten what was nearly straight.
    for (bool again = true; again;) {
        again = false;
        for (size_t i = 1; i + 1 < pts.size(); ++i) {
            const Spot a = pts[i - 1].q, b = pts[i].q, c = pts[i + 1].q;
            const float u = dist(a, b), v = dist(b, c);
            if (u < 1.5f || v < 1.5f || ((b.x - a.x) * (c.x - b.x) + (b.y - a.y) * (c.y - b.y)) < -0.1f * u * v) { pts.erase(pts.begin() + long(i)), again = true; if (i > 1) i -= 2; else --i; }
        }
    }
    std::vector<uint8_t> keep(pts.size(), 0);
    std::vector<std::pair<size_t, size_t>> todo{{0, pts.size() - 1}};
    keep.front() = keep.back() = 1;
    while (!todo.empty()) {
        const auto [a, b] = todo.back();
        todo.pop_back();
        float worst = 0;
        size_t k = a;
        for (size_t i = a + 1; i < b; ++i) { Spot u; if (const float d = onto(pts[i].q, pts[a].q, pts[b].q, u) * (pts[i].half > 0 ? 1.0f : 0.35f); d > worst) worst = d, k = i; }
        for (size_t i = a + 1; i < b && worst <= 0.6f; ++i) if ((pts[i].half > 0) != (pts[a].half > 0) || (pts[i].half > 0) != (pts[b].half > 0)) worst = 1, k = i;      // where it leaves a road
        if (worst > 0.6f) keep[k] = 1, todo.push_back({a, k}), todo.push_back({k, b});
    }
    // Round the corners off a little, or lorries would turn on the spot.
    std::vector<Point> bare;
    for (size_t i = 0; i < pts.size(); ++i) if (keep[i]) bare.push_back(pts[i]);
    out = {};
    for (size_t i = 0; i < bare.size(); ++i) {
        const float h = i + 1 < bare.size() ? std::min(bare[i].half, bare[i + 1].half) : bare[i].half;
        if (!i || i + 1 == bare.size()) { out.add(bare[i].q, h); continue; }
        const Spot a = bare[i - 1].q, b = bare[i].q, c = bare[i + 1].q;
        const float u = dist(a, b), v = dist(b, c), r = std::min({u * 0.4f, v * 0.4f, 9.0f}), before = std::min(bare[i - 1].half, bare[i].half);
        const Spot s{b.x + (a.x - b.x) / u * r, b.y + (a.y - b.y) / u * r}, e{b.x + (c.x - b.x) / v * r, b.y + (c.y - b.y) / v * r};
        for (int q = 0; q <= 3; ++q) { const float t = float(q) / 3, o = 1 - t; out.add({o * o * s.x + 2 * o * t * b.x + t * t * e.x, o * o * s.y + 2 * o * t * b.y + t * t * e.y}, q ? std::max(before, h) : before); }
    }
    return !out.empty();
}
}  // namespace units
