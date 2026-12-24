// What is asked of him, from the first page of his war, as a short list beside the map: three lines at most, each leads to where it is done and is ticked once he has done it. It
// goes by itself when all of it is done, or after the first weeks, or when he puts it away. Nothing depends on it. The words are front.tsv's, where each leads is steps.tsv.
#include "calendar.hpp"
#include "nation/speech.hpp"
#include "nation/nation.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <fstream>
#include <sstream>

namespace ui {
constexpr float kWide = 304, kEdge = 12;
constexpr int kWar = 21, kPeace = 150;                          // days it lies there at the most

void Ui::stepsBegin(app::Game& g) {
    steps_.clear(), did_.clear(), stepsOver_ = -1;
    if (!g.war || !g.front || !g.nation) return;
    const int day = g.war->start / 24;
    const std::string id = idOf(*g.war, g.nation), start = day >= calendar::dayOf(1939, 1, 1) ? "1939-09-01" : "1936-01-01";
    const auto words = askedOf(g.war->nations[g.nation].name, day);
    std::ifstream in(nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../countries/steps.tsv");
    for (std::string l; std::getline(in, l);) {
        std::istringstream row(l);
        std::string who, when, to;
        size_t n = 0;
        if (l.empty() || l[0] == '#' || !(row >> who >> when >> n >> to) || who != id || when != start || !n || n > words.size()) continue;
        Step k;
        k.text = words[n - 1], k.to = to;
        for (std::string w; row >> w;) { const size_t star = w.find('*'); k.done.push_back({w.substr(0, star), star == w.npos ? 1 : std::atoi(w.c_str() + star + 1)}); }
        steps_.push_back(std::move(k));
    }
}

void Ui::stepGo(app::Game& g, const std::string& to) {
    sound::play(sound::Cue::Paper);
    if (to == "intelligence") { intelOpen(g); return; }
    if (to == "economy" || to == "supplies") { worksOpen(g), turnTo(to == "supplies" ? Supplies : Equipment); return; }
    if (to == "diplomacy") { countries_ = true, skies_ = waters_ = false; return; }
    if (to == "navy") { waters_ = true, countries_ = skies_ = false, g.formations.clear(); return; }
    if (to == "send") {                                         // the ally over the sea who fights our war
        for (int n = 1; n < campaign::kNations && size_t(n) < g.war->nations.size(); ++n) if (g.war->maySend(uint8_t(n)) || g.war->force(g.nation, uint8_t(n))) { abroadOpen(g, uint8_t(n)); return; }
        call(g, g.war->war(g.nation) ? "No division can go now" : "First comes the decision about the war", g.war->war(g.nation) ? "" : "Divisions go to an ally once we fight at his side.", {});
        return;
    }
    if (to == "decisions" || to == "drill") { couldOpen_ = true, couldDay_ = -1, couldAt_ = couldTop_ = couldRead_ = 0, couldSaid_.clear(), couldWant_ = to == "drill" ? "drill:0" : ""; return; }
    if (to == "papers") {
        for (auto& q : g.papers) if (q.kind == app::Paper::Question) { open_ = q.id, choice_ = -1, readTop_ = 0; return; }
        call(g, "Nothing waits for your signature now", "The paper comes when it is due, and stops the clock.", {});
        return;
    }
    if (to == "orders" && g.war->war(g.nation)) { ordersOpen_ = true, ordersTop_ = 0; return; }
    // Out on the map: the army that has a border or the enemy before it, in his hand.
    if (const int h = pupil(g); h >= 0) {
        g.formations = {app::Game::kStaffKey + h}, papers_ = true;
        if (const Base b = base(g, h); b.divisions) g.lookAt(b.at.x, b.at.y, std::clamp(b.wide * 5, 450e3, 800e3));
        call(g, to == "attack" ? "Press X and draw an arrow from the front to the place you want" : "Press Z and draw along the border: the army takes up that front", "Then press Start.", {});
    }
}

void Ui::stepsSheet(Paint& p, app::Game& g) {
    stepsEnd_ = stepsHigh_ = 0;
    if (steps_.empty() || !g.war || !g.formations.empty() || skies_ || waters_ || countries_ || aims_ || step_ >= 0) return;
    const bool war = g.war->war(g.nation);
    if (war) did_["war"] = 1;
    if (g.war->hour > g.war->start + 24 * (war ? kWar : kPeace)) { steps_.clear(); return; }
    auto done = [&](const Step& k) { for (auto& [what, often] : k.done) if (auto it = did_.find(what); it != did_.end() && it->second >= often) return true; return false; };
    size_t n = 0;
    for (auto& k : steps_) {
        const bool now = done(k);
        if (now && !k.over) k.over = true, sound::play(sound::Cue::Pencil), g.report("step done: " + k.text);
        n += k.over;
    }
    if (n == steps_.size()) { if (stepsOver_ < 0) stepsOver_ = time_; if (time_ - stepsOver_ > 5) { steps_.clear(); return; } }
    const float s = p.s, w = kWide * s, x0 = kEdge * s, y0 = army_.y1 + 8 * s, inner = w - 52 * s;
    std::vector<std::vector<std::string>> words;
    float h = 36 * s;
    for (auto& k : steps_) words.push_back(p.lines(k.text, 14, inner)), h += (float(words.back().size()) * 17 + 9) * s;
    stepsHigh_ = h + 8 * s;                                     // the list of his armies makes room for it in the next picture
    if (y0 + h > p.v.h - 10 * s) return;
    stepsEnd_ = y0 + h;
    const Laid laid = lay(p, 57);
    p.t.paper(x0, y0, x0 + w, y0 + h, kPaper, 9 * s, s, 57), p.t.box(x0, y0, x0 + 4 * s, y0 + h, kTicket);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}, "steps"});
    const float x = x0 + 14 * s;
    p.sign(x, y0 + 21 * s, "What is asked of you", 12.5f, kRed);
    const Rect off{x0 + w - 28 * s, y0 + 6 * s, x0 + w - 6 * s, y0 + 26 * s};
    p.cross((off.x0 + off.x1) / 2, (off.y0 + off.y1) / 2, 3.8f * s, 1.6f * s, over(off) ? kRed : kFaint);
    hots_.push_back({off, [this] { steps_.clear(), sound::play(sound::Cue::Slide); }, {}, "steps:away"});
    float y = y0 + 30 * s;
    for (size_t i = 0; i < steps_.size(); ++i) {
        const Step& k = steps_[i];
        const Rect r{x0 + 6 * s, y, x0 + w - 4 * s, y + (float(words[i].size()) * 17 + 7) * s};
        if (!k.over && over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        const float by = y + 6 * s;
        p.t.frame(x, by, x + 11 * s, by + 11 * s, std::max(1.0f, 1.2f * s), k.over ? kFaint : kInk);
        if (k.over) p.t.line(x + 2 * s, by + 6 * s, x + 5 * s, by + 9.5f * s, 2 * s, 2 * s, {kBlue}), p.t.line(x + 5 * s, by + 9.5f * s, x + 13 * s, by - 2 * s, 2 * s, 1.2f * s, {kBlue});
        for (size_t j = 0; j < words[i].size(); ++j) p.sign(x + 20 * s, y + (16 + 17 * float(j)) * s, words[i][j], 14, k.over ? kFaint : over(r) ? kBlue : kInk);
        if (!k.over) hots_.push_back({r, [this, &g, to = k.to] { stepGo(g, to); }, {}, say("step:%zu", i + 1)});
        y += (float(words[i].size()) * 17 + 9) * s;
    }
}
}  // namespace ui
