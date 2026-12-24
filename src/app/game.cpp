#include "game.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

namespace app {

// The land bent to a ball: the same for a whole picture, and asked for thousands of times in it.
static const Bend& bent(const Camera& c) {
    static thread_local Camera at;
    static thread_local Bend b{Camera()};
    static thread_local double held = 1;
    if (held != Camera::held || at.x != c.x || at.y != c.y || at.dist != c.dist || at.yaw != c.yaw || at.tilt != c.tilt || at.ground != c.ground) held = Camera::held, at = c, b = Bend(c);
    return b;
}

bool View::project(double x, double y, double z, float& sx, float& sy) const {
    if (camera.flat() < 1) {
        const Bend& b = bent(camera);
        const auto u = map::ball::fromChart(x, y);
        if (!b.seen(u)) return false;
        const auto q = b.place(u);
        const float* m = terrain.frame.viewProj.m;
        const float p[3] = {float(q.x - b.eye[0]), float(q.y - b.eye[1]), float(q.z - b.eye[2])}, cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
        if (cw <= 0) return false;
        sx = ((m[0] * p[0] + m[4] * p[1] + m[8] * p[2]) / cw * 0.5f + 0.5f) * w, sy = ((m[1] * p[0] + m[5] * p[1] + m[9] * p[2]) / cw * 0.5f + 0.5f) * h;
        return true;
    }
    double ex, ey, ez;
    camera.eye(ex, ey, ez);
    map::ball::onto(map::chartOf(camera.x), x, y);                // from the other chart: as far as its place is in sight at all
    const float* m = terrain.frame.viewProj.m;
    const float p[3] = {float(x - ex), float(y - ey), float(z * terrain.frame.exag - ez)};
    float cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
    if (cw <= 0) return false;
    sx = ((m[0] * p[0] + m[4] * p[1] + m[8] * p[2]) / cw * 0.5f + 0.5f) * w;
    sy = ((m[1] * p[0] + m[5] * p[1] + m[9] * p[2]) / cw * 0.5f + 0.5f) * h;
    return true;
}
bool View::pick(float sx, float sy, double& x, double& y) const {
    if (camera.flat() < 1) {
        map::ball::Dir u;
        if (!bent(camera).pick(camera, 2.0 * sx / w - 1, 2.0 * sy / h - 1, double(w) / h, u)) return false;
        double lon, lat;
        return map::ball::lonLat(u, lon, lat), map::ball::toChart(map::whose(lon, lat), u, x, y), true;
    }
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

double Game::minutes() const { return (seconds_ - span_ * (1 - fraction_)) / 60; }

bool Game::adopt(int hq, size_t option) {
    if (settle) settle();
    if (!now_ || hq < 0 || size_t(hq) >= now_->headquarters.size() || option >= now_->headquarters[size_t(hq)].options.size() || now_->headquarters[size_t(hq)].side != player) return false;
    report("adopt " + now_->headquarters[size_t(hq)].options[option].name);
    now_->adopt(hq, now_->headquarters[size_t(hq)].options[option]);
    return true;
}
std::vector<int> Game::throwIn(int hq, int32_t x, int32_t y, const std::vector<int>& only) {
    if (settle) settle();
    if (!now_ || hq < 0 || size_t(hq) >= now_->headquarters.size() || now_->headquarters[size_t(hq)].side != player) return {};
    auto go = now_->throwIn(hq, x, y, only);
    report((go.empty() ? "nobody can go: " : "all in: ") + now_->headquarters[size_t(hq)].name);
    return go;
}
sim::Battle* Game::orders() {
    if (settle) settle();
    return now_.get();
}
void Game::guns(std::vector<sim::FireTask> fires) {
    if (settle) settle();
    if (!now_) return;
    std::erase_if(now_->fires, [&](const sim::FireTask& f) { return f.side == player; });
    for (auto& f : fires) f.side = player, now_->fires.push_back(f);
    report("guns: " + std::to_string(fires.size()) + " fires");
}
void Game::report(const std::string& line) {
    if (!trace) return;
    log.push_back(line);
    printf("%d %s\n", int(minutes()) - begins, line.c_str()), fflush(stdout);
}

bool Game::startMokra(map::World& world) {
    auto b = std::make_unique<sim::Battle>();
    scenario::Scene s;
    if (!scenario::mokra(world, *b, s, {.day = begins / 1440})) return false;
    if (staff) for (auto& h : b->headquarters) if (h.side == player) h.automatic = h.asks = true;
    enter(std::move(b), s, "Mokra");
    return true;
}
void Game::enter(std::unique_ptr<sim::Battle> b, const scenario::Scene& where, std::string name) {
    seconds_ = b->seconds(), fraction_ = 1, stopped_ = -1;
    auto before = std::make_shared<sim::Battle>(*b);
    leave(), table(Stand::kBattle + 1, std::move(before), std::move(b), where, name);
}
void Game::table(int key, std::shared_ptr<sim::Battle> before, std::shared_ptr<sim::Battle> now, const scenario::Scene& where, const std::string& name) {
    if (!now) return leave();
    if (!now_ || key != key_) ++battles, selected.clear(), marks.clear(), drawn.clear(), hovered = -1, stopAt = 0;
    before_ = std::move(before), now_ = std::move(now), scene = where, place = name, key_ = key;
    present();
}
void Game::present() {
    Stand s;
    // Who its companies are was found out by the campaign layer and holds as long as it is the same battle: without that the picture
    // of it would begin anew with every beat, and every wreck lie there three times.
    if (table_ && now_ && stands[0].key == key_ && stands[0].now && stands[0].now->companies.size() == now_->companies.size()) s.ids = std::move(stands[0].ids), s.outfits = std::move(stands[0].outfits), s.nations = std::move(stands[0].nations);
    if (table_) stands.erase(stands.begin()), table_ = false;
    if (!now_) return;
    s.key = key_, s.before = before_, s.now = now_, s.between = float(fraction_), s.scene = scene, s.fought = true, s.name = place;
    stands.insert(stands.begin(), std::move(s)), table_ = true;
}
void Game::leave() {
    if (!now_) return;
    now_.reset(), before_.reset(), key_ = -1;
    selected.clear(), marks.clear(), drawn.clear(), hovered = -1, handOver = false, stopAt = 0;
    present();
}
bool Game::demolish(size_t bridge, Demolition what, int company) {
    if (settle) settle();
    if (!now_ || bridge >= now_->bridges.size()) return false;
    switch (what) {
    case Demolition::Charge: return company >= 0 && now_->bridgesAs(player)[bridge].state == sim::Bridge::Whole && now_->charge(bridge, player, company) >= 0;
    case Demolition::Fire: return now_->fire(bridge, player);
    default: return now_->spare(bridge, player, what == Demolition::Spare);
    }
}
bool Game::order(int company, sim::Order o, double mapX, double mapY) {
    if (settle) settle();
    if (!now_ || company < 0 || size_t(company) >= now_->companies.size()) return false;
    const auto& c = now_->companies[size_t(company)];
    if (c.side != player || c.gone() || c.state == sim::State::Routed) return false;
    auto x = int32_t(mapX - scene.x), y = int32_t(mapY - scene.y);
    if (!now_->ground.inside(x / now_->ground.cell, y / now_->ground.cell)) return false;
    std::vector<int32_t> way;
    bool far = std::abs(x * 10 - c.x) + std::abs(y * 10 - c.y) >= 400, armour = sim::types[c.type].vehicles[0].vehicle >= 0;
    const sim::Mover who = armour ? std::max(sim::moverOf(c), sim::Mover::Light) : sim::Mover::Men;
    if (far && !now_->ground.path(c.x / 10, c.y / 10, x, y, who, way)) return false;
    // The clock stands between two ticks, so this is the same as giving the order as the next one begins.
    const int wait = delay(company);
    now_->tell(company, o, x, y, wait);
    static const char* const names[] = {"hold", "move", "assault", "fall back"};
    report("order " + c.name + ": " + names[int(o)] + " to " + std::to_string(x) + "," + std::to_string(y) + " in " + std::to_string(wait));
    return true;
}
void Game::release(const std::vector<int>& companies) {
    if (settle) settle();
    if (!now_) return;
    std::vector<int> who;
    for (int i : companies) if (i >= 0 && size_t(i) < now_->companies.size() && now_->companies[size_t(i)].held) who.push_back(i), report("release " + now_->companies[size_t(i)].name);
    now_->release(who);
    for (auto& b : now_->battalions) {                          // a battalion with a plan of the player's goes back to the staff above it
        bool all = b.held && b.side == player;
        for (int i : b.companies) all &= now_->companies[size_t(i)].gone() || std::find(companies.begin(), companies.end(), i) != companies.end();
        if (all) b.held = false, report("release " + b.name);
    }
}
// Invented. Tank and armoured car companies have radio; the rest send runners. Heavy fire costs a minute more. An order
// given while a minute is being shown counts from the end of it.
int Game::delay(int company) const {
    const auto& c = now_->companies[size_t(company)];
    return (sim::types[c.type].vehicles[0].vehicle >= 0 ? 1 : 2) + (c.suppression >= 600);
}
// Invented, and far shorter than the design's two to four hours for a division, so that a day's battle can be steered:
// ten minutes to shift what is already planned, twenty-five for something new.
int Game::planDelay(int battalion, const std::vector<sim::Task>& p) const {
    const auto& n = now_->battalions[size_t(battalion)];
    std::vector<sim::Task> old = n.plan;
    for (auto& q : n.cues) if (!q.used) old.push_back(q.then);
    if (p.size() > old.size()) return 25;
    for (size_t i = 0; i < p.size(); ++i)
        if (p[i].mission != old[i].mission || std::abs(p[i].x - old[i].x) + std::abs(p[i].y - old[i].y) > 1500) return 25;
    return 10;
}
bool Game::plan(int battalion, std::vector<sim::Task> p, std::vector<sim::Cue> cues) {
    if (settle) settle();
    if (!now_ || battalion < 0 || size_t(battalion) >= now_->battalions.size() || now_->battalions[size_t(battalion)].side != player) return false;
    std::vector<sim::Task> all = p;
    for (auto& q : cues) all.push_back(q.then);
    const int d = planDelay(battalion, all);
    report("plan " + now_->battalions[size_t(battalion)].name + ": " + std::to_string(p.size() + cues.size()) + " lines in " + std::to_string(d));
    now_->replan(battalion, std::move(p), std::move(cues), d);
    return true;
}
void Game::advance(double real) {
    if (paused) return;
    double left = real * speed;                                 // minutes to go
    // The clock slows before the picture does: half of a slow frame may go to the war, and 8 ms of a quick one.
    // Where he lets it run on to the next event the calendar is what he looks at: then three quarters, and 24 ms.
    const bool on = pace.run > pace.kWish[1][3];
    auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(on ? std::max(24000, int(std::min(real, 0.2) * 750000)) : std::max(8000, int(real * 500000)));
    for (;;) {
        const double span = span_ / 60.0;
        if (fraction_ * span + left < span) { fraction_ += left / span; break; }
        left -= (1 - fraction_) * span, fraction_ = 1;
        if (now_ && seconds_ == stopAt * 60 && stopped_ != stopAt) { stopped_ = stopAt, paused = true; break; }
        // Nobody can follow a beat when a minute takes less than a second.
        const int to = speed > 1 ? (seconds_ / 60 + 1) * 60 : seconds_ + 10;
        if (runner) { if (!runner(to)) break; }                 // divisions are being placed: what is shown stands still for a moment
        else if (now_) { *before_ = *now_; if (speed > 1) now_->step(); else now_->pulse(); }
        span_ = to - seconds_, seconds_ = to, fraction_ = 0;
        if (now_) for (auto& f : onBeat) f(*before_, *now_);
        if (now_ && to % 60 == 0) for (auto& f : onMinute) f(*before_, *now_);
        if (pace.run > 0) for (auto& f : onRun) f();
        if (paused) break;                                      // something has happened that the player wants to see
        if (std::chrono::steady_clock::now() > until) left = std::min(left, 0.999 * span_ / 60);
    }
    if (table_) stands[0].between = float(fraction_);
    reel.run(minutes() * 60, speed * 60);
}
}  // namespace app
