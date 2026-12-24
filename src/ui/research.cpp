// "Research": what our laboratories and works develop, field by field, and how the army is to fight. What his teams are at lies on top; below it what can be begun, with one sentence and the time it
// takes; beside it the one he looks at: what it can do beside what we have and what the others are known to have, who works on it, what it needs and what comes after it. The rules are
// src/research (docs/research.md); nothing is reckoned here. Never on these pages: what was built by prisoners who died of it, and what doctors did to people in camps; the record tells of that.
#include "ui.hpp"
#include "research/research.hpp"
#include "sound/cue.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace research;
using When = research::Span;                     // the table has others of these names
using Job = research::Run;
using Manner = research::Way;
namespace {
const char* const kTab[] = {"Overview", "Tanks", "Guns", "Aircraft", "Ships", "Radio", "Home", "Doctrine", "Abroad"};
const char* const kTabId[] = {"overview", "tanks", "guns", "aircraft", "ships", "radio", "home", "doctrine", "abroad"};
const char* const kFieldName[] = {"Tanks and vehicles", "Guns and infantry weapons", "Aircraft", "Ships and submarines", "Radio, radar and codes", "Medicine, engineering, industry"};
const char* const kArmName[] = {"Armour", "Artillery", "Defence", "Orders", "Fighters", "Bombers", "At sea"};
const char* const kStageName[] = {"drawing board", "prototype", "trials", "production line"};
constexpr uint32_t kDraft = rgb(0x2f5a86);      // the drawing office's blue
std::string month(int day, bool year = true) { const auto d = calendar::dateOf(day); return std::string(calendar::monthName(d.month)) + (year ? " " + std::to_string(d.year) : ""); }
// "in May 1941", "between May and September 1941"
std::string span(When s) {
    const auto a = calendar::dateOf(s.first), b = calendar::dateOf(s.last);
    if (a.year == b.year && a.month == b.month) return "in " + month(s.first);
    return "between " + month(s.first, a.year != b.year) + " and " + month(s.last);
}
std::string brief(When s) {
    const auto a = calendar::dateOf(s.first), b = calendar::dateOf(s.last);
    auto short_ = [](int m) { return std::string(calendar::monthName(m)).substr(0, 3); };
    return short_(a.month) + (a.year != b.year ? " " + std::to_string(a.year) : "") + (a.year == b.year && a.month == b.month ? "" : " to " + short_(b.month)) + " " + std::to_string(b.year);
}
std::string time(int days) { const int w = (days + 3) / 7; return w <= 1 ? "a week" : w < 9 ? say("%d weeks", w) : say("%d months", std::max(2, (days + 15) / 30)); }
std::string far(int metres) { return metres <= 0 ? "" : thousands(std::max(50, metres / 50 * 50)) + " m"; }
std::string lower(std::string s) { if (s.size() > 1 && !(s[1] >= 'A' && s[1] <= 'Z')) s[0] = char(std::tolower(static_cast<unsigned char>(s[0]))); return s; }
std::string upper(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
std::string a(const std::string& w) { return (std::string("AEIOUaeiou").find(w[0]) != std::string::npos ? "an " : "a ") + w; }

// The strongest of the others in one thing, as far as we have heard of it.
struct Theirs { int country = -1, programme = -1, value = 0; };
Theirs theirs(const Research& r, int c, Research::Key k, int field) {
    Theirs t;
    for (int o = 0; o < int(r.data->countries.size()); ++o) if (o != c && !r.friends(c, o)) if (const int p = r.best(o, k, field, true); p >= 0) if (const int v = Research::does(r.facts(o, p), k); v > t.value) t = {o, p, v};
    return t;
}
std::string whose(const Research& r, const Theirs& t) { return people(r.data->countries[size_t(t.country)].name) + " " + r.title(t.country, t.programme); }
int best(const Research& r, int c, Research::Key k, int field, int but) {       // of what we have, without the one that is looked at
    int most = 0;
    for (auto& h : r.haves(c)) if (h.programme != but && (field < 0 || r.data->programmes[size_t(h.programme)].field == field)) most = std::max(most, Research::does(r.facts(c, h.programme), k));
    return most;
}
const Facts* gun(const Research& r, int c, int but) {           // our best against armour
    const Facts* b = nullptr;
    for (auto& h : r.haves(c)) if (h.programme != but) if (const Facts& f = r.facts(c, h.programme); f.pierce[1] > (b ? b->pierce[1] : 0)) b = &f;
    return b;
}
// What it can do, in sentences one can picture: out of its numbers, beside ours of today and the best that is known of the others.
std::vector<std::string> does(const Research& r, int c, int p) {
    const Programme& P = r.data->programmes[size_t(p)];
    const Facts& f = r.facts(c, p);
    std::vector<std::string> out;
    if (f.pierce[0]) {
        const Theirs t = theirs(r, c, Research::Front, Tanks);
        const Facts* now = gun(r, c, p);
        if (t.value > 0) {
            const int m = Research::metres(f.pierce, t.value), w = now ? Research::metres(now->pierce, t.value) : 0;
            out.push_back((m ? "Goes through the front of the " + whose(r, t) + (m >= 2000 ? " at 2 km" : " at " + far(m)) : "Does not go through the front of the " + whose(r, t) + ", not even at 100 m") +
                (now ? w >= 2000 ? ", as our best gun does today." : w ? "; our best gun of today at " + far(w) + "." : m ? "; no gun of ours does that today." : "." : "."));
            if (!m) out.push_back(say("Goes through %d mm of armour at 500 m", f.pierce[1]) + (now ? say(", our best gun of today %d mm.", now->pierce[1]) : "."));
        } else out.push_back(say("Goes through %d mm of armour at 500 m", f.pierce[1]) + (now ? say(", our best gun of today %d mm.", now->pierce[1]) : "."));
    }
    if (f.close) out.push_back(say("One man stops a tank with %d mm of armour, from %d m.", f.close, f.from));
    if (f.front) {
        const Theirs t = theirs(r, c, Research::Pierces, -1);
        const int now = best(r, c, Research::Front, Tanks, p);
        std::string s = say("%d mm of armour in front", f.front) + (now ? say("; our best tank has %d. ", now) : ". ");
        if (t.value > 0) { const int m = Research::metres(r.facts(t.country, t.programme).pierce, f.front); s += "The " + whose(r, t) + (m ? " goes through it at " + (m >= 2000 ? std::string("2 km") : far(m)) + "." : " does not go through it."); }
        out.push_back(s);
    }
    if (f.speed) {
        const Theirs t = theirs(r, c, Research::Speed, Aircraft);
        const int now = best(r, c, Research::Speed, Aircraft, p);
        const bool fights = f.bombs == 0;
        out.push_back(say("Flies %d km/h", f.speed) + (now && fights ? say("; our fastest of today %d", now) : "") + (t.value ? ", the " + whose(r, t) + say(" %d.", t.value) : "."));
    }
    if (f.bombs) { const int now = best(r, c, Research::Bombs, Aircraft, p); out.push_back("Carries " + (f.bombs >= 1000 ? f.bombs % 1000 ? say("%.1f tonnes", f.bombs / 1000.0) : say("%d tonne%s", f.bombs / 1000, f.bombs < 2000 ? "" : "s") : say("%d kg", f.bombs)) + (f.reach ? " to a target " + thousands(f.reach) + " km away" : "") + (now ? say("; the best we have carries %.1f.", now / 1000.0) : ".")); }
    else if (f.reach > 500) { const int now = best(r, c, Research::Reach, Aircraft, p); out.push_back("Fights " + thousands(f.reach) + " km from its field" + (now ? "; those of today " + thousands(now) + "." : ".")); }
    if (f.range) out.push_back(say("Throws a shell %.1f km.", f.range / 10.0));
    if (f.sees && P.tells.empty()) out.push_back(say("Sees aircraft %d km away.", f.sees));
    if (!P.tells.empty()) out.push_back(P.tells);
    if (out.size() > 4) out.resize(4);
    return out;
}
std::string reason(const Research& r, int c, const Proposal& q) {
    const auto& d = *r.data;
    const std::string them = q.whose >= 0 ? people(d.countries[size_t(q.whose)].name) : "";
    const std::string what = q.whose >= 0 && q.by >= 0 ? r.title(q.whose, q.by) : "";
    switch (q.why) {
    case Proposal::Pierce: return them + say(" tanks carry %d mm of armour (", q.theirs) + what + say("). Our best gun goes through %d mm at 500 m.", q.ours);
    case Proposal::Armour: return "The " + them + " " + what + say(" goes through %d mm of armour at 500 m. Our best tank has %d.", q.theirs, q.ours);
    case Proposal::Speed: return "The " + them + " " + what + say(" flies %d km/h", q.theirs) + (q.ours ? say(". Our fastest aircraft makes %d.", q.ours) : ".");
    case Proposal::Boats: return upper(them) + " submarines can stay at sea for six weeks, and we live on what comes by ship.";
    case Proposal::Blind: return upper(them) + " bombers carry " + say("%.1f tonnes", q.theirs / 1000.0) + ". Today we hear them when they are over the coast.";
    case Proposal::Wounded: return "Most of those who die of wounds die on the way, or a week later of fever.";
    case Proposal::Orders: return d.programmes[size_t(q.programme)].id == "armyradio" ? "Our tanks are led by flags. Nobody sees them once the dust rises." : "The infantry is led by runners and wire, and both are gone after the first barrage.";
    default: return "The ministries mean to begin it in " + month(q.theirs) + ". A team can begin today.";
    }
    (void)c;
}
std::string faulty(const Programme& P, int faults) {            // "Of 200 sent to the front, 60 stood still ..."
    if (P.wrong.empty()) return "";
    const int of = P.wrong.find("200") != std::string::npos ? 200 : 100;
    std::string s = P.wrong;
    if (const size_t at = s.find("{}"); at != std::string::npos) s.replace(at, 2, std::to_string(std::max(2, of * faults * 2 / 3000)));
    return upper(s);
}
// A person of the drawing office, seen from the front.
void figure(Paint& p, float x, float y, float h, uint32_t c, bool there) {
    const float r = h * 0.20f;
    if (there) p.t.disc(x, y - h + r, r, c, 0), p.t.box(x - h * 0.24f, y - h * 0.54f, x + h * 0.24f, y, c);
    else p.t.disc(x, y - h + r, r, 0, alpha(c, 0.8f)), p.t.frame(x - h * 0.24f, y - h * 0.54f, x + h * 0.24f, y, std::max(1.0f, p.s), alpha(c, 0.8f));
}
}  // namespace

// ---- The frame ------------------------------------------------------------------------------------------------
int Ui::labFree(const app::Game& g) const {
    if (!g.war || !g.front || !g.war->lab || !g.war->science[g.nation]) return -1;
    const int c = g.war->science[g.nation] - 1;
    return std::max(0, g.war->lab.teams(c) - g.war->lab.busy(c));
}
void Ui::labOpen(app::Game& g, int programme) {
    if (!g.war || !g.front || !begun_ || (modal() && !lab_.open)) return;
    if (lab_.open) { lab_.open = false, sound::play(sound::Cue::Slide); return; }
    lab_.open = true, lab_.chosen = programme, g.paused = true, sound::play(sound::Cue::Paper);
    if (programme >= 0) lab_.tab = 1 + g.war->lab.data->programmes[size_t(programme)].field;
    g.report("research");
}
bool Ui::labKey(int k, app::Game&) {
    constexpr int n = int(std::size(kTab));
    if (k == SDLK_RIGHT || k == SDLK_TAB || k == SDLK_LEFT) { lab_.tab = (lab_.tab + (k == SDLK_LEFT ? n - 1 : 1)) % n, lab_.chosen = -1, sound::play(sound::Cue::Paper); return true; }
    if (k >= int(SDLK_1) && k < int(SDLK_1) + n) { lab_.tab = k - int(SDLK_1), lab_.chosen = -1, sound::play(sound::Cue::Paper); return true; }
    if (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_Y) { lab_.open = false, sound::play(sound::Cue::Slide); return true; }
    return k != SDLK_F11 && k != SDLK_SPACE;
}

void Ui::labSheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1180 * s, p.v.w - 24 * s), h = std::min(694 * s, p.v.h - 16 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 47);
    p.sheet({x0, y0, x0 + w, y0 + h}, 47);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    auto shut = [this] { lab_.open = false, sound::play(sound::Cue::Slide); };
    p.head(x, y0 + 46 * s, "Research", 32);
    p.sign(e, y0 + 42 * s, calendar::words(g.war->hour / 24), 14, kFaint, Right);
    const Rect away{e - 100 * s, y0 + h - 40 * s, e, y0 + h - 14 * s};
    if (!g.war->lab || !g.war->science[g.nation]) {
        p.t.box(x, y0 + 60 * s, e, y0 + 60 * s + l, alpha(kInk, 0.7f));
        p.sign(x, y0 + 96 * s, "This country buys its weapons abroad. It has no laboratories of its own.", 15);
        button(p, away, "Close", 0, false, shut, kInk, "lab:away");
        return;
    }
    const Research& r = g.war->lab;
    const int c = g.war->science[g.nation] - 1, teams = r.teams(c), busy = r.busy(c);
    // His teams, one figure each.
    float tx = x + p.headWidth("Research", 32) + 30 * s;
    for (int i = 0; i < teams; ++i) figure(p, tx, y0 + 46 * s, 23 * s, i < busy ? kInk : kTicket, i < busy), tx += 17 * s;
    p.sign(tx + 2 * s, y0 + 42 * s, busy >= teams ? say("All %d teams are at work", teams) : say("%d of %d teams free", teams - busy, teams), 14, busy < teams ? kTicket : kInk);

    // ---- What they are at ----
    const float top = y0 + 60 * s, deep = 112 * s;
    p.t.box(x, top, e, top + 2 * l, kInk);
    const int places = std::max(teams, 3);
    const float gap = 10 * s, cw = (e - x - gap * float(places - 1)) / float(places);
    std::vector<const Job*> his;
    for (auto& q : r.runs(c)) if (q.teams) his.push_back(&q);
    const bool wideCards = places <= 4;
    for (int i = 0; i < places; ++i) {
        const Rect k{x + float(i) * (cw + gap), top + 10 * s, x + float(i) * (cw + gap) + cw, top + 10 * s + deep};
        if (i >= int(his.size())) {
            // An empty place: whoever has no work.
            const float d = 7 * s;
            for (float q = k.x0; q < k.x1; q += 2 * d) p.t.box(q, k.y0, std::min(q + d, k.x1), k.y0 + l, alpha(kTicket, 0.6f)), p.t.box(q, k.y1 - l, std::min(q + d, k.x1), k.y1, alpha(kTicket, 0.6f));
            for (float q = k.y0; q < k.y1; q += 2 * d) p.t.box(k.x0, q, k.x0 + l, std::min(q + d, k.y1), alpha(kTicket, 0.6f)), p.t.box(k.x1 - l, q, k.x1, std::min(q + d, k.y1), alpha(kTicket, 0.6f));
            const bool two = i >= busy;                         // the second team of one of the others has no card of its own
            if (two && i < teams) figure(p, (k.x0 + k.x1) / 2, k.y0 + 48 * s, 30 * s, kTicket, false), p.sign((k.x0 + k.x1) / 2, k.y0 + 72 * s, "A team without work", 13.5f, kTicket, Centre), p.sign((k.x0 + k.x1) / 2, k.y0 + 89 * s, "Choose a programme below", 12, kFaint, Centre);
            else p.sign((k.x0 + k.x1) / 2, k.y0 + 62 * s, i < teams ? "Both teams work on one programme" : "", 12, kFaint, Centre);
            continue;
        }
        const Job& q = *his[size_t(i)];
        const Programme& P = r.data->programmes[size_t(q.programme)];
        const bool on = lab_.chosen == q.programme;
        p.t.box(k.x0, k.y0, k.x1, k.y1, over(k) || on ? alpha(kInk, 0.10f) : alpha(kInk, 0.05f)), p.t.frame(k.x0, k.y0, k.x1, k.y1, l, alpha(kInk, 0.35f));
        hots_.push_back({k, [this, f = int(P.field), at = q.programme] { lab_.tab = 1 + f, lab_.chosen = at, sound::play(sound::Cue::Paper); }, {}, "lab:run:" + P.id});
        const float sk = wideCards ? 74 * s : 0;
        if (wideCards) sketch(p, {k.x1 - sk - 8 * s, k.y0 + 26 * s, k.x1 - 8 * s, k.y0 + 66 * s}, P.sketch, alpha(kDraft, 0.8f), false);
        p.sign(k.x0 + 10 * s, k.y0 + 19 * s, fits(p, P.name, 14.5f, k.x1 - k.x0 - 20 * s), 14.5f);
        const When when = r.span(c, q.programme);
        float ty = k.y0 + 35 * s;
        for (auto& t : p.lines("Ready " + span(when), 12, k.x1 - k.x0 - sk - 22 * s)) if (ty < k.y0 + 66 * s) p.sign(k.x0 + 10 * s, ty, t, 12, kFaint), ty += 14 * s;
        // The bar of its four stages.
        const Rect bar{k.x0 + 10 * s, k.y0 + 68 * s, k.x1 - 10 * s, k.y0 + 75 * s};
        labBar(p, bar, r, q);
        // The pace, one team more or fewer.
        const char* const paces[] = {"Careful", "Steady", "Hurry"};
        const float by0 = k.y0 + 84 * s, by1 = k.y0 + 104 * s, room = k.x1 - k.x0 - 20 * s - 50 * s, pw = room / 3;
        for (int j = 0; j < 3; ++j) {
            const Rect b{k.x0 + 10 * s + float(j) * pw, by0, k.x0 + 10 * s + float(j + 1) * pw - 3 * s, by1};
            const bool now = int(q.pace) == j;
            if (now) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, 0.75f)); else if (over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, 0.14f));
            p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(kInk, 0.4f));
            p.sign((b.x0 + b.x1) / 2, b.y1 - 6 * s, fits(p, paces[j], 11.5f, b.x1 - b.x0 - 4 * s), 11.5f, now ? kPaper : kInk, Centre);
            if (over(b)) hint_ = j == 0 ? "With care: a quarter longer, half the risk" : j == 1 ? "At the usual pace" : "In a hurry: a quarter shorter. If the trials fail, it goes to the troops all the same";
            hots_.push_back({b, [this, &g, at = q.programme, j] { g.war->develop([&](Research& n) { n.pace(at, Pace(j)); }), sound::play(sound::Cue::Pencil), g.report(say("research: pace %d", j)); }, {}, say("lab:pace:%d:", j) + P.id});
        }
        nib(p, {k.x1 - 56 * s, by0, k.x1 - 35 * s, by1}, 2, [this, &g, at = q.programme] { g.war->develop([&](Research& n) { n.team(at, -1); }), sound::play(sound::Cue::Pencil), g.report("research: a team fewer"); }, "lab:less:" + P.id, q.teams > 1 ? "Take one of the two teams away" : q.plan ? "Take the team away: the ministries go on alone" : "Stop it");
        nib(p, {k.x1 - 31 * s, by0, k.x1 - 10 * s, by1}, 3, q.teams < 2 && busy < teams ? std::function<void()>([this, &g, at = q.programme] { g.war->develop([&](Research& n) { n.team(at, 1); }), sound::play(sound::Cue::Stamp), g.report("research: a second team"); }) : nullptr, "lab:more:" + P.id, "A second team: it has to read in for three weeks");
    }

    // ---- The fields ----
    const float ty0 = top + 10 * s + deep + 12 * s;
    tx = x;
    for (int i = 0; i < int(std::size(kTab)); ++i) {
        const float tw = p.t.width(kTab[i], {15.5f * s, 0, 0, 0.012f, Text::Sign}) + 24 * s;
        const Rect b{tx, ty0, tx + tw, ty0 + 28 * s};
        const bool here = lab_.tab == i;
        if (here) p.t.box(b.x0, b.y0, b.x1, b.y1, kInk); else if (over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, 0.1f));
        p.sign(tx + 12 * s, ty0 + 19.5f * s, kTab[i], 15.5f, here ? kPaper : kInk);
        hots_.push_back({b, [this, i] { lab_.tab = i, lab_.chosen = -1, sound::play(sound::Cue::Paper); }, {}, std::string("lab:") + kTabId[i]});
        tx += tw + 3 * s;
    }
    p.t.box(x, ty0 + 28 * s, e, ty0 + 28 * s + 2 * l, kInk);
    const Rect body{x, ty0 + 40 * s, e, y0 + h - 50 * s};
    if (lab_.tab == 0) labOverview(p, g, body);
    else if (lab_.tab <= kFields) labField(p, g, body, lab_.tab - 1);
    else if (lab_.tab == kFields + 1) labDoctrine(p, g, body);
    else labAbroad(p, g, body);

    // What the others pay for it.
    const int plans = int(std::count_if(r.runs(c).begin(), r.runs(c).end(), [](auto& q) { return q.plan && !q.teams; })), slow = r.slower(c);
    const std::string foot = say("The ministries run %d programmes of their own. ", plans) + (slow >= 1000 ? "Your teams are taken from the same people: each of them makes the others slower." : "With your teams taken out of them, a year's work takes them " + time(std::max(7, 365 * 1000 / slow - 365)) + " longer.");
    p.sign(x, y0 + h - 23 * s, fits(p, foot, 12.5f, e - x - 330 * s), 12.5f, kFaint);
    if (r.touched()) button(p, {e - 310 * s, y0 + h - 40 * s, e - 112 * s, y0 + h - 14 * s}, "Leave it to the ministries", 0, false, [this, &g] { g.war->develop([](Research& n) { n.handBack(); }), sound::play(sound::Cue::Slide), g.report("research: left to the ministries"); }, alpha(kInk, 0.8f), "lab:back");
    button(p, away, "Close", 0, false, shut, kInk, "lab:away");
}

