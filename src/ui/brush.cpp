// Orders painted over the map of the war: a goal line, an arrow or a line to hold, for every army in hand at one stroke. What a stroke means is stroke.hpp; here are
// the hand, the picture and the slip. docs/orders.md, step 1: today's Directive carries all of it, each army gets its own.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <set>
#include <sstream>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 280, kEdge = 12;
static bool lined(Stance s) { return s == Stance::Hold || s == Stance::Delay || s == Stance::Withdraw; }
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static bool same(const Directive& a, const Directive& b) { return a.stance == b.stance && a.objective == b.objective && a.line == b.line && a.axis == b.axis && a.against == b.against; }

// ---- Who is in hand ------------------------------------------------------------------------------------------------------
// The armies chosen. An army group counts as its armies; a corps whose army is chosen too goes with it.
std::vector<Corps> Ui::inHand(const app::Game& g) const {
    std::vector<Corps> out;
    if (!g.war || !aloft_) return out;
    const auto& hqs = g.war->hqs;
    std::set<int> all;
    auto take = [&](int h, auto&& self) -> void {
        if (hqs[size_t(h)].level < 3) { all.insert(h); return; }
        for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h && hqs[k].nation == g.nation) self(int(k), self);
    };
    for (int k : g.formations) if (k >= kStaff && commanded(g, k)) take(k - kStaff, take);
    for (int h : all) {
        bool below = false;
        for (int k = hqs[size_t(h)].parent, n = 0; k >= 0 && n < 8; k = hqs[size_t(k)].parent, ++n) below |= all.count(k) > 0;
        if (below) continue;
        if (const Base b = base(g, h); b.divisions) out.push_back({h, b.at, b.wide, b.divisions});
    }
    return out;
}
Field Ui::field(const app::Game& g) const {
    Field f;
    const Campaign* c = g.war;
    f.square = [this, &g](Spot s) { return square(g, s); };
    f.any = [c](Spot s) { return c->ground->cellAt(s.x, s.y); };
    f.middle = [this, &g](int k) { return spot(g, k); };
    f.enemy = [c, me = g.nation](int k) { return c->against(me, c->owner[size_t(k)]) || (!c->war(me) && !c->friends(me, c->owner[size_t(k)])); };       // in peace whoever is no friend: a plan is no war yet
    f.free = [c, me = g.nation](int k) { const uint8_t o = c->owner[size_t(k)]; return c->passes(me, o) || c->against(me, o); };
    return f;
}

