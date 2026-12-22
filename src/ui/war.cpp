// The war above the battles: the same table with other papers. Which armies there are and what they are about, the war
// diary with what matters at the height one looks from, the books of losses, the report every morning, and the end.
#include "ui.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 280, kEdge = 12;

static std::string thousands(int64_t n) {
    std::string s = std::to_string(n);
    for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
    return s;
}
static std::string about(int64_t n) { return n < 100 ? "few" : "about " + thousands(n < 5000 ? (n + 50) / 100 * 100 : (n + 500) / 1000 * 1000); }       // of the enemy, one never knows it to the man
static bool starts(const std::string& s, const std::string& w) { return s.compare(0, w.size(), w) == 0; }
static bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }

static std::string bare(std::string s) { if (size_t i = s.find(" ("); i != std::string::npos) s.resize(i); return s; }        // the sign shows the wheels
// "Polish 15th Infantry Division": their numbers are the same as ours.
static std::string people(const std::string& nation) {
    for (auto [a, b] : {std::pair{"Poland", "Polish"}, {"France", "French"}, {"United Kingdom", "British"}, {"Soviet Union", "Soviet"}, {"Slovakia", "Slovak"}, {"Belgium", "Belgian"}, {"Netherlands", "Dutch"}, {"Norway", "Norwegian"}, {"Denmark", "Danish"}, {"Italy", "Italian"}, {"Finland", "Finnish"}, {"Romania", "Romanian"}, {"Yugoslavia", "Yugoslav"}, {"Greece", "Greek"}, {"Hungary", "Hungarian"}})
        if (nation == a) return b;
    return nation;
}
// ---- Words --------------------------------------------------------------------------------------------------------
std::string Ui::near(const app::Game& g, double x, double y) const {
    const City* best = nullptr;
    double d = 1e12;
    for (auto& c : g.war->ground->cities) {
        if (c.people < 15) continue;
        const double e = std::hypot(g.war->ground->mapX(c.cell) - x, g.war->ground->mapY(c.cell) - y) * (c.people < 60 ? 1.6 : 1);     // rather by a place one knows
        if (e < d) d = e, best = &c;
    }
    if (!best) return "the field";
    const double dx = x - g.war->ground->mapX(best->cell), dy = y - g.war->ground->mapY(best->cell);
    d = std::hypot(dx, dy) / 1000;
    if (d < 7) return best->name;
    static const char* way[] = {"E", "NE", "N", "NW", "W", "SW", "S", "SE"};
    return say("%d km %s of %s", d < 30 ? int(std::lround(d)) : int(std::lround(d / 5)) * 5, way[int(std::lround(std::atan2(dy, dx) / 0.785398)) & 7], best->name.c_str());
}
static std::string at(const std::string& place) { return place[0] >= '0' && place[0] <= '9' ? place : "at " + place; }
static std::string to(const std::string& place) { return place[0] >= '0' && place[0] <= '9' ? "a point " + place : place; }

std::string Ui::doing(const app::Game& g, const Unit& u) const {
    const Campaign& c = *g.war;
    const Ground& r = *c.ground;
    const std::string here = u.cell >= 0 ? at(near(g, r.mapX(u.cell), r.mapY(u.cell))) : "";
    const std::string there = u.target >= 0 ? to(near(g, r.mapX(u.target), r.mapY(u.target))) : here;
    std::string s;
    switch (u.state) {
    case State::Mobilising: return "Mobilising " + here + (u.ready > c.hour ? ", ready on " + dateOf(u.ready / 24) : "") + ".";
    case State::Withdrawing: return "Giving way " + here + ".";
    case State::Routed: return "In flight " + here + ".";
    case State::Away: return "Fighting " + here + ".";
    case State::Destroyed: return "Destroyed.";
    case State::Captured: return "Taken prisoner.";
    case State::Interned: return "Interned.";
    default: break;
    }
    if (u.train != Rail::None) return (u.train == Rail::Riding ? "On the railway to " : u.train == Rail::Unloading ? "Leaving the train at " : "Entraining for ") + there + ".";
    const double far = u.target >= 0 && u.cell >= 0 ? r.metres(u.cell, u.target) / 1000 : 0;
    if (u.wait > 0 && u.target >= 0 && far > 6) s = "Ordered to " + there + ", sets off in " + std::to_string(u.wait) + (u.wait == 1 ? " hour." : " hours.");
    else if (u.assault >= 0) s = "Attacking " + to(near(g, r.mapX(u.assault), r.mapY(u.assault))) + ".";
    else if (u.mission == Mission::Attack && far > 6) s = "Advancing on " + there + say(", %d km to go.", int(far));
    else if (u.mission == Mission::Withdraw && far > 6) s = "Withdrawing to " + there + ".";
    else if (u.mission == Mission::Refuge) s = "Making for the border.";
    else if (u.next >= 0 && far > 6) s = "Marching to " + there + say(", %d km to go.", int(far));
    else s = (u.mission == Mission::Reserve ? "In reserve " : c.hostileNear(u.cell, u.nation) ? "Holding " : "Resting ") + here + ".";
    if (u.cut >= 24) s += say(" Cut off for %d day%s.", u.cut / 24, u.cut >= 48 ? "s" : "");
    return s;
}
std::string Ui::doing(const app::Game& g, int hq) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(hq)];
    const std::string goal = q.objective >= 0 ? to(near(g, c.ground->mapX(q.objective), c.ground->mapY(q.objective))) : "";
    if (!c.war(q.nation)) return "At peace.";
    switch (q.plan) {
    case Hq::Drive: return goal.empty() ? "Advancing." : "Driving on " + goal + ".";
    case Hq::Trap: return goal.empty() ? "Closing a pocket." : "Closing a pocket behind " + goal + ".";
    case Hq::Broad: return "Pressing on along its whole front.";
    case Hq::Halt: return "Halted, to rest and bring up supply.";
    case Hq::Line: return "Holding its line.";
    case Hq::Strike: return goal.empty() ? "Striking back." : "Striking at " + goal + ".";
    case Hq::FallBack: return "Falling back.";
    case Hq::Flee: return "Making for the border.";
    default: return q.stance == Stance::Attack ? "About to attack." : "Holding its line.";
    }
}