// How far it is, in its four stages.
void Ui::labBar(Paint& p, Rect b, const Research& r, const Job& q) {
    const float l = std::max(1.0f, p.s), share = float(std::min<int64_t>(1000, q.need > 0 ? q.work * 1000 / q.need : 0)) / 1000, w = b.x1 - b.x0;
    p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, 0.13f));
    p.t.box(b.x0, b.y0, b.x0 + w * share, b.y1, q.asks ? kRed : q.teams ? kBlue : alpha(kInk, 0.55f));
    for (int i = 0; i < kStages - 1; ++i) { const float x = b.x0 + w * float(kStage[i]) / 1000; p.t.box(x, b.y0 - 2 * p.s, x + l, b.y1 + 2 * p.s, alpha(kInk, i == 2 ? 0.9f : 0.5f)); }
    if (over({b.x0, b.y0 - 4 * p.s, b.x1, b.y1 + 4 * p.s})) hint_ = std::string("On the ") + kStageName[r.stage(q)];
    if (r.stage(q) == 1 || r.stage(q) == 2) if (over({b.x0, b.y0 - 4 * p.s, b.x1, b.y1 + 4 * p.s})) hint_ = r.stage(q) == 1 ? "The prototype is being built" : q.passed ? "Through its trials" : "In its trials";
}