// ---- The stroke ----------------------------------------------------------------------------------------------------------
// What it would mean if he let go now.
Ui::Painted Ui::propose(const app::Game& g, const std::vector<Spot>& raw, bool holds, double mpp) const {
    Painted out;
    const Campaign& c = *g.war;
    const auto who = inHand(g);
    if (who.empty() || raw.empty()) { out.why = "Select an army first"; return out; }
    const Field f = field(g);
    out.line = raw;
    if (raw.size() > 1) {
        out.line = thin(holds ? ashore(raw, f) : raw, std::clamp(1.5 * mpp, 300.0, 3000.0));
        std::vector<Spot> towns;
        double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
        for (auto& p : out.line) x0 = std::min(x0, p.x), y0 = std::min(y0, p.y), x1 = std::max(x1, p.x), y1 = std::max(y1, p.y);
        const double reach = std::clamp(11 * mpp, 2500.0, 9000.0);
        for (auto& t : c.ground->cities) if (t.people >= 60) if (const Spot s = spot(g, t.cell); s.x > x0 - reach && s.x < x1 + reach && s.y > y0 - reach && s.y < y1 + reach) towns.push_back(s);
        out.line = snap(std::move(out.line), towns, reach);
    }
    const double all = length(out.line);
    out.kind = meant(holds, out.line, f);
    auto name = [&](int h) { return bare(c.hqs[size_t(h)].name); };
    if (out.kind == Stroke::Arrow) {
        const Corps* best = &who[0];
        for (auto& w : who) if (std::hypot(w.at.x - raw[0].x, w.at.y - raw[0].y) < std::hypot(best->at.x - raw[0].x, best->at.y - raw[0].y)) best = &w;
        Directive d = way(out.line, f);
        if (d.objective < 0) { out.why = f.square(out.line.back()) < 0 ? "No land there" : "That is our own land; press C to draw a line to hold"; return out; }
        if (const auto it = pencils_.find(best->hq); it != pencils_.end() && it->second.stance == Stance::Attack) if (const double w = width(g, it->second); w > 0) bounds(g, best->hq, d, w);
        out.parts.push_back({best->hq, 0, all, d});
        out.say = "arrow, " + name(best->hq) + " to " + c.place(d.objective);
        return out;
    }
    if (all < 12e3) { out.why = "Draw it across the land"; return out; }
    const auto pieces = cut(out.line, who, [&](Spot s) { return f.square(s) >= 0; });
    auto corps = [&](int h) -> const Corps* { for (auto& w : who) if (w.hq == h) return &w; return nullptr; };
    double least = 1e18, most = 0;
    for (size_t i = 0; i < pieces.size(); ++i) {
        const Piece& k = pieces[i];
        const Corps& me = *corps(k.hq);
        Directive d;
        if (out.kind == Stroke::Line) {
            Stance s = Stance::Hold;                            // whoever was told to go back keeps doing so, to this line
            if (const auto it = pencils_.find(k.hq); it != pencils_.end() && lined(it->second.stance)) s = it->second.stance;
            d = hold(out.line, k, f, s);
            if (d.line.empty()) { out.why = "No land there"; continue; }
        } else {
            const Spot m = along(out.line, (k.from + k.to) / 2);
            d = attack(out.line, k, me, flank(me, i ? corps(pieces[i - 1].hq) : nullptr, out.line.front(), m), flank(me, i + 1 < pieces.size() ? corps(pieces[i + 1].hq) : nullptr, out.line.back(), m), f);
            if (d.objective < 0) { out.why = "No enemy there for " + name(k.hq); continue; }
        }
        least = std::min(least, k.to - k.from), most = std::max(most, k.to - k.from);
        out.parts.push_back({k.hq, k.from, k.to, d});
    }
    if (out.parts.empty()) return out;
    const int a = int(least / 1000 + 0.5), b = int(most / 1000 + 0.5);
    out.say = out.kind == Stroke::Line ? "line to hold" : "goal line";
    if (who.size() < 2) out.say += ui::say(", %d km", b);
    else out.say += b - a < 3 ? ui::say(", %zu armies, %d km each", out.parts.size(), a) : ui::say(", %zu armies, %d to %d km each", out.parts.size(), a, b);
    return out;
}
Ui::Painted Ui::meaning(const app::Game& g, const std::vector<Spot>& raw, double mpp) const { return tool_ == Tool::WarFront || (tool_ == Tool::WarLine && onFront(g, raw)) ? proposeFront(g, raw, mpp) : propose(g, raw, tool_ == Tool::WarLine, mpp); }
void Ui::remember() {
    undo_.push_back({pencils_, painted_});
    if (undo_.size() > 60) undo_.erase(undo_.begin());
}
bool Ui::undo() {
    if (drawing_) { drawing_ = false, tool_ = Tool::None, live_ = {}; return true; }
    if (undo_.empty()) return false;
    pencils_ = std::move(undo_.back().first), painted_ = std::move(undo_.back().second), undo_.pop_back();
    course_ = -1, grip_ = NoGrip, sound::play(sound::Cue::Pencil);
    return true;
}
void Ui::paintBegin(app::View& v, app::Game& g, Spot at) {
    closeLodge(g);
    drawing_ = true, stroke_ = {}, stroke_.points = {at}, from_ = to_ = at;
    live_ = meaning(g, stroke_.points, v.camera.dist * Camera::pixel(v.h));
}
void Ui::paintOn(app::View& v, app::Game& g, Spot at) {
    const double mpp = v.camera.dist * Camera::pixel(v.h);
    to_ = at;
    if (stroke_.add(at, std::max(400.0, 2.5 * mpp))) live_ = meaning(g, stroke_.points, mpp);
}
void Ui::paintEnd(app::Game& g) {
    const bool click = tool_ != Tool::WarLine;                  // a line to hold has to be drawn
    if (!(mod_ & SDL_KMOD_SHIFT)) tool_ = Tool::None;           // with Shift the tool stays in hand
    drawing_ = false;
    // An arrow over the sea is no order to march: the staff lays out what it takes, landing.cpp.
    if (click && live_.kind == Stroke::Arrow && live_.parts.size() == 1 && live_.parts[0].order.objective >= 0 && landPoint(g, spot(g, live_.parts[0].order.objective))) { live_ = {}, stroke_ = {}; return; }
    if (!live_.parts.empty() && (click || moved_)) {
        remember(), course_ = -1;
        for (auto& k : live_.parts) {
            if (k.order.stance == Stance::Attack) {
                k.order.price = price_, k.order.begins = -1;
                for (int h : attackers(g)) if (const auto it = pencils_.find(h); it != pencils_.end()) k.order.begins = it->second.begins;            // one hour for all in hand
                if (const Hq& q = g.war->hqs[size_t(k.hq)]; holdsFront(g, k.hq)) k.order.against = (g.war->painted(q) ? q.running : q.order).against;       // out of it: direct() knows where it lies
            }
            for (auto& p : painted_) std::erase_if(p.parts, [&](auto& o) { return o.hq == k.hq; });
            pencils_[k.hq] = k.order, joins_.erase(k.hq);
            if (live_.joins >= 0) joins_[k.hq] = {live_.joins, k.order};
            for (int up = g.war->hqs[size_t(k.hq)].parent, n = 0; up >= 0 && n < 8; up = g.war->hqs[size_t(up)].parent, ++n) pencils_.erase(up);      // what stood above them would go out later and wipe theirs
        }
        std::erase_if(painted_, [](auto& p) { return p.parts.empty(); });
        g.report("painted: " + live_.say);
        if (live_.kind != Stroke::Front) painted_.push_back(live_);              // that one is drawn where the front is, not where his hand was
        sound::play(sound::Cue::Pencil);
    }
    if (!live_.why.empty()) refusal_ = live_.why, refusedAt_ = -1;
    live_ = {}, stroke_ = {};
}
// Everything in pencil for those in hand is stamped and sent. False: there was nothing.
bool Ui::signHand(app::Game& g) {
    Campaign& c = *g.war;
    std::vector<std::string> sent;
    std::vector<std::pair<int, Directive>> orders;
    std::string why, what;
    bool any = false;
    Spot at{};
    for (auto& w : inHand(g)) if (auto it = pencils_.find(w.hq); it != pencils_.end()) {
        any = true, catchUp(g, w.hq, it->second);
        const Hq& q = c.hqs[size_t(w.hq)];
        const std::string words = sentence(g, it->second);
        const Reply r = c.direct(w.hq, it->second);
        if (!r) { why = bare(q.name) + ": " + campaign::words(r.answer); continue; }
        did("order");
        if (q.order.stance == campaign::Stance::Attack) did("attack"), helpAttack(g, {w.hq});
        g.report("directive " + q.name + ": " + words + " in " + std::to_string(r.arrives));
        orders.push_back({w.hq, it->second}), sent.push_back(bare(q.name)), what = words, at.x += w.at.x, at.y += w.at.y, pencils_.erase(it);
    }
    if (!any) return false;
    if (!sent.empty()) {
        undo_.clear(), sound::play(sound::Cue::Stamp);          // what is sent is not taken back by an eraser
        std::string who;
        for (size_t i = 0; i < sent.size(); ++i) who += (i ? i + 1 == sent.size() ? " and " : ", " : "") + sent[i];
        const Painted* one = nullptr;
        for (auto& p : painted_) if (p.parts.size() == sent.size() && p.kind != Stroke::Arrow && std::all_of(p.parts.begin(), p.parts.end(), [&](auto& k) { return std::any_of(orders.begin(), orders.end(), [&](auto& o) { return o.first == k.hq && same(o.second, k.order); }); })) one = &p;
        if (sent.size() > 1) what = one ? stretch(g, *one) : "their orders are given.";
        const bool front = std::all_of(orders.begin(), orders.end(), [&](auto& o) { const Directive &a = o.second, &b = orders[0].second; return a.stance == Stance::Hold && a.against && a.against == b.against && a.from == b.from && a.to == b.to; });
        if (sent.size() > 1 && front) what = sentence(g, orders[0].second);
        const size_t waits = size_t(std::count_if(orders.begin(), orders.end(), [&](auto& o) { return o.second.stance == Stance::Attack; }));        // a front is manned at once, in peace too
        if (!c.war(g.nation) && waits) what += waits == orders.size() ? " It begins when war breaks out." : " The attack begins when war breaks out.";
        news_.push_back({c.hour, who + ": " + what, 0, 1, true, {at.x / double(sent.size()), at.y / double(sent.size())}});
    }
    if (!why.empty()) refusal_ = capital(why), refusedAt_ = -1;
    return true;
}
// Everything that lies in pencil, whoever is in hand. One that cannot go is said so, and stays.
void Ui::sendPencils(app::Game& g) {
    const auto hand = g.formations;
    std::vector<int> armies, groups;
    for (auto& [h, d] : pencils_) (g.war->hqs[size_t(h)].level > 2 ? groups : armies).push_back(kStaff + h);
    for (int k : groups) g.formations = {k}, sign(g);
    if (!armies.empty()) g.formations = armies, signHand(g);
    g.formations = hand;
}
// He has let the clock run, and an order of his still lies in pencil: said at once, with Start beside it, until it is sent or rubbed out.
void Ui::pencilSlip(Paint& p, app::Game& g) {
    if (pencils_.empty() || g.paused || !aloft_ || modal() || run_.on || drawing_ || tool_ != Tool::None || ((ask_ || pool_ || lull_) && g.formations.empty()) || slips_.his() || !g.front) return;
    std::string who;
    size_t n = 0;
    for (auto& [h, d] : pencils_) if (++n <= 3) who += (n == 1 ? "" : n == pencils_.size() ? " and " : ", ") + bare(g.war->hqs[size_t(h)].name);
    if (n > 3) who = say("%zu armies", n);
    const std::string t = "Planned, not yet ordered: " + (n == 1 ? who + ", " : "") + (n == 1 ? sentence(g, pencils_.begin()->second) : "the orders for " + who + ".");
    const float s = p.s, w = 420 * s, x = std::floor(p.v.w / 2 - w / 2), y = 50 * s + under_;
    const auto lines = p.wrap(t, 13.5f, w - 30 * s);
    const Rect r{x, y, x + w, y + (17 * float(lines.size()) + 42) * s};
    const Laid laid = lay(p, 52);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 10 * s, s, 52), p.t.box(r.x0, r.y0, r.x0 + 4 * s, r.y1, kBlue);
    hots_.push_back({r, {}, {}, "pencil"});
    float ty = y + 18 * s;
    for (auto& q : lines) p.type(x + 16 * s, ty, q, 13.5f), ty += 17 * s;
    button(p, {x + 16 * s, ty - 6 * s, x + 126 * s, ty + 17 * s}, "Start", 0, false, [this, &g] { sendPencils(g); }, kRed, "pencil:start");
    button(p, {x + 134 * s, ty - 6 * s, x + 244 * s, ty + 17 * s}, "Discard", 0, false, [this] { remember(), pencils_.clear(), sound::play(sound::Cue::Slide); }, kInk, "pencil:drop");
    under_ += r.y1 - r.y0 + 6 * s;                              // what else hangs under the clock hangs below it
}
std::string Ui::stretch(const app::Game& g, const Painted& p) const {
    double from = 1e18, to = 0;                                 // of a stroke whose other pieces have been given something else, only what is left
    for (auto& k : p.parts) from = std::min(from, k.from), to = std::max(to, k.to);
    const auto all = squares(p.parts.empty() ? p.line : part(p.line, from, to), field(g));
    if (all.empty()) return "";
    return std::string(p.kind == Stroke::Line ? "Hold the line from " : "Attack to the line from ") + g.war->place(all.front()) + " to " + g.war->place(all.back()) + ".";
}
bool Ui::dropHand(const app::Game& g) {
    std::vector<int> all;
    for (auto& w : inHand(g)) if (pencils_.count(w.hq)) all.push_back(w.hq);
    if (const int h = openHq(g); h >= 0 && pencils_.count(h) && std::find(all.begin(), all.end(), h) == all.end()) all.push_back(h);
    if (all.empty()) return false;
    remember();
    for (int h : all) pencils_.erase(h);
    tool_ = Tool::None, grip_ = NoGrip;
    return true;
}

