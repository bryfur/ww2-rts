#include "ui.hpp"
#include "formation.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>

namespace app {
std::unique_ptr<Layer> makeUi() { return std::make_unique<ui::Ui>(); }
}

namespace ui {
using namespace sim;

void Ui::init(app::View& v, app::Game& g) {
    photos_.init(pictureFolder());
    reset(v, g);
    warBegin(g);
    taught_ = stripTaught_ = g.trace && !std::getenv("WW2_LEARN"), moves_ = !g.trace || std::getenv("WW2_MOVES");               // scripts and pictures do not wait for papers
    readSettings(g);
    if (g.front) menu_ = Menu, begun_ = false, g.veiled = true, g.look = {};
    g.onMinute.push_back([this, &g](const Battle&, const Battle&) { watch(g); });
    g.onRun.push_back([this, &g] { everyHour(g); });
}

bool Ui::own(const app::Game& g, int i) {
    if (!g.now() || i < 0 || size_t(i) >= g.now()->companies.size() || g.now()->companies[size_t(i)].side != g.player) return false;
    if (g.stands.empty() || size_t(i) >= g.stands[0].nations.size()) return true;               // nobody but Germany and Poland
    return !g.nation || g.stands[0].nations[size_t(i)] == g.nation;
}
bool Ui::ownBattalion(const app::Game& g, int b) {
    const Battalion& n = g.now()->battalions[size_t(b)];
    return n.side == g.player && (n.companies.empty() || own(g, n.companies[0]));
}
bool Ui::ownStaff(const app::Game& g, int h) {
    const Headquarters& q = g.now()->headquarters[size_t(h)];
    return q.side == g.player && (q.battalions.empty() || ownBattalion(g, q.battalions[0]));
}
bool Ui::ownFight(const app::Game& g, const app::Game::Fight& f) {
    return std::any_of(f.ours.begin(), f.ours.end(), [&](int u) { return g.war && size_t(u) < g.war->units.size() && g.war->units[size_t(u)].nation == g.nation; });
}
Ui::Extent Ui::extent(const app::Game& g) {
    if (!g.now()) return {};
    const auto& r = g.now()->ground;
    return {g.scene.x, g.scene.y, double(r.w) * r.cell, double(r.h) * r.cell};
}
bool Ui::atTable(const app::Game& g, const Camera& c) {
    if (!g.now() || c.dist > 100000) return false;
    const Extent e = extent(g);
    const double out = 20000 + 0.45 * c.dist;                   // so far beside it one still looks at it: the higher, the more is in sight
    return c.x > e.x - out && c.y > e.y - out && c.x < e.x + e.w + out && c.y < e.y + e.h + out;
}
void Ui::shift(std::map<int, Plan>& all, double x, double y) {
    const auto dx = int32_t(std::lround(x)), dy = int32_t(std::lround(y));
    for (auto& [b, p] : all) for (Line& t : p) t.x += dx, t.y += dy, t.fromX += dx, t.fromY += dy, t.cue.x += dx, t.cue.y += dy, t.cue.then.x += dx, t.cue.then.y += dy, t.cue.then.fromX += dx, t.cue.then.fromY += dy;
}
void Ui::moved(app::View& v, app::Game& g) {
    const Extent now = extent(g);
    if (extent_.w > 0) shift(drafts_, extent_.x - now.x, extent_.y - now.y);                    // plans count from the corner of the ground
    if (now != extent_) extent_ = now, words_.init(v.world, g);
    if (!g.stands.empty()) ids_ = g.stands[0].ids;
    // Events of all that have come together are one list by time: read on from the time, not from the number.
    const auto& e = g.before()->events;
    if (heardTick_ >= 0) for (heard_ = 0; heard_ < e.size() && e[heard_].tick <= heardTick_;) ++heard_;
    gather(g);
}
// Battles that are over leave no papers. One that has gone into an older battle brings them along: seen at the moment its number
// disappears, for later the same divisions may fight again somewhere else, and that is another story.
void Ui::gather(app::Game& g) {
    auto open = [&](int key) { return std::any_of(g.fights.begin(), g.fights.end(), [&](auto& f) { return f.key == key; }); };
    for (auto it = desks_.begin(); it != desks_.end();) {
        Desk& d = it->second;
        if (int& at = d.into < 0 ? d.key : d.into; !open(at)) {
            const app::Game::Fight* heir = nullptr;
            for (int32_t id : d.ids) if (id >= 0 && !heir) for (auto& f : g.fights) if (f.hour < g.war->hour - 1 && std::find(f.ours.begin(), f.ours.end(), id / app::Stand::kIds) != f.ours.end()) { heir = &f; break; }
            if (!heir) { it = desks_.erase(it); continue; }
            d.into = heir->key;
        }
        if (d.into >= 0 && d.into == table(g) && d.into == battle_) adopt(g, d), it = desks_.erase(it); else ++it;
    }
}
void Ui::adopt(app::Game& g, Desk& d) {
    const auto& all = g.stands[0].ids;
    std::map<int, int> to;                                      // his number there, and here
    for (size_t i = 0; i < d.ids.size(); ++i) if (auto it = std::find(all.begin(), all.end(), d.ids[i]); d.ids[i] >= 0 && it != all.end()) to[int(i)] = int(it - all.begin());
    for (int k = 0; k < 10; ++k) for (int i : d.groups[k]) if (auto it = to.find(i); it != to.end() && std::find(groups_[k].begin(), groups_[k].end(), it->second) == groups_[k].end()) groups_[k].push_back(it->second);
    const Extent now = extent(g);
    if (d.extent.w > 0) shift(d.drafts, d.extent.x - now.x, d.extent.y - now.y);
    // Battalions have no number of their own: one is where its companies are.
    for (auto& [b, p] : d.drafts) if (auto it = d.first.find(b); it != d.first.end()) if (auto c = to.find(it->second); c != to.end()) if (const int n = g.now()->companies[size_t(c->second)].battalion; n >= 0 && !drafts_.count(n)) drafts_[n] = std::move(p);
    notes_.insert(notes_.end(), std::make_move_iterator(d.notes.begin()), std::make_move_iterator(d.notes.end()));
    std::stable_sort(notes_.begin(), notes_.end(), [](const Note& a, const Note& b) { return a.tick < b.tick; });
    briefed_ |= d.briefed;
}
const app::Game::Fight* Ui::battle(const app::Game& g, int unit) const {
    for (auto& f : g.fights) if (std::find(f.ours.begin(), f.ours.end(), unit) != f.ours.end()) return &f;
    return nullptr;
}
const app::Game::Fight* Ui::battle(const app::Game& g) const {
    for (auto& f : g.fights) if (f.key == g.focus) return &f;
    return nullptr;
}
void Ui::goTo(app::Game& g, const app::Game::Fight& f) {
    const Spot at = spot(g, f.cell);
    g.focus = picked_ = landing_ = f.key, pickedAt_ = at, g.lookAt(at.x, at.y, 14000);
}
// The war knows a battle by one square of 8 km; its companies may stand a good way from the middle of that. Land where ours
// fire, else in the middle of those who fight on foot and in tanks.
void Ui::land(app::Game& g) {
    if (landing_ < 0 || table(g) != landing_) return;
    landing_ = -1;
    std::vector<double> x, y;
    for (bool firing : {true, false}) {
        for (size_t i = 0; i < g.before()->companies.size(); ++i) {
            const Company& c = g.before()->companies[i];
            const Branch b = types[c.type].branch;
            if (!own(g, int(i)) || c.gone() || b == Branch::Artillery || b == Branch::Train || (firing && !c.fired)) continue;
            Spot s;
            g.toMap(c, s.x, s.y), x.push_back(s.x), y.push_back(s.y);
        }
        if (x.size() > 2) break;
    }
    if (x.empty()) return;
    size_t best = 0, most = 0;                                  // where most of them stand together: between five divisions the middle is empty
    for (size_t i = 0; i < x.size(); ++i) {
        size_t n = 0;
        for (size_t k = 0; k < x.size(); ++k) n += std::hypot(x[i] - x[k], y[i] - y[k]) < 4000;
        if (n > most) most = n, best = i;
    }
    pickedAt_ = {x[best], y[best]};
    g.lookAt(pickedAt_.x, pickedAt_.y, 14000);
}
// Papers and orders are for the battle one is at: the nearest, but not a new one for every step along the boundary.
void Ui::focus(app::View& v, app::Game& g) {
    if (g.fights.empty() || !g.war || v.camera.dist > 100000 || g.look.wanted) return;
    if (picked_ >= 0) {                                         // chosen by hand: that one, until he has moved on or it is over
        const bool there = std::any_of(g.fights.begin(), g.fights.end(), [&](auto& f) { return f.key == picked_; });
        if (there && std::hypot(pickedAt_.x - v.camera.x, pickedAt_.y - v.camera.y) < std::max(6000.0, 0.6 * v.camera.dist)) { g.focus = picked_; return; }
        picked_ = -1;
    }
    const app::Game::Fight* best = nullptr;
    double least = 1e18, here = 1e18;
    for (auto& f : g.fights) {
        if (!ownFight(g, f)) continue;                          // of a battle among others we have reports, no papers
        const Spot at = spot(g, f.cell);
        const double d = std::hypot(at.x - v.camera.x, at.y - v.camera.y);
        if (f.key == g.focus) here = d;
        if (d < least) least = d, best = &f;
    }
    if (best && least < 45000 && here > least + 4000) g.focus = best->key;
}

void Ui::reset(app::View& v, app::Game& g) {
    const int key = table(g);
    // Mokra gets its number when the war is declared. The same battle under another key keeps its papers, and what was chosen.
    // Known by its place and its first company; others may have joined in the same moment, behind those that were there.
    if (g.now() && battle_ >= 0 && battle_ != key && !desks_.count(key) && tableName_ == g.place && !g.now()->companies.empty() && tableFirst_ == g.now()->companies[0].name && g.now()->companies.size() >= tableSize_ && g.now()->tick >= lastTick_ && g.now()->tick <= lastTick_ + 5) {
            battle_ = key, g.selected = selection_;
        return;
    }
    if (battle_ != key && battle_ >= 0) {                       // put the other one's papers aside
        Desk& d = desks_[battle_];
        d.key = battle_, d.into = -1;
        d.notes = std::move(notes_), d.heard = heard_, d.known = std::move(known_), d.idle = std::move(idle_), d.drafts = std::move(drafts_), d.first = std::move(first_), d.dayShown = dayShown_, d.crossed = crossed_, d.briefed = briefed_, d.extent = extent_, d.ids = std::move(ids_), d.heardTick = heardTick_;
        for (int i = 0; i < 10; ++i) d.groups[i] = std::move(groups_[i]);
    }
    notes_.clear(), drafts_.clear(), first_.clear(), g.selected.clear(), known_.clear(), briefed_ = false;
    for (auto& s : groups_) s.clear();
    spanAt_ = spanSent_ = -1, heard_ = 0, task_ = planOf_ = fire_ = declined_ = -1, option_ = 0, tool_ = Tool::None, day_ = crossed_ = false, dayShown_ = g.place != "Mokra" || (g.war && idOf(*g.war, g.nation) != "DE"), scroll_ = forceTop_ = 0;
    wire_.clear(), idle_.clear(), battle_ = key, briefing_ = false;
    tableSize_ = g.now() ? g.now()->companies.size() : 0, tableName_ = g.place, selection_.clear();
    if (!g.now()) return;
    words_.init(v.world, g);
    known_.assign(g.now()->companies.size(), 0);
    if (auto it = desks_.find(key); it != desks_.end()) {
        Desk& d = it->second;
        notes_ = std::move(d.notes), heard_ = std::min(d.heard, g.before()->events.size()), known_ = std::move(d.known), idle_ = std::move(d.idle), drafts_ = std::move(d.drafts), first_ = std::move(d.first), dayShown_ = d.dayShown, crossed_ = d.crossed, briefed_ = d.briefed, extent_ = d.extent, ids_ = std::move(d.ids), heardTick_ = d.heardTick;
        for (int i = 0; i < 10; ++i) groups_[i] = std::move(d.groups[i]);
        desks_.erase(it);
        moved(v, g);                                            // what has happened to it since
    } else extent_ = extent(g), ids_ = g.stands.empty() ? std::vector<int32_t>{} : g.stands[0].ids, heardTick_ = -1;
    gather(g);
    lastTick_ = g.now()->tick, g.stopAt = dayShown_ ? 0 : g.begins + scenario::kEnd;
    double x = 0, y = 0, n = 0;
    for (auto& c : g.now()->companies) if (!c.gone()) { double a, b; g.toMap(c, a, b), x += a, y += b, ++n; }
    if (n > 0 && begun_ && g.fights.empty() && arrived_ != g.battles && !(g.front && g.war && g.war->hour <= g.war->start)) g.lookAt(x / n, y / n, 14000);       // a new war begins above Poland, not at Mokra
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
    if (aloft_) return out;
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
    std::erase_if(who, [&](int i) { return !own(g, i) || g.before()->companies[size_t(i)].gone(); });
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
        if (own(g, i) && !c.gone() && c.state != State::Routed) out.push_back(i);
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
    if (stuck) refusal_ = stuck == int(who.size()) ? "They cannot get there" : say("%d of them cannot get there", stuck), refusedAt_ = -1;
    stay();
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
void Ui::release(app::Game& g) { g.release(g.selected); }

void Ui::speed(app::Game& g, int step) { g.pace.set(g.pace.notch[g.pace.row()] + step); }
void Ui::lock_(app::Game& g) {                                  // the pace stays as the player set it, however close he looks
    g.pace.locked = !g.pace.locked;
    g.report(g.pace.locked ? "locked" : "unlocked");
}

// ---- Plans --------------------------------------------------------------------------------------------------------
int Ui::openBattalion(const app::Game& g) const {
    if (!g.now() || g.selected.empty()) return -1;
    int b = g.now()->companies[size_t(g.selected[0])].battalion;
    if (b < 0) return -1;
    size_t alive = 0;
    for (int i : g.now()->battalions[size_t(b)].companies) alive += !g.before()->companies[size_t(i)].gone();
    for (int i : g.selected) if (g.now()->companies[size_t(i)].battalion != b) return -1;
    return g.selected.size() == alive && alive > 0 ? b : -1;
}
Ui::Plan Ui::plan(const app::Game& g, int b) const {
    auto it = drafts_.find(b);
    if (it != drafts_.end()) return it->second;
    auto& n = g.now()->battalions[size_t(b)];
    Plan out;
    for (auto& t : n.arrives >= 0 ? n.coming : n.plan) out.push_back({t});
    for (auto& q : n.arrives >= 0 ? n.comingCues : n.cues) if (!q.used) out.push_back({q.then, true, q});
    return out;
}
Ui::Plan& Ui::draft(const app::Game& g, int b) {
    auto it = drafts_.find(b);
    return it != drafts_.end() ? it->second : drafts_[b] = plan(g, b);
}
bool Ui::locked(const app::Game& g, int b, int task) const {
    auto& n = g.now()->battalions[size_t(b)];
    if (task < 0 || task < n.task) return true;
    if (task != n.task || n.plan[size_t(task)].mission != Mission::Attack) return false;
    return n.phase == Holding || (n.phase > Attacking && g.now()->tick >= n.plan[size_t(task)].end);
}
int Ui::earliest(const app::Game& g, int b) const {
    std::vector<Task> t;
    for (auto& l : plan(g, b)) t.push_back(l);
    return g.now()->tick + g.planDelay(b, t);
}
// Give the line in hand a time, or something to wait for.
void Ui::setCue(app::Game& g, int kind) {
    int b = openBattalion(g);
    if (b < 0 || task_ < 0 || task_ >= int(plan(g, b).size()) || locked(g, b, task_)) return;
    auto& n = g.now()->battalions[size_t(b)];
    if (task_ == n.task && !drafts_.count(b) && n.phase != Forming) return;
    Plan& p = draft(g, b);
    Line t = p[size_t(task_)];
    if (kind < 0 ? !t.cued : t.cued && int(t.cue.when) == kind) return;
    const int length = t.cued ? t.end : t.end > t.start ? t.end - t.start : 0;
    if (kind < 0) {
        t.start = (earliest(g, b) + 60 + 4) / 5 * 5, t.end = length ? t.start + length : 0, t.cued = false;
    } else {
        if (!t.cued) t.cue = Cue{}, t.cue.x = t.x + n.faceX * 7 / 10, t.cue.y = t.y + n.faceY * 7 / 10;        // 700 m towards the enemy
        t.cue.when = Cue::When(kind), t.end = length, t.cued = true;
        if (kind && (t.cue.battalion < 0 || t.cue.battalion == b))              // begin with a neighbour that is to attack
            for (size_t i = 0; i < g.now()->battalions.size(); ++i) if (int(i) != b && ownBattalion(g, int(i)) && t.cue.battalion < 0) t.cue.battalion = int(i);
    }
    p.erase(p.begin() + task_), p.push_back(t), task_ = int(p.size()) - 1;
    sortPlan(g, b);
}

void Ui::sortPlan(const app::Game& g, int b) {                 // in order of time, what waits at the end; past lines stay where they are
    Plan& p = draft(g, b);
    size_t from = size_t(std::max(0, g.now()->battalions[size_t(b)].task + 1));
    if (from >= p.size()) return;
    std::vector<size_t> order;
    for (size_t i = from; i < p.size(); ++i) order.push_back(i);
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t c) { return p[a].cued != p[c].cued ? p[c].cued : !p[a].cued && p[a].start < p[c].start; });
    Plan sorted(p.begin(), p.begin() + long(from));
    int chosen = task_;
    for (size_t i : order) { if (int(i) == task_) chosen = int(sorted.size()); sorted.push_back(p[i]); }
    p = std::move(sorted), task_ = chosen;
}
void Ui::shiftTime(app::Game& g, bool end, int minutes) {
    int b = openBattalion(g);
    if (b < 0 || task_ < 0 || task_ >= int(plan(g, b).size()) || locked(g, b, task_)) return;
    auto& n = g.now()->battalions[size_t(b)];
    if (!end && task_ == n.task && (n.phase != Forming || n.plan[size_t(task_)].mission != Mission::Attack)) return;      // it has begun
    Line& t = draft(g, b)[size_t(task_)];
    int now = g.now()->tick;
    if (t.cued) t.end = std::clamp(t.end + minutes, 15, 720);
    else if (end) t.end = std::max({t.end + minutes, now + 5, t.start + 15});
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
    Line t{};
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
    p.push_back(t);
    task_ = int(p.size()) - 1;
    sortPlan(g, b);
}
bool Ui::removeTask(app::Game& g) {
    if (artillery(g)) {
        auto l = guns(g);
        if (fire_ < 0 || fire_ >= int(l.size())) return false;
        l.erase(l.begin() + fire_), setGuns(g, l, std::min(fire_, int(l.size()) - 1));
        return true;
    }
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
    std::vector<Task> tasks;
    std::vector<Cue> cues;
    for (auto& l : it->second) {
        if (!l.cued) { tasks.push_back(l); continue; }
        Cue q = l.cue;
        q.then = l, cues.push_back(q);
    }
    if (!g.plan(b, tasks, cues)) return false;
    ++approved_;
    sound::play(sound::Cue::Stamp);
    note(g.now()->tick, "New orders to " + n.name, 0, {g.scene.x + x / std::max(k, 1.0), g.scene.y + y / std::max(k, 1.0)});
    drafts_.erase(it);
    return true;
}
Ui::Grip Ui::gripAt(app::View& v, const app::Game& g, float x, float y, int& task) const {
    int b = openBattalion(g);
    if (b < 0 || plans_ == 2) return NoGrip;
    Paint p(v);
    Grip found = NoGrip;
    // Where a counter or a company lies under the pointer too, only the very middle of a handle takes the click.
    float best = (unitsAt(v, g, x, y).empty() ? 15 : 8) * v.scale;
    if (artillery(g)) {
        const auto l = guns(g);
        for (int i = 0; i < int(l.size()); ++i) {
            Pixel q = p.at({g.scene.x + l[size_t(i)].x, g.scene.y + l[size_t(i)].y});
            if (float d = std::hypot(q.x - x, q.y - y); l[size_t(i)].start > g.now()->tick && q.ok && d < best) best = d, found = Fire, task = i;
        }
        return found;
    }
    const Plan l = plan(g, b);
    for (int i = 0; i < int(l.size()); ++i) {
        const Line& t = l[size_t(i)];
        if (locked(g, b, i) || (i != task_ && task_ >= 0 && task_ < int(l.size()) && t.mission != Mission::Attack)) continue;
        auto test = [&](Grip k, double gx, double gy) {
            Pixel q = p.at({g.scene.x + gx, g.scene.y + gy});
            float d = std::hypot(q.x - x, q.y - y) + (i == task_ ? 0 : 3);
            if (q.ok && d < best) best = d, found = k, task = i;
        };
        test(Objective, t.x, t.y);
        if (t.cued && t.cue.when == Cue::Enemy && i == task_) test(Watch, t.cue.x, t.cue.y);
        double dx = t.x - t.fromX, dy = t.y - t.fromY, n = std::hypot(dx, dy) + 1e-6;
        if (t.mission == Mission::Attack) test(Start, t.fromX, t.fromY), test(Width, t.fromX + dy / n * t.width / 2, t.fromY - dx / n * t.width / 2);
    }
    return found;
}
// ---- The fire plan ------------------------------------------------------------------------------------------------
bool Ui::artillery(const app::Game& g) const {
    const int b = openBattalion(g);
    if (b < 0) return false;
    for (int i : g.selected) if (types[g.now()->companies[size_t(i)].type].branch != Branch::Artillery) return false;
    return true;
}
std::vector<FireTask> Ui::guns(const app::Game& g) const {
    std::vector<FireTask> out;
    for (auto& f : g.now()->fires) if (f.side == g.player && f.end > g.now()->tick) out.push_back(f);
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.start < b.start; });
    return out;
}
void Ui::setGuns(app::Game& g, std::vector<FireTask> l, int chosen) {
    const FireTask c = chosen >= 0 && chosen < int(l.size()) ? l[size_t(chosen)] : FireTask{};
    g.guns(std::move(l)), fire_ = -1;
    auto now = guns(g);
    for (size_t i = 0; i < now.size(); ++i) if (now[i].start == c.start && now[i].x == c.x && now[i].y == c.y) fire_ = int(i);
}
void Ui::addFire(app::Game& g, Spot at, bool smoke) {
    const Battle& b = *g.now();
    FireTask f{g.player, (b.tick + app::Game::kGunDelay + 4) / 5 * 5, 0, int32_t(at.x - g.scene.x), int32_t(at.y - g.scene.y), smoke, -1, true};
    int best = 1 << 30;                                         // for an attack that goes in there: just before it, or with it
    for (size_t k = 0; k < b.battalions.size(); ++k) {
        if (!ownBattalion(g, int(k))) continue;
        for (auto& t : plan(g, int(k)))
            if (!t.cued && t.mission == Mission::Attack && t.start - 5 > f.start && t.start < best && std::hypot(t.x - f.x, t.y - f.y) < 1200) best = t.start;
    }
    if (best < 1 << 30) f.start = std::max(f.start, best - (smoke ? 5 : 20));
    f.end = f.start + (smoke ? 30 : 20);
    auto l = guns(g);
    l.push_back(f), setGuns(g, l, int(l.size()) - 1);
}
void Ui::shiftFire(app::Game& g, bool end, int minutes) {
    auto l = guns(g);
    if (fire_ < 0 || fire_ >= int(l.size())) return;
    FireTask& f = l[size_t(fire_)];
    const int now = g.now()->tick;
    if (!end && f.start <= now) return;
    if (end) f.end = std::max({f.end + minutes, now + 1, f.start + 5});
    else { int s = std::max((f.start + minutes) / 5 * 5, (now + app::Game::kGunDelay + 4) / 5 * 5); f.end += s - f.start, f.start = s; }
    f.his = true, f.by = -1;                                    // the hour is his now
    setGuns(g, l, fire_);
}

