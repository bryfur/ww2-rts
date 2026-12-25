// His armies wait for him (src/campaign/waits.cpp). Three papers: the slip on which they ask, one army after another, with the courses their staffs propose drawn on the map
// in pencil; the slip of the new divisions, which he gives to somebody; and the page "Your orders", with who waits for him. An answer is one click.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 336, kEdge = 12;
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static std::pair<int, int> askKey(const Campaign& c, int h) { const Hq& q = c.hqs[size_t(h)]; return {h, q.wants == Hq::Nothing || q.wants == Hq::Begins ? -1 : q.asked}; }        // before the first shot and after it, it is the same question
static std::string days(int n) { return n == 1 ? "a day" : say("%d days", n); }

// ---- Who asks ---------------------------------------------------------------------------------------------------------
std::vector<int> Ui::askers(const app::Game& g) const {
    std::vector<int> out;
    if (!g.war || !g.war->waits) return out;
    const Campaign& c = *g.war;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == g.nation && c.hqs[h].level <= 2 && c.asks(int(h))) out.push_back(int(h));
    auto rank = [&](int h) { const Hq& q = c.hqs[size_t(h)]; return q.wants == Hq::Pressed ? 0 : q.wants == Hq::Nothing || q.wants == Hq::Begins ? q.stance == Stance::Attack ? 2 : q.stance == Stance::Demonstrate ? 3 : 4 : 1; };
    std::stable_sort(out.begin(), out.end(), [&](int a, int b) { return rank(a) < rank(b); });
    return out;
}
bool Ui::waitsOrRuns(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    if (!c.waits || (!c.war(g.nation) && q.level <= 2 && q.leave == Hq::Unsaid && !c.asks(h))) return false;
    if (q.level > 2) { for (size_t k = 0; k < c.hqs.size(); ++k) if (c.hqs[k].parent == h && waitsOrRuns(g, int(k))) return true; return false; }
    if (q.level == 1 && !c.apart(h)) return false;              // its army speaks for it
    return !q.held && q.leave != Hq::ByStaff;
}
std::vector<int> Ui::forgotten(const app::Game& g) const {
    std::vector<int> out;
    const Campaign& c = *g.war;
    for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == g.nation && u.held && u.fresh < 0 && !u.gone_() && u.nextTarget < 0 && u.next < 0 && u.path.empty() && u.assault < 0 && u.train == Rail::None && u.state == State::Ready && u.dug > 150) out.push_back(int(i));       // it has dug in: it has stood there for a day
    return out;
}
int Ui::waitingFor(const app::Game& g) const { return int(askers(g).size() + forgotten(g).size() + pencils_.size()) + !g.war->pool().empty(); }

const std::vector<Hq::Option>& Ui::coursesOf(const app::Game& g, int h) {
    const Campaign& c = *g.war;
    if (coursesAt_ != c.hour) courses_.clear(), coursesAt_ = c.hour;
    if (!courses_.count(h)) {
        std::vector<int> all{h};
        if (!c.war(g.nation)) all = askers(g);                  // before the first shot the staffs think a few hours ahead, and once is enough for all of them
        for (int k : all) courses_[k];
        for (auto& [k, list] : c.propose(all)) {
            for (auto& o : list) if (o.name.starts_with("Attack towards ") && (" " + c.hqs[size_t(k)].said).find(" has reached " + o.name.substr(15)) != std::string::npos) o.name = "Take " + o.name.substr(15);        // it stands on the edge of that town: "reached" and "attack towards" in one breath is a riddle
            courses_[k] = list;
        }
    }
    return courses_[h];
}

void Ui::askLook(app::Game& g) {
    askOver_ = -1;
    if (askAt_ < 0) return;
    const Base b = base(g, askAt_);
    if (!b.divisions) return;
    double x = b.at.x, y = b.at.y, wide = 260e3;
    int n = 1;
    for (auto& o : coursesOf(g, askAt_)) if (o.objective >= 0) { const Spot s = spot(g, o.objective); x += s.x, y += s.y, ++n, wide = std::max(wide, 1.5 * std::hypot(s.x - b.at.x, s.y - b.at.y)); }
    x /= n, y /= n;
    g.lookAt(x + wide * 0.16, y, std::clamp(wide * 1.7, 420e3, 1.1e6));         // the slip lies at the right
}
void Ui::askClose(app::Game& g) {
    slips_.close(kQuestion, around(g)), slips_.close(kNewDivisions, around(g));
    ask_ = pool_ = false, askAt_ = askOver_ = -1;
}
// The slip of the armies that ask, with this one first; or that of the new divisions. It stays until he has answered, below whatever he does meanwhile.
void Ui::askOpen(app::Game& g, int h) {
    if (run_.on) g.paused = true;                               // the days that ran by themselves are over: they do not run on behind it
    g.formations.clear(), wireAside(g), airHq_ = -1;
    if (g.squadron >= 0) chooseSea(g, -1);                      // their slips would lie over this one
    // Each forgets only itself: the other may lie below it. The new divisions are over when they have all been given to somebody.
    const bool ran = !run_.on && newsAt_ == g.minutes();
    if (h >= 0) slips_.lay({.which = kQuestion, .his = false, .gone = [this] { ask_ = false, askAt_ = askOver_ = -1; }, .ran = ran}, around(g)), ask_ = true, askAt_ = h, asked_.clear();
    else slips_.lay({.which = kNewDivisions, .his = false, .about = [&g] { return g.war && !g.war->pool().empty(); }, .gone = [this] { pool_ = false; }, .ran = ran}, around(g)), pool_ = true, poolMany_ = 0;
}

