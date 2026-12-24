// "Decisions": what a player can begin by himself, without having been asked. They stand on the page of the government (paths.cpp): the list with the days each takes, and the one he looks at: what it is, what
// is known of its price and on which day it is done. Begun, it lies on the desk as a paper until that day and can be stopped there. No crime of a state is ever on this
// page: campaign::could() does not give one out, and its test says so.
#include "economy.hpp"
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
    if (westOpen(g)) {
        campaign::Could k;
        k.id = "west:day", k.title = "A day for the attack in the west", k.days = 21;
        k.text = "The Army High Command works out by when enough divisions can stand in the west, and lays the days before you. The way into France leads through the Netherlands, Belgium and Luxembourg. All three are neutral.";
        k.price = "The trains start when you name a day. The order itself comes to you two weeks before.";
        could_.push_back(std::move(k));
    }
    std::stable_sort(could_.begin(), could_.end(), [](auto& a, auto& b) { return a.days < b.days; });
    for (size_t i = 0; i < could_.size() && !couldWant_.empty(); ++i) if (could_[i].id == couldWant_ || (couldWant_.back() == ':' && could_[i].id.starts_with(couldWant_))) { couldAt_ = int(i); break; }
    couldWant_.clear();
    couldAt_ = std::clamp(couldAt_, -1, std::max(0, int(could_.size()) - 1));
}

