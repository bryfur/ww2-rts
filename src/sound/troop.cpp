#include "troop.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace sound {
Troop::Role roleOf(const char* s) {
    static const struct { const char* name; Troop::Role role; } all[] = {{"", Troop::Fighting}, {"medical", Troop::Medical}, {"wounded", Troop::Wounded}, {"prisoners", Troop::Captives}, {"guards", Troop::Guards},
        {"refugees", Troop::People}, {"airfield", Troop::Airfield}, {"hospital", Troop::Hospital}, {"dump", Troop::Dump}, {"railhead", Troop::Railhead}, {"staff", Troop::Staff}, {"office", Troop::Staff}};
    for (auto& a : all) if (!std::strcmp(a.name, s)) return a.role;
    return Troop::Supply;
}
void muster(const sim::Battle& before, const sim::Battle& now, float between, sim::Side player, int key, std::vector<Troop>& out) {
    using namespace sim;
    out.assign(now.companies.size(), {});
    const float minutes = float(std::max(1, now.seconds() - before.seconds())) / 60;
    for (size_t i = 0; i < out.size() && i < before.companies.size(); ++i) {
        const Company &c = now.companies[i], &o = before.companies[i];
        Troop& t = out[i];
        t.id = int64_t(key) << 20 | int64_t(i), t.ours = c.side == player, t.known = t.ours ? 1 : std::clamp((float(o.seen) + float(c.seen - o.seen) * between - 300) / 300, 0.0f, 1.0f);
        if (c.gone()) continue;
        const CompanyType& ty = types[c.type];
        auto has = [&](const char* s) { return std::strstr(ty.name, s) != nullptr; };
        const float mx = float(c.x - o.x) / 10, my = float(c.y - o.y) / 10;
        t.x = float(o.x) / 10 + mx * between, t.y = float(o.y) / 10 + my * between, t.dirX = float(c.faceX) / 1000, t.dirY = float(c.faceY) / 1000;
        t.pace = std::hypot(mx, my) / minutes, t.men = c.men, t.firing = c.fired, t.running = c.fired || c.moving || o.moving;
        // Fast means mounted; near the enemy everybody is on foot.
        const bool horse = has("uhlan") || has("cavalry") || has("horse");
        t.way = ty.branch == Branch::Train ? Troop::Rail : c.vehiclesRunning() > 0 ? Troop::Own : horse ? t.pace > 80 || t.pace < 5 ? Troop::Horse : Troop::Foot : t.pace <= 110 ? Troop::Foot : has("motorcycle") ? Troop::Cycle : Troop::Truck;
        for (int k = 0; k < kKinds; ++k) if (ty.vehicles[k].vehicle >= 0 && ty.branch != Branch::Train) {
            const char* n = vehicles[ty.vehicles[k].vehicle].name;
            (std::strstr(n, "car") ? t.cars : std::strstr(n, "Panzer II") || std::strstr(n, "Panzer IV") ? t.heavy : t.light) += uint8_t(std::min<int>(200, c.running[k]));
        }
    }
}
}  // namespace sound