// ---- The picture ---------------------------------------------------------------------------------------------------------
const Ui::Painted* Ui::paintedFor(const app::Game& g, int hq) const {
    for (auto& p : painted_) for (auto& k : p.parts) if (k.hq == hq && same(directive(g, hq), k.order)) return &p;
    return nullptr;
}
void Ui::drawPainted(Paint& p, app::Game& g, const Painted& q, bool live) {
    const Campaign& c = *g.war;
    const float s = p.s;
    const double mpp = p.metresPerPixel();
    const auto who = inHand(g);
    if (q.kind == Stroke::Front && live && !q.parts.empty()) { drawFront(p, g, q.parts[0].order, nullptr, 1, false); return; }
    if (q.line.size() < 2) return;
    if (q.kind == Stroke::Arrow || (live && q.parts.empty())) {
        if (!live) return;                                      // once drawn it is the order's own arrow
        std::vector<Spot> way_ = smooth(q.line, 1);
        const uint32_t ink = q.parts.empty() ? alpha(kRed, 0.8f) : kBlue;
        if (q.kind == Stroke::Arrow) {
            if (!q.parts.empty()) if (const Base b = base(g, q.parts[0].hq); b.divisions && std::hypot(b.at.x - way_[0].x, b.at.y - way_[0].y) > 5e3) way_.insert(way_.begin(), b.at);
            p.arrow(p.path(way_), 3 * s, 8 * s, 21 * s, {ink, kHalo, 1.6f * s, 0, true});
        } else p.stroke(p.path(way_), 3 * s, 3 * s, {ink, kHalo, 1.6f * s, 0, true});
        return;
    }
    for (auto& k : q.parts) {
        if (!live && !same(directive(g, k.hq), k.order)) continue;             // he has other orders by now
        const bool pencil = live || pencils_.count(k.hq), mine = live || std::any_of(who.begin(), who.end(), [&](auto& w) { return w.hq == k.hq; });
        const float a = live ? 1 : pencil ? mine ? 1 : 0.7f : mine ? 0.75f : 0.38f;
        Text::Pen pen{alpha(kBlue, a), alpha(kHalo, a * 0.8f), 1.6f * s, 0, true};
        if (pencil && !live) pen.dash = 15 * s;
        const auto drawn = smooth(part(q.line, k.from, k.to), 1);
        p.stroke(p.path(drawn), 3.6f * s, 3.6f * s, pen);
        const Spot m = along(q.line, (k.from + k.to) / 2);
        if (q.kind == Stroke::Line) {                           // teeth on the side away from our troops
            const Spot from = base(g, k.hq).at;
            const double all = length(drawn), every = std::max(17 * s * mpp, all / 80), tooth = 8 * s * mpp;
            for (double d = every / 2; d < all; d += every) {
                const Spot e = along(drawn, d), a_ = along(drawn, std::max(0.0, d - every)), b_ = along(drawn, std::min(all, d + every));
                double nx = -(b_.y - a_.y), ny = b_.x - a_.x;
                const double l = std::hypot(nx, ny) + 1, turn = nx * (from.x - m.x) + ny * (from.y - m.y) > 0 ? -1 : 1;
                nx *= turn / l, ny *= turn / l;
                p.stroke({p.at(e), p.at({e.x + nx * tooth, e.y + ny * tooth})}, 2.2f * s, 2.2f * s, {alpha(kBlue, a), alpha(kHalo, a * 0.7f), 1.2f * s, 0, false});
            }
        }
        if (k.to < length(q.line) - 1) {                        // the joint between two of them: a bar across the line
            const Spot e = along(q.line, k.to), b = along(q.line, std::max(0.0, k.to - 4000)), u = along(q.line, k.to + 4000);
            const double dx = u.x - b.x, dy = u.y - b.y, l = std::hypot(dx, dy) + 1, w = 9 * s * mpp;
            p.stroke({p.at({e.x - dy / l * w, e.y + dx / l * w}), p.at({e.x + dy / l * w, e.y - dx / l * w})}, 3 * s, 3 * s, {alpha(kBlue, a), alpha(kHalo, a * 0.8f), 1.4f * s, 0, false});
        }
        if (live) {                                             // who comes from where, while the hand still moves
            const Base b = base(g, k.hq);
            if (b.divisions && std::hypot(b.at.x - m.x, b.at.y - m.y) > 10e3) p.arrow(p.path({b.at, m}), 1.6f * s, 3 * s, 13 * s, {alpha(kBlue, 0.75f), alpha(kHalo, 0.6f), 1.2f * s, 9 * s, false});
        }
        if (mine && p.v.camera.dist < 3.4e6) {
            // On the far side of the line, where no arrow comes from.
            const std::string t = bare(c.hqs[size_t(k.hq)].name);
            const Spot u = along(q.line, std::max(k.from, (k.from + k.to) / 2 - 6000)), b = along(q.line, std::min(k.to, (k.from + k.to) / 2 + 6000)), from = base(g, k.hq).at;
            double nx = -(b.y - u.y), ny = b.x - u.x;
            const double l = std::hypot(nx, ny) + 1, sign_ = nx * (from.x - m.x) + ny * (from.y - m.y) > 0 ? -1 : 1;
            nx *= sign_ / l, ny *= sign_ / l;
            const float half = p.t.width(t, {13 * s, 0, 0, 0, Text::Typewriter}) / 2;
            auto beside = [&](double off) { Pixel e = p.at(m), h = p.at({m.x + nx * 20e3, m.y + ny * 20e3}); const float dx = h.x - e.x, dy = h.y - e.y, n = std::hypot(dx, dy) + 0.01f; return Pixel{e.x + dx / n * (float(off) * s + half * std::fabs(dx) / n), e.y + dy / n * (float(off) * s + 6 * s) + 4 * s, e.ok && h.ok}; };
            label(p, {beside(10), beside(-14), beside(30)}, t, kBlue, true);
        }
    }
}

