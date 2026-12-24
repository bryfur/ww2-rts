// Command above the battalion. A directive for a corps, an army or an army group is drawn, changed and signed like a
// battalion's plan: an arrow with its objective, or a line with teeth towards the enemy; pencil until it is approved.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 280, kEdge = 12;
static const char* const kStances[] = {"Stand", "Attack", "Hold", "Demonstrate", "Delay", "Withdraw", "Halt"};
// An arrow without a waypoint is bent a little, so that neighbours can be told apart; this is where its middle lies.
Spot midway(Spot a, Spot b, int hq) { const double k = hq % 2 ? 0.05 : -0.05; return {(a.x + b.x) / 2 - (b.y - a.y) * k, (a.y + b.y) / 2 + (b.x - a.x) * k}; }
static std::string point(const std::string& place) { return !place.empty() && place[0] >= 'a' && place[0] <= 'z' ? "a point " + place : place; }
std::string odds(int percent) {
    if (percent >= 900) return "hardly any enemy known there";
    return percent >= 100 ? say("we have %.1f to 1", percent / 100.0) : say("the enemy has %.1f to 1", 100.0 / std::max(1, percent));
}
std::string hours(int h) { return h >= 40 ? say("%d days", (h + 12) / 24) : say("%d hour%s", h, h == 1 ? "" : "s"); }
static bool lined(Stance s) { return s == Stance::Hold || s == Stance::Delay || s == Stance::Withdraw; }

// ---- What is laid down for a headquarters ------------------------------------------------------------------------
int Ui::openHq(const app::Game& g) const {
    return g.war && g.formations.size() == 1 && g.formations[0] >= kStaff && commanded(g, g.formations[0]) ? g.formations[0] - kStaff : -1;
}
Spot Ui::spot(const app::Game& g, int cell) const { return {g.war->ground->mapX(cell), g.war->ground->mapY(cell)}; }
int Ui::square(const app::Game& g, Spot s) const {
    const int c = g.war->ground->cellAt(s.x, s.y);
    return c >= 0 && g.war->ground->land[size_t(c)] ? c : -1;
}
Directive Ui::directive(const app::Game& g, int hq) const {
    if (auto it = pencils_.find(hq); it != pencils_.end()) return it->second;
    const Hq& q = g.war->hqs[size_t(hq)];
    if (q.held) return q.order;
    if (q.prepared) return q.plan_;                             // of peace, for the war it waits for
    Directive d;
    d.stance = q.stance;
    if (q.plan == Hq::Drive || q.plan == Hq::Trap || q.plan == Hq::Broad || q.plan == Hq::Strike) d.stance = Stance::Attack, d.objective = q.objective;
    else if (q.plan == Hq::Halt) d.stance = Stance::Halt;
    else if (d.stance == Stance::Attack && q.objective >= 0) d.objective = q.objective;
    if (d.stance == Stance::Attack && d.objective < 0 && size_t(q.leg) < q.legs.size()) d.objective = q.legs[size_t(q.leg)].cell;
    if (q.plan == Hq::FallBack && size_t(q.leg) < q.legs.size() + 1 && q.leg > 0) d.stance = Stance::Withdraw, d.line = {q.legs[size_t(q.leg) - 1].cell, std::max(q.legs[size_t(q.leg) - 1].cell, q.legs[size_t(q.leg) - 1].end)};
    return d;
}
Directive& Ui::pencil(const app::Game& g, int hq) {
    course_ = -1;
    for (auto it = pencils_.begin(); it != pencils_.end();) {   // for a whole group it takes the place of what its armies had in pencil
        bool under = false;
        for (int up = g.war->hqs[size_t(it->first)].parent, n = 0; up >= 0 && n < 8; up = g.war->hqs[size_t(up)].parent, ++n) under |= up == hq;
        it = under && g.war->hqs[size_t(hq)].level > 2 ? pencils_.erase(it) : std::next(it);
    }
    auto it = pencils_.find(hq);
    return it != pencils_.end() ? it->second : pencils_[hq] = directive(g, hq);
}
Ui::Base Ui::base(const app::Game& g, int hq) const {
    Base b;
    double w = 0;
    struct One { Spot s; double m; bool line; };
    std::vector<One> all;
    Spot line{};                                                // where those of it are that have the enemy before them
    int there = 0;
    for (int i : under(g, hq)) {
        const Unit& u = g.war->units[size_t(i)];
        if (!u.inField() || u.held) continue;
        const Spot s = spot(g, u.cell);
        const bool faced = g.war->war(g.nation) && g.war->faced(u);
        all.push_back({s, std::max(1.0f, g.war->power(u, false)), faced});
        if (faced) line.x += s.x, line.y += s.y, ++there;
    }
    if (there) line.x /= there, line.y /= there;
    std::vector<Spot> at;                                       // whoever is still on the way to it from the depots does not draw it back to them
    for (const One& o : all) if (!there || o.line || std::hypot(o.s.x - line.x, o.s.y - line.y) < 110e3) b.at.x += o.s.x * o.m, b.at.y += o.s.y * o.m, w += o.m, at.push_back(o.s), ++b.divisions;
    if (!w) return b;
    b.at.x /= w, b.at.y /= w;
    double far = 0;
    for (auto& s : at) far += std::hypot(s.x - b.at.x, s.y - b.at.y) / double(at.size());
    b.wide = std::clamp(far * 2.2, 14e3, 90e3);
    return b;
}
double Ui::width(const app::Game& g, const Directive& d) const {
    if (d.left.empty() || d.right.empty()) return 0;
    const Spot a = spot(g, d.left[0]), b = spot(g, d.right[0]);
    return std::hypot(a.x - b.x, a.y - b.y);
}
void Ui::bounds(const app::Game& g, int hq, Directive& d, double wide) const {
    d.left.clear(), d.right.clear();
    if (wide <= 0 || d.objective < 0) return;
    std::vector<Spot> way{base(g, hq).at};
    for (int c : d.axis) way.push_back(spot(g, c));
    way.push_back(spot(g, d.objective));
    const Ground& r = *g.war->ground;
    for (size_t i = 0; i < way.size(); ++i) {
        const Spot a = way[i ? i - 1 : 0], b = way[std::min(i + 1, way.size() - 1)];
        const double dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy) + 1;
        const int left = r.cellAt(way[i].x - dy / l * wide / 2, way[i].y + dx / l * wide / 2), right = r.cellAt(way[i].x + dy / l * wide / 2, way[i].y - dx / l * wide / 2);
        if (left >= 0 && right >= 0) d.left.push_back(left), d.right.push_back(right);
    }
}
void Ui::setStance(app::Game& g, Stance s) {
    const int h = openHq(g);
    if (h < 0) return;
    remember();
    Directive& d = pencil(g, h);
    if (const Hq& q = g.war->hqs[size_t(h)]; s == Stance::Hold && q.held && q.order.stance == Stance::Hold && d.stance != Stance::Hold) { d = q.order, tool_ = Tool::None; return; }        // back to the front or line it holds, and not to nothing
    d.stance = s;
    if (s != Stance::Attack) d.objective = -1, d.axis.clear(), d.left.clear(), d.right.clear();
    if (!lined(s)) d.line.clear();
    if (s != Stance::Hold) d.against = {}, d.from = d.to = -1;
    tool_ = s == Stance::Attack && d.objective < 0 ? Tool::WarAttack : Tool::None;
}
std::string Ui::sentence(const app::Game& g, const Directive& d) const {
    const Campaign& c = *g.war;
    switch (d.stance) {
    case Stance::Attack: {
        if (d.objective < 0) return "Attack where its staff sees fit.";
        std::string s = "Attack " + point(c.place(d.objective));
        if (!d.axis.empty()) s += " by way of " + point(c.place(d.axis[0]));
        if (const double w = width(g, d); w > 0) s += say(", on a front of %d km", int(w / 1000 + 0.5));
        return s + ".";
    }
    case Stance::Hold: case Stance::Delay: case Stance::Withdraw: {
        if (d.stance == Stance::Hold && d.against) {            // Z: front.cpp
            const auto l = c.stretch(g.nation, d);
            return l.empty() ? "Hold the front." : "Hold the front from " + point(c.place(l.front().front())) + " to " + point(c.place(l.back().back())) + ", and follow it when it moves.";
        }
        const char* what = d.stance == Stance::Hold ? "Hold" : d.stance == Stance::Delay ? "Fall back slowly to" : "Fall back at once to";
        if (d.line.empty()) return d.stance == Stance::Hold ? "Hold its position." : d.stance == Stance::Delay ? "Fall back slowly." : "Fall back to its next line.";
        return std::string(what) + " the line from " + point(c.place(d.line.front())) + " to " + point(c.place(d.line.back())) + ".";
    }
    case Stance::Halt: return "Halt, rest and bring up supplies.";
    case Stance::Demonstrate: return "Probe where the enemy is weak.";
    default: return "Stand by.";
    }
}
const std::vector<Hq::Option>& Ui::options(const app::Game& g, int hq) {
    if (!g.war->hqs[size_t(hq)].options.empty()) return g.war->hqs[size_t(hq)].options;
    if (weighedFor_ != hq || weighedAt_ != g.war->hour) weighed_ = g.war->weigh(hq), weighedFor_ = hq, weighedAt_ = g.war->hour;
    return weighed_;
}

