// A front given to the armies in hand (Z, docs/orders.md, step 3): he clicks a border or a front, or draws along it, and they hold it from then on wherever it moves, in peace
// too. Which posts and who goes where is campaign/front.cpp; here are the hand and the picture: a line on the real front with a tooth for every battalion that is there.
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <set>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;

// The line itself, along the edge between our squares and theirs and not through the middle of ours. One place for each square, so that a stretch of squares is a stretch of it.
static std::vector<Spot> edge(const Campaign& c, const std::vector<int32_t>& line, Nations whom) {
    const Ground& g = *c.ground;
    std::vector<Spot> raw, out;
    for (int32_t q : line) {
        double x = 0, y = 0;
        int n = 0;
        for (int d = 0; d < 8; d += 2) if (const int o = g.step(q, d); o >= 0 && g.land[size_t(o)] && whom.has(c.owner[size_t(o)])) x += kDx[d], y += kDy[d], ++n;
        const double k = n ? 0.42 * kCell / std::max(1.0, std::hypot(x, y)) : 0;
        raw.push_back({g.mapX(q) + x * k, g.mapY(q) + y * k});
    }
    out = raw;                                                  // a hand's line and not a staircase
    for (int turn = 0; turn < 2; ++turn) {
        std::vector<Spot> was = out;
        for (size_t i = 1; i + 1 < was.size(); ++i) out[i] = {(was[i - 1].x + 2 * was[i].x + was[i + 1].x) / 4, (was[i - 1].y + 2 * was[i].y + was[i + 1].y) / 4};
    }
    return out;
}
static double kilometres(const Campaign& c, const std::vector<std::vector<int32_t>>& pieces) {
    double km = 0;
    for (auto& p : pieces) { km += 8; for (size_t k = 1; k < p.size(); ++k) km += c.ground->metres(p[k - 1], p[k]) / 1000; }
    return km;
}

// Our square nearest to a place that has a neighbour, and who he is.
struct Near { int32_t cell = -1; uint8_t him = 0; double far = 1e18; };
static Near beside(const Campaign& c, uint8_t me, Spot s, double reach) {
    const Ground& r = *c.ground;
    Near best;
    const int n = int(reach / kCell) + 1, x0 = int((s.x - r.x0) / kCell), y0 = int((s.y - r.y0) / kCell);
    for (int y = y0 - n; y <= y0 + n; ++y) for (int x = x0 - n; x <= x0 + n; ++x) {
        if (x < 0 || y < 0 || x >= r.w || y >= r.h) continue;
        const int q = y * r.w + x;
        if (!r.land[size_t(q)] || !c.friends(me, c.owner[size_t(q)])) continue;
        for (int d = 0; d < 8; d += 2) if (const int o = r.step(q, d); o >= 0 && r.land[size_t(o)] && c.owner[size_t(o)] && !c.friends(me, c.owner[size_t(o)])) {
            const double far = std::hypot((r.mapX(q) + r.mapX(o)) / 2 - s.x, (r.mapY(q) + r.mapY(o)) / 2 - s.y);
            if (far < reach && far < best.far) best = {q, c.owner[size_t(o)], far};
        }
    }
    return best;
}
// A line drawn along the front, nowhere more than two squares from it, is the front.
bool Ui::onFront(const app::Game& g, const std::vector<Spot>& raw) const {
    const double all = length(raw);
    if (raw.size() < 2 || all < 12e3) return false;
    const int n = std::max(3, int(all / 6000));
    int on = 0;
    for (int i = 0; i <= n; ++i) on += beside(*g.war, g.nation, along(raw, all * i / n), 13e3).cell >= 0;
    return on * 10 >= (n + 1) * 9;
}

