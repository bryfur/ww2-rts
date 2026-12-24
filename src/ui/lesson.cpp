// The first minutes: an adjutant's slips, a sentence or two each. With an army of his own he gives it a front, draws an attack out of it and presses Start; then the clock. What is
// meant has a pencil ring; the next slip comes when it has been done, not when it has been read. Before anything else asks him: teaching() is what the staffs wait for. Where there is
// peace the attack comes with the war. Offered once, left at any time, begun again from the settings. And once, at his first battle, what the strip at its foot is for.
#include "ui.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <ostream>
#include <utility>

namespace ui {
using namespace sim;
using K = app::Keys;
using campaign::Hq;
using campaign::Stance;
namespace { enum Step { Offered, Pick, Front, Send, Attack, Go, Clock, End, Wait }; }         // Wait: until there is a war

static std::string named(const app::Game& g, int does) {
    const char* n = SDL_GetKeyName(g.keys.now[does]);
    return n && *n ? n : "(no key)";
}
// Whether its attack would begin at all: there is a war, or he has ordered one for this morning.
bool Ui::strikes(const app::Game& g) const { return g.war->war(g.nation) || (!decided_.empty() && g.war->hour <= g.war->start + 24); }

void Ui::teach(app::Game& g, int step) {
    if (step == Pick) pupil_ = pupil(g);
    if (step == Pick && pupil_ < 0) step = Clock;               // none of his armies has a border before it
    if (step == Attack && !strikes(g)) step = Clock;
    if (step == Clock && clockTaught_) step = End;
    if (step == End && pupil_ >= 0 && !struck_) step = Wait;
    if (step < 0 && step_ == Offered && g.paused && newsAt_ == g.minutes()) g.paused = false;           // it ran before he was asked
    step_ = step, stepAt_ = time_, seenMinute_ = g.minutes(), seenOn_ = ran_;
    if (step == Offered) pupil_ = -1, clockTaught_ = struck_ = false, lessonAsked_ = true;
    if (step == Clock) clockTaught_ = true;
    if (step == Attack) struck_ = true, target_ = lessonGoal(g);
    if (step == Attack || step == Offered) hush(g);             // it is read with the clock standing
    if (step >= 0 && step != Wait) sound::play(sound::Cue::Paper);
    if ((step == Pick || step == Attack) && pupil_ >= 0) if (const Base b = base(g, pupil_); b.divisions) { const double far = std::clamp(b.wide * 5, 450e3, 800e3); g.lookAt(b.at.x + far * 0.05, b.at.y + far * 0.07, far); }       // the slip lies above;
    if (step < 0 || step == End || step == Wait) taught_ = true, writeSettings(g);
    g.report("lesson: " + std::to_string(step));
}
// The army it is shown with: of those that stand before a border the one that attacks, and of these the greatest.
int Ui::pupil(const app::Game& g) const {
    const campaign::Campaign& c = *g.war;
    int best = -1;
    double most = 0;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level == 2 && q.cell >= 0) {
        const auto all = under(g, int(h));
        bool border = c.war(g.nation) && c.nears(int(h));       // in a war it is the enemy it must have before it
        if (!c.war(g.nation)) for (int i : all) if (const auto& u = c.units[size_t(i)]; !border && u.cell >= 0) for (int y = -4; y <= 4 && !border; ++y) for (int x = -4; x <= 4; ++x) {
            const int qx = c.ground->x(u.cell) + x, qy = c.ground->y(u.cell) + y;
            if (qx < 0 || qy < 0 || qx >= c.ground->w || qy >= c.ground->h) continue;
            const uint8_t o = c.owner[size_t(qy * c.ground->w + qx)];
            if (c.ground->land[size_t(qy * c.ground->w + qx)] && o && !c.friends(g.nation, o)) { border = true; break; }
        }
        double worth = 0;                                       // the greatest: men, and tanks
        for (int i : all) worth += c.units[size_t(i)].men * 1e-4 + c.units[size_t(i)].tanks * 1e-2;
        worth += (q.stance == Stance::Attack ? 1000 : q.stance == Stance::Demonstrate ? 500 : 0);
        if (border && worth > most) most = worth, best = int(h);
    }
    return best;
}
// A town that his first attack can take, by what its staff would say of it: the nearest of those it thinks best of. -1: none near its front.
int Ui::lessonGoal(const app::Game& g) const {
    const campaign::Campaign& c = *g.war;
    if (pupil_ < 0 || !c.war(g.nation)) return -1;
    std::vector<std::pair<int, int>> near;
    const auto all = under(g, pupil_);
    for (auto& t : c.ground->cities) if (t.people >= 5 && c.enemies(g.nation, c.owner[size_t(t.cell)])) {
        int far = 99;
        for (int i : all) if (const auto& u = c.units[size_t(i)]; u.inField() && u.cell >= 0 && c.ground->byLand(u.cell, t.cell)) far = std::min(far, c.ground->apart(u.cell, t.cell));
        if (far <= 7) near.push_back({far, t.cell});
    }
    std::sort(near.begin(), near.end());
    if (near.size() > 8) near.resize(8);
    int best = -1, most = -1;
    for (auto& [far, cell] : near) {
        Directive d = c.hqs[size_t(pupil_)].running;
        d.stance = Stance::Attack, d.objective = cell, d.price = Directive::Steady;
        const auto sent = c.sending({pupil_}, {d});
        const auto it = sent.find(pupil_);
        const auto who = it == sent.end() ? c.everybody(pupil_) : it->second.go;
        if (who.empty()) continue;
        const auto r = c.reckon(pupil_, d, who);
        const int worth = (r.odds ? std::min(r.odds, 300) : 300) - far * 12;
        if (worth > most) most = worth, best = cell;
    }
    return best;
}
// The staffs, the quiet fronts and the battles wait while he is shown how an order is given, and before he has said whether he wants it.
bool Ui::teaching(const app::Game& g) const { return (step_ >= 0 && step_ <= Go) || lessonDue(g) || (step_ == Wait && g.war->war(g.nation) && g.war->hour < g.war->nations[g.nation].warSince + 6); }
// It is offered when the war, or the years before it, have just begun.
bool Ui::lessonDue(const app::Game& g) const { return !taught_ && !lessonAsked_ && step_ < 0 && g.front && begun_ && g.war && g.nation && g.war->hour - g.war->start < 6; }

