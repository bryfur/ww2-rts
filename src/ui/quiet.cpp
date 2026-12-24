// N on the map: the days go by until something needs him, a month at most, and a line says why they stopped. What stops them is asked after every
// hour of the war (Game::onRun), not after every picture, so that no decision of his is passed however fast it goes. Any key and any click ends it.
#include "ui.hpp"
#include "calendar.hpp"
#include "sound/cue.hpp"

namespace ui {
using namespace campaign;

static std::string days(int hours) { return hours < 24 ? hours < 2 ? "One hour later." : say("%d hours later.", hours) : hours < 48 ? "One day later." : say("%d days later.", hours / 24); }

void Ui::runDays(app::Game& g) {
    const Campaign& c = *g.war;
    if (ask_ || pool_) { refusal_ = ask_ ? "Your armies are waiting for an answer" : "The new divisions need an army first", refusedAt_ = -1, g.report("next: first " + std::string(ask_ ? "the armies" : "the divisions")); return; }
    if (!pencils_.empty()) { refusal_ = "Start or cancel the plan you have drawn first", refusedAt_ = -1, g.report("next: first the pencil"); return; }
    if (const auto all = lulls(g); lull_ && std::any_of(all.begin(), all.end(), [&](int h) { return c.hqs[size_t(h)].wish != Hq::Content; })) { refusal_ = "An army on a quiet front is waiting for an answer", refusedAt_ = -1, g.report("next: first the quiet fronts"); return; }
    slips_.close(kLull, around(g));                             // he had it open by himself
    // What must be answered within the hour comes first. Everything else that lies open he knows of, and it stops the clock a day before its time and once more in the last hour.
    for (auto& q : g.papers) if (q.kind == app::Paper::Question && !q.quiet && q.due - c.hour <= 1) {      // quiet: he has begun it himself, and it stops no clock
        call(g, q.from + ": " + q.title, "It has to be answered before time can go on.", {}, DeskPaper), wirePaper_ = q.id;
        g.paused = true, sound::play(sound::Cue::Telephone), g.report("next: first " + q.title);
        return;
    }
    morning_ = day_ = end_ = tonight_ = briefing_ = couldOpen_ = pathsOpen_ = ordersOpen_ = works_.open = lab_.open = intel_.open = false, abroad_.ally = 0, person_ = {};       // what he was reading is read
    run_ = {}, run_.on = true, run_.from = run_.seen = c.hour, run_.news = news_.size(), run_.shown = g.minutes() / 1440;
    for (auto& q : g.papers) if (q.kind == app::Paper::Question) run_.asked.insert(q.id);
    if (quiet_.war() != &c || quiet_.at() != c.hour) quiet_.begin(c, g.nation);
    run_.byDay = quiet_.moving(c), run_.until = c.hour + (run_.byDay ? 1 : 31) * 24;
    wire_.clear();
    g.paused = false, g.pace.run = app::Pace::kDays[g.pace.peace];
    g.report("on to the next");
}

// Stops it now. said: a slip already says why.
void Ui::endDays(app::Game& g, const std::string& why, int cell, bool said) {
    if (!run_.on) return;
    run_.on = false, g.pace.halt(), g.paused = true;
    const int gone = g.war->hour - run_.from;
    if (!said && !why.empty()) {
        const Spot at = cell >= 0 ? Spot{g.war->ground->mapX(cell), g.war->ground->mapY(cell)} : Spot{};
        call(g, why, run_.byDay && gone >= 24 ? "While our front is moving, time runs a day at a time." : gone >= 28 * 24 && !could_.empty() ? say("Under Decisions there %s %zu you could take.", could_.size() == 1 ? "is" : "are", could_.size()) : days(gone), at);
    }
    g.report("next: " + (why.empty() ? wire_ : why) + say(" (%s, %02d:00, after %d hours)", dateOf(g.war->hour / 24).c_str(), g.war->hour % 24, gone));
}

void Ui::everyHour(app::Game& g) {
    if (!run_.on || !g.war || g.war->hour == run_.seen) return;
    const Campaign& c = *g.war;
    const int was = run_.seen, rang = rings_, held = g.pace.calls;
    run_.seen = c.hour;
    const size_t heard = news_.size();
    warUpdate(g);                                               // the news, and the desk
    if (ask_ || pool_ || lull_) return endDays(g, "", -1, true); // orders.cpp or lull.cpp has laid it before him
    const Quiet::Why why = quiet_.hour(c);
    int weight = 0;
    const News* great = nullptr;
    for (size_t i = heard; i < news_.size(); ++i) if (news_[i].weight > weight) great = &news_[i], weight = great->weight;
    if (weight) run_.marks[c.hour / 24] = std::max(run_.marks[c.hour / 24], weight);
    if (menu_ || end_ || day_ || morning_) return endDays(g, end_ || day_ ? "The campaign is over" : morning_ ? "The morning report" : "Paused");
    // Papers that ask him: a new one, one that is due tomorrow, one that holds without him after this hour.
    const app::Paper* asks = nullptr;
    for (auto& q : g.papers) if (q.kind == app::Paper::Question && !q.quiet) {
        for (auto& a : q.answers) signed_.insert(q.title + ": " + a.word);
        const int left = q.due - c.hour, before = q.due - was;
        if (!run_.asked.count(q.id) || (left <= 24 && before > 24) || left <= 1) if (!asks || q.due < asks->due) asks = &q;
    }
    if (asks && open_ == asks->id) return endDays(g, asks->from + ": " + asks->title, -1, true);         // it lies on the table already
    if (asks) {
        call(g, asks->from + ": " + asks->title, "Answer by " + clock((asks->due % 24) * 60) + " on " + dateOf(asks->due / 24) + ". Without an answer: " + asks->answers[size_t(asks->standing)].word + ".", {}, DeskPaper), wirePaper_ = asks->id;
        return endDays(g, "", -1, true);
    }
    if (!open_.empty()) return endDays(g, "A paper", -1, true);
    // Two slips stop nothing: the page of the record, and a morning's report that he has not asked to be stopped for (the page Calls).
    const bool record = (wireOpens_ == MorningPaper && g.pace.calls == held) || (wireOpens_ == DeskPaper && std::any_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == wirePaper_ && q.kind == app::Paper::Record; }));
    if (g.paused && (record || rings_ == rang)) return endDays(g, why ? why.text : "A report has come in", why.cell);         // the page of a year, an account
    if (g.paused || g.pace.calls != held || (rings_ != rang && !record)) return rings_ != rang ? endDays(g, "", -1, true) : endDays(g, why ? why.text : great ? great->text : "Something has happened", why.cell);
    if (!g.word.empty()) return endDays(g, g.word, -1, true);
    if (why) return endDays(g, why.text, why.cell);
    // What he has signed himself comes back as news when it is done: that needs him no more.
    if (great && weight >= 2 && quiet_.great() && !signed_.count(great->text)) return call(g, great->text, days(c.hour - run_.from), great->placed ? great->at : Spot{}), endDays(g, "", -1, true);
    if (!run_.byDay && quiet_.moving(c)) run_.byDay = true, run_.until = std::min(run_.until, c.hour + 24);
    if (c.hour >= run_.until) return endDays(g, run_.byDay ? "Another day" : "A month without anything for you to decide");
}

