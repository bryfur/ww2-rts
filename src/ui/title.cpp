// The title: a valley at dawn seen from a camera that hardly moves, our own lettering over it, and the way into the game. From here one goes on, begins
// anew (choose.cpp) or opens what lies in the drawer; the same page, without the lettering, stands over a war that is stopped.
#include "calendar.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace ui {

// Where the title stands: longitude, latitude, metres, degrees of turn and tilt, hour. The Middle Rhine, the river towards the light; no battlefield, and a border river of this war.
static double kStage[7] = {7.66, 50.175, 3800, 58, -23, 6.0, 0.55};
void Ui::stage(app::Game& g) {
    if (const char* e = std::getenv("WW2_STAGE")) std::sscanf(e, "%lf:%lf:%lf:%lf:%lf:%lf:%lf", &kStage[0], &kStage[1], &kStage[2], &kStage[3], &kStage[4], &kStage[5], &kStage[6]);
    auto& s = g.stage;
    map::project(kStage[0], kStage[1], s.x, s.y);
    s.dist = kStage[2], s.yaw = kStage[3] * 0.0174533, s.tilt = kStage[4] * 0.0174533, s.hour = kStage[5], s.wander = 700, s.cloud = 0.06f, s.haze = float(kStage[6]);
    s.mist = {0.9f, 70, 55};
}

// Behind the first page of a war: the capital of whoever begins it, before the sun is up, its lamps still lit. From there the camera rises to the map.
struct Sight { const char* country; double lon, lat, dist, yaw, tilt, ground; };
static const Sight kSights[] = {
    {"Germany", 13.392, 52.517, 3300, 75, -22, 35}, {"France", 2.330, 48.862, 3300, 100, -22, 34}, {"United Kingdom", -0.105, 51.507, 3400, 80, -22, 8},
    {"Soviet Union", 37.612, 55.748, 3300, 70, -22, 130}, {"Italy", 12.478, 41.898, 3000, 75, -22, 22}, {"Spain", -3.712, 40.414, 3000, 80, -22, 620},
};
bool Ui::sight(app::Game& g, const std::string& country, int day) {
    if (!moves_ && !std::getenv("WW2_SIGHT")) return false;
    for (auto& k : kSights) if (country == k.country) {
        auto& s = g.stage;
        const bool winter = calendar::dateOf(day).month < 4 || calendar::dateOf(day).month > 10;
        map::project(k.lon, k.lat, s.x, s.y);
        s.on = true, s.dist = k.dist, s.yaw = k.yaw * 0.0174533, s.tilt = k.tilt * 0.0174533, s.hour = (winter ? 7.75 : 5.2) + (13.4 - k.lon) / 15, s.wander = 400, s.cloud = 0.10f, s.haze = 0.75f;
        s.mist = {0.045f, float(k.ground), 26};
        if (const char* e = std::getenv("WW2_SIGHT")) { double lon = k.lon, lat = k.lat; if (std::sscanf(e, "%lf:%lf:%lf:%lf:%lf:%lf", &lon, &lat, &s.dist, &s.yaw, &s.tilt, &s.hour) == 6) map::project(lon, lat, s.x, s.y), s.yaw *= 0.0174533, s.tilt *= 0.0174533; }
        return true;
    }
    return false;
}