// Its column on the page of the government (paths.cpp): a line each, with the days it takes.
void Ui::couldList(Paint& p, Rect r) {
    const float s = p.s, wide = r.x1 - r.x0, top = r.y0;
    hots_.push_back({{r.x0 - 6 * s, r.y0 - 48 * s, r.x1, top}, [this] { if (!couldOpen_ && !could_.empty()) couldOpen_ = true, pathsOpen_ = false, couldAt_ = couldRead_ = 0, couldSaid_.clear(), sound::play(sound::Cue::Paper); }, {}, "government:decisions"});
    std::vector<std::vector<std::string>> titles;
    std::vector<float> high;
    for (auto& k : could_) titles.push_back(p.lines(k.title, 13.5f, wide - 56 * s)), high.push_back((float(titles.back().size()) * 16 + 9) * s);
    int last = int(could_.size());
    for (float f = 0; last > 0 && (f += high[size_t(last) - 1]) <= r.y1 - top + 1;) --last;
    couldTop_ = std::clamp(couldTop_, 0, last);
    hots_.push_back({{r.x0 - 8 * s, top, r.x1, r.y1}, {}, [this](int d) { couldTop_ -= d; }, "could:list"});
    float y = top;
    for (size_t i = size_t(couldTop_); i < could_.size() && y + high[i] <= r.y1 + 1; y += high[i], ++i) {
        const Rect row{r.x0 - 8 * s, y, r.x1, y + high[i] - 2 * s};
        const bool on = couldOpen_ && int(i) == couldAt_;
        if (on) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        for (size_t k = 0; k < titles[i].size(); ++k) p.sign(r.x0, y + (15 + 16 * float(k)) * s, titles[i][k], 13.5f, on ? kBlue : kInk);
        p.sign(row.x1 - 5 * s, y + 15 * s, could_[i].days == 1 ? "1 day" : say("%d days", could_[i].days), 12, kFaint, Right);
        hots_.push_back({row, [this, i] { couldAt_ = int(i), couldRead_ = 0, couldSaid_.clear(), couldOpen_ = true, pathsOpen_ = false, sound::play(sound::Cue::Paper); }, [this](int d) { couldTop_ -= d; }, say("could:%zu", i + 1)});
    }
    if (couldTop_ < last) p.t.line(r.x1 - 12 * s, r.y1 - 6 * s, r.x1 - 8 * s, r.y1 - 2.5f * s, 1.6f * s, kFaint), p.t.line(r.x1 - 8 * s, r.y1 - 2.5f * s, r.x1 - 4 * s, r.y1 - 6 * s, 1.6f * s, kFaint);
}
// The one he looks at: what it is, in columns as in a newspaper; at the right what it brings and costs, and the button.
void Ui::couldDetail(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s), wide = r.x1 - r.x0, third = (wide - 44 * s) / 3, x2 = r.x0 + third + 22 * s, x3 = x2 + third + 22 * s;
    if (couldAt_ < 0 || couldAt_ >= int(could_.size())) {          // he has just begun something: a second click must not begin the next in the list
        float y = r.y0;
        for (auto& t : p.lines(!couldSaid_.empty() ? couldSaid_ : could_.empty() ? g.war->since() < 7 ? "The ministries open at six in the morning." : "There is nothing to decide today." : "", 15, wide)) p.sign(r.x0, y += 17 * s, t, 15, couldSaid_.empty() ? kInk : kBlue);
        if (!g.refused.empty()) p.sign(r.x0, y + 20 * s, g.refused, 13, kRed);
        return;
    }
    const campaign::Could& k = could_[size_t(couldAt_)];
    std::string price = k.price, on;                             // the day stands under the name
    if (const std::string done = "It is done on "; price.starts_with(done)) if (const size_t n = price.find('.'); n != std::string::npos) on = ": done on " + price.substr(done.size(), n - done.size()), price = price.substr(std::min(price.size(), n + 2));
    float y = r.y0 + 18 * s, size = 23;
    while (size > 14 && p.headWidth(k.title, size) > 2 * third) size -= 0.5f;
    p.head(r.x0, y, k.title, size), p.sign(r.x0, y += 17 * s, say(k.days == 1 ? "1 day" : "%d days", k.days) + on + (k.point ? "." : ". It can be stopped until then."), 12.5f, kFaint), y += 6 * s;
    std::vector<std::string> text;
    for (size_t i = 0; i < k.text.size();) { const size_t n = std::min(k.text.find('\n', i), k.text.size()); for (auto& t : p.lines(k.text.substr(i, n - i), 13, third)) text.push_back(t); i = n + 1; }
    const int fit = std::max(1, int((r.y1 - y) / (17 * s))), all = int(text.size());
    couldRead_ = std::clamp(couldRead_, 0, std::max(0, all - 2 * fit));
    hots_.push_back({{r.x0, r.y0, x3 - 14 * s, r.y1}, {}, [this](int d) { couldRead_ -= d * 2; }, "could:text"});
    for (int i = 0; i < 2 * fit && couldRead_ + i < all; ++i) p.sign(i < fit ? r.x0 : x2, y + (13 + 17 * float(i % fit)) * s, text[size_t(couldRead_ + i)], 13);
    const bool beside = all <= fit;                             // the text leaves the middle column free
    const float px = beside ? x2 : x3, under = beside ? r.y1 : r.y1 - 58 * s;
    if (beside && !(price.empty() && k.signs.empty())) p.t.box(x2 - 12 * s, r.y0, x2 - 12 * s + l, r.y1, alpha(kInk, 0.2f));
    p.t.box(x3 - 12 * s, r.y0, x3 - 12 * s + l, r.y1, alpha(kInk, 0.2f));
    float yc = r.y0 + 14 * s;
    if (!price.empty() || !k.signs.empty()) p.head(px, yc, "What it brings and costs", 13.5f, kFaint), yc += 5 * s;
    Signs small;
    for (auto& q : k.signs) small.push_back({q.text, q.country, q.hint, q.good});
    if (!small.empty()) yc += signs(p, small, px, yc + 4 * s, third, true, mx_, my_, &hint_) + 6 * s;
    for (size_t i = 0; i < price.size();) { const size_t n = std::min(price.find('\n', i), price.size()); for (auto& t : p.lines(price.substr(i, n - i), 13, third)) if (yc < under - 4 * s) p.sign(px, yc += 17 * s, t, 13); i = n + 1; }
    if (couldRead_ < all - 2 * fit) p.sign(x3 - 20 * s, r.y1 + 12 * s, "more below", 12, kFaint, Right);
    ticket(p, {x3, r.y1 - 38 * s, x3 + 176 * s, r.y1}, k.point ? "Choose the place" : k.id.starts_with("send:") ? "Choose how many" : k.id.starts_with("more:") ? "Look at them" : k.id == "west:day" ? "Ask for the days" : "Begin", s * 0.86f, [this, &g, id = k.id, title = k.title, point = k.point] {
        if (id == "west:day") { westFrom_ = g.war->hour, westWant_ = true, westAt_ = wroteAt_ = couldDay_ = -1, couldOpen_ = false, did("decision"), sound::play(sound::Cue::Paper); return; }      // the paper itself is the answer: desk.cpp
        if (id.starts_with("send:") || id.starts_with("more:")) { abroadOpen(g, uint8_t(std::atoi(id.c_str() + 5))); return; }
        if (point) { pointing_ = id, stretchCell_ = -2, tool_ = Tool::Stretch, couldOpen_ = false, g.refused.clear(), sound::play(sound::Cue::Pencil); return; }
        did("decision"), g.answers.push_back({"begin:" + id, 0}), couldDay_ = -1, couldRead_ = 0, couldAt_ = -1, couldSaid_ = "Under way: " + title + ".", sound::play(sound::Cue::Stamp);
    }, "could:begin");
    if (!g.refused.empty()) p.sign(x3, r.y1 - 46 * s, g.refused, 13, kRed);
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
    if (pointing_.starts_with("dig") || pointing_.starts_with("visit")) {
        const bool dig = pointing_.starts_with("dig");
        const auto o = dig ? g.war->digsAt(cell) : campaign::Campaign::Digging{};
        const auto v = dig ? campaign::Campaign::Visit{} : g.war->visitTo(at.x, at.y);
        if (const std::string& no = dig ? o.no : v.no; !no.empty()) refusal_ = no, refusedAt_ = -1;
        else {
            did("decision"), g.answers.push_back({"begin:" + pointing_ + ":" + std::to_string(cell), 0}), couldDay_ = -1, sound::play(sound::Cue::Stamp);
            if (dig) call(g, "Work begins at the border: " + o.place, "Trenches, wire and concrete are done in a hundred days.", at); else call(g, v.ship + " will visit " + v.place, say(v.days == 1 ? "She is there in a day and stays for five." : "She is there in about %d days and stays for five.", v.days), at);
        }
        pointing_.clear();
        return;
    }
    const auto ends = g.war->around(uint8_t(std::atoi(pointing_.c_str() + pointing_.find(':') + 1)), cell);
    if (ends.empty()) g.refused = "Choose a place on our border or front.", couldOpen_ = true, couldDay_ = -1;
    else did("decision"), g.answers.push_back({"begin:" + pointing_ + ":" + std::to_string(cell), 0}), couldDay_ = -1, sound::play(sound::Cue::Stamp), call(g, "We have asked it to hold the front from " + g.war->place(ends[0]) + " to " + g.war->place(ends[1]), "The answer comes in two days.", at);
    pointing_.clear();
}
}  // namespace ui