int Ui::proposing(const app::Game& g) const {
    auto& all = g.now()->headquarters;
    for (size_t i = 0; i < all.size(); ++i)
        if (ownStaff(g, int(i)) && all[i].asks && all[i].step == Headquarters::Watching && !all[i].options.empty() && all[i].rounds != declined_) return int(i);
    return -1;
}
void Ui::drag(app::Game& g, Spot to) {
    if (grip_ == Fire) {
        auto l = guns(g);
        if (fire_ < 0 || fire_ >= int(l.size())) return;
        l[size_t(fire_)].x = int32_t(to.x - g.scene.x), l[size_t(fire_)].y = int32_t(to.y - g.scene.y), l[size_t(fire_)].his = true, l[size_t(fire_)].by = -1;
        setGuns(g, l, fire_);
        return;
    }
    int b = openBattalion(g);
    if (b < 0 || task_ < 0 || task_ >= int(plan(g, b).size())) return;
    Line& t = draft(g, b)[size_t(task_)];
    auto& gr = g.now()->ground;
    double x = std::clamp(to.x - g.scene.x, 100.0, gr.w * gr.cell - 100.0), y = std::clamp(to.y - g.scene.y, 100.0, gr.h * gr.cell - 100.0);
    if (grip_ == Objective) t.x = int32_t(x), t.y = int32_t(y);
    if (grip_ == Start) t.fromX = int32_t(x), t.fromY = int32_t(y);
    if (grip_ == Watch) t.cue.x = int32_t(x), t.cue.y = int32_t(y);
    if (grip_ == Width) t.width = std::clamp(int(std::hypot(x - t.fromX, y - t.fromY) * 2 / 50) * 50, 300, 4000);
}

