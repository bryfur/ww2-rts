// The papers around the map: the clock, the division's order of battle, the report on what is selected, the war diary,
// the battalion's orders, and the report at the end of the day.
#include <map>
#include <utility>
#include "ui.hpp"
#include <SDL3/SDL.h>

namespace ui {
using namespace sim;
static const char* const kMissions[] = {"Hold", "Attack", "Reserve", "Support", "Scout", "Withdraw"};
constexpr float kWide = 280, kEdge = 12;
constexpr int kAcross = 4;                                      // signs in a row of the order of battle
constexpr float kTile = 44, kHead = 20;

static bool vehicles(const Company& c) { return types[c.type].vehicles[0].vehicle >= 0; }
static float strength(const Company& c) {                       // of what it began the day with
    if (c.gone()) return 0;
    if (!vehicles(c)) return float(c.men) / float(std::max<int>(1, c.start));
    int all = 0;
    for (auto& k : types[c.type].vehicles) all += k.vehicle >= 0 ? k.count : 0;
    return float(c.vehiclesRunning()) / float(std::max(1, all));
}

bool Ui::button(Paint& p, Rect r, const char* word, char key, bool on, std::function<void()> click, uint32_t c, const std::string& name) {
    const float s = p.s, l = std::max(1.0f, s);
    const bool live = bool(click), hot = live && over(r);
    const bool down = time_ - pressedAt_ < 0.13 && pressed_.x0 == r.x0 && pressed_.y0 == r.y0;       // it gives a little
    const uint32_t ink = live ? c : alpha(kFaint, 0.55f);
    if (on || hot) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(c, on ? 0.85f : down ? 0.32f : 0.13f));
    p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(ink, live ? 0.75f : 0.4f));
    const Text::Style st{13 * s, on ? kPaper : ink, 0, 0.012f, Text::Sign};
    const float w = p.t.width(word, st), x = (r.x0 + r.x1 - w) / 2, y = (r.y0 + r.y1) / 2 + (down ? 5.6f : 4.6f) * s;
    p.t.add(x, y, word, st);
    std::string_view v = word;
    for (size_t i = 0; key && i < v.size(); ++i)                // the letter that does the same is underlined
        if ((v[i] | 32) == (key | 32)) {
            float a = x + (i ? p.t.width(v.substr(0, i), st) + st.spacing * st.size : 0);
            p.t.box(a, y + 2 * s, a + p.t.width(v.substr(i, 1), st), y + 2 * s + l, st.colour);
            break;
        }
    hots_.push_back({r, std::move(click), {}, name.empty() ? std::string("button:") + word : name});
    return hot;
}

void Ui::layout(app::View& v, app::Game& g) {
    const float s = v.scale, e = kEdge * s, w = kWide * s;
    int staffs = 0;
    if (g.now()) {
        for (size_t h = 0; h < g.now()->headquarters.size(); ++h) staffs += ownStaff(g, int(h));
    }
    // Four signs to a row, a heading above every division's.
    float tall = 0;
    if (g.now()) {
        std::map<int, int> of;
        for (size_t b = 0; b < g.now()->battalions.size(); ++b) if (ownBattalion(g, int(b))) ++of[g.now()->battalions[b].hq];
        for (auto& [h, n] : of) tall += float((n + kAcross - 1) / kAcross) * kTile + (staffs > 1 ? kHead : 0);
    }
    const float top = (kHud + 6) * s;                           // under the buttons
    force_ = {e, top, e + w, top + (80 + std::min(tall, std::max(kTile * 3, v.h * 0.60f / s - 90 - kHud))) * s};
    const float under = aloft_ && g.war && g.front && papers_ && (g.war->season || !g.papers.empty()) ? 56 * s : e;            // below the weather
    diary_ = {v.w - e - w, under, v.w - e, under + std::clamp(v.h * 0.37f, 220 * s, 440 * s)};
    if (aloft_ && g.war && papers_) {                           // what he has ordered stands at its head, and the news keep their room below it
        marches_ = marches(g);
        diary_.y1 = std::min(under + v.h * 0.6f, diary_.y1 + float(std::min<size_t>(marches_.size(), 5)) * 31 * s);
    }
}

// Drawn on the map: a round length near 160 units at the middle of the screen.
void Ui::scaleBar(Paint& p) {
    const float s = p.s;
    const double pixels = 1 / p.metresPerPixel();
    double len = std::pow(10, std::floor(std::log10(160 * s / pixels)));
    for (double k : {5.0, 2.0}) if (len * k * pixels <= 200 * s) { len *= k; break; }
    const float bar = float(len * pixels), x = p.v.w - 28 * s - bar, y = p.v.h - 26 * s;
    p.t.box(x - 1.5f * s, y - 8 * s, x + bar + 1.5f * s, y + 5 * s, alpha(kHalo, 0.85f));
    p.t.box(x, y, x + bar, y + 3 * s, kInk), p.t.box(x, y - 6 * s, x + 2 * s, y, kInk), p.t.box(x + bar - 2 * s, y - 6 * s, x + bar, y, kInk);
    p.type(x + bar / 2, y - 13 * s, len >= 1000 ? say("%.0f km", len / 1000) : say("%.0f m", len), 14, kInk, Centre, kHalo);
}

static std::string weather(const Battle& b) {
    const int far = b.visibility();
    const float light = b.light();
    std::string s = light < 0.05f ? "Night" : b.weather.mist && b.tick < b.weather.clears && far < 5000 ? say("Mist, visibility %d m", (far + 50) / 100 * 100) : light < 0.95f ? (b.tick % 1440 < 720 ? "Dawn" : "Dusk") : far < 8000 ? say("Haze, visibility %d km", (far + 500) / 1000) : "Clear";
    static const char* from[] = {"W", "SW", "S", "SE", "E", "NE", "N", "NW"};              // where the wind comes from, by where it goes
    if (std::abs(b.weather.windX) + std::abs(b.weather.windY) > 5) s += std::string("    Wind ") + from[int(std::lround(std::atan2(float(b.weather.windY), float(b.weather.windX)) / 0.785398f)) & 7];
    return s;
}