// ---- The first page: what his staff would begin, and what comes by itself ------------------------------------------
void Ui::labOverview(Paint& p, app::Game& g, Rect b) {
    const Research& r = g.war->lab;
    const int c = g.war->science[g.nation] - 1;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(b.x0 + (b.x1 - b.x0) * 0.655f);
    p.title(b.x0, b.y0 + 14 * s, "Your staff proposes", 21);
    const auto all = r.proposals();
    const float gap = 12 * s, cw = (mid - 18 * s - b.x0 - 2 * gap) / 3, cy = b.y0 + 26 * s, ch = b.y1 - cy - 2 * s;
    if (all.empty()) p.sign(b.x0, cy + 20 * s, "Nothing presses. Look into the fields for yourself.", 14, kFaint);
    for (size_t i = 0; i < all.size(); ++i) {
        const Proposal& q = all[i];
        const Programme& P = r.data->programmes[size_t(q.programme)];
        const Rect k{b.x0 + float(i) * (cw + gap), cy, b.x0 + float(i) * (cw + gap) + cw, cy + ch};
        p.t.box(k.x0, k.y0, k.x1, k.y1, alpha(kInk, over(k) ? 0.09f : 0.045f)), p.t.frame(k.x0, k.y0, k.x1, k.y1, l, alpha(kInk, 0.3f));
        hots_.push_back({k, [this, f = int(P.field), at = q.programme] { lab_.tab = 1 + f, lab_.chosen = at, sound::play(sound::Cue::Paper); }, {}, "lab:see:" + P.id});
        sketch(p, {k.x0 + 8 * s, k.y0 + 8 * s, k.x1 - 8 * s, k.y0 + 96 * s}, P.sketch, kDraft, true);
        float y = k.y0 + 116 * s;
        for (auto& t : p.lines(P.name, 15.5f, cw - 22 * s)) p.sign(k.x0 + 11 * s, y, t, 15.5f), y += 18 * s;
        y += 2 * s;
        for (auto& t : p.lines(reason(r, c, q), 12.5f, cw - 22 * s)) p.sign(k.x0 + 11 * s, y, t, 12.5f), y += 15 * s;
        y += 5 * s;
        for (auto& t : p.lines("Ready " + span(r.span(c, q.programme)) + ".", 12.5f, cw - 22 * s)) if (y < k.y1 - 46 * s) p.sign(k.x0 + 11 * s, y, t, 12.5f, kBlue), y += 15 * s;
        const Rect go{k.x0 + 11 * s, k.y1 - 39 * s, k.x1 - 11 * s, k.y1 - 9 * s};
        if (r.can(c, q.programme) == Can::Begin) ticket(p, go, "Begin", s, [this, &g, at = q.programme] { labBegin(g, at); }, "lab:begin:" + P.id);
        else p.sign((go.x0 + go.x1) / 2, go.y1 - 9 * s, "All teams are at work", 12.5f, kFaint, Centre);
    }
    // What the ministries bring by themselves.
    p.t.box(mid - 4 * s, b.y0, mid - 4 * s + l, b.y1, alpha(kInk, 0.25f));
    const float x = mid + 12 * s;
    p.title(x, b.y0 + 14 * s, "Coming by itself", 21);
    struct Coming { int day; const Job* run; int programme; When when; };
    std::vector<Coming> next;
    for (auto& q : r.runs(c)) if (!q.teams) { const When w = r.span(c, q.programme); next.push_back({(w.first + w.last) / 2, &q, q.programme, w}); }
    std::stable_sort(next.begin(), next.end(), [](auto& a_, auto& b_) { return a_.day < b_.day; });
    float y = b.y0 + 24 * s;
    const bool de = r.data->countries[size_t(c)].id == "DE";
    const float end = b.y1 - (de ? 62 : 4) * s;
    for (auto& q : next) {
        if (y + 31 * s > end) break;
        const Programme& P = r.data->programmes[size_t(q.programme)];
        const Rect row{x - 6 * s, y, b.x1, y + 30 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.08f));
        p.sign(x, y + 13 * s, fits(p, r.title(c, q.programme), 13, b.x1 - x - 96 * s), 13), p.sign(b.x1 - 4 * s, y + 13 * s, brief(q.when), 11.5f, kFaint, Right);
        p.sign(x, y + 25 * s, fits(p, P.name, 11, b.x1 - x - 100 * s), 11, kFaint);
        labBar(p, {b.x1 - 90 * s, y + 20 * s, b.x1 - 4 * s, y + 25 * s}, r, *q.run);
        hots_.push_back({row, [this, f = int(P.field), at = q.programme] { lab_.tab = 1 + f, lab_.chosen = at, sound::play(sound::Cue::Paper); }, {}, "lab:plan:" + P.id});
        y += 31 * s;
    }
    if (de) {                                                   // where it belongs: not a choice, and not left out
        float ty = b.y1 - 48 * s;
        p.t.box(x, ty - 11 * s, b.x1, ty - 11 * s + l, alpha(kRule, 0.9f));
        for (auto& t : p.lines("Not here, now or later: the rockets, built underground by prisoners who died of it, and what doctors did to people in the camps. That was murder. The record tells of it.", 11.5f, b.x1 - x - 92 * s)) p.sign(x, ty + 2 * s, t, 11.5f, kInk), ty += 13 * s;
        if (booksOf(g)) button(p, {b.x1 - 84 * s, b.y1 - 44 * s, b.x1, b.y1 - 20 * s}, "The record", 0, false, [this, &g] { lab_.open = false, g.books = 3, sound::play(sound::Cue::Paper); }, kInk, "lab:record");
    }
}
void Ui::labBegin(app::Game& g, int programme) {
    bool ok = false;
    const Research& r = g.war->lab;
    const Job* q = r.run(r.led, programme);
    g.war->develop([&](Research& n) { ok = q ? n.team(programme, 1) : n.start(programme); });
    if (ok) sound::play(sound::Cue::Stamp), g.report("research begun: " + r.data->programmes[size_t(programme)].name);
}

