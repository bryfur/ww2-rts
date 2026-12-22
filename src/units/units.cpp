#include "app/game.hpp"
#include "counters.hpp"
#include "fire.hpp"
#include <cmath>

namespace app {
namespace {
class Units : public Layer {
public:
    void init(View& v, Game& g) override {
        figures_.init(v), fire_.init(v), counters_.init(v);
        g.onMinute.push_back([this](const sim::Battle& a, const sim::Battle& b) { field_.minute(a, b); });
        if (g.now()) field_.sync(*g.before(), *g.now(), false);
    }
    void update(View& v, Game& g) override {
        field_.land.ox = g.scene.x, field_.land.oy = g.scene.y;
        if (g.now()) field_.sync(*g.before(), *g.now(), false);
        g.drawn.clear();
        if (g.now()) for (size_t i = 0; i < field_.tracks.size(); ++i) {
            const auto& c = g.now()->companies[i];
            Game::Spot p{g.scene.x + c.x / 10.0, g.scene.y + c.y / 10.0};
            if (!g.before()->companies[i].gone()) { units::Spot s = field_.middle(int(i), g.between()); p = {g.scene.x + s.x, g.scene.y + s.y}; }
            g.drawn.push_back(p);
        }
        moment_ = units::momentOf(v, g);
        // Figures while they can move believably, counters when the clock runs too fast for them; in between a third of a second.
        shown_ = g.paused || moment_.hurry < units::kTooFast * (shown_ ? 1.08f : 0.92f);
        moment_.people = people_ = std::clamp(people_ + (shown_ ? v.dt : -v.dt) * 3, 0.0f, 1.0f);
        field_.hurry = moment_.hurry;
        if (g.now() && v.camera.dist < units::kFigureReach * 1.6) for (size_t i = 0; i < field_.tracks.size(); ++i)
            if (field_.retime(field_.tracks[i], moment_.f) && !field_.volleys.empty()) field_.volleys.back().placed[i] = 0;       // the guns are elsewhere now
        // Shots start at the muzzles one can see, and are heard from there: src/sound takes them from the game.
        if (g.now() && !field_.volleys.empty()) {
            bool news = g.shotsTick != g.now()->tick;
            for (size_t i = 0; i < field_.tracks.size() && v.camera.dist < units::kFigureReach; ++i) {
                units::Volley& a = field_.volleys.back();
                if (a.placed[i] || a.first[i] == a.first[i + 1] || std::hypot(g.drawn[i].x - moment_.ex, g.drawn[i].y - moment_.ey) > units::kFigureReach) continue;
                field_.place(*g.now(), int(i)), news = true;
            }
            if (news) {
                g.shots.clear(), g.shotsTick = field_.volleys.back().tick;
                for (const units::Round& r : field_.volleys.back().shots) g.shots.push_back(r.s), g.shots.back().x += r.ox, g.shots.back().y += r.oy;
            }
            g.raids = field_.raids;
        }
        figures_.update(v, g, field_, moment_), fire_.update(v, g, field_, moment_);
    }
    void shadow(View& v, Game&) override { figures_.shadow(v); }
    void draw(View& v, Game&) override { figures_.draw(v), fire_.draw(v); }
    void overlay(View& v, Game& g) override { counters_.draw(v, g, field_, moment_); }
    void shutdown(Gpu& gpu) override { figures_.shutdown(gpu), fire_.shutdown(gpu), counters_.shutdown(gpu); }
private:
    units::Field field_;
    units::Figures figures_;
    units::Fire fire_;
    units::Counters counters_;
    units::Moment moment_{};
    bool shown_ = true;
    float people_ = 1;
};
}
std::unique_ptr<Layer> makeUnits() { return std::make_unique<Units>(); }
}  // namespace app
