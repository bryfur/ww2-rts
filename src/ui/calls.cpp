// Calls: a slip under the clock that says what happened and who will do what about it by when. G goes there and Z comes back;
// N runs on to the next thing worth a look. docs/design.md, section 3.
#include "ui.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>

namespace ui {
using namespace sim;

void Ui::call(app::Game& g, const std::string& what, const std::string& answer, Spot at, Open opens) {
    wire_ = what, wireSays_ = answer, wireAt_ = at, wiredAt_ = time_, wireTick_ = int(g.minutes()), wireOpens_ = opens;
    if (at.x != 0 || at.y != 0) callAt_ = at;
}

// What comes of it: the battalion's next line, else its staff, else the player himself.
std::string Ui::follows(const app::Game& g, int battalion) const {
    if (battalion < 0) return "";
    const Battle& b = *g.now();
    const Battalion& n = b.battalions[size_t(battalion)];
    const int now = b.tick;
    if (n.arrives >= 0) return "New orders reach it at " + clock(n.arrives) + ".";
    if (n.task >= 0 && size_t(n.task) < n.plan.size()) {
        const Task& t = n.plan[size_t(n.task)];
        const std::string there = words_.goal(g, t.x, t.y);
        if (t.mission == Mission::Attack && n.phase == Attacking) return "It is to take " + there + (t.end > now ? " by " + clock(t.end) : "") + ".";
        if (t.mission == Mission::Attack && n.phase == Forming) return (n.tries ? "It tries again at " : "It attacks at ") + clock(std::max(t.start, now + 1)) + ".";
        if (size_t(n.task) + 1 < n.plan.size()) if (const Task& next = n.plan[size_t(n.task) + 1]; next.mission == Mission::Attack && next.start < now + 12 * 60)
            return "It goes on to " + words_.goal(g, next.x, next.y) + " at " + clock(std::max(next.start, now + 1)) + ".";
    }
    if (n.hq >= 0 && !n.held) if (const Headquarters& h = b.headquarters[size_t(n.hq)]; h.automatic) {
        if (h.step == Headquarters::Telling) return "New orders are on their way down.";
        if (h.step == Headquarters::Weighing) return "Its staff is weighing what to do.";
        if (h.look > now) return "Its staff decides at " + clock(h.look) + ".";
    }
    return n.held || (n.hq >= 0 && !b.headquarters[size_t(n.hq)].automatic) ? "It waits for your orders." : "";
}

// G: land where they are firing, if anybody is near the place the call spoke of.
bool Ui::goToCall(app::View& v, app::Game& g) {
    if (leadYes(v, g)) return true;
    if (callAt_.x == 0 && callAt_.y == 0) return false;
    if (backDist_ <= 0) back_ = {v.camera.x, v.camera.y}, backDist_ = v.camera.dist;       // the way back is to where one was before the first of them
    Spot at = callAt_;
    const bool field = g.now() && at.x > extent_.x && at.y > extent_.y && at.x < extent_.x + extent_.w && at.y < extent_.y + extent_.h;
    if (field) {
        double near = 1500;
        for (auto& c : g.before()->companies) if (c.fired && (c.side == g.player || c.seen >= 600)) {
            Spot s;
            g.toMap(c, s.x, s.y);
            if (const double d = std::hypot(s.x - callAt_.x, s.y - callAt_.y); d < near) near = d, at = s;
        }
    }
    g.lookAt(at.x, at.y, field ? std::min(v.camera.dist, 2500.0) : std::min(v.camera.dist, 250e3));
    wire_.clear();
    return true;
}
bool Ui::goBack(app::Game& g) {
    if (backDist_ <= 0) return false;
    g.lookAt(back_.x, back_.y, backDist_), backDist_ = 0;
    return true;
}

// N: as fast as it can be followed, until something happens; an hour at most in the field, on the map a day.
void Ui::runOn(app::Game& g) {
    if (onFrom_ >= 0) { stopRun(g, ""); return; }
    ++ran_;
    onFrom_ = g.minutes(), onNotes_ = notes_.size(), onNews_ = news_.size(), onPapers_ = g.papers.size(), onLosses_ = 0;
    onOrders_ = 0;
    if (g.now()) for (size_t i = 0; i < g.before()->companies.size(); ++i) if (own(g, int(i))) onOrders_ += g.before()->companies[i].told.at >= 0, onLosses_ += g.before()->companies[i].men;
    onTable_ = table(g), onSize_ = g.now() ? g.now()->companies.size() : 0;
    g.paused = false, g.pace.run = aloft_ ? app::Pace::kWish[g.pace.peace ? 2 : 1][3] : 600;
    g.report("on to the next");
}
void Ui::stopRun(app::Game& g, const std::string& why) {
    onFrom_ = -1, g.pace.run = 0;
    if (!why.empty()) g.pace.hold(aloft_ ? 60 : 3), g.report("next: " + why);
}
void Ui::watchRun(app::Game& g) {
    if (onFrom_ < 0) return;
    if (g.paused || g.pace.run <= 0) { onFrom_ = -1, g.pace.run = 0; return; }                   // the player's hand, or a paper
    const double gone = g.minutes() - onFrom_;
    if (g.papers.size() > onPapers_) return stopRun(g, "a paper");
    if (aloft_) {
        for (; onNews_ < news_.size(); ++onNews_) if (const News& n = news_[onNews_]; n.weight >= 2 || n.mark == 2) {
            call(g, n.text, "", n.placed ? n.at : Spot{});
            return stopRun(g, n.text);
        }
        if (gone >= (g.pace.peace ? 31 : 1) * 1440) stopRun(g, g.pace.peace ? "a month" : "a day");
        return;
    }
    if (!g.now()) return stopRun(g, "the battle is over");
    for (; onNotes_ < notes_.size(); ++onNotes_) if (const Note& n = notes_[onNotes_]; n.mark || n.text.find("attacks") != std::string::npos) {
        if (wire_.empty() || wiredAt_ < time_ - 0.5) call(g, n.text, "", n.at);
        return stopRun(g, n.text);
    }
    int orders = 0, men = 0;
    for (size_t i = 0; i < g.before()->companies.size(); ++i) if (own(g, int(i))) orders += g.before()->companies[i].told.at >= 0, men += g.before()->companies[i].men;
    if (onTable_ != table(g) || onSize_ != g.now()->companies.size()) onTable_ = table(g), onSize_ = g.now()->companies.size(), onOrders_ = orders, onLosses_ = men, onNotes_ = std::min(onNotes_, notes_.size());        // somebody has joined, or it is another battle: count anew
    if (orders < onOrders_) return stopRun(g, "an order arrives");
    if (onLosses_ - men >= 10) return stopRun(g, "losses");      // not for every man in a fight that is going on
    onOrders_ = orders;
    if (const int dusk = g.now()->weather.dusk, t = int(g.minutes()) % 1440; t >= dusk && t - gone < dusk) return stopRun(g, "dusk");
    if (gone >= 60) stopRun(g, "an hour");
}
}  // namespace ui