// What a click or a stroke with the tool means. A front some army of ours holds already is joined as it is.
Ui::Painted Ui::proposeFront(const app::Game& g, const std::vector<Spot>& raw, double mpp) const {
    Painted out;
    out.kind = Stroke::Front, out.line = raw;
    const Campaign& c = *g.war;
    const auto who = inHand(g);
    if (who.empty() || raw.empty()) { out.why = "Choose an army first"; return out; }
    const double all = length(raw), reach = std::clamp(26 * mpp, 26e3, 90e3);
    const uint8_t me = g.nation;
    auto near = [&](Spot s) { return beside(c, me, s, reach); };
    Directive d;
    d.stance = Stance::Hold;
    if (raw.size() < 2 || all < std::max(12e3, 10 * mpp)) {
        auto off = [&](const std::vector<int32_t>& l) { double m = 1e18; for (int32_t q : l) m = std::min(m, std::hypot(c.ground->mapX(q) - raw[0].x, c.ground->mapY(q) - raw[0].y)); return m; };
        double best = std::clamp(14 * mpp, 16e3, 60e3);
        for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.held && q.nation == me && q.level <= 2 && q.order.stance == Stance::Hold && q.order.against) for (auto& p : c.stretch(me, q.order)) if (const double m = off(p); m < best) best = m, out.joins = int(h), d.against = q.order.against, d.from = q.order.from, d.to = q.order.to;
        if (out.joins < 0) {
            const Near at = near(raw[0]);
            if (at.cell < 0) { out.why = "No border there"; return out; }
            d.against = c.enemies(me, at.him) ? c.nations[me].foes : Nations{at.him};
            const Border b = c.border(me, d.against);
            best = reach + kCell;
            for (auto& p : b.pieces) if (const double m = off(p); m < best) best = m, d.from = p.front(), d.to = p.back();
            for (auto& p : b.rings) if (off(p) < best) { out.why = "They are shut in there; that is no front"; return out; }
            if (d.from < 0) { out.why = "No front there"; return out; }
        }
    } else {
        Near first, last;
        const int n = std::max(2, int(all / 6000));
        for (int i = 0; i <= n; ++i) if (const Near at = near(along(raw, all * i / n)); at.cell >= 0) {
            if (first.cell < 0) first = at;
            last = at, d.against |= c.enemies(me, at.him) ? c.nations[me].foes : Nations{at.him};
        }
        if (first.cell < 0 || first.cell == last.cell) { out.why = "Draw it along a border"; return out; }
        d.from = first.cell, d.to = last.cell;
    }
    const auto pieces = c.stretch(me, d);
    if (pieces.empty()) { out.why = "No border there"; return out; }
    if (pieces.size() == 1 && out.joins < 0) d.from = pieces[0].front(), d.to = pieces[0].back();          // the same whichever way he drew it
    const double km = kilometres(c, pieces);
    float men = 0;
    for (auto& w : who) {
        out.parts.push_back({w.hq, 0, all, d});
        for (int i : under(g, w.hq)) if (const Unit& u = c.units[size_t(i)]; u.inField() && !u.held) men += float(c.types[size_t(u.type)].battalions) * float(u.men) / float(std::max(1, u.start));
    }
    out.say = "front, " + (who.size() > 1 ? ui::say("%zu armies, ", who.size()) : std::string()) + ui::say("%d km", int(km + 0.5)) + (men > 1 ? ui::say(", a battalion for %.1f km", km / men) : "");
    return out;
}

// A front he has joined with a pencil mark may have moved since: what he signs is the front as it is held now.
void Ui::catchUp(const app::Game& g, int hq, Directive& d) {
    const auto it = joins_.find(hq);
    if (it == joins_.end()) return;
    const auto& [h, was] = it->second;
    if (d.against && d.against == was.against && d.from == was.from && d.to == was.to && size_t(h) < g.war->hqs.size()) if (const Directive& now = g.war->hqs[size_t(h)].order; now.stance == Stance::Hold && now.against == was.against) d.from = now.from, d.to = now.to;
    joins_.erase(it);
}

const FrontView& Ui::frontOf(const app::Game& g, int hq) {
    if (frontsAt_ != g.war->hour || frontsOf_ != g.war->version) fronts_.clear(), frontsAt_ = g.war->hour, frontsOf_ = g.war->version;
    auto it = fronts_.find(hq);
    return it != fronts_.end() ? it->second : fronts_[hq] = g.war->front(hq);
}

