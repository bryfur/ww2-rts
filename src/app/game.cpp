#include "game.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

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

double Game::minutes() const { return now_ ? before_->tick + fraction_ * (now_->tick - before_->tick) : clock_; }

bool Game::startMokra(map::World& world) {
    auto b = std::make_unique<sim::Battle>();
    if (!scenario::mokra(world, *b, scene, {})) return false;
    before_ = std::make_unique<sim::Battle>(*b), now_ = std::move(b), fraction_ = 1;
    return true;
}
bool Game::order(int company, sim::Order o, double mapX, double mapY) {
    if (!now_ || company < 0 || size_t(company) >= now_->companies.size()) return false;
    auto& c = now_->companies[size_t(company)];
    if (c.side != player || c.gone() || c.state == sim::State::Routed) return false;
    auto x = int32_t(mapX - scene.x), y = int32_t(mapY - scene.y);
    if (!now_->ground.inside(x / now_->ground.cell, y / now_->ground.cell)) return false;
    std::vector<int32_t> way;
    bool far = std::abs(x * 10 - c.x) + std::abs(y * 10 - c.y) >= 400, armour = sim::types[c.type].vehicles[0].vehicle >= 0;
    if (far && !now_->ground.path(c.x / 10, c.y / 10, x, y, armour, way)) return false;
    // The clock stands between two ticks, so this is the same as giving the order as the next one begins.
    now_->order(company, o, x, y, delay(company));
    c.held = true;
    static const char* const names[] = {"hold", "move", "assault", "fall back"};
    if (trace) printf("%d order %s: %s to %d,%d in %d\n", now_->tick, c.name.c_str(), names[int(o)], x, y, c.wait), fflush(stdout);
    return true;
}
void Game::release(int company) {
    if (!now_ || company < 0 || size_t(company) >= now_->companies.size() || !now_->companies[size_t(company)].held) return;
    now_->companies[size_t(company)].held = false;
    if (trace) printf("%d release %s\n", now_->tick, now_->companies[size_t(company)].name.c_str()), fflush(stdout);
}
// Invented. Tank and armoured car companies have radio; the rest send runners, slowly under fire.
int Game::delay(int company) const {
    const auto& c = now_->companies[size_t(company)];
    return (sim::types[c.type].vehicles[0].vehicle >= 0 ? 3 : 6) + c.suppression / 150;
}
// Invented, and far shorter than the design's two to four hours for a division, so that a day's battle can be steered:
// ten minutes to shift what is already planned, twenty-five for something new.
int Game::planDelay(int battalion, const std::vector<sim::Task>& p) const {
    const auto& old = now_->battalions[size_t(battalion)].plan;
    if (p.size() > old.size()) return 25;
    for (size_t i = 0; i < p.size(); ++i)
        if (p[i].mission != old[i].mission || std::abs(p[i].x - old[i].x) + std::abs(p[i].y - old[i].y) > 1500) return 25;
    return 10;
}
bool Game::plan(int battalion, std::vector<sim::Task> p) {
    if (!now_ || battalion < 0 || size_t(battalion) >= now_->battalions.size() || now_->battalions[size_t(battalion)].side != player) return false;
    for (int c : now_->battalions[size_t(battalion)].companies) release(c);
    int d = planDelay(battalion, p);
    if (trace) printf("%d plan %s: %zu lines in %d\n", now_->tick, now_->battalions[size_t(battalion)].name.c_str(), p.size(), d), fflush(stdout);
    now_->replan(battalion, std::move(p), d);
    return true;
}
void Game::advance(double real) {
    if (paused) return;
    if (!now_) { clock_ += real * speed; return; }
    fraction_ += real * speed;
    auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(8);       // the clock slows before the picture does
    while (fraction_ >= 1) {
        *before_ = *now_;
        now_->step();
        for (auto& f : onMinute) f(*before_, *now_);
        fraction_ -= 1;
        if (now_->tick == stopAt) { paused = true, fraction_ = 1; return; }
        if (std::chrono::steady_clock::now() > until) { fraction_ = std::min(fraction_, 0.999); break; }
    }
}
}  // namespace app