// Those he has answered already, and those that have nothing to ask, before anybody is laid before him.
void Ui::settle(app::Game& g) {
    Campaign& c = *g.war;
    if (!c.war(g.nation)) { wentOn_.clear(), dutyOf_.clear(); return; }        // another war is another front
    const auto list = askers(g);
    std::vector<std::string> guards;
    Spot at{};
    int attacks = -1;                                           // whether somebody of his, with the enemy before him, has another task than to stand guard: worked out when it is asked for
    auto others = [&] {
        if (attacks < 0) { attacks = 0; for (size_t h = 0; h < c.hqs.size() && !attacks; ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level <= 2 && !under(g, int(h)).empty()) attacks = ((q.runs && q.running.stance != Stance::Hold) || q.leave == Hq::ByCourse || q.stance == Stance::Attack || q.stance == Stance::Demonstrate) && c.nears(int(h)); }
        return attacks > 0;
    };
    for (int h : list) {
        const Hq& q = c.hqs[size_t(h)];
        const Matter m = matterOf(q);
        if (const auto it = wentOn_.find({h, m == Matter::PocketBeside}); it != wentOn_.end() && (m == Matter::PocketBeside || m == Matter::HeldUp)) {
            const WentOn& w = it->second;
            int men = 0;
            for (int i : under(g, h)) if (c.units[size_t(i)].inField()) men += c.units[size_t(i)].men;
            // He has kept it to its goal: that holds for ten days for the same goal, and against another pocket beside the way for five; unless it has cost one man in thirty since then.
            const bool same = m == Matter::HeldUp ? !q.ended && w.goal >= 0 && w.goal == (q.runs ? q.running.objective : q.chosen.objective) && c.hour < w.hour + 10 * 24 : c.hour < w.hour + (w.said == q.said ? 10 : 5) * 24;
            if (same && (q.cost - w.cost) * 30 < men) { g.report("goes on, as he said: " + q.name), c.goOn(h); continue; }
        }
        // Its task is done and nobody is left before it: nothing to ask. He is told that it waits.
        if ((q.wants == Hq::Reached || q.wants == Hq::Rested) && !q.phase && !q.ended && !c.nears(h) && coursesOf(g, h).empty()) {
            const std::string t = bare(q.name) + " has no enemy in front of it any more and is waiting.";
            news_.push_back({c.hour, t, 1, 1, true, base(g, h).at}), g.report("waits, for nobody is left: " + q.name), c.stay(h);
            continue;
        }
        if (q.wants == Hq::Begins && q.stance == Stance::Hold && others()) guards.push_back(bare(q.name)), at = base(g, h).at, c.stay(h);
    }
    if (guards.empty()) return;
    std::string who;
    for (size_t i = 0; i < guards.size(); ++i) who += (i ? i + 1 == guards.size() ? " and " : ", " : "") + guards[i];
    const std::string t = who + (guards.size() == 1 ? " holds its line." : " hold their line.");
    news_.push_back({c.hour, t, 0, 1, true, at}), g.report("guards: " + t);
}

// After every answer he sees his order, however he has given it: the arrows of all who have asked. Of one army the map shows it already, or goes there; and if nobody goes anywhere, back
// to where he was.
void Ui::seeOrders(app::Game& g) {
    const Campaign& c = *g.war;
    std::vector<Spot> all;
    int go = 0;
    for (int h : asked_) {
        const Hq& q = c.hqs[size_t(h)];
        const Directive d = q.held ? directive(g, h) : Directive{};
        const int goal = q.held ? d.stance == Stance::Attack && q.phase != Hq::Stands ? d.objective : -1 : q.leave == Hq::ByCourse ? q.chosen.objective : -1;
        if (goal >= 0 && base(g, h).divisions) all.push_back(base(g, h).at), all.push_back(spot(g, goal)), ++go;
    }
    asked_.clear();
    if (!go) { goBack(g); return; }
    Spot a = all[0], b = all[0];
    for (auto& s : all) a = {std::min(a.x, s.x), std::min(a.y, s.y)}, b = {std::max(b.x, s.x), std::max(b.y, s.y)};
    const double x = (a.x + b.x) / 2, y = (a.y + b.y) / 2;
    if (go > 1 || std::hypot(x - lookX_, y - lookY_) > 0.3 * lookDist_ || lookDist_ < b.y - a.y) g.lookAt(x, y, std::clamp(std::max(1.85 * (b.x - a.x), 2.3 * (b.y - a.y)), 450e3, 2.4e6));        // between the papers at the sides and those above
    if (g.paused && step_ < 0) call(g, go == 1 ? "The order has been given." : say("%d armies have their orders.", go), "Press " + std::string(SDL_GetKeyName(g.keys.now[app::Keys::Pause])) + " to start the clock.", {});
}

