// What lies on the table before and beside the war: the front page, saved wars, settings, and decisions of state.
#include "campaign/savefile.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace ui {
using namespace campaign;

// ---- The desk's own part of a save ---------------------------------------------------------------------------------
void Ui::begin(app::Game& g) {
    warBegin(g);
    countries_ = false, page_ = 0, decision_ = -1, attack_ = 0, decided_.clear(), day_ = false;
}
void Ui::save(app::Game&, savefile::File& f) {
    std::ostringstream o;
    o << "camera " << lookX_ << ' ' << lookY_ << ' ' << lookDist_ << "\nmorning " << morningAt_ << "\npoland " << reached_ << ' ' << fell_ << ' ' << endShown_ << "\ndecided";
    for (int i : decided_) o << ' ' << i;
    o << "\n";
    const std::string s = o.str();
    f.parts.push_back({"desk", {s.begin(), s.end()}});
}
bool Ui::load(app::Game& g, const savefile::File& f) {
    begin(g);
    if (const savefile::Part* p = f.find("desk")) {
        std::istringstream in(std::string(p->bytes.begin(), p->bytes.end()));
        for (std::string line; std::getline(in, line);) {
            std::istringstream w(line);
            std::string what;
            double x = 0, y = 0, d = 0;
            w >> what;
            if (what == "camera" && w >> x >> y >> d) g.lookAt(x, y, std::clamp(d, 300.0, 6e6));
            if (what == "morning") w >> morningAt_;
            if (what == "poland") w >> reached_ >> fell_ >> endShown_;
            if (what == "decided") for (int i; w >> i;) decided_.push_back(i);
        }
    }
    begun_ = true, menu_ = NoPage, saidSaved_.clear(), arrived_ = g.battles;
    return true;
}

std::string Ui::summary(const app::Game& g) const {
    const int m = int(g.minutes());
    std::string s = dateOf(m / 1440) + say(", %02d:%02d", m / 60 % 24, m % 60);
    const News* best = nullptr;                                 // what one remembers of these days
    for (auto& n : news_) if (n.hour > int(g.minutes() / 60) - 60 && (!best || n.weight >= best->weight)) best = &n;
    if (g.now()) return s + ", at " + g.place;
    return best ? s + ", " + best->text : s;
}
void Ui::autosave(app::Game& g, const std::string& name) {
    std::string error;
    if (begun_ && !g.folder().empty() && !g.save(name, summary(g), error)) refusal_ = "Not saved: " + error, refusedAt_ = -1;
}

// ---- Settings: kept beside the saves -----------------------------------------------------------------------------------
static std::string settingsFile(const app::Game& g) { return g.folder().empty() ? "" : g.folder() + "/settings.txt"; }
static SDL_Window* window() {
    int n = 0;
    SDL_Window** all = SDL_WasInit(SDL_INIT_VIDEO) ? SDL_GetWindows(&n) : nullptr;
    SDL_Window* w = n ? all[0] : nullptr;
    SDL_free(all);
    return w;
}
void Ui::readSettings(app::Game& g) {
    std::ifstream in(settingsFile(g));
    std::string what;
    for (float v; in >> what >> v;) {
        if (what == "master") sound::master(v);
        for (int i = 0; i < int(sound::Bus::Count); ++i) if (what == say("volume%d", i)) sound::volume(sound::Bus(i), v);
        if (what == "paper") g.paper = std::clamp(v, 0.7f, 1.6f);
        if (what == "screen" && v > 0) if (SDL_Window* w = window()) SDL_SetWindowFullscreen(w, true);
        if (what == "morning") morningAt_ = int(v);
        for (int i = 0; i < kWarHappenings; ++i) if (what == say("warhold%d", i)) warHolds_[i] = std::clamp(int(v), 0, 2);
        for (int i = 0; i < kHappenings; ++i) if (what == say("hold%d", i)) holds_[i] = std::clamp(int(v), 0, 2);
    }
}
void Ui::writeSettings(const app::Game& g) const {
    if (g.folder().empty()) return;
    std::error_code e;
    std::filesystem::create_directories(g.folder(), e);
    std::ofstream o(settingsFile(g));
    o << "master " << sound::master() << "\npaper " << g.paper << "\nmorning " << morningAt_ << "\n";
    for (int i = 0; i < int(sound::Bus::Count); ++i) o << "volume" << i << ' ' << sound::volume(sound::Bus(i)) << "\n";
    if (SDL_Window* w = window()) o << "screen " << ((SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN) != 0) << "\n";
    for (int i = 0; i < kWarHappenings; ++i) o << "warhold" << i << ' ' << warHolds_[i] << "\n";
    for (int i = 0; i < kHappenings; ++i) o << "hold" << i << ' ' << holds_[i] << "\n";
}