// Whether the table in slips.hpp holds, looked at in every game that a script plays (Play::play fails on a line that begins with FAULT): what stops the clock is there to be read within
// the hour, and the clock never stands without anything to read.
void Ui::audit(app::Game& g) {
    if (!g.war || !begun_ || fronts() || menu_ || unseen_ > 5) { owed_.clear(), stoodStill_ = -1, ranBefore_ = !g.paused; return; }
    const Campaign& c = *g.war;
    if (!owed_.empty()) {
        std::string seen;                                       // the last picture
        for (auto& t : g.said) seen += t.name + " ";
        auto opening = [](const std::string& t) { size_t e = 0; for (int k = 0; k < 4 && e != t.npos; ++k) e = t.find(' ', e + 1); return t.substr(0, e); };
        std::erase_if(owed_, [&](auto& o) {
            if (seen.find(opening(o.second)) != seen.npos) return true;
            if (c.hour <= o.first + 1) return false;
            g.report("FAULT: nobody was told: " + o.second);
            return true;
        });
    }
    if (c.waits && c.war(g.nation)) for (int h : askers(g)) if (const Hq& q = c.hqs[size_t(h)]; heed(matterOf(q)) == Heed::Stops && !calledFor_.count({h, q.asked}) && !askLater_.count({h, q.asked}) && c.hour > q.asked + 1 && c.hour > warOldHour_ + 1) {
        g.report("FAULT: " + q.name + " asks what cannot wait, and nobody has heard it: " + q.said), calledFor_.insert({h, q.asked});
    }
    if (ranBefore_ && g.paused && time_ - inputAt_ > 0.3) stoodStill_ = 0;
    ranBefore_ = !g.paused;
    if (!g.paused || time_ - inputAt_ < 0.3) stoodStill_ = -1;
    if (stoodStill_ < 0 || ++stoodStill_ < 20) return;
    stoodStill_ = -1;
    if (aloft_ && wire_.empty() && !modal() && !ask_ && !pool_ && !lull_ && !slips_.his() && found_.empty() && lead_.stage == Leading::Quiet && step_ < 0 && !(fight_.open && fight_.asks)) g.report("FAULT: the clock stands, and nothing says why");
}