bool Ui::sign(app::Game& g) {
    const int h = openHq(g);
    if (h < 0) return false;
    Campaign& c = *g.war;
    Reply r;
    std::string what;
    bool begins = false;                                        // with the war, and not before
    if (auto it = pencils_.find(h); it != pencils_.end()) {
        const bool attack = it->second.stance == Stance::Attack;
        catchUp(g, h, it->second);
        r = c.direct(h, it->second), what = sentence(g, it->second);
        if (r) pencils_.erase(it), undo_.clear();
        begins = !c.war(g.nation) && attack;
    } else if (course_ >= 0 && courseOf_ == h) {
        r = c.approve(h, courseCopy_), what = courseCopy_.name + ".";
        if (r) course_ = -1;
    } else return false;
    if (!r) { refusal_ = capital(campaign::words(r.answer)), refusedAt_ = -1; return true; }
    sound::play(sound::Cue::Stamp);
    const Base b = base(g, h);
    news_.push_back({c.hour, c.hqs[size_t(h)].name + ": " + what + (begins ? " It begins when war breaks out." : ""), 0, 1, true, b.at});
    did("order");
    if (c.hqs[size_t(h)].order.stance == Stance::Attack) did("attack"), helpAttack(g, {h});
    g.report("directive " + c.hqs[size_t(h)].name + ": " + what + " in " + std::to_string(r.arrives));
    return true;
}

