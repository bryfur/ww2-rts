#include "ui.hpp"
#include "formation.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>

namespace app {
std::unique_ptr<Layer> makeUi() { return std::make_unique<ui::Ui>(); }
}

namespace ui {
using namespace sim;
constexpr double kSpeeds[] = {1 / 60.0, 1 / 6.0, 1, 12, 144, 288};      // docs/design.md, section 3

void Ui::init(app::View& v, app::Game& g) { reset(v, g); }

void Ui::reset(app::View& v, app::Game& g) {
    notes_.clear(), drafts_.clear(), g.selected.clear();
    for (auto& s : groups_) s.clear();
    heard_ = 0, task_ = planOf_ = -1, tool_ = Tool::None, day_ = dayShown_ = crossed_ = false, scroll_ = 0;
    if (!g.now()) return;
    words_.init(v.world, g);
    known_.assign(g.now()->companies.size(), 0);
    lastTick_ = g.now()->tick, g.stopAt = scenario::kEnd;
    double x = 0, y = 0, n = 0;
    for (auto& c : g.now()->companies) if (!c.gone()) { double a, b; g.toMap(c, a, b), x += a, y += b, ++n; }
    if (n > 0) g.lookAt(x / n, y / n, 14000);
}

// ---- What is under the pointer ----------------------------------------------------------------------------------
const Ui::Hot* Ui::hot(float x, float y) const {
    for (auto h = hots_.rbegin(); h != hots_.rend(); ++h) if (h->r.has(x, y)) return &*h;
    return nullptr;
}
Spot Ui::where(const app::Game& g, int i) const {
    if (size_t(i) < g.drawn.size()) return {g.drawn[size_t(i)].x, g.drawn[size_t(i)].y};       // where the men and vehicles are
    Spot a, b;
    g.toMap(g.before()->companies[size_t(i)], a.x, a.y), g.toMap(g.now()->companies[size_t(i)], b.x, b.y);
    double k = g.between();
    return {a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k};
}
bool Ui::visible(const app::Game& g, const Company& c) const { return !c.gone() && (c.side == g.player || c.seen >= 300); }

// A company is a counter from high up and 240 m of men from close by: near enough to either will do.
bool Ui::marked(const app::Game& g, int i) { return std::any_of(g.marks.begin(), g.marks.end(), [&](auto& m) { return m.company == i; }); }
std::vector<int> Ui::unitsAt(app::View& v, const app::Game& g, float x, float y) const {
    std::vector<int> out;
    for (auto m = g.marks.rbegin(); m != g.marks.rend(); ++m) {
        if (!Rect{m->x0, m->y0, m->x1, m->y1}.has(x, y)) continue;
        for (auto& o : g.marks) if (o.x0 == m->x0 && o.y0 == m->y0 && o.x1 == m->x1 && o.y1 == m->y1) out.push_back(o.company);
        return out;
    }
    double gx = 0, gy = 0;
    bool ground = v.camera.dist < 40000 && v.pick(x, y, gx, gy);
    if (v.camera.dist > app::Game::kHandOverFar) return out;    // up there only divisions are shown
    int best = -1;
    double nearest = 1;
    for (size_t i = 0; i < g.now()->companies.size(); ++i) {
        const Company& c = g.now()->companies[i];
        if (!visible(g, c)) continue;
        Spot p = where(g, int(i));
        float sx, sy;
        double d = 9;
        if (v.project(p.x, p.y, v.terrain.groundAt(p.x, p.y), sx, sy)) d = std::hypot(sx - x, sy - y) / (20 * v.scale);
        if (ground) d = std::min(d, std::hypot(p.x - gx, p.y - gy) / 140);
        if (d < nearest) nearest = d, best = int(i);
    }
    if (best >= 0) out.push_back(best);
    return out;
}

// ---- Selecting ----------------------------------------------------------------------------------------------------
void Ui::select(app::Game& g, std::vector<int> who, bool add) {
    std::erase_if(who, [&](int i) { auto& c = g.now()->companies[size_t(i)]; return c.side != g.player || c.gone(); });
    if (!add) { g.selected = std::move(who); return; }
    bool all = !who.empty();                                    // picking the same again takes them out
    for (int i : who) all &= std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end();
    for (int i : who) {
        std::erase(g.selected, i);
        if (!all) g.selected.push_back(i);
    }
}
void Ui::selectBattalion(app::Game& g, int b, bool add) { if (b >= 0) select(g, g.now()->battalions[size_t(b)].companies, add); }

std::vector<int> Ui::able(const app::Game& g) const {
    std::vector<int> out;
    for (int i : g.selected) {
        auto& c = g.now()->companies[size_t(i)];
        if (c.side == g.player && !c.gone() && c.state != State::Routed) out.push_back(i);
    }
    return out;
}

// ---- Orders -------------------------------------------------------------------------------------------------------
void Ui::command(app::Game& g, Order o, Spot to) {
    auto who = able(g);
    if (who.empty()) return;
    int stuck = 0;
    for (auto& s : formation(*g.now(), who, to.x - g.scene.x, to.y - g.scene.y)) {
        auto& c = g.now()->companies[size_t(s.company)];
        bool guns = types[c.type].branch == Branch::Artillery;
        double x = g.scene.x + s.x, y = g.scene.y + s.y;
        // A place in the line that cannot be reached: go to the middle instead.
        if (!g.order(s.company, guns ? Order::Move : o, x, y) && !g.order(s.company, guns ? Order::Move : o, to.x, to.y)) ++stuck;
    }
    if (stuck < int(who.size())) sound::play(sound::Cue::Pencil);
    if (stuck) refusal_ = stuck == int(who.size()) ? "No way there" : say("No way there for %d", stuck), refusedAt_ = -1;
}
void Ui::halt(app::Game& g) {
    if (!able(g).empty()) sound::play(sound::Cue::Pencil);
    for (int i : able(g)) { double x, y; g.toMap(g.now()->companies[size_t(i)], x, y), g.order(i, Order::Hold, x, y); }
}
void Ui::fallBack(app::Game& g) {                               // each battalion to its own place behind the line
    auto who = able(g);
    if (!who.empty()) sound::play(sound::Cue::Pencil);
    for (size_t b = 0; b < g.now()->battalions.size(); ++b) {
        std::vector<int> mine;
        for (int i : who) if (g.now()->companies[size_t(i)].battalion == int(b)) mine.push_back(i);
        if (mine.empty()) continue;
        auto& n = g.now()->battalions[b];
        for (auto& s : formation(*g.now(), mine, n.rallyX, n.rallyY))
            if (!g.order(s.company, Order::FallBack, g.scene.x + s.x, g.scene.y + s.y)) g.order(s.company, Order::FallBack, g.scene.x + n.rallyX, g.scene.y + n.rallyY);
    }
}
void Ui::release(app::Game& g) { for (int i : g.selected) g.release(i); }

void Ui::speed(app::Game& g, int step) {
    int at = 0;
    for (int i = 0; i < 6; ++i) if (std::fabs(std::log(g.speed / kSpeeds[i])) < std::fabs(std::log(g.speed / kSpeeds[at]))) at = i;
    g.speed = kSpeeds[std::clamp(at + step, 0, 5)];
}

// ---- Plans --------------------------------------------------------------------------------------------------------
int Ui::openBattalion(const app::Game& g) const {
    if (!g.now() || g.selected.empty()) return -1;
    int b = g.now()->companies[size_t(g.selected[0])].battalion;
    if (b < 0) return -1;
    size_t alive = 0;
    for (int i : g.now()->battalions[size_t(b)].companies) alive += !g.now()->companies[size_t(i)].gone();
    for (int i : g.selected) if (g.now()->companies[size_t(i)].battalion != b) return -1;
    return g.selected.size() == alive && alive > 0 ? b : -1;
}
const Ui::Plan& Ui::plan(const app::Game& g, int b) const {
    auto it = drafts_.find(b);
    if (it != drafts_.end()) return it->second;
    auto& n = g.now()->battalions[size_t(b)];
    return n.arrives >= 0 ? n.coming : n.plan;
}
Ui::Plan& Ui::draft(const app::Game& g, int b) {
    auto it = drafts_.find(b);
    return it != drafts_.end() ? it->second : drafts_[b] = Plan(plan(g, b));
}
bool Ui::locked(const app::Game& g, int b, int task) const {
    auto& n = g.now()->battalions[size_t(b)];
    if (task < n.task) return true;
    if (task != n.task || n.plan[size_t(task)].mission != Mission::Attack) return false;
    return n.phase == Holding || (n.phase > Attacking && g.now()->tick >= n.plan[size_t(task)].end);
}
int Ui::earliest(const app::Game& g, int b) const { return g.now()->tick + g.planDelay(b, plan(g, b)); }

void Ui::sortPlan(const app::Game& g, int b) {                 // lines in order of time, past ones left where they are
    Plan& p = draft(g, b);
    size_t from = size_t(std::max(0, g.now()->battalions[size_t(b)].task + 1));
    if (from >= p.size()) return;
    Task chosen = task_ >= 0 && task_ < int(p.size()) ? p[size_t(task_)] : p.back();
    std::stable_sort(p.begin() + long(from), p.end(), [](const Task& a, const Task& c) { return a.start < c.start; });
    if (task_ >= int(from)) task_ = int(std::find(p.begin() + long(from), p.end(), chosen) - p.begin());
}
void Ui::shiftTime(app::Game& g, bool end, int minutes) {
    int b = openBattalion(g);
    if (b < 0 || task_ < 0 || task_ >= int(plan(g, b).size()) || locked(g, b, task_)) return;
    auto& n = g.now()->battalions[size_t(b)];
    if (!end && task_ == n.task && (n.phase != Forming || n.plan[size_t(task_)].mission != Mission::Attack)) return;      // it has begun
    Task& t = draft(g, b)[size_t(task_)];
    int now = g.now()->tick;
    if (end) t.end = std::max({t.end + minutes, now + 5, t.start + 15});
    else {
        int s = std::max((t.start + minutes) / 5 * 5, now / 5 * 5 + 5);
        if (t.end > 0 && t.mission == Mission::Attack) t.end += s - t.start;
        t.start = s;
        sortPlan(g, b);
    }
}
void Ui::addTask(app::Game& g, Mission m, Spot from, Spot to) {
    int b = openBattalion(g);
    if (b < 0) return;
    sound::play(sound::Cue::Pencil);
    auto& n = g.now()->battalions[size_t(b)];
    Plan& p = draft(g, b);
    auto metre = [&](Spot s, int32_t& x, int32_t& y) { x = int32_t(s.x - g.scene.x), y = int32_t(s.y - g.scene.y); };
    Task t{};
    t.mission = m, t.go = m != Mission::Attack, t.width = m == Mission::Attack ? 1200 : 1500;
    metre(to, t.x, t.y), metre(from, t.fromX, t.fromY);
    // As soon as it can be done, or after what it is busy with.
    int soon = g.now()->tick + 25;
    if (m == Mission::Attack) {
        double cx = 0, cy = 0, k = 0;
        int slowest = 1000;
        for (int i : n.companies) if (auto& c = g.now()->companies[size_t(i)]; !c.gone()) cx += c.x / 10.0, cy += c.y / 10.0, ++k, slowest = std::min(slowest, types[c.type].march);
        soon += n.delay + int(k > 0 ? std::hypot(cx / k - t.fromX, cy / k - t.fromY) * 1.3 / slowest : 0) + 5;
        if (n.task >= 0 && n.plan[size_t(n.task)].mission == Mission::Attack && n.phase == Attacking) soon = std::max(soon, n.plan[size_t(n.task)].end + 30);
    }
    t.start = (soon + 4) / 5 * 5, t.end = m == Mission::Attack ? t.start + 120 : 0;
    // It replaces what was planned to begin in the meantime.
    std::erase_if(p, [&, i = 0](const Task& o) mutable { return i++ > n.task && o.start >= t.start - 45 && o.start < (t.end ? t.end : t.start + 1); });
    p.push_back(t);
    task_ = int(p.size()) - 1;
    sortPlan(g, b);
}
bool Ui::removeTask(app::Game& g) {
    int b = openBattalion(g);
    if (b < 0 || task_ < 0 || task_ >= int(plan(g, b).size()) || locked(g, b, task_)) return false;
    Plan& p = draft(g, b);
    p.erase(p.begin() + task_), task_ = std::min(task_, int(p.size()) - 1);
    return true;
}
bool Ui::approve(app::Game& g) {
    int b = openBattalion(g);
    auto it = drafts_.find(b);
    if (it == drafts_.end()) return false;
    auto& n = g.now()->battalions[size_t(b)];
    double x = 0, y = 0, k = 0;
    for (int i : n.companies) if (auto& c = g.now()->companies[size_t(i)]; !c.gone()) x += c.x / 10.0, y += c.y / 10.0, ++k;
    if (!g.plan(b, it->second)) return false;
    sound::play(sound::Cue::Stamp);
    note(g.now()->tick, "New orders to " + n.name, 0, {g.scene.x + x / std::max(k, 1.0), g.scene.y + y / std::max(k, 1.0)});
    drafts_.erase(it);
    return true;
}
Ui::Grip Ui::gripAt(app::View& v, const app::Game& g, float x, float y, int& task) const {
    int b = openBattalion(g);
    if (b < 0 || !plans_) return NoGrip;
    Paint p(v);
    Grip found = NoGrip;
    float best = 15 * v.scale;
    auto& l = plan(g, b);
    for (int i = 0; i < int(l.size()); ++i) {
        if (locked(g, b, i) || (i != task_ && task_ >= 0 && task_ < int(l.size()) && l[size_t(i)].mission != Mission::Attack)) continue;
        const Task& t = l[size_t(i)];
        auto test = [&](Grip k, double gx, double gy) {
            Pixel q = p.at({g.scene.x + gx, g.scene.y + gy});
            float d = std::hypot(q.x - x, q.y - y) + (i == task_ ? 0 : 3);
            if (q.ok && d < best) best = d, found = k, task = i;
        };
        test(Objective, t.x, t.y);
        double dx = t.x - t.fromX, dy = t.y - t.fromY, n = std::hypot(dx, dy) + 1e-6;
        if (t.mission == Mission::Attack) test(Start, t.fromX, t.fromY), test(Width, t.fromX + dy / n * t.width / 2, t.fromY - dx / n * t.width / 2);
    }
    return found;
}
void Ui::drag(app::Game& g, Spot to) {
    int b = openBattalion(g);
    if (b < 0 || task_ < 0 || task_ >= int(plan(g, b).size())) return;
    Task& t = draft(g, b)[size_t(task_)];
    auto& gr = g.now()->ground;
    double x = std::clamp(to.x - g.scene.x, 100.0, gr.w * gr.cell - 100.0), y = std::clamp(to.y - g.scene.y, 100.0, gr.h * gr.cell - 100.0);
    if (grip_ == Objective) t.x = int32_t(x), t.y = int32_t(y);
    if (grip_ == Start) t.fromX = int32_t(x), t.fromY = int32_t(y);
    if (grip_ == Width) t.width = std::clamp(int(std::hypot(x - t.fromX, y - t.fromY) * 2 / 50) * 50, 300, 4000);
}

// ---- The diary ----------------------------------------------------------------------------------------------------
void Ui::note(int tick, std::string text, int mark, Spot at) {
    if (mark == 2) sound::play(sound::Cue::Telephone);          // bad news comes by telephone; it does not ring for every piece
    notes_.push_back({tick, std::move(text), mark, at}), scroll_ = 0;
}

void Ui::watch(app::Game& g) {
    const Battle& b = *g.now();
    for (; heard_ < b.events.size(); ++heard_) {
        const Event& e = b.events[heard_];
        int unit = e.company;
        if (unit < 0 && e.battalion < 0) continue;              // about nobody we can name: say nothing rather than give the enemy away
        Spot at{};
        if (unit >= 0) {
            const Company& c = b.companies[size_t(unit)];
            g.toMap(c, at.x, at.y);
            if (c.side == g.player) note(e.tick, e.text, 2, at);
            else if (c.seen >= 600) note(e.tick, "Enemy: " + article(types[c.type].name) + e.text.substr(std::min(c.name.size(), e.text.size())), 1, at);
            continue;
        }
        const Battalion& n = b.battalions[size_t(e.battalion)];
        if (n.side != g.player) continue;
        int k = 0;
        for (int i : n.companies) if (auto& c = b.companies[size_t(i)]; !c.gone()) { double x, y; g.toMap(c, x, y), at.x += x, at.y += y, ++k; }
        if (k) at.x /= k, at.y /= k;
        note(e.tick, e.text, e.text.find("back") != std::string::npos || e.text.find("off") != std::string::npos ? 2 : e.text.find("takes") != std::string::npos ? 1 : 0, at);
    }
    for (size_t i = 0; i < b.companies.size(); ++i) {           // the first time something is made out for what it is
        const Company& c = b.companies[i];
        if (c.side == g.player || c.seen < 600 || known_[i]) continue;
        known_[i] = 1;
        Spot at;
        g.toMap(c, at.x, at.y);
        if (!c.gone()) note(b.tick - 1, "Enemy: " + std::string(types[c.type].name) + ", " + words_.near(at.x, at.y), 3, at);
    }
}

void Ui::update(app::View& v, app::Game& g) {
    if (!g.now()) return;
    if (g.now()->tick < lastTick_) reset(v, g);
    lastTick_ = g.now()->tick;
    watch(g);
    if (refusedAt_ < 0) refusedAt_ = v.time;
    std::erase_if(g.selected, [&](int i) { return g.now()->companies[size_t(i)].gone(); });
    if (int b = openBattalion(g); b != planOf_) {               // another battalion's plan: look at what it is doing
        if (b >= 0) sound::play(sound::Cue::Paper);
        planOf_ = b, task_ = b < 0 ? -1 : std::min(std::max(0, g.now()->battalions[size_t(b)].task), int(plan(g, b).size()) - 1);
        if (b >= 0 && locked(g, b, task_) && task_ + 1 < int(plan(g, b).size())) ++task_;
        if (tool_ >= Tool::PlanAttack) tool_ = Tool::None;
    }
    int t;
    auto under = inside_ && !busy() && !hot(mx_, my_) && !gripAt(v, g, mx_, my_, t) ? unitsAt(v, g, mx_, my_) : std::vector<int>{};
    g.hovered = under.empty() ? -1 : under[0];
    for (auto& c : g.now()->companies)
        if (c.side == g.player && !c.gone() && c.state != State::Routed && c.x / 10 > scenario::railAt(*g.now(), c.y / 10) + 120) crossed_ = true;
    if (!dayShown_ && g.now()->tick >= scenario::kEnd) dayShown_ = day_ = true, g.paused = true, g.stopAt = 0, sound::play(sound::Cue::Paper);
}

// ---- Mouse and keys -----------------------------------------------------------------------------------------------
bool Ui::event(const SDL_Event& e, app::View& v, app::Game& g) {
    SDL_Window* w = SDL_GetWindowFromEvent(&e);
    float k = w ? SDL_GetWindowPixelDensity(w) : 1;
    switch (e.type) {
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: inside_ = false; return false;
    case SDL_EVENT_QUIT: return false;
    case SDL_EVENT_MOUSE_MOTION: {
        mx_ = e.motion.x * k, my_ = e.motion.y * k, inside_ = true;
        if (std::hypot(mx_ - pressX_, my_ - pressY_) > 5 * v.scale) moved_ = true;
        if (rightDown_) return !moved_;                         // the map follows once the hand has really moved
        Spot at;
        if (grip_ && moved_ && v.pick(mx_, my_, at.x, at.y)) drag(g, at);
        if (drawing_ && v.pick(mx_, my_, at.x, at.y)) to_ = at;
        return mine_ && (e.motion.state & SDL_BUTTON_LMASK) != 0;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: return mine_ = down(e.button.x * k, e.button.y * k, e.button.button, v, g);
    case SDL_EVENT_MOUSE_BUTTON_UP: return up(e.button.x * k, e.button.y * k, e.button.button, e.button.clicks, v, g);
    case SDL_EVENT_MOUSE_WHEEL:
        if (auto* h = hot(e.wheel.mouse_x * k, e.wheel.mouse_y * k)) {
            if (auto f = h->wheel) f(e.wheel.y > 0 ? 1 : -1);
            return true;
        }
        return leave_ || day_;
    // Shift and Ctrl as they were at this event; SDL_GetModState() is already past everything still in the queue.
    case SDL_EVENT_KEY_UP: mod_ = e.key.mod; return false;
    case SDL_EVENT_KEY_DOWN: mod_ = e.key.mod; return !e.key.repeat && key(int(e.key.scancode), int(e.key.key), v, g);
    default: return false;
    }
}

bool Ui::down(float x, float y, int button, app::View& v, app::Game& g) {
    mx_ = x, my_ = y, inside_ = true;
    if (button != SDL_BUTTON_LEFT && button != SDL_BUTTON_RIGHT) return false;
    pressX_ = x, pressY_ = y, moved_ = false, onPaper_ = false;
    if (auto* h = hot(x, y)) {
        onPaper_ = true;
        if (auto f = h->click; f && button == SDL_BUTTON_LEFT) f();         // a copy: what it does may redraw the papers
        return true;
    }
    if (leave_ || day_) return true;
    if (!g.now()) return false;
    if (button == SDL_BUTTON_RIGHT) {
        if (g.campaignSelected && g.selected.empty()) return false;     // an order for a division
        return rightDown_ = true;
    }
    Spot at;
    bool land = v.pick(x, y, at.x, at.y);
    if (tool_ == Tool::Move || tool_ == Tool::Attack) {
        if (land) command(g, tool_ == Tool::Move ? Order::Move : Order::Assault, at);
        tool_ = Tool::None, onPaper_ = true;
        return true;
    }
    if (tool_ >= Tool::PlanAttack) {
        if (land) drawing_ = true, from_ = to_ = at;
        return true;
    }
    int t = -1;
    if (Grip k = gripAt(v, g, x, y, t)) { grip_ = k, task_ = t; return true; }
    if (g.campaignHover) {                                      // a division's counter: the theatre takes it
        if (!(mod_ & SDL_KMOD_SHIFT)) g.selected.clear();
        return false;
    }
    boxing_ = true;
    return !g.campaignSelected;                                 // let the theatre see it, and drop its division
}

bool Ui::up(float x, float y, int button, int clicks, app::View& v, app::Game& g) {
    mx_ = x, my_ = y;
    if (button == SDL_BUTTON_RIGHT) {
        if (!rightDown_) return onPaper_;
        rightDown_ = false;
        if (moved_) return true;
        if (tool_ != Tool::None) { tool_ = Tool::None; return true; }
        Spot at;
        auto under = unitsAt(v, g, x, y);
        int on = under.empty() ? -1 : under[0];
        bool enemy = on >= 0 && g.now()->companies[size_t(on)].side != g.player;
        if (enemy) at = where(g, on);
        else if (!v.pick(x, y, at.x, at.y)) return true;
        command(g, enemy || (mod_ & SDL_KMOD_CTRL) ? Order::Assault : Order::Move, at);
        return true;
    }
    if (button != SDL_BUTTON_LEFT) return false;
    if (grip_) { grip_ = NoGrip; return true; }
    if (drawing_) {
        drawing_ = false;
        Mission m = tool_ == Tool::PlanAttack ? Mission::Attack : tool_ == Tool::PlanHold ? Mission::Hold : Mission::Reserve;
        if (m == Mission::Attack && !moved_) {                  // only the objective: form up a little short of it, on our side
            int b = openBattalion(g), n = 0;
            Spot c{};
            if (b >= 0) for (int i : g.now()->battalions[size_t(b)].companies) if (!g.now()->companies[size_t(i)].gone()) { Spot p = where(g, i); c.x += p.x, c.y += p.y, ++n; }
            if (n) c.x /= n, c.y /= n;
            double d = std::hypot(c.x - to_.x, c.y - to_.y), k = d > 1 ? std::min(1.0, 2500 / d) : 0;
            from_ = {to_.x + (c.x - to_.x) * k, to_.y + (c.y - to_.y) * k};
        }
        addTask(g, m, m == Mission::Attack ? from_ : to_, to_);
        tool_ = Tool::None;
        return true;
    }
    if (!boxing_) return onPaper_;
    boxing_ = false;
    bool add = (mod_ & SDL_KMOD_SHIFT) != 0;
    if (!moved_) {
        auto under = unitsAt(v, g, x, y);
        int on = under.empty() ? -1 : under[0];
        if (on < 0 || g.now()->companies[size_t(on)].side != g.player) { if (!add) g.selected.clear(); }
        else if (clicks >= 2) { if (!add) g.selected.clear(); else std::erase(g.selected, on); selectBattalion(g, g.now()->companies[size_t(on)].battalion, add); }
        else select(g, under, add);
        return true;
    }
    Rect r{std::min(x, pressX_), std::min(y, pressY_), std::max(x, pressX_), std::max(y, pressY_)};
    std::vector<int> in;
    for (size_t i = 0; i < g.now()->companies.size(); ++i) {
        if (g.now()->companies[i].side != g.player) continue;
        Spot p = where(g, int(i));
        float sx, sy;
        bool shown = v.project(p.x, p.y, v.terrain.groundAt(p.x, p.y), sx, sy);
        for (auto& m : g.marks) if (m.company == int(i)) sx = (m.x0 + m.x1) / 2, sy = (m.y0 + m.y1) / 2;        // where the eye sees it
        if (shown && r.has(sx, sy)) in.push_back(int(i));
    }
    if (add) std::erase_if(in, [&](int i) { return std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end(); });
    select(g, in, add);
    return true;
}

bool Ui::key(int code, int k, app::View& v, app::Game& g) {
    const auto mod = mod_;
    if (leave_) {
        if (k == SDLK_RETURN) g.quit = true;
        if (k == SDLK_ESCAPE) leave_ = false;
        return k != SDLK_F11;
    }
    if (day_ && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_SPACE)) { day_ = false; return true; }
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9) {
        int n = code - SDL_SCANCODE_1 + 1;
        if (!(mod & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT))) return n <= 6 && (g.speed = kSpeeds[n - 1]) > 0;
        if (!g.now() || (mod & SDL_KMOD_CTRL ? g.selected : groups_[n]).empty()) return false;
        if (mod & SDL_KMOD_CTRL) groups_[n] = g.selected;
        else select(g, groups_[n], false);
        return true;
    }
    if (mod & SDL_KMOD_CTRL) return false;
    if (k == SDLK_PLUS || k == SDLK_EQUALS || k == SDLK_KP_PLUS) { speed(g, 1); return true; }
    if (k == SDLK_MINUS || k == SDLK_KP_MINUS) { speed(g, -1); return true; }
    if (!g.now()) return false;
    const bool have = !able(g).empty();
    switch (k) {
    case SDLK_ESCAPE:
        if (tool_ != Tool::None || drawing_) tool_ = Tool::None, drawing_ = false;
        else if (int b = openBattalion(g); b >= 0 && drafts_.count(b)) drafts_.erase(b);
        else if (!g.selected.empty()) g.selected.clear();
        else leave_ = true;
        return true;
    // Keys that find nothing to do are left for the others.
    case SDLK_M: if (have) tool_ = Tool::Move; return have;
    case SDLK_T: if (have) tool_ = Tool::Attack; return have;
    case SDLK_H: halt(g); return have;
    case SDLK_B: fallBack(g); return have;
    case SDLK_L: release(g); return !g.selected.empty();
    case SDLK_O: plans_ = !plans_; return true;
    case SDLK_TAB: papers_ = !papers_; return true;
    case SDLK_RETURN: return approve(g);
    case SDLK_DELETE: case SDLK_BACKSPACE: return removeTask(g);
    case SDLK_C:                                                // to the units chosen
        if (g.selected.empty()) return false;
        {
            Spot c{};
            for (int i : g.selected) { Spot p = where(g, i); c.x += p.x / double(g.selected.size()), c.y += p.y / double(g.selected.size()); }
            g.lookAt(c.x, c.y, v.camera.dist > 15000 ? 6000 : 0);
        }
        return true;
    default: return false;
    }
}

void Ui::overlay(app::View& v, app::Game& g) {
    Paint p(v);
    hots_.clear(), taken_.clear();
    scaleBar(p);
    if (!g.now()) { clockSheet(p, g); return; }
    layout(v, g);
    if (v.camera.dist < app::Game::kHandOverFar) {
        if (plans_) drawPlans(p, g);
        drawOrders(p, g);
        drawSelection(p, g);
    }
    clockSheet(p, g);
    if (papers_) {
        forceSheet(p, g), diarySheet(p, g);
        if (!g.selected.empty()) unitSheet(p, g);
        if (openBattalion(g) >= 0) planSheet(p, g);
    }
    tag(p, g);
    if (day_) daySheet(p, g);
    if (leave_) leaveSheet(p, g);
}
}  // namespace ui