// ---- The diary ----------------------------------------------------------------------------------------------------
// A line is typed. Not one for every line: on a fast day it would never stop.
void Ui::typed() {
    if (time_ - typedAt_ < 5) return;
    typedAt_ = time_, sound::play(sound::Cue::Typewriter, 0.7f);
}
void Ui::note(int tick, std::string text, int mark, Spot at) {
    if (mark == 2 && !aloft_) sound::play(sound::Cue::Telephone);          // bad news comes by telephone; it does not ring for every piece
    else if (!aloft_ && !late_) typed();
    notes_.push_back({tick, std::move(text), mark, at}), scroll_ = 0;
}

void Ui::happens(app::Game& g, Happening k, const std::string& text, Spot at, int battalion) {
    // A battalion does not slow the whole war: only for someone who is there. The clock lets go again by itself.
    if (!holds_[k]) {                                           // the clock goes on, but he may want to know who does what about it
        if (late_ || aloft_ || g.paused || time_ - calledAt_ < 20 || (k != AttackBegins && k != ThrownBack && k != ObjectiveTaken && k != NothingToDo)) return;
        calledAt_ = time_, call(g, text, follows(g, battalion), at), g.report("slip: " + text + " / " + wireSays_);
        return;
    }
    if (late_ || g.paused || (holds_[k] == 1 && aloft_)) return;
    if (holds_[k] == 2) g.paused = true;
    else if (!g.pace.hold(3)) return;
    sound::play(sound::Cue::Telegram);
    call(g, text, follows(g, battalion), at);
    g.report("held: " + text);
}