// ---- The strip of tools, and the slip for several ---------------------------------------------------------------------------
void Ui::brushStrip(Paint& p, app::Game& g) {
    const bool armies = !inHand(g).empty(), band = !bandOf(g).empty();
    if ((!armies && !band) || modal() || skies_ || waters_) return;
    const float s = p.s, y1 = p.v.h - 12 * s, y0 = std::floor(y1 - 30 * s);
    struct Item { const char* key; const char* word; const char* name; bool on, live; std::function<void()> click; };
    auto pick = [this](Tool t) { return [this, t] { tool_ = tool_ == t ? Tool::None : t; }; };
    std::vector<Item> all = {{"Z", "Front", "brush:front", tool_ == Tool::WarFront, true, pick(Tool::WarFront)}, {"X", "Attack", "brush:attack", tool_ == Tool::WarAttack, true, pick(Tool::WarAttack)}, {"C", "Line", "brush:line", tool_ == Tool::WarLine, true, pick(Tool::WarLine)}, {"Ctrl Z", "Undo", "brush:undo", false, !undo_.empty(), [this] { undo(); }}};
    if (!g.war->war(g.nation) && std::any_of(g.war->units.begin(), g.war->units.end(), [&](const Unit& u) { return u.nation == g.nation && g.war->cadre(u); })) all.insert(all.begin() + 3, Item{"M", "Garrison", "brush:garrison", tool_ == Tool::Move, true, pick(Tool::Move)});         // in peace
    if (!armies) all.clear();
    if (band) all.push_back({"J", "Army", "brush:group", band_.open, true, [this, &g] { if (band_.open) bandClose(g); else bandOpen(g, Band::New); }});        // groups.cpp: a new army, another one, or back
    auto wide = [&](const char* t, float size) { return p.t.width(t, {size * s, 0, 0, 0.012f, Text::Sign}); };
    float w = 6 * s, at[9] = {};
    const int n = int(all.size());
    for (int i = 0; i < n; ++i) at[i] = w, w += wide(all[size_t(i)].key, 12) + wide(all[size_t(i)].word, 13.5f) + 32 * s;
    at[n] = w;
    const Rect r{std::floor(p.v.w / 2 - w / 2), y0, std::floor(p.v.w / 2 + w / 2), y1};
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 7 * s, s, 24);
    hots_.push_back({r, {}, {}});
    for (int i = 0; i < n; ++i) {
        const Item& k = all[size_t(i)];
        const Rect q{r.x0 + at[i], y0 + 4 * s, r.x0 + at[i + 1] - 6 * s, y1 - 4 * s};
        if (k.on) p.t.box(q.x0, q.y0, q.x1, q.y1, alpha(kBlue, 0.85f));
        else if (k.live && over(q)) p.t.box(q.x0, q.y0, q.x1, q.y1, alpha(kBlue, 0.13f));
        const uint32_t ink = k.on ? kPaper : k.live ? kBlue : alpha(kFaint, 0.5f);
        const float kw = wide(k.key, 12) + 8 * s;
        p.t.frame(q.x0 + 4 * s, q.y0 + 3 * s, q.x0 + 4 * s + kw, q.y1 - 3 * s, std::max(1.0f, s), alpha(ink, 0.7f));
        p.sign(q.x0 + 4 * s + kw / 2, q.y0 + 15.5f * s, k.key, 12, ink, Centre), p.sign(q.x0 + kw + 11 * s, q.y0 + 15.5f * s, k.word, 13.5f, ink);
        if (k.live) hots_.push_back({q, k.click, {}, k.name});
    }
}
static std::string days(int hours) { return hours < 36 ? say("%d hours", std::max(1, hours)) : say("%d days", (hours + 12) / 24); }
void Ui::handSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const auto who = inHand(g);
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    const bool drawing = drawing_ && !live_.parts.empty();
    auto live = [&](int h) -> const Share* { if (drawing) for (auto& k : live_.parts) if (k.hq == h) return &k; return nullptr; };
    const Painted* one = drawing && live_.parts.size() == who.size() ? &live_ : nullptr;       // one sentence, if one stroke says it all
    bool all = true, pencil = drawing, front = !who.empty();    // front: all in hand hold the same one
    Directive held;
    for (size_t i = 0; i < who.size(); ++i) { const Share* now = live(who[i].hq); const Directive d = now ? now->order : directive(g, who[i].hq); if (!i) held = d; front &= d.stance == Stance::Hold && d.against && d.against == held.against && d.from == held.from && d.to == held.to; }
    if (!one) for (auto& k : who) { const Painted* q = paintedFor(g, k.hq); all &= q && (!one || q == one), one = q ? q : one; pencil |= pencils_.count(k.hq) > 0; }
    const auto words = p.wrap(front ? sentence(g, held) : all && one && one->kind != Stroke::Arrow ? stretch(g, *one) : pencil ? "Each has its own order." : "Draw an attack with X, a line to hold with C, a front with Z.", 13.5f, w - 24 * s);
    std::vector<std::string> thin;                              // in peace: how many men that is, and who sees it
    if (front) { std::vector<int> staffs; for (auto& k : who) staffs.push_back(k.hq); for (auto& t : thinness(g, staffs, held)) for (auto& q : p.wrap(t, 12.5f, w - 24 * s)) thin.push_back(q); }
    const size_t most = size_t(std::max(1.0f, (p.v.h * 0.62f / s - 116 - float(words.size() + thin.size()) * 16) / 35)), show = std::min(who.size(), most);
    const auto strikes = drawing ? std::vector<int>{} : attackers(g);
    const float h = (52 + float(words.size()) * 16 + float(thin.size()) * 15 + 12 + float(show) * 35 + (show < who.size() ? 18 : 0) + 42) * s + strikeHeight(p, g, strikes, w - 24 * s);
    slip_ = {x1 - w, y1 - h, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Orders", 23), p.sign(r, slip_.y0 + 26 * s, who.size() == 1 ? std::string("1 army") : say("%zu armies", who.size()), 13, kFaint, Right);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = slip_.y0 + 52 * s;
    for (auto& t : words) p.type(x, y, t, 13.5f, pencil ? kBlue : kInk), y += 16 * s;
    for (auto& t : thin) p.sign(x, y, t, 12.5f, kFaint), y += 15 * s;
    y += 4 * s;
    for (size_t i = 0; i < show; ++i) {
        const Hq& q = c.hqs[size_t(who[i].hq)];
        const Share* now = live(who[i].hq);
        const bool draft = now || pencils_.count(who[i].hq) > 0;
        const Directive d = now ? now->order : directive(g, who[i].hq);
        std::string what = d.stance == Stance::Attack && d.objective >= 0 ? c.place(d.objective) : d.against ? "the front" : lined(d.stance) && !d.line.empty() ? c.place(d.line.front()) + " to " + c.place(d.line.back()) : "stands by", then;
        bool bad = false;
        if (draft) {
            const Reply a = c.consider(who[i].hq, d);
            if (!a) then = campaign::words(a.answer), bad = true;
            else if (std::find(strikes.begin(), strikes.end(), who[i].hq) != strikes.end()) then = "arrives in " + hours(a.arrives);         // days, men and odds of those who go are below
            else then = a.march > 0 ? days(a.march) + (a.odds > 0 ? ", " + odds(a.odds) : "") : "arrives in " + hours(a.arrives);
            if (a && !c.war(g.nation) && d.stance == Stance::Attack) then = "begins with the war";
        } else if (const std::string now_ = strikeState(g, who[i].hq); !now_.empty() && q.orderIn < 0) then = now_, bad = q.phase == Hq::Stands;
        else then = q.prepared ? q.held ? "holds; if war comes: " + c.place(q.plan_.objective) : "ready, begins with the war" : q.orderIn >= 0 ? "order arrives in " + hours(q.orderIn) : q.held ? c.war(g.nation) || d.stance != Stance::Attack ? "by your order" : "by your order, when war comes" : "its own plan";
        p.t.box(x, y - 9 * s, r, y - 9 * s + l, kRule);
        const Rect row{slip_.x0 + 5 * s, y - 8 * s, x1 - 5 * s, y + 25 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        const std::string name = bare(q.name);
        p.sign(x, y + 6 * s, name, 13.5f, draft ? kBlue : kInk);
        const float room = r - x - p.t.width(name, {13.5f * s, 0, 0, 0.012f, Text::Sign}) - 12 * s;
        if (lined(d.stance) && !d.line.empty() && p.t.width(what, {10.5f * s, 0, 0, 0, Text::Typewriter}) > room) {     // too long for a row: how much it is, and where it begins
            double km = 0;
            for (size_t j = 1; j < d.line.size(); ++j) km += c.ground->metres(d.line[j - 1], d.line[j]) / 1000;
            what = ui::say("%d km", int(km + 0.5));
        }
        float size = 12.5f;
        while (size > 10.5f && p.t.width(what, {size * s, 0, 0, 0, Text::Typewriter}) > room) size -= 0.5f;
        while (what.size() > 4 && p.t.width(what, {size * s, 0, 0, 0, Text::Typewriter}) > room) chop(what);
        p.type(r, y + 6 * s, what, size, draft ? kBlue : kInk, Right), p.sign(x, y + 21 * s, capital(then), 12, bad ? kRed : kFaint);
        hots_.push_back({row, [this, &g, k = kStaff + who[i].hq] { g.formations = {k}, sound::play(sound::Cue::Paper); }, {}, "order:" + q.name});       // this one alone
        y += 35 * s;
    }
    if (show < who.size()) p.sign(x, y + 6 * s, say("and %zu more", who.size() - show), 12, kFaint), y += 18 * s;
    strikeRows(p, g, strikes, x, r, y - 8 * s);
    y = y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    if (!pencil && strikeButton(p, g, strikes, ok)) return;
    const uint32_t ink = pencil ? kRed : alpha(kFaint, 0.35f);
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(ink, pencil && over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, ink), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(ink, 0.7f));
    stamp(p, ok, "Start", ink);
    if (!pencil) return;
    hots_.push_back({ok, [this, &g] { signHand(g); }, {}, "button:Start"});
    button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, &g] { dropHand(g); });
}