// What can be done from here; the first is what most who come back want.
std::vector<Ui::Way> Ui::ways(app::Game& g) {
    std::vector<Way> v;
    if (saved_.empty() && savesTop_ == 0) saved_ = g.saved(), savesTop_ = 1;                // looked up once, when the page opens
    if (begun_) {
        v.push_back({"Resume", "", [this] { menu_ = NoPage, saved_.clear(), savesTop_ = 0; }});
        v.push_back({"Save", saidSaved_ == "saved" ? "Saved" : "", g.folder().empty() ? std::function<void()>{} : [this, &g] { saveNow(g); }});
    } else if (!saved_.empty()) v.push_back({"Continue", saved_[0].line, [this, &g, path = saved_[0].path] {
        if (std::string error; g.load(path, error)) sound::play(sound::Cue::Paper), g.stage.on = false, opened(g); else saidSaved_ = "It cannot be loaded: " + error;
    }});
    if (!begun_) v.push_back({"New war", "", [this, &g] { toStarts(g); }});
    if (!saved_.empty()) v.push_back({"Load", "", [this] { menu_ = Saves; }});
    v.push_back({"Settings", "", [this] { menu_ = Settings; }});
    if (begun_) v.push_back({"New war", "", [this, &g] { toStarts(g); }});
    v.push_back({"Credits and sources", "", [this] { menu_ = Credits, creditsTop_ = 0; }});
#ifndef __EMSCRIPTEN__                                          // a browser closes its page itself
    v.push_back({"Quit", "", [this, &g] { leave(g); }});
#endif
    return v;
}
bool Ui::waysKey(int k, app::Game& g) {
    const auto v = ways(g);
    const int n = int(v.size());
    if (k == SDLK_DOWN || k == SDLK_UP) { wayAt_ = (std::max(wayAt_, 0) + (k == SDLK_DOWN ? 1 : n - 1)) % n, wayMx_ = mx_, wayMy_ = my_, sound::play(sound::Cue::Pencil); return true; }
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { const auto& w = v[size_t(std::clamp(wayAt_, 0, n - 1))]; if (w.click) wayAt_ = 0, w.click(); return true; }
    return false;
}
// The column of words. The first is the obvious one: on a red ticket. Gives where it ends.
float Ui::wayColumn(Paint& p, app::Game& g, float x, float y, float w, float s, float a) {
    const auto v = ways(g);
    const float z = s / p.s;
    wayAt_ = std::clamp(wayAt_, 0, int(v.size()) - 1);
    for (size_t i = 0; i < v.size(); ++i) {
        const bool first = i == 0, live = bool(v[i].click);
        const float h = (first ? 54 : 41) * s;
        const Rect r{x, y, x + (first ? w : std::max(w * 0.62f, p.headWidth(v[i].word, 27 * z) + 30 * s)), y + h};
        if (over(r) && live && int(i) != wayAt_ && (mx_ != wayMx_ || my_ != wayMy_)) wayAt_ = int(i), sound::play(sound::Cue::Pencil);       // whichever was moved last, pointer or keys
        static const char* const opened[] = {"", "", "Load", "Settings", "Credits and sources", "Settings", ""};
        const bool on = menu_ == Menu ? int(i) == wayAt_ && live : std::string_view(v[i].word) == opened[menu_] || (over(r) && live), down = time_ - pressedAt_ < 0.13 && pressed_.x0 == r.x0 && pressed_.y0 == r.y0;
        float& k = wayLit_[std::string(v[i].word)];             // lit up and gone out softly
        k = moves_ ? k + std::clamp((on ? 1.0f : 0.0f) - k, -p.v.dt * 8, p.v.dt * 8) : on ? 1.0f : 0.0f;
        const float in_ = 7 * s * k, off = down ? 1.5f * s : 0;
        if (first) {
            p.t.paper(r.x0, r.y0 + off, r.x1, r.y1 - 4 * s + off, alpha(mix(rgb(0x9c2c22), kTicket, k), a), 10 * s, s, 61);
            p.head(r.x0 + 20 * s + in_, r.y0 + 34.5f * s + off, v[i].word, 28 * z, alpha(kCream, a));
        } else {
            if (k > 0.01f) p.t.box(r.x0, r.y0 + 9 * s, r.x0 + 3.5f * s, r.y1 - 9 * s, alpha(kTicket, k * a));
            p.head(r.x0 + 20 * s + in_, r.y0 + 29.5f * s + off, v[i].word, 23 * z, alpha(live ? mix(rgb(0xcfc4ad), kCream, k) : rgb(0x8d8576), live ? a : a * 0.6f));
        }
        hots_.push_back({r, v[i].click, {}, std::string("menu:") + (std::string_view(v[i].word) == "Credits and sources" ? "Sources" : v[i].word)});
        y += h;
        if (!first && !v[i].small.empty()) p.sign(r.x0 + 34 * s + in_ + p.headWidth(v[i].word, 23 * z), r.y0 + 28.5f * s, v[i].small, 13 * z, alpha(kCream, 0.7f * a));
        else if (first && !v[i].small.empty()) {
            std::string t = v[i].small;
            while (t.size() > 4 && p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) > w - 8 * s) chop(t);
            p.sign(x + 20 * s, y + 10 * s, t, 13 * z, alpha(kCream, 0.8f * a)), y += 20 * s;
        }
        if (first) y += 8 * s;
    }
    return y;
}

