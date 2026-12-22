// What our side can see of an enemy who is in no battle. The war's reports know that a division is about, and in which square
// of ten kilometres; where its companies are only those of ours know who have them before their eyes. So such a company is
// shown when both are true: its division is reported there (Company::seen, from the campaign), and one of our companies is
// near enough to make it out, by the same measures as in a battle (sim::Battle::look).
#pragma once
#include "sim/sim.hpp"
#include <algorithm>
#include <cmath>
#include <memory>
#include <unordered_map>
#include <vector>

namespace units {

class Eyes {
public:
    // Of app::Stand what matters here: the corner of the ground on the map, and whether the battle's rules hold there.
    struct Place { std::shared_ptr<const sim::Battle> now; double x = 0, y = 0; bool fought = false; };
    // Everybody of ours, wherever he stands. Once whenever the troops have moved.
    void open(const std::vector<Place>& stands, sim::Side ours) {
        ours_ = ours, at_.clear(), weather_ = nullptr;
        for (const Place& s : stands) {
            if (!s.now) continue;
            if (s.fought && !weather_) weather_ = s.now;        // the mist of the battle lies on its neighbours too
            for (const sim::Company& c : s.now->companies) if (c.side == ours && !c.gone() && c.state != sim::State::Routed) {
                const double x = s.x + c.x / 10.0, y = s.y + c.y / 10.0;
                at_[cell(x, y)].push_back({x, y});
            }
        }
    }
    // As Company::seen: 0 nothing, from 300 on that somebody is there, from 600 on who.
    int sees(const Place& s, const sim::Company& c) const {
        if (c.side == ours_ || s.fought) return c.side == ours_ ? 1000 : c.seen;
        if (c.seen < 300 || c.gone()) return 0;
        const sim::Battle& b = *s.now;
        const sim::Cover k = b.ground.coverAt(c.x / 10, c.y / 10);
        const bool armour = sim::types[c.type].vehicles[0].vehicle >= 0;
        const float hide = (c.moving ? 1.0f : 0.45f) * (k == sim::Wood ? 0.45f : k == sim::Buildings ? 0.55f : 1.0f) * (c.moving ? 1.0f : 1 - 0.45f * float(c.dug) / 1000)
            * (c.works && c.posts * 16 >= c.men / 2 ? 0.5f + 0.5f * std::min(1.0f, float(c.men) / 120) : 1.0f);        // the loophole of a dozen men
        const float reach = std::min(sight(b), (armour ? 2600.0f : 1700.0f) * hide * (c.fired ? 1.9f : 1.0f) * (0.12f + 0.88f * b.light()));
        const double x = s.x + c.x / 10.0, y = s.y + c.y / 10.0;
        float best = reach;
        for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i)
            if (auto it = at_.find(cell(x + i * kCell, y + j * kCell)); it != at_.end()) for (auto& [u, v] : it->second) best = std::min(best, float(std::hypot(u - x, v - y)));
        // At the edge of what can be seen a shape, at half of it no doubt. A battle needs minutes for that; here nobody counts them.
        return best >= reach ? 0 : std::min(1000, 300 + int(1400 * (1 - best / reach)));
    }
    float sight(const sim::Battle& b) const { return float(weather_ ? std::min(weather_->visibility(), b.visibility()) : b.visibility()); }

private:
    static constexpr double kCell = 5000;                       // more than anybody sees: 2600 m and nearly twice that for a flash
    static int64_t cell(double x, double y) { return int64_t(std::floor(x / kCell)) << 32 ^ (int64_t(std::floor(y / kCell)) & 0xffffffff); }
    std::unordered_map<int64_t, std::vector<std::pair<double, double>>> at_;
    std::shared_ptr<const sim::Battle> weather_;
    sim::Side ours_ = sim::Side::Germany;
};
}  // namespace units
