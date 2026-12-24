// "Government": the long aims of a country, side by side, and the steps that lead there (docs/paths.md, src/states/paths.cpp); at their right what can be decided today (could.cpp). Above the paths as columns: a
// photograph, what it is about, and its steps on one line, done, open and shut. Below what one looks at: what a step brings and takes, how long it is, what it needs and what those who are asked would say. One click begins it. F2.
#include "calendar.hpp"
#include "economy.hpp"
#include "nation/lands.hpp"
#include "campaign/campaign.hpp"
#include "campaign/chancellery.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>

namespace ui {
using states::States;
using states::Data;
namespace {
constexpr float kUnderBar = 60;                                  // the buttons stay in sight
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

// Government: one page. The head says where we stand; below it the paths side by side and beside them what can be decided today; at the foot whatever is chosen of the two, with what it takes and what it
// brings, and the one button that sets it going.
void Ui::governmentSheet(Paint& p, app::Game& g) {
    pathsTell(g), coulds(g);
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1256 * s, p.v.w - 24 * s), h = std::min(700 * s, p.v.h - (kUnderBar + 8) * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = kUnderBar * s;
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, [](int) {}});
    hudBar(p, g);                                               // over the shade
    const Laid laid = lay(p, 27);
    p.sheet({x0, y0, x0 + w, y0 + h}, 27);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, [](int) {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s, low = y0 + h - 18 * s;
    const bool bare = lanes_.empty(), act = couldOpen_ || bare;                    // act: a decision is looked at, not a path
    p.title(x, y0 + 40 * s, "Government", 32), p.emblem(x + p.headWidth("Government", 32) + 24 * s, y0 + 29 * s, 12 * s, g.war->nations[g.nation].name);
    button(p, {e - 84 * s, y0 + 16 * s, e, y0 + 41 * s}, "Close", 0, false, [this, &g] { sound::play(sound::Cue::Slide), pathsOpen_ = couldOpen_ = false, g.refused.clear(); }, kInk, act ? "could:away" : "paths:away");
    p.sign(e - 98 * s, y0 + 34 * s, calendar::words(g.war->hour / 24), 14.5f, kFaint, Right);
    p.t.box(x, y0 + 50 * s, e, y0 + 50 * s + l, alpha(kInk, 0.7f));
    if (bare) return bareSheet(p, g, {x, y0 + 60 * s, e, low});
    const auto& d = *g.war->cabinets.data;
    laneAt_ = std::clamp(laneAt_, 0, int(lanes_.size()) - 1);

    // ---- Where we stand ----
    const Lane* ours = nullptr;
    const Stone* now = nullptr;
    for (auto& a : lanes_) if (a.state == States::Walk::Taken) ours = &a;
    if (ours) for (auto& b : ours->stones) if (b.due >= 0 || b.asked) now = &b;
    if (ours && !now) for (auto& b : ours->stones) if (b.next) now = &b;
    const float hy = y0 + 58 * s, dw = 246 * s, dx = e - dw;        // the decisions, at the right of all
    const bool going = now && (now->due >= 0 || now->asked);
    float hx = x;
    auto say_ = [&](const char* what, const std::string& answer, uint32_t ink, float room) { p.sign(hx, hy + 11 * s, what, 12, kFaint), p.sign(hx, hy + 32 * s, within(p.t, answer, 18 * s, room - 16 * s), 18, ink), hx += room; };
    say_("Our path", ours ? d.paths[size_t(ours->path)].title : "None chosen yet", kInk, (dx - x) * 0.4f);
    if (ours) say_(going ? "Under way" : "Next step", now ? d.steps[size_t(now->step)].title + ", " + now->word : "All are done", going ? kBlue : kInk, (dx - x) * 0.6f);
    hx = dx, say_("Decisions", could_.empty() ? "None today" : say("%zu open today", could_.size()), kInk, dw);
    p.t.box(x, y0 + 98 * s, e, y0 + 98 * s + l, alpha(kRule, 0.9f));

    // ---- The paths, side by side ----
    const int n = int(lanes_.size());
    const float gap = 12 * s, right = dx - 26 * s, cw = (right - x - gap * float(n - 1)) / float(n), top = y0 + 108 * s, ph = std::floor((h / s > 680 ? 100 : 78) * s);
    size_t most = 1, aims = 1;
    for (auto& a : lanes_) most = std::max(most, a.stones.size()), aims = std::max(aims, std::min<size_t>(3, p.lines(a.state == States::Walk::Failed || !a.barred.empty() ? a.barred.empty() ? "It has failed." : a.barred : d.paths[size_t(a.path)].aim, 13, cw - 22 * s).size()));
    const float sy = top + ph + (32 + 15.5f * float(aims) + 8) * s, row = std::min(22 * s, 150 * s / float(most)), bottom = std::floor(sy + row * float(most) + 7 * s);
    auto look = [this](int lane, int stone) { laneAt_ = lane, stoneAt_ = stone, pathsOpen_ = true, couldOpen_ = false, sound::play(sound::Cue::Paper); };
    for (size_t i = 0; i < lanes_.size(); ++i) {
        const Lane& a = lanes_[i];
        const auto& q = d.paths[size_t(a.path)];
        const float cx = std::floor(x + (cw + gap) * float(i)), ce = std::floor(cx + cw);
        const bool taken = a.state == States::Walk::Taken, done = a.state == States::Walk::Done, shut = !a.barred.empty() || a.state == States::Walk::Failed, chosen = !act && int(i) == laneAt_;
        const uint32_t ink = shut ? alpha(kInk, 0.45f) : kInk;
        p.t.box(cx, top, ce, bottom, chosen ? rgb(0xf5edd8) : alpha(rgb(0xf5edd8), 0.45f));
        if (chosen) p.t.frame(cx - l, top - l, ce + l, bottom + l, 2 * l, alpha(kInk, 0.75f)); else p.t.frame(cx, top, ce, bottom, l, alpha(kInk, 0.28f));
        const Rect head{cx, top, ce, sy - 3 * s};
        const bool near = over(head);
        hots_.push_back({head, [look, i] { look(int(i), -1); }, {}, say("paths:%zu", i + 1)});
        if (!q.picture.empty()) photograph(p, {cx + l, top + l, ce - l, top + ph}, q.picture, kInk, rgb(0xe9e0cb));
        if (shut) p.t.box(cx + l, top + l, ce - l, top + ph, alpha(kPaper, 0.55f));
        if (const char* const word = done ? "Reached" : taken ? "Our path" : q.history ? "As it was" : nullptr) {        // a ribbon: the one we are on
            const float wide = p.t.width(word, {12 * s, 0, 0, 0.012f, Text::Sign}) + 14 * s;
            p.t.box(cx + l, top + ph - 19 * s, cx + wide, top + ph, taken || done ? kBlue : alpha(kNight, 0.72f)), p.sign(cx + 7 * s, top + ph - 5.5f * s, word, 12, kCream);
        }
        float y = top + ph + 23 * s, size = 21;
        while (size > 13 && p.headWidth(q.title, size) > cw - 22 * s) size -= 0.5f;
        p.head(cx + 11 * s, y, q.title, size, near && !shut ? kBlue : ink);
        y += 7 * s;
        size_t k = 0;
        for (auto& t : p.lines(shut ? a.barred.empty() ? "It has failed." : a.barred : q.aim, 13, cw - 22 * s)) if (k++ < aims) p.sign(cx + 11 * s, y += 15.5f * s, t, 13, shut ? kRed : mix(kInk, kFaint, 0.35f));
        // The steps on their line. What a later one takes in days stands with it below: here only where we are.
        const float nx = cx + 18 * s;
        for (size_t j = 0; j < a.stones.size(); ++j) {
            const Stone& b = a.stones[j];
            const auto& t = d.steps[size_t(b.step)];
            const float my = sy + row * (float(j) + 0.5f);
            const Rect r{cx + 4 * s, my - row / 2, ce - 4 * s, my + row / 2};
            const bool open = b.next && b.shut.empty() && !shut, on = chosen && int(j) == stoneAt_;
            if (on) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
            if (j + 1 < a.stones.size()) p.t.box(nx - l, my, nx + l, my + row, b.done && a.stones[j + 1].done ? kInk : alpha(kInk, 0.25f));
            const uint32_t ground = on ? rgb(0xd3dcec) : chosen ? rgb(0xf5edd8) : rgb(0xefe6ce);
            if (b.done) p.t.disc(nx, my, 5.6f * s, kInk, 0), p.t.line(nx - 2.6f * s, my, nx - 0.6f * s, my + 2.4f * s, 1.5f * s, kCream), p.t.line(nx - 0.6f * s, my + 2.4f * s, nx + 3 * s, my - 2.4f * s, 1.5f * s, kCream);
            else if (b.lost) p.t.disc(nx, my, 5.6f * s, ground, 0), p.cross(nx, my, 4 * s, 1.8f * s, kRed);
            else if (b.due >= 0 || b.asked) {                   // under way: the ring fills
                p.t.disc(nx, my, 6.6f * s, kBlue, 0), p.t.disc(nx, my, 4.4f * s, ground, 0);
                const float part = b.asked ? 1.0f : std::clamp(float(g.war->hour / 24 - b.from) / float(std::max(1, b.due - b.from)), 0.0f, 1.0f);
                p.t.disc(nx, my, 4.4f * s * std::sqrt(part), kBlue, 0);
            } else p.t.disc(nx, my, open ? 6.2f * s : 4.6f * s, open ? kInk : alpha(kInk, 0.35f), 0), p.t.disc(nx, my, open ? 3.9f * s : 3.4f * s, ground, 0);
            std::string word = b.done || b.lost || b.due >= 0 || b.asked || open ? b.word : "";
            if (open && !b.asked && b.due < 0 && p.t.width(t.title + word, {13.5f * s, 0, 0, 0.012f, Text::Sign}) > r.x1 - nx - 26 * s) word.clear();         // the name before the days: they stand below too
            const float wide = word.empty() ? 0 : p.t.width(word, {11.5f * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
            p.sign(nx + 13 * s, my + 4.5f * s, within(p.t, t.title, 13.5f * s, r.x1 - nx - 18 * s - wide), 13.5f, on ? kBlue : b.done ? ink : open ? kInk : shut ? alpha(kInk, 0.45f) : mix(kInk, kFaint, 0.6f));
            if (!word.empty()) p.sign(r.x1 - 5 * s, my + 4 * s, word, 11.5f, b.due >= 0 || b.asked ? kBlue : open ? kInk : kFaint, Right);
            hots_.push_back({r, [look, i, j] { look(int(i), int(j)); }, {}, "paths:" + t.id});
        }
    }
    p.t.box(dx - 14 * s, top, dx - 14 * s + l, bottom, alpha(kInk, 0.2f));
    couldList(p, {dx, top, e, bottom});

    // ---- What he looks at ----
    const Rect room{x, bottom + 14 * s, e, low};
    if (act) couldDetail(p, g, room); else laneDetail(p, g, room);
}
// A country without paths: once a day, for every government is asked in turn what it would say.
void Ui::bareTell(app::Game& g) {
    const auto& c = *g.war;
    if (bareDay_ == c.hour / 24) return;
    const uint64_t begun = SDL_GetTicksNS();
    bareDay_ = c.hour / 24, consents_.clear(), consentAt_ = -1, bare_ = campaign::country(c, g.nation);
    for (auto& [n, d] : campaign::consents(c)) consents_.push_back({n, std::move(d)});
    // Those at its border first, then the others by the size of their armies.
    Nations beside;
    for (int q : c.ground->landCells) if (c.law[size_t(q)] == g.nation) for (int e = 0; e < 8; ++e) if (const int o = c.ground->step(q, e); o >= 0 && c.law[size_t(o)] && c.law[size_t(o)] < 64) beside.add(c.law[size_t(o)]);
    auto order = [&](const Consent& a) { return (a.nation < 64 && beside.has(a.nation) ? 0 : 4) + (a.deed.answer.starts_with("It will") ? 0 : a.deed.answer.starts_with("Prob") ? 1 : 2); };
    std::stable_sort(consents_.begin(), consents_.end(), [&](auto& a, auto& b) { return order(a) != order(b) ? order(a) < order(b) : c.nations[a.nation].start > c.nations[b.nation].start; });
    if (could_.empty() && !consents_.empty() && couldSaid_.empty()) consentAt_ = 0;
    // What kind of state it is, as the front page says it. Written for the first day of a war, so it is told in the first weeks alone.
    bareState_.clear();
    std::string id;
    if (nation::hasLand(countries(), c.nations[g.nation].name, &id); !id.empty() && c.hour - c.start < 24 * 60) {
        const std::string first = calendar::dateOf(c.start / 24).year < 1939 ? "1936" : "1939";
        std::ifstream in(countries() + "/lands_front.tsv");
        for (std::string l; std::getline(in, l);) if (l.starts_with(id + "\t" + first)) { const size_t a = l.find('\t', id.size() + 1) + 1; bareState_ = l.substr(a, l.find('\t', a) - a); }
    }
    barePicture_.clear();
    std::string town = english(c.city(g.nation));
    std::transform(town.begin(), town.end(), town.begin(), [](unsigned char k) { return char(std::tolower(k)); });
    if (std::error_code none; std::filesystem::exists(countries() + "/../pictures/" + town + ".jpg", none)) barePicture_ = town;
    g.report(say("government: %zu would agree, %.1f ms", consents_.size(), double(SDL_GetTicksNS() - begun) / 1e6));
}
void Ui::bareSheet(Paint& p, app::Game& g, Rect r) {
    bareTell(g);
    const auto& c = *g.war;
    const float s = p.s, l = std::max(1.0f, std::floor(s)), gap = 26 * s, wide = (r.x1 - r.x0 - 2 * gap) / 3, x1 = r.x0, x2 = x1 + wide + gap, x3 = x2 + wide + gap, foot = r.y1 - 196 * s, top = r.y0;
    for (float x : {x2, x3}) p.t.box(x - gap / 2, top + 6 * s, x - gap / 2 + l, foot - 12 * s, alpha(kInk, 0.2f));
    auto heading = [&](float x, float& y, const std::string& word) { p.head(x, y += 16 * s, word, 14.5f, kFaint), y += 4 * s; };

    // ---- Who governs ----
    float y = top;
    if (!barePicture_.empty()) photograph(p, {x1, y + 6 * s, x1 + wide, y + 126 * s}, barePicture_, kInk, rgb(0xe9e0cb)), y += 132 * s;
    heading(x1, y, "Who governs");
    for (size_t i = 0; i < bare_.leader.size();) {              // one to a line
        const size_t n = std::min(bare_.leader.find(';', i), bare_.leader.size());
        for (auto& t : p.lines(bare_.leader.substr(i, n - i), 16, wide)) p.sign(x1, y += 19 * s, t, 16);
        i = n + 1;
        while (i < bare_.leader.size() && bare_.leader[i] == ' ') ++i;
    }
    if (bare_.leader.empty()) p.sign(x1, y += 19 * s, "Its ministers", 16);
    y += 5 * s;
    for (auto& t : p.lines(bareState_, 13.5f, wide)) p.sign(x1, y += 17 * s, t, 13.5f);
    auto part = [&](float x, float& at, const campaign::CountryPage::Part& q, float low) {
        if (std::all_of(q.lines.begin(), q.lines.end(), [](auto& t) { return t.none; }) || at + 40 * s > low) return;
        at += 7 * s, heading(x, at, q.head);
        for (auto& k : q.lines) {
            bool first = true;
            for (auto& t : p.lines(k.text, 13, wide - 12 * s)) {
                if (at + 16.5f * s > low) return;
                if (first && k.tone) p.t.box(x, at + 8 * s, x + 4 * s, at + 15 * s, k.tone > 0 ? kBlue : kRed);
                p.sign(x + (k.tone ? 11 : 0) * s, at += 16.5f * s, t, 13), first = false;
            }
        }
    };
    for (auto& q : bare_.parts) if (q.head == "Army" || q.head == "Abroad" || q.head == "Occupied") part(x1, y, q, foot - 14 * s);

    // ---- What binds it ----
    y = top - 7 * s;
    for (auto& q : bare_.parts) if (q.head == "At war" || q.head == "Would fight" || q.head == "Support" || q.head == "Promises" || q.head == "We want" || q.head == "We fear" || q.head == "Treaty" || q.head == "Armistice") part(x2, y, q, foot - 14 * s);

    // ---- What can be decided ----
    y = top;
    heading(x3, y, could_.empty() ? "Decisions" : say(could_.size() == 1 ? "%zu decision open today" : "%zu decisions open today", could_.size()));
    if (could_.empty()) p.sign(x3, y += 16.5f * s, "Nothing of our own waits for a signature today.", 13), y += 4 * s;
    else { const float end = consents_.empty() ? foot - 14 * s : std::min(foot - 130 * s, y + 25 * s * float(could_.size()) + 8 * s); couldList(p, {x3, y + 2 * s, x3 + wide, end}), y = end; }
    y += 7 * s, heading(x3, y, consents_.empty() ? "Others" : "What others would agree to");
    if (consents_.empty()) for (auto& t : p.lines("Our embassies know of nothing that somebody would sign with us today. What each country thinks of us stands on Diplomacy.", 13, wide)) p.sign(x3, y += 16.5f * s, t, 13);
    const float row = 23 * s;
    const int room = std::max(1, int((foot - 12 * s - y) / row));
    consentTop_ = std::clamp(consentTop_, 0, std::max(0, int(consents_.size()) - room));
    hots_.push_back({{x3 - 8 * s, y, r.x1, foot - 12 * s}, {}, [this](int d) { consentTop_ -= d; }, "consent:list"});
    for (int i = consentTop_; i < int(consents_.size()) && i < consentTop_ + room; ++i, y += row) {
        const Consent& k = consents_[size_t(i)];
        const Rect at{x3 - 8 * s, y + 2 * s, r.x1, y + row};
        const bool on = i == consentAt_;
        if (on) p.t.box(at.x0, at.y0, at.x1, at.y1, kWash); else if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.07f));
        const float a = p.sign(at.x1 - 5 * s, y + 16 * s, k.deed.answer.starts_with("It will") ? "yes" : k.deed.answer.starts_with("Prob") ? "likely yes" : "open", 12, kFaint, Right);
        p.emblem(x3 + 7 * s, y + 12 * s, 7.5f * s, c.nations[k.nation].name);
        p.sign(x3 + 21 * s, y + 16.5f * s, within(p.t, c.nations[k.nation].name + ": " + char(std::tolower(static_cast<unsigned char>(k.deed.title[0]))) + k.deed.title.substr(1), 13.5f * s, at.x1 - a - x3 - 36 * s), 13.5f, on ? kBlue : kInk);
        hots_.push_back({at, [this, i] { consentAt_ = i, couldOpen_ = false, pathsOpen_ = true, couldSaid_.clear(), sound::play(sound::Cue::Paper); }, [this](int d) { consentTop_ -= d; }, say("consent:%d", i + 1)});
    }

    // ---- What he looks at ----
    p.t.box(r.x0, foot, r.x1, foot + l, alpha(kRule, 0.9f));
    const Rect below{r.x0, foot + 12 * s, r.x1, r.y1};
    if (couldOpen_ && !could_.empty()) consentAt_ = -1;
    if (consentAt_ >= 0 && consentAt_ < int(consents_.size())) consentDetail(p, g, below);
    else if (!could_.empty() || !couldSaid_.empty()) couldDetail(p, g, below);
    else {
        p.sign(r.x0, below.y0 + 14 * s, consents_.empty() ? "What the country makes, buys and drafts is decided on Production, Trade and Recruitment." : "Choose what we ask for. Whoever is asked answers within a few days.", 14, kFaint);
        if (!g.refused.empty()) p.sign(r.x0, below.y0 + 36 * s, g.refused, 13, kRed);
    }
}
// A deed of the page of a country (diplomacy.cpp), with the reasons of whoever is asked and its price.
void Ui::consentDetail(Paint& p, app::Game& g, Rect r) {
    const Consent& k = consents_[size_t(consentAt_)];
    const float s = p.s, l = std::max(1.0f, std::floor(s)), third = (r.x1 - r.x0 - 44 * s) / 3, x2 = r.x0 + third + 22 * s, x3 = x2 + third + 22 * s;
    const std::string& who = g.war->nations[k.nation].name;
    float y = r.y0 + 18 * s, size = 23;
    p.emblem(r.x0 + 9 * s, y - 7 * s, 9 * s, who), p.head(r.x0 + 25 * s, y, who, size), y += 4 * s;
    for (auto& t : p.lines(k.deed.title, 15, third)) p.sign(r.x0, y += 19 * s, t, 15);
    p.t.box(x2 - 12 * s, r.y0, x2 - 12 * s + l, r.y1, alpha(kInk, 0.2f)), p.t.box(x3 - 12 * s, r.y0, x3 - 12 * s + l, r.y1, alpha(kInk, 0.2f));
    y = r.y0 + 14 * s;
    p.head(x2, y, k.deed.answer, 13.5f, kFaint), y += 4 * s;
    for (auto& q : k.deed.why) { bool first = true; for (auto& t : p.lines(q.text, 13, third - 14 * s)) if (y < r.y1 - 14 * s) { if (first && q.tone) p.t.box(x2, y + 8 * s, x2 + 4 * s, y + 15 * s, q.tone > 0 ? kBlue : kRed); p.sign(x2 + 11 * s, y += 16.5f * s, t, 13), first = false; } }
    y = r.y0 + 14 * s;
    if (!k.deed.price.empty()) { p.head(x3, y, "If it says yes", 13.5f, kFaint), y += 4 * s; for (auto& t : p.lines(k.deed.price, 13, third)) if (y < r.y1 - 58 * s) p.sign(x3, y += 16.5f * s, t, 13); }
    ticket(p, {x3, r.y1 - 38 * s, x3 + 176 * s, r.y1}, "Ask", s * 0.86f, [this, &g, n = k.nation, id = k.deed.id, title = k.deed.title] {
        std::string why;
        const bool ok = campaign::undertake(*g.war, n, id, &why);
        if (ok) did("deed");
        g.refused = ok ? "" : why, couldSaid_ = ok ? "We have asked " + the(g.war->nations[n].name) + ": " + title + ". The answer comes within a few days." : "", bareDay_ = landsAt_ = -1, couldAt_ = -1;
        g.report((ok ? "deed " : "no deed ") + id), sound::play(ok ? sound::Cue::Stamp : sound::Cue::Slide);
    }, "consent:ask");
}
void Ui::laneDetail(Paint& p, app::Game& g, Rect r_) {
    const auto& d = *g.war->cabinets.data;
    const float s = p.s, l = std::max(1.0f, std::floor(s)), x = r_.x0, e = r_.x1;
    const float dy = r_.y0, low = r_.y1, third = (e - x - 40 * s) / 3, x1 = x, x2 = x + third * 1.12f + 20 * s, x3 = x2 + third * 1.02f + 20 * s;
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
            for (auto& t : a.ends) if (yc < low - 80 * s) for (size_t k = 0; auto& m : p.lines(t, 13, e - x3 - 14 * s)) p.t.box(x3 + 2 * s, yc + 9 * s, x3 + 6 * s, yc + 13 * s, k++ ? 0 : alpha(kInk, 0.6f)), p.sign(x3 + 14 * s, yc += 16.5f * s, m, 13);
            if (a.ends.empty()) p.sign(x3, yc += 16.5f * s, "Nothing but ourselves.", 13);
            std::string shuts;
            for (auto& o : lanes_) if (o.path != a.path) { const auto& r = d.paths[size_t(o.path)]; if (std::find(q.against.begin(), q.against.end(), o.path) != q.against.end() || std::find(r.against.begin(), r.against.end(), a.path) != r.against.end()) shuts += (shuts.empty() ? "" : ", ") + r.title; }
            if (!shuts.empty()) { yc += 8 * s, heading(x3, yc, "What it shuts out"); for (auto& t : p.lines(shuts + ".", 13, e - x3)) p.sign(x3, yc += 16.5f * s, t, 13); }
            if (a.state == States::Walk::Taken) button(p, {x3, low - 28 * s, x3 + 170 * s, low}, "Give up this path", 0, false, [this, &g, id = q.id] { g.answers.push_back({"begin:leave:" + id, 0}), pathsDay_ = -1, stoneAt_ = -1, sound::play(sound::Cue::Slide); }, kInk, "paths:leave");
            else if (a.barred.empty()) for (size_t k = 0; k < a.stones.size(); ++k) if (!a.stones[k].done) {        // what it takes to begin it stands with the step
                button(p, {x3, low - 28 * s, x3 + 190 * s, low}, k ? "Look at the next step" : "Look at the first step", 0, false, [this, k] { stoneAt_ = int(k), sound::play(sound::Cue::Paper); }, kBlue, "paths:first");
                break;
            }
        } else {
            const Stone& b = a.stones[size_t(stoneAt_)];
            const auto& t = d.steps[size_t(b.step)];
            float size = 23;
            while (size > 14 && p.headWidth(t.title, size) > x2 - x1 - 30 * s) size -= 0.5f;
            p.head(x1, ya += 18 * s, t.title, size), p.sign(x1, ya += 17 * s, q.title + (t.days ? ", " + std::to_string(t.days) + " days" : ""), 12.5f, kFaint), ya += 4 * s;
            for (auto& m : p.lines(t.text, 13.5f, x2 - x1 - 26 * s)) if (ya < low - 4 * s) p.sign(x1, ya += 17 * s, m, 13.5f);
            const float wide = x3 - x2 - 26 * s;
            if (over({x2, dy, x3 - 20 * s, low})) hint_ = "In brackets: points, as governments weigh";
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
                for (auto& t_ : a.ends) if (yc < low - 60 * s) for (size_t k = 0; auto& m : p.lines(t_, 13, wc - 14 * s)) p.t.box(x3 + 2 * s, yc + 9 * s, x3 + 6 * s, yc + 13 * s, k++ ? 0 : alpha(kInk, 0.6f)), p.sign(x3 + 14 * s, yc += 16.5f * s, m, 13);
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
    if (k == SDLK_U) { pathsOpen_ = false, couldOpen_ = true, couldAt_ = couldRead_ = 0, couldSaid_.clear(), sound::play(sound::Cue::Paper); return true; }
    if (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_F2) { pathsOpen_ = false, g.refused.clear(), sound::play(sound::Cue::Slide); return true; }
    const int n = int(lanes_.size());
    if (!n) return k != SDLK_F11;
    if (k == SDLK_LEFT || k == SDLK_RIGHT) { laneAt_ = (laneAt_ + (k == SDLK_RIGHT ? 1 : n - 1)) % n, stoneAt_ = -1, sound::play(sound::Cue::Pencil); return true; }
    if (k == SDLK_UP || k == SDLK_DOWN) { stoneAt_ = std::clamp(stoneAt_ + (k == SDLK_DOWN ? 1 : -1), -1, int(lanes_[size_t(laneAt_)].stones.size()) - 1), sound::play(sound::Cue::Pencil); return true; }
    return k != SDLK_F11;
}
}  // namespace ui