// "three uhlan squadrons, a machine-gun company"
std::string Ui::rollOf(const std::map<std::string, int>& kinds) {
    static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"};
    std::vector<std::pair<int, std::string>> all;
    int rest = 0;
    for (auto& [k, n] : kinds) all.push_back({n, k});
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first > b.first; });
    for (; all.size() > 3; all.pop_back()) rest += all.back().first;
    std::string s;
    for (auto& [n, k] : all) {
        const bool y = k.ends_with("y") && n > 1;               // company, battery
        s += (s.empty() ? "" : ", ") + (n == 1 ? article(k) : (n <= 12 ? w[n] : std::to_string(n)) + (" " + (y ? k.substr(0, k.size() - 1) + "ies" : k + "s")));
    }
    return s + (rest ? " and " + std::string(rest <= 12 ? w[rest] : "more") + (rest == 1 ? " other" : " others") : "");
}

// Once a minute: what has happened that the player would hear of. Of the minute he has just seen, not of the one that is
// worked out and about to be shown.
void Ui::watch(app::Game& g) {
    if (table(g) != battle_) return;                            // another battle has come to the table, and these papers are still the last one's: reset() is about to change them
    const Battle& b = *g.before();
    auto middle = [&](const Battalion& n) {
        Spot at{};
        int k = 0;
        for (int i : n.companies) if (auto& c = b.companies[size_t(i)]; !c.gone()) { double x, y; g.toMap(c, x, y), at.x += x, at.y += y, ++k; }
        if (k) at.x /= k, at.y /= k;
        return at;
    };
    for (; heard_ < b.events.size(); ++heard_) {
        const Event& e = b.events[heard_];
        heardTick_ = e.tick;
        if (e.text == Battle::kByHand) continue;
        late_ = e.tick + 3 < b.tick;                            // read up on afterwards: no call for that
        if (e.company < 0 && e.battalion < 0) {                 // a staff or aircraft of ours; the enemy's are not ours to know
            if (e.side == int(g.player) && e.text == "A bridge is blown") g.report("bridge blown");
            if (e.side == int(g.player)) note(e.tick, e.text + (e.text.find("bombers") != std::string::npos || e.text.find("bridge") != std::string::npos || e.text.ends_with("thickest mass") ? ", " + words_.near(g, e.x, e.y) : ""), 0, {g.scene.x + e.x, g.scene.y + e.y});
            continue;
        }
        if (e.company >= 0) {
            const Company& c = b.companies[size_t(e.company)];
            Spot at{};
            g.toMap(c, at.x, at.y);
            if (own(g, e.company)) {
                std::string text = e.text;                      // whose it is stands above the order of battle
                if (text.starts_with(c.name)) text.replace(0, c.name.size(), Words::bare(g, c));
                const bool laid = text.find("at a bridge") != std::string::npos;
                if (laid) text += ", " + words_.near(g, e.x, e.y);
                if (laid) note(e.tick, text, 0, {g.scene.x + e.x, g.scene.y + e.y});
                else note(e.tick, text, 2, at), happens(g, CompanyBreaks, text, at, c.battalion);
                if (!late_ && text.ends_with(" breaks and runs")) watching_.ran.push_back({e.tick, e.company, at});
            }
            // Of the enemy's only what one can see, and that begins with his name: not what he does at a bridge.
            else if (c.side != g.player && c.seen >= 600 && !late_ && e.text.starts_with(c.name) && e.text.find("at a bridge") == std::string::npos) note(e.tick, "Enemy: " + article(types[c.type].name) + e.text.substr(c.name.size()), 1, at);
            continue;
        }
        const Battalion& n = b.battalions[size_t(e.battalion)];
        if (!ownBattalion(g, e.battalion)) continue;
        const Spot at = middle(n);
        auto has = [&](const char* w) { return e.text.find(w, n.name.size()) != std::string::npos; };
        const bool bad = has("back") || has("off"), good = has("takes");
        std::string text = e.text;                              // "2. Tanks attacks"; with its division where there are several here
        int staffs = 0;
        for (size_t h = 0; h < b.headquarters.size(); ++h) staffs += ownStaff(g, int(h));
        const std::string name = Words::bare(g, n);
        if (text.starts_with(n.name)) text.replace(0, n.name.size(), staffs > 1 && n.hq >= 0 && name != n.name ? name + ", " + b.headquarters[size_t(n.hq)].name.substr(0, b.headquarters[size_t(n.hq)].name.find(" (")) : name);
        note(e.tick, text, bad ? 2 : good ? 1 : 0, at);
        if (has("attacks")) happens(g, AttackBegins, text, at, e.battalion);
        if (bad) happens(g, ThrownBack, text, at, e.battalion);
        if (good) happens(g, ObjectiveTaken, text, at, e.battalion);
    }
    late_ = false;
    known_.resize(b.companies.size(), 0), idle_.resize(b.battalions.size(), 1);
    for (size_t i = 0; i < b.companies.size(); ++i) {           // the first time something is made out for what it is
        const Company& c = b.companies[i];
        if (c.side == g.player || c.seen < 600 || known_[i] || c.gone()) continue;
        known_[i] = 1;
        Spot at;
        g.toMap(c, at.x, at.y);
        auto of = [&](const std::string& n) { for (const char* w : {"Polish ", "German ", "French ", "British ", "Soviet ", "Italian "}) if (n.starts_with(w)) return n.substr(std::string(w).size()); return n; };       // whose army it is, the headline of the day says
        // Several who are made out within ten minutes, and not far from one another, are one line of the diary: "Enemy: five motorised rifle companies and two others, 5.6 km SW of Chojnice".
        std::string text;
        for (Sighted& q : sighted_) if (b.tick - q.tick <= 10 && b.tick >= q.tick && std::hypot(q.at.x - at.x, q.at.y - at.y) < 1800) {
            const auto was = std::find_if(notes_.rbegin(), notes_.rend(), [&](const Note& n) { return n.text == q.text; });
            if (was == notes_.rend()) continue;
            ++q.kinds[of(types[c.type].name)];
            q.text = text = "Enemy: " + rollOf(q.kinds) + ", " + words_.near(q.at.x, q.at.y), was->text = text;
            break;
        }
        if (!text.empty()) continue;
        text = "Enemy: " + of(types[c.type].name) + ", " + words_.near(at.x, at.y);
        std::erase_if(sighted_, [&](const Sighted& q) { return b.tick - q.tick > 10 || b.tick < q.tick; });
        sighted_.push_back({b.tick, at, {{of(types[c.type].name), 1}}, text});
        note(b.tick - 1, text, 3, at), happens(g, EnemySeen, text, at);
    }
    for (size_t i = 0; i < b.battalions.size(); ++i) {          // the last attack is over, and nothing comes after it
        const Battalion& n = b.battalions[i];
        if (!ownBattalion(g, int(i)) || n.plan.empty() || n.task < 0) continue;
        const Task& t = n.plan[size_t(n.task)];
        const bool idle = size_t(n.task) + 1 == n.plan.size() && n.arrives < 0 && t.mission == Mission::Attack && (n.phase == Holding || (n.phase > Attacking && b.tick >= t.end));
        if (idle && !idle_[i]) note(b.tick - 1, Words::bare(g, n) + " has carried out its orders", 0, middle(n)), happens(g, NothingToDo, Words::bare(g, n) + " has carried out its orders", middle(n), int(i));
        idle_[i] = idle;
    }
}

