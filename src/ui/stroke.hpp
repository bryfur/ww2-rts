// A stroke of the pencil over the map of the war, and what it means for the armies in hand: docs/orders.md, step 1. No graphics and no window here; the hand
// that draws it is brush.cpp, the test test_stroke.cpp. All lengths in metres of the map.
#pragma once
#include "spot.hpp"
#include "campaign/campaign.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>

namespace ui {
struct Stroke {
    enum Kind { Goal, Arrow, Line, Front };                            // where they shall stand in the end; the way one of them shall go; where they shall stand and hold
    std::vector<Spot> points;

    // The hand goes on. Not every trembling is a point.
    bool add(Spot p, double least) {
        if (!points.empty() && std::hypot(points.back().x - p.x, points.back().y - p.y) < least) return false;
        points.push_back(p);
        return true;
    }
};
inline double length(const std::vector<Spot>& p) { double l = 0; for (size_t i = 1; i < p.size(); ++i) l += std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y); return l; }
inline Spot along(const std::vector<Spot>& p, double d) {
    for (size_t i = 1; i < p.size(); ++i) {
        const double l = std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y);
        if (d <= l && l > 0) { const double t = std::max(0.0, d / l); return {p[i - 1].x + (p[i].x - p[i - 1].x) * t, p[i - 1].y + (p[i].y - p[i - 1].y) * t}; }
        d -= l;
    }
    return p.back();
}
inline std::vector<Spot> part(const std::vector<Spot>& p, double from, double to) {
    std::vector<Spot> out{along(p, from)};
    double at = 0;
    for (size_t i = 1; i + 1 < p.size(); ++i) { at += std::hypot(p[i].x - p[i - 1].x, p[i].y - p[i - 1].y); if (at > from + 1 && at < to - 1) out.push_back(p[i]); }
    out.push_back(along(p, to));
    return out;
}
// The corners that matter, the ends always: whatever lies nearer than `off` to the line between them goes.
inline std::vector<size_t> corners(const std::vector<Spot>& p, double off) {
    if (p.size() < 3) { std::vector<size_t> all(p.size()); for (size_t i = 0; i < all.size(); ++i) all[i] = i; return all; }
    std::vector<uint8_t> keep(p.size());
    keep.front() = keep.back() = 1;
    std::vector<std::pair<size_t, size_t>> todo{{0, p.size() - 1}};
    while (!todo.empty()) {
        const auto [a, b] = todo.back();
        todo.pop_back();
        double most = off;
        size_t at = 0;
        const double dx = p[b].x - p[a].x, dy = p[b].y - p[a].y, l2 = dx * dx + dy * dy;
        for (size_t i = a + 1; i < b; ++i) {
            const double px = p[i].x - p[a].x, py = p[i].y - p[a].y, t = l2 > 0 ? std::clamp((px * dx + py * dy) / l2, 0.0, 1.0) : 0;
            if (const double d = std::hypot(px - t * dx, py - t * dy); d > most) most = d, at = i;
        }
        if (at) keep[at] = 1, todo.push_back({a, at}), todo.push_back({at, b});
    }
    std::vector<size_t> out;
    for (size_t i = 0; i < p.size(); ++i) if (keep[i]) out.push_back(i);
    return out;
}
inline std::vector<Spot> thin(const std::vector<Spot>& p, double off) { std::vector<Spot> out; for (size_t i : corners(p, off)) out.push_back(p[i]); return out; }
// As a hand would have drawn it, not a ruler.
inline std::vector<Spot> smooth(const std::vector<Spot>& p, int times = 2) {
    std::vector<Spot> now = p;
    for (int k = 0; k < times && now.size() > 2; ++k) {
        std::vector<Spot> next{now.front()};
        for (size_t i = 0; i + 1 < now.size(); ++i) {
            const Spot a = now[i], b = now[i + 1];
            if (i) next.push_back({a.x * 0.75 + b.x * 0.25, a.y * 0.75 + b.y * 0.25});
            if (i + 2 < now.size()) next.push_back({a.x * 0.25 + b.x * 0.75, a.y * 0.25 + b.y * 0.75});
        }
        next.push_back(now.back()), now = std::move(next);
    }
    return now;
}
// A line that passes close by a town goes through it: the nearest point of it is drawn there, its neighbours a little.
inline std::vector<Spot> snap(std::vector<Spot> p, const std::vector<Spot>& towns, double reach) {
    if (p.size() < 2 || reach <= 0) return p;
    for (const Spot& t : towns) {
        double best = reach;
        size_t at = p.size();
        for (size_t i = 0; i < p.size(); ++i) if (const double d = std::hypot(p[i].x - t.x, p[i].y - t.y); d < best) best = d, at = i;
        if (at == p.size()) continue;
        const double dx = t.x - p[at].x, dy = t.y - p[at].y;
        const Spot was = p[at];
        for (Spot& q : p) { const double f = 1 - std::hypot(q.x - was.x, q.y - was.y) / (reach * 3); if (f > 0) q.x += dx * f * f, q.y += dy * f * f; }
    }
    return p;
}

