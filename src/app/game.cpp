#include "game.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace app {

bool View::project(double x, double y, double z, float& sx, float& sy) const {
    double ex, ey, ez;
    camera.eye(ex, ey, ez);
    const float* m = terrain.frame.viewProj.m;
    const float p[3] = {float(x - ex), float(y - ey), float(z * terrain.frame.exag - ez)};
    float cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
    if (cw <= 0) return false;
    sx = ((m[0] * p[0] + m[4] * p[1] + m[8] * p[2]) / cw * 0.5f + 0.5f) * w;
    sy = ((m[1] * p[0] + m[5] * p[1] + m[9] * p[2]) / cw * 0.5f + 0.5f) * h;
    return true;
}
bool View::pick(float sx, float sy, double& x, double& y) const {
    // March along the ray until it goes under the ground; good enough for clicking on companies.
    double d[3], ex, ey, ez;
    camera.ray(2.0 * sx / w - 1, 2.0 * sy / h - 1, w / h, d), camera.eye(ex, ey, ez);
    double t = 0, step = camera.dist * 0.02;
    for (int i = 0; i < 400; ++i, t += step, step *= 1.01)
        if (ez + d[2] * t < terrain.groundAt(ex + d[0] * t, ey + d[1] * t) * terrain.frame.exag) {
            double lo = std::max(0.0, t - step), hi = t;
            for (int k = 0; k < 14; ++k) {
                double m = (lo + hi) / 2;
                (ez + d[2] * m < terrain.groundAt(ex + d[0] * m, ey + d[1] * m) * terrain.frame.exag ? hi : lo) = m;
            }
            x = ex + d[0] * hi, y = ey + d[1] * hi;
            return true;
        }
    return false;
}

double Game::minutes() const { return now_ ? before_->tick + fraction_ * (now_->tick - before_->tick) : 5 * 60; }

bool Game::startMokra(map::World& world) {
    auto b = std::make_unique<sim::Battle>();
    if (!scenario::mokra(world, *b, scene, {})) return false;
    before_ = std::make_unique<sim::Battle>(*b), now_ = std::move(b), fraction_ = 1;
    return true;
}
bool Game::order(int company, sim::Order o, double mapX, double mapY) {
    if (!now_ || company < 0 || size_t(company) >= now_->companies.size()) return false;
    const auto& c = now_->companies[size_t(company)];
    if (c.side != player || c.gone() || c.state == sim::State::Routed) return false;
    pending_.push_back({company, o, int32_t(mapX - scene.x), int32_t(mapY - scene.y)});
    return true;
}
void Game::advance(double real) {
    if (!now_ || paused) return;
    fraction_ += real * speed;
    auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(8);       // the clock slows before the picture does
    while (fraction_ >= 1) {
        for (auto& p : pending_) now_->order(p.company, p.order, p.x, p.y, 5);
        pending_.clear();
        *before_ = *now_;
        now_->step();
        for (auto& f : onMinute) f(*before_, *now_);
        fraction_ -= 1;
        if (std::chrono::steady_clock::now() > until) { fraction_ = std::min(fraction_, 0.999); break; }
    }
}
}  // namespace app