// His hand stops it: whatever he does then, he does with the clock standing. A click does nothing else, for it was not aimed.
bool Ui::stayHand(app::Game& g, const SDL_Event& e) {
    if (!run_.on) return false;
    const bool click = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN, key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat;
    if (!click && !key) return false;
    endDays(g, "Paused"), wire_.clear();
    if (click) return moved_ = boxing_ = rightDown_ = false, onPaper_ = mine_ = true;
    mod_ = e.key.mod;
    return e.key.key == SDLK_SPACE || e.key.key == SDLK_N || e.key.key == SDLK_ESCAPE || e.key.key == SDLK_RETURN;
}

// Beside the clock, for whoever does not know the key.
void Ui::daysTab(Paint& p, app::Game& g) {
    const float s = p.s, x1 = std::floor(clockLeft(p) + (kClock / 2 + (under_ > 0 ? 215 : 52)) * s), x0 = x1 - 104 * s, top = (under_ > 0 ? 48 : 45) * s;
    if (!aloft_ || run_.on || !g.war || modal()) return;
    const Rect r{x0, top, x1, top + 21 * s};
    if (under_ <= 0) p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 5 * s, s, 23);
    if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
    const float cx = r.x0 + 7 * s, cy = (r.y0 + r.y1) / 2;
    for (float d : {0.0f, 8.0f}) p.t.line(cx + d * s, cy, cx + (d + 8) * s, cy, 11 * s, 0, {kBlue});
    p.sign(r.x0 + 29 * s, r.y0 + 15.5f * s, "Next event", 14, kInk);
    hots_.push_back({r, [this, &g] { runOn(g); }, {}, "next"});
}

// The calendar under the clock while the days go by: the day in great figures, a stroke for each day until it stops at the latest, and the last lines of the diary.
bool Ui::daysSlip(Paint& p, app::Game& g) {
    if (!run_.on) return false;
    const double now = g.minutes() / 1440;
    run_.shown += (now - run_.shown) * (1 - std::exp(-9.0 * std::max(double(p.v.dt), 1e-3)));
    const float s = p.s, w = kClock * s, x = clockLeft(p), y = 50 * s + under_;
    std::vector<const News*> last;                              // the newest below
    for (size_t i = news_.size(); i-- > run_.news && last.size() < 3;) if (news_[i].weight > 0) last.insert(last.begin(), &news_[i]);
    run_.lines = std::max(run_.lines, last.size());
    const Rect r{x, y, x + w, y + (92 + 18 * float(run_.lines)) * s};
    const Laid laid = lay(p, 11);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 10 * s, s, 11);
    const int day = int(run_.shown);
    const auto d = calendar::dateOf(day);
    static const char* const week[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
    p.type(x + 58 * s, y + 52 * s, say("%d", d.day), 46, day % 7 == 4 ? kRed : kInk, Centre);         // 1 January 1936 was a Wednesday
    p.type(x + 104 * s, y + 32 * s, std::string(calendar::monthName(d.month)) + say(" %d", d.year), 20, kInk);
    p.sign(x + 105 * s, y + 51 * s, week[(day + 2) % 7], 14, kFaint);
    p.sign(r.x1 - 14 * s, y + 51 * s, "any key pauses", 12, kFaint, Right);
    const int first = run_.from / 24, n = std::max(1, (run_.until + 23) / 24 - first);
    const float x0 = x + 16 * s, step = (w - 32 * s) / float(n);
    for (int i = 0; i < n; ++i) {
        const float done = float(std::clamp(run_.shown - (first + i), 0.0, 1.0)), a = x0 + step * float(i), b = a + std::max(step - 3 * s, 1.0f);
        p.t.box(a, y + 64 * s, b, y + 72 * s, alpha(kInk, 0.13f));
        const auto m = run_.marks.find(first + i);
        if (done > 0) p.t.box(a, y + 64 * s, a + (b - a) * done, y + 72 * s, m != run_.marks.end() && m->second > 1 ? kRed : kBlue);
        if (calendar::dateOf(first + i).day == 1) p.sign(a, y + 84 * s, calendar::monthName(calendar::dateOf(first + i).month), 10.5f, kFaint);
    }
    float ty = y + 101 * s;
    for (auto* e : last) {
        const std::string when = say("%d %.3s", calendar::dateOf(e->hour / 24).day, calendar::monthName(calendar::dateOf(e->hour / 24).month));
        std::string t = e->text;
        const float room = w - 86 * s;
        if (p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) > room) { while (t.size() > 4 && p.t.width(t + "\u2026", {13 * s, 0, 0, 0.012f, Text::Sign}) > room) { do t.pop_back(); while (!t.empty() && (t.back() & 0xc0) == 0x80); } t += "\u2026"; }
        p.sign(x + 16 * s, ty, when, 13, kFaint), p.sign(x + 70 * s, ty, t, 13, e->mark == 2 ? kRed : e->mark == 1 ? kBlue : kInk), ty += 17 * s;
    }
    hots_.push_back({r, [] {}, {}, "days"});
    return true;
}
}  // namespace ui