// Whether what the slip asks for has been done.
bool Ui::learnt(const app::Game& g) const {
    if (pupil_ >= 0 && step_ >= Front && step_ <= Go) {
        const Hq& q = g.war->hqs[size_t(pupil_)];
        const auto mark = pencils_.find(pupil_);
        const Directive d = mark != pencils_.end() ? mark->second : q.order;
        const bool sent = q.held && mark == pencils_.end();
        if (step_ == Front) return (mark != pencils_.end() || q.held) && d.stance == Stance::Hold && d.against;
        if (step_ == Send) return sent && d.stance == Stance::Hold;
        if (step_ == Attack) return (mark != pencils_.end() || q.held) && d.stance == Stance::Attack && d.objective >= 0;
        if (step_ == Go) return sent && d.stance == Stance::Attack;
    }
    switch (step_) {
    case Pick: { const auto hand = inHand(g); return std::any_of(hand.begin(), hand.end(), [&](auto& w) { return w.hq == pupil_; }); }
    case Clock: return !g.paused && (g.minutes() > seenMinute_ + 60 || ran_ > seenOn_);
    default: return false;
    }
}

void Ui::lessonSlip(Paint& p, app::Game& g) {
    // Offered when the war, or the years before it, have just begun and nothing lies on the table.
    if (lessonDue(g) && aloft_ && open_.empty() && !modal() && !aims_ && std::none_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.state && !put_.count(q.id); })) teach(g, Offered);
    if (step_ == Offered && !g.paused) step_ = -1;              // he lets the clock run past it: not in this war
    if (const int h = std::exchange(lessonWaits_, -1); h >= 0 && step_ < 0) pupil_ = h, step_ = Wait, clockTaught_ = lessonAsked_ = true, struck_ = false;       // from a saved war: the attack is still to come
    // The war is there. With the army of the lesson, if it still holds a front and has the enemy before it; else with another one from the front on; and if none has him before it, that was all.
    if (step_ == Wait && g.war && g.war->war(g.nation) && aloft_ && !modal() && !ask_ && lead_.stage == Leading::Quiet) {
        const Hq* q = pupil_ >= 0 && !under(g, pupil_).empty() && g.war->nears(pupil_) ? &g.war->hqs[size_t(pupil_)] : nullptr;
        if (q && q->held && q->order.stance == Stance::Hold && q->order.against) teach(g, Attack);
        else if (pupil(g) >= 0) hush(g), teach(g, Pick);
        else struck_ = true, teach(g, End);
    }
    if (step_ >= Pick && step_ <= Go && g.war && g.minutes() > seenMinute_ + 6 * 60) teach(g, -1);         // he has let the clock run past it: nobody is kept waiting for a lesson
    stripSlip(p, g);
    if (step_ < 0 || step_ == Wait || modal() || !aloft_ || !g.war) return;
    if (step_ == Pick) for (auto& w : inHand(g)) if (g.war->hqs[size_t(w.hq)].level == 2 && !under(g, w.hq).empty()) pupil_ = w.hq;       // or another one: it is his choice
    if (step_ > Offered && time_ - stepAt_ > 0.8 && learnt(g)) teach(g, step_ + 1);
    if (step_ < 0 || step_ == Wait || (step_ >= Clock && (ask_ || pool_ || lull_))) return;
    std::string say_, ring;
    const std::string who = pupil_ >= 0 ? g.war->hqs[size_t(pupil_)].name.substr(0, g.war->hqs[size_t(pupil_)].name.find(" (")) : "";
    switch (step_) {
    case Offered: say_ = strikes(g) ? "Would you like to see how it is done? We give one of your armies a front to hold and then an attack. It takes two minutes." : "Would you like to see how it is done? We give one of your armies a front to hold. It takes a minute; attacks follow when there is a war."; break;
    case Pick: say_ = "Select " + who + ", in this list or on the map."; ring = "army:" + who; break;
    case Front: say_ = "Choose Front, or press Z, and draw along the border ahead of the army. It will hold that front, and follow it when it moves."; ring = "brush:front"; break;
    case Send: say_ = "So far this is only a plan. Press Start and the order goes out."; ring = "button:Approve"; break;
    case Attack: say_ = "Now an attack. Choose Attack, or press X, and draw an arrow from the front to " + (target_ >= 0 ? english(g.war->place(target_)) + "." : "the place you want."); ring = inHand(g).empty() ? "army:" + who : "brush:attack"; break;
    case Go: say_ = "Decide how many men it may cost. Then press Start."; ring = "button:Approve"; break;
    case Clock: say_ = named(g, K::Pause) + " starts and pauses the clock; 1 to 4 set the speed. Next event runs on until something needs you."; ring = "clock"; break;
    default: say_ = "That is all you need. Your armies bring you their questions in the evening, and when a battle is worth seeing you will be called."; break;
    }
    for (char& c : ring) if (c == ' ') c = '_';
    if (ring == "button:Approve") for (auto& q : hots_) if (q.name == "button:Start") ring = q.name;
    const float s = p.s, w = 400 * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = 56 * s + under_;
    if (step_ == Attack && target_ >= 0) if (const Pixel q = p.at(spot(g, target_)); q.ok) {        // round the town as well
        const float r0 = 17 * s, done = pencilled("ring:town") * 6.7f;
        p.type(q.x, q.y + r0 + 14 * s, english(g.war->place(target_)), 14, kBlue, Centre, kHalo);
        for (float a = 0; a < done; a += 0.25f) { const float b = std::min(done, a + 0.25f); p.t.line(q.x + r0 * std::cos(a - 2.2f), q.y + r0 * 0.85f * std::sin(a - 2.2f), q.x + r0 * 1.04f * std::cos(b - 2.2f), q.y + r0 * 0.88f * std::sin(b - 2.2f), 2.6f * s, 2.6f * s, {kBlue, kHalo, 1.2f * s, 0, true}, a * 20); }
    }
    const auto lines = p.wrap(say_, 14, w - 32 * s);
    const bool ask = step_ == Offered, last = step_ == End;
    const float h = (22 + float(lines.size()) * 18 + 32) * s;
    if (!ring.empty()) for (auto& q : hots_) {                  // round what is meant
        std::string n = q.name;
        for (char& c : n) if (c == ' ') c = '_';
        if (n != ring) continue;
        const float cx = (q.r.x0 + q.r.x1) / 2, cy = (q.r.y0 + q.r.y1) / 2, rx = (q.r.x1 - q.r.x0) / 2 + 9 * s, ry = (q.r.y1 - q.r.y0) / 2 + 8 * s, done = pencilled("ring:" + ring) * 6.7f;
        for (float a = 0; a < done; a += 0.22f) {               // not quite closed on itself, as a hand does it
            const float b = std::min(done, a + 0.22f), k0 = 1 + 0.045f * a / 6.7f, k1 = 1 + 0.045f * b / 6.7f;
            p.t.line(cx + rx * k0 * std::cos(a - 2.2f), cy + ry * k0 * std::sin(a - 2.2f), cx + rx * k1 * std::cos(b - 2.2f), cy + ry * k1 * std::sin(b - 2.2f), 2.4f * s, 2.4f * s, {kBlue, 0, 0, 0, true}, a * 20);
        }
        break;
    }
    const Laid laid = lay(p, 40 + step_);
    p.t.paper(x0, y0, x0 + w, y0 + h, kPaper, 12 * s, s, 40);
    p.t.box(x0, y0, x0 + 4 * s, y0 + h, kBlue);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    float y = y0 + 24 * s;
    for (auto& q : lines) p.type(x0 + 18 * s, y, q, 14), y += 18 * s;
    const float by = y0 + h - 30 * s;
    if (ask) {
        button(p, {x0 + 18 * s, by, x0 + 128 * s, by + 22 * s}, "Show me", 0, false, [this, &g] { teach(g, Pick); }, kBlue, "lesson:yes");
        button(p, {x0 + w - 142 * s, by, x0 + w - 14 * s, by + 22 * s}, "No, thank you", 0, false, [this, &g] { teach(g, -1); }, kInk, "lesson:no");
    } else {
        for (int i = 1; i < End; ++i) p.t.disc(x0 + (22 + float(i - 1) * 11) * s, by + 11 * s, 3 * s, i <= step_ ? kBlue : alpha(kFaint, 0.35f), 0);
        button(p, {x0 + w - 82 * s, by, x0 + w - 14 * s, by + 22 * s}, last ? "Close" : "Skip", 0, false, [this, &g] { teach(g, -1); }, last ? kBlue : kInk, "lesson:no");
    }
}