// ---- A field: everything in it, in the order in which one thing leads to another ------------------------------------
void Ui::labField(Paint& p, app::Game& g, Rect b, int field) {
    const Research& r = g.war->lab;
    const auto& D = *r.data;
    const int c = g.war->science[g.nation] - 1, today = r.today();
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(b.x0 + (b.x1 - b.x0) * 0.525f);
    std::vector<int> in;
    for (int i = 0; i < int(D.programmes.size()); ++i) if (D.programmes[size_t(i)].field == field) in.push_back(i);
    if (lab_.chosen < 0 || D.programmes[size_t(lab_.chosen)].field != field) {       // the one that is proposed, else the first that can be begun
        lab_.chosen = -1;
        for (auto& q : r.proposals()) if (lab_.chosen < 0 && D.programmes[size_t(q.programme)].field == field) lab_.chosen = q.programme;
        for (int i : in) if (const Can k = r.can(c, i); lab_.chosen < 0 && (k == Can::Begin || k == Can::Teams) && D.programmes[size_t(i)].ripe <= today + 200) lab_.chosen = i;
        if (lab_.chosen < 0) lab_.chosen = in[0];
    }
    const float step = std::min(27 * s, (b.y1 - b.y0) / float(in.size())), size = std::min(14.0f, step / s * 0.53f);
    float y = b.y0;
    for (int i : in) {
        const Programme& P = D.programmes[size_t(i)];
        const Can k = r.can(c, i);
        const Job* q = r.run(c, i);
        const int planned = r.planned(c, i);
        int depth = 0;
        for (int n = i; !D.programmes[size_t(n)].needs.empty() && depth < 3; ++depth) { int up = -1; for (int m : D.programmes[size_t(n)].needs) if (D.programmes[size_t(m)].field == field) up = m; if (up < 0) break; n = up; }
        const Rect row{b.x0 - 6 * s, y, mid - 14 * s, y + step - 1.5f * s};
        const bool on = lab_.chosen == i;
        if (on) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.08f));
        const float x = b.x0 + 8 * s + float(depth) * 16 * s, m = (row.y0 + row.y1) / 2, base = m + size * 0.35f * s;
        if (depth) p.t.box(x - 15 * s, m - l / 2, x - 7 * s, m + l / 2, alpha(kInk, 0.35f)), p.t.box(x - 15 * s, row.y0 - 4 * s, x - 15 * s + l, m, alpha(kInk, 0.35f));
        const uint32_t ink = k == Can::Has ? alpha(kInk, 0.62f) : k == Can::Needs ? alpha(kInk, 0.42f) : on ? kBlue : kInk;
        // What it is with us: there, on its way, to be begun, or not yet.
        if (k == Can::Has) p.t.line(x - 3.5f * s, m, x - 1 * s, m + 3 * s, 1.6f * s, kWell), p.t.line(x - 1 * s, m + 3 * s, x + 4 * s, m - 4 * s, 1.6f * s, kWell);
        else if (q) p.t.disc(x, m, 4 * s, q->teams ? kBlue : alpha(kInk, 0.5f), 0);
        else p.t.disc(x, m, 4 * s, 0, alpha(k == Can::Needs ? kInk : kTicket, k == Can::Needs ? 0.35f : 1.0f));
        const float right = row.x1 - 6 * s;
        std::string text;
        uint32_t tint = kFaint;
        if (k == Can::Has) text = "since " + month(r.has(c, i)->day);
        else if (q) text = brief(r.span(c, i)), tint = q->teams ? kBlue : kFaint;
        else if (k == Can::Needs) text = "after: " + lower(D.programmes[size_t(r.lacking(c, i))].name);
        else if (r.dropped(c, i)) text = "given up";
        else if (planned >= 0) text = "ministries: from " + month(planned);
        else if (P.ripe > today + 360) text = "before its time", tint = alpha(kInk, 0.42f);
        else text = "can begin", tint = kTicket;
        text = fits(p, text, 11.5f, 190 * s);
        const float tw = p.t.width(text, {11.5f * s, 0, 0, 0.012f, Text::Sign});
        p.sign(right, base, text, 11.5f, tint, Right);
        const std::string own = D.of(c, i) && D.of(c, i)->title != P.name && (k == Can::Has || q) ? D.of(c, i)->title : "";
        const std::string name = fits(p, P.name, size, right - tw - 12 * s - (x + 10 * s));
        p.sign(x + 10 * s, base, name, size, ink);
        const float nw = p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) + 18 * s;
        if (!own.empty() && right - tw - (x + 10 * s) - nw > 60 * s) p.sign(x + 10 * s + nw, base, fits(p, own, 11.5f, right - tw - 12 * s - (x + 10 * s) - nw), 11.5f, kFaint);
        hots_.push_back({row, [this, i] { lab_.chosen = i, sound::play(sound::Cue::Paper); }, {}, "lab:row:" + P.id});
        y += step;
    }
    p.t.box(mid - 4 * s, b.y0, mid - 4 * s + l, b.y1, alpha(kInk, 0.25f));
    labDetail(p, g, {mid + 12 * s, b.y0, b.x1, b.y1}, lab_.chosen);
}

