// "Paths": the long aims of a country, side by side, and the steps that lead there (docs/paths.md, src/states/paths.cpp). Above the paths as columns: a photograph, what it is about, and its steps on one
// line, done, open and shut. Below what one looks at: what a step brings and takes, how long it is, what it needs and what those who are asked would say. One click begins it. F2.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "campaign/chancellery.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace ui {
using states::States;
using states::Data;
namespace {
std::string within(const Text& t, std::string w, float size, float room) {          // cut to what fits
    const Text::Style st{size, 0, 0, 0.012f, Text::Sign};
    if (t.width(w, st) <= room) return w;
    while (w.size() > 3 && t.width(w + "...", st) > room) chop(w);
    while (!w.empty() && w.back() == ' ') w.pop_back();
    return w + "...";
}
std::string shortDay(int day, int today) { const std::string s = calendar::words(day), t = calendar::words(today); const size_t k = s.rfind(' '), m = t.rfind(' '); return k != s.npos && m != t.npos && s.substr(k) == t.substr(m) ? s.substr(0, k) : s; }       // the year only where it is another one
}  // namespace

// Their names, for the page on which he chooses a country. Read once for each start.
std::string Ui::pathNames(const std::string& id, bool war) {
    static std::map<bool, Data> all;
    auto [at, fresh] = all.try_emplace(war);
    if (std::string error; fresh && !states::read(countries() + "/../states", war ? "1939-09-01" : "1936-01-01", at->second, error)) at->second = {};
    std::string t;
    for (auto& q : at->second.paths) if (q.here && at->second.powers[size_t(q.power)].id == id) t += (t.empty() ? "" : " / ") + q.title;
    return t;
}
// Worked out once a day, and when he has done something: what stands on the page. The sums of those who are asked take some tenths of a millisecond each.
void Ui::pathsTell(app::Game& g) {
    if (!g.war || !g.war->cabinets || (pathsDay_ == g.war->hour / 24 && !g.answers.empty())) return;
    if (pathsDay_ == g.war->hour / 24) return;
    const auto& c = *g.war;
    const auto& s = c.cabinets.states;
    const auto& d = *c.cabinets.data;
    pathsDay_ = c.hour / 24, lanes_.clear();
    const int me = c.cabinets.power[g.nation];
    if (me < 0) return;
    for (size_t k = 0; k < d.paths.size(); ++k) if (const auto& q = d.paths[k]; q.power == me && q.here) {
        Lane a;
        a.path = int(k), a.state = s.walk(int(k)).state, a.barred = s.barred(int(k));
        const int next = s.next(int(k));
        for (int i : q.steps) if (s.here(i)) {
            const auto& t = d.steps[size_t(i)];
            Stone b;
            b.step = i, b.done = s.stepped(i), b.next = i == next, b.shut = b.done ? "" : s.shut(i), b.due = s.stride(i).state == States::Stride::Going ? s.stride(i).due : -1, b.from = s.stride(i).from;
            b.asked = s.stride(i).state == States::Stride::Asking, b.lost = s.stride(i).state == States::Stride::Lost;
            int on = b.done ? s.doneOn(t.row) : -1;
            if (b.done && on < 0 && t.act >= 0) { const auto& act = d.acts[size_t(t.act)]; on = act.what == states::Row::Claim ? s.crisis(act.about[0]).moved : s.doneOn(t.act); }
            b.word = b.done ? (on >= 0 ? shortDay(on, pathsDay_) : "done") : b.lost ? "failed" : b.asked ? "waiting for an answer" : b.due >= 0 ? "until " + shortDay(b.due, pathsDay_) : t.act >= 0 ? "decision" : t.days ? std::to_string(t.days) + " days" : "";
            for (auto& x : campaign::effectsSaid(c, t.gives)) b.gives.push_back({x.text, x.good});
            for (auto& x : campaign::effectsSaid(c, t.takes)) b.takes.push_back({x.text, false});          // a price is a price, also where a number grows
            if (t.act >= 0) if (const auto& a_ = d.acts[size_t(t.act)]; a_.what == states::Row::Claim) for (int x : a_.about) b.gives.push_back({"We claim it: " + d.questions[size_t(x)].title + ".", true});
            for (auto& [f, words] : t.needs) b.needs.push_back({words.empty() ? s.said(f[0], me, f[0].no) : words, s.holds(f)});
            if (!b.done) for (auto& x : s.asked(i)) {
                Said h;
                h.who = s.The(x.to);
                if (s.granted(me, x)) h.yes = 1, h.why = "It is so already.";
                else if (const auto deal = s.deal(me, x); deal.kind == states::Deal::kKinds) h.yes = -1, h.sure = States::Report::Certain, h.why = "It cannot be asked for that today.";
                else {
                    const auto w = s.answers(i, x);
                    h.yes = w.yes() ? 1 : -1, h.sure = w.sure;
                    int n = 0;
                    for (auto& term : w.terms) if ((term.weight > 0) == w.yes() && !term.common && n < 2) h.why += (n++ ? " " : "") + term.text + ".";
                    if (h.why.empty()) for (auto& term : w.terms) if ((term.weight > 0) == w.yes()) { h.why = term.text + "."; break; }
                }
                b.says.push_back(h);
            }
            b.odds = t.odds < 100 ? s.odds(i) : 100;
            for (auto& m : t.more) b.more.push_back({m.text + (m.size > 0 ? ": +" : ": ") + std::to_string(m.size), !s.holds(m.when) ? 0 : m.size});
            a.stones.push_back(std::move(b));
        }
        for (auto& [f, words] : q.fails) a.ends.push_back(words);
        lanes_.push_back(std::move(a));
    }
}

