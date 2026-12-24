// What is drawn on the map itself: plans in blue pencil, orders, and what is selected.
#include "formation.hpp"
#include "ui.hpp"
#include <set>

namespace ui {
using namespace sim;

// A few words on the map, at the first of these places that is free of counters and other words.
void Ui::label(Paint& p, std::initializer_list<Pixel> places, const std::string& w, uint32_t ink, bool always) {
    const float s = p.s, wide = p.t.width(w, {13 * s, 0, 0, 0, Text::Typewriter});
    const Pixel* at = nullptr;
    Rect box{};
    for (const Pixel& q : places) {
        if (!q.ok) continue;
        const Rect r{q.x - wide / 2 - 3 * s, q.y - 12 * s, q.x + wide / 2 + 3 * s, q.y + 5 * s};
        bool free = true;
        for (auto& k : taken_) free &= !(r.x0 < k.x1 && k.x0 < r.x1 && r.y0 < k.y1 && k.y0 < r.y1);
        if (free || (always && !at)) at = &q, box = r;
        if (free) break;
    }
    if (!at) return;
    taken_.push_back(box);
    p.type(at->x, at->y, w, 13, ink, Centre, kHalo);
}

void Ui::drawTask(Paint& p, app::Game& g, int b, const Plan& l, int index, int weight) {
    const Battalion& n = g.now()->battalions[size_t(b)];
    const Line& t = l[size_t(index)];
    const bool open = openBattalion(g) == b, chosen = weight == 2, begun = !t.cued && index == n.task && !drafts_.count(b) && !proposal_;
    const float s = p.s, a = chosen ? 1.0f : weight ? 0.8f : 0.42f;
    const uint32_t ink = alpha(kBlue, a);
    Text::Pen pen{ink, alpha(kHalo, chosen ? 0.75f : weight ? 0.5f : 0.22f), 1.6f * s, 0, true};
    if (!begun) pen.dash = 15 * s;                              // not yet begun, or not yet approved
    const Spot o{g.scene.x + t.x, g.scene.y + t.y}, f{g.scene.x + t.fromX, g.scene.y + t.fromY};
    const std::string who = open ? "" : shortName(Words::bare(g, n)) + "  ";
    const double mpp = p.metresPerPixel();
    std::string when = clock(t.start);
    if (t.cued) when = t.cue.when == Cue::Enemy ? "if they come" : (t.cue.when == Cue::Taken ? "after " : "if stopped: ") + (t.cue.battalion >= 0 ? shortName(Words::bare(g, g.now()->battalions[size_t(t.cue.battalion)])) : "");
    if (t.mission == Mission::Attack) {
        double dx = o.x - f.x, dy = o.y - f.y, len = std::hypot(dx, dy) + 1e-6;
        dx /= len, dy /= len;
        const Spot right{f.x + dy * t.width / 2, f.y - dx * t.width / 2}, left{f.x - dy * t.width / 2, f.y + dx * t.width / 2};
        const double r = std::min(t.width * 0.28, len * 0.4);   // the objective, a lens across the front
        // The arrow ends on the near side of the objective; it swells towards the point.
        p.arrow(p.path({{f.x + dx * 40, f.y + dy * 40}, {o.x - dx * r, o.y - dy * r}}), (chosen ? 3 : 2) * s, (chosen ? 7 : weight ? 5 : 3.5f) * s, (chosen ? 20 : weight ? 15 : 11) * s, pen);
        if (!weight) return;
        Text::Pen solid = pen;
        solid.dash = 0;
        const float w = (chosen ? 3.2f : 2.2f) * s;
        p.stroke(p.path({left, right}), w, w, solid);
        for (Spot e : {left, right}) p.stroke(p.path({e, {e.x - dx * t.width * 0.08, e.y - dy * t.width * 0.08}}), 2.4f * s, 2.4f * s, solid);
        p.stroke(p.ring(o, t.width * 0.42, r, std::atan2(dy, dx) + 1.5707963), 2.0f * s, 2.0f * s, solid);
        const double off = std::max(200.0, 30 * s * mpp), wide = t.width / 2 + 18 * s * mpp;
        if (mpp < 45 || open)
            label(p, {p.at({f.x - dx * off, f.y - dy * off}), p.at({f.x - dy * wide, f.y + dx * wide}), p.at({f.x + dy * wide, f.y - dx * wide}), p.at({f.x - dx * off * 2, f.y - dy * off * 2})}, who + when, kBlue, open);
        if (chosen && !t.cued) label(p, {p.at({o.x + dx * (r + off * 0.9), o.y + dy * (r + off * 0.9)})}, clock(t.end), kBlue, true);
    } else {
        if (!open && t.mission != Mission::Hold) return;
        const double fx = n.faceX / 1000.0, fy = n.faceY / 1000.0;
        if (t.mission == Mission::Hold) {                       // a line with teeth towards the enemy
            const Spot e0{o.x - fy * t.width / 2, o.y + fx * t.width / 2}, e1{o.x + fy * t.width / 2, o.y - fx * t.width / 2};
            const float w = weight ? 3 * s : 2 * s;
            p.stroke(p.path({e0, e1}), w, w, pen);
            Text::Pen tooth = pen;
            tooth.dash = 0;
            const int k = std::max(3, t.width / 180);
            for (int i = 0; weight && i <= k; ++i) {
                Spot e{e0.x + (e1.x - e0.x) * i / k, e0.y + (e1.y - e0.y) * i / k};
                p.stroke({p.at(e), p.at({e.x + fx * 90, e.y + fy * 90})}, 2.2f * s, 2.2f * s, tooth);
            }
        } else p.stroke(p.ring(o, t.width * 0.5, t.width * 0.3, std::atan2(fy, fx) + 1.5707963), 2.4f * s, 2.4f * s, pen);
        if (weight && mpp < 45 && !begun) label(p, {p.at({o.x - fx * 260, o.y - fy * 260}), p.at({o.x + fx * 300, o.y + fy * 300})}, who + when, kBlue, open);
    }
    if (chosen && t.cued && t.cue.when == Cue::Enemy)           // where the enemy must show himself
        p.stroke(p.ring({g.scene.x + t.cue.x, g.scene.y + t.cue.y}, t.cue.reach, t.cue.reach), 2.4f * s, 2.4f * s, {kRed, alpha(kHalo, 0.7f), 1.6f * s, 10 * s, true});
}

void Ui::drawPlans(Paint& p, app::Game& g) {
    const int open = openBattalion(g);
    auto& all = g.now()->battalions;
    for (int b = 0; b < int(all.size()); ++b) {                 // the others: only what they are at, or what comes next
        if (!ownBattalion(g, int(b)) || b == open) continue;
        bool led = false;                                       // nobody follows the plan of a battalion under direct orders
        for (int i : all[size_t(b)].companies) led |= !g.now()->companies[size_t(i)].gone() && !g.now()->companies[size_t(i)].held;
        if (!led || (p.v.camera.dist < 1700 && plans_ != 1 && b != pointed_)) continue;       // down among the men a battalion's arrow is a line across the picture that says nothing
        const Plan l = plan(g, b);
        int i = std::max(0, all[size_t(b)].task);
        while (i < int(l.size()) && locked(g, b, i)) ++i;
        if (i < int(l.size())) drawTask(p, g, b, l, i, plans_ == 1 || b == pointed_);
    }
    if (open >= 0) {
        const Plan l = plan(g, open);
        p.drawn = pencilled(say("bn:%d:%d", open, int(drafts_.count(open))));
        for (int i = 0; i < int(l.size()); ++i) if (!locked(g, open, i) && i != task_) drawTask(p, g, open, l, i, 1);
        if (task_ >= 0 && task_ < int(l.size()) && !locked(g, open, task_)) drawTask(p, g, open, l, task_, 2);
        p.drawn = 1;
    }
    if (tool_ == Tool::PlanAttack && drawing_ && moved_) {
        p.arrow(p.path({from_, to_}), 3 * p.s, 7 * p.s, 20 * p.s, {kBlue, kHalo, 1.6f * p.s, 0, true});
        p.t.disc(p.at(from_).x, p.at(from_).y, 5 * p.s, kPaper, kBlue);
    }
}

// Where shells or smoke are wanted, and when: a cross-hatched circle, or a cloud.
void Ui::drawFires(Paint& p, app::Game& g) {
    const auto l = guns(g);
    const bool open = artillery(g);
    const float s = p.s;
    for (int i = 0; i < int(l.size()); ++i) {
        const FireTask& f = l[size_t(i)];
        const bool chosen = open && i == fire_, on = f.start <= g.now()->tick;
        const uint32_t ink = alpha(on ? kRed : kBlue, open || on ? 1.0f : 0.5f);
        const Text::Pen pen{ink, alpha(kHalo, open ? 0.7f : 0.35f), 1.5f * s, 0, true};
        const Spot at{g.scene.x + f.x, g.scene.y + f.y};
        const double r = 250;                                   // how far shells scatter in src/sim/command.cpp
        const float w = (chosen ? 2.8f : 1.8f) * s;
        if (f.smoke) {
            for (int k = 0; k < 6; ++k) {                       // six puffs around the edge
                const double a = k * 1.0471976;
                p.stroke(p.ring({at.x + std::cos(a) * r * 0.7, at.y + std::sin(a) * r * 0.7}, r * 0.42, r * 0.42), w * 0.8f, w * 0.8f, pen);
            }
        } else {
            p.stroke(p.ring(at, r, r), w, w, pen);
            if (p.v.camera.dist > 1700 || chosen) for (double k : {-0.5, 0.0, 0.5}) {
                const double h = std::sqrt(1 - k * k) * r, c = 0.70710678;
                auto turn = [&](double u, double v) { return Spot{at.x + (u - v) * c, at.y + (u + v) * c}; };
                p.stroke({p.at(turn(-h, k * r)), p.at(turn(h, k * r))}, w * 0.6f, w * 0.6f, pen);
                p.stroke({p.at(turn(k * r, -h)), p.at(turn(k * r, h))}, w * 0.6f, w * 0.6f, pen);
            }
        }
        if (open || on || plans_ == 1) label(p, {p.at({at.x, at.y - r - 26 * s * p.metresPerPixel()}), p.at({at.x, at.y + r + 14 * s * p.metresPerPixel()})}, clock(f.start) + "-" + clock(f.end), on ? kRed : kBlue, open);
    }
}

// Our own dive bombers: a cross in a ring, and the time.
void Ui::drawStrikes(Paint& p, app::Game& g) {
    for (auto& t : g.now()->strikes) {
        if (t.side != g.player || t.tick < g.now()->tick) continue;
        const bool full = artillery(g) || plans_ == 1;
        const uint32_t ink = alpha(kBlue, full ? 1.0f : 0.45f);
        const Spot at{g.scene.x + t.x, g.scene.y + t.y};
        const Text::Pen pen{ink, alpha(kHalo, full ? 0.7f : 0.3f), 1.5f * p.s, 0, true};
        if (p.v.camera.dist < 1700 && !full) { p.stroke(p.ring(at, 300, 300), 1.2f * p.s, 1.2f * p.s, {alpha(kBlue, p.dark > 0.5f ? 0.2f : 0.35f), alpha(kHalo, p.dark > 0.5f ? 0.0f : 0.2f), 1 * p.s, 9 * p.s, false}); continue; }       // down there its cross would lie right through the picture
        p.stroke(p.ring(at, 300, 300), 2 * p.s, 2 * p.s, pen);
        p.stroke({p.at({at.x - 300, at.y}), p.at({at.x + 300, at.y})}, 2 * p.s, 2 * p.s, pen), p.stroke({p.at({at.x, at.y - 300}), p.at({at.x, at.y + 300})}, 2 * p.s, 2 * p.s, pen);
        if (full) label(p, {p.at({at.x, at.y - 300 - 26 * p.s * p.metresPerPixel()})}, clock(t.tick), kBlue, true);
    }
}
void Ui::drawProposal(Paint& p, app::Game& g) {
    const int h = proposing(g);
    if (h < 0) return;
    auto& all = g.now()->headquarters[size_t(h)].options;
    if (option_ < 0 || option_ >= int(all.size())) return;
    proposal_ = true;
    for (auto& [b, t] : all[size_t(option_)].tasks) drawTask(p, g, b, {Line{t}}, 0, 1);
    proposal_ = false;
}

// What can be taken hold of, on top of everything on the map.
void Ui::drawGrips(Paint& p, app::Game& g) {
    const int open = openBattalion(g);
    if (open < 0 || plans_ == 2) return;
    if (artillery(g)) {
        const auto l = guns(g);
        int on = -1;
        const Grip k = busy() ? grip_ : gripAt(p.v, g, mx_, my_, on);
        for (int i = 0; i < int(l.size()); ++i) {
            const Pixel q = p.at({g.scene.x + l[size_t(i)].x, g.scene.y + l[size_t(i)].y});
            if (!q.ok || l[size_t(i)].start <= g.now()->tick) continue;
            const bool hold = k == Fire && (on == i || (grip_ && i == fire_));
            p.t.disc(q.x, q.y, (hold ? 7 : 5) * p.s, i == fire_ ? kBlue : kPaper, i == fire_ ? kPaper : kBlue);
        }
        return;
    }
    const Plan l = plan(g, open);
    if (task_ < 0 || task_ >= int(l.size()) || locked(g, open, task_)) return;
    const Line& t = l[size_t(task_)];
    const Spot o{g.scene.x + t.x, g.scene.y + t.y}, f{g.scene.x + t.fromX, g.scene.y + t.fromY};
    const double dx = o.x - f.x, dy = o.y - f.y, len = std::hypot(dx, dy) + 1e-6;
    int on = -1;
    const Grip k = busy() ? grip_ : gripAt(p.v, g, mx_, my_, on);
    auto pin = [&](Spot at, Grip which, float r, uint32_t c) {
        Pixel q = p.at(at);
        if (!q.ok) return;
        const bool hold = k == which && (on == task_ || grip_);
        p.t.disc(q.x, q.y, (hold ? r + 2 : r) * p.s, hold ? c : kPaper, c);
        p.t.disc(q.x, q.y, (hold ? r : r - 2) * p.s, hold ? kPaper : c, 0);
    };
    pin(o, Objective, 6.5f, kBlue);
    if (t.cued && t.cue.when == Cue::Enemy) pin({g.scene.x + t.cue.x, g.scene.y + t.cue.y}, Watch, 6.5f, kRed);
    if (t.mission == Mission::Attack) pin(f, Start, 6.5f, kBlue), pin({f.x + dy / len * t.width / 2, f.y - dx / len * t.width / 2}, Width, 5, kBlue);
}

// Where companies are going, and where they have been told to go: the way there, a light sign at the end of it, and
// when they set off. An order still on its way is drawn over what the company goes on doing until then.
void Ui::drawOrders(Paint& p, app::Game& g) {
    const float s = p.s;
    const Battle& b = *g.now();
    const bool whole = openBattalion(g) >= 0;
    std::set<int> times;                                        // one mark for all that set off together
    for (int i = 0; i < int(b.companies.size()); ++i) {
        const Company& c = b.companies[size_t(i)];
        const bool chosen = std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end(), told = c.told.at >= 0;
        if (!own(g, i) || c.gone() || (!chosen && !c.held)) continue;
        auto draw = [&](const std::vector<int32_t>& path, Order o, float strength) {
            if (path.empty()) return;
            std::vector<Spot> way{where(g, i)};
            size_t begin = path.size();
            // Meanwhile it has moved on: begin at the square that is nearest now.
            for (size_t k = path.size(), n = 0; k >= 2 && n < 40; k -= 2, ++n) {
                auto far = [&](size_t q) { return std::hypot(g.scene.x + path[q - 2] - way[0].x, g.scene.y + path[q - 1] - way[0].y); };
                if (far(k) < far(begin)) begin = k;
            }
            for (size_t k = begin; k >= 2; k -= 2)              // the squares of the way, thinned out so that it runs smoothly
                if (k == 2 || (begin - k) / 2 % 5 == 4) way.push_back({g.scene.x + path[k - 2], g.scene.y + path[k - 1]});
            const bool attack = o == Order::Assault, back = o == Order::FallBack;
            const Text::Pen pen{alpha(kBlue, strength), alpha(kHalo, strength * 0.85f), 1.4f * s, attack ? 0 : back ? 5 * s : 12 * s, false};
            p.arrow(p.path(way), 1.8f * s, (attack ? 3.0f : 2.0f) * s, (attack ? 13 : 10) * s, pen);
        };
        const bool led = chosen && whole && !c.held;            // the battalion's arrow says it already
        draw(c.path, c.order, told ? 0.35f : led ? 0.30f : chosen ? 0.95f : 0.45f);
        if (told) draw(c.told.path, c.told.order, chosen ? 0.95f : 0.45f);
        if (!chosen || led) continue;
        const bool going = told ? !c.told.path.empty() : !c.path.empty();
        const Pixel q = p.at(told ? Spot{g.scene.x + c.told.x, g.scene.y + c.told.y} : Spot{g.scene.x + c.goalX / 10.0, g.scene.y + c.goalY / 10.0});
        if (going && q.ok) p.unit(q.x, q.y, 15 * s, types[c.type].branch, alpha(kBlue, 0.75f), alpha(kPaper, 0.55f));
        const int at = told ? c.told.at : c.wait > 0 && going ? b.tick + c.wait : 0;
        if (at && times.insert(at).second) label(p, {{q.x, q.y + 24 * s, q.ok}, {q.x + 34 * s, q.y + 5 * s, q.ok}, {q.x, q.y - 14 * s, q.ok}}, clock(at), kBlue, true);
    }
}

void Ui::drawSelection(Paint& p, app::Game& g) {
    const float s = p.s;
    auto circle = [&](int i, uint32_t c, float w) {
        double r = std::max(125.0, 21 * s * p.metresPerPixel());
        p.stroke(p.ring(where(g, i), r, r), w * s, w * s, {c, alpha(kHalo, 0.85f), 1.5f * s, 0, false});
    };
    for (int i : g.selected) if (!marked(g, i)) circle(i, kBlue, 2.4f);         // a counter shows it itself
    // How far machine guns and anti-tank guns that he has chosen reach, and where they would if he sends them to the pointer.
    std::set<int> rings;
    for (int i : g.selected) if (const Company& c = g.now()->companies[size_t(i)]; g.selected.size() <= 6 && !c.gone()) if (const Branch k = types[c.type].branch; k == Branch::MachineGun || k == Branch::AntiTank || k == Branch::AntiAir) {
        int far = 0;
        for (auto& w : types[c.type].group) if (w.weapon >= 0 && !weapons[w.weapon].indirect) far = std::max(far, weapons[w.weapon].range);
        const Spot at = where(g, i);
        if (far < 300 || (k == Branch::MachineGun && !rings.insert(int(at.x / 400) * 100000 + int(at.y / 400)).second)) continue;
        p.stroke(p.ring(at, far, far), 1.3f * s, 1.3f * s, {alpha(kBlue, 0.7f), alpha(kHalo, 0.4f), 1 * s, 7 * s, false});
        if (const Pixel q = p.at({at.x, at.y + far}); q.ok) p.sign(q.x, q.y - 4 * s, say("%d m", far), 11, kBlue, Centre, kHalo);
    }
    if (g.hovered >= 0 && !marked(g, g.hovered) && std::find(g.selected.begin(), g.selected.end(), g.hovered) == g.selected.end())
        circle(g.hovered, g.now()->companies[size_t(g.hovered)].side == g.player ? alpha(kBlue, 0.6f) : alpha(kRed, 0.8f), 1.6f);
    // Where they would go, while an order waits for its place.
    if ((tool_ == Tool::Move || tool_ == Tool::Attack) && inside_ && !hot(mx_, my_)) {
        Spot to;
        auto who = able(g);
        if (!who.empty() && who.size() <= 40 && p.v.pick(mx_, my_, to.x, to.y))
            for (auto& k : formation(*g.now(), who, to.x - g.scene.x, to.y - g.scene.y)) {
                Pixel q = p.at({g.scene.x + k.x, g.scene.y + k.y});
                if (q.ok) p.unit(q.x, q.y, 15 * s, types[g.now()->companies[size_t(k.company)].type].branch, tool_ == Tool::Attack ? kRed : kBlue, alpha(kPaper, 0.6f));
            }
    }
    if (boxing_ && moved_) {
        float x0 = std::min(mx_, pressX_), y0 = std::min(my_, pressY_), x1 = std::max(mx_, pressX_), y1 = std::max(my_, pressY_);
        p.t.box(x0, y0, x1, y1, alpha(kBlue, 0.10f));
        const Text::Pen pen{kBlue, kHalo, 1.2f * s, 9 * s, false};
        p.t.line(x0, y0, x1, y0, 1.6f * s, 1.6f * s, pen), p.t.line(x1, y0, x1, y1, 1.6f * s, 1.6f * s, pen);
        p.t.line(x0, y1, x1, y1, 1.6f * s, 1.6f * s, pen), p.t.line(x0, y0, x0, y1, 1.6f * s, 1.6f * s, pen);
    }
}
}  // namespace ui
