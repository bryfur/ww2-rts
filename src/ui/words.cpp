#include "words.hpp"

namespace ui {
std::string capital(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32);
    return s;
}
std::string shortName(std::string s) {
    for (auto [a, b] : {std::pair{"Panzer", "Pz"}, {"Battalion", "Bn"}, {"Reconnaissance", "Recon"}, {"Engineer", "Eng"}, {"Artillery", "Art"}})
        if (size_t i = s.find(a); i != std::string::npos) s.replace(i, std::string_view(a).size(), b);
    return s;
}
std::string tiny(std::string s) {
    s = shortName(s);
    for (auto [a, b] : {std::pair{"Infantry", "Inf"}, {"Anti-tank", "AT"}, {"Machine-gun", "MG"}, {"Motorcycle", "Mcycle"}, {"Engineers", "Eng"}, {"Cavalry", "Cav"}, {" Bn", ""}, {"Regiment", "Regt"}, {"Mountain", "Mtn"}, {"Armoured", "Arm"}, {"Reconnaissance", "Recon"}})
        if (size_t i = s.find(a); i != std::string::npos) s.replace(i, std::string_view(a).size(), b);
    return s;
}
std::string article(const std::string& s) { return (std::string("aeiou").find(s[0]) != std::string::npos ? "an " : "a ") + s; }
void Words::init(const map::World& world, const app::Game& g) {
    places.clear();
    const double w = g.now() ? double(g.now()->ground.w) * g.now()->ground.cell : 25000, h = g.now() ? double(g.now()->ground.h) * g.now()->ground.cell : 25000;
    for (auto& p : world.places)
        if (p.x > g.scene.x - 5000 && p.y > g.scene.y - 5000 && p.x < g.scene.x + w + 5000 && p.y < g.scene.y + h + 5000) places.push_back({p.name, p.x, p.y});
}
std::string Words::near(double x, double y) const {
    const Place* best = nullptr;
    double d = 1e12;
    for (auto& p : places) if (double e = std::hypot(p.x - x, p.y - y); e < d) d = e, best = &p;
    if (!best) return "the field";
    std::string name = best->name;                              // never broken across lines
    for (size_t i; (i = name.find(' ')) != std::string::npos;) name.replace(i, 1, "\u00a0");
    if (d < 450) return name;
    static const char* way[] = {"E", "NE", "N", "NW", "W", "SW", "S", "SE"};
    int k = int(std::lround(std::atan2(y - best->y, x - best->x) / 0.785398)) & 7;
    return d < 950 ? say("%d m %s of %s", int(std::lround(d / 100)) * 100, way[k], name.c_str()) : say("%.1f km %s of %s", d / 1000, way[k], name.c_str());
}
static std::string without(std::string name, const app::Game& g, int hq) {
    if (hq < 0 || !g.now() || size_t(hq) >= g.now()->headquarters.size()) return name;
    const std::string& all = g.now()->headquarters[size_t(hq)].name;
    for (const std::string& of : {all, all.substr(0, all.find(" ("))}) if (size_t i = name.find(of); !of.empty() && i != std::string::npos && i > 1) {
        name.erase(i);
        while (!name.empty() && (name.back() == ' ' || name.back() == ',')) name.pop_back();
        break;
    }
    return name;
}
std::string Words::bare(const app::Game& g, const sim::Battalion& b) { return without(b.name, g, b.hq); }
std::string Words::bare(const app::Game& g, const sim::Company& c) { return without(c.name, g, c.battalion >= 0 && g.now() ? g.now()->battalions[size_t(c.battalion)].hq : -1); }
std::string Words::at(double x, double y) const { auto s = near(x, y); return s[0] >= '0' && s[0] <= '9' ? s : "at " + s; }
std::string Words::goal(const app::Game& g, int32_t x, int32_t y) const { auto s = near(g, x, y); return s[0] >= '0' && s[0] <= '9' ? "a point " + s : s; }
const char* state(const sim::Company& c) {
    switch (c.state) {
    case sim::State::Gone: return "lost";
    case sim::State::Left: return "left the field";
    case sim::State::Routed: return "running";
    case sim::State::Withdrawing: return "falling back";
    case sim::State::Stalled: return "pinned";
    default: break;
    }
    if (c.told.at >= 0) return "ordered";
    if (c.fired) return c.moving ? "attacking" : "firing";
    if (c.moving) return c.order == sim::Order::Assault ? "attacking" : c.order == sim::Order::FallBack ? "falling back" : "marching";
    return c.wait > 0 && !c.path.empty() ? "ordered" : c.dug > 300 ? "dug in" : "waiting";
}
std::string Words::doing(const app::Game& g, const sim::Company& c) const {
    using namespace sim;
    const std::string here = at(g, c.x / 10, c.y / 10), there = goal(g, c.goalX / 10, c.goalY / 10);
    std::string s;
    if (c.state == State::Left) return "Marched off.";
    if (c.state == State::Gone) return "Lost as a fighting unit " + here + ".";
    if (c.state == State::Routed) return "Broken and running " + here + ".";
    if (c.state == State::Withdrawing) return c.path.empty() ? "Pulling itself together " + here + "." : "Falling back to " + there + ".";
    if (c.state == State::Stalled) s = "Pinned down " + here + ".";
    else if (c.path.empty()) s = (c.dug > 300 ? "Dug in " : "In position ") + here + ".";
    else if (c.wait > 0) s = (c.order == Order::Assault ? "Attacks " : c.order == Order::FallBack ? "Falls back to " : "Moves to ") + there + " at " + clock(g.now()->tick + c.wait) + ".";
    else s = (c.order == Order::Assault ? "Attacking " : c.order == Order::FallBack ? "Falling back to " : "On the way to ") + there + say(", %.1f km to go.", std::hypot(c.goalX - c.x, c.goalY - c.y) / 10000);
    if (c.told.at >= 0) {
        const std::string to = goal(g, c.told.x, c.told.y);
        s += " From " + clock(c.told.at) + ": " + (c.told.order == Order::Hold ? "hold" : (c.told.order == Order::Assault ? "attack " : c.told.order == Order::FallBack ? "fall back to " : "move to ") + to) + ".";
    }
    if (c.fired && c.target >= 0) {
        auto& e = g.now()->companies[size_t(c.target)];
        s += e.seen >= 600 ? say(" Firing on %s at %d m.", article(types[e.type].name).c_str(), int(std::lround(std::hypot(e.x - c.x, e.y - c.y) / 500)) * 50) : " Firing.";
    }
    return s;
}
std::string Words::doing(const app::Game& g, const sim::Battalion& b) const {
    using namespace sim;
    const Battle& w = *g.now();
    if (b.task < 0 || b.task >= int(b.plan.size())) {
        int32_t x = 0, y = 0, n = 0;
        for (int i : b.companies) if (auto& c = w.companies[size_t(i)]; !c.gone()) x += c.x / 10, y += c.y / 10, ++n;
        return n ? "Waiting " + at(g, x / n, y / n) + "." : "Lost.";
    }
    const Task& t = b.plan[size_t(b.task)];
    const std::string there = goal(g, t.x, t.y), here = at(g, t.x, t.y);
    if (t.mission == Mission::Hold) return "Holding the line " + here + ".";
    if (t.mission == Mission::Reserve) return "In reserve " + here + ".";
    if (t.mission == Mission::Support) return "Guns " + here + ".";
    if (t.mission != Mission::Attack) return "On its way, " + near(g, t.x, t.y) + ".";
    switch (b.phase) {
    case Forming: return "Forming up " + at(g, t.fromX, t.fromY) + " to attack " + there + (w.tick < t.start ? " at " + clock(t.start) + "." : ".");
    case Attacking: return "Attacking " + there + ".";
    case PullingBack: return "Thrown back from " + there + ".";
    case Gathering: return "Gathering " + at(g, t.fromX, t.fromY) + ".";
    default: break;
    }
    int in = 0;
    for (int i : b.companies) if (auto& c = w.companies[size_t(i)]; !c.gone() && std::abs(c.x / 10 - t.x) < 700 && std::abs(c.y / 10 - t.y) < 700) ++in;
    return in >= 2 ? "On its objective, " + near(g, t.x, t.y) + "." : "Waiting.";
}
}  // namespace ui