// The one he looks at.
void Ui::labDetail(Paint& p, app::Game& g, Rect b, int i) {
    const Research& r = g.war->lab;
    const auto& D = *r.data;
    const int c = g.war->science[g.nation] - 1;
    const Programme& P = D.programmes[size_t(i)];
    const Row* own = D.of(c, i);
    const Can k = r.can(c, i);
    const Job* q = r.run(c, i);
    const float s = p.s, l = std::max(1.0f, s), sw = 196 * s, e = b.x1;
    const Rect paper{e - sw, b.y0 + 2 * s, e, b.y0 + 108 * s};
    sketch(p, paper, P.sketch, kDraft, true);
    float y = b.y0 + 14 * s;
    const float room = paper.x0 - 12 * s - b.x0;
    for (auto& t : p.lines(P.name, 18, room)) p.sign(b.x0, y, t, 18), y += 20 * s;
    if (own && own->title != P.name) p.sign(b.x0, y, fits(p, own->title, 13, room), 13, kBlue), y += 16 * s;
    y += 1 * s;
    for (auto& t : p.lines(P.line, 12.5f, room)) p.sign(b.x0, y, t, 12.5f), y += 15 * s;
    if (own && k != Can::Has) for (auto& t : p.lines("With " + lower(own->who) + ".", 11.5f, room)) if (y < paper.y1 + 4 * s) p.sign(b.x0, y, t, 11.5f, kFaint), y += 13.5f * s;
    y = std::max(y, paper.y1 + 16 * s);

    const float foot = b.y1 - 74 * s;
    // What it can do.
    for (auto& f : does(r, c, i)) {
        const auto w = p.lines(f, 13, e - b.x0 - 14 * s);
        if (y + float(w.size()) * 16 * s > foot) break;
        p.t.box(b.x0 + 2 * s, y - 6 * s, b.x0 + 6 * s, y - 2 * s, kDraft);
        for (auto& t : w) p.sign(b.x0 + 14 * s, y, t, 13), y += 16 * s;
        y += 2 * s;
    }
    const std::string truth = own ? own->truth : "";
    if (!truth.empty()) { for (auto& t : p.lines(truth, 12, e - b.x0)) if (y < foot + 6 * s) p.sign(b.x0, y + 1 * s, t, 12, kRed), y += 14.5f * s; y += 3 * s; }
    // How sure it is, and what it takes.
    const int risk = r.risk(c, i, q ? q->pace : Pace::Steady);
    std::vector<std::string> small;
    if (k != Can::Has && !(q && q->passed)) small.push_back(risk < 60 ? "Hardly anything can go wrong in the trials." : risk < 1000 / 3 ? say("Fails in its trials 1 time in %d.", std::max(3, (1000 + risk / 2) / risk)) : "It is as likely to fail in its trials as not.");
    if (k != Can::Has && !P.shop.empty() && P.takes >= 4) small.push_back("From the prototype on it takes room and tools from the " + std::string(P.shop == "guns" ? "gun factories" : P.shop == "tanks" ? "tank factories" : P.shop == "planes" ? "aircraft factories" : P.shop == "ships" ? "shipyards" : P.shop == "ammo" ? "shell factories" : P.shop == "trucks" ? "lorry factories" : "civilian factories") + ".");
    int by = -1;
    if (!q && k != Can::Has) if (const int h = r.helped(c, i, by); h > 0) {
        const std::string who = the(D.countries[size_t(by)].name);
        small.push_back(h >= 500 ? upper(who) + " has it and shares it with us: it takes half the time." : h <= 200 ? "Our troops have captured it from " + who + ": a fifth of the work is saved." : "What " + who + " has had for years can be bought or read about: that saves a third of the work.");
    }
    if (const Have* h = r.has(c, i)) {
        if (h->faults && r.today() - h->day < kMends) small.push_back(faulty(P, h->faults * (kMends - (r.today() - h->day)) / kMends) + " The faults will be mended by " + month(h->day + kMends) + ".");
        else if (r.today() - h->day < kReach) small.push_back("The troops have " + std::string(r.today() - h->day < kReach / 3 ? "seen little of it yet" : "part of it") + ". Everybody has it by " + month(h->day + kReach) + ".");
    }
    if (own && k != Can::Has && own->confidence == "medium" && !own->source.empty() && y < foot - 40 * s) small.push_back("In history: begun in " + month(own->begun) + ", ready in " + month(own->ready) + ".");
    std::string words;
    for (auto& t : small) words += (words.empty() ? "" : " ") + t;
    for (auto& t : p.lines(words, 12, e - b.x0)) if (y < foot + 4 * s) p.sign(b.x0, y, t, 12, kFaint), y += 14.5f * s;

    // What it needs and what comes after it: a click goes there.
    float fy = b.y1 - 66 * s;
    p.t.box(b.x0, fy - 3 * s, e, fy - 3 * s + l, alpha(kRule, 0.9f));
    auto chips = [&](const char* word, const std::vector<int>& of, float x, float w, const char* none) {
        p.sign(x, fy + 12 * s, word, 11.5f, kFaint);
        float cx = x + p.t.width(word, {11.5f * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
        if (of.empty()) p.sign(cx, fy + 12 * s, none, 12, kFaint);
        for (size_t j = 0; j < of.size(); ++j) {
            const Programme& N = D.programmes[size_t(of[j])];
            const float left = x + w - cx;
            if (left < 50 * s) break;
            const std::string t = fits(p, lower(N.name), 12, std::min(left - 4 * s, (w - (cx - x)) / float(of.size() - j) - 10 * s));
            const float tw = p.t.width(t, {12 * s, 0, 0, 0.012f, Text::Sign});
            const Rect at{cx - 3 * s, fy + 1 * s, cx + tw + 3 * s, fy + 17 * s};
            if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kBlue, 0.14f)), hint_ = N.name;
            p.sign(cx, fy + 12 * s, t, 12, r.has(c, of[j]) ? kWell : kBlue);
            hots_.push_back({at, [this, to = of[j], f = int(N.field)] { lab_.tab = 1 + f, lab_.chosen = to, sound::play(sound::Cue::Paper); }, {}, "lab:go:" + N.id});
            cx += tw + 14 * s;
        }
    };
    if (!P.needs.empty()) chips("Needs", P.needs, b.x0, (e - b.x0) * (P.after.empty() ? 1.0f : 0.42f), "");
    chips("Leads to", P.after, P.needs.empty() ? b.x0 : b.x0 + (e - b.x0) * 0.44f, (e - b.x0) * (P.needs.empty() ? 1.0f : 0.56f), "nothing further");

    // What to do about it.
    const Rect go{e - 150 * s, b.y1 - 38 * s, e, b.y1 - 4 * s};
    const float ly = b.y1 - 17 * s, lw = go.x0 - b.x0 - 12 * s;
    auto line = [&](const std::string& t, uint32_t ink, float up = 0) { p.sign(b.x0, ly - up, fits(p, t, 13, lw), 13, ink); };
    if (k == Can::Has) line("We have it since " + month(r.has(c, i)->day) + ".", kWell);
    else if (k == Can::Asks || (q && q->teams)) {
        line("Ready " + span(r.span(c, i)) + ".", kBlue);
        button(p, go, q->plan ? "Take the team away" : "Stop it", 0, false, [this, &g, i] { g.war->develop([&](Research& n) { while (n.run(n.led, i) && n.run(n.led, i)->teams) if (!n.team(i, -1)) break; }), sound::play(sound::Cue::Slide), g.report("research stopped"); }, kRed, "lab:stop:" + P.id);
    } else if (q) {
        line("The ministries are at it: ready " + span(r.span(c, i)) + ".", kInk, 14 * s);
        line("With a team of yours: " + span(r.span(c, i, 1)) + ".", kBlue, -1 * s);
        if (r.busy(c) < r.teams(c)) ticket(p, go, "Send a team", s, [this, &g, i] { labBegin(g, i); }, "lab:begin:" + P.id); else p.sign(go.x1, ly, "All teams are at work", 12.5f, kFaint, Right);
    } else if (k == Can::Needs) line("First: " + lower(D.programmes[size_t(r.lacking(c, i))].name) + ".", kFaint);
    else {
        const int planned = r.planned(c, i);
        if (planned >= 0) line("The ministries begin it in " + month(planned) + ": ready " + span(r.planSpan(c, i)) + ".", kInk, 14 * s);
        else if (P.ripe > r.today()) line("Before its time: much of what it is made of has to be invented first.", kInk, 14 * s);
        line("Begun today: ready " + span(r.span(c, i)) + ".", kBlue, planned >= 0 || P.ripe > r.today() ? -1 * s : 0);
        if (k == Can::Begin) ticket(p, go, "Begin", s, [this, &g, i] { labBegin(g, i); }, "lab:begin:" + P.id); else p.sign(go.x1, ly, "All teams are at work", 12.5f, kFaint, Right);
    }
}