void Ui::pathsOpen(app::Game& g) {
    if (!g.war || !g.war->cabinets || !begun_) return;
    pathsOpen_ = true, pathsSeen_ = g.war->cabinets.data.get(), pathsDay_ = freshDay_ = -1, laneAt_ = 0, stoneAt_ = -1;
    pathsTell(g);
    for (size_t i = 0; i < lanes_.size(); ++i) if (lanes_[i].state == States::Walk::Taken) {
        laneAt_ = int(i);
        for (size_t k = 0; k < lanes_[i].stones.size(); ++k) if (lanes_[i].stones[k].next) stoneAt_ = int(k);
    }
    sound::play(sound::Cue::Paper);
}

void Ui::pathsSheet(Paint& at, app::Game& g) {
    pathsTell(g);
    Paint p = at;
    p.s = std::min({(p.v.w - 24 * at.s) / 1216, (p.v.h - 24 * at.s) / 684, at.s * 1.5f});
    const auto& d = *g.war->cabinets.data;
    const float s = p.s, l = std::max(1.0f, std::floor(s)), W = 1216 * s, H = 684 * s, x0 = std::floor(p.v.w / 2 - W / 2), y0 = std::floor(p.v.h / 2 - H / 2), x = x0 + 34 * s, e = x0 + W - 34 * s;
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x100d0a, 120));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, [](int) {}});
    const Laid laid = lay(p, 27);
    p.sheet({x0, y0, x0 + W, y0 + H}, 27);
    hots_.push_back({{x0, y0, x0 + W, y0 + H}, {}, [](int) {}});
    p.title(x, y0 + 45 * s, "Paths", 34);
    p.emblem(x + p.headWidth("Paths", 34) + 26 * s, y0 + 34 * s, 13 * s, g.war->nations[g.nation].name);
    p.sign(e, y0 + 45 * s, calendar::words(g.war->hour / 24), 13, kFaint, Right);
    p.sign(x + p.headWidth("Paths", 34) + 48 * s, y0 + 39 * s, "Long aims, step by step. A step takes something on its first day and brings something on its last. In brackets: points, as governments weigh.", 13, kFaint);
    p.t.box(x, y0 + 58 * s, e, y0 + 58 * s + l, alpha(kInk, 0.7f));
    if (lanes_.empty()) { p.sign(x, y0 + 90 * s, "The ministries open at six in the morning.", 14); }
    laneAt_ = std::clamp(laneAt_, 0, std::max(0, int(lanes_.size()) - 1));

    // The columns.
    const int n = std::max(1, int(lanes_.size()));
    const float gap = 14 * s, cw = (e - x - gap * float(n - 1)) / float(n), top = y0 + 70 * s, ph = 108 * s, bottom = top + 352 * s;
    for (size_t i = 0; i < lanes_.size(); ++i) {
        const Lane& a = lanes_[i];
        const auto& q = d.paths[size_t(a.path)];
        const float cx = std::floor(x + (cw + gap) * float(i)), ce = std::floor(cx + cw);
        const bool taken = a.state == States::Walk::Taken, done = a.state == States::Walk::Done, shut = !a.barred.empty() || a.state == States::Walk::Failed, chosen = int(i) == laneAt_;
        const Rect all{cx, top, ce, bottom};
        const uint32_t ink = shut ? alpha(kInk, 0.45f) : kInk;
        p.t.box(all.x0, all.y0, all.x1, all.y1, chosen ? rgb(0xf5edd8) : alpha(rgb(0xf5edd8), 0.45f));
        if (chosen) p.t.frame(all.x0 - l, all.y0 - l, all.x1 + l, all.y1 + l, 2 * l, taken ? kTicket : alpha(kInk, 0.75f)); else p.t.frame(all.x0, all.y0, all.x1, all.y1, l, taken ? kTicket : alpha(kInk, 0.28f));
        const Rect head{cx, top, ce, top + 194 * s};
        const bool near = over(head);
        hots_.push_back({head, [this, i] { laneAt_ = int(i), stoneAt_ = -1, sound::play(sound::Cue::Paper); }, {}, say("paths:%zu", i + 1)});
        if (!q.picture.empty()) photograph(p, {cx + l, top + l, ce - l, top + ph}, q.picture, kInk, rgb(0xe9e0cb));
        if (shut) p.t.box(cx + l, top + l, ce - l, top + ph, alpha(kPaper, 0.55f));
        if (taken || done) {                                    // a ribbon: this is the one he is on
            const char* const word = done ? "Reached" : "Our path";
            const float w = p.headWidth(word, 14) + 16 * s;
            p.t.box(cx + l, top + ph - 22 * s, cx + w, top + ph, kTicket), p.head(cx + 8 * s, top + ph - 6.5f * s, word, 14, kCream);
        } else if (q.history) {
            const float w = p.t.width("As it was", {12 * s, 0, 0, 0.012f, Text::Sign}) + 14 * s;
            p.t.box(cx + l, top + ph - 19 * s, cx + w, top + ph, alpha(kNight, 0.72f)), p.sign(cx + 7 * s, top + ph - 5.5f * s, "As it was", 12, kCream);
        }
        float y = top + ph + 24 * s, size = 22;
        while (size > 13 && p.headWidth(q.title, size) > cw - 22 * s) size -= 0.5f;
        p.head(cx + 11 * s, y, q.title, size, near && !shut ? kBlue : ink);
        y += 9 * s;
        const std::string under = a.state == States::Walk::Failed || shut ? a.barred.empty() ? "It has failed." : a.barred : q.aim;
        int k = 0;
        for (auto& t : p.lines(under, 13.5f, cw - 22 * s)) if (k++ < 3) p.sign(cx + 11 * s, y += 16 * s, t, 13.5f, shut ? kRed : mix(kInk, kFaint, 0.35f));
        // The steps on their line.
        const float sy = top + 196 * s, room = bottom - sy - 6 * s, row = std::min(25 * s, room / float(std::max<size_t>(1, a.stones.size()))), nx = cx + 18 * s;
        for (size_t j = 0; j < a.stones.size(); ++j) {
            const Stone& b = a.stones[j];
            const auto& t = d.steps[size_t(b.step)];
            const float my = sy + row * (float(j) + 0.5f);
            const Rect r{cx + 4 * s, my - row / 2, ce - 4 * s, my + row / 2};
            const bool open = b.next && b.shut.empty(), on = int(i) == laneAt_ && int(j) == stoneAt_;
            if (on) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
            if (j + 1 < a.stones.size()) p.t.box(nx - l, my, nx + l, my + row, b.done && a.stones[j + 1].done ? kInk : alpha(kInk, 0.25f));
            const uint32_t ground = on ? rgb(0xd3dcec) : chosen ? rgb(0xf5edd8) : rgb(0xefe6ce);
            if (b.done) p.t.disc(nx, my, 5.6f * s, kInk, 0), p.t.line(nx - 2.6f * s, my, nx - 0.6f * s, my + 2.4f * s, 1.5f * s, kCream), p.t.line(nx - 0.6f * s, my + 2.4f * s, nx + 3 * s, my - 2.4f * s, 1.5f * s, kCream);
            else if (b.lost) p.t.disc(nx, my, 5.6f * s, ground, 0), p.cross(nx, my, 4 * s, 1.8f * s, kRed);
            else if (b.due >= 0 || b.asked) {                   // under way: the ring fills
                p.t.disc(nx, my, 6.6f * s, kBlue, 0), p.t.disc(nx, my, 4.4f * s, ground, 0);
                const float part = b.asked ? 1.0f : std::clamp(float(g.war->hour / 24 - b.from) / float(std::max(1, b.due - b.from)), 0.0f, 1.0f);
                p.t.disc(nx, my, 4.4f * s * std::sqrt(part), kBlue, 0);
            } else p.t.disc(nx, my, open ? 6.4f * s : 5 * s, open ? kTicket : alpha(kInk, 0.4f), 0), p.t.disc(nx, my, open ? 3.8f * s : 3.6f * s, ground, 0);
            const float right = p.t.width(b.word, {11.5f * s, 0, 0, 0.012f, Text::Sign});
            p.sign(nx + 13 * s, my + 4.5f * s, within(p.t, t.title, 13.5f * s, r.x1 - nx - 26 * s - right), 13.5f, on ? kBlue : b.done ? ink : open && !shut ? kInk : shut ? alpha(kInk, 0.45f) : mix(kInk, kFaint, 0.5f));
            p.sign(r.x1 - 5 * s, my + 4 * s, b.word, 11.5f, b.due >= 0 || b.asked ? kBlue : open && !shut ? kTicket : kFaint, Right);
            hots_.push_back({r, [this, i, j] { laneAt_ = int(i), stoneAt_ = int(j), sound::play(sound::Cue::Paper); }, {}, "paths:" + t.id});
        }
    }

    // What he looks at.
    const float dy = bottom + 16 * s, low = y0 + H - 20 * s, third = (e - x - 40 * s) / 3, x1 = x, x2 = x + third * 1.12f + 20 * s, x3 = x2 + third * 1.02f + 20 * s;
    auto button_ = [&](float right) { button(p, {right - 96 * s, low - 28 * s, right, low}, "Close", 0, false, [this, &g] { sound::play(sound::Cue::Slide), pathsOpen_ = false, g.refused.clear(); }, kInk, "paths:away"); };
    auto heading = [&](float hx, float& hy, const char* word) { p.head(hx, hy += 14 * s, word, 13.5f, kFaint), hy += 3 * s; };
    auto tick = [&](float hx, float& hy, bool ok, const std::string& words, float w, uint32_t yes = kWell, uint32_t no = kRed) {
        const float my = hy + 10 * s;
        if (ok) p.t.line(hx + 1 * s, my, hx + 4 * s, my + 3.5f * s, 1.7f * s, yes), p.t.line(hx + 4 * s, my + 3.5f * s, hx + 10 * s, my - 4 * s, 1.7f * s, yes);
        else p.cross(hx + 5.5f * s, my, 3.6f * s, 1.7f * s, no);
        for (auto& t : p.lines(words, 13, w - 18 * s)) p.sign(hx + 18 * s, hy + 14 * s, t, 13), hy += 16.5f * s;
    };
    if (size_t(laneAt_) < lanes_.size()) {
        const Lane& a = lanes_[size_t(laneAt_)];
        const auto& q = d.paths[size_t(a.path)];
        p.t.box(x2 - 11 * s, dy, x2 - 11 * s + l, low, alpha(kInk, 0.2f)), p.t.box(x3 - 11 * s, dy, x3 - 11 * s + l, low, alpha(kInk, 0.2f));
        float ya = dy, yb = dy, yc = dy;
        if (stoneAt_ < 0 || stoneAt_ >= int(a.stones.size())) {
            float size = 23;
            while (size > 14 && p.headWidth(q.title, size) > x2 - x1 - 30 * s) size -= 0.5f;
            p.head(x1, ya += 18 * s, q.title, size), ya += 5 * s;
            for (size_t i = 0; i < q.text.size();) { const size_t z = std::min(q.text.find('\n', i), q.text.size()); for (auto& t : p.lines(q.text.substr(i, z - i), 13.5f, x2 - x1 - 26 * s)) if (ya < low - 6 * s) p.sign(x1, ya += 17 * s, t, 13.5f); ya += 5 * s, i = z + 1; }
            heading(x2, yb, "Who wanted it");
            for (auto& t : p.lines(q.wanted, 13, x3 - x2 - 26 * s)) p.sign(x2, yb += 16.5f * s, t, 13);
            if (!q.won.empty()) { yb += 9 * s, heading(x2, yb, "Where it leads"); for (auto& t : p.lines(q.won, 13, x3 - x2 - 26 * s)) p.sign(x2, yb += 16.5f * s, t, 13); }
            heading(x3, yc, "What would end it");
            yc += 2 * s;
            for (auto& t : a.ends) if (yc < low - 80 * s) for (size_t k = 0; auto& m : p.lines(t, 13, e - x3 - 14 * s)) p.t.box(x3 + 2 * s, yc + 9 * s, x3 + 6 * s, yc + 13 * s, k++ ? 0 : kRed), p.sign(x3 + 14 * s, yc += 16.5f * s, m, 13);
            if (a.ends.empty()) p.sign(x3, yc += 16.5f * s, "Nothing but ourselves.", 13);
            std::string shuts;
            for (auto& o : lanes_) if (o.path != a.path) { const auto& r = d.paths[size_t(o.path)]; if (std::find(q.against.begin(), q.against.end(), o.path) != q.against.end() || std::find(r.against.begin(), r.against.end(), a.path) != r.against.end()) shuts += (shuts.empty() ? "" : ", ") + r.title; }
            if (!shuts.empty()) { yc += 8 * s, heading(x3, yc, "What it shuts out"); for (auto& t : p.lines(shuts + ".", 13, e - x3)) p.sign(x3, yc += 16.5f * s, t, 13); }
            if (a.state == States::Walk::Taken) button(p, {x3, low - 28 * s, x3 + 170 * s, low}, "Give up this path", 0, false, [this, &g, id = q.id] { g.answers.push_back({"begin:leave:" + id, 0}), pathsDay_ = -1, stoneAt_ = -1, sound::play(sound::Cue::Slide); }, kRed, "paths:leave");
        } else {
            const Stone& b = a.stones[size_t(stoneAt_)];
            const auto& t = d.steps[size_t(b.step)];
            float size = 23;
            while (size > 14 && p.headWidth(t.title, size) > x2 - x1 - 30 * s) size -= 0.5f;
            p.head(x1, ya += 18 * s, t.title, size), p.sign(x1, ya += 17 * s, q.title + (t.days ? ", " + std::to_string(t.days) + " days" : ""), 12.5f, kFaint), ya += 4 * s;
            for (auto& m : p.lines(t.text, 13.5f, x2 - x1 - 26 * s)) if (ya < low - 4 * s) p.sign(x1, ya += 17 * s, m, 13.5f);
            const float wide = x3 - x2 - 26 * s;
            auto list = [&](const char* word, const std::vector<std::pair<std::string, bool>>& all) {
                if (all.empty()) return;
                heading(x2, yb, word);
                yb += 1 * s;
                for (auto& [t_, plus] : all) {
                    if (yb > low - 12 * s) break;
                    const uint32_t mark = plus ? kWell : kRed;
                    p.t.box(x2 + 1 * s, yb + 9.2f * s, x2 + 9 * s, yb + 11 * s, mark);
                    if (plus) p.t.box(x2 + 4.1f * s, yb + 6.1f * s, x2 + 5.9f * s, yb + 14.1f * s, mark);
                    for (auto& m : p.lines(t_, 12.5f, wide - 16 * s)) p.sign(x2 + 16 * s, yb += 15 * s, m, 12.5f);
                }
                yb += 7 * s;
            };
            list("What it takes, on the first day", b.takes);
            list(b.lost ? "What it would have brought" : t.leader.empty() ? "What it brings, on the last" : "What follows", b.gives);
            if (b.takes.empty() && b.gives.empty()) heading(x2, yb, "What it brings"), p.sign(x2, yb += 16 * s, t.act >= 0 ? "What the paper about it says." : "It opens what comes next.", 13);
            const float wc = e - x3;
            auto wanted = [&] {
                heading(x3, yc, "Who wanted it");
                for (auto& m : p.lines(q.wanted, 13, wc)) if (yc < low - 120 * s) p.sign(x3, yc += 16.5f * s, m, 13);
                yc += 8 * s;
                if (a.ends.empty() || b.done || !a.barred.empty()) return;
                heading(x3, yc, "What could still end it"), yc += 2 * s;
                for (auto& t_ : a.ends) if (yc < low - 60 * s) for (size_t k = 0; auto& m : p.lines(t_, 13, wc - 14 * s)) p.t.box(x3 + 2 * s, yc + 9 * s, x3 + 6 * s, yc + 13 * s, k++ ? 0 : kRed), p.sign(x3 + 14 * s, yc += 16.5f * s, m, 13);
            };
            if (b.done) p.sign(x3, yc += 16 * s, b.word == "done" ? "Done." : "Done on " + b.word + ".", 14, kInk), yc += 8 * s, wanted();
            else if (b.lost) {
                heading(x3, yc, "How it ended");
                for (auto& m : p.lines((t.lost.empty() ? "It has failed" : t.lost) + ".", 13, wc)) p.sign(x3, yc += 16.5f * s, m, 13);
                p.sign(x3, low - 18 * s, "There is no second try.", 13.5f, kRed);
            } else {
                if (b.needs.empty() && b.says.empty() && b.odds >= 100) wanted();
                if (!b.needs.empty()) { heading(x3, yc, "What it needs"); yc += 1 * s; for (auto& [words, ok] : b.needs) tick(x3, yc, ok, words, wc); yc += 6 * s; }
                if (!b.says.empty()) {
                    heading(x3, yc, t.enough && t.enough < int(b.says.size()) ? "What they would say; one yes is enough" : "What they would say");
                    yc += 1 * s;
                    for (auto& h : b.says) if (yc < low - 66 * s) tick(x3, yc, h.yes > 0, h.who + (h.yes > 0 ? h.sure == States::Report::Guess ? ": perhaps. " : ": yes. " : h.sure == States::Report::Guess ? ": perhaps not. " : ": no. ") + h.why, wc);
                    yc += 6 * s;
                }
                if (b.odds < 100) {
                    heading(x3, yc, "How it may end");
                    for (auto& m : p.lines(say("It succeeds in about %d of 100 cases, and %s.", (b.odds + 2) / 5 * 5, t.soft ? "can be tried again" : "there is no second try"), 13, wc)) p.sign(x3, yc += 16 * s, m, 13);
                    yc += 2 * s;
                    for (auto& [words, ok] : b.more) if (yc < low - 50 * s) {
                        const float my = yc + 9.5f * s;         // what counts today is marked, for or against us; the rest is what could still come
                        if (ok) p.t.box(x3 + 1 * s, my, x3 + 9 * s, my + 1.8f * s, ok > 0 ? kWell : kRed); else p.t.disc(x3 + 5 * s, my + s, 1.8f * s, alpha(kInk, 0.35f), 0);
                        if (ok > 0) p.t.box(x3 + 4.1f * s, my - 3.1f * s, x3 + 5.9f * s, my + 4.9f * s, kWell);
                        for (auto& t : p.lines(words, 13, wc - 18 * s)) p.sign(x3 + 18 * s, yc + 14 * s, t, 13, ok ? kInk : kFaint), yc += 16.5f * s;
                    }
                    yc += 6 * s;
                }
                if (b.shut.empty()) {
                    ticket(p, {x3, low - 38 * s, x3 + 176 * s, low}, t.act >= 0 ? "Set it going" : "Begin", s * 0.86f, [this, &g, id = t.id] { g.answers.push_back({"begin:step:" + id, 0}), pathsDay_ = -1, sound::play(sound::Cue::Stamp); }, "paths:begin");
                    if (a.state != States::Walk::Taken && !q.history) {
                        int others = 0;
                        for (auto& o : lanes_) others += o.path != a.path && (std::find(q.against.begin(), q.against.end(), o.path) != q.against.end());
                        if (others && b.next) p.sign(x3, low - 47 * s, others == 1 ? "This shuts one other path." : say("This shuts %d other paths.", others), 12.5f, kRed);
                    }
                } else {                                        // why the path is shut stands over its steps
                    const auto l = p.lines(a.barred.empty() || a.state == States::Walk::Taken ? b.shut : "This path is shut today.", 13.5f, wc - 104 * s);
                    const size_t n = std::min<size_t>(3, l.size());
                    for (size_t k = 0; k < n; ++k) p.sign(x3, low - 4 * s - 16 * s * float(n - 1 - k), l[k], 13.5f, b.due >= 0 || b.asked ? kBlue : kRed);
                }
            }
        }
    }
    button_(e);
    if (!g.refused.empty()) p.sign(x3, low - 48 * s, g.refused, 13, kRed);
}