static std::string the(const std::string& name) { return name.starts_with("United ") || name.starts_with("Soviet ") || name == "Netherlands" ? "the " + name : name; }
static void overPoland(app::Game& g) {
    double x, y;
    map::project(20.0, 51.9, x, y);
    g.lookAt(x, y, 1.15e6);
}
// ---- The front page, which is also the menu ---------------------------------------------------------------------------------
bool Ui::menuKey(int k, app::Game& g) {
    if (k == SDLK_ESCAPE) {
        if (menu_ == Settings) writeSettings(g);
        if (menu_ != Menu) menu_ = Menu;
        else if (begun_) menu_ = NoPage;
    }
    if (k == SDLK_Q && menu_ == Menu) autosave(g, "auto-left"), g.quit = true;
    return k != SDLK_F11 && k != SDLK_F1;
}
void Ui::menuSheet(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s), w = 460 * s, h = (menu_ != Menu ? 430 : begun_ ? 380 : 340) * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, begun_ ? 80 : 40));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 14);
    const float x = x0 + 36 * s, e = x0 + w - 36 * s;
    float y = y0 + 58 * s;
    const bool menu = menu_ == Menu;
    p.type(x, y, menu ? begun_ ? "The war stands still" : "The War in Europe" : menu_ == Saves ? "Saved wars" : "Settings", menu && !begun_ ? 30 : 24);
    if (menu) p.sign(x, y + 21 * s, begun_ ? dateOf(int(g.minutes()) / 1440) : "from 1 September 1939", 14, kFaint);
    y += 36 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 14 * s;
    if (!saidSaved_.empty() && saidSaved_ != "saved" && menu_ != Settings) {
        std::string t = saidSaved_;
        while (t.size() > 4 && p.t.width(t, {12.5f * s, 0, 0, 0.012f, Text::Sign}) > e - x - (menu ? 0 : 120) * s) chop(t);
        p.sign(x, y0 + h - (menu ? 12 : 30) * s, t, 12.5f, kRed);
    }
    const Rect body{x, y, e, y0 + h - 60 * s};
    if (menu_ == Saves) savesPage(p, g, body);
    if (menu_ == Settings) settingsPage(p, g, body);
    if (!menu) {
        button(p, {e - 110 * s, y0 + h - 48 * s, e, y0 + h - 22 * s}, "Back", 0, false, [this, &g] { if (menu_ == Settings) writeSettings(g); menu_ = Menu; }, kBlue);
        return;
    }
    auto item = [&](const char* word, const std::string& small, std::function<void()> click, uint32_t ink = kInk) {
        const Rect r{x - 10 * s, y, e + 10 * s, y + 40 * s};
        const bool live = bool(click);
        if (live && r.has(mx_, my_)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        p.type(x, y + 27 * s, word, 18, live ? ink : alpha(kFaint, 0.5f));
        std::string t = small;
        while (t.size() > 4 && p.t.width(t, {12.5f * s, 0, 0, 0.012f, Text::Sign}) > e - x - 150 * s) chop(t);
        p.sign(e, y + 26 * s, t, 12.5f, kFaint, Right);
        hots_.push_back({r, std::move(click), {}, std::string("menu:") + word});
        y += 42 * s;
    };
    if (saved_.empty() && savesTop_ == 0) saved_ = g.saved(), savesTop_ = 1;                // looked up once, when the page opens
    auto open = [this, &g](const std::string& path) {
        std::string error;
        if (g.load(path, error)) sound::play(sound::Cue::Paper);
        else saidSaved_ = "It cannot be opened: " + error;
    };
    if (begun_) item("Carry on", "", [this] { menu_ = NoPage, saved_.clear(), savesTop_ = 0; }, kBlue);
    else item("Continue", saved_.empty() ? "" : saved_[0].line, saved_.empty() ? std::function<void()>{} : [open, path = saved_[0].path] { open(path); }, kBlue);
    item("New war", "", [this, &g] { autosave(g, "auto-left"), begun_ = true, g.newWar(), menu_ = NoPage, saved_.clear(), savesTop_ = 0, overPoland(g), g.front = true; });
    if (begun_) item("Save", saidSaved_ == "saved" ? saidSaved_ : "", g.folder().empty() ? std::function<void()>{} : [this, &g] {
        std::string error;
        long long name = std::time(nullptr);
        while (std::filesystem::exists(g.folder() + say("/war-%lld.war", name))) ++name;             // never over an older one
        const bool ok = g.save(say("war-%lld", name), summary(g), error);
        saidSaved_ = ok ? "saved" : error, saved_.clear(), savesTop_ = 0;
        if (ok) sound::play(sound::Cue::Stamp);
    });
    item("Open", "", saved_.empty() ? std::function<void()>{} : [this] { menu_ = Saves; });
    item("Settings", "", [this] { menu_ = Settings; });
    item("Leave", "", [this, &g] { autosave(g, "auto-left"), writeSettings(g), g.quit = true; }, kRed);
}
void Ui::savesPage(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s);
    const int room = int((r.y1 - r.y0) / (40 * s));
    savesTop_ = std::clamp(savesTop_, 1, std::max(1, int(saved_.size()) - room + 1));
    hots_.push_back({{r.x0 - 20 * s, r.y0, r.x1 + 20 * s, r.y1}, {}, [this](int d) { savesTop_ -= d; }});
    float y = r.y0;
    for (int i = savesTop_ - 1; i < std::min(int(saved_.size()), savesTop_ - 1 + room); ++i) {
        const auto& f = saved_[size_t(i)];
        const Rect row{r.x0 - 8 * s, y, r.x1 + 8 * s, y + 39 * s};
        if (row.has(mx_, my_)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        std::string t = f.line;
        while (t.size() > 4 && p.t.width(t, {13.5f * s, 0, 0, 0, Text::Typewriter}) > r.x1 - r.x0) chop(t);
        p.type(r.x0, y + 17 * s, t, 13.5f);
        const std::time_t when = std::time_t(f.written);
        std::tm tm{};
        localtime_r(&when, &tm);
        char at[64];
        std::strftime(at, sizeof at, "%d %B, %H:%M", &tm);
        p.sign(r.x0, y + 32 * s, std::string(f.path.find("/auto-") != std::string::npos ? "by itself, " : "") + at, 12, kFaint);
        p.t.box(r.x0, y + 39 * s, r.x1, y + 39 * s + l, kRule);
        hots_.push_back({row, [this, &g, path = f.path] {
            std::string error;
            if (!g.load(path, error)) saidSaved_ = "It cannot be opened: " + error;
            else sound::play(sound::Cue::Paper), saved_.clear(), savesTop_ = 0;
        }, [this](int d) { savesTop_ -= d; }, say("save:%d", i + 1)});
        y += 40 * s;
    }
}
void Ui::settingsPage(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s);
    float y = r.y0;
    auto line = [&](const char* name, const std::string& value, float share, std::function<void(int)> change) {
        p.sign(r.x0, y + 19 * s, name, 14);
        if (share >= 0) p.gauge({r.x1 - 210 * s, y + 9 * s, r.x1 - 62 * s, y + 18 * s}, share, alpha(kInk, 0.75f));
        else p.type(r.x1 - 62 * s, y + 19 * s, value, 13.5f, kInk, Right);
        hots_.push_back({{r.x0, y, r.x1, y + 27 * s}, {}, change});
        for (int d : {-1, 1}) button(p, {r.x1 - (d < 0 ? 50 : 24) * s, y + 4 * s, r.x1 - (d < 0 ? 28 : 2) * s, y + 23 * s}, d < 0 ? "-" : "+", 0, false, [change, d] { change(d); }, kInk, std::string("set:") + name + (d < 0 ? "-" : "+"));
        p.t.box(r.x0, y + 28 * s, r.x1, y + 28 * s + l, kRule);
        y += 29 * s;
    };
    auto step = [](float v, int d) { return std::clamp(std::round(v * 10 + float(d)) / 10, 0.0f, 1.0f); };
    line("Sound", "", sound::master(), [step](int d) { sound::master(step(sound::master(), d)); });
    static const char* const bus[] = {"  of battle", "  of the land", "  of the staff room"};
    for (int i = 0; i < int(sound::Bus::Count) && i < 3; ++i) line(bus[i], "", sound::volume(sound::Bus(i)), [step, i](int d) { sound::volume(sound::Bus(i), step(sound::volume(sound::Bus(i)), d)); if (i == 2) sound::play(sound::Cue::Paper); });
    line("Size of papers and counters", say("%d %%", int(g.paper * 100 + 0.5f)), -1, [&g](int d) { g.paper = std::clamp(std::round(g.paper * 20 + float(d)) / 20, 0.7f, 1.6f); });
    SDL_Window* w = window();
    const bool full = w && (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN);
    line("Full screen", full ? "yes" : "no", -1, [w, full](int) { if (w) SDL_SetWindowFullscreen(w, !full); });
    line("Morning report", morningAt_ < 0 ? "never" : say("%02d:00", morningAt_), -1, [this](int d) { morningAt_ = (morningAt_ + 1 + d + 25) % 25 - 1; });
}

