#include "hulls.hpp"
#include <cmath>

namespace navy {
void Hulls::init(app::View&) {}
void Hulls::shutdown(Gpu&) {}
void Hulls::update(app::View& v, app::Game& g) {
    double ex, ey, ez;
    v.camera.eye(ex, ey, ez);
    for (const app::Vessel& s : g.vessels) {
        if (s.model < 0) continue;
        render::Models::Instance i;
        i.at = {float(s.x - ex), float(s.y - ey), float(-ez - s.sunk * 6)};       // the sea lies at 0
        i.yaw = s.heading, i.scale = s.size;
        const float lean = std::sin(s.list);
        auto snorm = [](float f) { return uint32_t(uint16_t(int16_t(std::clamp(f, -1.0f, 1.0f) * 32767))); };
        i.up = snorm(std::sin(s.heading) * lean) | snorm(-std::cos(s.heading) * lean) << 16;
        i.burnt = uint8_t(std::clamp(s.harm * 1.5f - 0.5f, 0.0f, 1.0f) * 255);
        i.model = uint32_t(s.model);
        v.models.add(i, std::hypot(i.at.x, i.at.y, i.at.z));
    }
}
void Hulls::draw(app::View&, app::Game&) {}
}  // namespace navy