// ---- Divisions -----------------------------------------------------------------------------------------------------
void Ui::sendDivisions(app::Game& g, Mission m, Spot at, bool rail) {
    Campaign& c = *g.war;
    if (m != Mission::Attack && lodge(g, at)) return;           // in peace: another garrison, on a slip of its own
    const int cell = c.ground->cellAt(at.x, at.y);
    if (!rail && landPoint(g, at)) return;                    // over the sea: landing.cpp
    int sent = 0, asked = 0;
    std::string sea;
    std::vector<int> over;
    Answer why = Answer::Yes;
    for (int k : g.formations) {
        if (k >= kStaff || !commanded(g, k)) continue;
        // Three divisions fill a square; the next ones go beside it.
        int to = cell;
        if (cell >= 0 && m != Mission::Attack && !rail) for (int d = asked / 3; d > 0 && to == cell; d = 0) if (const int n = c.ground->step(cell, (asked / 3 - 1) % 8); n >= 0 && c.ground->land[size_t(n)]) to = n;
        ++asked;
        const Reply r = rail ? c.byRail(k, to) : c.order(k, m, to);
        if (!r && r.answer == Answer::NoWay && to >= 0) { over.push_back(k); continue; }       // over the sea, then, all together
        if (!r) { why = r.answer; continue; }
        if (c.sea) c.stopVoyage(k);                             // it was on its way to a harbour, or waited for ships: that is over with the new order
        ++sent, g.report("division " + c.units[size_t(k)].name + ": " + (rail ? "by rail to " : m == Mission::Attack ? "attack " : "go to ") + c.place(to) + " in " + std::to_string(r.arrives));
    }
    if (!over.empty()) {
        const app::Crossing x = app::giveCrossing(g, over, cell);
        const std::string who = over.size() == 1 ? c.units[size_t(over[0])].name : say("%d divisions", x.go + x.wait);
        if (x.ok) sent += x.go + x.wait, news_.push_back({c.hour, who + ": " + x.title + ", " + x.words + ".", 0, 1, true, spot(g, c.units[size_t(over[0])].cell)}), g.report("division " + who + ": " + x.title + ", " + x.words);
        why = Answer::NoWay, sea = x.no;
    }
    if (sent) sound::play(sound::Cue::Pencil);
    if (!asked && m != Mission::Attack && !c.war(g.nation)) { refusal_ = "They have been called up: use Z, X and C for an army, M for a division", refusedAt_ = -1; return; }
    if (asked > sent) refusal_ = capital(sea.empty() ? campaign::words(why) : sea) + (sent ? say(" for %d", asked - sent) : ""), refusedAt_ = -1;
}
void Ui::haltDivisions(app::Game& g) {
    Campaign& c = *g.war;
    for (int k : g.formations) if (k < kStaff && commanded(g, k)) {
        if (const auto h = c.sea ? c.stopVoyage(k) : navy::Navy::Halt::None; h == navy::Navy::Halt::Turned || h == navy::Navy::Halt::Ended) {
            const std::string what = c.units[size_t(k)].name + (h == navy::Navy::Halt::Turned ? ": the ships turn back" : ": it does not sail");
            news_.push_back({c.hour, what + ".", 0, 1, false, {}}), g.report("division " + what), sound::play(sound::Cue::Pencil);
        } else if (h == navy::Navy::Halt::Late) refusal_ = c.sea.voyage(k)->home ? "It is already on its way back" : "It is already landing", refusedAt_ = -1;
        else if (const Reply r = c.order(k, Mission::Hold, c.units[size_t(k)].cell)) g.report("division " + c.units[size_t(k)].name + ": hold in " + std::to_string(r.arrives)), sound::play(sound::Cue::Pencil);
    }
}

// ---- Handles ---------------------------------------------------------------------------------------------------------
Ui::Grip Ui::warGripAt(app::View& v, const app::Game& g, float x, float y) {
    const int h = openHq(g);
    if (h < 0 || plans_ == 2) return NoGrip;
    Paint p(v);
    Grip found = NoGrip;
    float best = (counterAt(g, x, y) < 0 ? 15 : 8) * v.scale;   // on a counter only the very middle of a handle takes the click
    auto test = [&](Grip k, Spot s) { const Pixel q = p.at(s); if (const float d = std::hypot(q.x - x, q.y - y); q.ok && d < best) best = d, found = k; return found == k && best == std::hypot(q.x - x, q.y - y); };
    if (course_ >= 0 && courseOf_ == h) {
        for (size_t i = 0; i < courseCopy_.arrows.size(); ++i) if (courseCopy_.arrows[i].to >= 0 && test(ArrowEnd, spot(g, courseCopy_.arrows[i].to))) arrowEnd_ = int(i);
        return found;
    }
    const Directive d = directive(g, h);
    if (d.stance == Stance::Attack && d.objective >= 0) {
        const Spot a = base(g, h).at, b = spot(g, d.objective);
        test(Objective, b);
        test(Via, d.axis.empty() ? midway(a, b, h) : spot(g, d.axis[0]));
        if (!d.right.empty()) test(Width, spot(g, d.right[d.right.size() / 2]));
    }
    if (lined(d.stance) && !d.line.empty()) {
        test(LineStart, spot(g, d.line.front())), test(LineEnd, spot(g, d.line.back()));
        const Spot a = spot(g, d.line.front()), b = spot(g, d.line.back());
        test(LineBend, d.line.size() > 2 ? spot(g, d.line[d.line.size() / 2]) : Spot{(a.x + b.x) / 2, (a.y + b.y) / 2});
    }
    return found;
}
void Ui::warDrag(app::Game& g, Spot to) {
    const int h = openHq(g), c = square(g, to);
    if (h < 0 || c < 0) return;
    if (grip_ == ArrowEnd) {
        if (arrowEnd_ >= 0 && size_t(arrowEnd_) < courseCopy_.arrows.size()) {
            auto& a = courseCopy_.arrows[size_t(arrowEnd_)];
            if (courseCopy_.objective == a.to) courseCopy_.objective = c;
            a.to = c;
        }
        return;
    }
    Directive& d = pencil(g, h);
    const double wide = width(g, d);
    if (grip_ == Objective) d.objective = c;
    if (grip_ == Via) d.axis = {c};
    if (grip_ == Width) {
        const Spot a = base(g, h).at, b = spot(g, d.objective);
        const double dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy) + 1;
        bounds(g, h, d, std::clamp(std::fabs((to.x - a.x) * dy - (to.y - a.y) * dx) / l * 2, 16e3, 240e3));
    } else if (wide > 0) bounds(g, h, d, wide);                // the boundaries follow the axis
    if (d.line.empty() && (grip_ == LineStart || grip_ == LineEnd || grip_ == LineBend)) { grip_ = NoGrip; return; }      // the line he held is gone
    if (grip_ == LineStart) d.line.front() = c;
    if (grip_ == LineEnd) d.line.back() = c;
    if (grip_ == LineBend) { if (d.line.size() > 2) d.line[d.line.size() / 2] = c; else d.line.insert(d.line.begin() + 1, c); }
}