// ---- The clock ----------------------------------------------------------------------------------------------------
void Ui::clockSheet(Paint& p, app::Game& g) {
    const float s = p.s, w = kClock * s, x = clockLeft(p), y = -6 * s, h = 48 * s;
    const Rect r{x, y, x + w, y + h};
    p.sheet(r, 1);
    hots_.push_back({r, {}, [this, &g](int d) { speed(g, d); }});
    const Rect stop{x + 8 * s, 6 * s, x + 40 * s, 38 * s};
    if (over(stop)) p.t.box(stop.x0, stop.y0, stop.x1, stop.y1, alpha(kInk, 0.10f));
    const float cx = (stop.x0 + stop.x1) / 2, cy = (stop.y0 + stop.y1) / 2;
    if (g.paused) p.t.line(cx - 6 * s, cy, cx + 8 * s, cy, 18 * s, 0, {kRed});
    else p.t.box(cx - 6 * s, cy - 8 * s, cx - 2 * s, cy + 8 * s, kInk), p.t.box(cx + 2 * s, cy - 8 * s, cx + 6 * s, cy + 8 * s, kInk);
    hots_.push_back({stop, [&g] { g.paused = !g.paused; }, {}, "clock"});
    if (!run_.on) p.type(x + 50 * s, 31 * s, clock(g.minutes()), 24, kInk);        // while the days go by the calendar below has it: quiet.cpp
    const std::string sky = g.now() && !aloft_ ? weather(*g.now()) : "";
    if (run_.on) p.type(x + 50 * s, 29 * s, "Running on", 17, kInk);
    else p.type(x + 128 * s, (sky.empty() ? 28 : 21) * s, campaign::dateOf(int(g.minutes()) / 1440), 14, kFaint);
    if (!sky.empty()) {                                         // it ends where the notches of the speed begin
        float size = 11.5f;
        while (size > 8.5f && p.t.width(sky, {size * s, 0, 0, 0.012f, Text::Sign}) > 128 * s) size -= 0.25f;
        p.sign(x + 129 * s, 35 * s, sky, size, kFaint);
    }
    // Four rising notches: the player's own speed, on the field or on the map. Those that closeness holds back are pale.
    using app::Pace;
    const Pace& c = g.pace;
    const Pace::Why why = c.why();
    int show = -1;
    for (int i = 0; i < 4; ++i) {
        const Rect n{x + (262 + float(i) * 13) * s, 4 * s, x + (275 + float(i) * 13) * s, 40 * s};
        if (over(n)) show = i;
        const bool set = i <= c.notch[c.row()], runs = c.times() > Pace::kWish[c.row()][i] * 0.7 || i == 0;
        p.t.box(n.x0 + 2 * s, (27 - 4.5f * float(i)) * s - 4 * s, n.x1 - 2 * s, 31 * s, set ? alpha(kInk, runs ? 1.0f : 0.42f) : alpha(kInk, over(n) ? 0.30f : 0.13f));
        hots_.push_back({n, [&g, i] { g.pace.set(i); }, [this, &g](int d) { speed(g, d); }, say("speed:%d", i + 1)});
    }
    // How fast it goes, and why: what the clock does by itself must never be a riddle.
    static const char* const reasons[][2] = {{"in battle", "on the map"}, {"slowed: close up", "slowed: close up"}, {"slowed: news", "slowed: news"}, {"locked", "locked"}, {"to the next event", "to the next event"}};
    if (const std::string now = say("clock: %.0f %s", c.times(), reasons[why][c.map]); g.trace && std::fabs(c.times() / paceWas_ - 1) < 1e-4 && now != paceSaid_) g.report(paceSaid_ = now);       // once it has settled
    paceWas_ = c.times();
    const Rect lock{x + 412 * s, 6 * s, x + 440 * s, 38 * s};
    const float mid = x + 363 * s;
    p.type(mid, 20 * s, paceWords(show >= 0 ? Pace::kWish[c.row()][show] : c.times()), 14, show >= 0 ? kFaint : why == Pace::Call ? kRed : kInk, Centre);
    p.sign(mid, 35 * s, show >= 0 ? "at most" : reasons[why][c.map], 11.5f, why == Pace::Call && show < 0 ? kRed : why == Pace::Locked ? kBlue : kFaint, Centre);
    const bool on = c.locked, near = over(lock);
    const uint32_t ink = on ? kBlue : alpha(kInk, near ? 0.75f : 0.35f);
    const float lx = (lock.x0 + lock.x1) / 2, ly = 24 * s, up = on ? 0 : 3 * s;           // a padlock, open or shut
    p.t.box(lx - 6 * s, ly - 1 * s, lx + 6 * s, ly + 8 * s, ink);
    p.t.line(lx - 4 * s, ly - 1 * s, lx - 4 * s, ly - 6 * s - up, 1.8f * s, ink), p.t.line(lx - 4 * s, ly - 6 * s - up, lx + 4 * s, ly - 6 * s - up, 1.8f * s, ink), p.t.line(lx + 4 * s, ly - 6 * s - up, lx + 4 * s, ly - (on ? 1 : 4) * s - up, 1.8f * s, ink);
    hots_.push_back({lock, [this, &g] { lock_(g); }, {}, "lock"});
}
// In words that need no sum: so many times as fast as life, or how long an hour or a day takes.
std::string Ui::paceWords(double times) {
    if (times < 100) return say("%.0f\u00d7", times);
    if (times > 86400 * 1.05) return say("%.0f days/s", times / 86400);
    const double t = (times < 700 ? 3600 : 86400) / times;
    return std::string(times < 700 ? "hour in " : "day in ") + (t >= 95 ? say("%.0f min", t / 60) : say("%.0f s", t));
}