void Ui::staffsAsk(app::Game& g) {
    Campaign& c = *g.war;
    if (!c.waits || !begun_ || fronts()) { if (ask_ || pool_) askClose(g); return; }
    if (!ask_) settle(g);
    const auto pool = c.pool();
    // Who has no enemy before any of his armies is not asked which of them needs a division most: the ministry knows.
    const bool quiet = !pool.empty() && !toStaffs_ && c.war(g.nation) && [&] { for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == g.nation && c.hqs[h].level == 2 && c.nears(int(h))) return false; return true; }();
    // Nor twice in one week: whoever has come since he was last asked goes where the staffs want him.
    const bool asked = !pool.empty() && c.hour < poolHour_ + 7 * 24 && std::all_of(pool.begin(), pool.end(), [&](int i) { return c.units[size_t(i)].fresh > poolHour_; });
    if ((toStaffs_ || quiet || asked) && !pool.empty() && !pool_) {
        c.give(pool, -1);
        news_.push_back({c.hour, pool.size() == 1 ? "The General Staff has assigned a new division." : say("The General Staff has assigned %zu new divisions.", pool.size()), 0, 1, false, {}}), g.report(say("given: %zu to the staffs, as he said", pool.size()));
        return;
    }
    const auto list = askers(g);
    // What must not wait for the evening, and has not been laid before him yet.
    std::vector<int> fresh, urgent;
    for (int h : list) if (!askLater_.count(askKey(c, h))) if (fresh.push_back(h); c.war(g.nation) && heed(matterOf(c.hqs[size_t(h)])) == Heed::Stops && !calledFor_.count(askKey(c, h))) urgent.push_back(h);
    std::stable_partition(fresh.begin(), fresh.end(), [&](int h) { return std::find(urgent.begin(), urgent.end(), h) != urgent.end(); });
    if (!urgent.empty() && lead_.stage != Leading::Called && !drawing_) {
        const Hq& q = c.hqs[size_t(urgent[0])];
        const auto key = askKey(c, urgent[0]);
        if (!aloft_ || modal() || lead_.stage == Leading::Coming || lead_.stage == Leading::There) {                               // he is at a battle, or reads: the clock stands, and he is told where he is. The slip comes when he is back
            calledFor_.insert(key), asking_ = urgent[0];
            call(g, plain(q.said), aloft_ ? "" : "It is waiting for your orders on the map.", base(g, urgent[0]).at, StaffPaper), hush(g), nowAt_ = g.minutes();
            sound::play(sound::Cue::Telephone), g.report("staffs ask at once: " + q.name);
            return;
        }
        if (g.paused && std::any_of(g.formations.begin(), g.formations.end(), [&](int k) { return k >= kStaff && pencils_.count(k - kStaff); })) return;       // he draws, and no time goes by
        if (lead_.stage == Leading::Asked) leadNo(g);
        tool_ = Tool::None, hush(g);
        const bool open = ask_;
        askHour_ = c.hour, askOpen(g, urgent[0]), evening_.came(clockRan_);
        for (int h : list) calledFor_.insert(askKey(c, h));
        if (backDist_ <= 0 && !open) back_ = {lookX_, lookY_}, backDist_ = lookDist_;
        sound::play(sound::Cue::Telephone), g.report("staffs ask at once: " + q.name), askLook(g);
        return;
    }
    if (pool_ && slips_.top(kNewDivisions)) { if (pool.empty()) slips_.close(kNewDivisions, around(g)); return; }           // it lies over whatever the armies ask
    if (ask_) {
        for (int h : list) asked_.insert(h);
        if (drawing_ || tool_ != Tool::None || std::find(list.begin(), list.end(), askAt_) != list.end()) return;
        g.formations.clear();                                   // answered, by hand perhaps: the next one
        if (fresh.empty()) { const auto was = asked_; askClose(g), asked_ = was, seeOrders(g); return; }
        askAt_ = fresh[0], askLook(g);
        return;
    }
    const bool pencil = std::any_of(g.formations.begin(), g.formations.end(), [&](int k) { return k >= kStaff && pencils_.count(k - kStaff); });
    if (!aloft_ || modal() || slips_.his() || drawing_ || tool_ != Tool::None || (pencil && g.paused) || teaching(g) || lead_.stage == Leading::Asked || lead_.stage == Leading::Called || lead_.stage == Leading::Coming || lead_.stage == Leading::There) return;       // his hands are full. A mark he has left lying is no reason, once he lets the clock run
    int oldest = c.hour, going = 0;
    bool now = !c.war(g.nation), stands = false;                // before the first shot and at its first hour: at once
    for (int h : fresh) { const Hq& q = c.hqs[size_t(h)]; oldest = std::min<int>(oldest, q.asked), stands |= heed(matterOf(q)) == Heed::Stops, now |= stands || q.wants == Hq::Begins; }
    // And if there is nobody left who still carries out an order of his.
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level <= 2 && std::find(list.begin(), list.end(), int(h)) == list.end()) going += q.orderIn >= 0 || q.leave == Hq::ByCourse || (q.runs && q.running.stance == Stance::Attack) || (q.leave == Hq::ByStaff && q.stance == Stance::Attack);
    now |= !going;
    // New divisions: on the first evening, then with the armies when these ask, once a week at the most.
    int first = c.hour;
    for (int i : pool) first = std::min<int>(first, c.units[size_t(i)].fresh);
    const int left = first + Campaign::kPool - c.hour, since = c.hour - poolHour_;
    const bool divisions = !pool.empty() && since >= 7 * 24 && (left <= 8 || askHour_ == c.hour || evening_.due(first, c.hour, clockRan_));
    if (!fresh.empty() && (stands || c.hour >= askHour_ + 6) && (now || evening_.due(oldest, c.hour, clockRan_))) askHour_ = c.hour, askOpen(g, fresh[0]);
    else if (divisions && (fresh.empty() || left <= 8)) poolHour_ = c.hour, askOpen(g, -1);
    else return;
    for (int h : list) if (ask_) calledFor_.insert(askKey(c, h));
    evening_.came(clockRan_);
    if (c.hour > c.start) sound::play(sound::Cue::Telephone); else sound::play(sound::Cue::Paper);
    if (ask_) {
        if (backDist_ <= 0) back_ = {lookX_, lookY_}, backDist_ = lookDist_;      // Z brings him back
        std::string who;
        for (int h : fresh) who += (who.empty() ? "" : ", ") + c.hqs[size_t(h)].name;
        g.report(say("staffs ask: %zu, ", fresh.size()) + who), askLook(g);
    } else g.report(say("pool: %zu divisions", pool.size()));
}

void Ui::askAnswer(app::Game& g, int h, int what, const Hq::Option* o) {
    Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    std::string said;
    // "Go on" is said to what it asked, and to nothing else; any other answer ends both.
    if (const Matter m = matterOf(q); what == 3 && (m == Matter::HeldUp || m == Matter::PocketBeside)) wentOn_[{h, m == Matter::PocketBeside}] = {q.runs ? q.running.objective : q.chosen.objective, c.hour, q.cost, q.said};
    else if (what != 3) wentOn_.erase({h, false}), wentOn_.erase({h, true});
    if (what == 1) dutyOf_.erase(h);                            // its staff says from now on what it does in quiet weeks too
    if (what == 2) {
        const Hq::Option copy = *o;
        if (const Reply r = c.approve(h, copy); !r) { refusal_ = capital(campaign::words(r.answer)), refusedAt_ = -1; return; }
        said = q.name + ": " + copy.name + (copy.days ? ", in " + days(copy.days) : "") + ".";
    } else if (what == 3) c.goOn(h), said = q.name + (q.runs && !q.phase && c.painted(q) ? " holds its front." : " continues.");
    else if (what == 1) c.trust(h), said = q.name + " follows its own plan.";
    else c.stay(h), said = q.name + " waits where it is.";
    pencils_.erase(h), askOver_ = -1, did("order");
    const bool strikes = what == 2 && o->plan != Hq::Halt && o->plan != Hq::Line && o->plan != Hq::FallBack && o->plan != Hq::Flee;       // "Fall back to Saint-Quentin. 1st Army gets 108 heavy guns for its attack"
    if (strikes) did("attack");
    news_.push_back({c.hour, said, 0, 1, true, base(g, h).at}), sound::play(what == 2 ? sound::Cue::Stamp : sound::Cue::Pencil), g.report("answer: " + said);
    if (strikes) helpAttack(g, {h});
}