// ---- Drawn on the map ---------------------------------------------------------------------------------------------------
// The way of an arrow: through its waypoint, or with a slight bend so that neighbours can be told apart.
static std::vector<Spot> course(Spot a, Spot b, const std::vector<Spot>& via, double bend) {
    std::vector<Spot> out;
    if (via.size() > 1) { out.push_back(a); for (auto& s : via) out.push_back(s); out.push_back(b); return out; }
    const Spot m = via.empty() ? Spot{(a.x + b.x) / 2 - (b.y - a.y) * bend, (a.y + b.y) / 2 + (b.x - a.x) * bend} : via[0];
    const Spot k{2 * m.x - (a.x + b.x) / 2, 2 * m.y - (a.y + b.y) / 2};
    for (int i = 0; i <= 16; ++i) { const double t = i / 16.0, u = 1 - t; out.push_back({u * u * a.x + 2 * u * t * k.x + t * t * b.x, u * u * a.y + 2 * u * t * k.y + t * t * b.y}); }
    return out;
}

void Ui::drawDirective(Paint& p, app::Game& g, int hq, const Directive& d, int weight, bool running) {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(hq)];
    const Base from = base(g, hq);
    if (!from.divisions) return;
    const float s = p.s, a = weight == 2 ? 1.0f : weight ? 0.8f : 0.5f;
    const double mpp = p.metresPerPixel();
    Text::Pen pen{alpha(kBlue, a), alpha(kHalo, weight == 2 ? 0.75f : weight ? 0.5f : 0.28f), 1.6f * s, 0, true}, solid = pen;
    if (!running) pen.dash = 15 * s;
    const std::string when = q.orderIn >= 0 && !pencils_.count(hq) ? clock((c.hour + q.orderIn) * 60.0) : "";
    if (d.stance == Stance::Attack && d.objective >= 0) {
        const Spot o = spot(g, d.objective);
        std::vector<Spot> via;
        for (int k : d.axis) via.push_back(spot(g, k));
        const double l = std::hypot(o.x - from.at.x, o.y - from.at.y);
        if (l < 9e3) return;
        // Faintly drawn, an arrow goes no further than some days would take it.
        std::vector<Spot> way = course(from.at, o, via, hq % 2 ? 0.05 : -0.05);
        const double most = weight ? 1e9 : std::clamp(double(p.v.camera.dist) * 0.16, 40e3, 130e3);
        const Painted* on = paintedFor(g, hq);
        const bool line = on && on->kind == Stroke::Goal;       // a goal line is its own mark: the arrow goes up to it, and needs no ring
        const double lens = line ? 1500 : std::min(std::max(7e3, 15 * s * mpp), l * 0.4);
        if (weight) {                                           // end on the near side of the objective
            while (way.size() > 3 && std::hypot(way[way.size() - 2].x - o.x, way[way.size() - 2].y - o.y) < lens) way.pop_back();
            const Spot e = way[way.size() - 2];
            const double far = std::hypot(e.x - o.x, e.y - o.y), k = far > lens ? (far - lens) / far : 0;
            way.back() = {e.x + (o.x - e.x) * k, e.y + (o.y - e.y) * k};
        } else for (size_t i = 1; i < way.size(); ++i) if (std::hypot(way[i].x - from.at.x, way[i].y - from.at.y) > most) { way.resize(i + 1); break; }
        p.arrow(p.path(way), (weight == 2 ? 3 : 2) * s, (weight == 2 ? 8 : weight ? 6 : 4.5f) * s, (weight == 2 ? 21 : weight ? 17 : 13) * s, pen);
        if (!weight) return;
        const double dx = (way[1].x - way[0].x), dy = (way[1].y - way[0].y), n = std::hypot(dx, dy) + 1, ux = dx / n, uy = dy / n;
        const Spot e0{from.at.x - uy * from.wide / 2, from.at.y + ux * from.wide / 2}, e1{from.at.x + uy * from.wide / 2, from.at.y - ux * from.wide / 2};
        const float w = (weight == 2 ? 3.2f : 2.2f) * s;
        if (!line) p.stroke(p.path({e0, e1}), w, w, solid);
        const double tick = std::min(from.wide * 0.10, 12 * s * mpp);
        if (!line) for (Spot e : {e0, e1}) p.stroke(p.path({e, {e.x - ux * tick, e.y - uy * tick}}), 2.4f * s, 2.4f * s, solid);
        const double end = std::atan2(o.y - way[way.size() - 2].y, o.x - way[way.size() - 2].x);
        if (!line) p.stroke(p.ring(o, lens * 1.5, lens, end + 1.5707963), 2.0f * s, 2.0f * s, solid);
        for (auto* side : {&d.left, &d.right}) {                // boundaries: long and short dashes
            std::vector<Spot> b;
            for (int k : *side) b.push_back(spot(g, k));
            if (b.size() < 2) continue;
            Text::Pen edge{alpha(kBlue, a * 0.85f), alpha(kHalo, 0.5f), 1.2f * s, 26 * s, false};
            p.stroke(p.path(b), 1.8f * s, 1.8f * s, edge);
        }
        if (!when.empty()) label(p, {p.at({from.at.x - ux * 34 * s * mpp, from.at.y - uy * 34 * s * mpp})}, when, kBlue, weight == 2);
    } else if (const Painted* on = paintedFor(g, hq); lined(d.stance) && !d.line.empty() && weight && !(on && on->kind == Stroke::Line)) {        // a painted one is drawn as he drew it
        std::vector<Spot> line;
        for (int k : d.line) line.push_back(spot(g, k));
        if (line.size() == 1) line.push_back({line[0].x + 1, line[0].y});
        p.stroke(p.path(line), 3 * s, 3 * s, pen);
        for (size_t i = 0; i + 1 < line.size(); ++i) {          // teeth on the side away from our troops
            const double dx = line[i + 1].x - line[i].x, dy = line[i + 1].y - line[i].y, l = std::hypot(dx, dy) + 1;
            double nx = -dy / l, ny = dx / l;
            if ((from.at.x - line[i].x) * nx + (from.at.y - line[i].y) * ny > 0) nx = -nx, ny = -ny;
            const double tooth = 8 * s * mpp;
            const int k = std::max(2, int(l / (17 * s * mpp)));
            for (int j = 0; j <= std::min(k, 60); ++j) {
                const Spot e{line[i].x + dx * j / k, line[i].y + dy * j / k};
                p.stroke({p.at(e), p.at({e.x + nx * tooth, e.y + ny * tooth})}, 2.2f * s, 2.2f * s, solid);
            }
        }
        const Spot m = line[line.size() / 2];
        if (d.stance != Stance::Hold && std::hypot(m.x - from.at.x, m.y - from.at.y) > 12e3) p.arrow(p.path({from.at, m}), 2 * s, 4 * s, 13 * s, pen);
        if (!when.empty()) label(p, {p.at({m.x, m.y - 24 * s * mpp})}, when, kBlue, weight == 2);
    }
}