// ---- Order of battle ----------------------------------------------------------------------------------------------
void Ui::forceSheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s);
    const Rect r = force_;
    const Laid laid = lay(p, 2);
    p.sheet(r, 2);
    hots_.push_back({r, {}, [this](int d) { forceTop_ -= d; }});
    const float x = r.x0 + 12 * s;
    std::vector<int> staffs;                                    // of ours: a heading each when there are several
    for (size_t h = 0; h < g.now()->headquarters.size(); ++h) if (ownStaff(g, int(h))) staffs.push_back(int(h));
    std::string title = staffs.size() == 1 ? g.now()->headquarters[size_t(staffs[0])].name : g.place;
    title = title.substr(0, title.find(" ("));
    if (!title.empty() && title[0] >= 'a' && title[0] <= 'z') title[0] = char(title[0] - 32);
    const Rect name{x - 5 * s, r.y0 + 8 * s, x + p.t.width(title, {16 * s, 0, 0, 0, Text::Typewriter}) + 5 * s, r.y0 + 32 * s};       // what it is all for
    if (over(name)) p.t.box(name.x0, name.y0, name.x1, name.y1, kWash);
    hots_.push_back({name, [this] { briefing_ = !briefing_; }, {}, "brief"});
    p.title(x, r.y0 + 27 * s, title, 23, briefing_ ? kBlue : kInk, r.x1 - x - 40 * s);
    p.t.box(x, r.y0 + 34 * s, r.x1 - 12 * s, r.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float gx = r.x1 - 12 * s;
    for (int i = 9; i >= 1; --i) {                              // control groups, as tabs
        std::erase_if(groups_[i], [&](int c) { return g.before()->companies[size_t(c)].gone(); });
        if (groups_[i].empty()) continue;
        Rect tab{gx - 14 * s, r.y0 + 12 * s, gx, r.y0 + 29 * s};
        bool on = groups_[i] == g.selected;
        p.t.frame(tab.x0, tab.y0, tab.x1, tab.y1, l, alpha(kInk, 0.5f));
        if (on || over(tab)) p.t.box(tab.x0, tab.y0, tab.x1, tab.y1, alpha(kBlue, on ? 0.35f : 0.15f));
        p.sign((tab.x0 + tab.x1) / 2, tab.y1 - 4.5f * s, say("%d", i), 12, kInk, Centre);
        hots_.push_back({tab, [this, &g, i] { select(g, groups_[i], false); }, {}, say("group:%d", i)});
        gx -= 18 * s;
    }
    const int open = openBattalion(g);
    float y = r.y0 + 38 * s;
    // Rows: a staff's heading, or up to four of its battalions.
    struct Row { int staff = -1; std::vector<int> battalions; };
    std::vector<Row> rows;
    auto fill = [&](int hq) {
        std::vector<int> all;
        for (int b = 0; b < int(g.now()->battalions.size()); ++b) if (ownBattalion(g, b) && (g.now()->battalions[size_t(b)].hq == hq || (hq < 0 && g.now()->battalions[size_t(b)].hq < 0))) all.push_back(b);
        if (all.empty()) return;
        if (staffs.size() > 1) rows.push_back({hq, {}});
        for (size_t i = 0; i < all.size(); i += kAcross) rows.push_back({-1, {all.begin() + long(i), all.begin() + long(std::min(all.size(), i + kAcross))}});
    };
    for (int h : staffs) fill(h);
    fill(-1);
    const float bottom = r.y1 - 34 * s;
    auto high = [&](const Row& w) { return (w.battalions.empty() ? kHead : kTile) * s; };
    float all = 0, after = 0;
    for (auto& w : rows) all += high(w);
    int most = int(rows.size());                                // how far one may scroll: until the last row is in sight
    while (most > 0 && (after += high(rows[size_t(most) - 1])) <= bottom - y + 1) --most;
    forceTop_ = std::clamp(forceTop_, 0, most);
    if (all > bottom - y + 1) {                                 // how much there is above and below
        float above = 0, seen = 0;
        for (int i = 0; i < forceTop_; ++i) above += high(rows[size_t(i)]);
        seen = bottom - y;
        p.t.box(r.x1 - 4 * s, y + seen * above / all, r.x1 - 2 * s, y + seen * std::min(1.0f, (above + seen) / all), alpha(kInk, 0.35f));
    }
    const Rect foot{r.x0 + 12 * s, r.y1 - 28 * s, r.x1 - 12 * s, r.y1 - 7 * s};
    if (const auto* f = battle(g)) {                            // who gives the orders; the battle goes on either way
        const bool mine = f->mine;
        if (!ownFight(g, *f) && g.war && !f->ours.empty()) p.sign(foot.x0, foot.y1 - 6 * s, "Fought by the " + g.war->nations[g.war->units[size_t(f->ours[0])].nation].name, 13, kFaint);       // friends: one may look on
        else button(p, foot, mine ? "Hand back command" : "Take command", 0, false, [&g, key = f->key, mine] { g.commands.push_back({key, !mine}); g.report(mine ? "command given back" : "command taken"); }, mine ? kInk : kBlue, mine ? "handover" : "takeover");
    } else button(p, foot, "Hand back the battle", 0, false, [this, &g] { g.handOver = lead_.handed = true; }, kInk, "handover");
    const float wide = (r.x1 - r.x0 - 14 * s) / kAcross;
    for (int at = forceTop_; at < int(rows.size()) && y + high(rows[size_t(at)]) <= bottom + 1; y += high(rows[size_t(at)]), ++at) {
        const Row& w = rows[size_t(at)];
        if (w.battalions.empty()) {
            const std::string& of = w.staff >= 0 ? g.now()->headquarters[size_t(w.staff)].name : g.place;
            p.sign(x, y + 15 * s, of.substr(0, of.find(" (")), 12.5f, kFaint);
            continue;
        }
        for (size_t k = 0; k < w.battalions.size(); ++k) tile(p, g, w.battalions[k], {r.x0 + 7 * s + wide * float(k), y, r.x0 + 7 * s + wide * float(k + 1), y + kTile * s}, w.battalions[k] == open);
    }
}
// One battalion: its sign, what it is about, how much of it is left, and a short name. The pointer brings the rest.
void Ui::tile(Paint& p, app::Game& g, int b, Rect t, bool on) {
    const float s = p.s, x = t.x0 + 5 * s, y = t.y0;
    const Battalion& n = g.now()->battalions[size_t(b)];
    if (on) p.t.box(t.x0, t.y0, t.x1, t.y1, kWash);
    else if (over(t)) p.t.box(t.x0, t.y0, t.x1, t.y1, alpha(kInk, 0.07f));
    float share = 0, fine = 0;
    int alive = 0, held = 0, bad = 0, firing = 0;
    sim::Branch kind = Branch::Rifle;
    for (int i : n.companies) {
        const Company& c = g.before()->companies[size_t(i)];
        if (i == n.companies[0]) kind = types[c.type].branch;
        share += strength(c) / float(n.companies.size());
        if (c.gone()) continue;
        ++alive, held += g.now()->companies[size_t(i)].held, bad += c.state == State::Routed || c.state == State::Withdrawing, firing += c.fired;
        fine += float(c.cohesion) / 1000;
    }
    const uint32_t ink = alive ? kInk : alpha(kFaint, 0.6f), blue = kBlue;
    p.unit(x + 11 * s, y + 11 * s, 14 * s, kind, ink, alpha(kPaper, 0));
    const float mx = x + 28 * s, my = y + 11 * s;               // beside the sign: held, giving way, attacking, waiting for its hour, firing
    const Mission m = n.task >= 0 ? n.plan[size_t(n.task)].mission : Mission::Reserve;
    auto next = [&](size_t k, uint32_t c) { if (k < n.plan.size() && n.plan[k].mission == Mission::Attack) p.type(mx - 2 * s, my + 4 * s, clock(n.plan[k].start), 11, c); };
    if (alive && held == alive) p.t.frame(mx + 1 * s, my - 5 * s, mx + 11 * s, my + 5 * s, 1.5f * s, blue), p.t.box(mx + 4 * s, my - 2 * s, mx + 8 * s, my + 2 * s, blue);
    else if (alive && bad * 2 >= alive) p.t.line(mx + 18 * s, my, mx + 9 * s, my, 2.5f * s, 2.5f * s, {kRed}), p.t.line(mx + 10 * s, my, mx, my, 10 * s, 0, {kRed});
    else if (m == Mission::Attack && n.phase == Attacking) p.t.line(mx, my, mx + 10 * s, my, 2.5f * s, 2.5f * s, {blue}), p.t.line(mx + 9 * s, my, mx + 19 * s, my, 10 * s, 0, {blue});
    else if (m == Mission::Attack && n.phase == Forming) next(size_t(n.task), blue);
    else if (m == Mission::Support && firing) p.t.disc(mx + 6 * s, my, 3.5f * s, kRed, 0);
    else if (n.task < 0 || n.phase == Holding) next(size_t(n.task + 1), kFaint);
    const bool weak = share < 0.55f || (alive && fine / float(alive) < 0.5f);
    p.gauge({x, y + 21 * s, t.x1 - 5 * s, y + 27 * s}, share, weak ? kRed : kWell);
    std::string name = tiny(Words::bare(g, n));
    float size = 12;                                            // a long name in a smaller hand, before anything is cut off
    while (size > 10 && p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) > t.x1 - x - 1 * s) size -= 0.5f;
    while (name.size() > 3 && p.t.width(name, {size * s, 0, 0, 0.012f, Text::Sign}) > t.x1 - x - 1 * s) chop(name);
    p.sign(x, y + 39 * s, name, size, ink);
    if (drafts_.count(b)) p.t.box(t.x0, t.y0 + 3 * s, t.x0 + 3 * s, t.y1 - 3 * s, kRed);          // changed and not approved
    hots_.push_back({t, [this, &g, b] {
        const bool add = (mod_ & SDL_KMOD_SHIFT) != 0;
        if (!add && openBattalion(g) == b) {                    // a second time: go there
            double cx = 0, cy = 0, k = 0;
            for (int i : g.selected) { Spot q = where(g, i); cx += q.x, cy += q.y, ++k; }
            if (k > 0) g.lookAt(cx / k, cy / k);
        }
        selectBattalion(g, b, add), stay();
    }, [this](int d) { forceTop_ -= d; }, "row:" + n.name});
    if (over(t)) pointed_ = b, hint_ = Words::bare(g, n) + ": " + words_.doing(g, n);
}

// ---- What is selected ---------------------------------------------------------------------------------------------
void Ui::buttons(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, gap = 4 * s;
    const bool can = !able(g).empty();
    bool held = false;
    for (int i : g.selected) held |= g.now()->companies[size_t(i)].held;
    if (const int b = openBattalion(g); b >= 0) held |= g.now()->battalions[size_t(b)].held;
    const float w = (r.x1 - r.x0 - gap * 4) / 5;
    auto at = [&](int i, float n = 1) { return Rect{r.x0 + float(i) * (w + gap), r.y0, r.x0 + float(i) * (w + gap) + w * n, r.y1}; };
    auto f = [&](std::function<void()> c) { return can ? c : std::function<void()>{}; };
    button(p, at(0), "Move", 'm', tool_ == Tool::Move, f([this] { tool_ = Tool::Move; }), kBlue);
    button(p, at(1), "Attack", 't', tool_ == Tool::Attack, f([this] { tool_ = Tool::Attack; }), kBlue);
    button(p, at(2), "Hold", 'h', false, f([this, &g] { halt(g); }), kBlue);
    button(p, at(3), "Back", 'b', false, f([this, &g] { fallBack(g); }), kBlue);
    button(p, at(4), "Release", 'l', false, held ? std::function<void()>([this, &g] { release(g); }) : std::function<void()>{}, kBlue);
}

void Ui::unitSheet(Paint& p, app::Game& g) {
    if (g.selected.size() == 1) companySheet(p, g, g.selected[0]);
    else groupSheet(p, g);
}

