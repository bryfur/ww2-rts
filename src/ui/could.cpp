// "What we could do": what a player can begin by himself, without having been asked. Left the list with the days each takes, right the one he looks at: what it is, what
// is known of its price and on which day it is done. Begun, it lies on the desk as a paper until that day and can be stopped there. No crime of a state is ever on this
// page: campaign::could() does not give one out, and its test says so.
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "campaign/chancellery.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace ui {
// Anew once a day, when something was begun, and when the page is opened: to write the papers takes some milliseconds.
void Ui::coulds(app::Game& g) {
    if (!g.war || g.war->hour / 24 == couldDay_ || std::any_of(g.answers.begin(), g.answers.end(), [](auto& a) { return a.id.starts_with("begin:"); })) return;
    couldDay_ = g.war->hour / 24, could_ = campaign::could(*g.war);
    std::stable_sort(could_.begin(), could_.end(), [](auto& a, auto& b) { return a.days < b.days; });
    for (size_t i = 0; i < could_.size() && !couldWant_.empty(); ++i) if (could_[i].id == couldWant_) couldAt_ = int(i);
    couldWant_.clear();
    couldAt_ = std::clamp(couldAt_, -1, std::max(0, int(could_.size()) - 1));
}

// The slip under the tray of papers, and in its place when there is none.
void Ui::couldSlip(Paint& p, app::Game& g) {
    if (!g.front || modal() || !begun_) return;
    coulds(g);
    if (could_.empty()) return;
    const float s = p.s, x = std::floor(p.v.w / 2 + 231 * s), y = g.papers.empty() ? 6 * s : 40 * s;
    const std::string word = could_.size() == 1 ? "1 decision" : say("%zu decisions", could_.size());
    const Rect r{x, y, x + std::max(80 * s, p.t.width(word, {13 * s, 0, 0, 0.012f, Text::Sign}) + 18 * s), y + 24 * s};
    const Laid laid = lay(p, 24);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 5 * s, s, 24);
    if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
    p.sign(r.x0 + 9 * s, r.y0 + 16 * s, word, 13, kBlue);
    hots_.push_back({r, [this] { couldOpen_ = true, couldDay_ = -1, couldAt_ = couldTop_ = couldRead_ = 0, couldSaid_.clear(), sound::play(sound::Cue::Paper); }, {}, "could"});
}

