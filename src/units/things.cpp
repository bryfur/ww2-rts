#include "things.hpp"
#include "looks.hpp"
#include "packed.hpp"
#include <algorithm>
#include <cmath>

namespace units {
namespace {
constexpr float kReach = 7000;                                  // metres from the eye
uint32_t snorm2(float x, float y) {
    auto q = [](float v) { return uint32_t(uint16_t(int16_t(std::clamp(v, -1.0f, 1.0f) * 32767))); };
    return q(x) | q(y) << 16;
}
// Houses and what is fixed to the ground.
bool built(const std::string& name) {
    for (const char* k : {"Barracks", "Range", "AmmoShed", "WatchTower", "Flagpole", "Obstacles", "TankWash", "HorseRail", "BicycleStand", "CoalHeap", "DungHeap", "Hangar", "ControlTower", "Hut_", "FuelTank"}) if (name.rfind(k, 0) == 0) return true;
    return false;
}
constexpr float kHangars = 5400;                                 // so far hangars are models: beyond, the shapes of src/render/bridges.cpp
}  // namespace

void Things::draw(app::View& v, const app::Game& g, const Moment& m, Figures& f) {
    count = 0, ++frame_;
    v.terrain.bridges().fields = 0;
    for (const app::Thing& t : g.things) {
        const float dx = float(t.x - m.ex), dy = float(t.y - m.ey);
        const bool flies = t.z != 0 || t.pitch != 0 || t.roll != 0;
        if (std::hypot(dx, dy) > kReach) continue;
        const float exag = v.terrain.frame.exag, base = v.terrain.groundAt(t.x, t.y);
        Figures::Figure a{dx, dy, (base + t.z) * exag - float(m.ez), t.yaw, 0, 0, 1, 0x00808080};
        const float d = std::hypot(a.x, a.y, a.z);
        if (d > kReach || !m.sees(a.x, a.y, a.z, 80)) continue;
        const std::string* country = nullptr;
        for (auto& c : v.world.countries) if (t.nation && c.id == t.nation) country = &c.name;
        static const std::string any;
        const uint16_t look = named(t.name, country ? *country : any, int(std::floor(m.t / 86400)));
        if (!look) continue;                                    // the file has nothing of the kind
        const auto who = hashOf(uint32_t(t.id), uint32_t(t.id >> 32), 7);
        // Side by side on their field they must not grow into one another.
        // Houses keep their size and stand upright, whatever the ground does.
        const bool square = t.name == "DrillSquare_1", house = built(t.name);
        a.scale = (house || square ? 1.0f : std::min(drawnSize(d), 1.5f)) * std::clamp((kReach - d) / 1500, 0.0f, 1.0f) * (house || square ? 1.0f : m.people);        // a fast clock leaves the houses where they are
        if (a.scale <= 0) continue;
        if (t.name.rfind("Hangar", 0) == 0) { v.terrain.bridges().fields = kHangars; if (d > kHangars + 200) continue; }
        const float c = std::cos(t.yaw), s = std::sin(t.yaw);
        if (flies) {
            const float back = -std::sin(t.pitch) * std::cos(t.roll), right = std::sin(t.roll);
            a.up = snorm2(c * back + s * right, s * back - c * right);
        } else if (!house) {
            const float r = 3, gx = (v.terrain.groundAt(t.x - double(r), t.y) - v.terrain.groundAt(t.x + double(r), t.y)) / (2 * r), gy = (v.terrain.groundAt(t.x, t.y - double(r)) - v.terrain.groundAt(t.x, t.y + double(r))) / (2 * r), l = std::sqrt(1 + (gx * gx + gy * gy) * exag * exag);
            a.up = snorm2(gx * exag / l, gy * exag / l);
        }
        auto [it, fresh] = was_.try_emplace(t.id, Was{t.x, t.y, t.z});
        Was& w = it->second;
        const auto made = float(std::hypot(t.x - w.x, t.y - w.y));
        if (made > 0.001f || flies) w.runs = 8;                 // whoever has just come to a stop lets his engine run on for a moment
        else w.runs -= v.dt;
        if (w.runs > 0) w.turned = std::fmod(w.turned + 40 * v.dt, 6.2832f * 100);
        w.x = t.x, w.y = t.y, w.z = t.z, w.seen = frame_;
        a.travel = w.turned;
        Figures::Pose q;
        q.look = look, q.who = who, q.stow = flownBy(look) ? 1 - std::clamp((t.z - 4) / 25, 0.0f, 1.0f) : 0;       // its wheels go in as it climbs
        f.show(Crates, d, a, q), ++count;
    }
    if (frame_ % 64 == 0) std::erase_if(was_, [&](auto& e) { return e.second.seen < frame_ - 60; });
}
}  // namespace units