// ---- In words ----------------------------------------------------------------------------------------------------------
std::string Ui::courseFacts(const app::Game& g, int h, const Hq::Option& o) const {
    const Campaign& c = *g.war;
    const Spot a = base(g, h).at;
    std::string s = o.days ? days(o.days) : "";
    if (o.objective >= 0) {
        const Spot b = spot(g, o.objective);
        const double dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy + 1;
        double near = std::sqrt(l2);                            // for those who go first, as the days are reckoned: the middle of an army may be far behind them
        for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; u.inField() && !u.held) near = std::min(near, c.ground->metres(u.cell, o.objective));
        s += (s.empty() ? "" : ", ") + say("%d km", std::max(5, int(near / 5000 + 0.5) * 5));
        int seen = 0, small = 0;
        for (auto& [i, k] : seen_) if (c.against(g.nation, k.nation) && k.cell >= 0) {
            const Spot e = spot(g, k.cell);
            const double t = std::clamp(((e.x - a.x) * dx + (e.y - a.y) * dy) / l2, 0.0, 1.0);
            if (std::hypot(e.x - a.x - t * dx, e.y - a.y - t * dy) < 28e3) ++(k.brigade ? small : seen);
        }
        s += seen || small ? ". " + (seen ? say("%d division%s", seen, seen == 1 ? "" : "s") : std::string()) + (small ? say("%s%d brigade%s", seen ? " and " : "", small, small == 1 ? "" : "s") : std::string()) + " known on the way" : ". No enemy known on the way";
        if ((seen || small) && o.chance > 0 && o.chance < 87) { const int k = 130 * o.chance / (100 - o.chance); s += k < 100 ? ", with ground and fortifications " + odds(k) : ", " + odds(k); }
    }
    if (o.plan == Hq::Broad) return "Every " + g.war->formation(g.nation) + " attacks the enemy in front of it, for five days.";
    if (o.plan == Hq::Halt) return "Three days, for ammunition, fuel and men to come up.";
    return s.empty() ? "" : s + ".";
}
std::string Ui::stateOf(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    if (pencils_.count(h)) return "planned, not yet ordered";
    if (q.orderIn >= 0) return "order on its way, arrives in " + hours(q.orderIn);
    if (!c.war(g.nation)) return "begins with the war";
    if (c.striking(q)) return strikeState(g, h) + (q.phase == Hq::Goes && q.by >= 0 && c.hour > q.by + 12 ? ", " + days((c.hour - q.by + 12) / 24) + " late" : "");
    const int goal = q.runs ? q.running.objective : q.leave == Hq::ByCourse ? q.chosen.objective : -1;
    if (goal < 0) return q.runs ? "holds" : "under way";
    int near = 999, why[9] = {};
    size_t most = 0;
    for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; u.inField()) near = std::min(near, c.ground->apart(u.cell, goal)), ++why[size_t(u.reason)];
    for (size_t k = 1; k < 9; ++k) if (why[k] > why[most] || !most) most = k;
    std::string s = near < 900 ? say("%d km to go", std::max(1, near) * 8) : "under way";
    if (why[most] * 3 > int(under(g, h).size())) s += std::string("; ") + campaign::words(Reason(most));
    if (q.due >= 0 && c.hour > q.due + 12) s += ", " + days((c.hour - q.due + 12) / 24) + " late";
    return s;
}

// ---- On the map ----------------------------------------------------------------------------------------------------------
void Ui::drawCourses(Paint& p, app::Game& g) {
    if (!ask_ || askAt_ < 0 || !g.formations.empty() || plans_ == 2 || g.war->hqs[size_t(askAt_)].ended || g.war->hqs[size_t(askAt_)].phase) return;
    const auto& all = coursesOf(g, askAt_);
    const float s = p.s;
    for (size_t i = 0; i < all.size(); ++i) {
        const auto& o = all[i];
        const bool on = int(i) == askOver_;
        Directive d;
        d.stance = Stance::Attack;
        if (o.objective >= 0 && !on && o.plan != Hq::Halt) d.objective = o.objective, drawDirective(p, g, askAt_, d, askOver_ < 0 ? 1 : 0, false);
        else if (o.plan != Hq::Halt) for (auto& a : o.arrows) if (a.to >= 0) d.objective = a.to, drawDirective(p, g, a.hq >= 0 ? a.hq : askAt_, d, on ? 2 : 0, false);
        if (o.objective < 0) continue;
        const Pixel q = p.at(spot(g, o.objective));
        if (!q.ok) continue;
        p.t.disc(q.x, q.y, 11 * s, on ? kBlue : kPaper, kBlue), p.type(q.x, q.y + 5 * s, say("%zu", i + 1), 14, on ? kPaper : kBlue, Centre);
    }
}