// ---- What it means for the armies in hand -----------------------------------------------------------------------------
struct Corps { int hq = -1; Spot at; double wide = 0; int divisions = 1; };       // one of those in hand: where its troops stand, and on what width
struct Piece { int hq = -1; double from = 0, to = 0; };         // its share of the stroke

// From one end of the stroke to the other, as they stand; each by its number of divisions. What lies over water counts for nobody.
inline std::vector<Piece> cut(const std::vector<Spot>& p, std::vector<Corps> who, const std::function<bool(Spot)>& land) {
    std::vector<Piece> out;
    if (p.size() < 2 || who.empty()) return out;
    // Which way it runs: from the middle of its first third to that of its last, so that a hook at an end does not turn it round.
    const double all = length(p);
    Spot a{0, 0}, b{0, 0};
    for (int k = 0; k < 8; ++k) { const Spot u = along(p, all * k / 24), v = along(p, all - all * k / 24); a.x += u.x / 8, a.y += u.y / 8, b.x += v.x / 8, b.y += v.y / 8; }
    if (std::hypot(b.x - a.x, b.y - a.y) < all * 0.02) a = p.front(), b = p.back();
    auto lies = [&](const Corps& c) { return c.at.x * (b.x - a.x) + c.at.y * (b.y - a.y); };
    std::sort(who.begin(), who.end(), [&](const Corps& x, const Corps& y) { const double u = lies(x), v = lies(y); return u != v ? u < v : x.hq < y.hq; });
    const int n = std::clamp(int(all / 1000), 32, 4000);        // in steps of about a kilometre
    std::vector<double> firm(size_t(n) + 1);
    for (int i = 0; i < n; ++i) firm[size_t(i) + 1] = firm[size_t(i)] + (land(along(p, all * (i + 0.5) / n)) ? 1 : 0);
    if (firm.back() <= 0) for (int i = 0; i <= n; ++i) firm[size_t(i)] = i;
    double sum = 0, had = 0, from = 0;
    for (auto& c : who) sum += std::max(1, c.divisions);
    for (size_t k = 0; k < who.size(); ++k) {
        had += std::max(1, who[k].divisions);
        double to = all;
        if (k + 1 < who.size()) {
            const double want = firm.back() * had / sum;
            const size_t i = size_t(std::lower_bound(firm.begin(), firm.end(), want) - firm.begin());
            const double before = firm[i - 1], step = firm[i] - before;
            to = all * (double(i) - 1 + (step > 0 ? (want - before) / step : 1)) / n;
        }
        out.push_back({who[k].hq, from, to}), from = to;
    }
    return out;
}

struct Field {                                                  // the map, as far as a stroke asks
    std::function<int(Spot)> square;                            // the land square there, or -1
    std::function<int(Spot)> any;                               // the same, sea as well
    std::function<Spot(int)> middle;
    std::function<bool(int)> enemy;                             // held by somebody we fight, or are about to
    std::function<bool(int)> free;                              // where our troops may stand
};
// A line to hold that runs along a border slides on to our side of it, where the hand has strayed over by no more than some squares.
inline std::vector<Spot> ashore(const std::vector<Spot>& p, const Field& f, double most = 26e3) {
    std::vector<Spot> out;
    const double all = length(p);
    const int n = std::max(1, int(all / 4000));
    for (int i = 0; i <= n; ++i) {
        const Spot at = along(p, all * i / n);
        const int c = f.square(at);
        if (c < 0 || f.free(c)) { out.push_back(at); continue; }
        double best = most;
        Spot to = at;
        for (double y = -24e3; y <= 24e3; y += 8e3) for (double x = -24e3; x <= 24e3; x += 8e3) if (const int q = f.square({at.x + x, at.y + y}); q >= 0 && f.free(q)) {
            const Spot m = f.middle(q);
            if (const double d = std::hypot(m.x - at.x, m.y - at.y); d < best) best = d, to = m;
        }
        out.push_back(to);
    }
    return out;
}
// Its squares in order, each once in a row; of water nothing.
inline std::vector<int32_t> squares(const std::vector<Spot>& p, const Field& f) {
    std::vector<int32_t> out;
    const double all = length(p);
    const int n = std::max(1, int(all / 2000));
    for (int i = 0; i <= n; ++i) if (const int c = f.square(p.size() > 1 ? along(p, all * i / n) : p[0]); c >= 0 && (out.empty() || out.back() != c)) out.push_back(c);
    return out;
}
inline Stroke::Kind meant(bool holds, const std::vector<Spot>& p, const Field& f) {
    if (holds) return Stroke::Line;
    const int c = f.square(p.front());
    return c >= 0 && f.enemy(c) && length(p) > 12e3 ? Stroke::Goal : Stroke::Arrow;             // begun on our own ground, or no more than a point
}

