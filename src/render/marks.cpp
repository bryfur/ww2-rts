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
    auto put = [&](int model, double x, double y, float z, float turn) {
        const Pack::Model& of = models.pack().models[size_t(model)];
        const float r = std::max({-of.foot[0], -of.foot[1], of.foot[3], of.foot[4], of.foot[5]}) * 1.3f;
        Models::Instance o{};
        o.at = {float(x - ex), float(y - ey), z * terrain.frame.exag - float(ez)};
        const float d = std::sqrt(o.at.x * o.at.x + o.at.y * o.at.y + o.at.z * o.at.z);
        if (r / d < 3 * pixel) return;                                    // too small to know
        auto row = [&](int k) { return m[k] * o.at.x + m[4 + k] * o.at.y + m[8 + k] * o.at.z + m[12 + k]; };
        if (const float w = row(3), wide = std::hypot(m[0], m[4], m[8]) * r, high = std::hypot(m[1], m[5], m[9]) * r; w < -r || std::fabs(row(0)) > std::fabs(w) + wide + r || std::fabs(row(1)) > std::fabs(w) + high + r) return;
        o.yaw = turn, o.model = uint32_t(model);
        models.mark(o, d);
    };
    const Bridges& bridges = terrain.bridges();
    for (auto& b : bridges.marks()) if (std::none_of(bridges.falling.begin(), bridges.falling.end(), [&](auto& f) { return f.id == b.id; }))
        if (const int model = models.find(b.of->model); model >= 0) put(model, b.x, b.y, b.deck, b.turn);
    for (size_t i = 0; i < which.size(); ++i) {
        const map::Landmark& l = world.landmarks[i];
        if (which[i].second < 0 || !world.stands(l) || std::fabs(l.x - ex) > 40000 || std::fabs(l.y - ey) > 40000) continue;
        if (!terrain.standing(l.x, l.y)) put(which[i].second, l.x, l.y, terrain.landAt(l.x, l.y), l.turn);
    }
}
}  // namespace render