// Divisions under direct orders: where they go and when they set off, as with a company.
void Ui::drawDivisions(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s;
    for (size_t i = 0; i < c.units.size(); ++i) {
        const Unit& u = c.units[i];
        if (u.nation != g.nation || u.gone_() || u.cell < 0) continue;
        const bool chosen = std::find(g.formations.begin(), g.formations.end(), int(i)) != g.formations.end();
        if (!chosen && !u.held && u.bound < 0) continue;
        const Spot from = spot(g, u.cell);
        auto way = [&](int to, Mission m, bool coming) {
            if (to < 0 || to == u.cell) return;
            const bool attack = m == Mission::Attack;
            const float a = chosen ? 1.0f : 0.55f;
            const Text::Pen pen{alpha(kBlue, a), alpha(kHalo, a * 0.8f), 1.4f * s, coming ? 12 * s : 0, false};
            const Spot o = spot(g, to);
            p.arrow(p.path(course(from, o, {}, 0.04)), 1.8f * s, (attack ? 3.4f : 2.2f) * s, (attack ? 14 : 11) * s, pen);
            if (chosen && attack) p.stroke(p.ring(o, 6e3, 6e3), 1.6f * s, 1.6f * s, {alpha(kBlue, a), alpha(kHalo, 0.6f), 1.2f * s, 0, false});
            if (chosen && coming) { const Pixel q = p.at(o); label(p, {{q.x, q.y + 26 * s, q.ok}, {q.x, q.y - 18 * s, q.ok}}, clock((c.hour + u.nextIn) * 60.0), kBlue, true); }
        };
        if (u.bound >= 0) { way(u.bound, Mission::Reserve, false); continue; }          // to another garrison
        way(u.target, u.mission, false), way(u.nextTarget, u.nextMission, true);
    }
}