void Ui::companySheet(Paint& p, app::Game& g, int i) {
    const Company& c = g.before()->companies[size_t(i)];        // the minute that has been seen: a loss is not written down before it happens
    const CompanyType& t = types[c.type];
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s;
    int lines = 1;
    for (int k = 0; k < kKinds; ++k) lines += t.vehicles[k].vehicle >= 0;
    for (int k = 0; k < kGroups; ++k) lines += t.group[k].weapon >= 0;
    auto words = p.wrap(words_.doing(g, c), 13.5f, w - 24 * s);
    const float h = (56 + float(words.size()) * 16 + 10 + float(lines) * 19 + 8 + 3 * 16 + 44) * s, x0 = kEdge * s, y0 = p.v.h - kEdge * s - h;
    unit_ = {x0, y0, x0 + w, y0 + h};
    const Laid laid = lay(p, 3);
    p.sheet(unit_, 3);
    hots_.push_back({unit_, {}, {}});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    float y = y0 + 25 * s;
    p.unit(x + 14 * s, y0 + 27 * s, 20 * s, t.branch, kInk, alpha(kPaper, 0));
    p.type(x + 38 * s, y, Words::bare(g, c), 17);
    std::string of = c.battalion >= 0 && g.now()->battalions[size_t(c.battalion)].hq >= 0 ? g.now()->headquarters[size_t(g.now()->battalions[size_t(c.battalion)].hq)].name : "";
    of = of.substr(0, of.find(" ("));
    if (size_t i = of.find("Division"); i != std::string::npos) of.replace(i, 8, "Div");
    of = capital(t.name) + (of.empty() ? "" : ", " + of);
    while (of.size() > 4 && p.t.width(of, {12.5f * s, 0, 0, 0.012f, Text::Sign}) > w - 64 * s) chop(of);
    p.sign(x + 38 * s, y + 16 * s, of, 12.5f, kFaint);
    if (g.now()->companies[size_t(i)].held) p.t.frame(r - 11 * s, y0 + 14 * s, r, y0 + 25 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y0 + 17 * s, r - 3 * s, y0 + 22 * s, kBlue);
    y = y0 + 50 * s;
    p.t.box(x, y, r, y + l, alpha(kInk, 0.6f));
    y += 17 * s;
    for (auto& q : words) p.type(x, y, q, 13.5f, kBlue), y += 16 * s;
    y += 6 * s;
    auto row = [&](const std::string& name) { p.sign(x, y, name, 13), p.t.box(x, y + 5 * s, r, y + 5 * s + l, kRule); };
    row("Men");
    p.type(x + 172 * s, y, say("%d", c.men), 13, c.men < c.start * 6 / 10 ? kRed : kInk, Right), p.sign(x + 177 * s, y, say("of %d", c.start), 12, kFaint);
    y += 19 * s;
    for (int k = 0; k < kKinds; ++k) {
        if (t.vehicles[k].vehicle < 0) continue;
        row(capital(sim::vehicles[t.vehicles[k].vehicle].name));
        p.vehicles(x + 98 * s, y - 7 * s, c.running[k], c.broken[k], c.wrecked[k]);
        y += 19 * s;
    }
    for (int k = 0; k < kGroups; ++k) {
        if (t.group[k].weapon < 0) continue;
        const Weapon& weapon = weapons[t.group[k].weapon];
        row(capital(weapon.name));
        p.type(x + 172 * s, y, say("%d", c.arms[k]), 13, c.arms[k] * 10 < t.group[k].count * 6 ? kRed : kInk, Right), p.sign(x + 177 * s, y, say("of %d", t.group[k].count), 12, kFaint);
        const float full = float(c.ammo[k]) / float(weapon.minutes * 10);     // rounds, as a little row of cartridges
        for (int q = 0; q < 7; ++q) {
            const float bx = r - float(7 - q) * 5 * s, on = full * 7 > float(q) + 0.05f ? 1.0f : 0.18f;
            p.t.box(bx, y - 7 * s, bx + 3 * s, y + 1 * s, alpha(full < 0.25f ? kRed : kInk, on)), p.t.line(bx + 1.5f * s, y - 7 * s, bx + 1.5f * s, y - 10 * s, 3 * s, 0, {alpha(full < 0.25f ? kRed : kInk, on)});
        }
        y += 19 * s;
    }
    y += 5 * s;
    auto scale = [&](const char* name, float v, bool bad, uint32_t well = kWell) {
        p.sign(x, y, name, 13), p.gauge({x + 98 * s, y - 8 * s, r, y}, v, bad ? kRed : well), y += 16 * s;
    };
    scale("Cohesion", float(c.cohesion) / 1000, c.cohesion < 600), scale("Suppression", float(c.suppression) / 1000, c.suppression > 400, alpha(kInk, 0.6f)), scale("Dug in", float(c.dug) / 1000, false, alpha(kInk, 0.6f));
    buttons(p, g, {x, y0 + h - 34 * s, r, y0 + h - 11 * s});
}

void Ui::groupSheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s;
    const int open = openBattalion(g);
    const Battle &b = *g.now(), &seen = *g.before();
    const size_t show = std::min<size_t>(g.selected.size(), 10);
    std::string title = open >= 0 ? Words::bare(g, b.battalions[size_t(open)]) : say("%zu companies", g.selected.size());
    int men = 0, start = 0, run = 0, broken = 0, burnt = 0;
    for (int i : open >= 0 ? b.battalions[size_t(open)].companies : g.selected) {
        const Company& c = seen.companies[size_t(i)];
        men += c.men, start += c.start;
        for (int k = 0; k < kKinds; ++k) run += c.running[k], broken += c.broken[k], burnt += c.wrecked[k];
    }
    std::vector<std::string> words;
    if (open >= 0) {
        int held = 0;
        for (int i : g.selected) held += b.companies[size_t(i)].held;
        words = p.wrap(held == int(g.selected.size()) ? "Under your orders." : words_.doing(g, b.battalions[size_t(open)]), 13.5f, w - 24 * s);
    }
    const bool rest = show < g.selected.size();
    const float h = (62 + float(words.size()) * 16 + float(show + rest) * 20 + 48) * s, x0 = kEdge * s, y0 = p.v.h - kEdge * s - h;
    unit_ = {x0, y0, x0 + w, y0 + h};
    const Laid laid = lay(p, 4);
    p.sheet(unit_, 4);
    hots_.push_back({unit_, {}, {}});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    p.title(x, y0 + 27 * s, title, 23, kInk, r - x - 16 * s);
    if (open >= 0 && b.battalions[size_t(open)].held) p.t.frame(r - 11 * s, y0 + 14 * s, r, y0 + 25 * s, 1.5f * s, kBlue);      // it follows a plan of the player's
    std::string sum = say("%d of %d men", men, start);
    if (run + broken + burnt) sum += say("    %d of %d vehicles", run, run + broken + burnt);
    if (broken) sum += say(", %d broken down", broken);
    p.sign(x, y0 + 41 * s, sum, 12, kFaint);
    float y = y0 + 48 * s;
    p.t.box(x, y, r, y + l, alpha(kInk, 0.6f));
    y += 17 * s;
    for (auto& q : words) p.type(x, y, q, 13.5f, kBlue), y += 16 * s;
    for (size_t k = 0; k < show; ++k) {
        const int i = g.selected[k];
        const Company& c = seen.companies[size_t(i)];
        const Rect row{x0 + 5 * s, y - 13 * s, r + 7 * s, y + 7 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        p.unit(x + 9 * s, y - 3 * s, 11 * s, types[c.type].branch, kInk, alpha(kPaper, 0));
        std::string name = shortName(Words::bare(g, c));
        while (name.size() > 4 && p.t.width(name, {13 * s, 0, 0, 0.012f, Text::Sign}) > 104 * s) chop(name);
        p.sign(x + 25 * s, y + 1.5f * s, name, 13);
        const bool bad = c.state != State::Ready;
        if (b.companies[size_t(i)].held) p.t.frame(x + 103 * s, y - 6 * s, x + 110 * s, y + 1 * s, 1.2f * s, kBlue);
        p.type(x + 184 * s, y + 1.5f * s, state(c), 12, bad ? kRed : kInk, Right);
        p.gauge({r - 62 * s, y - 7 * s, r, y + 1 * s}, strength(c), strength(c) < 0.55f ? kRed : kWell);
        hots_.push_back({row, [this, &g, i] { select(g, {i}, false); }, {}, "company:" + c.name});
        y += 20 * s;
    }
    if (rest) p.sign(x + 25 * s, y + 1.5f * s, say("and %zu more", g.selected.size() - show), 12, kFaint);
    buttons(p, g, {x, y0 + h - 34 * s, r, y0 + h - 11 * s});
}

