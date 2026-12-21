// What is drawn on the map itself: plans in blue pencil, orders, and what is selected.
#include "formation.hpp"
#include "ui.hpp"
#include <set>

namespace ui {
using namespace sim;

void Ui::drawTask(Paint& p, app::Game& g, int b, int index, bool chosen) {
    const Battalion& n = g.now()->battalions[size_t(b)];
    const Task& t = plan(g, b)[size_t(index)];
    const bool open = openBattalion(g) == b, mine = open && drafts_.count(b), current = index == n.task && !mine;
    const float s = p.s, a = open ? (chosen ? 1.0f : 0.8f) : 0.68f;
    const uint32_t ink = alpha(kBlue, a);
    Text::Pen pen{ink, alpha(kHalo, open ? 0.75f : 0.45f), 1.6f * s, 0, true};
    if (!current) pen.dash = 15 * s;                            // not yet begun, or not yet approved
    const Spot o{g.scene.x + t.x, g.scene.y + t.y}, f{g.scene.x + t.fromX, g.scene.y + t.fromY};
    const std::string who = open ? "" : shortName(n.name) + "  ";
    auto label = [&](Pixel q, const std::string& w, bool always) {
        if (!q.ok) return;
        const float size = 13, wide = p.t.width(w, {size * s, 0, 0, 0, Text::Typewriter});
        Rect r{q.x - wide / 2 - 3 * s, q.y - 12 * s, q.x + wide / 2 + 3 * s, q.y + 5 * s};
        for (auto& k : taken_) if (!always && r.x0 < k.x1 && k.x0 < r.x1 && r.y0 < k.y1 && k.y0 < r.y1) return;
        taken_.push_back(r);
        p.type(q.x, q.y, w, size, alpha(kBlue, std::max(a, 0.9f)), Centre, kHalo);
    };
    if (t.mission == Mission::Attack) {
        double dx = o.x - f.x, dy = o.y - f.y, l = std::hypot(dx, dy) + 1e-6;
        dx /= l, dy /= l;
        const Spot right{f.x + dy * t.width / 2, f.y - dx * t.width / 2}, left{f.x - dy * t.width / 2, f.y + dx * t.width / 2};
        Text::Pen solid = pen;
        solid.dash = 0;
        p.stroke(p.path({left, right}), (chosen ? 3.2f : 2.2f) * s, (chosen ? 3.2f : 2.2f) * s, solid);
        for (Spot e : {left, right}) p.stroke(p.path({e, {e.x - dx * t.width * 0.08, e.y - dy * t.width * 0.08}}), 2.4f * s, 2.4f * s, solid);
        const double r = std::min(t.width * 0.28, l * 0.4);     // the objective, a lens across the front
        const double angle = std::atan2(dy, dx) + 1.5707963;
        p.stroke(p.ring(o, t.width * 0.42, r, angle), 2.0f * s, 2.0f * s, solid);
        // The arrow ends on the near side of the objective; it swells towards the point.
        p.arrow(p.path({{f.x + dx * 40, f.y + dy * 40}, {o.x - dx * r, o.y - dy * r}}), (chosen ? 3 : 2) * s, (chosen ? 7 : 4.5f) * s, (chosen ? 20 : 14) * s, pen);
        if (p.metresPerPixel() < 45 || open) {
            const double off = std::max(200.0, 30 * s * p.metresPerPixel());
            Pixel q = p.at({f.x - dx * off, f.y - dy * off});
            label(q, who + clock(t.start), open);
            if (open && chosen) label(p.at({o.x + dx * (r + off * 0.9), o.y + dy * (r + off * 0.9)}), clock(t.end), true);
        }
    } else {
        if (!open && t.mission != Mission::Hold) return;
        double fx = n.faceX / 1000.0, fy = n.faceY / 1000.0;
        if (t.mission == Mission::Hold) {                       // a line with teeth towards the enemy
            const Spot l{o.x - fy * t.width / 2, o.y + fx * t.width / 2}, r{o.x + fy * t.width / 2, o.y - fx * t.width / 2};
            p.stroke(p.path({l, r}), 3 * s, 3 * s, pen);
            const int k = std::max(3, t.width / 180);
            Text::Pen tooth = pen;
            tooth.dash = 0;
            for (int i = 0; i <= k; ++i) {
                Spot e{l.x + (r.x - l.x) * i / k, l.y + (r.y - l.y) * i / k};
                p.stroke({p.at(e), p.at({e.x + fx * 90, e.y + fy * 90})}, 2.2f * s, 2.2f * s, tooth);
            }
        } else p.stroke(p.ring(o, t.width * 0.5, t.width * 0.3, std::atan2(fy, fx) + 1.5707963), 2.4f * s, 2.4f * s, pen);
        if (p.metresPerPixel() < 45 && (index > n.task || mine)) label(p.at({o.x - fx * 260, o.y - fy * 260}), who + clock(t.start), open);
    }
}

void Ui::drawPlans(Paint& p, app::Game& g) {
    const int open = openBattalion(g);
    auto& all = g.now()->battalions;
    for (int pass = 0; pass < 2; ++pass)
        for (int b = 0; b < int(all.size()); ++b) {
            if (all[size_t(b)].side != g.player || (b == open) != (pass == 1)) continue;
            bool led = false;                                   // nobody follows the plan of a battalion under direct orders
            for (int i : all[size_t(b)].companies) led |= !g.now()->companies[size_t(i)].gone() && !g.now()->companies[size_t(i)].held;
            if (!led && !pass) continue;
            auto& l = plan(g, b);
            if (pass) for (int i = 0; i < int(l.size()); ++i) { if (!locked(g, b, i) && i != task_) drawTask(p, g, b, i, false); }
            else {                                              // others: only what they are at, or what comes next
                int i = std::max(0, all[size_t(b)].task);
                while (i < int(l.size()) && locked(g, b, i)) ++i;
                if (i < int(l.size())) drawTask(p, g, b, i, false);
            }
        }
    if (open >= 0 && task_ >= 0 && task_ < int(plan(g, open).size()) && !locked(g, open, task_)) {
        drawTask(p, g, open, task_, true);
        const Task& t = plan(g, open)[size_t(task_)];
        const Spot o{g.scene.x + t.x, g.scene.y + t.y}, f{g.scene.x + t.fromX, g.scene.y + t.fromY};
        double dx = o.x - f.x, dy = o.y - f.y, l = std::hypot(dx, dy) + 1e-6;
        int on = -1;
        Grip k = busy() ? grip_ : gripAt(p.v, g, mx_, my_, on);
        auto pin = [&](Spot at, Grip which, float r) {
            Pixel q = p.at(at);
            if (!q.ok) return;
            bool hold = k == which && (on == task_ || grip_);
            p.t.disc(q.x, q.y, (hold ? r + 2 : r) * p.s, hold ? kBlue : kPaper, kBlue);
            p.t.disc(q.x, q.y, (hold ? r : r - 2) * p.s, hold ? kPaper : kBlue, 0);
        };
        pin(o, Objective, 6.5f);
        if (t.mission == Mission::Attack) pin(f, Start, 6.5f), pin({f.x + dy / l * t.width / 2, f.y - dx / l * t.width / 2}, Width, 5);
    }
    if (tool_ == Tool::PlanAttack && drawing_ && moved_) {
        p.arrow(p.path({from_, to_}), 3 * p.s, 7 * p.s, 20 * p.s, {kBlue, kHalo, 1.6f * p.s, 0, true});
        p.t.disc(p.at(from_).x, p.at(from_).y, 5 * p.s, kPaper, kBlue);
    }
}

// Where companies have been told to go: the way there, a light sign at the end of it, and when they set off.
void Ui::drawOrders(Paint& p, app::Game& g) {
    const float s = p.s;
    const Battle& b = *g.now();
    size_t moving = 0;
    for (int i : g.selected) moving += !b.companies[size_t(i)].path.empty();
    double latest = -1;
    std::set<int> times;                                        // one mark for all that set off together
    Pixel last{};
    for (int i = 0; i < int(b.companies.size()); ++i) {
        const Company& c = b.companies[size_t(i)];
        const bool chosen = std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end();
        if (c.side != g.player || c.gone() || c.path.empty() || (!chosen && !c.held)) continue;
        std::vector<Spot> way{where(g, i)};
        for (size_t k = c.path.size(); k >= 2; k -= 2)          // the squares of the way, thinned out so that it runs smoothly
            if (k == 2 || (c.path.size() - k) / 2 % 5 == 4) way.push_back({g.scene.x + c.path[k - 2], g.scene.y + c.path[k - 1]});
        const bool attack = c.order == Order::Assault, back = c.order == Order::FallBack;
        Text::Pen pen{alpha(kBlue, chosen ? 0.95f : 0.45f), alpha(kHalo, chosen ? 0.8f : 0.4f), 1.4f * s, attack ? 0 : back ? 5 * s : 12 * s, false};
        p.arrow(p.path(way), 1.8f * s, (attack ? 3.0f : 2.0f) * s, (attack ? 13 : 10) * s, pen);
        if (!chosen) continue;
        Pixel q = p.at({g.scene.x + c.goalX / 10.0, g.scene.y + c.goalY / 10.0});
        if (!q.ok) continue;
        p.unit(q.x, q.y, 15 * s, types[c.type].branch, alpha(kBlue, 0.75f), alpha(kPaper, 0.55f));
        if (c.wait > 0 && moving <= 4 && !times.count(c.wait)) times.insert(c.wait), p.type(q.x, q.y + 24 * s, clock(b.tick + c.wait), 13, kBlue, Centre, kHalo);
        if (c.wait > 0 && b.tick + c.wait > latest) latest = b.tick + c.wait, last = q;
    }
    if (moving > 4 && latest > 0) p.type(last.x, last.y + 24 * s, clock(latest), 13, kBlue, Centre, kHalo);
}

void Ui::drawSelection(Paint& p, app::Game& g) {
    const float s = p.s;
    auto circle = [&](int i, uint32_t c, float w) {
        double r = std::max(125.0, 21 * s * p.metresPerPixel());
        p.stroke(p.ring(where(g, i), r, r), w * s, w * s, {c, alpha(kHalo, 0.85f), 1.5f * s, 0, false});
    };
    for (int i : g.selected) if (!marked(g, i)) circle(i, kBlue, 2.4f);         // a counter shows it itself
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
