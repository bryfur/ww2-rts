// What lies on the table before and beside the war: the front page, saved wars, settings, and decisions of state.
#include "calendar.hpp"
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
void Ui::take(app::Game& g, const app::Opening& o) {
    // Battles are numbered from the beginning in every war: nothing written about the last one may lie under the same number.
    watching_ = {}, lead_ = {}, desks_.clear(), notes_.clear(), drafts_.clear(), known_.clear(), idle_.clear(), selection_.clear(), heard_ = 0;
    for (auto& s : groups_) s.clear();
    battle_ = -2, lastTick_ = -1, arrived_ = -1, want_ = picked_ = landing_ = heardTick_ = -1, extent_ = {}, ids_.clear(), first_.clear(), tableName_.clear(), stood_ = over_ = {}, apart_ = briefed_ = briefing_ = false, brief_ = -1, span_ = 0, spanAt_ = -1, spanSent_ = -1, spans_.clear();
    wire_.clear(), wireSays_.clear(), callAt_ = {}, backDist_ = 0, onFrom_ = -1, run_ = {}, savedAt_ = -1, signed_.clear(), g.pace.run = 0;
    g.selected.clear(), g.formations.clear(), step_ = pupil_ = lessonWaits_ = -1, clashes_.clear(), seen_.clear(), weighedFor_ = -1;
    warBegin(g);
    countries_ = false, page_ = 0, wroteAt_ = -1, open_.clear(), put_.clear(), westAt_ = westFrom_ = -1, turns_.clear(), forcing_ = -1, g.papers.clear(), g.answers.clear(), attack_ = 0, decided_.clear(), day_ = false;
    slips_.clear(), found_.clear(), lullSeen_ = -1, seat_ = {}, person_ = {}, postSeen_.clear();
    if (!o.file) { if (g.front && g.war) { g.war->affairs.on = true, g.war->setCalm(true), g.war->setPersons(true); if (!std::getenv("WW2_LED")) g.war->setWaits(waitOn_); } return; }       // WW2_LED: for scripts about something else
    if (const savefile::Part* p = o.file->find("desk")) {
        std::istringstream in(std::string(p->bytes.begin(), p->bytes.end()));
        for (std::string line; std::getline(in, line);) {
            std::istringstream w(line);
            std::string what;
            double x = 0, y = 0, d = 0;
            w >> what;
            if (what == "camera" && w >> x >> y >> d) g.lookAt(x, y, std::clamp(d, 300.0, 6e6)), overFront(g, x, y, d);
            if (what == "morning") w >> morningAt_;
            if (what == "account") { Account a; int due = 0; if (w >> a.open >> a.end >> a.foes >> a.paper >> a.from >> a.until >> a.before.dead >> a.before.prisoners >> a.before.tanks >> a.before.planes >> due && a.end >= 0 && a.end <= Account::Won) { account_ = a, accountDue_ = due && !a.open && a.end; if (accountDue_ && g.war) account_.close(Account::cost(g.war->nations[g.nation])); } }
            if (what == "closed") { Account::Closed a; if (w >> a.end >> a.from >> a.until >> a.foes >> a.lost.dead >> a.lost.prisoners >> a.lost.tanks >> a.lost.planes && a.end > Account::None && a.end <= Account::Won) account_.closed = a, accountDue_ = true; }
            if (what == "pencil" || what == "painted") readPencil(w, what == "painted");
            if (what == "poland") { int day = 0; w >> day >> day >> endShown_; }
            if (what == "west") w >> westFrom_;
            if (what == "found" && g.war) if (Found f; w >> f.hour >> f.cell >> f.hq >> f.warned >> f.thin && f.cell >= -1 && f.cell < int(g.war->ground->size()) && f.hq >= -1 && f.hq < int(g.war->hqs.size())) { std::getline(w >> std::ws, f.text); f.thin &= f.cell >= 0; if (!f.text.empty()) found_.push_back(f); }
            if (what == "tostaffs") toStaffs_ = true;
            if (what == "heardout") if (std::string who; w >> who) w >> heardOut_[who];
            if (what == "theirlead") if (int n = 0; w >> n) theirLead_ = uint8_t(n);
            if (what == "couldseen") for (std::string id; w >> id;) couldSeen_.insert(id);
            if (what == "duty" && g.war) if (int h = -1, d = 0; w >> h >> d && h >= 0 && h < int(g.war->hqs.size()) && d >= 0 && d < int(Duty::kDuties)) dutyOf_[h] = Duty(d);
            if (what == "wenton" && g.war) if (WentOn k; true) if (int h = -1, beside = 0; w >> h >> k.goal >> k.hour >> k.cost >> beside && h >= 0 && h < int(g.war->hqs.size()) && k.goal < int(g.war->ground->size())) std::getline(w >> std::ws, k.said), wentOn_[{h, beside != 0}] = k;
            if (what == "lesson" && g.war) if (int h = -1; w >> h && h >= 0 && h < int(g.war->hqs.size())) lessonWaits_ = h;
            if (what == "aim" && g.war) book_.load(line, *g.war);
            if (what == "aimseen") for (std::string id; w >> id;) aimsSeen_.insert(id);
            if (what == "put") if (std::string id; w >> id) w >> put_[id];
            if (what == "decided") for (int i; w >> i;) decided_.push_back(i);
        }
    }
    if (g.front && g.war) g.war->setPersons(true);              // a war from before commanders were people: they have the posts of its files
    provePencils(g);
    begun_ = true, menu_ = NoPage, g.stage.on = false, saidSaved_.clear(), arrived_ = g.battles;
}
void Ui::save(app::Game& g, savefile::File& f) {
    std::ostringstream o;
    o << "camera " << lookX_ << ' ' << lookY_ << ' ' << lookDist_ << "\nmorning " << morningAt_ << "\npoland -1 -1 " << endShown_ << "\naccount " << account_.open << ' ' << account_.end << ' ' << account_.foes.text() << ' ' << account_.paper.text() << ' ' << account_.from << ' ' << account_.until << ' ' << account_.before.dead << ' ' << account_.before.prisoners << ' ' << account_.before.tanks << ' ' << account_.before.planes << ' ' << (accountDue_ || (end_ && over_all_));
    if (const Account::Closed& a = account_.closed; a.end && (accountDue_ || (end_ && over_all_))) o << "\nclosed " << a.end << ' ' << a.from << ' ' << a.until << ' ' << a.foes.text() << ' ' << a.lost.dead << ' ' << a.lost.prisoners << ' ' << a.lost.tanks << ' ' << a.lost.planes;
    o << "\n";
    savePencils(o);
    o << "decided";
    for (int i : decided_) o << ' ' << i;
    o << "\n";
    // When the paper on the west came, and what has been read and put away: papers that still lie there are written again, with their first date.
    if (westFrom_ >= 0) o << "west " << westFrom_ << "\n";
    for (auto& [id, n] : put_) if (std::none_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == id; })) o << "put " << id << ' ' << n << "\n";
    // What he has said once and holds: new divisions, quiet weeks, armies that go on.
    if (toStaffs_) o << "tostaffs\n";
    for (auto& [who, at] : heardOut_) o << "heardout " << who << ' ' << at << "\n";
    if (theirLead_) o << "theirlead " << int(theirLead_) << "\n";
    if (!couldSeen_.empty()) { o << "couldseen"; for (auto& id : couldSeen_) o << ' ' << id; o << "\n"; }
    for (auto& [h, d] : dutyOf_) o << "duty " << h << ' ' << int(d) << "\n";
    for (auto& [h, k] : wentOn_) o << "wenton " << h.first << ' ' << k.goal << ' ' << k.hour << ' ' << k.cost << ' ' << h.second << ' ' << k.said << "\n";
    lessonSave(o);
    for (auto& q : found_) o << "found " << q.hour << ' ' << q.cell << ' ' << q.hq << ' ' << q.warned << ' ' << q.thin << ' ' << q.text << "\n";         // from the line, and not read yet
    o << book_.save();                                          // his own aims: here and not with the war, which must not know of them
    if (!aimsSeen_.empty()) { o << "aimseen"; for (auto& id : aimsSeen_) o << ' ' << id; o << "\n"; }
    const std::string s = o.str();
    f.parts.push_back({"desk", {s.begin(), s.end()}});
}
// A war has been opened: up from the title, or over from the one before, as one flight, upright at its end. Only gliding there the map kept the slant of the title and stayed near its hills.
void Ui::opened(app::Game& g) {
    if (g.look.wanted) g.flyTo(g.look.x, g.look.y, g.look.dist > 0 ? g.look.dist : 1.1e6, moves_ ? 2.4 : 0.01);
}
std::string Ui::summary(const app::Game& g) const {
    const int m = int(g.minutes());
    std::string s = (g.war ? g.war->nations[g.nation].name + ", " : "") + dateOf(m / 1440) + say(", %02d:%02d", m / 60 % 24, m % 60);
    const News* best = nullptr;                                 // what one remembers of these days
    for (auto& n : news_) if (n.hour > int(g.minutes() / 60) - 60 && !n.others && !n.small && !n.day && (!best || n.weight >= best->weight)) best = &n;
    if (g.now()) return s + ", at " + g.place;
    std::string t = best ? best->text.substr(0, best->text.find(". ")) : "";
    if (t.size() > 46) { const size_t cut = t.rfind(' ', 44); t = t.substr(0, cut == std::string::npos ? 44 : cut) + "\u2026"; }          // whole words, on one line of the title
    return t.empty() ? s : s + ", " + t;
}
bool Ui::autosave(app::Game& g, const std::string& name) {
    // While the days go by a week lies between two of them, and not a day: writing one takes as long as a quarter of a day of war.
    if (run_.on && name != "auto-left" && g.war && savedAt_ >= 0 && g.war->hour >= savedAt_ && g.war->hour - savedAt_ < 7 * 24) return true;
    savedAt_ = g.war ? g.war->hour : -1;
    std::string error;
    if (!begun_ || g.folder().empty() || g.save(name, summary(g), error)) return true;
    refusal_ = "Not saved: " + error, refusedAt_ = -1;
    return false;
}
// Before a war is left behind, for another or for good. If it cannot be saved he is told so once, on the menu; who then asks again means it.
void Ui::toStarts(app::Game& g) {
    double x, y;
    map::project(22, 52, x, y);                                  // Lisbon to Moscow between the list and the sheet
    if (begun_) leftX_ = lookX_, leftY_ = lookY_, leftDist_ = lookDist_;
    menu_ = Starts, g.stage.on = false, g.flyTo(x, y, 5.6e6, moves_ ? 1.5 : 0.01);
}
// And back: to the title, or to the war one had not left yet.
void Ui::fromStarts(app::Game& g) {
    if (begun_) menu_ = Menu, g.lookAt(leftX_, leftY_, leftDist_);
    else menu_ = Menu, stage(g), g.flyHome(moves_ ? 1.3 : 0.01);
}
void Ui::saveNow(app::Game& g) {
    std::string error;
    long long name = std::time(nullptr);
    while (std::filesystem::exists(g.folder() + say("/war-%lld.war", name))) ++name;             // never over an older one
    const bool ok = g.save(say("war-%lld", name), summary(g), error);
    saidSaved_ = ok ? "saved" : error, saved_.clear(), savesTop_ = 0;
    if (ok) sound::play(sound::Cue::Stamp);
}
bool Ui::parting(app::Game& g) {
    if (autosave(g, "auto-left") || warned_) return warned_ = false, true;
    warned_ = true, menu_ = Menu, saidSaved_ = refusal_ + ". If you continue, this war is lost.", g.paused = true;
    return false;
}
bool Ui::leave(app::Game& g) {
    if (!parting(g)) return false;
    writeSettings(g);
    return g.quit = true;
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
    for (double v_; in >> what >> v_;) {
        const float v = float(v_);
        if (what == "master") sound::master(v);
        if (what == "music") sound::music(v > 0);
        for (int i = 0; i < int(sound::Bus::Count); ++i) if (what == say("volume%d", i)) sound::volume(sound::Bus(i), v);
        if (what == "moves" && !g.trace) moves_ = v > 0;
        if (what == "armieswait" && !g.trace) waitOn_ = v > 0;
        if (what == "lead" && !g.trace) leadOn_ = v > 0;
        if (what == "lessontaught" && !g.trace) taught_ = v > 0;
        if (what == "striptaught" && !g.trace) stripTaught_ = v > 0;
        if (what == "travel") g.travel = std::clamp(v, 0.3f, 2.5f);
        if (what == "quality") g.quality = std::clamp(int(v), -1, 2);
        if (what == "daymap") g.dayMap = v > 0;
        if (what == "daybattle") g.dayBattle = v > 0;
        if (what == "yellow") g.clearColours = v > 0;
        for (int i = 0; i < app::Keys::kAll; ++i) if (what == std::string("key-") + app::Keys::of(i).id) g.keys.now[i] = SDL_Keycode(int64_t(v_));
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
    o << "daymap " << g.dayMap << "\ndaybattle " << g.dayBattle << "\n";
    o << "master " << sound::master() << "\npaper " << g.paper << "\nmorning " << morningAt_ << "\nlessontaught " << taught_ << "\nstriptaught " << stripTaught_ << "\nmoves " << moves_ << "\nlead " << leadOn_ << "\narmieswait " << waitOn_ << "\ntravel " << g.travel << "\nquality " << g.quality << "\nyellow " << g.clearColours << "\n";
    for (int i = 0; i < app::Keys::kAll; ++i) if (g.keys.now[i] != app::Keys::of(i).usual) o << "key-" << app::Keys::of(i).id << ' ' << int64_t(g.keys.now[i]) << "\n";
    for (int i = 0; i < int(sound::Bus::Count); ++i) o << "volume" << i << ' ' << sound::volume(sound::Bus(i)) << "\n";
    if (SDL_Window* w = window()) o << "screen " << ((SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN) != 0) << "\n";
    for (int i = 0; i < kWarHappenings; ++i) o << "warhold" << i << ' ' << warHolds_[i] << "\n";
    for (int i = 0; i < kHappenings; ++i) o << "hold" << i << ' ' << holds_[i] << "\n";
}

std::string the(const std::string& name) { return name.starts_with("United ") || name.starts_with("Soviet ") || name == "Netherlands" ? "the " + name : name; }
// ---- The pages of the menu; the menu itself is title.cpp ---------------------------------------------------------------------------------
bool Ui::menuKey(int k, app::Game& g) {
    if (menu_ == KeyPage && asks_ >= 0) {                       // whichever it is; Escape leaves it as it was
        if (k != SDLK_ESCAPE && !app::Keys::free(SDL_Keycode(k))) return true;
        if (k != SDLK_ESCAPE) g.keys.put(asks_, SDL_Keycode(k)), sound::play(sound::Cue::Pencil);
        asks_ = -1, g.asksKey = false;
        return true;
    }
    if (k == SDLK_ESCAPE) {
        if (menu_ == Settings || menu_ == KeyPage) writeSettings(g);
        if (menu_ == KeyPage) menu_ = Settings;
        else if (menu_ == Starts) fromStarts(g);
        else if (menu_ != Menu) menu_ = Menu;
        else if (begun_) menu_ = NoPage;
    }
    if (menu_ == Menu && waysKey(k, g)) return true;
    if (menu_ == Starts && chooseKey(k, g)) return true;
    if (k == SDLK_Q && (menu_ == Menu || fronts())) leave(g);
    return k != SDLK_F11 && k != SDLK_F1;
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
        if (credits_.empty()) credits_.push_back("The credits are missing: data/CREDITS.md was not found.");
    }
    struct Row { std::string text; bool head, bold; };
    std::vector<Row> rows;
    for (std::string line : credits_) {
        const bool head = line.starts_with("#"), bold = line.starts_with("**");
        if (head) line.erase(0, line.find_first_not_of("# "));
        for (const char* mark : {"**", "`"}) for (size_t i; (i = line.find(mark)) != std::string::npos;) line.erase(i, std::char_traits<char>::length(mark));
        for (auto& q : p.lines(line, head ? 19.0f : 13.5f, r.x1 - r.x0 - 14 * s)) rows.push_back({q, head, bold});
    }
    const int room = std::max(1, int((r.y1 - r.y0) / step));
    creditsTop_ = std::clamp(creditsTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({{r.x0 - 30 * s, r.y0 - 60 * s, r.x1 + 30 * s, r.y1}, {}, [this](int d) { creditsTop_ -= d * 3; }, "credits"});
    float y = r.y0 + 12 * s;
    for (int i = creditsTop_; i < std::min(int(rows.size()), creditsTop_ + room); ++i, y += step)
        if (rows[size_t(i)].head) p.title(r.x0, y, rows[size_t(i)].text, 20); else p.sign(r.x0, y, rows[size_t(i)].text, 13.5f, kInk);
    if (int(rows.size()) > room) {
        const float h = r.y1 - r.y0, k = h / float(rows.size());
        p.t.box(r.x1 + 4 * s, r.y0 + k * float(creditsTop_), r.x1 + 6 * s, r.y0 + k * float(creditsTop_ + room), alpha(kInk, 0.35f));
    }
}
void Ui::savesPage(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s), step = kSaved * s;
    const int room = std::max(1, int((r.y1 - r.y0) / step + 0.01f));
    savesTop_ = std::clamp(savesTop_, 1, std::max(1, int(saved_.size()) - room + 1));
    hots_.push_back({{r.x0 - 20 * s, r.y0, r.x1 + 20 * s, r.y1}, {}, [this](int d) { savesTop_ -= d; }});
    float y = r.y0;
    for (int i = savesTop_ - 1; i < std::min(int(saved_.size()), savesTop_ - 1 + room); ++i) {
        const auto& f = saved_[size_t(i)];
        const Rect row{r.x0 - 14 * s, y, r.x1 + 14 * s, y + step - l};
        const bool near = over(row);
        if (near) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.08f)), p.t.box(row.x0, row.y0, row.x0 + 3.5f * s, row.y1, kTicket);
        // "France, 1 September 1939, 04:45, what one remembers of it": whose war it is stands at its head.
        std::string t = f.line, who = t.substr(0, t.find(", ")), day;
        if (Paint::known(who)) t.erase(0, std::min(t.size(), who.size() + 2)); else who.clear();
        for (int k = 0; k < 2; ++k) { const size_t e = std::min(t.find(", "), t.size()); day += (k ? ", " : "") + t.substr(0, e), t.erase(0, std::min(t.size(), e + 2)); }
        const float tx = r.x0 + 52 * s;
        if (!who.empty()) p.emblem(r.x0 + 19 * s, y + step / 2, 19 * s, who);
        const std::time_t when = std::time_t(f.written);
        std::tm tm{};