// ---- How we fight ---------------------------------------------------------------------------------------------------
void Ui::labDoctrine(Paint& p, app::Game& g, Rect b) {
    const Research& r = g.war->lab;
    const auto& D = *r.data;
    const int c = g.war->science[g.nation] - 1;
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(b.x0 + (b.x1 - b.x0) * 0.33f), step = (b.y1 - b.y0) / float(kArms);
    lab_.arm = std::clamp(lab_.arm, 0, kArms - 1);
    for (int i = 0; i < kArms; ++i) {
        const Learning& q = r.learning(c, Arm(i));
        const Rect row{b.x0 - 6 * s, b.y0 + step * float(i), mid - 14 * s, b.y0 + step * float(i + 1) - 4 * s};
        const bool on = lab_.arm == i;
        if (on) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.08f));
        p.sign(b.x0, row.y0 + 18 * s, kArmName[i], 15.5f, on ? kBlue : kInk);
        p.sign(b.x0, row.y0 + 34 * s, q.way < 0 ? "no way of its own yet" : fits(p, D.ways[size_t(q.way)].name, 12.5f, row.x1 - b.x0 - 12 * s), 12.5f, kFaint);
        if (q.way >= 0) {
            const int part = r.learnt(c, Arm(i));
            const Rect bar{row.x1 - 118 * s, row.y0 + 11 * s, row.x1 - 8 * s, row.y0 + 18 * s};
            p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.13f)), p.t.box(bar.x0, bar.y0, bar.x0 + (bar.x1 - bar.x0) * float(part) / 1000, bar.y1, part >= 1000 ? kWell : kBlue);
        }
        hots_.push_back({row, [this, i] { lab_.arm = i, sound::play(sound::Cue::Paper); }, {}, std::string("lab:arm:") + kArmId[i]});
    }
    p.t.box(mid - 4 * s, b.y0, mid - 4 * s + l, b.y1, alpha(kInk, 0.25f));
    const float x = mid + 12 * s, e = b.x1;
    const Arm arm = Arm(lab_.arm);
    const Learning& now = r.learning(c, arm);
    std::vector<int> ways;
    for (int i = 0; i < int(D.ways.size()); ++i) if (D.ways[size_t(i)].arm == arm) ways.push_back(i);
    float y = b.y0;
    const float each = (b.y1 - b.y0 - 44 * s) / float(std::max<size_t>(2, ways.size()));
    for (int i : ways) {
        const Manner& w = D.ways[size_t(i)];
        const Rect k{x, y, e, y + each - 8 * s};
        const bool on = now.way == i;
        p.t.box(k.x0, k.y0, k.x1, k.y1, alpha(kInk, on ? 0.09f : 0.03f)), p.t.frame(k.x0, k.y0, k.x1, k.y1, on ? 2 * l : l, on ? alpha(kBlue, 0.9f) : alpha(kInk, 0.3f));
        p.sign(k.x0 + 14 * s, k.y0 + 24 * s, w.name, 18, on ? kBlue : kInk);
        float ty = k.y0 + 42 * s;
        for (auto& t : p.lines(w.line, 13, e - x - 190 * s)) p.sign(k.x0 + 14 * s, ty, t, 13), ty += 16 * s;
        ty += 3 * s;
        for (auto& t : p.lines(w.tells, 12.5f, e - x - 30 * s)) if (ty < k.y1 - 4 * s) p.sign(k.x0 + 14 * s, ty, t, 12.5f, kFaint), ty += 15 * s;
        if (w.needs >= 0 && !r.has(c, w.needs) && ty < k.y1 - 4 * s) p.sign(k.x0 + 14 * s, ty, fits(p, "Half of it is out of reach without: " + lower(D.programmes[size_t(w.needs)].name) + ".", 12.5f, e - x - 30 * s), 12.5f, kRed);
        const Rect go{e - 160 * s, k.y0 + 10 * s, e - 12 * s, k.y0 + 36 * s};
        if (on) {
            const int part = r.learnt(c, arm);
            p.sign(go.x1, k.y0 + 22 * s, part >= 1000 ? "The army can do it" : say("Learnt to %d parts in ten", part / 100), 12.5f, part >= 1000 ? kWell : kBlue, Right);
            if (part < 1000) p.sign(go.x1, k.y0 + 37 * s, time(r.learnDays(c, arm)) + " to go", 12, kFaint, Right);
        } else button(p, go, "Learn this", 0, false, [this, &g, i] { g.war->develop([&](Research& n) { n.take(i); }), sound::play(sound::Cue::Stamp), g.report("doctrine: " + g.war->lab.data->ways[size_t(i)].name); }, kRed, "lab:way:" + w.id), p.sign(go.x1, k.y0 + 51 * s, "about " + time(w.days) + " in peace", 11.5f, kFaint, Right);
        y += each;
    }
    // Exercises.
    const float fy = b.y1 - 12 * s;
    p.sign(x, fy, "Exercises", 14);
    const char* const drills[] = {"few", "the usual", "many"};
    for (int j = 0; j < 3; ++j) {
        const Rect q{x + 78 * s + float(j) * 86 * s, fy - 17 * s, x + 78 * s + float(j) * 86 * s + 80 * s, fy + 7 * s};
        button(p, q, drills[j], 0, now.drill == j, [this, &g, arm, j] { g.war->develop([&](Research& n) { n.drill(arm, j); }), sound::play(sound::Cue::Pencil), g.report(say("exercises: %d", j)); }, kInk, say("lab:drill:%d", j));
    }
    p.sign(e, fy, fits(p, now.learnt < 1000000 ? "Between two ways an army is worse at both. War teaches faster, and losses fastest." : "Many exercises cost petrol and shells while something new is learnt.", 12, e - x - 350 * s), 12, kFaint, Right);
}