std::vector<int> Ui::under(const app::Game& g, int hq) const {
    std::vector<int> out;
    const Campaign& c = *g.war;
    for (size_t i = 0; i < c.units.size(); ++i) {
        if (c.units[i].gone_()) continue;
        int h = c.units[i].hq;
        while (h >= 0 && h != hq) h = c.hqs[size_t(h)].parent;
        if (h == hq) out.push_back(int(i));
    }
    return out;
}
Spot Ui::middle(const app::Game& g, const std::vector<int>& units) const {
    Spot s{};
    double n = 0;
    for (int i : units) if (int cell = g.war->units[size_t(i)].cell; cell >= 0) s.x += g.war->ground->mapX(cell), s.y += g.war->ground->mapY(cell), ++n;
    if (n) s.x /= n, s.y /= n;
    return s;
}
bool Ui::commanded(const app::Game& g, int key) const {
    if (key < 0) return false;
    if (key >= kStaff) return size_t(key - kStaff) < g.war->hqs.size() && g.war->hqs[size_t(key - kStaff)].nation == g.nation;
    return size_t(key) < g.war->units.size() && g.war->units[size_t(key)].nation == g.nation && !g.war->units[size_t(key)].gone_();
}

// ---- What happens ---------------------------------------------------------------------------------------------------
void Ui::warBegin(app::Game& g) {
    news_.clear(), mornings_.clear(), warHeard_ = 0, reached_ = fell_ = -1, morning_ = end_ = endShown_ = false, warScroll_ = 0;
    warHour_ = g.war ? g.war->hour : -1;
}

// The engine tells its events in plain sentences. What they are about, whether the player would hear of it, and how
// much it matters is read from them here.
void Ui::hear(app::Game& g, const Event& e) {
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    std::string t = e.text;
    News n{e.hour, "", 0, 1, e.cell >= 0, {}};
    if (n.placed) n.at = {c.ground->mapX(e.cell), c.ground->mapY(e.cell)};
    auto add = [&] {
        news_.push_back(n);
        if (n.mark == 2 && n.weight > 1 && aloft_) sound::play(sound::Cue::Telephone);
    };
    if (size_t i = t.find(" at "); i != std::string::npos && i + 8 < t.size() + 1 && t[i + 6] == ':') t.erase(i, 9);          // the engine has its own hour
    // A decision of a government: "France: Declares war on Germany".
    for (auto& k : c.nations) if (!k.name.empty() && starts(t, k.name + ": ")) {
        const bool war = has(t, "eclares war") || has(t, "nvades") || has(t, " enter eastern"), over = has(t, "last organised resistance");
        n.text = t;
        const size_t verb = k.name.size() + 2;                  // "France: Declares war" reads better as a sentence
        if (const size_t end = std::min(t.find(' ', verb), t.size()); t[end - 1] == 's' && end > verb + 3) n.text = k.name + " " + char(t[verb] | 32) + t.substr(verb + 1);
        n.weight = war || over ? 3 : has(t, "obilis") ? 2 : 1, n.placed = false;
        n.mark = over ? (c.enemies(me, uint8_t(&k - c.nations.data())) ? 1 : 2) : war && has(t, "on Germany") ? 2 : 0;
        if (over) n.text = k.name + " lays down its arms";
        add();
        if (war && !starts(t, "Germany: ")) warHappens(g, WarDeclared, n.text, {});
        return;
    }
    // A town: "Kielce falls to Germany", "Kraków is retaken by Poland".
    if (has(t, " falls to ") || has(t, " is retaken by ")) {
        uint8_t who = 0;
        for (size_t i = 1; i < c.nations.size(); ++i) if (!c.nations[i].name.empty() && t.size() > c.nations[i].name.size() && t.compare(t.size() - c.nations[i].name.size(), std::string::npos, c.nations[i].name) == 0) who = uint8_t(i);
        const int k = e.cell >= 0 ? c.ground->city[size_t(e.cell)] : -1;
        const City* city = k >= 0 ? &c.ground->cities[size_t(k)] : nullptr;
        n.weight = city && city->capital ? 3 : city && city->people >= 150 ? 2 : 1;
        n.mark = c.friends(me, who) ? 1 : c.enemies(me, who) ? 2 : 0, n.text = t;
        add();
        if (n.mark == 1) warHappens(g, TownTaken, t, n.at);
        if (n.mark == 2) warHappens(g, TownLost, t, n.at);
        return;
    }
    if (has(t, " prepares to defend itself")) {
        const int k = e.cell >= 0 ? c.ground->city[size_t(e.cell)] : -1;
        n.weight = 2, n.text = t;
        if (k >= 0 && c.ground->cities[size_t(k)].capital) add();
        return;
    }
    // A headquarters or a division, by the longest name that fits.
    const Hq* hq = nullptr;
    const Unit* unit = nullptr;
    int who = -1;
    size_t fit = 0;
    for (auto& q : c.hqs) if (q.name.size() > fit && starts(t, q.name + " ")) hq = &q, fit = q.name.size();
    for (size_t i = 0; i < c.units.size(); ++i) if (auto& u = c.units[i]; u.name.size() > fit && starts(t, u.name + " ") && (e.cell < 0 || u.cell == e.cell || u.endCell == e.cell || u.gone_())) unit = &u, who = int(i), fit = u.name.size();
    if (unit) {
        const bool lost = has(t, "lays down its arms") || has(t, "is destroyed") || has(t, "is interned");
        n.text = t;
        if (unit->nation == me) {
            n.mark = lost ? 2 : 0, n.weight = lost ? 2 : 1;
            if (!lost && has(t, "leaves by rail")) n.weight = 1;
            add();
            if (lost) warHappens(g, FormationLost, t, n.at);
        } else if (lost && (hostile(c, me, unit->nation) ? reportOf(c, me, who) != nullptr : true)) {
            n.mark = c.enemies(me, unit->nation) ? 1 : 0, n.weight = 1;
            n.text = t = (t.find(people(c.nations[unit->nation].name)) == 0 ? "" : people(c.nations[unit->nation].name) + " ") + bare(unit->name) + t.substr(fit);
            add();
            if (n.mark) warHappens(g, EnemyLost, t, n.at);
        }
        return;
    }
    if (hq) {
        n.weight = 2;
        if (hq->nation == me || c.friends(me, hq->nation)) { n.text = t; add(); return; }
        if (!c.enemies(me, hq->nation)) return;
        bool seen = false;                                      // of the enemy we know what our own troops can see
        for (int i : under(g, int(hq - c.hqs.data()))) if (auto* k = reportOf(c, me, i)) seen |= c.hour - k->hour <= kStale;
        if (!seen) return;
        n.text = hq->name + (has(t, "falls back") ? " falls back" : " strikes back"), n.mark = has(t, "falls back") ? 1 : 0;
        add();
    }
}