// Teeth: every battalion that stands there is one, from high up every regiment. Where nobody stands the line is bare.
void Ui::drawFront(Paint& p, app::Game& g, const Directive& d, const FrontView* v, float ink, bool pencil) {
    const Campaign& c = *g.war;
    const float s = p.s;
    const double mpp = p.metresPerPixel();
    const Nations whom = c.whom(g.nation, d);
    const auto pieces = v ? v->pieces : c.stretch(g.nation, d);
    Text::Pen pen{alpha(kBlue, ink), alpha(kHalo, ink * 0.8f), 1.8f * s, 0, true};
    if (pencil) pen.dash = 15 * s;
    for (size_t k = 0; k < pieces.size(); ++k) {
        auto line = edge(c, pieces[k], whom);
        if (line.empty()) continue;
        if (line.size() == 1) line = {{line[0].x - 3000, line[0].y}, {line[0].x + 3000, line[0].y}};
        p.stroke(p.path(smooth(line, 1)), 4.6f * s, 4.6f * s, pen);
        if (!v) continue;
        // The enemy is on the left of the line, as border() goes along it.
        for (auto& part : v->parts) if (part.piece == int(k) && part.unit >= 0 && part.last >= part.first) {
            const Unit& u = c.units[size_t(part.unit)];
            const bool there = u.inField() && u.post >= 0 && c.ground->apart(u.cell, u.post) <= 1;
            const auto own = std::vector<Spot>(line.begin() + part.first, line.begin() + std::min<long>(long(line.size()), part.last + 1));
            const double before = part.first ? std::hypot(line[size_t(part.first)].x - line[size_t(part.first) - 1].x, line[size_t(part.first)].y - line[size_t(part.first) - 1].y) / 2 : 0;
            std::vector<Spot> on = own;
            if (part.first) on.insert(on.begin(), {(line[size_t(part.first)].x + line[size_t(part.first) - 1].x) / 2, (line[size_t(part.first)].y + line[size_t(part.first) - 1].y) / 2});
            if (size_t(part.last) + 1 < line.size()) on.push_back({(line[size_t(part.last)].x + line[size_t(part.last) + 1].x) / 2, (line[size_t(part.last)].y + line[size_t(part.last) + 1].y) / 2});
            (void)before;
            const double all = length(on);
            if (all < 100) continue;
            int n = std::max(1, int(std::lround(part.men)));
            if (all / n < 5 * s * mpp) n = std::max(1, (n + 1) / 3);
            const double tooth = 9 * s * mpp;
            for (int i = 0; i < n; ++i) {
                const double at_ = all * (i + 0.5) / n;
                const Spot e = along(on, at_), a = along(on, std::max(0.0, at_ - 5000)), b = along(on, std::min(all, at_ + 5000));
                const double dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy) + 1;
                p.stroke({p.at(e), p.at({e.x - dy / l * tooth, e.y + dx / l * tooth})}, 2.4f * s, 2.4f * s, {alpha(kBlue, there ? ink : ink * 0.3f), alpha(kHalo, ink * (there ? 0.7f : 0.2f)), 1.2f * s, 0, false});
            }
        }
    }
    if (!v || p.v.camera.dist > 1.6e6) return;
    // Who is on his way to his post, and who lies in reserve behind it.
    auto way = [&](const Unit& u) { if (u.inField() && !u.held && u.post >= 0 && c.ground->apart(u.cell, u.post) > 1) p.arrow(p.path({spot(g, u.cell), spot(g, u.post)}), 1.4f * s, 2.6f * s, 11 * s, {alpha(kBlue, 0.7f * ink), alpha(kHalo, 0.5f), 1.2f * s, 8 * s, false}); };
    for (auto& part : v->parts) if (part.unit >= 0) way(c.units[size_t(part.unit)]);
    for (int32_t i : v->reserve) {
        const Unit& u = c.units[size_t(i)];
        if (!u.inField()) continue;
        way(u);
        const Pixel q = p.at(spot(g, u.post));
        if (!q.ok) continue;
        p.t.disc(q.x, q.y + 17 * s, 8 * s, alpha(kPaper, 0.95f * ink), alpha(kBlue, ink));
        p.sign(q.x, q.y + 21.5f * s, "R", 12, alpha(kBlue, ink), Centre);
    }
}