#ifdef _WIN32
        localtime_s(&tm, &when);
#else
        localtime_r(&when, &tm);
#endif
        char at[64];
        std::strftime(at, sizeof at, "%d %B, %H:%M", &tm);
        const float n = p.sign(r.x1, y + 24 * s, (f.path.find("/auto-") != std::string::npos ? "Autosave, " : "Saved ") + std::string(at[0] == '0' ? at + 1 : at), 13, kInk, Right);
        p.title(tx, y + 26 * s, day, 24, near ? kRed : kInk, r.x1 - tx - n - 12 * s);
        std::string text = who + (who.empty() || t.empty() ? "" : ". ") + t;
        const Text::Style small{14 * s, 0, 0, 0.012f, Text::Sign};
        if (p.t.width(text, small) > r.x1 - tx) { while (text.size() > 4 && p.t.width(text + "\u2026", small) > r.x1 - tx) chop(text); text += "\u2026"; }
        p.sign(tx, y + 45 * s, text, 14, kInk);
        p.t.box(r.x0, y + step - l, r.x1, y + step, kRule);
        hots_.push_back({row, [this, &g, path = f.path] {
            std::string error;
            if (!g.load(path, error)) saidSaved_ = "This war cannot be loaded: " + error, menu_ = Saves;
            else sound::play(sound::Cue::Paper), saved_.clear(), savesTop_ = 0, opened(g);
        }, [this](int d) { savesTop_ -= d; }, say("save:%d", i + 1)});
        y += step;
    }
}
void Ui::settingsPage(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s), step_ = 26 * s;
    float y = r.y0 - 4 * s;
    auto line = [&](const char* name, const std::string& value, float share, std::function<void(int)> change) {
        const bool under = name[0] == ' ';
        p.sign(r.x0 + (under ? 14 : 0) * s, y + 17 * s, under ? name + 1 : name, 14, under ? kFaint : kInk);
        if (share >= 0) p.gauge({r.x1 - 210 * s, y + 8 * s, r.x1 - 62 * s, y + 17 * s}, share, alpha(kInk, 0.75f));
        else p.sign(r.x1 - 62 * s, y + 17 * s, value, 14, kInk, Right);
        hots_.push_back({{r.x0, y, r.x1, y + step_}, {}, change});
        for (int d : {-1, 1}) button(p, {r.x1 - (d < 0 ? 50 : 24) * s, y + 3 * s, r.x1 - (d < 0 ? 28 : 2) * s, y + 22 * s}, d < 0 ? "-" : "+", 0, false, [change, d] { change(d); }, kInk, std::string("set:") + (under ? name + 1 : name) + (d < 0 ? "-" : "+"));
        y += step_;
    };
    auto rule = [&] { p.t.box(r.x0, y + 2 * s, r.x1, y + 2 * s + l, kRule), y += 6 * s; };
    auto step = [](float v, int d) { return std::clamp(std::round(v * 10 + float(d)) / 10, 0.0f, 1.0f); };
    line("Sound", "", sound::master(), [step](int d) { sound::master(step(sound::master(), d)); });
    using sound::Bus;
    static const std::pair<Bus, const char*> bus[] = {{Bus::Battle, " Battle"}, {Bus::Troops, " Troops"}, {Bus::Ambience, " Weather and land"}, {Bus::Interface, " Headquarters"}, {Bus::Voices, " Voices"}};
    for (auto [b, name] : bus) line(name, "", sound::volume(b), [step, b = b](int d) { sound::volume(b, step(sound::volume(b), d)); if (b == Bus::Interface) sound::play(sound::Cue::Paper); });
    line("Music", sound::music() ? "on" : "off", -1, [](int) { if (!sound::music() && sound::volume(Bus::Music) <= 0) sound::volume(Bus::Music, 0.7f); sound::music(!sound::music()); });
    line(" Volume", "", sound::music() ? sound::volume(Bus::Music) : 0, [step](int d) {
        if (!sound::music() && d < 0) return;
        sound::volume(Bus::Music, step(sound::volume(Bus::Music), d)), sound::music(sound::volume(Bus::Music) > 0);
    });
    rule();
    line("Text and paper size", say("%d %%", int(g.paper * 100 + 0.5f)), -1, [&g](int d) { g.paper = std::clamp(std::round(g.paper * 20 + float(d)) / 20, 0.7f, 1.6f); });
    line("Animated papers", moves_ ? "on" : "off", -1, [this](int) { moves_ = !moves_; });
    line("Daylight at any hour", g.dayMap ? g.dayBattle ? "everywhere" : "on the map" : g.dayBattle ? "at battles" : "off", -1, [&g](int d) { const int k = (int(g.dayMap) + 2 * int(g.dayBattle) + d + 4) % 4; g.dayMap = k & 1, g.dayBattle = k & 2; });
    line("Enemy colour", g.clearColours ? "yellow" : "red", -1, [&g](int) { g.clearColours = !g.clearColours; });
    SDL_Window* w = window();
    const bool full = w && (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN);
    line("Full screen", full ? "on" : "off", -1, [w, full](int) { if (w) SDL_SetWindowFullscreen(w, !full); });
    static const char* const fine[] = {"automatic", "low", "medium", "high"};
    line("Graphics", fine[std::clamp(g.quality + 1, 0, 3)], -1, [this, &g](int d) { g.quality = std::clamp(g.quality + d, -1, 2), fresh_ = true; });
    if (fresh_) p.sign(r.x0 + 60 * s, y - 9 * s, "Edge smoothing changes at the next start", 12.5f, kFaint);
    rule();
    line("Map speed", say("%d %%", int(g.travel * 100 + 0.5f)), -1, [&g](int d) { g.travel = std::clamp(std::round(g.travel * 10 + float(d)) / 10, 0.3f, 2.5f); });
    const bool wait = begun_ && g.war ? g.war->waits : waitOn_;
    line("Armies without orders", wait ? "wait for you" : "act on their own", -1, [this, &g, wait](int) { waitOn_ = !wait; if (begun_ && g.war) g.war->setWaits(waitOn_), askClose(g); });
    line("Offer me battles to lead", leadOn_ ? "yes" : "no", -1, [this](int) { leadOn_ = !leadOn_; });
    line("Morning report", morningAt_ < 0 ? "never" : say("%02d:00", morningAt_), -1, [this](int d) { morningAt_ = (morningAt_ + 1 + d + 25) % 25 - 1; });
    button(p, {r.x0, r.y1 + 14 * s, r.x0 + 110 * s, r.y1 + 40 * s}, "Controls", 0, false, [this] { menu_ = KeyPage; }, kInk, "menu:Keys");
    if (begun_ && g.war) button(p, {r.x0 + 122 * s, r.y1 + 14 * s, r.x0 + 242 * s, r.y1 + 40 * s}, "Tutorial", 0, false, [this, &g] { writeSettings(g), menu_ = NoPage, teach(g, 1); }, kInk, "menu:Lesson");
}
// Every key and what it is for. Click one and press another: they change places if that one was taken.
void Ui::keysPage(Paint& p, app::Game& g, Rect r) {
    using app::Keys;
    const float s = p.s, l = std::max(1.0f, s), wide = (r.x1 - r.x0 - 36 * s) / 2, high = 27 * s;
    const int half = (Keys::kAll + 1) / 2;
    for (int i = 0; i < Keys::kAll; ++i) {
        const float x = r.x0 + float(i / half) * (wide + 36 * s), y = r.y0 + float(i % half) * high;
        const Rect row{x - 6 * s, y, x + wide + 6 * s, y + high};
        const bool on = asks_ == i;
        if (on || row.has(mx_, my_)) p.t.box(row.x0, row.y0, row.x1, row.y1, on ? kWash : alpha(kInk, 0.07f));
        p.sign(x, y + 18 * s, Keys::of(i).name, 14);
        const char* key = SDL_GetKeyName(g.keys.now[i]);
        p.sign(x + wide, y + 18 * s, on ? "press a key" : key && *key ? key : "none", 14, on ? kRed : g.keys.now[i] == Keys::of(i).usual ? kInk : kBlue, Right);
        p.t.box(x, y + high, x + wide, y + high + l, alpha(kRule, 0.7f));
        hots_.push_back({row, [this, &g, i] { asks_ = asks_ == i ? -1 : i, g.asksKey = asks_ >= 0; }, {}, std::string("key:") + Keys::of(i).id});
    }
    button(p, {r.x0, r.y1 + 14 * s, r.x0 + 150 * s, r.y1 + 40 * s}, "Restore defaults", 0, false, [this, &g] { g.keys.usual(), asks_ = -1, g.asksKey = false; }, kInk, "keys:usual");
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
    q.id = say("turn:%d", turns[0]), q.from = office(g, "highcommand", "High Command"), q.hour = c.hour, q.due = t.hour, q.state = true, q.standing = 1;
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
    // An army that was taken to that border by rail holds there until the morning of the attack.
    Nations whom;
    for (int i : turns) whom.add(c.timeline[size_t(i)].against);
    const Assembly a = c.assembly(whom, t.hour, g.nation);
    if (a.there > ours * 2 || (!ours && a.riding)) {
        q.text = say("%d divisions stand behind the border", a.there);
        if (a.riding) q.text += say(", %d are on the way by rail", a.riding);
        q.text += a.byThen < a.wanted ? say(". %d of the %d assigned to the attack can be there in time.", a.byThen, a.wanted) : std::string(". All those assigned to the attack can be there in time.");
    } else if (ours) q.text = say("%d divisions are ready to attack, with %s men and %s tanks.", ours, thousands(men / 1000 * 1000).c_str(), thousands(tanks).c_str());
    else q.text = "None of our divisions is ready to attack there.";
    if (told > ours + ours / 5 && a.there <= ours * 2) q.text += say(ours ? " %d more have their orders, but are more than 200 km from the border." : " %d have their orders, but are more than 200 km from the border.", told - ours);
    q.text += say(" We know of %d divisions on the other side.", theirs);
    std::string help;
    auto adds = [&](uint8_t n) { if (!is(n) && help.find(c.nations[n].name) == std::string::npos) help += (help.empty() ? "" : " and ") + the(c.nations[n].name); };
    if (c.cabinets) { for (int i : turns) for (uint8_t n : c.wouldFight(g.nation, c.timeline[size_t(i)].against)) adds(n); }
    else for (auto& o : c.timeline) if (!o.done && o.what == Turn::War && o.against == g.nation && o.hour < t.hour + 10 * 24 && !c.enemies(g.nation, o.nation)) help += (help.empty() ? "" : " and ") + the(c.nations[o.nation].name);
    if (!help.empty()) q.text += "\n" + capital(help) + (help.find(" and ") == std::string::npos ? " has" : " have") + " promised to defend " + victim + ".";
    for (auto& o : c.timeline) if (!o.done && o.what == Turn::Enter && o.nation != g.nation && is(o.against) && !c.enemies(g.nation, o.nation)) q.text += "\n" + capital(the(c.nations[o.nation].name)) + " has agreed to join the attack.";
    std::string joins;
    for (int i : turns) for (auto& a : c.answers) if (a.war && a.victim == c.timeline[size_t(i)].against && (!a.by || a.by == g.nation) && a.nation != g.nation && !c.nations[a.nation].fallen && !is(a.nation) && !c.enemies(a.nation, g.nation) && !c.friends(a.nation, g.nation) && help.find(c.nations[a.nation].name) == std::string::npos && joins.find(c.nations[a.nation].name) == std::string::npos)
        joins += (joins.empty() ? "" : ", ") + the(c.nations[a.nation].name);
    if (!joins.empty()) q.text += "\nIt would also mean war with " + joins + ".";
    q.answers = {{"Give the order", ""}, {c.hour <= c.start ? "Call it off" : "Not now", ""}};
    return q;
}
// The west after Poland: in spring, or as soon as the trains have brought the army there. History's date for this was 12 November, put off 29
// times. It goes through the neutral neighbours there: whoever of them still stands and is not attacked within the next two months. With governments
// that decide, no turn of the timeline speaks of them yet.
static std::vector<uint8_t> westward(const Campaign& c, uint8_t nation) {
    std::vector<uint8_t> out;
    for (size_t n = 1; n < c.nations.size(); ++n) if (const std::string& name = c.nations[n].name; name == "Belgium" || name == "Netherlands" || name == "Luxembourg") {
        bool soon = c.nations[n].fallen || c.against(nation, uint8_t(n));
        for (auto& t : c.timeline) soon |= !t.done && t.nation == nation && t.what == Turn::Enter && t.against == n && t.hour <= c.hour + 60 * 24;
        if (!soon) out.push_back(uint8_t(n));
    }
    return out;
}
static bool planned(const Turn& t, uint8_t nation, uint8_t against) { return !t.done && !t.choice && t.nation == nation && t.what == Turn::Enter && t.against == against; }
// Whether there is anything to ask: Germany at war with France, Poland behind it, the three neutrals on the way still at peace with it, and no day set.
bool Ui::westOpen(const app::Game& g) const {
    if (!g.war || !g.front || idOf(*g.war, g.nation) != "DE" || !Campaign::playerDecides || !endShown_ || end_) return false;
    const Campaign& c = *g.war;
    const auto by = westward(c, g.nation);
    for (auto& t : c.timeline) for (uint8_t n : by) if (planned(t, g.nation, n)) return false;
    return !by.empty() && std::none_of(g.papers.begin(), g.papers.end(), [](auto& q) { return q.id.starts_with("act:west"); })
        && std::any_of(c.nations.begin(), c.nations.end(), [&](auto& n) { return n.name == "France" && !n.fallen && n.foes.has(g.nation); });
}
// "The order comes back to you in April", the paper of October says to whoever waits; and then nothing ever came. From the middle of April it lies there again, every four weeks while the
// ground is dry; and on any day on which he asks for it himself (Decisions, could.cpp): Berlin wanted to go in November.
bool Ui::westAgain(const app::Game& g) const {
    if (!westOpen(g)) return false;
    const int hour = g.war->hour;
    bool said = false;
    int last = -1;
    for (int i : decided_) { said |= i == kWestDecided; if (i > kWestDecided) last = std::max(last, i - kWestDecided); }
    if (!said) return false;
    if (westFrom_ >= 0 && hour < westFrom_ + 14 * 24) return true;       // it lies there
    const calendar::Date d = calendar::dateOf(hour / 24);
    return (d.month > 4 || (d.month == 4 && d.day >= 12)) && d.month <= 8 && (last < 0 || hour / 24 >= last + 28);
}
app::Paper Ui::westPaper(app::Game& g) {
    const Campaign& c = *g.war;
    if (westFrom_ < 0) westFrom_ = c.hour;
    const bool again = std::find(decided_.begin(), decided_.end(), kWestDecided) != decided_.end();
    if (again && std::none_of(g.papers.begin(), g.papers.end(), [](auto& q) { return q.id == "west:again"; }) && c.hour >= westFrom_ + 14 * 24) westFrom_ = c.hour;      // that was October's, of a war saved before the question came twice
    Nations whom;
    const calendar::Date now_ = calendar::dateOf(c.hour / 24);
    int spring = again ? c.hour + 75 * 24 : calendar::dayOf(now_.year + (now_.month >= 5), 5, 10) * 24 + 5;        // when the ground is dry, if nobody has set a day
    for (uint8_t n : westward(c, g.nation)) { whom.add(n); for (auto& t : c.timeline) if (planned(t, g.nation, n)) spring = t.hour; }
    if (westAt_ != c.hour / 24) {                               // once a day: when half of it, and nearly all of it, can stand there
        westAt_ = c.hour / 24;
        const Assembly now = c.assembly(whom, c.hour, g.nation);
        for (int k = 0; k < 2; ++k) {
            const int part = k ? now.wanted * 19 / 20 : now.wanted * 11 / 20;
            int day = c.hour / 24 + 21;                         // two weeks for the answer, one to give the order
            while (day < spring / 24 - 30 && c.assembly(whom, day * 24 + 5, g.nation).byThen < part) ++day;
            west_[k] = day * 24 + 5, westThere_[k] = c.assembly(whom, west_[k], g.nation).byThen;
        }
        westAll_ = now.wanted;
        if (west_[1] < west_[0] + 5 * 24) west_[0] = west_[1];
    }
    app::Paper q;
    int all = 0, weak = 0, foes = 0, east = 0;
    double middle, unused;
    map::project(13.4, 51.9, middle, unused);                   // the longitude of Berlin
    double shells = 0;
    for (auto& u : c.units) if (u.nation == g.nation && !u.gone_()) ++all, weak += u.men * 10 < u.start * 9, east += u.cell >= 0 && c.ground->mapX(u.cell) > middle, shells += double(u.ammo) / 1000;
    uint8_t france = 0;
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == "France") france = uint8_t(i);
    for (auto& k : c.sightings(g.nation)) foes += k.nation == france;
    q.id = again ? "west:again" : "west:1939", q.from = "Army High Command", q.title = again ? "A day for the attack in the west" : "The army after Poland", q.hour = c.hour, q.due = westFrom_ + 14 * 24;
    q.text = say("The field army has %d divisions. %s of them %s lost more than a tenth of their men, and the ammunition columns are %d %% full. We know of %d French divisions.",
                 all, weak ? std::to_string(weak).c_str() : "None", weak == 1 || !weak ? "has" : "have", int(shells / std::max(1, all) * 100 + 0.5), foes);
    q.text += "\nThe way into France leads through the Netherlands, Belgium and Luxembourg. All three are neutral.";
    if (east) q.text += say(" %d of our divisions are east of Berlin and would have to go there by rail.", east);
    int way = -1;                                               // what is usual there at that time of the year
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == "Belgium") way = c.seat(uint8_t(i));
    auto season = [&](int hour) {
        const Soil s = way >= 0 ? c.usual(way, hour / 24) : Soil{};
        const int m = (calendar::monthOf(hour / 24) % 12) + 1;
        return std::string(s.mud >= 15 ? " The ground there is usually soft then." : s.snow >= 5 || s.frost >= 8 ? " Frost and snow are usual then." : "") + (m >= 11 || m <= 2 ? " Short days, little flying weather." : "");
    };
    if (again) q.answers = {{"Not yet", now_.month >= 4 && now_.month < 8 ? "The enemy has the time too. The question comes back to you in four weeks." : "The question comes back to you in April, or on any day from the page Decisions."}};
    else q.answers = {{"Rest and attack in spring", "The enemy has the winter too. The question comes back to you in April, or on any day from the page Decisions."}};
    for (int k = 0; k < 2; ++k) if (!k || west_[1] != west_[0]) q.answers.push_back({"Attack on " + dateOf(west_[k] / 24), say("%d of the %d divisions assigned to it can be there by then.", westThere_[k], westAll_) + season(west_[k]) + " The trains start at once; the order itself comes to you two weeks before."});
    q.standing = 0;
    return q;
}
// Which of them lie open is worked out from the war itself, so nothing but the answers has to be saved.
void Ui::decisions(app::Game& g) {
    Campaign& c = *g.war;
    auto put = [&](app::Paper q) {
        for (auto& o : g.papers) if (o.id == q.id) { q.hour = o.hour, q.due = std::min(q.due, o.due); o = std::move(q); return; }
        g.papers.push_back(std::move(q));
    };
    auto answered = [&](int turn) { return std::find(decided_.begin(), decided_.end(), turn) != decided_.end(); };
    // Answers to them
    for (size_t k = 0; k < g.answers.size();) {
        const app::PaperAnswer a = g.answers[k];
        const bool turn = a.id.starts_with("turn:");
        if (!turn && !a.id.starts_with("west:")) { ++k; continue; }
        wroteAt_ = -1;
        g.answers.erase(g.answers.begin() + long(k)), std::erase_if(g.papers, [&](auto& q) { return q.id == a.id; });
        if (!turn) {
            decided_.push_back(a.id == "west:again" ? kWestDecided + c.hour / 24 : kWestDecided), westFrom_ = -1;
            if (a.answer > 0) {
                const int32_t when = west_[a.answer == 2 || west_[0] == west_[1]];
                Nations whom;
                for (uint8_t n : westward(c, g.nation)) {
                    bool there = false;
                    for (auto& t : c.timeline) if (planned(t, g.nation, n)) t.hour = when, there = true;
                    if (!there) c.propose(g.nation, n, when / 24, "Attacks France through Belgium, the Netherlands and Luxembourg");
                    whom.add(n);
                }
                if (whom) c.assemble(whom, when, g.nation);
                g.report("paper west: " + dateOf(when / 24));
            } else g.report("paper west: spring");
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
    governments(g);
    const int state = c.hour * 2 + (endShown_ && !end_);        // they are written anew every hour, and when the end of the campaign has been read
    if (state == wroteAt_) { desk(g); return; }
    wroteAt_ = state;
    records(g);
    // What is open
    if (g.front) for (auto& d : c.decisions()) if (!d.taken && !d.refused && d.hour - c.hour <= 14 * 24 && !answered(d.turn)) {        // a scripted game goes as history went
        const auto l = sameDay(c, g.nation, d.turn);
        if (l.empty() || l[0] != d.turn) continue;
        app::Paper q = attackPaper(g, l);
        if (!decides()) {                                       // it is told, and the army has its orders
            for (int i : l) c.decide(i, true), decided_.push_back(i);
            q.id = say("decided:%d", d.turn), q.kind = app::Paper::Notice, q.answers.clear(), q.due = std::max(d.hour, c.hour + 24), q.text += "\nThe " + office(g, "government", "government") + " has decided. The army attacks on " + dateOf(d.hour / 24) + ".";
            g.report("decided: " + q.title);
        }
        put(std::move(q));
    }
    if (g.front && idOf(c, g.nation) == "DE" && decides() && endShown_ && !end_ && !westward(c, g.nation).empty() && (!answered(kWestDecided) || westAgain(g))) { put(westPaper(g)); if (std::exchange(westWant_, false)) open_ = answered(kWestDecided) ? "west:again" : "west:1939", choice_ = -1; }
    std::erase_if(g.papers, [&](auto& q) {                      // too late: what was not ordered does not happen, and the army rests
        if (q.id.starts_with("turn:")) { const int i = std::atoi(q.id.c_str() + 5); return size_t(i) >= c.timeline.size() || c.timeline[size_t(i)].done || c.timeline[size_t(i)].choice != 0; }
        if (q.kind != app::Paper::Question && c.hour >= q.due) return true;
        if (q.id.starts_with("west:") && c.hour >= q.due) { decided_.push_back(q.id == "west:again" ? kWestDecided + c.hour / 24 : kWestDecided), westFrom_ = -1; return true; }
        return false;
    });
    desk(g);
}
// Every paper of everybody: new ones are heard, those of state lie on top, and one that ends today is called once.
void Ui::desk(app::Game& g) {
    if (!open_.empty() && std::none_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == open_; })) open_.clear();
    for (auto& q : g.papers) {
        const bool aim = q.id.starts_with("aim:") && heed(Matter::AimDecided) == Heed::Stops && aloft_;          // he has set it himself, and is told so when it is decided
        if (aim && !put_.count(q.id) && (((ask_ || pool_ || lull_ || slips_.his()) && g.paused) || end_ || !open_.empty())) continue;        // after what he is about; a slip he lets lie while the clock runs is no reason
        if ((q.state || aim) && open_.empty() && !menu_ && !end_ && !put_.count(q.id)) {
            paperRan_ = !run_.on && (!g.paused || newsAt_ == g.minutes()), paperAt_ = g.minutes(), open_ = q.id, put_[q.id] = 1, choice_ = -1, g.paused = true, sound::play(sound::Cue::Paper);
            // It speaks of a place: the map goes there, so that the place lies in what the paper leaves free of it.
            if (q.placed && !q.sign.empty()) g.flyTo(q.x + 0.13 * 1.25e6, q.y, 1.25e6, moves_ ? 0.9 : 0.01);
        }
        if (q.quiet) { put_[q.id] = 2; continue; }               // he has begun it himself: it lies there, and calls nobody
        if (!put_.count(q.id)) {
            put_[q.id] = 1, sound::play(sound::Cue::Typewriter), g.report("paper: " + q.title);
            call(g, q.id.starts_with("aim:") ? q.title : q.from + ": " + q.title, q.kind == app::Paper::Question ? "Answer by " + dateOf(q.due / 24) + "." : "", {}, DeskPaper), wirePaper_ = q.id;
        } else if (q.kind == app::Paper::Question && put_[q.id] == 1 && q.due - g.war->hour <= 24 && q.due - q.hour > 48) {
            put_[q.id] = 2;
            if (!g.paused && open_ != q.id) {
                g.pace.hold(60);
                call(g, q.from + " waits until " + clock((q.due % 24) * 60), "After that: " + q.answers[size_t(q.standing)].word + ".", {}, DeskPaper), wirePaper_ = q.id;
                sound::play(sound::Cue::Telephone), g.report("paper due: " + q.title);
            }
        }
    }
}
// It has been signed or put away: the clock goes on, if it ran when the paper was laid there.
void Ui::paperDone(app::Game& g) {
    if (std::exchange(paperRan_, false) && g.paused && paperAt_ == g.minutes() && open_.empty() && !ask_ && !pool_) g.paused = false;
}
// The tray beside the clock.
void Ui::traySheet(Paint& p, app::Game& g) {
    if (g.papers.empty()) return;
    const float s = p.s, w = 86 * s, x = aloft_ ? skyStrip(p).x1 - w : clockLeft(p) + (kClock + 8) * s;
    const Rect r{x, 6 * s, x + w, 34 * s};
    int soonest = 1 << 30;                                      // to the next answer that is due
    for (auto& q : g.papers) if (q.kind == app::Paper::Question) soonest = std::min(soonest, q.due - g.war->hour);
    const Laid laid = lay(p, 20);
    for (int i = std::min(3, int(g.papers.size())); i-- > 0;) p.t.paper(r.x0 + float(i) * 3 * s, r.y0 + float(i) * 3 * s, r.x1 - 6 * s + float(i) * 3 * s, r.y1 - 6 * s + float(i) * 3 * s, kPaper, 5 * s, s, 20 + float(i));
    if (over(r)) p.t.box(r.x0, r.y0, r.x1 - 6 * s, r.y1 - 6 * s, kWash);
    p.type(r.x0 + 9 * s, r.y0 + 16 * s, g.papers.size() == 1 ? "1 paper" : say("%zu papers", g.papers.size()), 13, soonest <= 24 ? kRed : kInk);
    hots_.push_back({r, [this, &g] {
        if (g.papers.empty()) return;
        open_ = std::min_element(g.papers.begin(), g.papers.end(), [](auto& a, auto& b) { return a.kind != b.kind ? a.kind < b.kind : a.due < b.due; })->id, choice_ = -1, readTop_ = 0, sound::play(sound::Cue::Paper);
    }, {}, "papers"});
}
// What an answer does, in small signs side by side: blue for a gain, red for a loss, with the arms of whoever it is about. The whole sentence comes with the pointer. Returns how high they stand; without `draw` it only measures.
float signs(Paint& p, const std::vector<app::Paper::Sign>& l, float x, float y, float wide, bool draw, float mx, float my, std::string* hint) {
    const float s = p.s, high = 17 * s, gap = 4 * s;
    float at = x, top = y;
    for (auto& q : l) {
        const bool arms = !q.country.empty() && Paint::known(q.country);
        const std::string text = arms || q.country.empty() ? q.text : q.country + " " + q.text;
        const float w = p.t.width(text, {12 * s, 0, 0, 0.012f, Text::Sign}) + (arms ? 27 : 13) * s;
        if (at > x && at + w > x + wide) at = x, top += high + gap;
        if (draw) {
            const uint32_t ink = q.good ? kBlue : kRed;
            const Rect r{at, top, at + w, top + high};
            const bool near = r.has(mx, my);
            p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(ink, near ? 0.26f : 0.12f)), p.t.box(r.x0, r.y0, r.x0 + 2 * s, r.y1, ink);
            if (arms) p.emblem(at + 12 * s, top + high / 2, 6.5f * s, q.country);
            p.sign(at + (arms ? 22 : 7) * s, top + 12.6f * s, text, 12, mix(ink, kInk, 0.25f));
            if (near && hint) *hint = q.hint;
        }
        at += w + gap;
    }
    return l.empty() ? 0 : top + high - y;
}
// One paper. An answer is pointed at first and signed then: its price is read before it is paid.
void Ui::paperSheet(Paint& p, app::Game& g) {
    size_t at = 0;
    while (at < g.papers.size() && g.papers[at].id != open_) ++at;
    if (at == g.papers.size()) { open_.clear(); return; }
    if (g.papers[at].kind != app::Paper::Question) { const app::Paper copy = g.papers[at]; copy.id.starts_with("crisis:") ? crisisSheet(p, g, copy) : copy.id.starts_with("opening:") && !about_ && firstPage(p, g, copy) ? void() : readSheet(p, g, copy); return; }
    const app::Paper& q = g.papers[at];
    if (!wire_.empty() && wire_.find(q.title) != wire_.npos) wire_.clear(), wireSays_.clear();       // the slip that announced it: he has it before him
    const float s = p.s, l = std::max(1.0f, s), w = 560 * s, inner = w - 72 * s;
    std::vector<std::string> body;
    for (size_t i = 0; i <= q.text.size();) {
        const size_t e = std::min(q.text.find('\n', i), q.text.size());
        for (auto& line : p.wrap(q.text.substr(i, e - i), 14.5f, inner)) body.push_back(line);
        body.push_back(""), i = e + 1;
    }
    // Two plain answers of a paper of state are signed at once; all others show what they cost.
    auto wide = [&](const std::string& t, float size) { return p.t.width(t, {size * s, 0, 0, 0, Text::Typewriter}); };
    const bool plain = q.answers.size() == 2 && q.answers[0].price.empty() && wide(q.answers[0].word, 16) < 176 * s && wide(q.answers[1].word, 14) < 140 * s;
    std::vector<std::vector<std::string>> prices, names;
    if (!plain) for (size_t i = 0; i < q.answers.size(); ++i) names.push_back(p.wrap(q.answers[i].word, 14.5f, inner - 34 * s - (int(i) == q.standing ? 130 * s : 0)));
    float rows = 0;
    std::vector<float> under;                                   // the signs of each
    const float stood = q.stands.empty() ? 0 : signs(p, q.stands, 0, 0, inner, false, 0, 0, nullptr) + 14 * s;
    if (!plain) for (auto& a : q.answers) prices.push_back(a.price.empty() ? std::vector<std::string>{} : p.wrap(shares(a.price), 12.5f, inner - 34 * s)), under.push_back(signs(p, a.signs, 0, 0, inner - 22 * s, false, 0, 0, nullptr)), rows += (30 + float(prices.back().size()) * 15 + float(names[prices.size() - 1].size() - 1) * 17) * s + (under.back() > 0 ? under.back() + 3 * s : 0);
    const std::vector<std::string> head = p.wrap(q.title, 22, inner - 110 * s);
    // What does not fit is read on; the answers are always in sight.
    const float bare = (168 + float(head.size() - 1) * 24) * s + rows + stood;
    const int fits = std::max(3, int((p.v.h - 16 * s - bare) / (19 * s))), lines = int(body.size()), last = lines > fits ? lines - fits + 2 : 0, seen = last ? fits - 1 : lines;
    if (scrolled_ != q.id) scrolled_ = q.id, readTop_ = 0;
    readTop_ = std::clamp(readTop_, 0, last);
    const float h = bare + float(last ? fits : lines) * 19 * s, x0 = std::floor(p.v.w - 12 * s - w), y0 = std::floor(std::max(8 * s, std::min(56 * s, p.v.h - 12 * s - h)));       // at the right: the map it speaks of stays in sight
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, q.state ? 34 : 20));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, [this](int d) { readTop_ -= d * 3; }});
    hots_.push_back({{12 * s, 6 * s, 45 * s, kHud * s}, [this] { openMenu(); }});       // the menu of hud.cpp: whoever wants to save or to leave need not decide first
    const Laid laid = lay(p, 19);
    clipped(p, g, {x0, y0, x0 + w, y0 + h}, q.id);
    p.sheet({x0, y0, x0 + w, y0 + h}, 15);
    const float x = x0 + 36 * s, e = x0 + w - 36 * s;
    float y = y0 + 50 * s;
    // A letter from abroad bears the arms of whoever writes, at the left of its heading.
    if (!q.flag.empty()) p.emblem(x0 + 19 * s, y0 + 44 * s, 12 * s, q.flag);
    p.type(x, y, head[0], 22);
    for (size_t i = 1; i < head.size(); ++i) p.type(x, y += 24 * s, head[i], 22);
    p.type(e, y0 + 50 * s, dateOf(g.war->hour / 24), 13, kFaint, Right);
    std::string by = q.from + (q.state ? ", for signature by " : ", answer by ") + dateOf(q.due / 24);
    if (q.placed && p.t.width(by, {13 * s, 0, 0, 0.012f, Text::Sign}) > e - x - 100 * s) by = q.from + ", by " + dateOf(q.due / 24);         // the button to the map stands beside it
    p.sign(x, y + 20 * s, by, 13, kFaint);
    y += 34 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 28 * s;
    for (int i = readTop_; i < std::min(lines, readTop_ + seen); ++i) p.type(x, y + float(i - readTop_) * 19 * s, body[size_t(i)], 14.5f);
    y += float(last ? fits : lines) * 19 * s;
    if (last) {
        const bool more = readTop_ < last;
        button(p, {e - 88 * s, y - 34 * s, e, y - 12 * s}, more ? "Read more" : "From the top", 0, false, [this, more, seen] { readTop_ = more ? readTop_ + seen - 1 : 0, sound::play(sound::Cue::Paper); }, kBlue, "read:on");
    }
    y -= 14 * s;
    if (stood > 0) signs(p, q.stands, x, y - 2 * s, e - x, true, mx_, my_, &hint_), y += stood;
    auto sign = [this, &g, id = q.id](int n) {
        if (id.starts_with("ally:")) did("send");
        if (id.starts_with("act:")) ++did_["paper:" + id.substr(4, id.find(':', 4) - 4)];                // what was asked of him, by name: steps.tsv
        if (id.starts_with("order:")) did("paper:order");
        if (id.starts_with("order:") && id.find(":stand:") != id.npos && !n && g.war) warWord_ = g.war->hour;
        did("paper"), g.answers.push_back({id, n}), g.report(say("answer %d: ", n + 1) + id), open_.clear(), choice_ = -1;
        sound::play(sound::Cue::Stamp), paperDone(g);
    };
    if (!plain) for (size_t i = 0; i < q.answers.size(); ++i) {
        const Rect row{x - 8 * s, y, e + 8 * s, y + (26 + float(prices[i].size()) * 15 + float(names[i].size() - 1) * 17) * s + (under[i] > 0 ? under[i] + 3 * s : 0)};
        const bool on = choice_ == int(i);
        if (on || row.has(mx_, my_)) p.t.box(row.x0, row.y0, row.x1, row.y1, on ? kWash : alpha(kInk, 0.06f));
        p.t.frame(x, y + 7 * s, x + 11 * s, y + 18 * s, l, kInk);
        if (on) p.cross(x + 5.5f * s, y + 12.5f * s, 5 * s, 2 * s, kBlue);
        float end = 0;
        for (size_t k = 0; k < names[i].size(); ++k) end = p.type(x + 22 * s, y + (17 + float(k) * 17) * s, names[i][k], 14.5f, on ? kBlue : kInk);
        const float low = float(names[i].size() - 1) * 17 * s;
        if (int(i) == q.standing) p.sign(x + 32 * s + end, y + low + 17 * s, "if you do not answer", 12, kFaint);
        for (size_t k = 0; k < prices[i].size(); ++k) p.type(x + 22 * s, y + low + (33 + float(k) * 15) * s, prices[i][k], 12.5f, kFaint);
        signs(p, q.answers[i].signs, x + 22 * s, y + low + (24 + float(prices[i].size()) * 15) * s, inner - 22 * s, true, mx_, my_, &hint_);
        hots_.push_back({row, [this, i] { choice_ = int(i); }, {}, say("answer:%zu", i + 1)});
        y = row.y1 + 4 * s;
    }
    const Rect ok{x, y0 + h - 58 * s, x + 190 * s, y0 + h - 26 * s};
    const bool ready = plain || choice_ >= 0;
    const uint32_t ink = ready ? kRed : alpha(kFaint, 0.5f);
    stamp(p, ok, plain ? q.answers[0].word : "Sign", ink);
    hots_.push_back({ok, ready ? std::function<void()>([this, sign, plain] { sign(plain ? 0 : choice_); }) : std::function<void()>{}, {}, "decide:yes"});
    if (plain) button(p, {e - 150 * s, y0 + h - 55 * s, e, y0 + h - 29 * s}, q.answers[1].word.c_str(), 0, false, [sign] { sign(1); }, kInk, "decide:no");
    else button(p, {e - 100 * s, y0 + h - 55 * s, e, y0 + h - 29 * s}, "Later", 0, false, [this, &g] { sound::play(sound::Cue::Slide), open_.clear(), paperDone(g); }, kInk, "decide:later");
    if (q.placed && !plain) button(p, {e - 88 * s, y0 + 58 * s, e, y0 + 80 * s}, "On the map", 0, false, [this, &g, at = Spot{q.x, q.y}] { open_.clear(), g.lookAt(at.x, at.y, 500e3); }, kBlue, "paper:where");
    if (!plain && g.papers.size() > 1) button(p, {e - 212 * s, y0 + h - 55 * s, e - 108 * s, y0 + h - 29 * s}, "Next paper", 0, false, [this, next = g.papers[(at + 1) % g.papers.size()].id] { open_ = next, choice_ = -1; }, kBlue, "papers:next");
}