// ---- War diary ----------------------------------------------------------------------------------------------------
void Ui::diarySheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s);
    const Laid laid = lay(p, 5);
    const Rect r = diary_, seen = diaryPaper(p);
    hots_.push_back({seen, {}, [this](int d) { scroll_ = std::clamp(scroll_ + d * 2, 0, std::max(0, int(notes_.size()) - 3)); }});
    const float x = r.x0 + 12 * s, rule = r.x0 + 55 * s;
    p.title(x, r.y0 + 27 * s, choosing_ ? "The clock" : "War diary", 23);
    pageIcon(p, r.x1 - 22 * s, r.y0 + 21 * s, 1, choosing_, [this] { choosing_ = !choosing_; }, "holds");           // a small watch: what may hold the clock
    if (choosing_) { p.t.box(x, r.y0 + 34 * s, r.x1 - 12 * s, r.y0 + 34 * s + l, alpha(kInk, 0.6f)); eventsPage(p, g); return; }
    p.t.box(x, r.y0 + 34 * s, r.x1 - 12 * s, r.y0 + 34 * s + l, alpha(kInk, 0.6f));
    p.t.box(rule, r.y0 + 34 * s, rule + l, seen.y1 - 10 * s, alpha(kRed, 0.35f));
    // The newest at the foot of the page, once it is full.
    std::vector<std::vector<std::string>> written;
    float y = r.y0 + 40 * s;
    int last = std::max(0, int(notes_.size()) - scroll_), first = last;
    while (first > 0) {
        auto lines = p.wrap(notes_[size_t(first) - 1].text, 13, r.x1 - 12 * s - rule - 8 * s);
        const float h = (float(lines.size()) * 16 + 11) * s;
        if (y + h > r.y1 - 10 * s) break;
        written.push_back(std::move(lines)), y += h, --first;
    }
    diaryNeed_ = y - r.y0 + 10 * s;
    if (notes_.empty()) p.sign(x, r.y0 + 54 * s, "Nothing yet.", 14, kFaint), diaryNeed_ = 66 * s;
    for (int k = last - 1; k >= first; --k) {
        const Note& n = notes_[size_t(k)];
        auto& lines = written[size_t(last - 1 - k)];
        const float h = (float(lines.size()) * 16 + 11) * s;
        const Rect row{r.x0 + 5 * s, y - h, r.x1 - 5 * s, y};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        if (k > first) p.t.box(rule + 9 * s, y - h, r.x1 - 12 * s, y - h + l, alpha(kRule, 0.8f));                  // as the diary of the war: each entry by itself
        if (n.mark) p.t.box(rule - 1 * s, y - h + 5 * s, rule + 3 * s, y - 4 * s, n.mark == 2 ? kRed : kBlue);
        p.sign(x, y - h + 17 * s, clock(n.tick), 12.5f, kFaint);
        for (size_t q = 0; q < lines.size(); ++q) p.type(rule + 9 * s, y - h + (17 + 16 * float(q)) * s, lines[q], 13, kInk);
        Spot at = n.at;
        double far = p.v.camera.dist > 9000 ? 6000 : 0;
        hots_.push_back({row, [&g, at, far] { g.lookAt(at.x, at.y, far); }, [this](int d) { scroll_ = std::clamp(scroll_ + d * 2, 0, std::max(0, int(notes_.size()) - 3)); }, say("diary:%d", int(notes_.size()) - k)});
        y -= h;
    }
}

// The sheet of the diary is as long as what is written on it: the map behind it is worth more than empty paper.
Rect Ui::diaryPaper(Paint& p) {
    const float want = std::clamp(diaryNeed_, 66 * p.s, diary_.y1 - diary_.y0);
    diaryShown_ = !moves_ || diaryShown_ <= 0 ? want : diaryShown_ + (want - diaryShown_) * (1 - std::exp(-p.v.dt * 14));
    const Rect r{diary_.x0, diary_.y0, diary_.x1, diary_.y0 + std::max(diaryShown_, want < diaryShown_ ? want : std::min(want, diaryShown_ + 400 * p.s))};
    p.sheet(r, 5);
    return r;
}
// Small signs at the head of a paper that turn its page: 0 a list of losses, 1 a watch, 2 the fights, 3 a flag: other countries, 4 an aircraft, 5 an anchor.
bool Ui::pageIcon(Paint& p, float x, float y, int icon, bool on, std::function<void()> click, const std::string& name) {
    const float s = p.s;
    const Rect r{x - 12 * s, y - 11 * s, x + 12 * s, y + 11 * s};
    if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.10f)), hint_ = name == "losses" ? "Losses" : name == "holds" ? "What slows or pauses the clock" : name == "fights" ? "Battles now" : name == "skies" ? "The air force" : name == "waters" ? "The navy" : "Other countries";
    const uint32_t ground = on ? kBlue : kPaper, ink = on ? kPaper : kInk;
    if (icon == 1) {
        p.t.disc(x, y, 7.5f * s, kInk, 0), p.t.disc(x, y, 6 * s, ground, 0);
        p.t.line(x, y, x, y - 4.5f * s, 1.4f * s, ink), p.t.line(x, y, x + 3.2f * s, y + 1.5f * s, 1.4f * s, ink);
    } else if (icon == 3) {
        if (on) p.t.disc(x, y, 9 * s, ground, 0);
        glyph(p, x, y, Sign::Flag, ink, ground);
    } else if (icon == 5) {                                     // an anchor
        if (on) p.t.disc(x, y, 9 * s, ground, 0);
        p.t.line(x, y - 4 * s, x, y + 6.5f * s, 1.8f * s, ink), p.t.box(x - 3.5f * s, y - 3 * s, x + 3.5f * s, y - 1.4f * s, ink), p.t.disc(x, y - 5.5f * s, 2.2f * s, ground, ink);
        p.t.line(x, y + 6.5f * s, x - 5 * s, y + 3 * s, 1.8f * s, ink), p.t.line(x, y + 6.5f * s, x + 5 * s, y + 3 * s, 1.8f * s, ink), p.t.line(x - 5 * s, y + 3 * s, x - 5.2f * s, y + 0.5f * s, 1.6f * s, ink), p.t.line(x + 5 * s, y + 3 * s, x + 5.2f * s, y + 0.5f * s, 1.6f * s, ink);
    } else if (icon == 4) {
        if (on) p.t.disc(x, y, 9 * s, ground, 0);
        p.t.line(x, y - 7 * s, x, y + 7 * s, 2.6f * s, ink), p.t.box(x - 7.5f * s, y - 3 * s, x + 7.5f * s, y - 0.4f * s, ink), p.t.box(x - 3 * s, y + 4.6f * s, x + 3 * s, y + 6.4f * s, ink);
    } else if (icon == 2) {
        if (on) p.t.disc(x, y, 9 * s, ground, 0);
        p.cross(x, y, 6 * s, 2.2f * s, on ? ink : kRed);
    } else {
        p.t.box(x - 6 * s, y - 7.5f * s, x + 6 * s, y + 7.5f * s, ground), p.t.frame(x - 6 * s, y - 7.5f * s, x + 6 * s, y + 7.5f * s, 1.2f * s, kInk);
        p.t.line(x, y - 5 * s, x, y + 5 * s, 1.8f * s, ink), p.t.line(x - 3 * s, y - 1.5f * s, x + 3 * s, y - 1.5f * s, 1.8f * s, ink);
    }
    hots_.push_back({r, std::move(click), {}, name});
    return over(r);
}
void Ui::holdRow(Paint& p, float& y, const char* what, int& level, const std::string& name) {
    static const char* const how[] = {"runs on", "slows", "pauses"};
    const float s = p.s, l = std::max(1.0f, s), x = diary_.x0 + 12 * s, r = diary_.x1 - 12 * s;
    const Rect row{diary_.x0 + 5 * s, y, diary_.x1 - 5 * s, y + 25 * s};
    if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
    p.sign(x, y + 17 * s, what, 13.5f), p.type(r, y + 17 * s, how[level], 13, level == 2 ? kRed : level ? kBlue : kFaint, Right);
    p.t.box(x, y + 25 * s, r, y + 25 * s + l, kRule);
    hots_.push_back({row, [&level] { level = (level + 1) % 3; }, {}, name});
    y += 26 * s;
}
// What may hold the clock, and how firmly.
void Ui::eventsPage(Paint& p, app::Game&) {
    static const char* const what[] = {"An attack goes in", "An objective is taken", "An attack is thrown back", "A company breaks", "An enemy is identified", "A battalion has no task"};
    float y = diary_.y0 + 42 * p.s;
    for (int i = 0; i < kHappenings; ++i) holdRow(p, y, what[i], holds_[i], say("hold:%d", i));
    diaryNeed_ = y - diary_.y0 + 8 * p.s;
}
// Why the clock was held: a slip under it, for a while.
void Ui::telegram(Paint& p, app::Game& g) {
    if (daysSlip(p, g)) return;
    if (wire_.empty() || p.v.time - wiredAt_ > (g.paused ? 60 : 9) || (wireOpens_ == Nothing && int(g.minutes()) > wireTick_ + (aloft_ ? 600 : 15))) return;
    const float s = p.s, room = p.v.w - 2 * (army_.x1 + 60 * s) - 44 * s;           // between the papers at the sides
    std::vector<std::string> head = p.wrap(wire_, 14, std::max(260 * s, room)), under;
    for (std::string rest = wireSays_; !rest.empty();) {        // the smaller line below, broken at words
        size_t n = rest.size();
        while (n && p.t.width(rest.substr(0, n), {13 * s, 0, 0, 0.012f, Text::Sign}) > std::max(260 * s, room)) if (const size_t k = rest.rfind(' ', n - 1); k == std::string::npos || !k) break; else n = k;
        under.push_back(rest.substr(0, n)), rest = n < rest.size() ? rest.substr(n + 1) : "";
    }
    float w = 0;
    for (auto& q : head) w = std::max(w, p.t.width(q, {14 * s, 0, 0, 0, Text::Typewriter}));
    for (auto& q : under) w = std::max(w, p.t.width(q, {13 * s, 0, 0, 0.012f, Text::Sign}));
    w += 44 * s;
    const float x = std::floor(p.v.w / 2 - w / 2);
    const Rect r{x, 50 * s + under_, x + w, (76 + 17 * float(head.size() + under.size() - 1)) * s + under_};
    const Laid laid = lay(p, 11);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 10 * s, s, 11);
    if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
    p.t.box(r.x0, r.y0, r.x0 + 4 * s, r.y1, kRed);
    float ty = 68 * s + under_;
    for (auto& q : head) p.type(x + 14 * s, ty, q, 14), ty += 17 * s;
    for (auto& q : under) p.sign(x + 14 * s, ty, q, 13, kBlue), ty += 17 * s;
    const float ax = r.x1 - 20 * s, ay = 63 * s + under_;
    p.t.line(ax, ay, ax + 7 * s, ay, 1.8f * s, kBlue), p.t.line(ax + 6 * s, ay, ax + 13 * s, ay, 8 * s, 0, {kBlue});
    hots_.push_back({r, [this, &g, far = aloft_ ? (p.v.camera.dist > 400e3 ? 250e3 : 0.0) : p.v.camera.dist > 9000 ? 6000.0 : 0.0] {
        wire_.clear();
        if (wireOpens_ == DayReport) day_ = true;
        else if (wireOpens_ == MorningPaper) morning_ = true;
        else if (wireOpens_ == EndPaper) end_ = true;
        else if (wireOpens_ == BuildingPage) worksOpen(g, wirePage_);
        else if (wireOpens_ == LabPage) labOpen(g);
        else if (wireOpens_ == LandPage) openLand(g, wireLand_);
        else if (wireOpens_ == TablePage) seat_.aside = false;
        else if (wireOpens_ == DeskPaper) open_ = wirePaper_, choice_ = -1;
        else if (wireOpens_ == StaffPaper && asking_ >= 0) {
            g.formations = {app::Game::kStaffKey + asking_};
            if (const Base b = base(g, asking_); b.divisions) g.lookAt(b.at.x, b.at.y, std::clamp(double(far > 0 ? far : 500e3), 250e3, 700e3));
        }
        else if (wireAt_.x != 0 || wireAt_.y != 0) g.lookAt(wireAt_.x, wireAt_.y, far);
    }, {}, "wire"});
}

