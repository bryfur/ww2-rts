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
        if (g.now()) field_.sync(*g.before(), *g.now(), false);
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