// The land behind the words: darker at the left, where they stand, and at the foot. veil: over all of it.
void menuShade(Paint& p, float veil, float strong) {
    const float W = p.v.w, H = p.v.h;
    if (veil > 0) p.t.box(0, 0, W, H, alpha(kNight, veil));
    p.t.shade(0, 0, W * 0.62f, H, alpha(kNight, 0.80f * strong), alpha(kNight, 0.0f));
    p.t.shade(0, H * 0.72f, W, H, alpha(kNight, 0.0f), alpha(kNight, 0.45f * strong), true);
    p.t.shade(0, 0, W, H * 0.22f, alpha(kNight, 0.30f * strong), alpha(kNight, 0.0f), true);
}
// The red ticket: what is to be done here, and there is only one on a page.
void Ui::ticket(Paint& p, Rect r, const char* word, float s, std::function<void()> click, const std::string& name) {
    const bool near = over(r), down = time_ - pressedAt_ < 0.13 && pressed_.x0 == r.x0 && pressed_.y0 == r.y0;
    float& k = wayLit_["ticket:" + name];
    k = moves_ ? k + std::clamp((near ? 1.0f : 0.0f) - k, -p.v.dt * 8, p.v.dt * 8) : near ? 1.0f : 0.0f;
    const float off = down ? 1.5f * s : 0;
    p.t.paper(r.x0, r.y0 + off, r.x1, r.y1 + off, mix(rgb(0xa8301f), kTicket, k), (6 + 4 * k) * s, s, 61);
    float size = 28 * s / p.s;
    while (size > 12 && p.headWidth(word, size) > r.x1 - r.x0 - 16 * s) size -= 0.5f;
    p.head((r.x0 + r.x1) / 2, (r.y0 + r.y1) / 2 + size * 0.35f * p.s + off, word, size, kCream, Centre);
    hots_.push_back({r, std::move(click), {}, name});
}
void Ui::stamp(Paint& p, Rect r, std::string_view word, uint32_t ink) {
    const float s = p.s, mid = (r.y0 + r.y1) / 2;
    const bool live = ink >> 24 == 255, near = live && over(r), down = time_ - pressedAt_ < 0.13 && pressed_.x0 == r.x0 && pressed_.y0 == r.y0;
    float size = std::min(23.0f, (r.y1 - r.y0) / s * 0.74f);
    while (size > 12 && p.headWidth(word, size) > r.x1 - r.x0 - 14 * s) size -= 0.5f;
    const float off = down ? 1.2f * s : 0;
    p.t.box(r.x0 - s, r.y0 - s, r.x1 + s, r.y1 + s, kPaper);        // whatever frame there was
    if (live) p.t.paper(r.x0, r.y0 + off, r.x1, r.y1 + off, near ? mix(ink, kCream, 0.10f) : ink == kRed ? rgb(0xa8301f) : ink, (near ? 6 : 3) * s, s, 61);
    else p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.06f)), p.t.frame(r.x0, r.y0, r.x1, r.y1, std::max(1.0f, s), alpha(kInk, 0.16f));
    p.head((r.x0 + r.x1) / 2, mid + size * 0.35f * s + off, word, size, live ? kCream : alpha(kInk, 0.35f), Centre);
}
static float soft(double t) { t = std::clamp(t, 0.0, 1.0); return float(t * t * (3 - 2 * t)); }