// ---- In the save ---------------------------------------------------------------------------------------------------------
static void put(std::ostream& o, const Directive& d) {
    o << ' ' << int(d.stance) << ' ' << d.objective;
    for (auto* v : {&d.axis, &d.line, &d.left, &d.right}) { o << ' ' << v->size(); for (int32_t c : *v) o << ' ' << c; }
    o << ' ' << d.against.text() << ' ' << d.from << ' ' << d.to << ' ' << d.begins << ' ' << int(d.price) << ' ' << d.many;
}
static bool get(std::istream& in, Directive& d) {
    int s = 0;
    if (!(in >> s >> d.objective) || s < 0 || s > int(Stance::Halt)) return false;
    d.stance = Stance(s);
    for (auto* v : {&d.axis, &d.line, &d.left, &d.right}) {
        size_t n = 0;
        if (!(in >> n) || n > 4096) return false;
        v->resize(n);
        for (int32_t& c : *v) if (!(in >> c)) return false;
    }
    if (!(in >> d.against >> d.from >> d.to >> d.begins >> s) || s < 0 || s >= int(Directive::kPrices)) return false;
    d.price = Directive::Price(s);
    return bool(in >> d.many);
}
void Ui::savePencils(std::ostream& o) const {
    for (auto& [h, d] : pencils_) { o << "pencil " << h; put(o, d); o << "\n"; }
    for (auto& p : painted_) {
        o << "painted " << int(p.kind) << ' ' << p.line.size();
        for (auto& s : p.line) o << ' ' << int64_t(s.x) << ' ' << int64_t(s.y);
        o << ' ' << p.parts.size();
        for (auto& k : p.parts) { o << ' ' << k.hq << ' ' << int64_t(k.from) << ' ' << int64_t(k.to); put(o, k.order); }
        o << "\n";
    }
}
void Ui::readPencil(std::istream& in, bool stroke) {
    if (!stroke) { int h = -1; Directive d; if (in >> h && get(in, d)) pencils_[h] = std::move(d); return; }
    Painted p;
    int kind = 0;
    size_t n = 0, parts = 0;
    if (!(in >> kind >> n) || kind < 0 || kind > int(Stroke::Line) || n < 1 || n > 100000) return;
    p.kind = Stroke::Kind(kind);
    for (size_t i = 0; i < n; ++i) { Spot s; if (!(in >> s.x >> s.y)) return; p.line.push_back(s); }
    if (!(in >> parts) || parts > 256) return;
    for (size_t i = 0; i < parts; ++i) { Share k; if (!(in >> k.hq >> k.from >> k.to) || !get(in, k.order)) return; p.parts.push_back(std::move(k)); }
    painted_.push_back(std::move(p));
}
// What a file says is looked at once, before anybody draws or signs it.
void Ui::provePencils(const app::Game& g) {
    const Campaign& c = *g.war;
    auto fine = [&](int h, const Directive& d) {
        if (h < 0 || size_t(h) >= c.hqs.size() || c.hqs[size_t(h)].nation != g.nation || d.objective < -1 || d.objective >= int(c.ground->size()) || d.from < -1 || d.from >= int(c.ground->size()) || d.to < -1 || d.to >= int(c.ground->size())) return false;
        for (auto* v : {&d.axis, &d.line, &d.left, &d.right}) for (int32_t k : *v) if (k < 0 || size_t(k) >= c.ground->size()) return false;
        return true;
    };
    std::erase_if(pencils_, [&](auto& p) { return !fine(p.first, p.second); });
    for (auto& p : painted_) std::erase_if(p.parts, [&](auto& k) { return !fine(k.hq, k.order); });
    std::erase_if(painted_, [](auto& p) { return p.parts.empty(); });
}
}  // namespace ui
