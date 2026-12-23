// The first quarter of an hour: an adjutant's slips, one sentence each. What is meant has a pencil ring; the next slip comes
// when it has been done, not when it has been read. Offered once, left at any time, begun again from the settings.
#include "ui.hpp"
#include "scenario/mokra.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>

namespace ui {
using namespace sim;
using K = app::Keys;

static std::string named(const app::Game& g, int does) {
    const char* n = SDL_GetKeyName(g.keys.now[does]);
    return n && *n ? n : "(no key)";
}

void Ui::teach(app::Game& g, int step) {
    step_ = step, stepAt_ = time_, seenX_ = lookX_, seenY_ = lookY_, seenDist_ = lookDist_, seenMinute_ = g.minutes(), seenApproved_ = approved_, seenOn_ = ran_;
    if (step >= 0) sound::play(sound::Cue::Paper);
    if (step < 0 || step >= kSteps) step_ = -1, taught_ = true, writeSettings(g);
}

// Whether what the slip asks for has been done.
bool Ui::learnt(const app::Game& g) const {
    const bool field = g.now() && !aloft_ && lookDist_ < 20000;
    auto told = [&] { for (size_t i = 0; g.now() && i < g.now()->companies.size(); ++i) if (own(g, int(i)) && g.now()->companies[i].held) return true; return false; };
    switch (step_) {
    case 1: return std::hypot(lookX_ - seenX_, lookY_ - seenY_) > 0.12 * lookDist_;
    case 2: return field;
    case 3: return field && openBattalion(g) >= 0;
    case 4: return told();
    case 5: return approved_ > seenApproved_;
    case 6: return !g.paused && g.minutes() > seenMinute_ + 3;
    case 7: return ran_ > seenOn_;
    case 8: return aloft_ && openHq(g) >= 0;
    default: return false;
    }
}

void Ui::lessonSlip(Paint& p, app::Game& g) {
    if (!taught_ && step_ < 0 && g.front && begun_ && g.war && idOf(*g.war, g.nation) == "DE" && g.war->since() >= 4 && g.war->since() < 12 && !decided_.empty() && !modal()) teach(g, 0);         // the war has been ordered: now is the time
    if (step_ == 0 && g.war && (g.war->since() >= 12 || lead_.stage != Leading::Quiet)) step_ = -1;      // the armies have moved: the question is out of date, and may be asked in another war
    if (step_ < 0 || modal()) return;
    if (step_ > 0 && time_ - stepAt_ > 0.8 && learnt(g)) teach(g, step_ + 1);
    if (step_ < 0) return;
    std::string say_, ring;
    switch (step_) {
    case 0: say_ = std::string(g.war->waits ? "It is war at 04:45, and your armies wait for your orders." : "The armies move at 04:45.") + " Shall I show you round the table while there is time?"; break;
    case 1: say_ = "Hold the right button and draw the map along, or use " + named(g, K::Forward) + " " + named(g, K::Left) + " " + named(g, K::Backward) + " " + named(g, K::Right) + "."; break;
    case 2: say_ = "Now down to one division. Put the pointer on the blue ring and turn the wheel until you see its companies."; break;
    case 3: say_ = "4th Panzer Division, battalion by battalion. Click one, here or on the map."; ring = "row:II./Panzer_36"; break;
    case 4: say_ = "Its companies are chosen. Click with the right button where they are to go."; break;
    case 5: say_ = "And this is what its staff has planned for it. Move the hour with + or -, then sign."; ring = drafts_.empty() ? "field:*+" : "button:Approve"; break;
    case 6: say_ = named(g, K::Pause) + " lets the clock run. 1 to 4 set its pace; the closer you look, the slower it goes."; ring = "clock"; break;
    case 7: say_ = named(g, K::Next) + " runs on to the next event. " + named(g, K::There) + " takes you there, " + named(g, K::Back) + " back again."; break;
    case 8: say_ = "Turn the wheel back until you see the armies, and click one. Its orders are written like those of a battalion."; ring = "army:10th_Army"; break;
    default: say_ = "That is all there is to it. The rest is your war."; break;
    }
    const float s = p.s, w = 400 * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = 104 * s + under_;
    const auto lines = p.wrap(say_, 14, w - 32 * s);
    const bool ask = step_ == 0, last = step_ == kSteps - 1;
    const float h = (22 + float(lines.size()) * 18 + 32) * s;
    if (!ring.empty()) for (auto& q : hots_) {                  // round what is meant
        std::string n = q.name;
        for (char& c : n) if (c == ' ') c = '_';
        if (ring == "field:*+" ? !(q.click && n.starts_with("field:") && n.ends_with("+")) : n != ring) continue;
        const float cx = (q.r.x0 + q.r.x1) / 2, cy = (q.r.y0 + q.r.y1) / 2, rx = (q.r.x1 - q.r.x0) / 2 + 9 * s, ry = (q.r.y1 - q.r.y0) / 2 + 8 * s, done = pencilled("ring:" + ring) * 6.7f;
        for (float a = 0; a < done; a += 0.22f) {               // not quite closed on itself, as a hand does it
            const float b = std::min(done, a + 0.22f), k0 = 1 + 0.045f * a / 6.7f, k1 = 1 + 0.045f * b / 6.7f;
            p.t.line(cx + rx * k0 * std::cos(a - 2.2f), cy + ry * k0 * std::sin(a - 2.2f), cx + rx * k1 * std::cos(b - 2.2f), cy + ry * k1 * std::sin(b - 2.2f), 2.4f * s, 2.4f * s, {kBlue, 0, 0, 0, true}, a * 20);
        }
        break;
    }
    if (step_ == 2) {                                           // Mokra on the map
        double mx = 0, my = 0;
        map::project(18.905, 50.975, mx, my);
        const double r = std::max(9000.0, 26 * s * p.metresPerPixel());
        p.drawn = pencilled("ring:mokra"), p.stroke(p.ring({mx, my}, r, r), 2.6f * s, 2.6f * s, {kBlue, kHalo, 1.5f * s, 0, true}), p.drawn = 1;
    }
    const Laid laid = lay(p, 40 + step_);
    p.t.paper(x0, y0, x0 + w, y0 + h, kPaper, 12 * s, s, 40);
    p.t.box(x0, y0, x0 + 4 * s, y0 + h, kBlue);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    float y = y0 + 24 * s;
    for (auto& q : lines) p.type(x0 + 18 * s, y, q, 14), y += 18 * s;
    const float by = y0 + h - 30 * s;
    if (ask) {
        button(p, {x0 + 18 * s, by, x0 + 128 * s, by + 22 * s}, "Show me", 0, false, [this, &g] { teach(g, 1); }, kBlue, "lesson:yes");
        button(p, {x0 + w - 142 * s, by, x0 + w - 14 * s, by + 22 * s}, "I know my way", 0, false, [this, &g] { teach(g, -1); }, kInk, "lesson:no");
    } else {
        for (int i = 1; i < kSteps - 1; ++i) p.t.disc(x0 + (22 + float(i - 1) * 11) * s, by + 11 * s, 3 * s, i <= step_ ? kBlue : alpha(kFaint, 0.35f), 0);
        if (!last) button(p, {x0 + w - 152 * s, by, x0 + w - 88 * s, by + 22 * s}, "Go on", 0, false, [this, &g] { teach(g, step_ + 1); }, kInk, "lesson:next");
        button(p, {x0 + w - 82 * s, by, x0 + w - 14 * s, by + 22 * s}, last ? "Good" : "Leave it", 0, false, [this, &g] { teach(g, -1); }, last ? kBlue : kInk, "lesson:no");
    }
}
}  // namespace ui