void Ui::lessonSave(std::ostream& o) const { if (step_ == Wait && pupil_ >= 0) o << "lesson " << pupil_ << "\n"; }

// Once, at the first battle he comes to: what the strip at its foot is for.
void Ui::stripSlip(Paint& p, app::Game& g) {
    if (stripTaught_ || aloft_ || modal() || !g.now() || lead_.stage == Leading::Called || lead_.stage == Leading::Coming) return;
    const Hot* next = nullptr;
    for (auto& q : hots_) if (q.name == "fight:next") next = &q;
    if (!next) return;
    if (stripAt_ < 0) stripAt_ = time_, seenOn_ = ran_, sound::play(sound::Cue::Paper), g.report("lesson: the strip");
    if (ran_ > seenOn_ || time_ - stripAt_ > 90) { stripTaught_ = true, writeSettings(g); return; }
    const float s = p.s, w = 400 * s, x0 = std::floor(p.v.w / 2 - w / 2);
    const auto lines = p.wrap("The division's own staff leads this battle. The strip below shows what comes next, and asks you when a decision is yours. This button runs the clock to that point; Map takes you back.", 14, w - 32 * s);
    const float h = (22 + float(lines.size()) * 18 + 32) * s, y0 = next->r.y0 - h - 150 * s;
    const float cx = (next->r.x0 + next->r.x1) / 2, cy = (next->r.y0 + next->r.y1) / 2, rx = (next->r.x1 - next->r.x0) / 2 + 9 * s, ry = (next->r.y1 - next->r.y0) / 2 + 8 * s, done = pencilled("ring:strip") * 6.7f;
    for (float a = 0; a < done; a += 0.22f) { const float b = std::min(done, a + 0.22f); p.t.line(cx + rx * std::cos(a - 2.2f), cy + ry * std::sin(a - 2.2f), cx + rx * std::cos(b - 2.2f), cy + ry * std::sin(b - 2.2f), 2.4f * s, 2.4f * s, {kBlue, 0, 0, 0, true}, a * 20); }
    const Laid laid = lay(p, 49);
    p.t.paper(x0, y0, x0 + w, y0 + h, kPaper, 12 * s, s, 49), p.t.box(x0, y0, x0 + 4 * s, y0 + h, kBlue);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    float y = y0 + 24 * s;
    for (auto& q : lines) p.type(x0 + 18 * s, y, q, 14), y += 18 * s;
    button(p, {x0 + w - 82 * s, y0 + h - 30 * s, x0 + w - 14 * s, y0 + h - 8 * s}, "Close", 0, false, [this, &g] { stripTaught_ = true, writeSettings(g); }, kBlue, "strip:good");
}
}  // namespace ui