void Ui::warHappens(app::Game& g, WarHappening k, const std::string& text, Spot at) {
    const int hold = warHolds_[k];
    if (g.paused && k != MorningReport) return;
    if (hold == 2) g.paused = true;
    else if (hold == 1 && g.speed > 12) g.speed = 12;           // the design's "Campaign": a day in two minutes
    else if (k != MorningReport) return;
    wire_ = text, wireAt_ = at, wiredAt_ = time_, wireTick_ = int(g.minutes()), wireOpens_ = k == MorningReport ? MorningPaper : Nothing;
    sound::play(sound::Cue::Telephone);
    g.report((hold ? "war held: " : "slip: ") + text);
}

void Ui::warUpdate(app::Game& g) {
    if (!g.war) return;
    Campaign& c = *g.war;
    if (c.hour < warHour_ || c.events.size() < warHeard_) warBegin(g);         // it was begun again
    for (; warHeard_ < c.events.size(); ++warHeard_) hear(g, Event(c.events[warHeard_]));
    std::erase_if(g.formations, [&](int k) { return k < kStaff && c.units[size_t(k)].gone_(); });
    if (mornings_.empty()) mornings_.push_back({c.hour, c.nations});
    if (c.hour == warHour_) return;
    // Every hour that has passed.
    for (int h = warHour_ + 1; h <= c.hour; ++h) if (h % 24 == morningAt_) {
        mornings_.push_back({h, c.nations});
        if (c.hour - h < 24) warHappens(g, MorningReport, "Morning report, " + dateOf(h / 24), {});
    }
    warHour_ = c.hour;
    int foe = -1;
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == "Poland") foe = int(i);
    if (foe < 0) return;
    int capital = -1;
    for (auto& t : c.ground->cities) if (t.capital && t.country == foe) capital = t.cell;
    if (capital >= 0 && reached_ < 0) for (auto& u : c.units) if (u.nation == g.nation && u.inField() && c.ground->apart(u.cell, capital) <= 2) { reached_ = c.hour; break; }
    if (capital >= 0 && fell_ < 0 && c.owner[size_t(capital)] != foe) fell_ = c.hour;
    if (!endShown_ && c.nations[size_t(foe)].fallen) {
        endShown_ = true, g.paused = true, wire_.clear();
        if (aloft_) end_ = true;
        else wire_ = "The campaign in Poland is over", wiredAt_ = time_, wireOpens_ = EndPaper;
        sound::play(sound::Cue::Paper);
        g.report("campaign over");
    }
}

// ---- Mouse and keys ---------------------------------------------------------------------------------------------------
int Ui::counterAt(const app::Game& g, float x, float y) const {
    for (size_t i = g.counters.size(); i-- > 0;) if (auto& k = g.counters[i]; Rect{k.x0, k.y0, k.x1, k.y1}.has(x, y)) return int(i);
    return -1;
}
bool Ui::warDown(float, float, int button, app::View&, app::Game&) {
    if (button == SDL_BUTTON_RIGHT) return rightDown_ = true;
    return boxing_ = true;
}
bool Ui::warUp(float x, float y, int button, int clicks, app::View& v, app::Game& g) {
    Campaign& c = *g.war;
    const int on = counterAt(g, x, y);
    if (button == SDL_BUTTON_RIGHT) {
        if (!rightDown_) return onPaper_;
        rightDown_ = false;
        if (moved_) return true;
        Spot to;
        if (!v.pick(x, y, to.x, to.y)) return true;
        const int cell = c.ground->cellAt(to.x, to.y);
        int sent = 0, asked = 0;
        for (int k : g.formations) if (k < kStaff && commanded(g, k) && cell >= 0) {
            ++asked;
            const bool enemy = c.enemies(g.nation, c.owner[size_t(cell)]);
            if (c.order(k, enemy ? Mission::Attack : Mission::Hold, cell)) ++sent, g.report("division " + c.units[size_t(k)].name + ": " + (enemy ? "attack " : "go to ") + near(g, to.x, to.y));
        }
        if (sent) sound::play(sound::Cue::Pencil);
        if (asked > sent) refusal_ = sent ? say("%d cannot", asked - sent) : "It cannot", refusedAt_ = -1;
        return true;
    }
    if (button != SDL_BUTTON_LEFT) return false;
    if (!boxing_) return onPaper_;
    boxing_ = false;
    const bool add = (mod_ & SDL_KMOD_SHIFT) != 0;
    auto& chosen = g.formations;
    auto toggle = [&](int k) { if (auto it = std::find(chosen.begin(), chosen.end(), k); it != chosen.end()) chosen.erase(it); else chosen.push_back(k); };
    if (moved_) {
        const Rect r{std::min(x, pressX_), std::min(y, pressY_), std::max(x, pressX_), std::max(y, pressY_)};
        if (!add) chosen.clear();
        for (auto& k : g.counters) {
            if (!r.has((k.x0 + k.x1) / 2, (k.y0 + k.y1) / 2)) continue;
            if (k.key >= kStaff) { if (commanded(g, k.key) && std::find(chosen.begin(), chosen.end(), k.key) == chosen.end()) chosen.push_back(k.key); }
            else for (int i : k.units) if (commanded(g, i) && std::find(chosen.begin(), chosen.end(), i) == chosen.end()) chosen.push_back(i);
        }
        return true;
    }
    if (on < 0) { if (!add) chosen.clear(); return true; }
    const auto& k = g.counters[size_t(on)];
    if (k.key >= kStaff) {
        if (add) toggle(k.key); else chosen = {k.key};
        return true;
    }
    if (clicks >= 2 && k.units.size() > 1) { chosen.assign(k.units.begin(), k.units.end()); return true; }          // the whole stack
    if (add) { toggle(k.units[0]); return true; }
    // The next one of the stack, each time it is clicked.
    size_t next = 0;
    if (chosen.size() == 1) for (size_t i = 0; i < k.units.size(); ++i) if (k.units[i] == chosen[0]) next = (i + 1) % k.units.size();
    chosen = {k.units[next]};
    return true;
}
bool Ui::letGo(app::Game& g) {                                  // back to their staffs
    bool any = false;
    Campaign& c = *g.war;
    for (int k : g.formations) for (int i : k < kStaff ? std::vector<int>{k} : under(g, k - kStaff))
        if (commanded(g, i) && c.units[size_t(i)].held) c.release(i), any = true, g.report("division " + c.units[size_t(i)].name + ": released");
    return any;
}
bool Ui::warKey(int code, int k, app::View& v, app::Game& g) {
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9 && (mod_ & (SDL_KMOD_CTRL | SDL_KMOD_SHIFT))) return true;
    if (mod_ & SDL_KMOD_CTRL) return false;
    switch (k) {
    case SDLK_ESCAPE:
        if (!g.formations.empty()) g.formations.clear();
        else leave_ = true;
        return true;
    case SDLK_TAB: papers_ = !papers_; return true;
    case SDLK_L: case SDLK_BACKSPACE: return letGo(g);
    case SDLK_C: {
        std::vector<int> all;
        for (int i : g.formations) if (i < kStaff) all.push_back(i); else for (int u : under(g, i - kStaff)) all.push_back(u);
        if (all.empty()) return false;
        const Spot s = middle(g, all);
        g.lookAt(s.x, s.y, v.camera.dist > 600e3 ? 300e3 : 0);
        return true;
    }
    default: return false;
    }
}