// ---- What the others have -------------------------------------------------------------------------------------------
void Ui::labAbroad(Paint& p, app::Game& g, Rect b) {
    const Research& r = g.war->lab;
    const auto& D = *r.data;
    const int c = g.war->science[g.nation] - 1;
    const float s = p.s, l = std::max(1.0f, s);
    std::vector<int> who;
    for (int o = 0; o < int(D.countries.size()); ++o) if (o != c && D.countries[size_t(o)].teams.size() && !(D.countries[size_t(o)].teams.back().second < 2)) who.push_back(o);
    const float cw = (b.x1 - b.x0 + 14 * s) / float(who.size());
    for (size_t n = 0; n < who.size(); ++n) {
        const int o = who[n];
        const float x = b.x0 + cw * float(n), e = x + cw - 14 * s;
        const bool friendly = r.friends(c, o);
        if (n) p.t.box(x - 7 * s, b.y0, x - 7 * s + l, b.y1 - 22 * s, alpha(kRule, 0.9f));
        if (Paint::known(D.countries[size_t(o)].name)) p.emblem(x + 9 * s, b.y0 + 11 * s, 9 * s, D.countries[size_t(o)].name);
        p.sign(x + 23 * s, b.y0 + 16 * s, fits(p, D.countries[size_t(o)].name, 14, e - x - 24 * s), 14, friendly ? kBlue : r.foes(c, o) ? kRed : kInk);
        // The newest first: what one has heard, and what is being tried out.
        std::vector<std::pair<int, int>> known;                 // day we heard, programme
        for (auto& h : r.heard()) if (h.country == o) known.push_back({h.day, h.programme});
        std::stable_sort(known.begin(), known.end(), [](auto& a_, auto& b_) { return a_.first > b_.first; });
        float y = b.y0 + 36 * s;
        int tried = 0;
        for (auto& q : r.runs(o)) if (r.rumour(o, q.programme) && tried < 3) {
            const std::string t = "Being tried out: " + a(lower(D.programmes[size_t(q.programme)].name).substr(lower(D.programmes[size_t(q.programme)].name).starts_with("a ") ? 2 : 0));
            for (auto& k : p.lines(t, 11.5f, e - x)) if (y < b.y1 - 30 * s) p.sign(x, y, k, 11.5f, kFaint), y += 13.5f * s;
            y += 4 * s, ++tried;
        }
        for (auto& [day, i] : known) {
            if (y + 28 * s > b.y1 - 26 * s) break;
            const Facts& f = r.facts(o, i);
            std::string t;
            if (f.front) t = say("%d mm in front", f.front);
            if (f.pierce[1]) t += (t.empty() ? "" : ", ") + say("pierces %d mm", f.pierce[1]);
            if (f.speed) t = say("%d km/h", f.speed) + (f.bombs ? say(", %.1f t", f.bombs / 1000.0) : "");
            if (f.sees) t = say("sees %d km", f.sees);
            if (f.close) t = say("%d mm from %d m", f.close, f.from);
            if (t.empty()) t = lower(D.programmes[size_t(i)].name);
            const Rect at{x - 3 * s, y - 11 * s, e, y + 17 * s};
            if (over(at)) p.t.box(at.x0, at.y0, at.x1, at.y1, alpha(kInk, 0.08f)), hint_ = D.programmes[size_t(i)].name;
            p.sign(x, y, fits(p, r.title(o, i), 13, e - x), 13), p.sign(x, y + 12.5f * s, fits(p, t, 11, e - x), 11, kFaint);
            hots_.push_back({at, [this, f_ = int(D.programmes[size_t(i)].field), i] { lab_.tab = 1 + f_, lab_.chosen = i, sound::play(sound::Cue::Paper); }, {}, "lab:theirs:" + D.programmes[size_t(i)].id});
            y += 30 * s;
        }
        if (known.empty() && !tried) p.sign(x, y, "Nothing is known.", 12, kFaint);
    }
    p.sign(b.x0, b.y1 - 4 * s, fits(p, "From friends at once, from an enemy after some weeks at the front, from the others by newspapers, agents and air shows. It is late, and it is not all.", 12, b.x1 - b.x0), 12, kFaint);
}

