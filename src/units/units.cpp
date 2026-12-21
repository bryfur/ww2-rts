#include "app/game.hpp"
#include "counters.hpp"
#include "fire.hpp"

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
};
}
std::unique_ptr<Layer> makeUnits() { return std::make_unique<Units>(); }
}  // namespace app