// ---- Decisions of state -------------------------------------------------------------------------------------------------------
void Ui::decisions(app::Game& g) {
    if (!g.front || decision_ >= 0 || menu_) return;            // a scripted game goes as history went
    for (auto& d : g.war->decisions()) {
        if (d.taken || d.refused || d.hour - g.war->hour > 14 * 24 || std::find(decided_.begin(), decided_.end(), d.turn) != decided_.end()) continue;
        decision_ = d.turn, g.paused = true;
        sound::play(sound::Cue::Paper);
        return;
    }
}
// One paper, two answers. What each of them brings is said as far as our side knows it.
void Ui::decisionSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    if (decision_ >= int(c.timeline.size()) || c.timeline[size_t(decision_)].done) { decision_ = -1; return; }
    const Turn& t = c.timeline[size_t(decision_)];
    const std::string victim = t.against ? c.nations[t.against].name : "";
    const float s = p.s, l = std::max(1.0f, s), w = 560 * s, inner = w - 72 * s;
    std::vector<std::string> body;
    auto add = [&](const std::string& text) { for (auto& q : p.wrap(text, 14.5f, inner)) body.push_back(q); body.push_back(""); };
    std::string what = t.text;
    if (size_t i = what.find(" at "); i != std::string::npos && i + 6 < what.size() && what[i + 6] == ':') what.erase(i, 9);
    if (t.against) {
        int ours = 0, theirs = 0;
        int64_t men = 0, tanks = 0;
        for (auto& u : c.units) if (u.nation == g.nation && !u.gone_()) for (int h = u.hq; h >= 0; h = c.hqs[size_t(h)].parent) if (c.hqs[size_t(h)].stance == Stance::Attack) { ++ours, men += u.men, tanks += u.tanks; break; }
        for (auto& k : c.sightings(g.nation)) theirs += k.nation == t.against;
        add(say("%d divisions stand ready to attack %s, with %s men and %s tanks. We know of %d divisions on the other side.", ours, victim.c_str(), thousands(men / 1000 * 1000).c_str(), thousands(tanks).c_str(), theirs));
        std::string help;
        for (auto& o : c.timeline) if (!o.done && o.what == Turn::War && o.against == g.nation && o.hour < t.hour + 10 * 24) help += (help.empty() ? "" : " and ") + the(c.nations[o.nation].name);
        if (!help.empty()) add(capital(help) + " have promised to stand by " + victim + ".");
        for (auto& o : c.timeline) if (!o.done && o.what == Turn::Enter && o.nation != g.nation && o.against == t.against && !c.enemies(g.nation, o.nation)) add(capital(the(c.nations[o.nation].name)) + " has agreed to take its share.");
    } else add(capital(what) + ".");
    const float h = (190 + float(body.size()) * 19) * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 15);
    const float x = x0 + 36 * s, e = x0 + w - 36 * s;
    float y = y0 + 50 * s;
    p.type(x, y, t.against ? "Attack on " + victim : "For your decision", 24), p.type(e, y, dateOf(c.hour / 24), 13, kFaint, Right);
    p.sign(x, y + 20 * s, "High Command, for signature by " + dateOf(t.hour / 24), 13, kFaint);
    y += 34 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 30 * s;
    for (auto& q : body) p.type(x, y, q, 14.5f), y += 19 * s;
    const Rect ok{x, y0 + h - 58 * s, x + 190 * s, y0 + h - 26 * s};
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, ok.has(mx_, my_) ? 0.18f : 0.07f));
    p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(kRed, 0.7f));
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 21 * s, "Give the order", 16, kRed, Centre);
    auto answer = [this, &g](bool yes) {
        Campaign& k = *g.war;
        const Turn q = k.timeline[size_t(decision_)];
        g.report(std::string("decision ") + (yes ? "yes: " : "no: ") + q.text), decided_.push_back(decision_);
        k.decide(decision_, yes);
        if (!yes && k.hour < 5) {                               // no war: whatever Germany was to do this morning is called off with it, and nobody fights at Mokra
            for (auto& d : k.decisions()) if (d.hour <= 24 && d.turn != decision_) k.decide(d.turn, false), decided_.push_back(d.turn);
            g.leave();
        }
        sound::play(yes ? sound::Cue::Stamp : sound::Cue::Paper);
        decision_ = -1;
    };
    hots_.push_back({ok, [answer] { answer(true); }, {}, "decide:yes"});
    button(p, {e - 150 * s, y0 + h - 55 * s, e, y0 + h - 29 * s}, c.hour < 5 ? "Call it off" : "Not now", 0, false, [answer] { answer(false); }, kInk, "decide:no");
}