void Ui::update(app::View& v, app::Game& g) {
    photos_.update(v.text);
    unseen_ = frame_ == seenFrame_ ? unseen_ + 1 : 0, seenFrame_ = frame_;
    if (g.books == 1) g.books = 0, worksOpen(g, Production);
    g.typing = (works_.open && works_.drawing && works_.naming) || (lab_.open && draft_.open && draft_.naming) || (seaPage_ && yards_.naming);
    if (std::exchange(g.keepSettings, false)) writeSettings(g);
    if (!g.word.empty()) call(g, std::exchange(g.word, ""), "", {}), sound::play(sound::Cue::Typewriter);
    if (const std::string over = std::exchange(g.unsaid, ""); !over.empty()) { if (wire_ == over) wire_.clear(), wireSays_.clear(); else if (const size_t at = wireSays_.find(over + "."); at != std::string::npos) wireSays_.erase(at, over.size() + 1); }
    time_ = v.time, lookX_ = v.camera.x, lookY_ = v.camera.y, lookDist_ = v.camera.dist;
    if (!g.paused) clockRan_ += v.dt;
    const bool was = aloft_;
    if (!atTable(g, v.camera) || g.formations.empty()) apart_ = false;
    aloft_ = g.war && (apart_ || !atTable(g, v.camera));
    const bool free = inside_ && !busy() && !hot(mx_, my_);
    g.pointX = free ? mx_ : -1, g.pointY = free ? my_ : -1;
    over_ = free ? otherAt(v, g, mx_, my_) : Other{};
    if (menu_ && !g.paused) g.paused = true;
    if (was != aloft_) tool_ = Tool::None, boxing_ = drawing_ = false, grip_ = NoGrip;
    if (!was && aloft_) g.pace.release();                       // what slowed the clock down there is no reason up here
    holdPages(g), propose(g);
    if (g.trace) audit(g);
    warUpdate(g), watchRun(g);
    if (refusedAt_ < 0) refusedAt_ = v.time;
    focus(v, g);
    if (!g.now() && fought_ && g.fights.empty() && g.war && v.camera.dist < 100000) g.lookAt(v.camera.x, v.camera.y, 160000);       // the battle is over: back up to the war
    fought_ = g.now() != nullptr;
    if (!g.now()) { g.pace.ease = 1; return; }
    if (table(g) != battle_ || g.now()->tick < lastTick_) reset(v, g);
    lastTick_ = g.now()->tick;
    fightAway(g), gather(g), land(g), wanted(g);
    // Where nobody fires within a kilometre or so there is nothing to miss: columns go by at the speed he has set, and it falls as the first shots do.
    {
        const Battle& b = *g.before();
        const double near = std::max(1300.0, 1.5 * v.camera.dist);
        const bool busy = aloft_ || std::any_of(b.companies.begin(), b.companies.end(), [&](const Company& c) { return !c.gone() && (c.fired || c.lost > 0 || c.suppression > 120) && std::hypot(g.scene.x + c.x / 10.0 - lookX_, g.scene.y + c.y / 10.0 - lookY_) < near; });
        g.pace.ease = busy ? 1 : 3;
    }
    if (g.front && !aloft_ && g.war && g.war->hour > g.war->start && !briefed_) briefed_ = briefing_ = true, brief_ = -1;       // the first time one comes down to it
    if (notes_.empty() && heard_ < g.before()->events.size()) watch(g);            // it had begun before we were here
    if (extent(g) != extent_ || tableSize_ != g.now()->companies.size()) moved(v, g);
    tableSize_ = g.now()->companies.size(), tableFirst_ = g.now()->companies.empty() ? "" : g.now()->companies[0].name;        // it grows when somebody joins
    known_.resize(tableSize_, 0);
    std::erase_if(g.selected, [&](int i) { return size_t(i) >= tableSize_ || g.before()->companies[size_t(i)].gone(); });
    if (briefing_ && !g.selected.empty() && g.selected != selection_) briefing_ = false;         // read, and on to work
    selection_ = g.selected;
    for (auto& [b, p] : drafts_) if (const auto& c = g.now()->battalions[size_t(b)].companies; !c.empty()) first_[b] = c[0];
    if (int b = openBattalion(g); b != planOf_) {               // another battalion's plan: look at what it is doing
        if (b >= 0) sound::play(sound::Cue::Paper);
        planOf_ = b, task_ = b < 0 ? -1 : std::min(std::max(0, g.now()->battalions[size_t(b)].task), int(plan(g, b).size()) - 1);
        if (b >= 0 && locked(g, b, task_) && task_ + 1 < int(plan(g, b).size())) ++task_;
        if (tool_ >= Tool::PlanAttack) tool_ = Tool::None;
    }
    int t;
    auto under = inside_ && !busy() && !hot(mx_, my_) && !gripAt(v, g, mx_, my_, t) ? unitsAt(v, g, mx_, my_) : std::vector<int>{};
    g.hovered = under.empty() ? -1 : under[0];
    if (g.place == "Mokra") for (auto& c : g.now()->companies)
        if (c.side == g.player && !c.gone() && c.state != State::Routed && c.x / 10 > scenario::railAt(*g.now(), c.y / 10) + 120) crossed_ = true;
    if (!dayShown_ && g.minutes() >= g.begins + scenario::kEnd) {
        dayShown_ = true, result_ = {}, scenario::finish(*g.now(), result_);
        if (aloft_) wireSays_.clear(), wire_ = "The day at Mokra is over", wiredAt_ = time_, wireTick_ = g.now()->tick, wireOpens_ = DayReport, sound::play(sound::Cue::Telephone);     // the war goes on
        else day_ = true, g.paused = true, sound::play(sound::Cue::Paper);
    }
    g.stopAt = dayShown_ || aloft_ ? 0 : g.begins + scenario::kEnd;
}