// Field works of ours along a border or a front, manned or not (campaign/quiet.cpp, campaign/paths.cpp): the mapmaker's sign for a fortified line, a little behind it. Looked up once a day.
void Ui::drawWorks(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    if (c.earth.empty() || p.v.camera.dist > 1.8e6 || p.v.camera.dist < 25e3) return;
    if (worksDay_ != c.hour / 24 || worksOf_ != &c) {
        worksDay_ = c.hour / 24, worksOf_ = &c, dugIn_.clear(), strongholds_.clear();
        std::set<int> drawn;
        Nations others;
        for (int n = 1; n < c.here(); ++n) if (!c.friends(g.nation, uint8_t(n))) others.add(n);
        for (auto& piece : c.border(g.nation, others).pieces) {
            const auto line = edge(c, piece, others);
            for (size_t i = 0; i < line.size();) {
                size_t k = i;
                int sum = 0;
                for (int m; k < line.size() && (m = c.made(piece[k], g.nation)) >= 150; ++k) sum += m;
                if (k - i >= 3) for (size_t j = i; j < k; ++j) drawn.insert(piece[j]);
                if (k - i >= 3) dugIn_.push_back({smooth(std::vector<Spot>(line.begin() + long(i), line.begin() + long(k)), 1), (sum / int(k - i) + 5) / 10, {}});
                i = std::max(k, i + 1);
            }
        }
        // The others lie together round a place. What touches a line that is drawn belongs to it.
        std::set<int> left;
        for (auto& e : c.earth) if (e.made >= 150 && c.friends(g.nation, e.nation)) left.insert(e.cell);
        while (!left.empty()) {
            std::vector<int> heap{*left.begin()};
            left.erase(left.begin());
            double x = 0, y = 0;
            int64_t sum = 0;
            bool known = false;
            for (size_t i = 0; i < heap.size(); ++i) {
                x += c.ground->mapX(heap[i]), y += c.ground->mapY(heap[i]), sum += c.made(heap[i], g.nation), known |= drawn.count(heap[i]) != 0;
                for (int d = 0; d < 8; ++d) if (const int q = c.ground->step(heap[i], d); q >= 0 && left.erase(q)) heap.push_back(q);
            }
            const double n = double(heap.size());
            if (known || heap.size() < 3) continue;
            const Spot at{x / n, y / n};
            int middle = heap[0];
            for (int q : heap) if (std::hypot(c.ground->mapX(q) - at.x, c.ground->mapY(q) - at.y) < std::hypot(c.ground->mapX(middle) - at.x, c.ground->mapY(middle) - at.y)) middle = q;
            Stronghold w{at, int((double(sum) / n + 5) / 10), c.place(middle), false};
            for (auto& m : c.landmarks) if (std::hypot(m.x - at.x, m.y - at.y) < 20e3) w.name = m.name, w.marked |= m.sign != "works";         // what a letter has built there has a name, and most of it a sign
            strongholds_.push_back(std::move(w));
        }
        for (auto& w : dugIn_) {                                // called after the place whose works they are
            const Spot m = along(w.line, length(w.line) / 2);
            double near_ = 45e3;
            for (auto& k : c.landmarks) if (const double d = std::hypot(k.x - m.x, k.y - m.y); k.sign == "works" && d < near_) near_ = d, w.name = k.name;
        }
        if (!dugIn_.empty() || !strongholds_.empty()) g.report(say("war held: works on the map, %zu", dugIn_.size() + strongholds_.size()));
    }
    const float s = p.s;
    const double mpp = p.metresPerPixel();
    for (auto& w : strongholds_) {
        const Pixel q = p.at(w.at);
        if (!q.ok) continue;
        const float r = 5.2f * s;
        if (!w.marked) for (float more : {1.4f * s, 0.0f}) {                   // a halo, and the sign over it: a low roof of concrete with its slit
            const uint32_t ink = more > 0 ? alpha(kHalo, 0.75f) : alpha(kInk, 0.85f);
            p.t.disc(q.x, q.y, r + more, ink, 0), p.t.box(q.x - 1.5f * r - more, q.y - more, q.x + 1.5f * r + more, q.y + r + more, ink);
        }
        if (!w.marked) p.t.box(q.x - 0.9f * r, q.y + 0.6f * s, q.x + 0.9f * r, q.y + 2.2f * s, kHalo);
        if (p.v.camera.dist < 900e3) label(p, {{q.x, q.y + (w.marked ? 26 : 20) * s, true}, {q.x, q.y - 14 * s, true}}, (std::islower(uint8_t(w.name[0])) ? say("Works %s, %d %%", w.name.c_str(), w.made) : say("Works at %s, %d %%", w.name.c_str(), w.made)), kInk, false);
    }
    const DugIn* longest = nullptr;
    for (auto& w : dugIn_) {
        const double all = length(w.line), step = std::max(8 * s * mpp, all / 600);
        if (all < 4 * step) continue;
        if (!longest || all > length(longest->line)) longest = &w;
        std::vector<Spot> wall;
        for (int i = 0; i * step < all; ++i) {
            const Spot a = along(w.line, i * step), b = along(w.line, std::min(all, (i + 1) * step));
            const double dx = b.x - a.x, dy = b.y - a.y, l = std::hypot(dx, dy) + 1, off = (i % 2 ? 9 : 4) * s * mpp;
            wall.push_back({a.x + dy / l * off, a.y - dx / l * off}), wall.push_back({b.x + dy / l * off, b.y - dx / l * off});           // on our side: the others are on the left
        }
        p.stroke(p.path(wall), 1.5f * s, 1.5f * s, {alpha(kInk, 0.8f), alpha(kHalo, 0.7f), 1.2f * s, 0, true});
    }
    if (!longest || p.v.camera.dist > 900e3) return;
    // Its name behind it, clear of it whichever way it runs: of the longest, and of each that has one of its own.
    for (auto& w : dugIn_) if (&w == longest || (!w.name.empty() && length(w.line) > 60 * s * mpp)) {
        const double all = length(w.line);
        const Spot m = along(w.line, all / 2), a = along(w.line, all * 0.45), b = along(w.line, all * 0.55);
        const double l = std::hypot(b.x - a.x, b.y - a.y) + 1, far = 20 * s * mpp;
        const Pixel q = p.at(m), o = p.at({m.x + (b.y - a.y) / l * far, m.y - (b.x - a.x) / l * far});
        if (!q.ok || !o.ok) continue;
        const float nx = (o.x - q.x) / (20 * s), ny = (o.y - q.y) / (20 * s), clear = 24 + (w.name.empty() ? 62.0f : 34.0f + 4 * float(w.name.size())) * std::abs(nx);
        label(p, {{q.x + nx * clear * s, q.y + ny * clear * s + 4 * s, true}}, w.name.empty() ? say("Field works, %d %%", w.made) : say("Works at %s, %d %%", w.name.c_str(), w.made), kInk, false);
    }
}