// ---- A battalion's orders -----------------------------------------------------------------------------------------
void Ui::planSheet(Paint& p, app::Game& g) {
    const int b = openBattalion(g);
    const Battalion& n = g.now()->battalions[size_t(b)];
    const Plan l = plan(g, b);                                  // a copy: buttons may change it while it is drawn
    const bool changed = drafts_.count(b) > 0, chosen = task_ >= 0 && task_ < int(l.size()) && !locked(g, b, task_);
    const Line* t = chosen ? &l[size_t(task_)] : nullptr;
    const bool attack = t && t->mission == Mission::Attack;
    const float s = p.s, line = std::max(1.0f, s), w = kWide * s;
    const float h = (46 + float(l.size()) * 23 + (chosen ? (attack ? 4 : 2) * 25 + 12 : 0) + 78) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    slip_ = {x1 - w, y1 - h, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Orders", 23), p.sign(r, slip_.y0 + 26 * s, Words::bare(g, n), 13, kFaint, Right);
    float y = slip_.y0 + 34 * s;
    p.t.box(x, y, r, y + line, alpha(kInk, 0.6f));
    y += 6 * s;
    for (int i = 0; i < int(l.size()); ++i) {
        const Line& k = l[size_t(i)];
        const bool past = locked(g, b, i), now = i == n.task && !past && !k.cued;
        const Rect row{slip_.x0 + 5 * s, y, x1 - 5 * s, y + 22 * s};
        if (i == task_ && !past) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        else if (!past && over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        const uint32_t ink = past ? alpha(kFaint, 0.8f) : now ? kBlue : kInk;
        if (!k.cued) p.type(x, y + 15 * s, clock(k.start), 13, ink);
        else p.type(x, y + 15 * s, "if", 13, ink), k.cue.when == Cue::Enemy ? p.t.disc(x + 26 * s, y + 11 * s, 4 * s, kRed, 0) : p.unit(x + 27 * s, y + 11 * s, 9 * s, Branch::Tank, k.cue.when == Cue::Taken ? kBlue : kRed, alpha(kPaper, 0));
        std::string what = std::string(kMissions[std::min<size_t>(size_t(k.mission), 5)]) + "  " + words_.near(g, k.x, k.y);
        const float room = r - x - 46 * s;                      // cut to one line
        while (what.size() > 4 && p.t.width(what, {13 * s, 0, 0, 0.012f, Text::Sign}) > room) chop(what);
        p.sign(x + 46 * s, y + 15 * s, what, 13, ink);
        if (past) p.t.box(x - 2 * s, y + 11 * s, std::min(r, x + 48 * s + p.t.width(what, {13 * s, 0, 0, 0.012f, Text::Sign})), y + 11 * s + line, alpha(kInk, 0.5f));
        else hots_.push_back({row, [this, &g, i, k] { if (task_ == i) g.lookAt(g.scene.x + k.x, g.scene.y + k.y); task_ = i; }, {}, say("line:%d", i + 1)});
        y += 23 * s;
    }
    if (chosen) {
        y += 6 * s;
        auto field = [&](const char* name, std::string value, std::function<void(int)> change, bool bad = false, bool wide = false) {
            const float px = wide ? r - 48 * s : x + 170 * s;
            const Rect f{wide ? x + 84 * s : x + 98 * s, y, px - 6 * s, y + 21 * s};
            p.sign(x, y + 15 * s, name, 13, kFaint);
            while (value.size() > 3 && p.t.width(value, {(wide ? 12 : 14) * s, 0, 0, 0, Text::Typewriter}) > f.x1 - f.x0) chop(value);
            p.t.box(f.x0, f.y1 - 2 * s, f.x1, f.y1 - 2 * s + line, alpha(kInk, 0.5f));
            p.type((f.x0 + f.x1) / 2, y + 15 * s, value, wide ? 12 : 14, bad ? kRed : kInk, Centre);
            hots_.push_back({f, {}, change});
            const std::string id = std::string("field:") + name;
            button(p, {px, y + 1 * s, px + 22 * s, y + 20 * s}, "-", 0, false, change ? std::function<void()>([change] { change(-1); }) : std::function<void()>{}, kInk, id + "-");
            button(p, {px + 26 * s, y + 1 * s, px + 48 * s, y + 20 * s}, "+", 0, false, change ? std::function<void()>([change] { change(1); }) : std::function<void()>{}, kInk, id + "+");
            y += 25 * s;
        };
        const float top = y;
        const int soon = n.arrives >= 0 && !changed ? n.arrives : earliest(g, b);
        const bool begun = !t->cued && task_ == n.task && (n.phase != Forming || !attack) && !changed;
        static const char* const kinds[] = {"Time", "Enemy", "Taken", "Stopped"};
        const float kw = (r - 26 * s - x) / 4;
        for (int i = 0; i < 4; ++i)                             // what it waits for
            button(p, {x + float(i) * kw, y + 1 * s, x + float(i + 1) * kw - 3 * s, y + 20 * s}, kinds[i], 0, t->cued ? int(t->cue.when) == i - 1 : i == 0, begun ? std::function<void()>{} : [this, &g, i] { setCue(g, i - 1); }, kBlue);
        y += 25 * s;
        if (!t->cued) field(attack ? "Attack at" : "From", clock(t->start), begun ? std::function<void(int)>{} : [this, &g](int d) { shiftTime(g, false, d * 5); }, changed && t->start < soon);
        else if (t->cue.when == Cue::Enemy) field("Enemy at", words_.near(g, t->cue.x, t->cue.y), [this, &g](int d) {
            int k = openBattalion(g);
            if (k >= 0 && task_ >= 0 && task_ < int(plan(g, k).size())) { int& v = draft(g, k)[size_t(task_)].cue.reach; v = std::clamp(v + d * 100, 200, 2000); }
        }, false, true);
        else field(t->cue.when == Cue::Taken ? "After success of" : "After failure of", t->cue.battalion >= 0 ? shortName(Words::bare(g, g.now()->battalions[size_t(t->cue.battalion)])) : "", [this, &g](int d) {
            int k = openBattalion(g), all = int(g.now()->battalions.size());
            if (k < 0 || task_ < 0 || task_ >= int(plan(g, k).size())) return;
            int& v = draft(g, k)[size_t(task_)].cue.battalion;
            do v = (v + d + all) % all; while (v == k || !ownBattalion(g, v));
        }, false, true);
        if (attack) {
            field(t->cued ? "For" : "Until", t->cued ? say("%d:%02d", t->end / 60, t->end % 60) : clock(t->end), [this, &g](int d) { shiftTime(g, true, d * 5); });
            field("Front", say("%d m", t->width), [this, &g](int d) {
                int k = openBattalion(g);
                if (k >= 0 && task_ >= 0 && task_ < int(plan(g, k).size())) { int& v = draft(g, k)[size_t(task_)].width; v = std::clamp((v / 100 + d) * 100, 300, 4000); }
            });
        }
        const Rect cut{r - 22 * s, top + 1 * s, r, top + 20 * s};
        button(p, cut, "", 0, false, [this, &g] { removeTask(g); }, kRed, "button:Strike");
        p.cross((cut.x0 + cut.x1) / 2, (cut.y0 + cut.y1) / 2, 4 * s, 1.6f * s, kRed);
        y += 6 * s;
    }
    y += 6 * s;
    const float gap = 4 * s, bw = (r - x - gap * 2) / 3;
    const Tool tools[] = {Tool::PlanAttack, Tool::PlanHold, Tool::PlanReserve};
    const char* names[] = {"+ Attack", "+ Hold", "+ Reserve"};
    for (int i = 0; i < 3; ++i) {
        Tool k = tools[i];
        button(p, {x + float(i) * (bw + gap), y, x + float(i) * (bw + gap) + bw, y + 23 * s}, names[i], 0, tool_ == k, [this, k] { tool_ = tool_ == k ? Tool::None : k; }, kBlue);
    }
    y += 34 * s;
    if (changed) {
        const Rect ok{x, y, x + 150 * s, y + 28 * s};
        const bool on = over(ok);
        p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, on ? 0.18f : 0.07f));
        p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, line, alpha(kRed, 0.7f));
        p.type((ok.x0 + ok.x1) / 2, y + 19 * s, "Issue orders", 16, kRed, Centre);
        hots_.push_back({ok, [this, &g] { approve(g); }, {}, "button:Approve"});
        p.type(ok.x1 + 8 * s, y + 19 * s, clock(earliest(g, b)), 13, kRed);
        button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this, b] { drafts_.erase(b); });
    } else if (n.arrives >= 0) {                                // on its way
        p.t.line(x, y + 14 * s, x + 40 * s, y + 14 * s, 1.6f * s, 1.6f * s, {kBlue, 0, 0, 7 * s, false}), p.t.line(x + 40 * s, y + 14 * s, x + 50 * s, y + 14 * s, 9 * s, 0, {kBlue});
        p.type(x + 58 * s, y + 19 * s, "arrives at " + clock(n.arrives), 13, kBlue);
    } else p.t.frame(x, y, x + 150 * s, y + 28 * s, line, alpha(kFaint, 0.3f)), p.type(x + 75 * s, y + 19 * s, "Issue orders", 16, alpha(kFaint, 0.35f), Centre);
}

