// Mud, frost and snow as the player meets them: the forecast beside the weeks under the clock, the key of the ground view (F5), and the line on an attack's slip that says what the ground means for it
// and what waiting would bring. What the numbers are is campaign/sky.cpp's to say.
#include "ui.hpp"
#include "campaign/campaign.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
using Outlook = Campaign::Outlook;

static const char* word(Going g) { static const char* const w[] = {"Firm ground", "Soft ground", "Deep mud", "Frozen ground", "Deep snow"}; return w[int(g)]; }
static uint32_t colour(Going g) { static const uint32_t c[] = {rgb(0x99a866), rgb(0xd6ab5c), rgb(0x704526), rgb(0x789ec2), rgb(0xf0f3f8)}; return c[int(g)]; }        // as shaders/terrain.frag lays them on
static std::string part(int pace, const char* whose) {
    if (pace >= 90) return "at full pace";
    if (pace < 15) return "hardly at all";
    return std::string("at ") + (pace >= 72 ? "three quarters" : pace >= 58 ? "two thirds" : pace >= 42 ? "half" : pace >= 28 ? "a third" : "a quarter") + (pace >= 42 && pace < 58 ? " " : " of ") + whose + " pace";
}
static std::string about(int day) { const auto d = calendar::dateOf(day); return (d.day <= 10 ? "early " : d.day <= 20 ? "mid-" : "late ") + std::string(calendar::monthName(d.month)); }

