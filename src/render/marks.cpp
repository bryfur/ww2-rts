#include "marks.hpp"

namespace render {
void marks(Models& models, const Terrain& terrain, const map::World& world, const Camera& cam, float pixel) {
    if (cam.dist > 60000 || cam.flat() < 1) return;
    double ex, ey, ez;
    cam.eye(ex, ey, ez);
    const float* m = terrain.frame.viewProj.m;
    static std::vector<std::pair<const map::World*, int>> which;           // the model of each; the pack does not change while one plays
    if (which.size() != world.landmarks.size() || (!which.empty() && which[0].first != &world)) {
        which.clear();
        for (auto& l : world.landmarks) which.push_back({&world, l.bridge ? -1 : models.find(l.model)});
    }
    for (size_t i = 0; i < which.size(); ++i) {
        const map::Landmark& l = world.landmarks[i];
        if (which[i].second < 0 || std::fabs(l.x - ex) > 40000 || std::fabs(l.y - ey) > 40000) continue;
        const Pack::Model& of = models.pack().models[size_t(which[i].second)];
        const float r = std::max({-of.foot[0], -of.foot[1], of.foot[3], of.foot[4], of.foot[5]}) * 1.3f;
        Models::Instance o{};
        o.at = {float(l.x - ex), float(l.y - ey), terrain.landAt(l.x, l.y) * terrain.frame.exag - float(ez)};
        const float d = std::sqrt(o.at.x * o.at.x + o.at.y * o.at.y + o.at.z * o.at.z);
        if (r / d < 3 * pixel) continue;                                  // too small to know
        auto row = [&](int k) { return m[k] * o.at.x + m[4 + k] * o.at.y + m[8 + k] * o.at.z + m[12 + k]; };
        if (const float w = row(3), wide = std::hypot(m[0], m[4], m[8]) * r, high = std::hypot(m[1], m[5], m[9]) * r; w < -r || std::fabs(row(0)) > std::fabs(w) + wide + r || std::fabs(row(1)) > std::fabs(w) + high + r) continue;
        if (terrain.standing(l.x, l.y)) continue;
        o.yaw = l.turn, o.model = uint32_t(which[i].second);
        models.mark(o, d);
    }
}
}  // namespace render