void Ui::fireSheet(Paint& p, app::Game& g) {
    const auto l = guns(g);
    const size_t show = std::min<size_t>(l.size(), 9);
    const bool chosen = fire_ >= 0 && fire_ < int(l.size());
    const float s = p.s, line = std::max(1.0f, s), w = kWide * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    const float h = (46 + float(show) * 23 + (chosen ? 2 * 25 + 12 : 0) + 42) * s;
    slip_ = {x1 - w, y1 - h, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Artillery plan", 23);
    float y = slip_.y0 + 34 * s;
    p.t.box(x, y, r, y + line, alpha(kInk, 0.6f));
    y += 6 * s;
    for (size_t i = 0; i < show; ++i) {
        const FireTask& f = l[i];
        const Rect row{slip_.x0 + 5 * s, y, x1 - 5 * s, y + 22 * s};
        if (int(i) == fire_) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        const uint32_t ink = f.start <= g.now()->tick ? kRed : kInk;
        p.type(x, y + 15 * s, clock(f.start), 13, ink);
        p.sign(x + 46 * s, y + 15 * s, std::string(f.smoke ? "Smoke  " : "Shells  ") + words_.near(g, f.x, f.y), 13, ink);
        hots_.push_back({row, [this, &g, i, f] { if (fire_ == int(i)) g.lookAt(g.scene.x + f.x, g.scene.y + f.y); fire_ = int(i); }, {}, say("fire:%zu", i + 1)});
        y += 23 * s;
    }
    if (chosen) {
        y += 6 * s;
        const FireTask& f = l[size_t(fire_)];
        for (int k = 0; k < 2; ++k) {
            const Rect at{x + 98 * s, y, x + 164 * s, y + 21 * s};
            const bool live = k || f.start > g.now()->tick;
            p.sign(x, y + 15 * s, k ? "Until" : "From", 13, kFaint), p.type((at.x0 + at.x1) / 2, y + 15 * s, clock(k ? f.end : f.start), 14, kInk, Centre);
            p.t.box(at.x0, at.y1 - 2 * s, at.x1, at.y1 - 2 * s + line, alpha(kInk, 0.5f));
            auto shift = [this, &g, k, live](int d) { if (live) shiftFire(g, k, d * 5); };
            hots_.push_back({at, {}, shift});
            for (int d : {-1, 1}) button(p, {x + (d < 0 ? 170 : 196) * s, y + 1 * s, x + (d < 0 ? 192 : 218) * s, y + 20 * s}, d < 0 ? "-" : "+", 0, false, live ? std::function<void()>([shift, d] { shift(d); }) : std::function<void()>{}, kInk, say("field:%s%c", k ? "Until" : "From", d < 0 ? '-' : '+'));
            if (!k) {
                const Rect cut{r - 22 * s, y + 1 * s, r, y + 20 * s};
                button(p, cut, "", 0, false, [this, &g] { removeTask(g); }, kRed, "button:Strike");
                p.cross((cut.x0 + cut.x1) / 2, (cut.y0 + cut.y1) / 2, 4 * s, 1.6f * s, kRed);
            }
            y += 25 * s;
        }
        y += 6 * s;
    }
    y += 6 * s;
    const float half = (r - x - 4 * s) / 2;
    button(p, {x, y, x + half, y + 23 * s}, "+ Shells", 0, tool_ == Tool::Shells, [this] { tool_ = tool_ == Tool::Shells ? Tool::None : Tool::Shells; }, kBlue);
    button(p, {r - half, y, r, y + 23 * s}, "+ Smoke", 0, tool_ == Tool::Smoke, [this] { tool_ = tool_ == Tool::Smoke ? Tool::None : Tool::Smoke; }, kBlue);
}

// ---- What the staff proposes --------------------------------------------------------------------------------------
void Ui::staffSheet(Paint& p, app::Game& g) {
    const int hq = proposing(g);
    const Headquarters& h = g.now()->headquarters[size_t(hq)];
    const std::vector<Option> l(h.options.begin(), h.options.begin() + long(std::min<size_t>(h.options.size(), 8)));
    option_ = std::clamp(option_, 0, int(l.size()) - 1);
    float low = l[0].score, high = l[0].score;
    for (auto& o : l) low = std::min(low, o.score), high = std::max(high, o.score);
    const float s = p.s, line = std::max(1.0f, s), w = 380 * s, height = (84 + float(l.size()) * 24) * s;
    const float x0 = std::floor(p.v.w / 2 - w / 2), y0 = p.v.h - kEdge * s - height;
    const Laid laid = lay(p, 10);
    p.sheet({x0, y0, x0 + w, y0 + height}, 10);
    hots_.push_back({{x0, y0, x0 + w, y0 + height}, {}, {}});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    p.title(x, y0 + 27 * s, "Choose a plan", 23), p.sign(r, y0 + 26 * s, h.name, 13, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + line, alpha(kInk, 0.6f));
    float y = y0 + 39 * s;
    for (size_t i = 0; i < l.size(); ++i) {
        const Rect row{x0 + 5 * s, y, x0 + w - 5 * s, y + 23 * s};
        if (int(i) == option_) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        p.type(x, y + 16 * s, capital(l[i].name), 13);
        p.gauge({r - 52 * s, y + 8 * s, r, y + 16 * s}, high > low ? 0.15f + 0.85f * (l[i].score - low) / (high - low) : 1, alpha(kInk, 0.75f));       // against each other
        hots_.push_back({row, [this, i] { option_ = int(i); }, {}, say("option:%zu", i + 1)});
        y += 24 * s;
    }
    y = y0 + height - 34 * s;
    button(p, {x, y, x + 120 * s, y + 23 * s}, "Use this plan", 0, false, [this, &g, hq] { g.adopt(hq, size_t(option_)), option_ = 0; }, kRed);
    button(p, {r - 100 * s, y, r, y + 23 * s}, "Decline", 0, false, [this, round = h.rounds] { declined_ = round, option_ = 0; });
}

// ---- The name at the pointer --------------------------------------------------------------------------------------
void Ui::tag(Paint& p, app::Game& g) {
    const float s = p.s;
    std::string a, b;
    uint32_t ink = kInk;
    if (p.v.time - refusedAt_ < 1.8 && !refusal_.empty()) a = refusal_, ink = kRed;
    else if (!hint_.empty()) a = std::exchange(hint_, "");
    else if (aimTag(g, a, b, ink)) {}
    else if (g.hovered >= 0 && !marked(g, g.hovered)) {
        const Company& c = g.before()->companies[size_t(g.hovered)];
        if (own(g, g.hovered)) a = Words::bare(g, c), b = state(c);
        else if (c.side == g.player) a = capital(types[c.type].name), b = "not under your command";
        else if (c.seen >= 600) a = capital(types[c.type].name), b = state(c), ink = kRed;
        else a = "Unidentified", ink = kRed;
    } else if (over_.stand >= 0) otherTag(g, over_, a, b, ink);
    if (a.empty()) return;
    const float wa = p.t.width(a, {14 * s, 0, 0, 0.012f, Text::Sign}), wb = b.empty() ? 0 : p.t.width(b, {12 * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
    float x = std::min(mx_ + 16 * s, p.v.w - wa - wb - 20 * s), y = std::min(my_ + 18 * s, p.v.h - 30 * s);
    if (papers_ && force_.has(mx_, my_) && my_ > force_.y0 + 36 * s) x = force_.x1 + 8 * s, y = my_ - 10 * s;           // beside the tray, not over its signs
    if (g.hovered >= 0 && marked(g, g.hovered) && a.starts_with("Attack")) y += 16 * s;            // below the name at the counter
    p.t.paper(std::floor(x), std::floor(y), std::floor(x + wa + wb + 14 * s), std::floor(y + 21 * s), kPaper, 8 * s, s, 7);
    p.sign(x + 7 * s, y + 15 * s, a, 14, ink);
    if (!b.empty()) p.sign(x + 7 * s + wa + 8 * s, y + 15 * s, b, 12, kFaint);
}

// ---- The end of the day -------------------------------------------------------------------------------------------
void Ui::daySheet(Paint& p, app::Game& g) {
    const scenario::Result& r = result_;
    const float s = p.s, l = std::max(1.0f, s), w = 520 * s, h = 368 * s, x0 = p.v.w / 2 - w / 2, y0 = p.v.h / 2 - h / 2;
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 8);
    p.sheet({x0, y0, x0 + w, y0 + h}, 8);
    const float x = x0 + 32 * s, e = x0 + w - 32 * s, c1 = x0 + 352 * s;
    float y = y0 + 44 * s;
    p.title(x, y, "The day at Mokra", 32), p.type(e, y, campaign::dateOf(g.begins / 1440), 13, kFaint, Right);
    y += 12 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f));
    y += 32 * s;
    std::string line = r.held ? crossed_ ? "We crossed the railway but could not hold it." : "The railway is still in Polish hands." : "We have taken the railway.";
    p.type(x, y, line, 18, r.held ? kRed : kBlue);
    y += 32 * s;
    p.sign(c1, y, "today", 12, kFaint, Right), p.sign(e, y, "1939", 12, kFaint, Right);
    y += 6 * s;
    auto row = [&](const char* name, const std::string& a, const std::string& b) {
        p.t.box(x, y, e, y + l, kRule);
        y += 22 * s;
        p.sign(x, y, name, 14), p.type(c1, y, a, 15, kInk, Right), p.type(e, y, b, 14, kFaint, Right);
        y += 7 * s;
    };
    // The right-hand column: the accounts that src/scenario/battle.cpp is tuned to.
    auto about = [](int n, int to) { return n < to ? say("under %d", to) : say("about %d", (n + to / 2) / to * to); };
    row("Railway at dusk held by", r.held ? "Polish" : "German", "Polish");
    row("Our losses in men", say("%d", r.germanLost), "up to 1,200");
    row("Our tanks out of action", say("%d", r.tanksOut), "50 to over 100");
    row("   of them burnt out", say("%d", r.tanksWrecked), "about 40");
    row("Polish losses in men", about(r.polishLost, 50), "about 500");
    row("Polish field guns taken or lost", say("%d", r.polishGuns), "5");
    p.t.box(x, y, e, y + l, kRule);
    y = y0 + h - 44 * s;
    button(p, {x, y, x + 150 * s, y + 26 * s}, "Fight again", 0, false, [this, &g, &world = p.v.world] {
        if (g.war && !parting(g)) return;                       // the day belongs to a war: that begins again with it, and the one so far is kept
        if (g.war) g.newWar(); else g.startMokra(world);
        day_ = false, g.paused = true, lastTick_ = 1 << 30;
    }, kInk, "day:again");
    button(p, {e - 150 * s, y, e, y + 26 * s}, "Continue", 0, false, [this] { day_ = false; }, kBlue);
}

}  // namespace ui