// ---- The forecast ------------------------------------------------------------------------------------------------------
static void picture(Paint& p, float x, float y, Outlook::Sky k) {
    const float s = p.s;
    if (k == Outlook::Clear) {
        p.t.disc(x, y, 4.2f * s, kInk, 0);
        for (int i = 0; i < 8; ++i) { const float a = float(i) * 0.785398f, c = std::cos(a), n = std::sin(a); p.t.line(x + 6 * s * c, y + 6 * s * n, x + 8.4f * s * c, y + 8.4f * s * n, 1.3f * s, kInk); }
        return;
    }
    p.t.disc(x - 3.8f * s, y - 1 * s, 3.4f * s, kInk, 0), p.t.disc(x + 1 * s, y - 3 * s, 4.4f * s, kInk, 0), p.t.disc(x + 5 * s, y - 0.4f * s, 2.8f * s, kInk, 0), p.t.box(x - 4 * s, y - 2 * s, x + 5 * s, y + 2.3f * s, kInk);
    if (k == Outlook::Rain) for (int i = -1; i < 2; ++i) p.t.line(x + float(i) * 4 * s + s, y + 4 * s, x + float(i) * 4 * s - 0.6f * s, y + 8 * s, 1.4f * s, kInk);
    if (k == Outlook::Snow) for (int i = -1; i < 2; ++i) p.t.disc(x + float(i) * 4.4f * s, y + (i ? 5.4f : 7.4f) * s, 1.3f * s, kInk, 0);
}
void Ui::skyTicket(Paint& p, app::Game& g) {
    if (!papers_ || !g.front || !begun_ || modal() || !g.war || !g.war->season || run_.on) return;
    const Campaign& c = *g.war;
    Rect r = skyStrip(p);                                       // over the diary; where papers wait, they lie at its right
    const float s = p.s, w = r.x1 - r.x0 - (g.papers.empty() ? 0 : 92 * s), x = r.x0, y = r.y0;
    r.x1 = x + w;
    // For the country he looks at: the land nearest to the middle of the picture.
    const int at = c.ground->cellAt(p.v.camera.x, p.v.camera.y);
    int cell = -1;
    if (at >= 0) for (int r = 0; r < 12 && cell < 0; ++r) for (int b = -r; b <= r && cell < 0; ++b) for (int a = -r; a <= r && cell < 0; ++a) if (std::max(std::abs(a), std::abs(b)) == r) if (const int qx = c.ground->x(at) + a, qy = c.ground->y(at) + b; qx >= 0 && qy >= 0 && qx < c.ground->w && qy < c.ground->h && c.ground->land[size_t(qy * c.ground->w + qx)]) cell = qy * c.ground->w + qx;
    if (cell < 0) return;
    const int key = c.ground->y(cell) / 4 * 4096 + c.ground->x(cell) / 4;
    if (skyFor_[0] != c.heaven() || skyFor_[1] != g.wars || skyFor_[2] != key) {
        skyFor_[0] = c.heaven(), skyFor_[1] = g.wars, skyFor_[2] = key;
        for (int d = 0; d < 4; ++d) sky_[d] = c.outlook(cell, d);
        const City* town = c.landmark(cell);
        skyAt_ = town ? "near " + english(town->name) : "here";
    }
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 6 * s, s, 47);
    hots_.push_back({r, [&g] { g.press.push_back(SDLK_F5); }, {}, "sky"});
    const Going now = c.going(sky_[0].soil);
    const bool narrow = !g.papers.empty();
    std::string ground = word(now);
    if (narrow) ground = ground.substr(0, ground.find(" ground"));
    const float first = narrow ? 74 * s : 104 * s;
    p.t.box(x + 10 * s, y + 16 * s, x + 20 * s, y + 26 * s, colour(now)), p.t.frame(x + 10 * s, y + 16 * s, x + 20 * s, y + 26 * s, std::max(1.0f, s), alpha(kInk, 0.5f));
    p.sign(x + 25 * s, y + 26 * s, ground, 13, kInk);
    if (!sky_[1].known) p.sign(x + first + 8 * s, y + 26 * s, "No forecast", 12.5f, kFaint);
    const int days = narrow ? 2 : 3;
    for (int d = 1; d <= days && sky_[1].known; ++d) {
        const Outlook& o = sky_[d];
        const float one = (w - first - 4 * s) / float(days), a = x + first + one * float(d - 1), faint = d == 1 ? 1.0f : d == 2 ? 0.8f : 0.6f;
        static const char* const names[] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
        const int week = ((c.hour / 24 + d) % 7 + 7 + 2) % 7;      // 1 January 1936 was a Wednesday
        picture(p, a + 12 * s, y + 20 * s, o.sky);
        p.sign(a + 26 * s, y + 15 * s, names[week], 10.5f, kFaint), p.sign(a + 26 * s, y + 30 * s, say("%d\u00b0", o.soil.noon), 13, alpha(kInk, faint));
        p.t.box(a + 2 * s, y + 35 * s, a + one - 8 * s, y + 38 * s, colour(c.going(o.soil)));
    }
    if (over(r)) {
        std::string t = std::string(word(now)) + " " + skyAt_;
        if (now == Going::Snow || now == Going::Frozen) { if (sky_[0].soil.snow) t += say(", %d cm of snow", sky_[0].soil.snow); if (sky_[0].soil.ice >= 5) t += c.bears(cell, 12, false) ? ", the ice carries tanks" : c.bears(cell, 5, false) ? ", the ice carries lorries" : ", the ice carries men"; }
        if (sky_[0].soil.night < 0) t += say(", %d\u00b0 at night", sky_[0].soil.night);
        if (sky_[1].grounded) t += ", and low cloud will keep aircraft on the ground tomorrow";
        hint_ = t + ". The forecast is right four times in five for tomorrow, every other time for the third day";
    }
}

// ---- The view -----------------------------------------------------------------------------------------------------------
void Ui::groundKey(Paint& p, app::Game& g) {
    if (!papers_ || !aloft_ || !g.groundShown || modal()) return;
    static const char* const w[] = {"Firm", "Soft", "Mud", "Frozen", "Snow"};
    const float s = p.s, one = 56 * s, x1 = p.v.w - 356 * s, x0 = x1 - 5 * one - 8 * s, y1 = p.v.h - (kHud + 12) * s, y0 = y1 - 24 * s;
    p.t.paper(x0, y0, x1, y1, kPaper, 5 * s, s, 48);
    hots_.push_back({{x0, y0, x1, y1}, {}, {}, "ground:key"});
    for (int k = 0; k < 5; ++k) {
        const float x = x0 + 8 * s + one * float(k), y = (y0 + y1) / 2;
        p.t.box(x, y - 5 * s, x + 11 * s, y + 5 * s, colour(Going(k))), p.t.frame(x, y - 5 * s, x + 11 * s, y + 5 * s, std::max(1.0f, s), alpha(kInk, 0.5f));
        if (k == int(Going::Mud)) for (int i = 0; i < 3; ++i) p.t.line(x + float(i * 4) * s, y + 5 * s, x + float(i * 4 + 3) * s, y - 5 * s, 0.9f * s, alpha(kNight, 0.7f));
        p.sign(x + 15 * s, y + 4.5f * s, w[k], 12.5f, kInk);
    }
}