// ---- The papers -------------------------------------------------------------------------------------------------------
static sim::Branch branch(const Campaign& c, const Unit& u) {
    switch (c.types[size_t(u.type)].kind) {
    case Type::Cavalry: return sim::Branch::Cavalry;
    case Type::Motor: return sim::Branch::MotorRifle;
    case Type::Panzer: return sim::Branch::Tank;
    case Type::Fortress: return sim::Branch::Engineer;
    default: return sim::Branch::Rifle;
    }
}
void Ui::division(Paint& p, float x, float y, float h, const Unit& u, const app::Game& g, uint32_t c) const { p.unit(x, y, h, branch(*g.war, u), c, alpha(kPaper, 0)); }
static float share(const Unit& u) { return float(u.men) / float(std::max(1, u.start)); }

void Ui::warOverlay(Paint& p, app::Game& g) {
    const int on = inside_ && !busy() && !hot(mx_, my_) ? counterAt(g, mx_, my_) : -1;         // hot(): the papers of the last frame are gone, so this looks at none
    g.pointed = on >= 0 ? g.counters[size_t(on)].key : -1;
    if (boxing_ && moved_) {
        const float x0 = std::min(mx_, pressX_), y0 = std::min(my_, pressY_), x1 = std::max(mx_, pressX_), y1 = std::max(my_, pressY_), s = p.s;
        const Text::Pen pen{kBlue, kHalo, 1.2f * s, 9 * s, false};
        p.t.box(x0, y0, x1, y1, alpha(kBlue, 0.10f));
        p.t.line(x0, y0, x1, y0, 1.6f * s, 1.6f * s, pen), p.t.line(x1, y0, x1, y1, 1.6f * s, 1.6f * s, pen);
        p.t.line(x0, y1, x1, y1, 1.6f * s, 1.6f * s, pen), p.t.line(x0, y0, x0, y1, 1.6f * s, 1.6f * s, pen);
    }
    clockSheet(p, g), telegram(p, g);
    if (papers_) {
        armySheet(p, g), warDiary(p, g);
        if (!g.formations.empty()) formationSheet(p, g);
    }
    if (hot(mx_, my_)) g.pointed = -1;
    warTag(p, g);
    if (morning_) morningSheet(p, g);
    if (end_) endSheet(p, g);
    if (day_) daySheet(p, g);
    if (leave_) leaveSheet(p, g);
}

// The army groups and armies, and the corps of the one that is chosen.
void Ui::armySheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    struct Row { int hq, depth; };
    std::vector<Row> rows;
    int open = -1;                                              // the army whose corps are shown
    if (!g.formations.empty()) {
        int h = g.formations[0] >= kStaff ? g.formations[0] - kStaff : c.units[size_t(g.formations[0])].hq;
        while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent;
        open = h;
    }
    auto child = [&](int parent, int level, int depth, auto&& self) -> void {
        for (size_t i = 0; i < c.hqs.size(); ++i) {
            const Hq& q = c.hqs[i];
            if (q.nation != g.nation || q.parent != parent || q.level < level) continue;
            rows.push_back({int(i), depth});
            if (q.level == 3) self(int(i), 2, depth + 1, self);
            else if (int(i) == open) self(int(i), 1, depth + 1, self);
        }
    };
    child(-1, 2, 0, child);
    const float s = p.s, l = std::max(1.0f, s), e = kEdge * s, step = 22 * s;
    const size_t most = size_t(std::max(4.0f, (p.v.h * 0.55f - 46 * s) / step));
    if (rows.size() > most) rows.resize(most);
    army_ = {e, e, e + kWide * s, e + 46 * s + float(rows.size()) * step};
    p.sheet(army_, 2);
    hots_.push_back({army_, {}, {}});
    const float x = army_.x0 + 12 * s;
    p.type(x, army_.y0 + 26 * s, c.nations[g.nation].name, 16);
    p.t.box(x, army_.y0 + 34 * s, army_.x1 - 12 * s, army_.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = army_.y0 + 38 * s;
    for (auto& w : rows) {
        const Hq& q = c.hqs[size_t(w.hq)];
        const Rect r{army_.x0 + 5 * s, y, army_.x1 - 5 * s, y + step};
        const bool on = std::find(g.formations.begin(), g.formations.end(), kStaff + w.hq) != g.formations.end();
        if (on) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
        float men = 0, start = 0, sound = 0;
        const auto all = under(g, w.hq);
        for (int i : all) men += float(c.units[size_t(i)].men), start += float(c.units[size_t(i)].start), sound += float(c.units[size_t(i)].cohesion);
        const float cy = y + step / 2, bx = army_.x1 - 48 * s, mx = bx - 23 * s;
        p.sign(x + float(w.depth) * 13 * s, y + 15.5f * s, bare(q.name), q.level == 3 ? 13 : 13.5f, all.empty() ? alpha(kFaint, 0.6f) : q.level == 3 ? kFaint : kInk);
        if (q.level < 3 && !all.empty()) {
            using P = Hq::Plan;
            if (q.plan == P::Drive || q.plan == P::Trap || q.plan == P::Broad || q.plan == P::Strike) p.t.line(mx, cy, mx + 9 * s, cy, 2.5f * s, 2.5f * s, {kBlue}), p.t.line(mx + 8 * s, cy, mx + 17 * s, cy, 10 * s, 0, {kBlue});
            else if (q.plan == P::FallBack || q.plan == P::Flee) p.t.line(mx + 17 * s, cy, mx + 8 * s, cy, 2.5f * s, 2.5f * s, {kRed}), p.t.line(mx + 9 * s, cy, mx, cy, 10 * s, 0, {kRed});
            const float part = men / std::max(1.0f, start);
            p.gauge({bx, cy - 4 * s, bx + 36 * s, cy + 4 * s}, part, part < 0.6f || sound < float(all.size()) * 450 ? kRed : alpha(kInk, 0.75f));
        }
        hots_.push_back({r, [this, &g, h = w.hq, view = p.v.camera.dist] {
            const bool again = g.formations == std::vector<int>{kStaff + h};
            g.formations = {kStaff + h};
            if (again) { const Spot m = middle(g, under(g, h)); if (m.x != 0) g.lookAt(m.x, m.y, view > 1.2e6 ? 700e3 : 0); }
            sound::play(sound::Cue::Paper);
        }, {}, "army:" + q.name});
        y += step;
    }
}

