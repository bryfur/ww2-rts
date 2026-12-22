#include "app/game.hpp"
#include "counters.hpp"
#include "fire.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>

namespace app {
namespace {
class Units : public Layer {
public:
    void init(View& v, Game& g) override {
        figures_.init(v), fire_.init(v), counters_.init(v);
        // The open battle tells of every minute; the others are looked at when somebody looks.
        g.onMinute.push_back([this](const sim::Battle& a, const sim::Battle& b) { if (!stages_.empty() && stages_[0]->open) stages_[0]->field.minute(a, b); });
    }
    void update(View& v, Game& g) override {
        gather(v, g);
        const units::Moment base = units::momentOf(v, g);
        // Figures while they can move believably, counters when the clock runs too fast for them; in between a third of a second.
        shown_ = g.paused || base.hurry < units::kTooFast * (shown_ ? 1.08f : 0.92f);
        people_ = std::clamp(people_ + (shown_ ? v.dt : -v.dt) * 3, 0.0f, 1.0f);
        for (auto& s : stages_) {
            s->m = base, s->m.people = people_, s->m.ox = s->ox, s->m.oy = s->oy, s->m.f = s->f, s->m.t = s->minutes() * 60;
            s->field.land.ox = s->ox, s->field.land.oy = s->oy, s->field.hurry = base.hurry;
            s->field.show(*s->before, *s->now);
            roads(v, *s);
            s->drawn.clear();
            for (size_t i = 0; i < s->field.tracks.size(); ++i) {
                const auto& c = s->now->companies[i];
                Game::Spot p{s->ox + c.x / 10.0, s->oy + c.y / 10.0};
                if (!s->before->companies[i].gone()) { const units::Spot q = s->field.middle(int(i), s->f); p = {s->ox + q.x, s->oy + q.y}; }
                s->drawn.push_back(p);
            }
            fire(v, *s);
        }
        mist(v);
        // What is heard is the open battle's fire.
        g.drawn.clear();
        if (!stages_.empty() && stages_[0]->open) {
            const units::Stage& s = *stages_[0];
            g.drawn = s.drawn, g.raids = s.field.raids;
            if (!s.field.volleys.empty() && (news_ || g.shotsTick != s.now->tick)) {
                g.shots.clear(), g.shotsTick = s.field.volleys.back().tick;
                for (const units::Round& r : s.field.volleys.back().shots) g.shots.push_back(r.s), g.shots.back().x += r.ox, g.shots.back().y += r.oy;
            }
        }
        news_ = false;
        figures_.begin(v, base), fire_.begin(v);
        for (auto& s : stages_) figures_.add(v, g, *s), fire_.add(v, g, *s);
        figures_.end(v), fire_.end(v);
    }
    void shadow(View& v, Game&) override { figures_.shadow(v); }
    void draw(View& v, Game&) override { figures_.draw(v), fire_.draw(v); }
    void overlay(View& v, Game& g) override { counters_.draw(v, g, stages_); }
    void shutdown(Gpu& gpu) override { figures_.shutdown(gpu), fire_.shutdown(gpu), counters_.shutdown(gpu); }
private:
    // A stage, and what belongs to its ground.
    struct Ground : units::Stage {
        std::future<std::shared_ptr<units::Roads>> reading;
        bool asked = false, level = false;
        float floor = 0;                                        // where mist lies
    };
    // Whoever is on the ground near the camera.
    void gather(View&, Game& g) {
        if (!g.now()) { stages_.clear(); return; }
        if (stages_.empty() || of_ != g.battles) stages_.clear(), stages_.push_back(std::make_unique<Ground>()), of_ = g.battles;
        units::Stage& s = *stages_[0];
        s.open = true, s.before = {std::shared_ptr<void>(), g.before()}, s.now = {std::shared_ptr<void>(), g.now()}, s.f = g.between(), s.ox = g.scene.x, s.oy = g.scene.y;
    }

    // Morning mist, as thick as the battle says one can see; it lies on the lower part of the ground. The land draws it.
    void mist(View& v) {
        auto& m = v.terrain.mist;
        m.much = 0;
        if (stages_.empty()) return;
        auto& s = static_cast<Ground&>(*stages_[0]);
        if (!s.level) {
            s.level = true;
            const auto& h = s.now->ground.height;
            std::vector<int16_t> some;
            for (size_t i = 0; i < h.size(); i += 97) some.push_back(h[i]);
            if (some.empty()) return;
            std::nth_element(some.begin(), some.begin() + long(some.size() / 5), some.end());
            s.floor = float(some[some.size() / 5]) / 10;
        }
        m.floor = s.floor;
        const float sight = float(s.before->visibility()) + float(s.now->visibility() - s.before->visibility()) * s.f;
        m.much = 0.50f * std::clamp((4200 - sight) / 3300, 0.0f, 1.0f);
    }

    // The roads of a ground are read in the background; whoever may be looked at keeps to them.
    void roads(View& v, units::Stage& stage) {
        auto& s = static_cast<Ground&>(stage);
        const auto& b = *s.now;
        if (!s.asked) {
            s.asked = true;
            const float w = float(b.ground.w * b.ground.cell), h = float(b.ground.h * b.ground.cell);
            s.reading = std::async(std::launch::async, [&world = v.world, x = s.ox, y = s.oy, w, h] { auto r = std::make_shared<units::Roads>(); r->read(world, x, y, w, h); return r; });
        }
        if (s.reading.valid() && s.reading.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            s.field.roads = s.reading.get();
            for (auto& t : s.field.tracks) t.near = false;
        }
        if (!s.field.roads) return;
        for (size_t i = 0; i < s.field.tracks.size(); ++i) {    // out of sight later than into it, so that nobody changes at the edge
            const auto& c = b.companies[i];
            const double d = std::max(v.camera.dist, std::hypot(s.ox + c.x / 10.0 - v.camera.x, s.oy + c.y / 10.0 - v.camera.y));
            s.field.attend(*s.before, b, int(i), d < (s.field.tracks[i].near ? 16000 : 12000));
        }
    }
    // Shots start at the muzzles one can see.
    void fire(View& v, units::Stage& s) {
        if (v.camera.dist < units::kFigureReach * 1.6) for (size_t i = 0; i < s.field.tracks.size(); ++i)
            if (s.field.retime(s.field.tracks[i], s.f) && !s.field.volleys.empty()) s.field.volleys.back().placed[i] = 0;       // the guns are elsewhere now
        if (s.field.volleys.empty() || v.camera.dist > units::kFigureReach) return;
        const units::Volley& a = s.field.volleys.back();
        for (size_t i = 0; i < s.field.tracks.size(); ++i)
            if (!a.placed[i] && a.first[i] != a.first[i + 1] && std::hypot(s.drawn[i].x - s.m.ex, s.drawn[i].y - s.m.ey) < units::kFigureReach) s.field.place(*s.now, int(i)), news_ |= s.open;
    }

    std::vector<std::unique_ptr<units::Stage>> stages_;         // the open battle first
    int of_ = -1;
    bool news_ = false;
    units::Figures figures_;
    units::Fire fire_;
    units::Counters counters_;
    bool shown_ = true;
    float people_ = 1;
};
}
std::unique_ptr<Layer> makeUnits() { return std::make_unique<Units>(); }
}  // namespace app