// ---- Other countries --------------------------------------------------------------------------------------------------------------
void Ui::attackSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const std::string victim = c.nations[size_t(attack_)].name;
    const float s = p.s, l = std::max(1.0f, s), w = 500 * s, inner = w - 64 * s;
    std::vector<std::string> body;
    auto add = [&](const std::string& text) { for (auto& q : p.wrap(text, 14, inner)) body.push_back(q); };
    int theirs = 0, men = 0;
    for (auto& k : c.sightings(g.nation)) if (k.nation == attack_) ++theirs, men += k.men;
    const int whole = (c.reckoned(g.nation, uint8_t(attack_)).divisions + 5) / 10;
    // Beyond the chart: what such a war is and what it is not, before he signs.
    if (const campaign::Beyond* far = c.beyondOf(uint8_t(attack_))) {
        add("No army, ship or aircraft that you lead can go there yet: it lies beyond the map. What such a war changes is this:");
        add("- What we have agreed with it ends, and it sells us nothing more.");
        add("- We can arm whoever fights it, and it can arm whoever fights us.");
        // The greatest of our lands that its army can come for, and what stands out there.
        auto named = [&](std::vector<int> l) {
            std::sort(l.begin(), l.end(), [&](int x, int y) { const auto &a = c.farLand->pieces[size_t(x)], &b = c.farLand->pieces[size_t(y)]; return a.people != b.people ? a.people > b.people : x < y; });
            std::string t;
            for (size_t i = 0; i < l.size() && i < 4; ++i) t += (i ? i + 1 == std::min<size_t>(4, l.size()) ? " and " : ", " : "") + c.farLand->pieces[size_t(l[i])].name;
            return t;
        };
        const campaign::Afield::Way *ours = c.wayOf(g.nation), *his = c.wayOf(uint8_t(attack_));
        if (const auto l = c.farWithin(uint8_t(attack_), g.nation); his && !l.empty()) add("- Its army can come for " + named(l) + ". " + (ours && ours->men >= 5000 ? "Some " + thousands((ours->men + 5000) / 10000 * 10000) + " men of ours out there would have to hold them." : "Nobody of ours is there to hold them."));
        auto l = c.farWithin(g.nation, uint8_t(attack_));
        std::erase_if(l, [&](int k) { const auto& b = c.farLand->pieces[size_t(k)].beside; return std::none_of(b.begin(), b.end(), [&](int16_t o) { return int(c.farHolds[size_t(o)]) == g.nation; }); });
        if (ours && ours->men >= 30000 && !l.empty()) add("- Our own men out there may march into " + named(l) + ", if their staffs think themselves strong enough.");
        body.push_back("");
        if (far->divisions + far->brigades > 0) add("It has some " + thousands(std::max(1, (far->men + 5000) / 10000) * 10000) + " men under arms, by the yearbooks.");
    } else add(theirs ? say("We know of %d divisions there, about %s men", theirs, thousands(men).c_str()) + (whole > theirs + 2 ? say(", and reckon with about %d.", whole < 12 ? whole : (whole + 2) / 5 * 5) : ".") : "We know little of its army.");
    body.push_back("");
    bool any = false;
    if (c.cabinets) { for (uint8_t n : c.wouldFight(g.nation, uint8_t(attack_))) add("Our embassies expect war with " + the(c.nations[n].name) + " within days."), any = true; }
    else for (auto& a : c.answers) if (a.war && a.victim == attack_ && (!a.by || a.by == g.nation) && a.nation != g.nation && !c.enemies(a.nation, g.nation) && !c.friends(a.nation, g.nation))
        add(capital(the(c.nations[a.nation].name)) + say(" would be at war with us within %d day%s.", a.days, a.days == 1 ? "" : "s")), any = true;
    if (!any) add("Nobody has promised to help it.");
    if (c.cabinets && c.cabinets.power[g.nation] >= 0 && c.cabinets.power[size_t(attack_)] >= 0) {
        const auto& s = c.cabinets.states;
        const int me = c.cabinets.power[g.nation], him = c.cabinets.power[size_t(attack_)];
        if (s.pledged(me, him, -1) >= 12) body.push_back(""), add("It has our word. Everybody else to whom we have promised something will draw their own conclusions.");
        else if (s.pact(me, him)) body.push_back(""), add("We have signed a pact not to attack it. Nobody will trust our signature after that.");
    }
    const float h = (156 + float(body.size()) * 18) * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 16);
    p.sheet({x0, y0, x0 + w, y0 + h}, 16);
    const float x = x0 + 32 * s, e = x0 + w - 32 * s;
    p.title(x, y0 + 44 * s, victim, 32), p.sign(e, y0 + 44 * s, "neutral", 13, kFaint, Right);
    p.t.box(x, y0 + 56 * s, e, y0 + 56 * s + l, alpha(kInk, 0.7f));
    float y = y0 + 84 * s;
    for (auto& q : body) p.type(x, y, q, 14), y += 18 * s;
    button(p, {x, y0 + h - 50 * s, x + 150 * s, y0 + h - 24 * s}, "Declare war", 0, false, !decides() ? std::function<void()>{} : [this, &g] {
        const Answer a = g.war->declare(g.nation, uint8_t(attack_));
        g.report("declare " + g.war->nations[size_t(attack_)].name + ": " + campaign::words(a));
        if (a != Answer::Yes) refusal_ = capital(campaign::words(a)), refusedAt_ = -1;
        else sound::play(sound::Cue::Stamp);
        attack_ = 0;
    }, kRed);
    button(p, {e - 150 * s, y0 + h - 50 * s, e, y0 + h - 24 * s}, "Leave it in peace", 0, false, [this] { attack_ = 0; }, kBlue, "button:Peace");
}
}  // namespace ui