// ---- The slip ------------------------------------------------------------------------------------------------------------
// One of several answers: a word, and below it what it means. The whole row is the button.
float Ui::choiceRow(Paint& p, Rect r, const std::string& number, const std::string& word, const std::vector<std::string>& facts, bool lit, std::function<void()> click, const std::string& name) {
    const float s = p.s, l = std::max(1.0f, s), x = r.x0 + 8 * s + (number.empty() ? 0 : 18 * s), h = (25 + 15 * float(facts.size())) * s;
    const Rect k{r.x0, r.y0, r.x1, r.y0 + h};
    const bool near = over(k) || lit;
    if (near) p.t.box(k.x0, k.y0, k.x1, k.y1, kWash), p.t.box(k.x0, k.y0, k.x0 + 3 * s, k.y1, kBlue);
    p.t.box(k.x0 + 8 * s, k.y1 - l, k.x1 - 6 * s, k.y1, alpha(kRule, 0.9f));
    if (!number.empty()) p.type(r.x0 + 8 * s, k.y0 + 18 * s, number, 15, kBlue);
    float size = 14.5f;                                         // a long name in smaller letters, and never cut
    while (size > 9 && p.t.width(word, {size * s, 0, 0, 0, Text::Typewriter}) > r.x1 - x - 6 * s) size -= 0.5f;
    p.type(x, k.y0 + 17.5f * s, word, size, kBlue);
    for (size_t j = 0; j < facts.size(); ++j) p.sign(x, k.y0 + (32 + 15 * float(j)) * s, facts[j], 12, kInk);
    hots_.push_back({k, std::move(click), {}, name});
    return h;
}
// What is not an answer: words side by side, without boxes.
void Ui::asideRow(Paint& p, Rect r, std::vector<Aside> all) {
    const float s = p.s, l = std::max(1.0f, s), w = (r.x1 - r.x0) / float(std::max<size_t>(1, all.size()));
    for (size_t i = 0; i < all.size(); ++i) {
        const Rect k{r.x0 + w * float(i), r.y0, r.x0 + w * float(i + 1), r.y1};
        if (over(k)) p.t.box(k.x0 + 2 * s, k.y0, k.x1 - 2 * s, k.y1, alpha(kInk, 0.09f)), hint_ = all[i].hint;
        if (i) p.t.box(k.x0, k.y0 + 5 * s, k.x0 + l, k.y1 - 5 * s, alpha(kInk, 0.22f));
        p.sign((k.x0 + k.x1) / 2, (k.y0 + k.y1) / 2 + 4.5f * s, all[i].word, 13, over(k) ? kBlue : kInk, Centre);
        hots_.push_back({k, std::move(all[i].click), {}, all[i].name});
    }
}
// Which of several that wait: an arrow to either side.
void Ui::turnRow(Paint& p, float right, float y, int at, int many, std::function<void(int)> go) {
    const float s = p.s;
    const std::string t = say("%d of %d", at + 1, many);
    const float w = p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}), mid = right - 20 * s - w / 2;
    p.sign(mid, y, t, 13, kFaint, Centre);
    for (int d : {-1, 1}) {
        const float ax = d < 0 ? mid - w / 2 - 11 * s : right - 9 * s, ay = y - 4.5f * s;
        const Rect k{ax - 10 * s, ay - 11 * s, ax + 10 * s, ay + 11 * s};
        const uint32_t ink = over(k) ? kBlue : kInk;
        p.t.line(ax - 3 * s * float(d), ay - 5 * s, ax + 3 * s * float(d), ay, 2 * s, ink), p.t.line(ax + 3 * s * float(d), ay, ax - 3 * s * float(d), ay + 5 * s, 2 * s, ink);
        hots_.push_back({k, [go, to = (at + d + many) % many] { go(to), sound::play(sound::Cue::Paper); }, {}, d < 0 ? "ask:back" : "ask:next"});
    }
}
void Ui::askSheet(Paint& p, app::Game& g) {
    if (!ask_ || askAt_ < 0 || !g.formations.empty() || modal() || openAir(g) >= 0 || openSea(g) >= 0 || !slips_.shows(kQuestion, frame_)) return;
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(askAt_)];
    if (q.ended || q.phase) return strikeSheet(p, g);                      // its attack has stopped: strike.cpp
    const auto list = askers(g);
    const auto all = coursesOf(g, askAt_);
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    int men = 0, n = 0;
    float shells = 0, petrol = 0;
    for (int i : under(g, askAt_)) if (const Unit& u = c.units[size_t(i)]; u.inField()) men += u.men, shells += float(u.ammo), petrol += float(u.fuel), ++n;
    const int full[] = {int(shells / float(std::max(1, n)) / 10), int(petrol / float(std::max(1, n)) / 10)};
    const int whole = int(under(g, askAt_).size());         // the list at the left counts them all: some are still on their way
    const std::string has = (n < whole ? say("%d of its %d %ss are here, ", n, whole, c.formation(g.nation).c_str()) : say("%d %s%s, ", n, c.formation(g.nation).c_str(), n == 1 ? "" : "s")) + thousands((men + 500) / 1000 * 1000) + " men." + (full[0] < 85 && full[1] < 85 ? say(" Shells %d %%, petrol %d %%.", full[0], full[1]) : full[0] < 85 ? say(" Shells %d %%.", full[0]) : full[1] < 85 ? say(" Petrol %d %%.", full[1]) : "");        // only what is short
    const auto said = p.wrap(spoken(g, askAt_, q.said.empty() ? c.war(g.nation) ? "It is waiting for your orders." : "It marches in the morning. Where to?" : plain(q.said)), 13.5f, inner);
    std::string plan;                                           // of its staff, as far as it goes
    for (size_t i = size_t(std::max<int>(0, q.leg)), k = 0; i < q.legs.size() && k < 4 && q.stance == Stance::Attack; ++i, ++k) plan += (plan.empty() ? "" : ", ") + q.legs[i].name;
    const bool runs = q.runs || q.leave == Hq::ByCourse;        // it is still about what he has told it
    const bool corps = q.level == 1 && c.apart(askAt_) && c.ends(askAt_) != askAt_;      // one without an army has none to go back to
    const auto mark = pencils_.find(askAt_);                    // he has drawn something for it already, and not sent it
    // The answers, each with what it means: what he has ordered himself, what its staff proposes, and its own plan.
    struct Answer { std::string number, word, name; std::vector<std::string> facts; std::function<void()> click; int course = -1; };
    std::vector<Answer> answers;
    auto told = [&](const std::string& what, bool numbered = false) { return p.lines(what, 12, inner - (numbered ? 18 : 0) * s); };
    if (runs) answers.push_back({"", "Continue", "ask:on", told("Your order stands: " + (q.runs ? sentence(g, q.running) : q.chosen.name + ".")), [this, &g, a = askAt_] { askAnswer(g, a, 3); }});
    if (mark != pencils_.end()) answers.push_back({"", "Give the planned order", "ask:pencil", told(sentence(g, mark->second)), [this, &g, a = askAt_] { g.formations = {kStaff + a}, signHand(g), g.formations.clear(); }});
    for (size_t i = 0; i < all.size(); ++i) answers.push_back({std::to_string(i + 1), all[i].name, say("ask:course:%zu", i + 1), told(courseFacts(g, askAt_, all[i]), true), [this, &g, a = askAt_, o = all[i]] { askAnswer(g, a, 2, &o); }, int(i)});
    answers.push_back({"", corps ? "Back to its army" : plan.empty() ? "Let it decide" : "Follow its own plan", "ask:plan", told(corps ? "Its army leads it again." : plan.empty() ? "It acts as its staff thinks best." : plan + "."), [this, &g, a = askAt_] { askAnswer(g, a, 1); }});
    float rows = 0;
    for (auto& k : answers) rows += 25 + 15 * float(k.facts.size());
    const float h = (54 + float(said.size()) * 17 + 14 + rows + (all.empty() ? 18 : 0) + 34 + (list.size() > 1 ? 34 : 0) + 6) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = std::max(8 * s, y1 - h);
    slip_ = {x1 - w, y0, x1, y0 + h};
    const Laid laid = lay(p, 33);
    p.sheet(slip_, 33), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, kBlue);
    if (plans_ != 2) for (size_t i = 0; i < all.size(); ++i) if (all[i].objective >= 0) if (const Pixel m = p.at(spot(g, all[i].objective)); m.ok)      // the discs on the map, which drawCourses has drawn; the slip lies over them
        hots_.push_back({{m.x - 12 * s, m.y - 12 * s, m.x + 12 * s, m.y + 12 * s}, [this, &g, a = askAt_, o = all[i]] { askAnswer(g, a, 2, &o); }, {}, say("ask:mark:%zu", i + 1)});
    hots_.push_back({slip_, {}, {}, "ask"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    p.title(x, y0 + 27 * s, bare(q.name), 23, kInk, r - x - 84 * s);
    if (list.size() > 1) turnRow(p, r, y0 + 26 * s, int(std::find(list.begin(), list.end(), askAt_) - list.begin()) % int(list.size()), int(list.size()), [this, &g, list](int to) { askAt_ = list[size_t(to)], askLook(g); });
    else p.sign(r, y0 + 26 * s, "waiting", 13, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 54 * s;
    for (auto& t : said) p.type(x, y, t, 13.5f, q.wants == Hq::Pressed || q.wants == Hq::HeldUp ? kRed : kInk), y += 17 * s;
    p.sign(x, y, has, 12.5f, full[0] < 50 || full[1] < 50 ? kRed : kFaint), y += 8 * s;
    if (all.empty()) p.sign(x, y + 13 * s, "Its staff sees no promising attack from here.", 12.5f, kFaint), y += 18 * s;
    int near = -1;
    for (auto& k : answers) {
        const Rect row{slip_.x0 + 8 * s, y, x1 - 6 * s, y + (25 + 15 * float(k.facts.size())) * s};
        if (over(row) && k.course >= 0) near = k.course;
        y += choiceRow(p, row, k.number, k.word, k.facts, k.course >= 0 && askOver_ == k.course, k.click, k.name);
    }
    for (size_t i = 0; i < all.size(); ++i) if (all[i].objective >= 0 && near < 0) if (const Pixel m = p.at(spot(g, all[i].objective)); m.ok && std::hypot(m.x - mx_, m.y - my_) < 12 * s) near = int(i);
    if (!busy()) askOver_ = near;
    y += 6 * s;
    asideRow(p, {x - 4 * s, y, r + 4 * s, y + 24 * s}, {{"Draw it myself", "Draw its order on the map", [this, &g, a = askAt_] { g.formations = {kStaff + a}, tool_ = Tool::WarAttack, sound::play(sound::Cue::Pencil); }, "ask:paint"},
        {runs ? "Stop and hold" : q.stance == Stance::Hold ? "Hold, as planned" : "Wait here", "It holds where it is", [this, &g, a = askAt_] { askAnswer(g, a, 0); }, "ask:wait"},
        {"Later", "The question waits under Orders", [this, &g, list] { for (int a : list) askLater_.insert(askKey(*g.war, a)); askClose(g), sound::play(sound::Cue::Slide); }, "ask:later"}});
    y += 28 * s;
    if (list.size() < 2) return;
    const Rect ok{x, y + 2 * s, r, y + 30 * s};
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed);
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, list.size() == 2 ? "Both follow their plans" : say("All %zu follow their plans", list.size()), 13.5f, kRed, Centre);
    if (over(ok)) hint_ = "They will not ask again until their plans are carried out";
    // Whoever is still about an order or a course of his goes on with it.
    hots_.push_back({ok, [this, &g, list] { for (int a : list) { const Hq& k = g.war->hqs[size_t(a)]; askAnswer(g, a, k.runs || k.leave == Hq::ByCourse ? 3 : 1); } }, {}, "ask:all"});
}

