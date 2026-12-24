// Plots: ground that people keep, under a barracks or an airfield: mown, level, with nothing growing or standing on it but what was put there.
// They belong to the picture. Only drawn() knows of them; load(), bare(), height(), cover() and whatever a battle or a campaign asks answer as if
// there were none. So a man on a plot is drawn on the levelled ground, while his battle reckons with the slope under it, some metres higher or lower.
#include "world.hpp"
#include <algorithm>
#include <iterator>
#include <utility>

namespace map {
namespace {
constexpr double kSteepest = 0.02;                              // rise by length of an airfield, ours. A yard is quite level: its houses and squares are
float ease(float k) { k = std::clamp(k, 0.0f, 1.0f); return k * k * (3 - 2 * k); }
float toLine(const std::vector<float>& s, float x, float y) {   // metres to the nearest of some segments
    float best = 1e9f;
    for (size_t i = 0; i + 3 < s.size(); i += 4) {
        const float dx = s[i + 2] - s[i], dy = s[i + 3] - s[i + 1], k = std::clamp(((x - s[i]) * dx + (y - s[i + 1]) * dy) / (dx * dx + dy * dy + 1e-6f), 0.0f, 1.0f);
        best = std::min(best, std::hypot(s[i] + dx * k - x, s[i + 1] + dy * k - y));
    }
    return best;
}
}  // namespace

// One of them worked out: everything as seen from its middle.
struct World::Plots::Bed {
    Plot p;
    float c, s, round;                                          // its direction; how far its corners are rounded
    float z, east, north;                                       // the plane it is levelled to
    float reach;                                                // how wide the slope round it is
    double x0, y0, x1, y1;                                      // the slope with it
    std::vector<float> keep;                                    // streams and railways: their banks stay
    float outside(float x, float y) const {                     // metres to its edge, below 0 inside
        const float a = std::fabs(x * c + y * s) - p.along + round, b = std::fabs(y * c - x * s) - p.across + round;
        return std::hypot(std::max(a, 0.0f), std::max(b, 0.0f)) + std::min(std::max(a, b), 0.0f) - round;
    }
    float share(float x, float y) const {                       // of the plane in the height there
        const float d = outside(x, y);
        if (d >= reach) return 0;
        return (1 - ease(d / reach)) * (keep.empty() ? 1 : ease((toLine(keep, x, y) - 6) / 18));
    }
};

World::Plots::Plots() = default;
World::Plots::~Plots() = default;

std::shared_ptr<const World::Plots> World::plan(const std::vector<Plot>& all, const std::shared_ptr<const Plots>& last) const {
    auto out = std::make_shared<Plots>();
    for (const Plot& p : all) {
        if (last) if (auto it = std::find_if(last->beds.begin(), last->beds.end(), [&](auto& b) { return b->p == p; }); it != last->beds.end()) { out->beds.push_back(*it); continue; }
        auto b = std::make_shared<Plots::Bed>();
        b->p = p, b->c = std::cos(p.turn), b->s = std::sin(p.turn), b->round = std::min(p.along, p.across) * (p.kind == Plot::Field ? 0.4f : 0.06f);
        // The plane that lies nearest to the ground as it is, no steeper than it may be.
        constexpr int n = 4;
        double sum = 0, east = 0, north = 0, ee = 0, nn = 0, z[2 * n + 1][2 * n + 1];
        for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) {
            const double a = p.along * i / double(n), l = p.across * j / double(n);
            sum += z[j + n][i + n] = height(p.x + a * b->c - l * b->s, p.y + a * b->s + l * b->c);
        }
        const double mean = sum / ((2 * n + 1) * (2 * n + 1));
        for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) east += (z[j + n][i + n] - mean) * i, north += (z[j + n][i + n] - mean) * j, ee += i * i, nn += j * j;
        east = east / ee * n / p.along, north = north / nn * n / p.across;       // now along and across it, metres to the metre
        if (p.kind == Plot::Yard) east = north = 0;
        else if (const double steep = std::hypot(east, north); steep > kSteepest) east *= kSteepest / steep, north *= kSteepest / steep;
        float most = 0;                                         // to be made up at its edge
        for (int j = -n; j <= n; ++j) for (int i = -n; i <= n; ++i) if (std::abs(i) == n || std::abs(j) == n) most = std::max(most, float(std::fabs(z[j + n][i + n] - mean - east * p.along * i / n - north * p.across * j / n)));
        b->z = float(mean), b->east = float(east * b->c - north * b->s), b->north = float(east * b->s + north * b->c);
        b->reach = std::clamp(8 + 6 * most, 12.0f, 60.0f);
        const double w = std::fabs(p.along * b->c) + std::fabs(p.across * b->s) + b->reach, h = std::fabs(p.along * b->s) + std::fabs(p.across * b->c) + b->reach;
        b->x0 = p.x - w, b->x1 = p.x + w, b->y0 = p.y - h, b->y1 = p.y + h;
        auto keep = [&](double ax, double ay, double bx, double by) { for (double v : {ax - p.x, ay - p.y, bx - p.x, by - p.y}) b->keep.push_back(float(v)); };
        const auto rails = rail(b->x0, b->y0, b->x1, b->y1);
        for (size_t i = 0; i + 3 < rails.size(); i += 4) keep(rails[i], rails[i + 1], rails[i + 2], rails[i + 3]);
        for (const Line& l : rivers(b->x0, b->y0, b->x1, b->y1)) for (size_t i = 0; i + 1 < l.size(); ++i)
            if (std::max(l.xy[2 * i], l.xy[2 * i + 2]) > b->x0 && std::min(l.xy[2 * i], l.xy[2 * i + 2]) < b->x1 && std::max(l.xy[2 * i + 1], l.xy[2 * i + 3]) > b->y0 && std::min(l.xy[2 * i + 1], l.xy[2 * i + 3]) < b->y1)
                keep(l.xy[2 * i], l.xy[2 * i + 1], l.xy[2 * i + 2], l.xy[2 * i + 3]);
        out->beds.push_back(std::move(b));
    }
    return out;
}