void Ui::drawWar(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const double dist = p.v.camera.dist;
    const int open = openHq(g);
    const auto hand = inHand(g);
    if (plans_ != 2 && !skies_) drawWorks(p, g), drawFronts(p, g);
    if (plans_ != 2 && !skies_) for (auto& q : painted_) drawPainted(p, g, q, false);
    if (dist < 3.4e6 && plans_ != 2 && !skies_) {
        for (size_t h = 0; h < c.hqs.size(); ++h) {
            const Hq& q = c.hqs[h];
            const bool mine = std::any_of(hand.begin(), hand.end(), [&](auto& k) { return k.hq == int(h); });
            if (int(h) != open && (pencils_.count(int(h)) || (mine && hand.size() > 1 && q.held))) { drawDirective(p, g, int(h), directive(g, int(h)), mine ? 2 : 1, !pencils_.count(int(h)) && q.orderIn < 0); continue; }
            // His own arrow, whole, for as long as it holds.
            if (int(h) != open && q.nation == g.nation && q.held && q.level <= 2 && !under(g, int(h)).empty()) if (const Directive d = directive(g, int(h)); d.stance == Stance::Attack && d.objective >= 0) { drawDirective(p, g, int(h), d, 1, q.orderIn < 0 && c.war(g.nation)); continue; }
            if (int(h) == open || !c.friends(g.nation, q.nation) || !c.war(q.nation) || c.nations[q.nation].fallen || q.level > 2) continue;
            if (dist > 1.3e6 && q.level != 2) continue;         // from high up, armies only; lower down the corps and what has none
            if (dist <= 1.3e6 && q.level == 2) { bool corps = false; for (auto& k : c.hqs) corps |= k.parent == int(h); if (corps && open != int(h)) continue; }
            const Directive d = directive(g, int(h));
            const bool pointed = g.pointed == kStaff + int(h);
            if (d.stance == Stance::Attack || q.held) drawDirective(p, g, int(h), d, pointed ? 1 : plans_ == 1 ? 1 : 0, !pencils_.count(int(h)));
        }
        // A course he has chosen for an army is an order of his as well: from the moment he has answered, one arrow to where it is to go.
        for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; c.waits && q.nation == g.nation && q.leave == Hq::ByCourse && !q.held && q.chosen.objective >= 0 && int(h) != open && !(ask_ && askAt_ == int(h)) && !pencils_.count(int(h))) {
            Directive d;
            d.stance = Stance::Attack, d.objective = q.chosen.objective, drawDirective(p, g, int(h), d, 1, c.war(g.nation));
        }
        // And how it gets on, at the head of each arrow of his.
        if (dist < 1.3e6) for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level <= 2 && (q.held || q.leave == Hq::ByCourse || (q.leave == Hq::ByStaff && q.level == 2)) && !(ask_ && askAt_ == int(h))) {
            const March m = advance(g, int(h));
            if (m.line.empty() || m.goal < 0) continue;
            const Pixel k = p.at(spot(g, m.goal));
            if (k.ok) label(p, {{k.x, k.y - 26 * p.s, true}, {k.x, k.y + 34 * p.s, true}, {k.x + 60 * p.s, k.y - 10 * p.s, true}}, m.brief.empty() ? m.line : m.brief, m.stuck ? kRed : kBlue, dist < 700e3);
        }
        if (open >= 0 && course_ >= 0 && courseOf_ == open) {   // the option looked at: one arrow for each corps
            for (auto& a : courseCopy_.arrows) {
                const int h = a.hq >= 0 ? a.hq : open;
                Directive d;
                d.stance = Stance::Attack, d.objective = a.to;
                if (a.to >= 0) drawDirective(p, g, h, d, 1, false);
            }
        } else if (open >= 0) {
            p.drawn = pencilled(say("hq:%d:%d", open, int(pencils_.count(open))));               // anew when it is signed
            drawDirective(p, g, open, directive(g, open), 2, !pencils_.count(open) && c.hqs[size_t(open)].orderIn < 0);
            p.drawn = 1;
        }
    }
    for (size_t h = 0; h < c.hqs.size() && plans_ != 2 && !skies_; ++h) if (const Hq& q = c.hqs[h]; q.prepared && q.held && !pencils_.count(int(h)) && q.nation == g.nation) drawDirective(p, g, int(h), q.plan_, 1, false);         // behind its front, for the war
    if (ask_ && askAt_ >= 0 && size_t(askAt_) < c.hqs.size()) if (const int32_t beside = c.hqs[size_t(askAt_)].beside; beside >= 0) {         // the flank that he is asked about
        const Pixel q = p.at(spot(g, beside));
        p.stroke(p.ring(spot(g, beside), std::max(9e3, 22 * p.s * p.metresPerPixel()), std::max(9e3, 22 * p.s * p.metresPerPixel())), 3 * p.s, 3 * p.s, {kRed, kHalo, 1.6f * p.s, 9 * p.s, true});
        if (q.ok) label(p, {{q.x, q.y - 30 * p.s, true}, {q.x, q.y + 40 * p.s, true}}, "open flank", kRed, true);
    }
    drawCourses(p, g), drawDivisions(p, g), drawPosts(p, g), drawLodge(p, g), drawLull(p, g);
    if (dist < 900e3) for (auto& k : clashes_) {                // where they fight now
        const Pixel q = p.at(spot(g, k.cell));
        if (q.ok) for (float w : {4.5f, 2.2f}) p.cross(q.x, q.y, 7 * p.s, w * p.s, alpha(w > 3 ? kHalo : kRed, k.hours > 0 ? 0.45f : 1));
    }
    if (drawing_) drawPainted(p, g, live_, true);
    if (preview_ && previewCell_ >= 0 && (tool_ == Tool::Move || tool_ == Tool::Attack || tool_ == Tool::Rail) && previewUnit_ >= 0 && previewUnit_ < int(c.units.size())) {
        std::vector<Spot> way{spot(g, c.units[size_t(previewUnit_)].cell)};
        for (size_t i = 0; i < preview_.way.size(); ++i) if (i % 3 == 2 || i + 1 == preview_.way.size()) way.push_back(spot(g, preview_.way[i]));
        if (way.size() > 1) p.arrow(p.path(way), 1.8f * p.s, 3 * p.s, 12 * p.s, {alpha(tool_ == Tool::Attack ? kRed : kBlue, 0.8f), kHalo, 1.4f * p.s, 9 * p.s, false});
    }
}