// ---- Mouse and keys -----------------------------------------------------------------------------------------------
bool Ui::event(const SDL_Event& e, app::View& v, app::Game& g) {
    view_ = &v;
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN || e.type == SDL_EVENT_KEY_DOWN) inputAt_ = time_;
    if (stayHand(g, e)) return true;
    SDL_Window* w = SDL_GetWindowFromEvent(&e);
    float k = w ? SDL_GetWindowPixelDensity(w) : 1;
    switch (e.type) {
    case SDL_EVENT_WINDOW_MOUSE_LEAVE: inside_ = false; return false;
    case SDL_EVENT_QUIT: return !leave(g);                      // the window is closed: as with Leave on the menu
    case SDL_EVENT_MOUSE_MOTION: {
        mx_ = e.motion.x * k, my_ = e.motion.y * k, inside_ = true;
        if (std::hypot(mx_ - pressX_, my_ - pressY_) > 5 * v.scale) moved_ = true;
        if (rightDown_) return !moved_;                         // the map follows once the hand has really moved
        Spot at;
        if (grip_ && moved_ && v.pick(mx_, my_, at.x, at.y)) aloft_ ? warDrag(g, at) : drag(g, at);
        if (seaDraws_) { if (v.pick(mx_, my_, at.x, at.y)) seaOn(at, std::max(1500.0, 3 * v.camera.dist * Camera::pixel(v.h))); return true; }
        if (drawing_ && v.pick(mx_, my_, at.x, at.y)) { if (aloft_ && (tool_ == Tool::WarAttack || tool_ == Tool::WarLine || tool_ == Tool::WarFront)) paintOn(v, g, at); else to_ = at; }
        return drawing_ || (mine_ && (e.motion.state & SDL_BUTTON_LMASK) != 0);
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN: return mine_ = down(e.button.x * k, e.button.y * k, e.button.button, v, g);
    case SDL_EVENT_MOUSE_BUTTON_UP: return up(e.button.x * k, e.button.y * k, e.button.button, e.button.clicks, v, g);
    case SDL_EVENT_MOUSE_WHEEL:
        if (auto* h = hot(e.wheel.mouse_x * k, e.wheel.mouse_y * k)) {
            if (auto f = h->wheel) f(e.wheel.y > 0 ? 1 : -1);
            return true;
        }
        return modal();
    // Shift and Ctrl as they were at this event; SDL_GetModState() is already past everything still in the queue.
    case SDL_EVENT_KEY_UP:
        mod_ = e.key.mod;
        if (e.key.key == SDLK_X) aimKey_ = false;
        if (int(e.key.key) == tapped_ && e.key.timestamp - tappedAt_ < 250000000ull && tapped(g)) return true;
        return false;
    case SDL_EVENT_KEY_DOWN:
        mod_ = e.key.mod;
        if (e.key.key == SDLK_X && !aloft_) { aimKey_ = true; return true; }         // aim.cpp: who fires at whom
        if (!e.key.repeat) tapped_ = int(e.key.key), tappedAt_ = e.key.timestamp;
        return !e.key.repeat && key(int(e.key.scancode), int(e.key.key), v, g);
    default: return false;
    }
}

bool Ui::tapped(app::Game& g) {
    if (!aloft_ && g.now()) return false;                         // down at a battle they tilt the picture and nothing else
    if (!g.front || !g.war || !begun_ || g.typing || (modal() && !works_.open) || (mod_ & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT))) return false;
    if (tapped_ != SDLK_R && tapped_ != SDLK_F) return false;
    worksOpen(g, tapped_ == SDLK_R ? Recruitment : Supplies);
    return true;
}
bool Ui::down(float x, float y, int button, app::View& v, app::Game& g) {
    mx_ = x, my_ = y, inside_ = true;
    if (button != SDL_BUTTON_LEFT && button != SDL_BUTTON_RIGHT) return false;
    pressX_ = x, pressY_ = y, moved_ = false, onPaper_ = false;
    if (auto* h = hot(x, y)) {
        onPaper_ = true;
        pressed_ = h->r, pressedAt_ = time_;
        if (auto f = h->click; f && button == SDL_BUTTON_LEFT) f();         // a copy: what it does may redraw the papers
        return true;
    }
    if (modal()) return true;
    if (aloft_) return warDown(x, y, button, v, g);
    if (!g.now()) return false;
    if (button == SDL_BUTTON_RIGHT) return rightDown_ = true;
    Spot at;
    bool land = v.pick(x, y, at.x, at.y);
    if (tool_ == Tool::Move || tool_ == Tool::Attack) {
        auto under = unitsAt(v, g, x, y);
        if (tool_ == Tool::Attack && !under.empty() && g.now()->companies[size_t(under[0])].side != g.player) strikeAt(g, able(g), under[0]);
        else if (land) tool_ == Tool::Move ? sendTo(g, at) : command(g, Order::Assault, at);
        tool_ = Tool::None, onPaper_ = true;
        return true;
    }
    if (tool_ >= Tool::PlanAttack) {
        if (land) drawing_ = true, from_ = to_ = at;
        return true;
    }
    int t = -1;
    if (Grip k = gripAt(v, g, x, y, t)) { grip_ = k, (k == Fire ? fire_ : task_) = t; return true; }
    return boxing_ = true;
}