void Ui::formationSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 24 * s;
    const int first = g.formations[0];
    std::string title, small;
    std::vector<std::string> words;
    std::vector<int> all;                                       // the divisions listed
    const Unit* one = g.formations.size() == 1 && first < kStaff ? &c.units[size_t(first)] : nullptr;
    const Report* told = nullptr;
    bool foe = false, held = false;
    if (one) {
        foe = hostile(c, g.nation, one->nation), title = bare(one->name);
        if (foe) {
            told = reportOf(c, g.nation, first), small = c.nations[one->nation].name;
            words = p.wrap(told ? say("Reported %s at %02d:00, %s.", at(near(g, c.ground->mapX(told->cell), c.ground->mapY(told->cell))).c_str(), told->hour % 24, c.hour - told->hour < 24 ? "today" : dateOf(told->hour / 24).c_str()) : "No report.", 13.5f, inner);
        } else {
            for (int h = one->hq; h >= 0; h = c.hqs[size_t(h)].parent) if (c.hqs[size_t(h)].level < 3) small += (small.empty() ? "" : ", ") + c.hqs[size_t(h)].name;
            if (one->nation != g.nation) small = c.nations[one->nation].name;
            words = p.wrap(doing(g, *one), 13.5f, inner), held = one->held;
        }
    } else if (g.formations.size() == 1) {
        const Hq& q = c.hqs[size_t(first - kStaff)];
        foe = hostile(c, g.nation, q.nation), title = bare(q.name), small = q.commander.empty() ? c.nations[q.nation].name : q.commander;
        all = under(g, first - kStaff);
        if (foe) std::erase_if(all, [&](int i) { return !reportOf(c, g.nation, i); });
        words = p.wrap(foe ? say("%zu of its divisions reported.", all.size()) : doing(g, first - kStaff), 13.5f, inner);
    } else {
        for (int k : g.formations) if (k < kStaff) all.push_back(k); else for (int i : under(g, k - kStaff)) all.push_back(i);
        title = say("%zu divisions", all.size());
    }
    int men = 0, start = 0, tanks = 0, broken = 0, guns = 0;
    float supply = 0, sound = 0, rest = 0;
    for (int i : one ? std::vector<int>{first} : all) {
        const Unit& u = c.units[size_t(i)];
        men += u.men, start += u.start, tanks += u.tanks, broken += u.broken, guns += u.guns, held |= u.held;
        supply += float(u.supply) / 1000, sound += float(u.cohesion) / 1000, rest += 1 - float(u.fatigue) / 1000;
    }
    const float n = float(std::max<size_t>(1, one ? 1 : all.size()));
    const float space = (p.v.h - army_.y1) / s - 24 - (54 + float(words.size()) * 16 + 8 + (foe ? 6 : 3 * 16 + 38 + 44)) - 20;        // under the list of armies
    const size_t show = one ? 0 : std::min<size_t>(all.size(), size_t(std::clamp(space / 20, 0.0f, 8.0f))), more = all.size() - (one ? 0 : show);
    const float h = (54 + float(words.size()) * 16 + 8 + (foe ? 0 : 3 * 16 + 38 + (one ? 16 : 0)) + float(show + (!one && more)) * 20 + (foe ? 6 : 44)) * s;
    const float x0 = kEdge * s, y0 = p.v.h - kEdge * s - h;
    unit_ = {x0, y0, x0 + w, y0 + h};
    p.sheet(unit_, 3);
    hots_.push_back({unit_, {}, {}});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    if (one) division(p, x + 14 * s, y0 + 27 * s, 20 * s, *one, g, foe ? kRed : kInk);
    const float tx = one ? x + 38 * s : x;
    while (title.size() > 4 && p.t.width(title, {16 * s, 0, 0, 0, Text::Typewriter}) > r - tx - 14 * s) { do title.pop_back(); while ((title.back() & 0xc0) == 0x80); }
    p.type(tx, y0 + 25 * s, title, 16, foe ? kRed : kInk), p.sign(tx, y0 + 41 * s, small, 12.5f, kFaint);
    if (held) p.t.frame(r - 11 * s, y0 + 14 * s, r, y0 + 25 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y0 + 17 * s, r - 3 * s, y0 + 22 * s, kBlue);
    p.t.box(x, y0 + 49 * s, r, y0 + 49 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 66 * s;
    for (auto& q : words) p.type(x, y, q, 13.5f, foe ? kInk : kBlue), y += 16 * s;
    y += 5 * s;
    if (!foe) {
        std::string line = thousands(men) + " of " + thousands(start) + " men, " + std::to_string(guns) + " guns";
        p.sign(x, y, line, 13), y += 17 * s;
        if (tanks + broken) p.sign(x, y, say("%d tanks running", tanks) + (broken ? say(", %d under repair", broken) : ""), 13);
        else p.sign(x, y, "no tanks", 13, kFaint);
        y += 19 * s;
        auto scale = [&](const char* name, float v, bool bad) { p.sign(x, y, name, 13), p.gauge({x + 98 * s, y - 8 * s, r, y}, v, bad ? kRed : alpha(kInk, 0.75f)), y += 16 * s; };
        scale("Cohesion", sound / n, sound / n < 0.55f), scale("Supply", supply / n, supply / n < 0.4f), scale("Rested", rest / n, rest / n < 0.35f);
        if (one) scale("Dug in", float(one->dug) / 1000, false);
        y += 4 * s;
    }
    for (size_t k = 0; k < show; ++k) {
        const int i = all[k];
        const Unit& u = c.units[size_t(i)];
        const Rect row{x0 + 5 * s, y - 13 * s, r + 7 * s, y + 7 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        division(p, x + 9 * s, y - 3 * s, 11 * s, u, g, kInk);
        std::string name = bare(u.name);
        while (name.size() > 4 && p.t.width(name, {13 * s, 0, 0, 0.012f, Text::Sign}) > r - x - (foe ? 30 : 84) * s) { do name.pop_back(); while ((name.back() & 0xc0) == 0x80); }
        p.sign(x + 25 * s, y + 1.5f * s, name, 13, u.held ? kBlue : kInk);
        if (!foe) p.gauge({r - 46 * s, y - 7 * s, r, y + 1 * s}, share(u) * (0.4f + 0.6f * float(u.cohesion) / 1000), u.cohesion < 450 || u.cut >= 24 ? kRed : alpha(kInk, 0.75f));
        hots_.push_back({row, [&g, i] { g.formations = {i}; }, {}, "member:" + u.name});
        y += 20 * s;
    }
    if (!one && more) p.sign(x + 25 * s, y + 1.5f * s, say("and %zu more", more), 12, kFaint);
    if (foe) return;
    button(p, {r - 80 * s, y0 + h - 34 * s, r, y0 + h - 11 * s}, "Release", 'l', false, held ? std::function<void()>([this, &g] { letGo(g); }) : std::function<void()>{}, kBlue);
}

// ---- War diary, and its other pages ---------------------------------------------------------------------------------
void Ui::warDiary(Paint& p, app::Game& g) {
    const float s = p.s, l = std::max(1.0f, s);
    const Rect r = diary_;
    p.sheet(r, 5);
    hots_.push_back({r, {}, [this](int d) { warScroll_ = std::max(0, warScroll_ + d * 2); }});
    static const char* const title[] = {"War diary", "Losses", "The clock"};
    const float x = r.x0 + 12 * s, rule = r.x0 + 55 * s;
    p.type(x, r.y0 + 26 * s, title[page_], 16);
    pageIcon(p, r.x1 - 46 * s, r.y0 + 21 * s, 0, page_ == 1, [this] { page_ = page_ == 1 ? 0 : 1; }, "losses");
    pageIcon(p, r.x1 - 22 * s, r.y0 + 21 * s, 1, page_ == 2, [this] { page_ = page_ == 2 ? 0 : 2; }, "holds");
    p.t.box(x, r.y0 + 34 * s, r.x1 - 12 * s, r.y0 + 34 * s + l, alpha(kInk, 0.6f));
    if (page_ == 1) return lossesPage(p, g);
    if (page_ == 2) return warEventsPage(p, g);
    p.t.box(rule, r.y0 + 34 * s, rule + l, r.y1 - 10 * s, alpha(kRed, 0.35f));

    // From high up only what shakes Europe; lower down what the theatre hears, and close by what the neighbours do.
    const double dist = p.v.camera.dist, reach = std::max(120e3, dist * 0.8);
    std::vector<const News*> shown;
    for (auto& n : news_) {
        const bool close = n.placed && std::hypot(n.at.x - p.v.camera.x, n.at.y - p.v.camera.y) < reach;
        if (n.weight >= (dist > 2.6e6 ? 3 : 2) || (dist < 1.2e6 && close)) shown.push_back(&n);
    }
    warScroll_ = std::clamp(warScroll_, 0, std::max(0, int(shown.size()) - 3));
    const float room = r.y1 - r.y0 - 50 * s, wide = r.x1 - 12 * s - rule - 8 * s;
    std::vector<std::vector<std::string>> written;
    int last = int(shown.size()) - warScroll_, first = last;
    float used = 16 * s;
    while (first > 0) {
        auto lines = p.wrap(shown[size_t(first) - 1]->text, 13, wide);
        float h = float(lines.size()) * 15 * s + 4 * s;
        if (first < last && shown[size_t(first) - 1]->hour / 24 != shown[size_t(first)]->hour / 24) h += 17 * s;       // a new day begins below it
        if (used + h > room) break;
        written.push_back(std::move(lines)), used += h, --first;
    }
    float y = r.y0 + 40 * s;
    for (int k = first; k < last; ++k) {
        const News& n = *shown[size_t(k)];
        if (k == first || shown[size_t(k) - 1]->hour / 24 != n.hour / 24) {
            std::string day = dateOf(n.hour / 24);
            p.sign(rule + 8 * s, y + 12 * s, day.substr(0, day.rfind(' ')), 12, kFaint), y += 17 * s;
        }
        auto& lines = written[size_t(last - 1 - k)];
        const float h = float(lines.size()) * 15 * s + 4 * s;
        const Rect row{r.x0 + 5 * s, y, r.x1 - 5 * s, y + h};
        if (n.placed && over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        p.type(x, y + 13 * s, say("%02d:00", n.hour % 24), 12, kFaint);
        for (size_t q = 0; q < lines.size(); ++q) p.type(rule + 8 * s, y + (13 + 15 * float(q)) * s, lines[q], 13, n.mark == 2 ? kRed : n.mark == 1 ? kBlue : kInk);
        if (n.placed) hots_.push_back({row, [&g, at = n.at, far = dist > 400e3 ? 250e3 : 0.0] { g.lookAt(at.x, at.y, far); }, [this](int d) { warScroll_ = std::max(0, warScroll_ + d * 2); }, say("news:%d", last - k)});
        y += h;
    }
}

void Ui::lossesPage(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), x = diary_.x0 + 12 * s, r = diary_.x1 - 12 * s;
    float y = diary_.y0 + 52 * s;
    const float c1 = r - 122 * s, c2 = r - 46 * s;
    p.sign(c1, y, "men", 12, kFaint, Right), p.sign(c2, y, "prisoners", 12, kFaint, Right), p.sign(r, y, "tanks", 12, kFaint, Right);
    y += 5 * s;
    std::vector<int> at;
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.war(uint8_t(i)) || c.nations[i].dead + c.nations[i].prisoners > 0) at.push_back(int(i));
    std::stable_sort(at.begin(), at.end(), [&](int a, int b) { return (a == g.nation) > (b == g.nation) || ((a == g.nation) == (b == g.nation) && c.nations[size_t(a)].dead + c.nations[size_t(a)].prisoners > c.nations[size_t(b)].dead + c.nations[size_t(b)].prisoners); });
    for (int i : at) {
        const Nation& n = c.nations[size_t(i)];
        if (y + 24 * s > diary_.y1 - 26 * s) break;
        const bool ours = i == g.nation || c.friends(g.nation, uint8_t(i));
        p.t.box(x, y, r, y + l, kRule), y += 17 * s;
        auto figure = [&](int64_t v) { return v <= 0 ? std::string("-") : ours ? thousands(v) : v < 100 ? "few" : thousands(v < 5000 ? (v + 50) / 100 * 100 : (v + 500) / 1000 * 1000); };
        p.sign(x, y, n.name, 13, i == g.nation ? kInk : c.enemies(g.nation, uint8_t(i)) ? kRed : kInk);
        p.type(c1, y, figure(n.dead), 12.5f, kInk, Right), p.type(c2, y, figure(n.prisoners), 12.5f, kInk, Right), p.type(r, y, figure(n.tanksLost), 12.5f, kInk, Right);
        y += 7 * s;
    }
    p.t.box(x, y, r, y + l, kRule);
    p.sign(x, diary_.y1 - 12 * s, "The enemy's are our estimate.", 11.5f, kFaint);
}