void Ui::drawWarGrips(Paint& p, app::Game& g) {
    const int h = openHq(g);
    if (h < 0 || plans_ == 2) return;
    const Grip k = busy() ? grip_ : warGripAt(p.v, g, mx_, my_);
    auto pin = [&](Spot at, Grip which, float r, bool hollow = false) {
        const Pixel q = p.at(at);
        if (!q.ok) return;
        const bool hold = k == which;
        p.t.disc(q.x, q.y, (hold ? r + 2 : r) * p.s, hold ? kBlue : kPaper, kBlue);
        if (!hollow || hold) p.t.disc(q.x, q.y, (hold ? r : r - 2) * p.s, hold ? kPaper : kBlue, 0);
    };
    if (course_ >= 0 && courseOf_ == h) {
        for (size_t i = 0; i < courseCopy_.arrows.size(); ++i) if (courseCopy_.arrows[i].to >= 0) {
            const Pixel q = p.at(spot(g, courseCopy_.arrows[i].to));
            const bool hold = k == ArrowEnd && arrowEnd_ == int(i);
            if (q.ok) p.t.disc(q.x, q.y, (hold ? 7 : 5) * p.s, hold ? kBlue : kPaper, kBlue);
        }
        return;
    }
    const Directive d = directive(g, h);
    if (d.stance == Stance::Attack && d.objective >= 0) {
        const Spot a = base(g, h).at, b = spot(g, d.objective);
        pin(d.axis.empty() ? midway(a, b, h) : spot(g, d.axis[0]), Via, 5, d.axis.empty());
        if (!d.right.empty()) pin(spot(g, d.right[d.right.size() / 2]), Width, 5);
        pin(b, Objective, 6.5f);
    }
    if (lined(d.stance) && !d.line.empty()) {
        const Spot a = spot(g, d.line.front()), b = spot(g, d.line.back());
        pin(d.line.size() > 2 ? spot(g, d.line[d.line.size() / 2]) : Spot{(a.x + b.x) / 2, (a.y + b.y) / 2}, LineBend, 5, d.line.size() < 3);
        pin(a, LineStart, 6), pin(b, LineEnd, 6);
    }
}