// ---- New divisions ----------------------------------------------------------------------------------------------------------
void Ui::poolSheet(Paint& p, app::Game& g) {
    if (!pool_ || !g.formations.empty() || modal() || openAir(g) >= 0 || openSea(g) >= 0 || !slips_.shows(kNewDivisions, frame_)) return;
    Campaign& c = *g.war;
    const auto all = c.pool();
    if (all.empty()) return;
    const int kinds = 6;
    int of[kinds] = {};
    for (int i : all) ++of[std::min(kinds - 1, int(c.types[size_t(c.units[size_t(i)].type)].kind))];
    static const char* const word[] = {"infantry", "cavalry", "mountain", "motorised", "tank", "fortress"};
    std::string what;
    for (int k = 0; k < kinds; ++k) if (of[k]) what += (what.empty() ? "" : ", ") + say("%d ", of[k]) + word[k];
    // Whom he may give them to: armies with somebody before them first, and the army groups.
    struct Row { int hq, own, foes; };
    std::vector<Row> rows;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level == 2 && q.cell >= 0 && !under(g, int(h)).empty()) {
        Row r{int(h), 0, 0};
        for (int i : under(g, int(h))) r.own += c.units[size_t(i)].inField() && c.units[size_t(i)].fresh < 0;
        if (!r.own) continue;
        rows.push_back(r);
    }
    // Every division that is known of stands before one of them, the nearest: three armies side by side do not each face the same twelve.
    for (auto& [i, k] : seen_) if (c.enemies(g.nation, k.nation) && k.cell >= 0 && !k.brigade) {
        Row* near = nullptr;
        int best = 13;
        for (Row& r : rows) if (const int n = c.ground->apart(k.cell, c.hqs[size_t(r.hq)].cell); n < best) best = n, near = &r;
        if (near) ++near->foes;
    }
    std::stable_sort(rows.begin(), rows.end(), [](auto& a, auto& b) { return a.foes * (b.own + 1) > b.foes * (a.own + 1); });
    if (rows.size() > 9) rows.resize(9);
    const int many = poolMany_ > 0 ? std::min<int>(poolMany_, int(all.size())) : int(all.size());
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    const auto lines = p.wrap(all.size() == 1 ? bare(c.units[size_t(all[0])].name) + " is ready. Which army gets it?" : what + ". Which army gets them?", 13.5f, inner);
    const float h = (44 + float(lines.size()) * 17 + 34 + 18 + float(rows.size()) * 24 + 72) * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = std::max(8 * s, y1 - h);
    slip_ = {x1 - w, y0, x1, y0 + h};
    const Laid laid = lay(p, 34);
    p.sheet(slip_, 34), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, kBlue);
    hots_.push_back({slip_, {}, {}, "pool"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    const std::string title = all.size() == 1 ? "A new " + c.formation(g.nation) : say("%zu new ", all.size()) + c.formation(g.nation) + "s";
    p.title(x, y0 + 27 * s, title, 23, kInk, r - x);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 54 * s;
    for (auto& t : lines) p.type(x, y, t, 13.5f), y += 17 * s;
    if (all.size() > 1) {
        const int offer[] = {1, 3, std::max(6, int(all.size()) / 2), int(all.size())};
        float at = x;
        for (int i = 0; i < 4; ++i) if (offer[i] <= int(all.size()) && (i == 3 || offer[i] < int(all.size()))) {
            button(p, {at, y, at + 70 * s, y + 21 * s}, i == 3 ? "All" : say("%d", offer[i]).c_str(), 0, many == offer[i], [this, n = offer[i]] { poolMany_ = n; }, kBlue, say("pool:n:%d", i));
            at += 74 * s;
        }
    }
    y += 38 * s;
    p.sign(r - 62 * s, y, "has", 11.5f, kFaint, Right), p.sign(r - 4 * s, y, "enemy", 11.5f, kFaint, Right), y += 4 * s;
    for (auto& k : rows) {
        const Hq& q = c.hqs[size_t(k.hq)];
        const Rect row{slip_.x0 + 8 * s, y, x1 - 6 * s, y + 22 * s};
        p.t.box(row.x0, row.y0, row.x1, row.y1, over(row) ? kWash : alpha(kBlue, 0.06f));
        // Where its divisions are, not its staff: "British Troops in Egypt, London" stood there.
        const Base its = base(g, k.hq);
        const int at_ = its.divisions ? c.ground->cellAt(its.at.x, its.at.y) : q.cell;
        std::string t = bare(q.name) + (at_ >= 0 && c.ground->land[size_t(at_)] ? ", " + c.place(at_) : "");
        if (p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) > r - x - 96 * s) t = bare(q.name);
        p.sign(x, y + 15.5f * s, t, 13), p.type(r - 62 * s, y + 15.5f * s, say("%d", k.own), 12.5f, kInk, Right), p.type(r - 4 * s, y + 15.5f * s, say("%d", k.foes), 12.5f, k.foes > k.own ? kRed : kInk, Right);
        if (over(row)) hint_ = say("Give %d to ", many) + q.name;
        hots_.push_back({row, [this, &g, h = k.hq, many] {
            Campaign& c = *g.war;
            auto list = c.pool();                               // those that have the shortest way
            const int cell = c.hqs[size_t(h)].cell;
            std::stable_sort(list.begin(), list.end(), [&](int a, int b) { return c.ground->metres(c.units[size_t(a)].cell, cell) < c.ground->metres(c.units[size_t(b)].cell, cell); });
            list.resize(std::min(list.size(), size_t(many)));
            const int n = c.give(list, h);
            const std::string said = (n == 1 ? "A division joins " : say("%d divisions join ", n)) + c.hqs[size_t(h)].name + ".";
            news_.push_back({c.hour, said, 0, 1, true, base(g, h).at}), sound::play(sound::Cue::Stamp), g.report("given: " + said), poolMany_ = 0;
        }, {}, "pool:to:" + q.name});
        y += 24 * s;
    }
    y += 8 * s;
    p.sign(x, y + 11 * s, "Said once, it holds. Orders has the way back.", 11.5f, kFaint), y += 20 * s;
    button(p, {x, y, r - 64 * s, y + 24 * s}, "Let the General Staff decide", 0, false, [this, &g] {
        Campaign& c = *g.war;
        toStaffs_ = true;
        const size_t n = c.pool().size();
        c.give(c.pool(), -1);
        news_.push_back({c.hour, (n == 1 ? std::string("The General Staff has assigned a new division.") : say("The General Staff has assigned %zu new divisions.", n)), 0, 1, false, {}}), sound::play(sound::Cue::Pencil), g.report(say("given: %zu to the staffs", n));
        slips_.close(kNewDivisions, around(g));
    }, kBlue, "pool:staffs");
    button(p, {r - 58 * s, y, r, y + 24 * s}, "Later", 0, false, [this, &g] { slips_.close(kNewDivisions, around(g)), sound::play(sound::Cue::Slide); }, kInk, "pool:later");
}