bool Ui::pathsFresh(const app::Game& g) {
    if (pathsSeen_ != g.war->cabinets.data.get()) return true;
    const auto& s = g.war->cabinets.states;
    const auto& d = *g.war->cabinets.data;
    if (freshDay_ == g.war->hour / 24 && pathsDay_ >= 0) return pathsCall_;
    freshDay_ = g.war->hour / 24, pathsCall_ = false;
    for (size_t k = 0; k < d.paths.size(); ++k) if (d.paths[k].power == g.war->cabinets.power[g.nation] && s.walk(int(k)).state == States::Walk::Taken) if (const int n = s.next(int(k)); n >= 0 && s.shut(n).empty()) pathsCall_ = true;
    return pathsCall_;
}
bool Ui::pathsKey(app::Game& g, int k) {
    if (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_F2) { pathsOpen_ = false, g.refused.clear(), sound::play(sound::Cue::Slide); return true; }
    const int n = int(lanes_.size());
    if (!n) return k != SDLK_F11;
    if (k == SDLK_LEFT || k == SDLK_RIGHT) { laneAt_ = (laneAt_ + (k == SDLK_RIGHT ? 1 : n - 1)) % n, stoneAt_ = -1, sound::play(sound::Cue::Pencil); return true; }
    if (k == SDLK_UP || k == SDLK_DOWN) { stoneAt_ = std::clamp(stoneAt_ + (k == SDLK_DOWN ? 1 : -1), -1, int(lanes_[size_t(laneAt_)].stones.size()) - 1), sound::play(sound::Cue::Pencil); return true; }
    return k != SDLK_F11;
}
}  // namespace ui