// In the desert: how many can live there, and why no more; hq: and how many this one has. Asked by the picture, worked out once for an hour and a place.
std::string Ui::livesAt(const app::Game& g, int cell, int hq) {
    const Campaign& c = *g.war;
    if (cell < 0 || size_t(cell) >= c.ground->size() || !c.ground->south() || !c.ground->desert[size_t(cell)]) return "";
    if (livesCell_ != cell || livesHour_ != c.hour) livesCell_ = cell, livesHour_ = c.hour, lives_ = c.living(g.nation, cell);
    std::string t = c.tells(lives_);
    if (t.empty() || hq < 0) return t;
    int own = 0;
    for (int i : under(g, hq)) if (const Unit& u = c.units[size_t(i)]; !u.gone_()) own += c.types[size_t(u.type)].men >= 5000;
    if (own > lives_.divisions) {
        static const char* const many[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"};
        t += " This army has " + (own < 13 ? std::string(many[own]) : std::to_string(own)) + ".";
    }
    return t;
}

// ---- The order of a headquarters ------------------------------------------------------------------------------------------
void Ui::orderSheet(Paint& p, app::Game& g) {
    const int h = openHq(g);
    Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    if (courseOf_ != h) course_ = -1, courseOf_ = h;
    const bool changed = pencils_.count(h) > 0;
    const Directive d = directive(g, h);
    const float s = p.s, line = std::max(1.0f, s), w = kWide * s, inner = w - 24 * s;
    const auto& all = options(g, h);
    const auto strikes = attackers(g);
    const bool his = !strikes.empty();                          // a painted attack: how hard and when, instead of what its staff would do
    const size_t show = his || d.against || q.order.against ? 0 : std::min<size_t>(all.size(), 5);       // who holds a front has nothing to propose
    if (course_ >= int(show)) course_ = -1;
    const Painted* drawn = paintedFor(g, h);
    const auto words = p.wrap(drawn && drawn->kind == Stroke::Goal && drawn->parts.size() == 1 ? stretch(g, *drawn) : sentence(g, d), 13.5f, inner);
    // What the player should know before he signs, or while the order travels.
    std::string note;
    const bool attack = d.stance == Stance::Attack;
    bool bad = false;
    if (changed) {
        const Reply r = c.consider(h, d);
        if (!r) note = capital(campaign::words(r.answer)) + ".", bad = true;
        else {
            note = "Reaches the army in " + hours(r.arrives) + ".";
            if (r.march > 0 && !his) note += " Then " + hours(r.march) + " on the march.";
            if (r.odds > 0 && !his) note += " " + capital(odds(r.odds)) + ".";
            if (!c.war(g.nation) && attack) note += " It begins when war breaks out and most of its men have arrived.";
        }
    } else if (q.orderIn >= 0) note = "Order on its way, arrives in " + hours(q.orderIn) + ".";
    else if (q.chosen.plan != Hq::None && c.hour < q.chosenUntil) note = "Approved: " + q.chosen.name + ".";       // it goes on until that is done, four days at most
    else note = q.prepared && !q.held ? "Ready: it begins when war breaks out." : q.held ? c.war(g.nation) || !attack ? "By your order." : "By your order, when war breaks out." : c.rests(h) && c.war(g.nation) ? "It is waiting for your orders." : q.asks ? "It asks before it changes its plan." : "Its own plan.";
    for (auto& t : thinness(g, {h}, d)) note += " " + t;
    if (q.prepared && q.held && !changed) note += " Prepared for war: " + sentence(g, q.plan_);
    if (his && !changed && q.orderIn < 0) note.clear();
    if (const std::string lives = livesAt(g, attack ? d.objective : d.line.empty() ? -1 : d.line[d.line.size() / 2], h); !lives.empty()) note += (note.empty() ? "" : " ") + lives;
    const auto notes = note.empty() ? std::vector<std::string>{} : p.wrap(note, 12.5f, inner);
    const bool lines = lined(d.stance);
    const float h1 = strikeHeight(p, g, strikes, inner) + (46 + 27 + float(words.size()) * 16 + 4 + float(notes.size()) * 15 + 8 + (attack || lines ? 30 : 0) + (show ? 26 + float(show) * 21 + 6 : 0) + (his ? 6 : 26) + 38) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    slip_ = {x1 - w, y1 - h1, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Orders", 23), p.sign(r, slip_.y0 + 26 * s, q.name.substr(0, q.name.find(" (")), 13, kFaint, Right);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + line, alpha(kInk, 0.6f));
    float y = slip_.y0 + 41 * s;
    const Stance tabs[] = {Stance::Attack, Stance::Hold, Stance::Delay, Stance::Withdraw, Stance::Halt};
    static const float edge[] = {0, 0.19f, 0.35f, 0.53f, 0.81f, 1};
    const float tw = r - x + 3 * s;
    for (int i = 0; i < 5; ++i) button(p, {x + edge[i] * tw, y, x + edge[i + 1] * tw - 3 * s, y + 20 * s}, kStances[int(tabs[i])], 0, d.stance == tabs[i], [this, &g, k = tabs[i]] { setStance(g, k); }, kBlue, std::string("stance:") + kStances[int(tabs[i])]);
    y += 27 * s + 12 * s;
    for (auto& t : words) p.type(x, y, t, 13.5f, changed || q.held ? kBlue : kInk), y += 16 * s;
    y += 2 * s;
    for (auto& t : notes) p.sign(x, y, t, 12.5f, bad ? kRed : kFaint), y += 15 * s;
    y -= 4 * s;
    if (attack || lines) {
        const float half = (r - x - 4 * s) / 2;
        if (attack) {
            button(p, {x, y, x + half, y + 22 * s}, "Objective", 0, tool_ == Tool::WarAttack, [this] { tool_ = tool_ == Tool::WarAttack ? Tool::None : Tool::WarAttack; }, kBlue);
            const bool has = !d.left.empty();
            button(p, {r - half, y, r, y + 22 * s}, "Boundaries", 0, has, d.objective < 0 ? std::function<void()>{} : [this, &g, h, has] { remember(); Directive& k = pencil(g, h); bounds(g, h, k, has ? 0 : std::clamp(base(g, h).wide * 1.3, 24e3, 120e3)); }, kBlue);
        } else button(p, {x, y, r, y + 22 * s}, d.line.empty() ? "Draw the line" : "Draw another line", 0, tool_ == Tool::WarLine, [this] { tool_ = tool_ == Tool::WarLine ? Tool::None : Tool::WarLine; }, kBlue, "button:Line");
        y += 30 * s;
    }
    if (show) {
        p.sign(x, y + 13 * s, "Its staff proposes", 12, kFaint), p.sign(r - 27 * s, y + 13 * s, "chance", 12, kFaint, Right), p.sign(r, y + 13 * s, "days", 12, kFaint, Right);
        y += 20 * s;
        for (size_t i = 0; i < show; ++i) {
            const Rect row{slip_.x0 + 5 * s, y, x1 - 5 * s, y + 20 * s};
            if (int(i) == course_) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
            std::string name = all[i].name;
            if (const size_t k = name.find("the enemy "); k != std::string::npos) name.erase(k, 10);
            const float room = r - x - 68 * s;
            while (name.size() > 4 && p.t.width(name, {13 * s, 0, 0, 0.012f, Text::Sign}) > room) chop(name);
            p.sign(x, y + 14.5f * s, name, 13), p.type(r - 27 * s, y + 14.5f * s, say("%d %%", all[i].chance), 12, kInk, Right), p.type(r, y + 14.5f * s, all[i].days ? say("%d", all[i].days) : "-", 12, kInk, Right);
            hots_.push_back({row, [this, i, o = all[i], h] { pencils_.erase(h), course_ = course_ == int(i) ? -1 : int(i), courseCopy_ = o, tool_ = Tool::None; }, {}, say("course:%zu", i + 1)});
            y += 21 * s;
        }
        y += 6 * s;
    }
    if (his) y = strikeRows(p, g, strikes, x, r, y) + 6 * s;
    else {                                                      // whether it asks
        const Rect row{slip_.x0 + 5 * s, y, x1 - 5 * s, y + 22 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        p.t.frame(x, y + 5 * s, x + 11 * s, y + 16 * s, 1.3f * s, kInk);
        if (q.asks) p.cross(x + 5.5f * s, y + 10.5f * s, 4 * s, 1.8f * s, kBlue);
        p.sign(x + 18 * s, y + 15 * s, "Ask me before it changes its plan", 13);
        hots_.push_back({row, [&g, h, on = q.asks] { g.war->ask(h, !on), g.report(std::string("asks ") + (on ? "no" : "yes")); }, {}, "asks"});
        y += 26 * s;
    }
    const bool signs = changed || course_ >= 0;
    const Rect ok{x, y + 2 * s, x + 150 * s, y + 30 * s};
    if (signs) {
        p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f));
        p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, line, alpha(kRed, 0.7f));
        stamp(p, ok, "Start", kRed);
        hots_.push_back({ok, [this, &g] { sign(g); }, {}, "button:Approve"});
        button(p, {r - 52 * s, y + 5 * s, r, y + 27 * s}, "Cancel", 0, false, [this, h] { if (pencils_.count(h)) remember(); pencils_.erase(h), course_ = -1, tool_ = Tool::None; });
    } else if (!strikeButton(p, g, strikes, ok)) p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, line, alpha(kFaint, 0.3f)), stamp(p, ok, "Start", alpha(kFaint, 0.35f));
}
}  // namespace ui