bool Ui::up(float x, float y, int button, int clicks, app::View& v, app::Game& g) {
    mx_ = x, my_ = y;
    if (aloft_) return warUp(x, y, button, clicks, v, g);
    if (button == SDL_BUTTON_RIGHT) {
        if (!rightDown_) return onPaper_;
        rightDown_ = false;
        if (moved_) return true;
        if (tool_ != Tool::None) { tool_ = Tool::None; return true; }
        if (bridgeOrder(g, x, y)) return true;
        if (able(g).empty()) { refusal_ = g.selected.empty() ? "Choose somebody first: a click on a company, or a box round several" : "They can take no order now", refusedAt_ = -1; return true; }
        Spot at;
        auto under = unitsAt(v, g, x, y);
        int on = under.empty() ? -1 : under[0];
        bool enemy = on >= 0 && g.now()->companies[size_t(on)].side != g.player;
        if (enemy) { strikeAt(g, able(g), on); return true; }
        if (!v.pick(x, y, at.x, at.y)) return true;
        mod_ & SDL_KMOD_CTRL ? command(g, Order::Assault, at) : sendTo(g, at);
        return true;
    }
    if (button != SDL_BUTTON_LEFT) return false;
    if (grip_) { grip_ = NoGrip; return true; }
    if (drawing_) {
        drawing_ = false;
        if (tool_ == Tool::SendIn || tool_ == Tool::GunsOn || tool_ == Tool::SmokeOn || tool_ == Tool::DiveOn) {       // from the strip at the foot of the battle
            const Tool t = std::exchange(tool_, Tool::None);
            auto tx = int32_t(to_.x - g.scene.x), ty = int32_t(to_.y - g.scene.y);
            if (t == Tool::GunsOn || t == Tool::DiveOn) allowed(g, tx, ty);           // too near to ours: the nearest place that is not, which the ring has shown
            if (!(t == Tool::GunsOn ? gunsOn(g, tx, ty) : t == Tool::SmokeOn ? smokeOn(g, tx, ty) : t == Tool::DiveOn ? diveOn(g, tx, ty) : (sendReserve(g, tx, ty), true))) tool_ = t;       // it cannot be done there: he points again
            stay();
            return true;
        }
        if (tool_ >= Tool::Shells) { addFire(g, to_, tool_ == Tool::Smoke), tool_ = Tool::None; return true; }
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
    if (!moved_ && bridgeOpen(x, y)) return true;
    if (!moved_) {
        auto under = unitsAt(v, g, x, y);
        int on = under.empty() ? -1 : under[0];
        if (on < 0) if (const Other o = otherAt(v, g, x, y); o.stand >= 0 && takeOther(g, o, add)) return true;
        if (on < 0 || !own(g, on)) { if (!add) g.selected.clear(); }
        else if (clicks >= 2) {                                 // all of its kind that the picture shows
            std::vector<int> kind;
            for (size_t i = 0; i < g.now()->companies.size(); ++i) {
                float sx, sy;
                const Spot p = where(g, int(i));
                if (own(g, int(i)) && !g.now()->companies[i].gone() && types[g.now()->companies[i].type].branch == types[g.now()->companies[size_t(on)].type].branch && v.project(p.x, p.y, v.terrain.groundAt(p.x, p.y), sx, sy) && sx > 0 && sy > 0 && sx < v.w && sy < v.h) kind.push_back(int(i));
            }
            if (add) for (int i : g.selected) if (std::find(kind.begin(), kind.end(), i) == kind.end()) kind.push_back(i);
            select(g, kind, false);
        } else select(g, under, add);
        stay();
        return true;
    }
    Rect r{std::min(x, pressX_), std::min(y, pressY_), std::max(x, pressX_), std::max(y, pressY_)};
    std::vector<int> in;
    for (size_t i = 0; i < g.now()->companies.size(); ++i) {
        if (!own(g, int(i))) continue;
        Spot p = where(g, int(i));
        float sx, sy;
        bool shown = v.project(p.x, p.y, v.terrain.groundAt(p.x, p.y), sx, sy);
        for (auto& m : g.marks) if (m.company == int(i)) sx = (m.x0 + m.x1) / 2, sy = (m.y0 + m.y1) / 2;        // where the eye sees it
        if (shown && r.has(sx, sy)) in.push_back(int(i));
    }
    if (add) std::erase_if(in, [&](int i) { return std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end(); });
    select(g, in, add);
    if (!g.selected.empty()) stay();
    return true;
}

bool Ui::key(int code, int k, app::View& v, app::Game& g) {
    const auto mod = mod_;
    if (menu_) return menuKey(k, g);
    if (storyKey(g, k)) return true;
    if (seat_.open) {                                           // the peace table: Escape puts away what lies on top, then the page, and a slip leads back to it
        if (k == SDLK_ESCAPE) {
            if (seat_.land >= 0) seat_.land = -1; else if (seat_.who >= 0) seat_.who = -1; else if (seat_.sure) seat_.sure = false;
            else seat_.aside = true, seat_.open = false, g.lands.clear(), call(g, "The delegates are waiting.", "Back to the table", {}, TablePage);
        }
        return k != SDLK_F11;
    }
    if (open_.starts_with("opening:")) {                         // the first page: Enter begins, and closes the long text as Escape does
        if (about_ && (k == SDLK_ESCAPE || k == SDLK_RETURN || k == SDLK_KP_ENTER)) about_ = false, readTop_ = 0;
        else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) firstAway(g, open_);
        return k != SDLK_F11;
    }
    if (!open_.empty() || attack_ > 0) {
        if (k == SDLK_ESCAPE) {
            const bool slip = std::exchange(attack_, 0) > 0;
            const auto q = std::find_if(g.papers.begin(), g.papers.end(), [&](auto& k) { return k.id == open_; });
            if (q != g.papers.end() && !q->state) open_.clear(), paperDone(g);       // the others can wait in the tray; war cannot, but he may save, or leave
            else if (!slip) openMenu();
        }
        return k != SDLK_F11;
    }
    if ((morning_ || end_) && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_SPACE)) { if (end_) reviewClose(g); morning_ = false; return true; }
    if (end_) return k != SDLK_F11;                             // nothing goes on under the account: a war that began there would change it
    if (tonight_ && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_SPACE || k == SDLK_F8)) { tonight_ = false; return true; }
    if (k == SDLK_I && !(mod & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT)) && aloft_ && g.war && !modal() && begun_ && (aims_ || aimsLine(g))) { aims_ = !aims_, aimsCame_ = false, sound::play(sound::Cue::Paper); return true; }
    if (k == SDLK_SPACE && aimsCame_) aims_ = aimsCame_ = false;             // and the clock starts as always
    if (lab_.open) return labKey(k, g);
    if (intel_.open) return intelKey(k, g);
    if (k == SDLK_F9 && g.front && g.war && !modal() && begun_) { intelOpen(g); return true; }
    if (k == SDLK_Y && !(mod & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT)) && g.war && !modal() && labFree(g) >= 0) { labOpen(g); return true; }
    if (works_.open && !seaPage_ && worksKey(k)) return true;
    if (k == SDLK_F7 && g.front && g.war && begun_ && (!modal() || works_.open)) { worksOpen(g, Trade); return true; }
    if (seaPage_ && seaTab_ == 4 && yardKey(k)) return true;
    if ((seaPage_ || airPage_) && (k == SDLK_RETURN || k == SDLK_ESCAPE)) { seaPage_ = airPage_ = false, sound::play(sound::Cue::Slide); return true; }
    if (works_.open && (k == SDLK_RETURN || k == SDLK_ESCAPE)) { works_.open = false, sound::play(sound::Cue::Slide); return true; }
    if (works_.open && k != SDLK_E) return k != SDLK_F11 && k != SDLK_SPACE;
    if (pathsOpen_) return pathsKey(g, k);
    if (k == SDLK_F2 && !(mod & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT)) && aloft_ && g.war && !modal() && begun_) { pathsOpen(g); return true; }
    if (personKey(k)) return true;
    if (abroad_.ally && (k == SDLK_RETURN || k == SDLK_ESCAPE)) { abroad_.ally = 0; return true; }
    if (couldOpen_ && k == SDLK_F2) { pathsOpen(g), couldOpen_ = !pathsOpen_; return true; }
    if (couldOpen_ && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_U)) { couldOpen_ = false, g.refused.clear(); return true; }
    if (k == SDLK_U && g.front && g.war && !modal() && begun_) { couldOpen_ = true, couldDay_ = -1, couldAt_ = couldTop_ = couldRead_ = 0, couldSaid_.clear(), sound::play(sound::Cue::Paper); return true; }
    if (ordersOpen_ && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_SPACE)) { ordersOpen_ = false; return true; }
    if (k == SDLK_F8 && g.war && !modal() && begun_) { tonight_ = true, sound::play(sound::Cue::Paper); return true; }
    if (day_ && (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_SPACE)) { day_ = false; return true; }
    if (aloft_ && warKey(code, k, v, g)) return true;
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9) {
        int n = code - SDL_SCANCODE_1 + 1;
        if (!(mod & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT))) return n <= 4 && (g.pace.set(n - 1), true);
        if (!g.now() || (mod & SDL_KMOD_CTRL ? g.selected : groups_[n]).empty()) return false;
        if (mod & SDL_KMOD_CTRL) groups_[n] = g.selected;
        else select(g, groups_[n], false);
        return true;
    }
    if (mod & SDL_KMOD_CTRL) return false;
    if (k == SDLK_K) { lock_(g); return true; }
    if (k == SDLK_HOME && !aloft_ && g.war) return toFront(g);
    if (k == SDLK_G) return goToCall(v, g);
    if (k == SDLK_Z) return goBack(g);
    if (k == SDLK_N) { runOn(g); return true; }
    if (k == SDLK_PLUS || k == SDLK_EQUALS || k == SDLK_KP_PLUS) { speed(g, 1); return true; }
    if (k == SDLK_MINUS || k == SDLK_KP_MINUS) { speed(g, -1); return true; }
    if (!g.now() || aloft_) return false;
    const bool have = !able(g).empty();
    switch (k) {
    case SDLK_ESCAPE:
        if (tool_ != Tool::None || drawing_) tool_ = Tool::None, drawing_ = false;
        else if (briefing_) briefing_ = false;
        else if (int b = openBattalion(g); b >= 0 && drafts_.count(b)) drafts_.erase(b);
        else if (!g.selected.empty()) g.selected.clear();
        else openMenu();
        return true;
    // Keys that find nothing to do are left for the others.
    case SDLK_M: if (have) tool_ = Tool::Move; return have;
    case SDLK_T: if (have) tool_ = Tool::Attack; return have;
    case SDLK_H: halt(g); return have;
    case SDLK_B: fallBack(g); return have;
    case SDLK_L: release(g); return !g.selected.empty();
    case SDLK_O: plans_ = (plans_ + 1) % 3; return true;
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

void Ui::under(app::View& v, app::Game& g) {
    if (fronts() || !begun_ || menu_ || g.stage.on) return;
    taken_.clear();
    Paint p(v);
    view_ = &v, lookScale_ = p.s;
    if (aloft_) {
        for (auto& k : g.counters) taken_.push_back({k.x0, k.y0, k.x1, k.y1});
        drawAir(p, g), drawOceans(p, g), drawFleets(p, g), drawSea(p, g), drawLandings(p, g), drawWar(p, g), drawRecord(p, g);
        return;
    }
    if (!g.now()) return;
    for (auto& m : g.marks) if (taken_.empty() || taken_.back().x0 != m.x0 || taken_.back().y0 != m.y0) taken_.push_back({m.x0, m.y0, m.x1, m.y1});
    if (plans_ != 2) drawPlans(p, g), drawFires(p, g), drawStrikes(p, g), drawProposal(p, g), drawGoals(p, g);
    drawFire(p, g), drawOrders(p, g), drawMoments(p, g);
}
void Ui::overlay(app::View& v, app::Game& g) {
    Paint p(v);
    view_ = &v;
    ++frame_;
    under_ = 0;                                                 // weeksSlip() says how far down the other slips begin; at a battle there is no such strip
    hots_.clear();
    if (g.trace) g.said.clear(), Paint::said = &g.said;
    Paint::today = int(g.minutes()) / 1440;
    if (!fronts() && begun_ && !g.stage.on && !menu_) scaleBar(p);
    layout(v, g);
    g.veiled = fronts() || !begun_ || menu_ || g.stage.on || seat_.open, g.hushed = (menu_ && menu_ != Starts) || seat_.open;
    if (menu_ != Starts && g.bordersOf >= 0) g.bordersOf = -1, g.lands.clear(), g.realms.clear();        // the map of the choice is put away
    if (!begun_ || fronts()) {                                  // the front page: only the map behind it
        menu_ == Starts ? choosePage(p, g) : menuSheet(p, g), leaving(p);
        if (g.trace) publish(v, g);
        return;
    }
    if (menu_) {                                                // a war that is stopped: his papers are put away, the map stays
        menuSheet(p, g), leaving(p);
        if (g.trace) publish(v, g);
        return;
    }
    if (g.war && open_.starts_with("opening:")) {              // the first page of a war: the land behind it, and nothing else yet
        paperSheet(p, g), leaving(p);
        if (g.trace) publish(v, g);
        return;
    }
    if (aloft_) {
        warOverlay(p, g), lessonSlip(p, g), leadSlip(p, g), leaving(p);
        if (g.trace) publish(v, g);
        return;
    }
    drawOthers(p, g);
    if (g.now()) drawBridges(p, g), drawGrips(p, g), drawPointing(p, g), drawSelection(p, g);
    clockSheet(p, g), traySheet(p, g), hudBar(p, g), hudViews(p, g);
    if (g.now()) {
        pointed_ = g.hovered >= 0 && own(g, g.hovered) ? g.now()->companies[size_t(g.hovered)].battalion : -1;
        fightStrip(p, g), bridgeSlip(p, g), telegram(p, g);     // a slip he opens himself lies over the strip
        if (papers_) {
            forceSheet(p, g), diarySheet(p, g);
            if (briefing_) briefSheet(p, g);
            else if (proposing(g) >= 0) staffSheet(p, g);
            if (!g.selected.empty()) unitSheet(p, g);
            if (artillery(g)) fireSheet(p, g);
            else if (openBattalion(g) >= 0) planSheet(p, g);
        }
        lessonSlip(p, g), leadSlip(p, g), tag(p, g);
        modals(p, g);
    }
    leaving(p);
    if (g.trace) publish(v, g);
}

void Ui::publish(app::View& v, app::Game& g) {
    g.targets.clear(), g.targets.insert(g.targets.end(), g.links.begin(), g.links.end());
    auto put = [&](std::string name, float x, float y) {
        for (char& c : name) if (c == ' ') c = '_';
        g.targets.push_back({std::move(name), x, y});
    };
    g.targets.push_back({"clock:now", float(g.minutes() - g.begins), 0});
    for (auto& h : hots_) if (!h.name.empty()) put(h.name, (h.r.x0 + h.r.x1) / 2, (h.r.y0 + h.r.y1) / 2);
    int foes = 0;
    for (auto& k : g.counters) {
        const float x = (k.x0 + k.x1) / 2, y = (k.y0 + k.y1) / 2;
        if (!aloft_ || x < 0 || y < 0 || x > v.w || y > v.h || hot(x, y)) continue;
        if (k.key >= app::Game::kStaffKey) put("staff:" + g.war->hqs[size_t(k.key - app::Game::kStaffKey)].name, x, y);
        else for (int i : k.units) if (g.war->friends(g.nation, g.war->units[size_t(i)].nation)) put("division:" + g.war->units[size_t(i)].name, x, y); else put(say("foe:%d", ++foes), x, y);
    }
    if (aloft_ && g.war) for (auto& k : posts_) if (const float x = (k.r.x0 + k.r.x1) / 2, y = (k.r.y0 + k.r.y1) / 2; !hot(x, y)) put("post:" + g.war->units[size_t(k.unit)].name, x, y);
    if (aloft_ && g.war) for (auto& k : g.seaCounters) if (const float x = (k.x0 + k.x1) / 2, y = (k.y0 + k.y1) / 2; !hot(x, y)) put("sea:" + g.war->sea.squadrons[size_t(k.squadron)].name, x, y);
    for (auto& o : g.others) if (const app::Stand* s = stand(g, o.stand); s && s->before && size_t(o.mark.company) < s->before->companies.size()) {
        const float x = (o.mark.x0 + o.mark.x1) / 2, y = (o.mark.y0 + o.mark.y1) / 2;
        if (x > 16 && y > 16 && x < v.w - 16 && y < v.h - 16 && !hot(x, y)) put("other:" + s->before->companies[size_t(o.mark.company)].name, x, y);
    }
    Paint p(v);
    if (aloft_) for (auto& k : g.war->ground->cities) if (k.people >= 100)
        if (Pixel q = p.at({g.war->ground->mapX(k.cell), g.war->ground->mapY(k.cell)}); q.ok && q.x > 0 && q.y > 0 && q.x < v.w && q.y < v.h && !hot(q.x, q.y)) put("city:" + k.name, q.x, q.y);
    if (aloft_) for (size_t i = 0; i < clashes_.size(); ++i) if (Pixel q = p.at(spot(g, clashes_[i].cell)); q.ok && q.x > 0 && q.y > 0 && q.x < v.w && q.y < v.h && !hot(q.x, q.y)) put(say("fight:%zu", i + 1), q.x, q.y);
    if (const int h = aloft_ ? openHq(g) : -1; h >= 0) {
        const Directive d = directive(g, h);
        auto grip = [&](const char* name, Spot s) { if (Pixel q = p.at(s); q.ok && q.x > 0 && q.y > 0 && q.x < v.w && q.y < v.h && !hot(q.x, q.y)) put(name, q.x, q.y); };
        if (d.objective >= 0) grip("grip:objective", spot(g, d.objective)), d.axis.empty() ? void() : grip("grip:via", spot(g, d.axis[0]));
        if (d.line.size() > 1) grip("grip:line", spot(g, d.line.front()));
        if (course_ >= 0) for (size_t i = 0; i < courseCopy_.arrows.size(); ++i) if (courseCopy_.arrows[i].to >= 0) grip(say("grip:arrow%zu", i + 1).c_str(), spot(g, courseCopy_.arrows[i].to));
    }
    if (!g.now() || aloft_) return;
    auto free = [&](float x, float y) { return x > 0 && y > 0 && x < v.w && y < v.h && !hot(x, y); };
    for (size_t i = 0; i < g.now()->companies.size(); ++i) {
        const Company& c = g.now()->companies[i];
        if (!visible(g, c)) continue;
        Pixel q = p.at(where(g, int(i)));
        for (auto& m : g.marks) if (m.company == int(i)) q = {(m.x0 + m.x1) / 2, (m.y0 + m.y1) / 2, true};
        if (q.ok && free(q.x, q.y)) put("unit:" + c.name, q.x, q.y);
    }
    for (auto& k : words_.places) if (Pixel q = p.at({k.x, k.y}); q.ok && free(q.x, q.y)) put("place:" + k.name, q.x, q.y);
    for (auto& k : spans_) if (const float x = (k.r.x0 + k.r.x1) / 2, y = (k.r.y0 + k.r.y1) / 2; free(x, y) && k.bridge < g.now()->bridges.size()) {
        put(say("span:%zu", k.bridge), x, y);
        put("span:" + words_.near(g, g.now()->bridges[k.bridge].x, g.now()->bridges[k.bridge].y), x, y);
    }
    const auto fires = guns(g);
    if (artillery(g) && fire_ >= 0 && fire_ < int(fires.size()))
        if (Pixel q = p.at({g.scene.x + fires[size_t(fire_)].x, g.scene.y + fires[size_t(fire_)].y}); q.ok && free(q.x, q.y)) put("grip:fire", q.x, q.y);
    const int b = openBattalion(g);
    const Plan l = b >= 0 && !artillery(g) ? plan(g, b) : Plan{};
    if (task_ >= 0 && task_ < int(l.size()) && !locked(g, b, task_)) {
        const Line& t = l[size_t(task_)];
        const double dx = t.x - t.fromX, dy = t.y - t.fromY, n = std::hypot(dx, dy) + 1e-6;
        auto grip = [&](const char* name, double x, double y) { if (Pixel q = p.at({g.scene.x + x, g.scene.y + y}); q.ok && free(q.x, q.y)) put(name, q.x, q.y); };
        grip("grip:objective", t.x, t.y);
        if (t.cued && t.cue.when == Cue::Enemy) grip("grip:watch", t.cue.x, t.cue.y);
        if (t.mission == Mission::Attack) grip("grip:start", t.fromX, t.fromY), grip("grip:width", t.fromX + dy / n * t.width / 2, t.fromY - dx / n * t.width / 2);
    }
}
}  // namespace ui
