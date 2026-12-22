#include "works.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace units {
namespace {
constexpr float kBay = 4.5f, kStep = 1.7f, kBack = 2.3f, kRound = kBay + kBack + 2 * kStep, kIn = 2.2f;       // metres: a bay, the way to the traverse and back, its length, and how far it lies behind
float bend(float u, uint32_t seed) { return 2.2f * std::sin(u / 29 + 6.28f * chance(hashOf(seed, 71))) + 1.1f * std::sin(u / 13 + 6.28f * chance(hashOf(seed, 72))); }
}  // namespace

float bayAt(float u, uint32_t seed, int dug) {
    const float b = bend(u, seed);
    if (dug < kTrench) return b + 0.9f * std::sin(u / 2.1f + 6.28f * chance(hashOf(seed, 73)));       // from hole to hole, never quite straight
    float v = std::fmod(u + kRound * chance(hashOf(seed, 73)), kRound);
    if (v < 0) v += kRound;
    const float in = v < kBay ? 0 : v < kBay + kStep ? (v - kBay) / kStep : v < kBay + kStep + kBack ? 1 : (kRound - v) / kStep;
    return b - kIn * in;
}

Works worksOf(const Cast& c, float x, float y, float dir, int dug, bool wired, uint32_t seed, const std::function<float(float, float)>& room) {
    Works o;
    if (dug < kLinked && !wired) return o;
    const float cd = std::cos(dir), sd = std::sin(dir);
    auto at = [&](float ahead, float left) { return Spot{x + cd * ahead - sd * left, y + sd * ahead + cd * left}; };
    // A line of points becomes trenches wherever there is room for one.
    auto dig = [&](const std::vector<Spot>& line, float depth, float half) {
        std::vector<Spot> run;
        auto end = [&] { if (run.size() > 2) o.ditches.push_back({run, depth, half}); run.clear(); };
        for (const Spot& p : line) if (!room || room(p.x, p.y) > half + 0.25f) run.push_back(p); else end();
        end();
    };
    // Each platoon has a front of its own: the men of one stand on it, Item::front metres ahead of the company's middle.
    std::map<int, std::vector<float>> fronts;
    for (const Item& it : c.items) if (it.trench) fronts[int(std::lround(it.front))].push_back(it.at[Form::Line].y);
    const bool full = dug >= kTrench;
    const float depth = full ? 1.1f : 0.35f + 0.35f * float(dug - kLinked) / float(kTrench - kLinked), half = full ? 0.5f : 0.4f, each = full ? 0.85f : 1.25f;
    struct Line_ { float front, from, to; };
    std::vector<Line_> lines;
    for (auto& [front, us] : fronts) {
        std::sort(us.begin(), us.end());
        float from = us.front();
        for (size_t k = 1; k <= us.size(); ++k) if (k == us.size() || us[k] - us[k - 1] > (full ? 24.0f : 6.0f)) {       // squads are joined only when there was time for it
            lines.push_back({float(front), from - 1.4f, us[k - 1] + 1.4f});
            if (k < us.size()) from = us[k];
        }
    }
    if (dug >= kLinked) for (const Line_& l : lines) {
        std::vector<Spot> line;
        const int n = std::max(2, int((l.to - l.from) / each));
        for (int k = 0; k <= n; ++k) { const float u = l.from + (l.to - l.from) * float(k) / float(n); line.push_back(at(l.front + bayAt(u, seed, dug), u)); }
        dig(line, depth, half);
    }
    if (lines.empty()) return o;
    // Ways to the rear, in zigzag: from every platoon in front to the one behind it, or some way back out of sight.
    const Line_ rear = *std::min_element(lines.begin(), lines.end(), [](auto& a, auto& b) { return a.front < b.front; });
    if (full) for (size_t q = 0; q < lines.size(); ++q) {
        const Line_& l = lines[q];
        const bool last = l.front <= rear.front + 5;
        const float u0 = (l.from + l.to) / 2 + 6 * (chance(hashOf(seed, uint32_t(q), 74)) - 0.5f), u1 = last ? u0 : std::clamp(u0 * 0.3f, rear.from + 2, rear.to - 2);
        const float x0 = l.front + bayAt(u0, seed, dug), x1 = last ? x0 - 34 : rear.front + bayAt(u1, seed, dug), way = std::hypot(x1 - x0, u1 - u0);
        const int n = std::max(3, int(way / 0.9f));
        std::vector<Spot> line;
        for (int k = 0; k <= n; ++k) {
            const float s = float(k) / float(n), d = s * way, ends = std::min({1.0f, d / 3, (way - d) / 3 + (last ? 1.0f : 0.0f)});
            const float zig = (std::fabs(std::fmod(d / 7 + 2, 2.0f) - 1) - 0.5f) * 4.4f * ends;      // seven metres one way, seven the other
            line.push_back(at(x0 + (x1 - x0) * s - (u1 - u0) / way * zig, u0 + (u1 - u0) * s + (x1 - x0) / way * zig));
        }
        dig(line, 1.0f, 0.42f);
    }
    if (!wired) return o;
    // Wire some forty metres before the foremost line, beyond the throw of a grenade, in lengths of 25 m.
    const float foremost = std::max_element(lines.begin(), lines.end(), [](auto& a, auto& b) { return a.front < b.front; })->front;
    float from = 1e9f, to = -1e9f;
    for (const Line_& l : lines) if (l.front > foremost - 5) from = std::min(from, l.from), to = std::max(to, l.to);
    for (float u = from - 6; u < to + 6; u += 31) {
        std::vector<Spot> run;
        auto end = [&] { if (run.size() > 1) o.wire.push_back(run); run.clear(); };
        for (int k = 0; k <= 5; ++k) {
            const float v = u + 5 * float(k);
            const Spot p = at(foremost + 42 + bend(v * 0.8f, seed ^ 5), v);
            if (!room || room(p.x, p.y) > 0.6f) run.push_back(p); else end();
        }
        end();
    }
    return o;
}
}  // namespace units