// ---- Other countries --------------------------------------------------------------------------------------------------------------
void Ui::countriesPage(Paint& p, app::Game& g, Rect r) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), x = r.x0 + 12 * s;
    std::vector<std::pair<int, int>> rows;                      // order, country
    for (size_t i = 1; i < c.nations.size(); ++i) {
        if (int(i) == g.nation || c.nations[i].name.empty() || c.nations[i].start <= 0) continue;
        rows.push_back({c.enemies(g.nation, uint8_t(i)) ? 0 : c.friends(g.nation, uint8_t(i)) ? 1 : 2, int(i)});
    }
    std::stable_sort(rows.begin(), rows.end(), [&](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : c.nations[size_t(a.second)].start > c.nations[size_t(b.second)].start; });
    float y = r.y0 + 38 * s;
    const int room = std::max(1, int((r.y1 - 4 * s - y) / (22 * s) + 0.01f));
    countryTop_ = std::clamp(countryTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({r, {}, [this](int d) { countryTop_ -= d * 3; }});
    if (int(rows.size()) > room) {                              // where in the list one is
        const float a = r.y0 + 40 * s, b = r.y1 - 6 * s, k = (b - a) / float(rows.size());
        p.t.box(r.x1 - 5 * s, a + k * float(countryTop_), r.x1 - 3 * s, a + k * float(countryTop_ + room), alpha(kInk, 0.35f));
    }
    rows.erase(rows.begin(), rows.begin() + countryTop_);
    for (auto [kind, i] : rows) {
        if (y + 22 * s > r.y1 - 3 * s) break;
        const Nation& n = c.nations[size_t(i)];
        const Rect row{r.x0 + 5 * s, y, r.x1 - 5 * s, y + 22 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        std::string state = kind == 1 ? "with us" : kind == 2 ? "neutral" : n.fallen ? "beaten" : "at war";
        p.sign(x, y + 15.5f * s, n.name, 13.5f, kind == 0 ? kRed : kind == 1 ? kBlue : kInk), p.type(r.x1 - 12 * s, y + 15.5f * s, state, 12, kFaint, Right);
        hots_.push_back({row, [this, &g, i = i, kind = kind] {
            for (auto& t : g.war->ground->cities) if (t.capital && t.country == i) g.lookAt(g.war->ground->mapX(t.cell), g.war->ground->mapY(t.cell), 1.1e6);
            if (kind == 2) attack_ = i;
        }, [this](int d) { countryTop_ -= d * 3; }, "country:" + n.name});
        y += 22 * s;
        p.t.box(x, y - l, r.x1 - 12 * s, y, alpha(kRule, 0.6f));
    }
}
void Ui::attackSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const std::string victim = c.nations[size_t(attack_)].name;
    const float s = p.s, l = std::max(1.0f, s), w = 500 * s, inner = w - 64 * s;
    std::vector<std::string> body;
    auto add = [&](const std::string& text) { for (auto& q : p.wrap(text, 14, inner)) body.push_back(q); };
    int theirs = 0, men = 0;
    for (auto& k : c.sightings(g.nation)) if (k.nation == attack_) ++theirs, men += k.men;
    add(theirs ? say("We know of %d divisions there, about %s men.", theirs, thousands(men).c_str()) : "We know little of its army.");
    body.push_back("");
    bool any = false;
    for (auto& a : c.answers) if (a.war && a.victim == attack_ && (!a.by || a.by == g.nation) && a.nation != g.nation && !c.enemies(a.nation, g.nation) && !c.friends(a.nation, g.nation))
        add(capital(the(c.nations[a.nation].name)) + say(" would be at war with us within %d day%s.", a.days, a.days == 1 ? "" : "s")), any = true;
    if (!any) add("Nobody has given his word to help it.");
    const float h = (156 + float(body.size()) * 18) * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 16);
    const float x = x0 + 32 * s, e = x0 + w - 32 * s;
    p.type(x, y0 + 44 * s, victim, 22), p.sign(e, y0 + 44 * s, "neutral", 13, kFaint, Right);
    p.t.box(x, y0 + 56 * s, e, y0 + 56 * s + l, alpha(kInk, 0.7f));
    float y = y0 + 84 * s;
    for (auto& q : body) p.type(x, y, q, 14), y += 18 * s;
    button(p, {x, y0 + h - 50 * s, x + 150 * s, y0 + h - 24 * s}, "Declare war", 0, false, [this, &g] {
        const Answer a = g.war->declare(g.nation, uint8_t(attack_));
        g.report("declare " + g.war->nations[size_t(attack_)].name + ": " + campaign::words(a));
        if (a != Answer::Yes) refusal_ = capital(campaign::words(a)), refusedAt_ = -1;
        else sound::play(sound::Cue::Stamp);
        attack_ = 0;
    }, kRed);
    button(p, {e - 150 * s, y0 + h - 50 * s, e, y0 + h - 24 * s}, "Leave it in peace", 0, false, [this] { attack_ = 0; }, kBlue, "button:Peace");
}
}  // namespace ui