// All of them, each once: those who hold the same one have one line together. And what is in pencil.
void Ui::drawFronts(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const auto hand = inHand(g);
    auto held = [&](int h) { return std::any_of(hand.begin(), hand.end(), [&](auto& w) { return w.hq == h; }); };
    auto alike = [](const Directive& a, const Directive& b) { return a.against == b.against && a.from == b.from && a.to == b.to; };
    std::vector<int> done;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == g.nation && c.painted(c.hqs[h]) && c.hqs[h].running.against) {
        const Directive& d = c.hqs[h].running;
        if (std::any_of(done.begin(), done.end(), [&](int k) { return alike(c.hqs[size_t(k)].running, d); })) continue;
        done.push_back(int(h));
        bool mine = false;
        for (size_t k = h; k < c.hqs.size(); ++k) mine |= c.hqs[k].nation == g.nation && c.painted(c.hqs[k]) && alike(c.hqs[k].running, d) && held(int(k));
        drawFront(p, g, d, &frontOf(g, int(h)), mine ? 1.0f : 0.62f, false);
    }
    std::vector<Directive> drawn;                               // signed and on its way, or in pencil
    auto draft = [&](const Directive& d) {
        if (d.stance != Stance::Hold || !d.against || std::any_of(drawn.begin(), drawn.end(), [&](auto& o) { return alike(o, d); }) || std::any_of(done.begin(), done.end(), [&](int k) { return alike(c.hqs[size_t(k)].running, d); })) return;
        drawn.push_back(d), drawFront(p, g, d, nullptr, 0.9f, true);
    };
    for (auto& [h, d] : pencils_) draft(d);
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.held && q.orderIn >= 0 && !pencils_.count(int(h))) draft(q.order);
}
}  // namespace ui
