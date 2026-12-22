// The fleets on the map: which ships are near the camera, squadrons as counters from far, their way, and a paper for the one that is chosen.
#include "app/game.hpp"
#include "campaign/campaign.hpp"
#include "hulls.hpp"
#include <cmath>

namespace app {
namespace {
using namespace navy;
class Fleet : public Layer {
public:
    void init(View& v, Game&) override { hulls_.init(v); }
    void update(View& v, Game& g) override { gather(v, g), hulls_.update(v, g); }
    void draw(View& v, Game& g) override { hulls_.draw(v, g); }
    void shutdown(Gpu& gpu) override { hulls_.shutdown(gpu); }
private:
    // The second of the hour that is laid out in the war's state.
    static double second(const Game& g) { return std::clamp(g.minutes() * 60 - g.war->sea.hour * 3600.0, 0.0, 3599.9); }
    bool shows(const Game& g, int squadron) const {             // ours and our friends'; a foreign one while somebody sees it
        const Navy& n = g.war->sea;
        const Squadron& q = n.squadrons[size_t(squadron)];
        if (g.everything || g.war->friends(g.nation, q.nation)) return true;
        const auto& known = n.known[g.nation];
        if (size_t(squadron) >= known.size()) return false;
        const Sight& f = known[size_t(squadron)];
        return f.hour >= n.hour - 1 && !(f.flags & Sight::Peace);
    }
    void gather(View& v, Game& g) {
        g.vessels.clear();
        if (!g.war || !g.war->sea || v.camera.dist > Hulls::kReach) return;
        const Navy& n = g.war->sea;
        const double t = second(g), reach = v.camera.dist * 2.5 + 8000;
        for (int i = 0; i < int(n.ships.size()); ++i) {
            const Ship& s = n.ships[size_t(i)];
            if (!n.there(i)) continue;
            if (s.squadron >= 0 && !s.gone() && !shows(g, s.squadron)) continue;
            if (s.squadron < 0 && !s.gone() && !g.everything && !g.war->friends(g.nation, s.nation) && g.war->war(s.nation)) continue;
            const Pose p = n.at(i, t);
            if (std::fabs(p.x - v.camera.x) > reach || std::fabs(p.y - v.camera.y) > reach) continue;
            Vessel o;
            o.key = i, o.name = s.name, o.nation = s.nation, o.x = p.x, o.y = p.y, o.heading = p.heading, o.speed = p.speed, o.moored = p.moored;
            if (s.look >= 0) { const Model& m = n.book->models[size_t(s.look)]; o.model = find(v, m.name), o.length = m.length; }
            else o.length = float(n.book->classes[size_t(s.type)].length);
            const double d = std::hypot(p.x - v.camera.x, p.y - v.camera.y) + v.camera.dist;
            o.size = float(std::clamp(d * Camera::pixel(v.h) * 16 / o.length, 1.0, 5.0));       // never less than some sixteen pixels long
            o.harm = 1 - float(s.hull) / 1000, o.list = float(s.flood) / 1000 * 0.12f * (i % 2 ? 1 : -1);
            o.fire = float(std::clamp((s.burns - g.minutes()) / 25, 0.0, 1.0));
            for (const Blow& b : n.blows) if (b.ship == i && b.what == Blow::Fire && t > b.second) o.fire = 1;
            double down = s.gone() ? (n.hour - s.endHour) * 3600.0 + t - s.endSecond : 0;
            for (const Blow& b : n.blows) if (b.ship == i && b.what == Blow::Sunk && t > b.second) down = t - b.second;
            if (down > 0 && (s.gone() ? s.state == navy::State::Sunk || s.state == navy::State::Scuttled : true)) {
                o.sunk = float(std::clamp(down / 900, 0.0, 1.0)), o.list += o.sunk * 0.9f * (i % 2 ? 1 : -1), o.harm = 1;
                if (o.sunk >= 1 && !s.shallow) continue;
            }
            g.vessels.push_back(std::move(o));
        }
        // Trade: under way on its routes, whoever may be looking. An enemy's ships are not told from others at sight.
        if (v.camera.dist > 45000) return;
        trade_.clear(), n.merchants({int32_t(v.camera.x), int32_t(v.camera.y)}, std::min(reach, 40000.0), t, trade_);
        for (const Merchant& m : trade_) {
            Vessel o;
            o.nation = m.flag, o.x = m.x, o.y = m.y, o.heading = m.heading, o.speed = m.speed, o.name = "merchant ship " + std::to_string(m.route) + "." + std::to_string(m.number) + (m.back ? "b" : "");
            if (m.look >= 0) { const Model& k = n.book->models[size_t(m.look)]; o.model = find(v, k.name), o.length = k.length; }
            const double d = std::hypot(m.x - v.camera.x, m.y - v.camera.y) + v.camera.dist;
            o.size = float(std::clamp(d * Camera::pixel(v.h) * 12 / o.length, 1.0, 5.0));
            g.vessels.push_back(std::move(o));
        }
    }
    std::vector<Merchant> trade_;
    int find(View& v, const std::string& name) {
        for (auto& [n, i] : models_) if (n == name) return i;
        models_.push_back({name, v.models.find(name)});
        return models_.back().second;
    }
    std::vector<std::pair<std::string, int>> models_;
    Hulls hulls_;
};
}  // namespace
std::unique_ptr<Layer> makeFleet() { return std::make_unique<Fleet>(); }
}  // namespace app