// ---- An attack ------------------------------------------------------------------------------------------------------------
// What the ground does to those who go, where they stand and where they are to go, and when that usually changes.
Ui::GroundWords Ui::groundWords(const app::Game& g, const std::vector<int>& who, int goal, int days) const {
    GroundWords out;
    const Campaign& c = *g.war;
    if (!c.season || who.empty()) return out;
    // The slowest kind of column that is more than one division in five of them.
    const Unit *foot = nullptr, *wheels = nullptr;
    int motor = 0, sum[2] = {}, n[2] = {};
    std::vector<int> cells;
    for (int i : who) {
        const Unit& u = c.units[size_t(i)];
        const bool m = c.types[size_t(u.type)].motorised;
        (m ? wheels : foot) = &u, motor += m, ++n[m], sum[m] += goal >= 0 ? std::min(c.pace(u, u.cell), c.pace(u, goal)) : c.pace(u, u.cell), cells.push_back(u.cell);
    }
    const int pf = n[0] ? sum[0] / n[0] : 100, pw = n[1] ? sum[1] / n[1] : 100;
    const Unit* slow = motor * 5 >= int(who.size()) && pw <= pf ? wheels : foot ? foot : wheels;
    const int at = goal >= 0 && c.pace(*slow, goal) < c.pace(*slow, slow->cell) ? goal : slow->cell, pace = slow == wheels ? pw : pf, today = c.heaven();
    const Going now = c.going(c.soil(at));
    std::string text = word(now);
    if (pace < 90 || (foot && wheels && std::min(pf, pw) < 90)) {
        if (foot && wheels && std::abs(pf - pw) > 12) text += ": infantry marches " + part(pf, "its") + ", lorries " + part(pw, "their");
        else text += std::string(slow == wheels ? ": lorries get on " : ": they march ") + part(pace, "their");
    }
    const int better = pace < 75 ? c.ready(at, *slow, std::min(95, std::max(75, pace + 20)), 150) : 0;
    if (pace < 75) out.more = better > 5 ? (now == Going::Mud ? "Firmer ground is usual from " : "Better roads are usual from ") + about(today + better) : better < 0 ? "No better ground can be expected for months" : "Better ground is expected within days";
    else if (const int worse = c.spoilt(at, *slow, 65, std::max(45, days + 21)); worse >= 0) out.more = (worse <= 3 ? "Bad ground is forecast within days" : (c.going(c.ahead(at, worse + 3)) == Going::Snow ? "Snow usually slows every march from " : "Mud usually slows every march from ") + about(today + worse)), text += worse <= days ? ", but not for long enough" : "";
    out.bad = pace < 60;
    // A river or a lake that carries is worth a word: nobody needs a bridge.
    if (c.soil(at).ice >= 10) text += c.bears(at, 12, false) ? "; the ice carries tanks" : c.bears(at, 5, false) ? "; the ice carries lorries" : "; the ice carries men and carts";
    // Men who are not dressed for the nights there: that costs more than the enemy does.
    const int night = c.soil(at).night, coat = c.kit(g.nation).coat;
    if (night < coat) text += say("; at %d\u00b0 by night many will suffer frostbite", night), out.bad |= night < coat - 5;
    if (pace >= 90 && out.more.empty() && c.soil(at).ice < 10 && night >= coat) return {};       // nothing to say
    out.text = text;
    return out;
}
}  // namespace ui