// One page for the title and for a war that is stopped: the heading, the column of words, and what one of them opens as a sheet beside them.
void Ui::menuSheet(Paint& p, app::Game& g) {
    const float s = std::min(std::max(p.s, p.v.h / 840), std::min(p.v.h / 690, p.v.w / 1180)), z = s / p.s, W = p.v.w, H = p.v.h, x = std::max(48 * s, W * 0.055f), w = 460 * s;
    hots_.push_back({{0, 0, W, H}, {}, [](int) {}});
    float y = 0, words = 1;
    if (!begun_) {
        if (!g.stage.on && !g.look.wanted) stage(g), g.stage.on = true;
        if (titleAt_ < 0) titleAt_ = time_;
        // The words stand there from the first picture; the land comes up behind them once it has been fetched.
        if (landAt_ < 0 && g.stage.on && ((p.v.terrain.settled() && time_ - titleAt_ > 0.1) || time_ - titleAt_ > 6)) landAt_ = time_;
        const float land = !moves_ ? 1 : landAt_ < 0 ? 0 : soft((time_ - landAt_) / 1.4);
        words = moves_ ? soft((time_ - titleAt_ - 0.1) / 0.8) : 1;
        if (land < 1) p.t.box(0, 0, W, H, alpha(kNight, 1 - land));
        menuShade(p, 0, 1);
        // Two lines set to one width, as a printer locks them up in his frame.
        const char *one = "The war", *two = "in Europe";
        const float a = w / p.headWidth(one, 1), b = w / p.headWidth(two, 1), top = a * 0.7f * p.s, body = top + (b * 0.7f) * p.s + 17 * s, rise = (1 - words) * 14 * s;
        y = std::max(34 * s, (H - body - 62 * s - 300 * s) * 0.42f);
        p.head(x + 3 * s, y + top + 4 * s + rise, one, a, alpha(kNight, 0.45f * words)), p.head(x + 3 * s, y + body + 4 * s + rise, two, b, alpha(kNight, 0.45f * words));
        p.head(x, y + top + rise, one, a, alpha(kCream, words), Left, true), p.head(x, y + body + rise, two, b, alpha(kCream, words), Left, true);
        y += body + 26 * s;
        p.t.box(x, y, x + 46 * s * words, y + 4 * s, alpha(kTicket, words));
        p.sign(x + 58 * s, y + 6.5f * s, "Lead a country from 1936, or from the morning the war began.", 13.5f * z, alpha(kCream, 0.86f * words));
        y += 34 * s;
    } else {                                                    // over a war: who he is and which day it is
        menuShade(p, 0.42f, 1);
        y = std::max(40 * s, (H - 150 * s - 330 * s) * 0.42f);
        const std::string who = g.war ? g.war->nations[g.nation].name : "";
        p.head(x, y + 60 * s, "Paused", 86 * z, kCream, Left, true);
        p.t.box(x, y + 80 * s, x + 46 * s, y + 84 * s, kTicket);
        if (!who.empty()) p.emblem(x + 18 * s, y + 114 * s, 18 * s, who), p.head(x + 48 * s, y + 112 * s, who, 23 * z, kCream);
        p.sign(x + 48 * s, y + 130 * s, campaign::dateOf(int(g.minutes()) / 1440) + ", " + clock(g.minutes()), 13.5f * z, alpha(kCream, 0.8f));
        y += 158 * s;
    }
    y = wayColumn(p, g, x, y, 300 * s, s, words);
    if (!saidSaved_.empty() && saidSaved_ != "saved") for (auto& line : p.wrap(saidSaved_, 13 * z, w)) p.type(x, y += 18 * s, line, 13 * z, alpha(rgb(0xf0a592), words));
    if (menu_ == Menu) return;
    // What was opened, on paper.
    const float ps = p.s, l = std::max(1.0f, ps), room = H - 32 * ps, left = x + 330 * s + 24 * s;
    const float sw = std::min((menu_ == Credits || menu_ == KeyPage ? 680 : menu_ == Settings ? 560 : 600) * ps, W - left - 20 * ps);
    const float sh = std::min(room, (menu_ == Credits ? 760 : menu_ == KeyPage ? 470 : menu_ == Settings ? 134 + 26 * (13 + int(sound::Bus::Count)) : 88 + 62 + int(kSaved) * std::clamp(int(saved_.size()), 1, 8)) * ps);
    const float x0 = std::floor(std::max(left, W * 0.56f - sw / 2)), y0 = std::floor(H / 2 - sh / 2), in = x0 + 36 * ps, e = x0 + sw - 36 * ps;
    const Laid laid = lay(p, 14);
    p.sheet({x0, y0, x0 + sw, y0 + sh}, 14);
    hots_.push_back({{x0, y0, x0 + sw, y0 + sh}, {}, [](int) {}});
    static const char* const titles[] = {"", "", "Load a war", "Settings", "Credits and sources", "Controls", "New war"};
    p.head(in, y0 + 58 * ps, titles[menu_], 33);
    p.t.box(in, y0 + 74 * ps, e, y0 + 74 * ps + l, alpha(kInk, 0.7f));
    const Rect body{in, y0 + 88 * ps, e, y0 + sh - 60 * ps};
    if (menu_ == Saves) savesPage(p, g, body);
    if (menu_ == Settings) settingsPage(p, g, body);
    if (menu_ == Credits) creditsPage(p, body);
    if (menu_ == KeyPage) keysPage(p, g, body);
    button(p, {e - 110 * ps, y0 + sh - 46 * ps, e, y0 + sh - 20 * ps}, "Back", 0, false, [this, &g] { if (menu_ == Settings || menu_ == KeyPage) writeSettings(g); menu_ = menu_ == KeyPage ? Settings : Menu, asks_ = -1, g.asksKey = false; }, kBlue);
}
}  // namespace ui
