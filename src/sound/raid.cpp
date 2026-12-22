#include "raid.hpp"
#include <cmath>

namespace sound {
namespace {
// Where a raid was sent, and whether it has picked its mark: in battles that say so.
template <class S> Point sent(const S& s) {
    if constexpr (requires { s.picked; }) if (s.picked) return {float(s.sentX), float(s.sentY)};
    return {float(s.x), float(s.y)};
}
template <class S> bool picked(const S& s) {
    if constexpr (requires { s.picked; }) return s.picked;
    else return false;
}
float chance(uint32_t a, uint32_t b, uint32_t c) {
    uint32_t h = (a * 0x9e3779b1u + 7) ^ (b * 0x85ebca77u + 0x2545f491u) ^ (c * 0xc2b2ae3du);
    for (int k = 0; k < 2; ++k) h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u, h ^= h >> 15;
    return float(h >> 8) * (1.0f / 16777216.0f);
}
}  // namespace

Point Raid::target(int plane) const {
    if (size_t(plane) * 5 < falls.size()) return falls[size_t(plane) * 5];
    return guess(plane);
}
Point Raid::guess(int plane) const {
    const float a = chance(uint32_t(tick), uint32_t(plane), 1) * 6.28318f, r = 105 * std::sqrt(-2 * std::log(std::max(0.03f, chance(uint32_t(tick), uint32_t(plane), 2))));
    return {std::cos(a) * r, std::sin(a) * r};
}
Point Raid::small(int plane, uint32_t which) const {
    if (const size_t k = size_t(plane) * 5; k < falls.size()) return {falls[k + 1 + which].x - falls[k].x, falls[k + 1 + which].y - falls[k].y};
    const float a = 6.28318f * chance(uint32_t(tick), uint32_t(plane), 90 + which), w = 14 + 16 * chance(uint32_t(tick), uint32_t(plane), 95 + which);
    return {std::cos(a) * w, std::sin(a) * w};
}
Point Raid::over(int plane, const app::Reel& reel) const {
    const float k = std::clamp(float(reel.since(tick * 60.0)) / 2.2f, 0.0f, 1.0f), s = k * k * (3 - 2 * k);
    const Point a = aim(reel), g = guess(plane), t = target(plane);
    return {a.x + g.x + (t.x - g.x) * s, a.y + g.y + (t.y - g.y) * s};
}
Point Raid::aim(const app::Reel& reel) const {
    // They turn to it as soon as it is known. That is long before anybody sees them, unless the clock flies.
    const float k = found > 0 || state == Hits ? std::clamp(float(reel.since((found > 0 ? found : tick) * 60.0)) / 2.2f, 0.0f, 1.0f) : 0, s = k * k * (3 - 2 * k);
    return {px + (x - px) * s, py + (y - py) * s};
}

// In level at 760 m, down at nearly seventy degrees, bombs away at 200, and off over the trees. Real dives began at
// several thousand metres and released at about 450 [from memory]; this is lower and shorter, so that it can be seen.
Plane planeAt(float t, bool dives) {
    if (!dives) return {t * 85, 760, 0};
    static const float key[][3] = {{-24, -1780, 760}, {-15, -1010, 760}, {-7.2f, -345, 758}, {-6, -262, 700}, {-1.4f, -62, 205}, {-0.2f, 10, 92}, {1.4f, 150, 62}, {4, 395, 100}, {9, 850, 290}, {18, 1650, 620}};
    constexpr int n = int(sizeof key / sizeof *key);
    auto at = [&](float u, int c) {                             // smooth through the keys, however they are spaced
        int i = 0;
        while (i < n - 2 && u > key[i + 1][0]) ++i;
        auto slope = [&](int k) { const int p = std::max(k - 1, 0), q = std::min(k + 1, n - 1); return (key[q][c] - key[p][c]) / (key[q][0] - key[p][0]); };
        const float h = key[i + 1][0] - key[i][0], s = (u - key[i][0]) / h, s2 = s * s, s3 = s2 * s;
        return (2 * s3 - 3 * s2 + 1) * key[i][c] + (s3 - 2 * s2 + s) * h * slope(i) + (3 * s2 - 2 * s3) * key[i + 1][c] + (s3 - s2) * h * slope(i + 1);
    };
    const float dx = at(t + 0.1f, 1) - at(t - 0.1f, 1), dz = at(t + 0.1f, 2) - at(t - 0.1f, 2);
    return {at(t, 1), at(t, 2), std::atan2(-dz, dx)};
}

void follow(std::vector<Raid>& raids, const sim::Battle& before, const sim::Battle& now) {
    const int ahead = int((2.5f - kComes) * kFastest / 60) + 1;        // seen coming
    // From their own side of the field, not quite straight: from where the middle of their companies is to where they are sent.
    auto heading = [&](sim::Side side, int tick, Point to) {
        double x[2] = {}, y[2] = {};
        int n[2] = {};
        for (const auto& c : now.companies) if (!c.gone()) x[c.side == side] += c.x / 10.0, y[c.side == side] += c.y / 10.0, ++n[c.side == side];
        for (int q : {0, 1}) if (n[q]) x[q] /= n[q], y[q] /= n[q];
        const double dx = n[0] && n[1] ? x[0] - x[1] : n[1] ? to.x - x[1] : 0, dy = n[0] && n[1] ? y[0] - y[1] : n[1] ? to.y - y[1] : 0;
        return (std::hypot(dx, dy) > 1 ? float(std::atan2(dy, dx)) : side == sim::Side::Germany ? 0.0f : 3.14159f) + (chance(uint32_t(tick), 5, 3) - 0.5f) * 1.1f;
    };
    for (const auto& s : now.strikes) {
        if (s.tick < now.tick || s.tick > now.tick + ahead) continue;
        const Point o = sent(s);
        const auto it = std::find_if(raids.begin(), raids.end(), [&](const Raid& r) { return r.tick == s.tick && r.side == s.side && r.px == o.x && r.py == o.y; });
        if (it == raids.end()) {                                // picked before anybody looked: they come straight at it
            raids.push_back({o.x, o.y, float(s.x), float(s.y), heading(s.side, s.tick, o), s.tick, s.aircraft, s.side});
            if (picked(s)) raids.back().found = 1;
        } else if (picked(s) && it->state == Raid::Coming && !(it->found > 0)) it->x = float(s.x), it->y = float(s.y), it->found = now.seconds() / 60.0;
    }
    for (Raid& r : raids) if (r.tick <= before.tick && r.state == Raid::Coming) r.state = Raid::Nothing;                 // unless they flew
    for (const auto& s : now.bombed) {
        if (std::any_of(raids.begin(), raids.end(), [&](const Raid& r) { return r.state == Raid::Hits && r.tick == s.tick && r.side == s.side && r.x == float(s.x) && r.y == float(s.y); })) continue;       // seen in an earlier beat
        Raid* best = nullptr;
        auto off = [&](const Raid& r) { return std::hypot(r.px - sent(s).x, r.py - sent(s).y); };
        for (Raid& r : raids) if (r.tick == s.tick && r.side == s.side && r.state == Raid::Nothing && (!best || off(r) < off(*best))) best = &r;
        if (!best) raids.push_back({sent(s).x, sent(s).y, 0, 0, heading(s.side, s.tick, sent(s)), std::min(s.tick, before.tick), s.aircraft, s.side}), best = &raids.back();
        best->x = float(s.x), best->y = float(s.y), best->state = Raid::Hits;
    }
    std::erase_if(raids, [&](const Raid& r) { return float(now.seconds() / 60.0 - 1 - r.tick) > (2.5f + kGone + float(r.aircraft) * 0.28f) * kFastest / 60 + 1.2f; });
}
}  // namespace sound