void Ui::warEventsPage(Paint& p, app::Game&) {
    static const char* const what[] = {"A country enters the war", "We take a town", "We lose a town", "We lose a division", "An enemy division gives up", "The morning report"};
    float y = diary_.y0 + 42 * p.s;
    for (int i = 0; i < kWarHappenings; ++i) holdRow(p, y, what[i], warHolds_[i], say("warhold:%d", i));
    const float s = p.s, r = diary_.x1 - 12 * s;
    if (y + 26 * s > diary_.y1) return;
    p.sign(diary_.x0 + 12 * s, y + 17 * s, "comes at", 13.5f), p.type(r - 56 * s, y + 17 * s, morningAt_ < 0 ? "never" : say("%02d:00", morningAt_), 13, kInk, Right);
    button(p, {r - 48 * s, y + 3 * s, r - 26 * s, y + 22 * s}, "-", 0, false, [this] { morningAt_ = morningAt_ < 0 ? 23 : morningAt_ - 1; }, kInk, "morning-");
    button(p, {r - 22 * s, y + 3 * s, r, y + 22 * s}, "+", 0, false, [this] { morningAt_ = morningAt_ >= 23 ? -1 : morningAt_ + 1; }, kInk, "morning+");
}

// ---- The morning report ----------------------------------------------------------------------------------------------
void Ui::morningSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = 700 * s, h = 560 * s, x0 = p.v.w / 2 - w / 2, y0 = p.v.h / 2 - h / 2;
    const Morning& now = mornings_.back();
    const Morning* before = mornings_.size() > 1 ? &mornings_[mornings_.size() - 2] : &mornings_[0];
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 12);
    const float x = x0 + 30 * s, e = x0 + w - 30 * s, mid = x0 + 372 * s;
    float y = y0 + 42 * s;
    p.type(x, y, "Morning report", 22), p.type(e, y, dateOf(now.hour / 24) + say(", %02d:00", now.hour % 24), 13, kFaint, Right);
    y += 12 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f));
    const float top = y + 26 * s;

    // Left: what the armies are about.
    y = top;
    p.sign(x, y, "The armies", 13, kFaint), y += 6 * s;
    int shown = 0;
    for (size_t i = 0; i < c.hqs.size() && shown < 9; ++i) {
        const Hq& q = c.hqs[i];
        if (q.nation != g.nation || q.level != 2) continue;
        const auto all = under(g, int(i));
        if (all.empty()) continue;
        ++shown;
        p.t.box(x, y, mid - 24 * s, y + l, kRule), y += 16 * s;
        p.sign(x, y, q.name, 13.5f);
        float part = 0;
        for (int k : all) part += share(c.units[size_t(k)]) * (0.4f + 0.6f * float(c.units[size_t(k)].cohesion) / 1000) / float(all.size());
        p.gauge({mid - 70 * s, y - 8 * s, mid - 24 * s, y}, part, part < 0.55f ? kRed : alpha(kInk, 0.75f));
        y += 15 * s;
        auto words = p.wrap(doing(g, int(i)), 13, mid - 24 * s - x);
        for (size_t k = 0; k < std::min<size_t>(words.size(), 2); ++k) p.type(x, y, words[k], 13, kBlue), y += 14 * s;
        y -= 6 * s;
    }

    // Right: the last day, the price of it, and who is in trouble.
    y = top;
    p.sign(mid, y, "The last day", 13, kFaint), y += 18 * s;
    std::vector<const News*> best;
    for (auto& n : news_) if (n.hour > now.hour - 24 && n.hour <= now.hour) best.push_back(&n);
    std::stable_sort(best.begin(), best.end(), [](auto* a, auto* b) { return a->weight > b->weight; });
    if (best.size() > 7) best.resize(7);
    std::stable_sort(best.begin(), best.end(), [](auto* a, auto* b) { return a->hour < b->hour; });
    if (best.empty()) p.type(mid, y, "Nothing to report.", 13), y += 16 * s;
    for (auto* n : best) {
        auto words = p.wrap(n->text, 13, e - mid);
        for (size_t k = 0; k < std::min<size_t>(words.size(), 2); ++k) p.type(mid, y, words[k], 13, n->mark == 2 ? kRed : n->mark == 1 ? kBlue : kInk), y += 14.5f * s;
        y += 3 * s;
    }
    y += 12 * s;
    p.sign(mid, y, "Losses", 13, kFaint), p.sign(e - 86 * s, y, "last day", 12, kFaint, Right), p.sign(e, y, "in all", 12, kFaint, Right), y += 6 * s;
    auto row = [&](const std::string& name, int64_t day, int64_t all, bool sure) {
        p.t.box(mid, y, e, y + l, kRule), y += 16 * s;
        p.sign(mid, y, name, 13), p.type(e - 86 * s, y, sure ? thousands(day) : about(day), 12.5f, kInk, Right), p.type(e, y, sure ? thousands(all) : about(all), 12.5f, kInk, Right), y += 7 * s;
    };
    const Nation &a = now.nations[g.nation], &b = before->nations[g.nation];
    row("Our men", a.dead + a.prisoners - b.dead - b.prisoners, a.dead + a.prisoners, true), row("Our tanks", a.tanksLost - b.tanksLost, a.tanksLost, true);
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.enemies(g.nation, uint8_t(i)) && now.nations[i].dead + now.nations[i].prisoners > 100) {
        const Nation &t = now.nations[i], &u = before->nations[i];
        row(t.name + ", men", t.dead - u.dead, t.dead, false), row(t.name + ", prisoners", t.prisoners - u.prisoners, t.prisoners, false);
        if (y > y0 + h - 150 * s) break;
    }
    y += 18 * s;
    std::vector<int> worst;
    for (size_t i = 0; i < c.units.size(); ++i) if (auto& u = c.units[i]; u.nation == g.nation && !u.gone_() && u.state != State::Mobilising && (u.supply < 300 || u.cohesion < 380 || u.cut >= 12)) worst.push_back(int(i));
    std::stable_sort(worst.begin(), worst.end(), [&](int k, int m) { return c.units[size_t(k)].cohesion < c.units[size_t(m)].cohesion; });
    if (!worst.empty() && y < y0 + h - 100 * s) {
        p.sign(mid, y, "In need", 13, kFaint), y += 17 * s;
        for (size_t k = 0; k < worst.size() && y < y0 + h - 62 * s; ++k) {
            const Unit& u = c.units[size_t(worst[k])];
            const Rect line{mid - 6 * s, y - 13 * s, e + 6 * s, y + 5 * s};
            if (line.has(mx_, my_)) p.t.box(line.x0, line.y0, line.x1, line.y1, alpha(kInk, 0.07f));
            p.sign(mid, y, u.name, 13), p.type(e, y, u.cut >= 12 ? "cut off" : u.supply < 300 ? "no supply" : "worn out", 12.5f, kRed, Right);
            hots_.push_back({line, [this, &g, i = worst[k]] { const Unit& q = g.war->units[size_t(i)]; g.formations = {i}, morning_ = false; if (q.cell >= 0) g.lookAt(g.war->ground->mapX(q.cell), g.war->ground->mapY(q.cell), 250e3); }, {}, say("need:%zu", k + 1)});
            y += 18 * s;
        }
    }
    button(p, {e - 130 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Carry on", 0, false, [this, &g] { morning_ = false, g.paused = false; }, kBlue);
}

// ---- The end ---------------------------------------------------------------------------------------------------------
void Ui::endSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    const Nation* foe = nullptr;
    for (auto& n : c.nations) if (n.name == "Poland") foe = &n;
    if (!foe) { end_ = false; return; }
    const Nation& us = c.nations[g.nation];
    const float s = p.s, l = std::max(1.0f, s), w = 560 * s, h = 470 * s, x0 = p.v.w / 2 - w / 2, y0 = p.v.h / 2 - h / 2;
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 70));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    p.sheet({x0, y0, x0 + w, y0 + h}, 13);
    const float x = x0 + 32 * s, e = x0 + w - 32 * s, c1 = x0 + 372 * s;
    float y = y0 + 44 * s;
    p.type(x, y, "The campaign in Poland", 22), p.type(e, y, dateOf(c.hour / 24), 13, kFaint, Right);
    y += 12 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 30 * s;
    p.type(x, y, say("Poland has laid down its arms after %d days.", c.hour / 24 + 1), 16, kBlue), y += 30 * s;
    p.sign(c1, y, "your war", 12, kFaint, Right), p.sign(e, y, "1939", 12, kFaint, Right), y += 6 * s;
    auto day = [&](int hour) { if (hour < 0) return std::string("never"); std::string d = dateOf(hour / 24); return d.substr(0, d.rfind(' ')); };
    auto row = [&](const char* name, const std::string& a, const char* b) {
        p.t.box(x, y, e, y + l, kRule), y += 22 * s;
        p.sign(x, y, name, 14), p.type(c1, y, a, 14, kInk, Right), p.type(e, y, b, 13.5f, kFaint, Right), y += 7 * s;
    };
    // The right-hand column is the one src/campaign/main_campaign.cpp measures the war against.
    row("First Germans before Warsaw", day(reached_), "8 September"), row("Warsaw falls", day(fell_), "28 September"), row("The last resistance ends", day(c.hour), "6 October");
    row("Our killed, wounded and missing", thousands(us.dead), "about 45,000"), row("Our tanks lost for good", thousands(us.tanksLost), "217 to 236"), row("Our aircraft lost", thousands(us.planesLost), "285");
    row("Polish killed and wounded", about(foe->dead), "about 200,000"), row("Polish prisoners, all sides", about(foe->prisoners), "about 660,000"), row("Polish troops interned", about(foe->interned), "about 85,000");
    p.t.box(x, y, e, y + l, kRule);
    button(p, {e - 150 * s, y0 + h - 46 * s, e, y0 + h - 20 * s}, "Carry on", 0, false, [this] { end_ = false; }, kBlue);
}