void Ui::couldSheet(Paint& p, app::Game& g) {
    coulds(g);
    const float s = p.s, l = std::max(1.0f, s), w = std::min(760 * s, p.v.w - 40 * s), h = std::min(430 * s, p.v.h - 60 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 23);
    p.sheet({x0, y0, x0 + w, y0 + h}, 23);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 36 * s, e = x0 + w - 36 * s, mid = x + 236 * s, top = y0 + 88 * s, bottom = y0 + h - 66 * s;
    p.title(x, y0 + 46 * s, "Decisions", 32), p.sign(e, y0 + 46 * s, calendar::words(g.war->hour / 24), 13, kFaint, Right);
    p.sign(x, y0 + 64 * s, "What you can set in motion yourself. You can stop it until the day it is done.", 13, kFaint);
    p.t.box(x, y0 + 74 * s, e, y0 + 74 * s + l, alpha(kInk, 0.7f));
    if (could_.empty()) p.sign(x, top + 24 * s, g.war->since() < 7 ? "The ministries open at six in the morning." : "There is nothing to decide today.", 14);
    // The list.
    std::vector<std::vector<std::string>> titles;
    std::vector<float> high;
    for (auto& k : could_) titles.push_back(p.lines(k.title, 13.5f, mid - x - 66 * s)), high.push_back((float(titles.back().size()) * 17 + 12) * s);
    int last = int(could_.size());
    for (float f = 0; last > 0 && (f += high[size_t(last) - 1]) <= bottom - top + 1;) --last;
    couldTop_ = std::clamp(couldTop_, 0, last);
    hots_.push_back({{x0, top, mid, bottom}, {}, [this](int d) { couldTop_ -= d; }, "could:list"});
    float y = top;
    for (size_t i = size_t(couldTop_); i < could_.size() && y + high[i] <= bottom + 1; y += high[i], ++i) {
        const Rect r{x - 8 * s, y, mid - 14 * s, y + high[i] - 3 * s};
        if (int(i) == couldAt_) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
        for (size_t k = 0; k < titles[i].size(); ++k) p.sign(x, y + (15 + 17 * float(k)) * s, titles[i][k], 13.5f, int(i) == couldAt_ ? kBlue : kInk);
        p.sign(r.x1 - 6 * s, y + 15 * s, could_[i].days == 1 ? "1 day" : say("%d days", could_[i].days), 12, kFaint, Right);
        hots_.push_back({r, [this, i] { couldAt_ = int(i), couldRead_ = 0, couldSaid_.clear(), sound::play(sound::Cue::Paper); }, [this](int d) { couldTop_ -= d; }, say("could:%zu", i + 1)});
    }
    // The one he looks at: first what it is, then what it costs and does.
    if (couldAt_ < 0 || couldAt_ >= int(could_.size())) {          // he has just begun something: a second click must not begin the next in the list
        float ty = top;
        for (auto& t : p.lines(couldSaid_, 14, e - mid)) p.sign(mid, ty + 14 * s, t, 14, kBlue), ty += 18 * s;
        if (!g.refused.empty()) p.sign(mid, ty + 14 * s, g.refused, 13, kRed);
    } else {
        const campaign::Could& k = could_[size_t(couldAt_)];
        struct Row { std::string text; uint32_t colour; float high; };
        std::vector<Row> rows;
        auto add = [&](const std::string& text, uint32_t colour, float size) {
            for (size_t i = 0; i < text.size();) { const size_t n = std::min(text.find('\n', i), text.size()); for (auto& t : p.lines(text.substr(i, n - i), size, e - mid)) rows.push_back({t, colour, 17.5f * s}); i = n + 1; }
        };
        add(k.price, kBlue, 13), rows.push_back({"", kInk, 8 * s}), add(k.text, kInk, 13);
        int end = int(rows.size());
        for (float f = 0; end > 0 && (f += rows[size_t(end) - 1].high) <= bottom - top + 1;) --end;
        couldRead_ = std::clamp(couldRead_, 0, end);
        hots_.push_back({{mid, top, x0 + w, bottom}, {}, [this](int d) { couldRead_ -= d * 2; }, "could:text"});
        p.t.box(mid - 10 * s, top, mid - 10 * s + l, bottom, alpha(kInk, 0.25f));
        float ty = top;
        for (size_t i = size_t(couldRead_); i < rows.size() && ty + rows[i].high <= bottom + 1; ty += rows[i].high, ++i) if (!rows[i].text.empty()) p.sign(mid, ty + 13 * s, rows[i].text, 13, rows[i].colour);
        if (couldRead_ < end) p.sign(e, bottom + 12 * s, "more below", 12, kFaint, Right);
        ticket(p, {mid, y0 + h - 54 * s, mid + 150 * s, y0 + h - 18 * s}, k.point ? "Choose the place" : "Begin", s * 0.82f, [this, &g, id = k.id, title = k.title, point = k.point] {
            if (point) { pointing_ = id, stretchCell_ = -2, tool_ = Tool::Stretch, couldOpen_ = false, g.refused.clear(), sound::play(sound::Cue::Pencil); return; }
            did("decision"), g.answers.push_back({"begin:" + id, 0}), couldDay_ = -1, couldRead_ = 0, couldAt_ = -1, couldSaid_ = "Under way: " + title + ".", sound::play(sound::Cue::Stamp);
        }, "could:begin");
        if (!g.refused.empty()) p.sign(mid + 162 * s, y0 + h - 31 * s, g.refused, 13, kRed);
    }
    button(p, {e - 100 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Close", 0, false, [this, &g] { sound::play(sound::Cue::Slide), couldOpen_ = false, g.refused.clear(); }, kInk, "could:away");
}

// He has pointed at a place of our front for an ally's army: the request goes out, and the page tells what became of it.
void Ui::stretchPoint(app::Game& g, Spot at) {
    if (!g.war || pointing_.empty()) return;
    const int cell = g.war->ground->cellAt(at.x, at.y);
    if (pointing_.starts_with("drill")) {
        const size_t n = g.war->exercisers(cell).size();
        if (n < 2) refusal_ = "Too few divisions can come there", refusedAt_ = -1;
        else did("drill"), did("decision"), g.answers.push_back({"begin:" + pointing_ + ":" + std::to_string(cell), 0}), couldDay_ = -1, sound::play(sound::Cue::Stamp), call(g, say("%zu divisions set out for the manoeuvres", n), "They train for three weeks once they are there.", at);
        pointing_.clear();
        return;
    }
    const auto ends = g.war->around(uint8_t(std::atoi(pointing_.c_str() + pointing_.find(':') + 1)), cell);
    if (ends.empty()) g.refused = "Choose a place on our border or front.", couldOpen_ = true, couldDay_ = -1;
    else did("decision"), g.answers.push_back({"begin:" + pointing_ + ":" + std::to_string(cell), 0}), couldDay_ = -1, sound::play(sound::Cue::Stamp), call(g, "We have asked it to hold the front from " + g.war->place(ends[0]) + " to " + g.war->place(ends[1]), "The answer comes in two days.", at);
    pointing_.clear();
}
}  // namespace ui