void World::setPlots(std::shared_ptr<const Plots> all) {
    std::shared_ptr<const Plots> was;
    { std::lock_guard lock(plotMutex_); was = std::exchange(plots_, all); }
    static const std::vector<std::shared_ptr<const Plots::Bed>> none;
    const auto &a = was ? was->beds : none, &b = all ? all->beds : none;
    for (auto [p, q] : {std::pair{&a, &b}, std::pair{&b, &a}}) for (auto& bed : *p) if (std::find(q->begin(), q->end(), bed) == q->end()) renew(bed->x0, bed->y0, bed->x1, bed->y1), ++plotChanges_;
}

void World::setRuins(std::vector<uint64_t> all) {
    std::vector<uint64_t> other;
    {
        std::lock_guard lock(plotMutex_);
        static const std::vector<uint64_t> none;
        const auto& was = ruins_ ? *ruins_ : none;
        std::set_symmetric_difference(was.begin(), was.end(), all.begin(), all.end(), std::back_inserter(other));
        ruins_ = std::make_shared<const std::vector<uint64_t>>(std::move(all));
    }
    for (const uint64_t id : other) { const double x = int32_t(uint32_t(id >> 32)), y = int32_t(uint32_t(id)); renew(x - 20, y - 20, x + 20, y + 20); }
}

std::shared_ptr<const World::Plots> World::plots() const { std::lock_guard lock(plotMutex_); return plots_; }

// Ground and cover, before roads are drawn and things are put on it.
void World::layPlots(const Plots& all, int level, uint32_t tx, uint32_t ty, Tile& t) const {
    const double size = tileSize(level), c = size / kCells, X = left + tx * size, Y = kY0 + ty * size;
    for (auto& bed : all.beds) {
        const auto& b = *bed;
        if (b.x1 < X - 2 * c || b.y1 < Y - 2 * c || b.x0 > X + size + 2 * c || b.y0 > Y + size + 2 * c) continue;
        const auto first = [&](double v) { return std::max(0, int(std::floor(v / c))); };
        const auto last = [&](double v, int n) { return std::min(n - 1, int(std::ceil(v / c)) + 2); };
        const auto wet = [&](int u, int v) { const uint8_t* o = &t.cover[(size_t(std::min(v, kCoverN - 1)) * kCoverN + size_t(std::min(u, kCoverN - 1))) * 2]; return (o[0] & 15) == Water; };
        for (int j = first(b.y0 - Y); j <= last(b.y1 - Y, kHeightN); ++j) for (int i = first(b.x0 - X); i <= last(b.x1 - X, kHeightN); ++i) {
            const auto x = float(X + (i - 1) * c - b.p.x), y = float(Y + (j - 1) * c - b.p.y);
            const float k = b.share(x, y);
            if (k <= 0 || wet(i, j)) continue;
            uint16_t& h = t.height[size_t(j) * kHeightN + size_t(i)];
            const float was = float(h) * kHeightScale + kHeightBase, now = was + (b.z + b.east * x + b.north * y - was) * k;
            h = uint16_t(std::clamp((now - kHeightBase) / kHeightScale + 0.5f, 0.0f, 65535.0f));
        }
        for (int v = first(b.y0 - Y); v <= last(b.y1 - Y, kCoverN); ++v) for (int u = first(b.x0 - X); u <= last(b.x1 - X, kCoverN); ++u) {
            const auto x = float(X + (u - 0.5) * c - b.p.x), y = float(Y + (v - 0.5) * c - b.p.y);
            if (b.outside(x, y) > 0 || wet(u, v)) continue;
            uint8_t* o = &t.cover[(size_t(v) * kCoverN + size_t(u)) * 2];
            if (b.p.kind == Plot::Yard) o[0] = Turf | Built << 4, o[1] = 90;                // worn by boots: a sixth of it earth and gravel
            else o[0] = Turf | Turf << 4, o[1] = 0;
        }
    }
}

bool World::cleared(const Plots& all, double x, double y) const {
    for (auto& b : all.beds) if (x > b->x0 && x < b->x1 && y > b->y0 && y < b->y1 && b->outside(float(x - b->p.x), float(y - b->p.y)) < 0) return true;
    return false;
}

float World::drawnHeight(double x, double y) const {
    float z = height(x, y);
    if (const auto all = plots()) for (auto& b : all->beds) if (x > b->x0 && x < b->x1 && y > b->y0 && y < b->y1) {
        const auto u = float(x - b->p.x), v = float(y - b->p.y);
        z += (b->z + b->east * u + b->north * v - z) * b->share(u, v);
    }
    return z;
}
}  // namespace map