// ---- The name at the pointer -------------------------------------------------------------------------------------------
void Ui::warTag(Paint& p, app::Game& g) {
    const float s = p.s;
    std::string a, b;
    uint32_t ink = kInk;
    if (p.v.time - refusedAt_ < 1.8 && !refusal_.empty()) a = refusal_, ink = kRed;
    else if (const int on = g.pointed < 0 ? -1 : counterAt(g, mx_, my_); on >= 0) {
        const Campaign& c = *g.war;
        const auto& k = g.counters[size_t(on)];
        if (k.key >= kStaff) a = c.hqs[size_t(k.key - kStaff)].name, b = c.hqs[size_t(k.key - kStaff)].commander;
        else {
            a = c.units[size_t(k.units[0])].name;
            if (k.units.size() > 1) b = say("and %zu more", k.units.size() - 1);
            else if (!hostile(c, g.nation, c.units[size_t(k.units[0])].nation) && c.units[size_t(k.units[0])].nation != g.nation) b = c.nations[c.units[size_t(k.units[0])].nation].name;
        }
        if (hostile(c, g.nation, k.key >= kStaff ? c.hqs[size_t(k.key - kStaff)].nation : c.units[size_t(k.units[0])].nation)) ink = kRed;
    }
    if (a.empty()) return;
    const float wa = p.t.width(a, {13 * s, 0, 0, 0, Text::Typewriter}), wb = b.empty() ? 0 : p.t.width(b, {12 * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
    const float x = std::min(mx_ + 16 * s, p.v.w - wa - wb - 20 * s), y = std::min(my_ + 18 * s, p.v.h - 30 * s);
    p.t.paper(std::floor(x), std::floor(y), std::floor(x + wa + wb + 14 * s), std::floor(y + 21 * s), kPaper, 8 * s, s, 7);
    p.type(x + 7 * s, y + 15 * s, a, 13, ink);
    if (!b.empty()) p.sign(x + 7 * s + wa + 8 * s, y + 15 * s, b, 12, kFaint);
}
}  // namespace ui