// ---- Your orders --------------------------------------------------------------------------------------------------------------
void Ui::ordersPage(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    struct Row { std::string who, what, when, state; bool head = false, red = false; std::function<void()> click = {}; std::string name = {}; };
    std::vector<Row> rows;
    auto head = [&](const std::string& t) { rows.push_back({t, "", "", "", true}); };
    auto goTo = [this, &g](int h) { return [this, &g, h] { ordersOpen_ = false, g.formations = {kStaff + h}; if (const Base b = base(g, h); b.divisions) g.lookAt(b.at.x, b.at.y, 600e3); sound::play(sound::Cue::Paper); }; };
    const auto ask = askers(g), stand = forgotten(g), pool = c.pool();
    if (!ask.empty() || !stand.empty() || !pool.empty()) head("Waiting for you");
    for (int h : ask) rows.push_back({bare(c.hqs[size_t(h)].name), c.hqs[size_t(h)].said.empty() ? "It is waiting for your orders." : plain(c.hqs[size_t(h)].said), "", "answer", false, false, [this, &g, h] { ordersOpen_ = false, askOpen(g, h), askLater_.clear(), askLook(g), sound::play(sound::Cue::Paper); }, "orders:ask:" + c.hqs[size_t(h)].name});
    if (!pool.empty()) rows.push_back({say("%zu new ", pool.size()) + c.formation(g.nation) + "s", "They are ready and have no army yet.", "", "assign them", false, false, [this, &g] { ordersOpen_ = false, askOpen(g, -1), sound::play(sound::Cue::Paper); }, "orders:pool"});
    for (int i : stand) rows.push_back({bare(c.units[size_t(i)].name), doing(g, c.units[size_t(i)]), "", "under your command", false, false, [this, &g, i] { ordersOpen_ = false, g.formations = {i}; const Spot s = spot(g, g.war->units[size_t(i)].cell); g.lookAt(s.x, s.y, 300e3), sound::play(sound::Cue::Paper); }, "orders:division:" + c.units[size_t(i)].name});
    if (toStaffs_) head("From now on"), rows.push_back({"New divisions", "The General Staff assigns them.", "", "ask me again", false, false, [this] { toStaffs_ = false, sound::play(sound::Cue::Pencil); }, "orders:tostaffs"});
    size_t at = rows.size();
    int idle = 0, led = 0;
    for (size_t h = 0; h < c.hqs.size(); ++h) {
        const Hq& q = c.hqs[h];
        if (q.nation != g.nation || (q.level > 2 && !pencils_.count(int(h))) || under(g, int(h)).empty()) continue;
        const std::string due = q.due >= 0 && (q.runs || q.orderIn >= 0 || q.leave == Hq::ByCourse) ? dateOf(q.due / 24).substr(0, dateOf(q.due / 24).rfind(' ')) : "";
        const bool his = pencils_.count(int(h)) || q.held, course = c.waits && q.leave == Hq::ByCourse && !q.held;
        if (his) rows.push_back({bare(q.name), sentence(g, directive(g, int(h))), due, stateOf(g, int(h)), false, q.wants == Hq::HeldUp, goTo(int(h)), "orders:" + q.name});
        else if (course) rows.push_back({bare(q.name), q.chosen.name + ".", due, stateOf(g, int(h)), false, q.wants == Hq::HeldUp, goTo(int(h)), "orders:" + q.name});
        else if (q.level == 2) c.waits && q.leave != Hq::ByStaff ? ++idle : ++led;
    }
    if (rows.size() > at) rows.insert(rows.begin() + long(at), Row{"Your orders", "", "", "", true});
    if (led) {
        head("Following their own plans");
        for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level == 2 && !q.held && !pencils_.count(int(h)) && !under(g, int(h)).empty() && (!c.waits || q.leave == Hq::ByStaff)) rows.push_back({bare(q.name), doing(g, int(h)), "", size_t(q.leg) < q.legs.size() && q.stance == Stance::Attack ? "to " + q.legs[size_t(q.leg)].name : "", false, false, goTo(int(h)), "orders:" + q.name});
    }
    for (size_t h = 0; h < c.hqs.size(); ++h) idle += c.hqs[h].nation == g.nation && c.hqs[h].level == 1 && c.apart(int(h)) && c.idles(int(h));
    if (idle > int(ask.size())) {                              // whom he could still send somewhere
        head("Holding where they stand");
        for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && (q.level == 2 || (q.level == 1 && c.apart(int(h)))) && c.idles(int(h)) && q.orderIn < 0 && !pencils_.count(int(h)) && std::find(ask.begin(), ask.end(), int(h)) == ask.end()) if (const auto all = under(g, int(h)); !all.empty()) rows.push_back({bare(q.name), say(all.size() == 1 ? "%zu division" : "%zu divisions", all.size()) + (c.landmark(q.cell, g.nation) ? " around " + english(c.landmark(q.cell, g.nation)->name) : ""), "", c.nears(int(h)) ? "faces the enemy" : "no enemy in front", false, false, goTo(int(h)), "orders:" + q.name});
    }
    const float s = p.s, l = std::max(1.0f, s), w = std::min(820 * s, p.v.w - 40 * s), step = 25 * s, h = std::min((float(std::max<size_t>(3, rows.size())) * 25 + 132) * s, p.v.h - 60 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, [this] { ordersOpen_ = false; }, {}});
    const Laid laid = lay(p, 35);
    p.sheet({x0, y0, x0 + w, y0 + h}, 35);
    const float x = x0 + 32 * s, e = x0 + w - 32 * s, top = y0 + 72 * s, bottom = y0 + h - 54 * s;
    const int room = std::max(1, int((bottom - top) / step));
    ordersTop_ = std::clamp(ordersTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, [this](int d) { ordersTop_ -= d; }, "orders"});
    p.title(x, y0 + 44 * s, "Your orders", 32), p.sign(e, y0 + 44 * s, dateOf(c.hour / 24), 13, kFaint, Right);
    p.t.box(x, y0 + 58 * s, e, y0 + 58 * s + l, alpha(kInk, 0.7f));
    if (rows.empty()) p.sign(x, top + 18 * s, "No orders yet. Select an army and press X to draw an attack.", 14);
    float y = top;
    auto fit = [&](std::string t, float size, float wide, Text::Face hand) { const size_t all = t.size(); while (t.size() > 4 && p.t.width(t, {size * s, 0, 0, hand == Text::Sign ? 0.012f : 0.0f, hand}) > wide - (t.size() < all ? 10 * s : 0)) chop(t); return t.size() < all ? t + "\u2026" : t; };
    for (int i = ordersTop_; i < std::min(int(rows.size()), ordersTop_ + room); ++i, y += step) {
        const Row& k = rows[size_t(i)];
        if (k.head) { p.sign(x, y + 18 * s, k.who, 13.5f, kFaint), p.t.box(x, y + 23 * s, e, y + 23 * s + l, kRule); continue; }
        const Rect r{x - 8 * s, y, e + 8 * s, y + step};
        if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        p.sign(x, y + 17 * s, fit(k.who, 13.5f, 168 * s, Text::Sign), 13.5f);
        p.sign(x + 178 * s, y + 17 * s, fit(k.what, 12.5f, e - x - 178 * s - 230 * s, Text::Typewriter), 12.5f, kBlue);
        p.sign(e - 160 * s, y + 17 * s, k.when, 12, kInk, Right);
        p.sign(e, y + 17 * s, fit(k.state, 12.5f, 150 * s, Text::Sign), 12.5f, k.red ? kRed : k.state == "answer" || k.state == "assign them" || k.state == "ask me again" ? kBlue : kFaint, Right);
        hots_.push_back({r, k.click, [this](int d) { ordersTop_ -= d; }, k.name});
    }
    button(p, {e - 100 * s, y0 + h - 42 * s, e, y0 + h - 16 * s}, "Close", 0, false, [this] { ordersOpen_ = false, sound::play(sound::Cue::Slide); }, kInk, "orders:away");
}
}  // namespace ui
