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
    // Battles are numbered from the beginning in every war: nothing written about the last one may lie under the same number.
    desks_.clear(), notes_.clear(), drafts_.clear(), known_.clear(), idle_.clear(), selection_.clear(), heard_ = 0;
    for (auto& s : groups_) s.clear();
    battle_ = -2, lastTick_ = -1, arrived_ = -1, want_ = picked_ = landing_ = heardTick_ = -1, extent_ = {}, ids_.clear(), first_.clear(), tableName_.clear(), stood_ = over_ = {}, apart_ = briefed_ = briefing_ = false, brief_ = -1;
    wire_.clear(), wireSays_.clear(), callAt_ = {}, backDist_ = 0, onFrom_ = -1, g.pace.run = 0;
    g.selected.clear(), g.formations.clear(), clashes_.clear(), seen_.clear(), weighedFor_ = -1;
    warBegin(g);
    countries_ = false, page_ = 0, wroteAt_ = -1, open_.clear(), put_.clear(), g.papers.clear(), g.answers.clear(), attack_ = 0, decided_.clear(), day_ = false;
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
    const float s = p.s, l = std::max(1.0f, s), w = (menu_ == Credits ? 680 : 460) * s, h = menu_ == Credits ? std::min(760 * s, p.v.h - 40 * s) : (menu_ != Menu ? 430 : begun_ ? 380 : 340) * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, begun_ ? 80 : 40));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 14);
    const float x = x0 + 36 * s, e = x0 + w - 36 * s;
    float y = y0 + 58 * s;
    const bool menu = menu_ == Menu;
    p.type(x, y, menu ? begun_ ? "The war stands still" : "The War in Europe" : menu_ == Saves ? "Saved wars" : menu_ == Credits ? "Sources and licences" : "Settings", menu && !begun_ ? 30 : 24);
    if (menu) p.sign(x, y + 21 * s, begun_ ? dateOf(int(g.minutes()) / 1440) : "from " + dateOf(g.begins / 1440), 14, kFaint);
    y += 36 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 14 * s;
    if (!saidSaved_.empty() && saidSaved_ != "saved" && menu_ != Settings) {
        std::string t = saidSaved_;
        while (t.size() > 4 && p.t.width(t, {12.5f * s, 0, 0, 0.012f, Text::Sign}) > e - x - (menu ? 0 : 120) * s) chop(t);
        p.sign(x, y0 + h - (menu ? 12 : 30) * s, t, 12.5f, kRed);
    }
    const Rect body{x, y, e, y0 + h - 60 * s};
    if (menu_ == Saves) savesPage(p, g, body);
    if (menu_ == Settings) settingsPage(p, g, body);
    if (menu_ == Credits) creditsPage(p, body);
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
    {                                                           // out of the way, but always there
        const char* word = "Sources and licences";
        const float wide = p.t.width(word, {11.5f * s, 0, 0, 0.012f, Text::Sign});
        const Rect r{e - wide - 4 * s, y0 + h - 24 * s, e + 4 * s, y0 + h - 7 * s};
        p.sign(e, y0 + h - 12 * s, word, 11.5f, r.has(mx_, my_) ? kBlue : kFaint, Right);
        hots_.push_back({r, [this] { menu_ = Credits, creditsTop_ = 0; }, {}, "menu:Sources"});
    }
    item("Leave", "", [this, &g] { autosave(g, "auto-left"), writeSettings(g), g.quit = true; }, kRed);
}
// Headings, paragraphs and lists are all it knows of the file's marks.
void Ui::creditsPage(Paint& p, Rect r) {
    const float s = p.s, step = 17 * s;
    if (credits_.empty()) {                                     // beside the program, or in a folder above it
        const char* base = SDL_GetBasePath();
        std::filesystem::path at = base ? base : ".";
        std::ifstream in;
        for (int i = 0; i < 4 && !in.is_open(); ++i, at /= "..") for (const char* name : {"data/CREDITS.md", "ww2/CREDITS.md", "CREDITS.md"}) if (!in.is_open()) in.open(at / name);
        for (std::string line; std::getline(in, line);) credits_.push_back(line);
        if (!credits_.empty() && credits_[0].starts_with("# ")) credits_.erase(credits_.begin());
        if (credits_.empty()) credits_.push_back("The file data/CREDITS.md is missing.");
    }
    struct Row { std::string text; bool head, bold; };
    std::vector<Row> rows;
    for (std::string line : credits_) {
        const bool head = line.starts_with("#"), bold = line.starts_with("**");
        if (head) line.erase(0, line.find_first_not_of("# "));
        for (const char* mark : {"**", "`"}) for (size_t i; (i = line.find(mark)) != std::string::npos;) line.erase(i, std::char_traits<char>::length(mark));
        for (auto& q : p.wrap(line, head ? 16.0f : 12.5f, r.x1 - r.x0 - 14 * s)) rows.push_back({q, head, bold});
    }
    const int room = std::max(1, int((r.y1 - r.y0) / step));
    creditsTop_ = std::clamp(creditsTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({{r.x0 - 30 * s, r.y0 - 60 * s, r.x1 + 30 * s, r.y1}, {}, [this](int d) { creditsTop_ -= d * 3; }, "credits"});
    float y = r.y0 + 12 * s;
    for (int i = creditsTop_; i < std::min(int(rows.size()), creditsTop_ + room); ++i, y += step)
        if (rows[size_t(i)].head) p.type(r.x0, y, rows[size_t(i)].text, 16); else p.sign(r.x0, y, rows[size_t(i)].text, 13.5f, kInk);
    if (int(rows.size()) > room) {
        const float h = r.y1 - r.y0, k = h / float(rows.size());
        p.t.box(r.x1 + 4 * s, r.y0 + k * float(creditsTop_), r.x1 + 6 * s, r.y0 + k * float(creditsTop_ + room), alpha(kInk, 0.35f));
    }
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

// ---- Papers ---------------------------------------------------------------------------------------------------------------------
// The war's own: Germany's steps in the timeline, and what the army is to do after Poland.
static std::string victims(const Campaign& c, const std::vector<int>& turns) {
    std::string s;
    for (size_t i = 0; i < turns.size(); ++i) s += (i == 0 ? "" : i + 1 == turns.size() ? " and " : ", ") + the(c.nations[c.timeline[size_t(turns[i])].against].name);
    return s;
}
static std::vector<int> sameDay(const Campaign& c, uint8_t nation, int turn) {
    std::vector<int> out;
    const Turn& t = c.timeline[size_t(turn)];
    for (size_t i = 0; i < c.timeline.size(); ++i) if (const Turn& o = c.timeline[i]; !o.done && !o.choice && o.nation == nation && o.what != Turn::Note && o.hour == t.hour && (o.against != 0) == (t.against != 0)) out.push_back(int(i));
    return out;
}
app::Paper Ui::attackPaper(app::Game& g, const std::vector<int>& turns) const {
    const Campaign& c = *g.war;
    const Turn& t = c.timeline[size_t(turns[0])];
    app::Paper q;
    q.id = say("turn:%d", turns[0]), q.from = "High Command", q.hour = c.hour, q.due = t.hour, q.state = true, q.standing = 1;
    if (!t.against) {
        q.title = "For your decision", q.text = capital(t.text) + ".";
        q.answers = {{"Give the order", ""}, {"Not now", ""}};
        return q;
    }
    const std::string victim = victims(c, turns);
    auto is = [&](uint8_t n) { return std::any_of(turns.begin(), turns.end(), [&](int i) { return c.timeline[size_t(i)].against == n; }); };
    // Who has orders to attack, and who of them stands within 200 km of that land: an army in Poland does not attack Belgium.
    std::vector<int> land;
    for (int k : c.ground->landCells) if (is(c.ground->home[size_t(k)])) land.push_back(k);
    int ours = 0, told = 0, theirs = 0;
    int64_t men = 0, tanks = 0;
    for (auto& u : c.units) if (u.nation == g.nation && !u.gone_() && u.cell >= 0) for (int h = u.hq; h >= 0; h = c.hqs[size_t(h)].parent) if (c.hqs[size_t(h)].stance == Stance::Attack) {
        ++told;
        if (std::any_of(land.begin(), land.end(), [&](int k) { return c.ground->metres(u.cell, k) < 200000; })) ++ours, men += u.men, tanks += u.tanks;
        break;
    }
    for (auto& k : c.sightings(g.nation)) theirs += is(k.nation);
    q.title = "Attack on " + victim;
    if (ours) q.text = say("%d divisions stand ready to attack, with %s men and %s tanks.", ours, thousands(men / 1000 * 1000).c_str(), thousands(tanks).c_str());
    else q.text = "None of our divisions stands ready to attack there.";
    if (told > ours + ours / 5) q.text += say(ours ? " %d more have their orders, but are not within 200 km of the border." : " %d have their orders, but are not within 200 km of the border.", told - ours);
    q.text += say(" We know of %d divisions on the other side.", theirs);
    std::string help;
    for (auto& o : c.timeline) if (!o.done && o.what == Turn::War && o.against == g.nation && o.hour < t.hour + 10 * 24 && !c.enemies(g.nation, o.nation)) help += (help.empty() ? "" : " and ") + the(c.nations[o.nation].name);
    if (!help.empty()) q.text += "\n" + capital(help) + " have promised to stand by " + victim + ".";
    for (auto& o : c.timeline) if (!o.done && o.what == Turn::Enter && o.nation != g.nation && is(o.against) && !c.enemies(g.nation, o.nation)) q.text += "\n" + capital(the(c.nations[o.nation].name)) + " has agreed to take its share.";
    std::string joins;
    for (int i : turns) for (auto& a : c.answers) if (a.war && a.victim == c.timeline[size_t(i)].against && (!a.by || a.by == g.nation) && a.nation != g.nation && !is(a.nation) && !c.enemies(a.nation, g.nation) && !c.friends(a.nation, g.nation) && help.find(c.nations[a.nation].name) == std::string::npos && joins.find(c.nations[a.nation].name) == std::string::npos)
        joins += (joins.empty() ? "" : ", ") + the(c.nations[a.nation].name);
    if (!joins.empty()) q.text += "\nIt would also bring us war with " + joins + ".";
    q.answers = {{"Give the order", ""}, {c.hour <= c.start ? "Call it off" : "Not now", ""}};
    return q;
}
// The west after Poland: before winter, or in spring. History's date was put off 29 times.
constexpr int kWest = calendar::dayOf(1939, 11, 12) * 24 + 4;
app::Paper Ui::westPaper(app::Game& g) const {
    const Campaign& c = *g.war;
    app::Paper q;
    int all = 0, weak = 0, foes = 0, east = 0;
    double middle, unused;
    map::project(13.4, 51.9, middle, unused);                   // the longitude of Berlin
    double shells = 0;
    for (auto& u : c.units) if (u.nation == g.nation && !u.gone_()) ++all, weak += u.men * 10 < u.start * 9, east += u.cell >= 0 && c.ground->mapX(u.cell) > middle, shells += double(u.ammo) / 1000;
    uint8_t france = 0;
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == "France") france = uint8_t(i);
    for (auto& k : c.sightings(g.nation)) foes += k.nation == france;
    q.id = "west:1939", q.from = "Army High Command", q.title = "The army after Poland", q.hour = c.hour, q.due = std::min(c.hour + 14 * 24, kWest - 7 * 24);
    q.text = say("The field army has %d divisions. %s of them %s lost more than a tenth of their men, and the columns are %d %% full of shells. We know of %d French divisions.",
                 all, weak ? std::to_string(weak).c_str() : "None", weak == 1 || !weak ? "has" : "have", int(shells / std::max(1, all) * 100 + 0.5), foes);
    q.text += "\nThe way into France leads through the Netherlands, Belgium and Luxembourg.";
    if (east) q.text += say(" %d of our divisions stand east of Berlin and have to go there by rail.", east);
    q.answers = {{"Rest, and attack in spring", "The enemy has the winter too. The order comes to you again in April."},
                 {"Attack on 12 November", "Six weeks for the trains and for rest. Wet ground, short days, few days to fly. The order comes to you two weeks before."}};
    q.standing = 0;
    return q;
}
// Which of them lie open is worked out from the war itself, so nothing but the answers has to be saved.
void Ui::decisions(app::Game& g) {
    Campaign& c = *g.war;
    auto put = [&](app::Paper q) {
        for (auto& o : g.papers) if (o.id == q.id) { q.hour = o.hour; o = std::move(q); return; }
        g.papers.push_back(std::move(q));
    };
    auto answered = [&](int turn) { return std::find(decided_.begin(), decided_.end(), turn) != decided_.end(); };
    // Answers to them
    for (size_t k = 0; k < g.answers.size();) {
        const app::PaperAnswer a = g.answers[k];
        const bool turn = a.id.starts_with("turn:");
        if (!turn && a.id != "west:1939") { ++k; continue; }
        wroteAt_ = -1;
        g.answers.erase(g.answers.begin() + long(k)), std::erase_if(g.papers, [&](auto& q) { return q.id == a.id; });
        if (!turn) {
            decided_.push_back(kWestDecided);
            if (a.answer == 1) for (auto& t : c.timeline) if (!t.done && !t.choice && t.nation == g.nation && t.against && t.hour > kWest && (c.nations[t.against].name == "Belgium" || c.nations[t.against].name == "Netherlands" || c.nations[t.against].name == "Luxembourg")) t.hour = kWest;
            g.report(a.answer ? "paper west: November" : "paper west: spring");
            continue;
        }
        const int first = std::atoi(a.id.c_str() + 5);
        if (first < 0 || size_t(first) >= c.timeline.size() || c.timeline[size_t(first)].done) continue;
        for (int i : sameDay(c, g.nation, first)) {
            g.report(std::string("decision ") + (a.answer == 0 ? "yes: " : "no: ") + c.timeline[size_t(i)].text);
            decided_.push_back(i), c.decide(i, a.answer == 0);
        }
        if (a.answer != 0 && c.hour <= c.start) {                      // no war: whatever Germany was to do this morning is called off with it, and nobody fights at Mokra
            for (auto& d : c.decisions()) if (d.hour <= c.midnight() + 24 && !answered(d.turn)) c.decide(d.turn, false), decided_.push_back(d.turn);
            g.leave();
        }
    }
    const int state = c.hour * 2 + (endShown_ && !end_);        // they are written anew every hour, and when the end of the campaign has been read
    if (state == wroteAt_) { desk(g); return; }
    wroteAt_ = state;
    // What is open
    if (g.front) for (auto& d : c.decisions()) if (!d.taken && !d.refused && d.hour - c.hour <= 14 * 24 && !answered(d.turn)) {        // a scripted game goes as history went
        const auto l = sameDay(c, g.nation, d.turn);
        if (!l.empty() && l[0] == d.turn) put(attackPaper(g, l));
    }
    if (g.front && endShown_ && !end_ && c.hour < kWest - 21 * 24 && !answered(kWestDecided)) put(westPaper(g));
    std::erase_if(g.papers, [&](auto& q) {                      // too late: what was not ordered does not happen, and the army rests
        if (q.id.starts_with("turn:")) { const int i = std::atoi(q.id.c_str() + 5); return size_t(i) >= c.timeline.size() || c.timeline[size_t(i)].done || c.timeline[size_t(i)].choice != 0; }
        if (q.id == "west:1939" && c.hour >= q.due) { decided_.push_back(kWestDecided); return true; }
        return false;
    });
    desk(g);
}
// Every paper of everybody: new ones are heard, those of state lie on top, and one that ends today is called once.
void Ui::desk(app::Game& g) {
    if (!open_.empty() && std::none_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == open_; })) open_.clear();
    for (auto& q : g.papers) {
        if (q.state && open_.empty() && !menu_ && !end_ && !put_.count(q.id)) open_ = q.id, put_[q.id] = 1, choice_ = -1, g.paused = true, sound::play(sound::Cue::Paper);
        if (!put_.count(q.id)) {
            put_[q.id] = 1, sound::play(sound::Cue::Paper), g.report("paper: " + q.title);
            call(g, q.from + ": " + q.title, "Answer by " + dateOf(q.due / 24) + ".", {}, DeskPaper), wirePaper_ = q.id;
        } else if (put_[q.id] == 1 && q.due - g.war->hour <= 24 && q.due - q.hour > 48) {
            put_[q.id] = 2;
            if (!g.paused && open_ != q.id) {
                g.pace.hold(60);
                call(g, q.from + " waits until " + clock((q.due % 24) * 60), "After that: " + q.answers[size_t(q.standing)].word + ".", {}, DeskPaper), wirePaper_ = q.id;
                sound::play(sound::Cue::Telephone), g.report("paper due: " + q.title);
            }
        }
    }
}
// The tray beside the clock.
void Ui::traySheet(Paint& p, app::Game& g) {
    if (g.papers.empty()) return;
    const float s = p.s, x = std::floor(p.v.w / 2 + 231 * s), w = 86 * s;
    const Rect r{x, 6 * s, x + w, 34 * s};
    const int soonest = std::min_element(g.papers.begin(), g.papers.end(), [](auto& a, auto& b) { return a.due < b.due; })->due - g.war->hour;
    for (int i = std::min(3, int(g.papers.size())); i-- > 0;) p.t.paper(r.x0 + float(i) * 3 * s, r.y0 + float(i) * 3 * s, r.x1 - 6 * s + float(i) * 3 * s, r.y1 - 6 * s + float(i) * 3 * s, kPaper, 5 * s, s, 20 + float(i));
    if (over(r)) p.t.box(r.x0, r.y0, r.x1 - 6 * s, r.y1 - 6 * s, kWash);
    p.type(r.x0 + 9 * s, r.y0 + 16 * s, g.papers.size() == 1 ? "1 paper" : say("%zu papers", g.papers.size()), 13, soonest <= 24 ? kRed : kInk);
    hots_.push_back({r, [this, &g] {
        if (g.papers.empty()) return;
        open_ = std::min_element(g.papers.begin(), g.papers.end(), [](auto& a, auto& b) { return a.due < b.due; })->id, choice_ = -1, sound::play(sound::Cue::Paper);
    }, {}, "papers"});
}
// One paper. An answer is pointed at first and signed then: its price is read before it is paid.
void Ui::paperSheet(Paint& p, app::Game& g) {
    size_t at = 0;
    while (at < g.papers.size() && g.papers[at].id != open_) ++at;
    if (at == g.papers.size()) { open_.clear(); return; }
    const app::Paper& q = g.papers[at];
    const float s = p.s, l = std::max(1.0f, s), w = 560 * s, inner = w - 72 * s;
    std::vector<std::string> body;
    for (size_t i = 0; i <= q.text.size();) {
        const size_t e = std::min(q.text.find('\n', i), q.text.size());
        for (auto& line : p.wrap(q.text.substr(i, e - i), 14.5f, inner)) body.push_back(line);
        body.push_back(""), i = e + 1;
    }
    // Two plain answers of a paper of state are signed at once; all others show what they cost.
    const bool plain = q.answers.size() == 2 && q.answers[0].price.empty();
    std::vector<std::vector<std::string>> prices;
    float rows = 0;
    if (!plain) for (auto& a : q.answers) prices.push_back(p.wrap(a.price, 12.5f, inner - 34 * s)), rows += (30 + float(prices.back().size()) * 15) * s;
    const float h = (168 + float(body.size()) * 19) * s + rows, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, q.state ? 70 : 45));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 15);
    const float x = x0 + 36 * s, e = x0 + w - 36 * s;
    float y = y0 + 50 * s;
    std::vector<std::string> head = p.wrap(q.title, 22, inner - 110 * s);
    p.type(x, y, head[0], 22);
    for (size_t i = 1; i < head.size(); ++i) p.type(x, y += 24 * s, head[i], 22);
    p.type(e, y0 + 50 * s, dateOf(g.war->hour / 24), 13, kFaint, Right);
    p.sign(x, y + 20 * s, q.from + (q.state ? ", for signature by " : ", answer by ") + dateOf(q.due / 24), 13, kFaint);
    y += 34 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 28 * s;
    for (auto& line : body) p.type(x, y, line, 14.5f), y += 19 * s;
    y -= 14 * s;
    auto sign = [this, &g, id = q.id](int n) {
        g.answers.push_back({id, n}), g.report(say("answer %d: ", n + 1) + id), open_.clear(), choice_ = -1;
        sound::play(sound::Cue::Stamp);
    };
    if (!plain) for (size_t i = 0; i < q.answers.size(); ++i) {
        const Rect row{x - 8 * s, y, e + 8 * s, y + (26 + float(prices[i].size()) * 15) * s};
        const bool on = choice_ == int(i);
        if (on || row.has(mx_, my_)) p.t.box(row.x0, row.y0, row.x1, row.y1, on ? kWash : alpha(kInk, 0.06f));
        p.t.frame(x, y + 7 * s, x + 11 * s, y + 18 * s, l, kInk);
        if (on) p.cross(x + 5.5f * s, y + 12.5f * s, 5 * s, 2 * s, kBlue);
        const float wide = p.type(x + 22 * s, y + 17 * s, q.answers[i].word, 14.5f, on ? kBlue : kInk);
        if (int(i) == q.standing) p.sign(x + 32 * s + wide, y + 17 * s, "unless you answer", 12, kFaint);
        for (size_t k = 0; k < prices[i].size(); ++k) p.type(x + 22 * s, y + (33 + float(k) * 15) * s, prices[i][k], 12.5f, kFaint);
        hots_.push_back({row, [this, i] { choice_ = int(i); }, {}, say("answer:%zu", i + 1)});
        y = row.y1 + 4 * s;
    }
    const Rect ok{x, y0 + h - 58 * s, x + 190 * s, y0 + h - 26 * s};
    const bool ready = plain || choice_ >= 0;
    const uint32_t ink = ready ? kRed : alpha(kFaint, 0.5f);
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(ink, ready && ok.has(mx_, my_) ? 0.18f : 0.07f));
    p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, ink), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(ink, 0.7f));
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 21 * s, plain ? q.answers[0].word : "Sign", 16, ink, Centre);
    hots_.push_back({ok, ready ? std::function<void()>([this, sign, plain] { sign(plain ? 0 : choice_); }) : std::function<void()>{}, {}, "decide:yes"});
    if (plain) button(p, {e - 150 * s, y0 + h - 55 * s, e, y0 + h - 29 * s}, q.answers[1].word.c_str(), 0, false, [sign] { sign(1); }, kInk, "decide:no");
    else button(p, {e - 100 * s, y0 + h - 55 * s, e, y0 + h - 29 * s}, "Later", 0, false, [this] { open_.clear(); }, kInk, "decide:later");
    if (!plain && g.papers.size() > 1) button(p, {e - 212 * s, y0 + h - 55 * s, e - 108 * s, y0 + h - 29 * s}, "Next paper", 0, false, [this, next = g.papers[(at + 1) % g.papers.size()].id] { open_ = next, choice_ = -1; }, kBlue, "papers:next");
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