// A share of the goal line as an order to its army: the middle enemy square of it, and between which boundaries. `left` and `right`: where those begin, by our troops.
inline campaign::Directive attack(const std::vector<Spot>& p, const Piece& k, const Corps& who, Spot first, Spot last, const Field& f) {
    campaign::Directive d;
    d.stance = campaign::Stance::Attack;
    const double mid = (k.from + k.to) / 2, half = (k.to - k.from) / 2;
    for (double off = 0; off <= half && d.objective < 0; off += 1000) for (double s : {-1.0, 1.0}) if (const int c = f.square(along(p, mid + s * off)); c >= 0 && f.enemy(c)) { d.objective = c; break; }
    if (d.objective < 0 || k.to - k.from < 16e3) return d;
    const Spot a = along(p, k.from), b = along(p, k.to), o = f.middle(d.objective);
    const double vx = o.x - who.at.x, vy = o.y - who.at.y;
    const bool leftFirst = vx * (a.y - b.y) - vy * (a.x - b.x) > 0;             // whether the stroke runs from the attacker's left to his right
    for (int side = 0; side < 2; ++side) {
        const bool one = (side == 0) == leftFirst;
        const int from = f.any(one ? first : last), to = f.any(one ? a : b);
        if (from >= 0 && to >= 0 && from != to) (side ? d.right : d.left) = {from, to};
    }
    return d;
}
// The flank of an army on the side of one end of the stroke, across the way to its goal; or the middle between it and its neighbour there.
inline Spot flank(const Corps& c, const Corps* next, Spot end, Spot goal) {
    if (next) return {(c.at.x + next->at.x) / 2, (c.at.y + next->at.y) / 2};
    const double vx = goal.x - c.at.x, vy = goal.y - c.at.y, l = std::hypot(vx, vy) + 1, side = vx * (end.y - c.at.y) - vy * (end.x - c.at.x) > 0 ? 1 : -1;
    const double w = std::max(c.wide, 24e3) / 2;
    return {c.at.x - vy / l * side * w, c.at.y + vx / l * side * w};
}
// The painted way as an order: the places on it where it bends, and its end. Ground that is ours needs no taking.
inline campaign::Directive way(const std::vector<Spot>& p, const Field& f) {
    campaign::Directive d;
    d.stance = campaign::Stance::Attack;
    const std::vector<int32_t> all = squares(p, f);
    std::vector<Spot> at;
    for (int32_t c : all) at.push_back(f.middle(c));
    size_t end = all.size();
    while (end > 0 && !f.enemy(all[end - 1])) --end;
    if (!end) return d;
    d.objective = all[--end];
    at.resize(end + 1);
    for (size_t i : corners(at, 9000)) if (i && i < end && f.enemy(all[i])) {
        const Spot q = at[i], last = d.axis.empty() ? Spot{1e18, 1e18} : f.middle(d.axis.back());
        if (std::hypot(q.x - last.x, q.y - last.y) >= 24e3 && std::hypot(q.x - at.back().x, q.y - at.back().y) >= 24e3) d.axis.push_back(all[i]);
    }
    return d;
}
inline campaign::Directive hold(const std::vector<Spot>& p, const Piece& k, const Field& f, campaign::Stance s = campaign::Stance::Hold) {
    campaign::Directive d;
    d.stance = s;
    std::vector<int32_t> all = squares(part(p, k.from, k.to), f);
    if (std::any_of(all.begin(), all.end(), [&](int32_t c) { return f.free(c); })) std::erase_if(all, [&](int32_t c) { return !f.free(c); });        // a corner of somebody else's land in between is passed by
    std::vector<Spot> at;
    for (int32_t c : all) at.push_back(f.middle(c));
    for (size_t i : corners(at, 6000)) d.line.push_back(all[i]);
    return d;
}
}  // namespace ui