// ---- What has come of it ---------------------------------------------------------------------------------------------
void Ui::labTell(app::Game& g) {
    if (!g.war || !g.front || !begun_ || !g.war->lab || !g.war->science[g.nation]) { labTold_ = 0; return; }
    const Research& r = g.war->lab;
    const auto& D = *r.data;
    if (labWar_ != g.wars) labWar_ = g.wars, labTold_ = r.told, labSlips_.clear();     // of a war that has just been opened he knows what is old
    for (auto& q : r.events) if (q.serial > labTold_) {
        labTold_ = q.serial;
        std::string what, under;
        bool his = false;
        if (q.what == Event::Learnt) what = "Our forces have learnt it: " + lower(D.ways[size_t(q.programme)].name), under = D.ways[size_t(q.programme)].tells;
        else {
            const Programme& P = D.programmes[size_t(q.programme)];
            const std::string title = r.title(q.what == Event::Told || q.what == Event::Lent ? q.country : r.led, q.programme);
            his = q.number2 != 0;
            if (q.what == Event::Ready) what = "Ready: " + title, under = P.name == title ? P.line : P.name + ".";
            if (q.what == Event::Sent) what = title + " is with the troops, with its faults", under = faulty(P, q.number);
            if (q.what == Event::Failed) what = title + " has failed its trials", under = "It goes back to the drawing board unless you decide otherwise.";
            if (q.what == Event::Told) what = the(D.countries[size_t(q.country)].name) + " has something new: " + title, what = upper(what), under = P.line;
            if (q.what == Event::Lent) continue;
        }
        news_.push_back({g.war->hour, what + ". " + under, q.what == Event::Failed || q.what == Event::Sent ? 2 : 1, q.what == Event::Told ? 1 : 2, false, {}});
        g.report("research: " + what + ". " + under);
        if (his) { labSlips_.push_back(q); if (!slips_.has(kResearch)) slips_.lay({.which = kResearch, .his = false, .gone = [this] { labSlips_.clear(); }}, around(g)), sound::play(sound::Cue::Telegram); }
        else if (q.what != Event::Told || r.foes(r.led, q.country)) call(g, what, under, {}, LabPage), sound::play(sound::Cue::Telegram);
    }
}
// The slip: what his team has brought, or what its trials have shown, and what now.
void Ui::labSlip(Paint& p, app::Game& g) {
    if (labSlips_.empty() || modal() || !g.war->lab || !slips_.shows(kResearch, frame_)) return;
    const research::Event q = labSlips_.front();
    const Research& r = g.war->lab;
    const auto& D = *r.data;
    const Programme& P = D.programmes[size_t(q.programme)];
    const int c = r.led;
    const float s = p.s, w = 560 * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = 96 * s, x = x0 + 24 * s, e = x0 + w - 24 * s;
    const bool failed = q.what == Event::Failed;
    std::vector<std::string> says;
    const std::string title = r.title(c, q.programme);
    if (failed) {
        const Job* k = r.run(c, q.programme);
        says.push_back("The prototype does not do what it should. On the drawing board again it is ready " + (k ? span(r.span(c, q.programme)) : std::string("later")) + ".");
        says.push_back("Sent to the troops as it is: " + lower(faulty(P, 450)) + " The faults would be mended within eight months.");
    } else if (q.what == Event::Sent) says.push_back(faulty(P, q.number)), says.push_back("It was hurried, and nobody stopped it. The faults will be mended by " + month(q.day + kMends) + ".");
    else { for (auto& t : does(r, c, q.programme)) says.push_back(t); if (says.size() > 3) says.resize(3); }
    std::vector<std::string> lines;
    for (auto& t : says) for (auto& k : p.lines(t, 13.5f, e - x - 168 * s)) lines.push_back(k);
    const float h = std::max(176 * s, (92 + 17 * float(lines.size()) + 52) * s);
    const Laid laid = lay(p, 48);
    p.sheet({x0, y0, x0 + w, y0 + h}, 48);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    p.title(x, y0 + 36 * s, failed ? "The trials have failed" : q.what == Event::Sent ? "It is with the troops" : "It is ready", 24, failed || q.what == Event::Sent ? kRed : kInk);
    p.sign(x, y0 + 58 * s, fits(p, title == P.name ? P.name : title + ": " + lower(P.name), 14, e - x - 168 * s), 14, kBlue);
    sketch(p, {e - 154 * s, y0 + 18 * s, e, y0 + 108 * s}, P.sketch, kDraft, true);
    float y = y0 + 82 * s;
    for (auto& t : lines) p.sign(x, y, t, 13.5f), y += 17 * s;
    auto done = [this, &g] { if (!labSlips_.empty()) labSlips_.erase(labSlips_.begin()); if (labSlips_.empty()) slips_.close(kResearch, around(g)); };
    const float by = y0 + h - 42 * s, bh = 27 * s;
    if (failed) {
        const float bw = (e - x - 16 * s) / 3;
        auto say_ = [this, &g, done, at = q.programme](int what) { return [this, &g, done, at, what] { g.war->develop([&](Research& n) { n.answer(at, what); }), sound::play(sound::Cue::Stamp), g.report(say("trials: answer %d", what)), done(); }; };
        button(p, {x, by, x + bw, by + bh}, "Back to the drawing board", 0, false, say_(0), kBlue, "trials:again");
        button(p, {x + bw + 8 * s, by, x + 2 * bw + 8 * s, by + bh}, "To the troops as it is", 0, false, say_(1), kRed, "trials:send");
        button(p, {x + 2 * bw + 16 * s, by, e, by + bh}, "Give it up", 0, false, say_(2), kInk, "trials:drop");
    } else {
        const Row* own = D.of(c, q.programme);
        const campaign::Country* k = booksOf(g);
        int design = -1;
        if (own && k) for (auto& id : own->designs) if (const int i = k->files->data->design(id); i >= 0 && k->economy.from(size_t(i)) <= k->economy.today()) design = i;
        button(p, {e - 100 * s, by, e, by + bh}, "Good", 0, false, done, kBlue, "lab:good");
        button(p, {x, by, x + 178 * s, by + bh}, "Give the team new work", 0, false, [this, &g, done] { done(), labOpen(g), lab_.tab = 0; }, kInk, "lab:next");
        if (design >= 0) button(p, {x + 186 * s, by, x + 346 * s, by + bh}, "Put it in production", 0, false, [this, &g, done, design] {
            done(), worksOpen(g);
            const auto kind = booksOf(g)->files->data->designs[size_t(design)].kind;
            works_.page = Equipment;
            works_.group = kind == nation::AntiTank ? 4 : kind >= nation::FieldGun && kind <= nation::SiegeGun ? 3 : kind == nation::FlakLight || kind == nation::FlakHeavy ? 5 : kind >= nation::LightTank && kind <= nation::TankHunter ? 6 : kind == nation::Fighter || kind == nation::Heavyfighter ? 8 : kind == nation::Bomber || kind == nation::DiveBomber ? 9 : kind == nation::MachineGun ? 1 : works_.group;
            works_.model[works_.group] = design;
        }, kRed, "lab:build");
    }
}
}  // namespace ui
