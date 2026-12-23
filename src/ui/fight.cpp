// The strip at the foot of a battle: where something happens or is about to, what the staff is about to do with him looking on, and the four or five things he can say to it at any time. A click on a
// line takes the map there and it goes with those men until he moves it himself; N runs on to just before the next line that has an hour. A question lies there for some minutes of the battle and then
// lapses, with what was done instead in the diary; it holds up nothing else. All of it from what he can know: his own plans and men, and the enemy who has been seen. docs/design.md, section 6.
#include "ui.hpp"
#include "sound/cue.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace sim;
namespace {
constexpr double kClose = 520;                                  // metres of camera distance
constexpr int kBefore = 3, kGap = 12;                           // minutes before its hour that a run ends; between two questions
constexpr float kWideStrip = 640;
bool line(const Company& c) { const Branch k = types[c.type].branch; return k != Branch::Artillery && k != Branch::Train && k != Branch::AntiAir; }
std::string some(int n, const char* one, const char* more) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return (n >= 0 && n <= 12 ? std::string(w[n]) : std::to_string(n)) + " " + (n == 1 ? one : more); }
std::string word(int n) { std::string s = some(n, "", ""); s.pop_back(); return s; }
std::string companies(int n) { return some(n, "company", "companies"); }
std::string battalions(int n) { return some(n, "battalion", "battalions"); }
std::string batteries(int n) { return some(n, "battery", "batteries"); }
std::string far_(double metres) { return metres < 950 ? say("%d m", std::max(1, int(std::lround(metres / 100))) * 100) : say("%.1f km", metres / 1000); }
}  // namespace

std::string Ui::place(const app::Game& g, int32_t x, int32_t y) const { const std::string s = words_.near(g, x, y); return s[0] >= '0' && s[0] <= '9' ? s : "at " + s; }

// The staff he speaks to: of the division he was called to, else of the battalion he has chosen, else of whoever stands nearest to where he looks.
int Ui::staffHere(const app::Game& g) const {
    const Battle& b = *g.now();
    if (const int n = openBattalion(g); n >= 0 && b.battalions[size_t(n)].hq >= 0 && ownStaff(g, b.battalions[size_t(n)].hq)) return b.battalions[size_t(n)].hq;
    if (lead_.stage != Leading::Quiet && lead_.table == table(g) && lead_.hq >= 0 && size_t(lead_.hq) < b.headquarters.size() && ownStaff(g, lead_.hq)) return lead_.hq;
    int best = -1;
    double least = 1e18;
    for (size_t h = 0; h < b.headquarters.size(); ++h) if (ownStaff(g, int(h))) for (int n : b.headquarters[h].battalions) for (int i : b.battalions[size_t(n)].companies) if (const Company& c = b.companies[size_t(i)]; !c.gone())
        if (const double d = std::hypot(g.scene.x + c.x / 10.0 - lookX_, g.scene.y + c.y / 10.0 - lookY_); d < least) least = d, best = int(h);
    return best;
}

// ---- What happens, and what is about to ------------------------------------------------------------------------------
void Ui::fightReset(const app::Game& g) {
    const int begun = watching_.table == table(g) ? -1 : watching_.begun;
    watching_ = {}, watching_.table = table(g), watching_.last = time_, watching_.begun = begun;
}
void Ui::moments(const app::Game& g) {
    if (watching_.table != table(g) || g.before()->tick < watching_.tick) fightReset(g);
    Watching& w = watching_;
    const Battle &b = *g.before(), &plans = *g.now();
    if (w.tick == b.tick && w.table == table(g) && w.hq == staffHere(g)) return;
    w.tick = b.tick, w.all.clear();
    w.hq = staffHere(g), w.hand = w.hq < 0 ? std::vector<int>{} : b.inHand(w.hq), w.kept.clear(), w.behind = w.hq >= 0 && !b.nextLine(w.hq, true).tasks.empty();
    if (w.hq >= 0) for (int n : b.headquarters[size_t(w.hq)].kept) if (b.duty(n) == Battle::Duty::Kept) w.kept.push_back(n);
    auto put = [&](Moment m) { w.all.push_back(std::move(m)); };
    auto spotOf = [&](int i) { Spot s; g.toMap(b.companies[size_t(i)], s.x, s.y); return s; };
    auto nearest = [&](const Battalion& n, double x, double y) { int best = -1; double least = 1e18; for (int i : n.companies) if (const Company& c = b.companies[size_t(i)]; !c.gone() && c.state != State::Routed) if (const double d = std::hypot(c.x / 10.0 - x, c.y / 10.0 - y); d < least) least = d, best = i; return best; };
    for (size_t k = 0; k < b.battalions.size(); ++k) {
        const Battalion &n = b.battalions[k], &p = plans.battalions[k];
        if (!ownBattalion(g, int(k)) || n.companies.empty()) continue;
        const std::string who = Words::bare(g, n);
        if (!line(b.companies[size_t(n.companies[0])])) {       // guns and trains: only when somebody has found them
            for (int i : n.companies) if (const Company& c = b.companies[size_t(i)]; !c.gone() && c.suppression > 250 && types[c.type].branch == Branch::Artillery) { put({Moment::Coming, -1, who + " is under fire", spotOf(i), i, c.x / 10, c.y / 10, 50, k * 8 + 5}); break; }
            continue;
        }
        // An attack that is under way, and the next that has its hour.
        for (size_t q = size_t(std::max(0, p.task)); q < p.plan.size(); ++q) {
            const Task& t = p.plan[q];
            if (t.mission != Mission::Attack || (int(q) == p.task && p.phase > Attacking)) continue;
            const int c = nearest(n, t.x, t.y);
            if (c < 0) break;
            if (int(q) == p.task && p.phase == Attacking) {
                const double left = std::hypot(b.companies[size_t(c)].x / 10.0 - t.x, b.companies[size_t(c)].y / 10.0 - t.y);
                put({Moment::Attack, -1, who + " attacks" + (left > 250 ? ", " + far_(left) + " to go" : ", at the place"), spotOf(c), c, t.x, t.y, 60, k * 8 + 1});
                break;
            }
            const int at = std::max(t.start, b.tick + 1);
            if (at > b.tick + 10 * 60) break;
            bool with = false;                                  // several that go together are one line
            for (Moment& m : w.all) if (m.kind == Moment::Next && std::abs(m.at - at) <= 30 && std::hypot(double(m.x - t.x), double(m.y - t.y)) < 2000) { ++m.more, m.at = std::min(m.at, at), m.who.push_back(int(k)), with = true; break; }
            if (!with) put({Moment::Next, at, who + " attacks", spotOf(c), c, t.x, t.y, 0, k * 8 + 2, 0, 0, {int(k)}});
            break;
        }
        // Who is close to breaking, and whom they come at.
        int coming = 0, under = 0, worst = -1;
        double foe = 1e18, fx = 0, fy = 0;
        int first = -1;
        for (int i : n.companies) {
            const Company& c = b.companies[size_t(i)];
            if (c.gone() || c.state == State::Routed) continue;
            if (c.cohesion < 540 && c.suppression > 250 && (worst < 0 || c.cohesion < b.companies[size_t(worst)].cohesion)) worst = i;
            under += c.suppression > 200;
        }
        for (const Company& e : b.companies) if (e.side != g.player && !e.gone() && e.seen >= 600 && e.state != State::Routed && line(e)) {
            const int i = nearest(n, e.x / 10.0, e.y / 10.0);
            if (i < 0) break;
            const double d = std::hypot(b.companies[size_t(i)].x - e.x, b.companies[size_t(i)].y - e.y) / 10;
            if (d > 1600) continue;
            coming += e.moving && (b.companies[size_t(i)].x - e.x) * double(e.faceX) + (b.companies[size_t(i)].y - e.y) * double(e.faceY) > d * 10 * 1000 * 0.6;       // towards us, not across or away
            if (d < foe) foe = d, first = i, fx = e.x / 10.0, fy = e.y / 10.0;
        }
        const bool attacks = p.task >= 0 && size_t(p.task) < p.plan.size() && p.plan[size_t(p.task)].mission == Mission::Attack && p.phase < PullingBack;
        if (worst >= 0) put({Moment::Shaking, -1, Words::bare(g, b.companies[size_t(worst)]) + " is close to breaking", spotOf(worst), worst, first >= 0 ? int32_t(fx) : b.companies[size_t(worst)].x / 10, first >= 0 ? int32_t(fy) : b.companies[size_t(worst)].y / 10, 75, k * 8 + 3});
        else if (!attacks && first >= 0 && (coming || under)) put({Moment::Coming, -1, coming ? capital(companies(coming)) + (coming == 1 ? " comes at " : " come at ") + who + ", " + far_(foe) + " off" : who + " is under fire", spotOf(first), first, int32_t(fx), int32_t(fy), coming ? 58 + 3 * std::min(5, coming) : 35, k * 8 + (coming ? 4 : 5), 0, coming});
    }
    for (const auto& r : w.ran) if (b.tick - r.tick < 20 && size_t(r.company) < b.companies.size()) {
        bool stands = false;                                    // somebody of ours who has not run
        for (const Company& c : b.companies) stands |= c.side == g.player && line(c) && (c.state == State::Ready || c.state == State::Stalled) && std::hypot(g.scene.x + c.x / 10.0 - r.at.x, g.scene.y + c.y / 10.0 - r.at.y) < 1000;
        put({Moment::Broken, -1, Words::bare(g, b.companies[size_t(r.company)]) + " has run, " + clock(r.tick), r.at, -1, int32_t(r.at.x - g.scene.x), int32_t(r.at.y - g.scene.y), 66 - (b.tick - r.tick), size_t(r.company) * 8 + 6, 0, 0, {}, !stands});
    }
    for (const Strike& s : plans.strikes) if (s.side == g.player && s.tick > b.tick && !s.picked) { put({Moment::Raid, s.tick, "Dive bombers", {g.scene.x + s.x, g.scene.y + s.y}, -1, s.x, s.y, 0, size_t(s.tick) * 8 + 7}); break; }
    const FireTask* fire = nullptr;
    for (const FireTask& f : plans.fires) if (f.side == g.player && !f.smoke && (f.his || f.firm) && f.start > b.tick && (!fire || f.start < fire->start)) fire = &f;
    if (fire) put({Moment::Fire, fire->start, "Our guns open", {g.scene.x + fire->x, g.scene.y + fire->y}, -1, fire->x, fire->y, 0, size_t(fire->start) * 8});
    std::stable_sort(w.all.begin(), w.all.end(), [](const Moment& a, const Moment& c) { return (a.at >= 0) != (c.at >= 0) ? a.at < 0 : a.at < 0 ? a.weight > c.weight : a.at < c.at; });
    // A thing that has been gone for ten minutes is a new one when it comes again.
    for (const Moment& m : w.all) if (auto it = w.passed.find(m.key); it != w.passed.end()) it->second.seen = b.tick;
    std::erase_if(w.passed, [&](auto& p) { return b.tick - p.second.seen > 10; });
    // Two that go on and two that come; of those that go on no more if nothing comes.
    size_t now = 0;
    while (now < w.all.size() && w.all[now].at < 0) ++now;
    if (const size_t keep = w.all.size() > now ? 2 : 4; now > keep) w.all.erase(w.all.begin() + long(keep), w.all.begin() + long(now));
    if (w.all.size() > 4) w.all.resize(4);
}

// There, and with them.
void Ui::watchMoment(app::Game& g, const Moment& m, bool back) {
    Watching& w = watching_;
    if (back && backDist_ <= 0) back_ = {lookX_, lookY_}, backDist_ = lookDist_;
    w.follow = true, w.arm = true, w.company = m.company, w.key = m.key, w.eye = m.place, w.since = time_, w.high = kClose;
    lead_.free = true, lead_.flight.on = false;                 // the slip that brought him here lets go of the map
    g.lookAt(m.place.x, m.place.y, kClose);
}
void Ui::fightFollow(app::Game& g) {
    Watching& w = watching_;
    const double dt = std::min(0.1, time_ - w.last);
    w.last = time_;
    const bool his = lead_.stage == Leading::Called || lead_.stage == Leading::Coming || lead_.flight.on;
    // The slip that called him has shown him where it begins; from there on the map goes where something is, until he takes it into his own hand.
    if (!w.follow && !his && lead_.stage == Leading::There && !lead_.free && lead_.company >= 0 && lead_.table == table(g) && time_ - lead_.since > 14 && w.begun != lead_.table) {
        w.begun = lead_.table, w.follow = w.arm = true, w.company = lead_.company, w.key = 0, w.since = time_, w.high = 0;
        w.eye = where(g, std::min(w.company, int(g.now()->companies.size()) - 1));
    }
    if (!w.follow || his || aloft_) return;
    if (w.arm) w.hands = g.look.hands, w.sent = g.look.sent, w.arm = false;
    else if (w.hands != g.look.hands || w.sent != g.look.sent) { w.follow = false; return; }
    const Battle& b = *g.before();
    const Company* c = w.company >= 0 && size_t(w.company) < b.companies.size() ? &b.companies[size_t(w.company)] : nullptr;
    if (c && (c->gone() || c->state == State::Routed)) c = nullptr, w.company = -1;
    if (c && (c->fired || c->suppression > 150 || (c->moving && c->order == Order::Assault))) w.quiet = time_;
    // Nothing more here, and something elsewhere: over to it.
    if (time_ - w.since > 12 && time_ - w.quiet > 6 && !g.paused) for (const Moment& m : w.all) if ((m.at < 0 ? m.weight >= 40 : m.at - b.tick <= 2 * kBefore) && m.key != w.key) { watchMoment(g, m, false), g.report("the map goes to: " + m.text); return; }
    if (!c) return;
    Spot to = where(g, w.company);
    to.x += c->faceX * 0.11, to.y += c->faceY * 0.11;           // a little before them
    const double k = 1 - std::exp(-2.5 * dt);
    if (std::hypot(to.x - w.eye.x, to.y - w.eye.y) > 700) w.eye = to; else w.eye.x += (to.x - w.eye.x) * k, w.eye.y += (to.y - w.eye.y) * k;
    if (std::hypot(w.eye.x - lookX_, w.eye.y - lookY_) > 25 || w.high > 0) g.lookAt(w.eye.x, w.eye.y, w.high);
    if (time_ - w.since > 4) w.high = 0;                        // he is there: the height is his
}

// ---- The guns ---------------------------------------------------------------------------------------------------------
// How many batteries reach a place, for how many minutes they still have shells, and who of ours lies too near.
Ui::Reach Ui::reach(const app::Game& g, int32_t x, int32_t y) const {
    const Battle& b = *g.now();
    Reach r;
    double left = 0;
    for (size_t i = 0; i < b.companies.size(); ++i) {
        const Company& c = b.companies[i];
        if (c.side != g.player || c.gone()) continue;
        const double d = std::hypot(c.x / 10.0 - x, c.y / 10.0 - y);
        if (types[c.type].branch != Branch::Artillery) continue;
        const Weapon& gun = weapons[types[c.type].group[0].weapon];
        if (d > gun.range || c.arms[0] <= 0 || c.ammo[0] + c.reserve <= 0) continue;
        ++r.batteries, left += c.ammo[0] / 10.0 + c.reserve / 10.0;
    }
    if (r.batteries) r.minutes = int(left / r.batteries);
    r.ours = b.tooNear(g.player, x, y);                         // the battle's own rule: runners and batteries too
    return r;
}
std::string Ui::shoots(const app::Game& g, int minutes) const {
    const int more = minutes / 20 - 1;
    std::string s = more > 0 ? "Shells for " + some(more, "more such shoot", "more such shoots") + " after this" : "These are their last shells";
    // A battery of the division he speaks to: what its columns bring once the fight is over, by the road it has. While a battle he has opened goes on nothing comes up.
    const int h = staffHere(g);
    if (!g.war || g.war->companies || h < 0 || g.stands.empty()) return s + ". ";
    for (int n : g.now()->headquarters[size_t(h)].battalions) for (int i : g.now()->battalions[size_t(n)].companies) if (size_t(i) < g.stands[0].ids.size() && g.stands[0].ids[size_t(i)] >= 0) {
        const int unit = g.stands[0].ids[size_t(i)] / app::Stand::kIds;
        if (size_t(unit) >= g.war->units.size()) continue;
        const auto& u = g.war->units[size_t(unit)];
        const int brought = g.war->shellsIn(u, std::min<int>(u.ammo, 500), 12) / 10;       // of its hundred minutes in the column, once half of that is gone
        return s + (brought < 10 ? "; the columns can bring next to nothing in a night. " : brought < 20 ? "; the columns can bring half of one in a night, when the fight is over. " : "; the columns can bring " + word(brought / 20) + " in a night, when the fight is over. ");
    }
    return s + ". ";
}
bool Ui::gunsOn(app::Game& g, int32_t x, int32_t y) {
    const Reach r = reach(g, x, y);
    const Spot at{g.scene.x + x, g.scene.y + y};
    if (r.ours >= 0) { call(g, Words::bare(g, g.now()->companies[size_t(r.ours)]) + " lies too near: nobody fires within 300 m of our own.", "", at), g.report("guns: too near"); return false; }
    if (!r.batteries) { call(g, "No battery of ours reaches " + words_.goal(g, x, y) + " with a shell left.", "", at), g.report("guns: none"); return false; }
    const int from = (g.now()->tick + app::Game::kGunDelay + 4) / 5 * 5, to = from + 20;
    auto l = guns(g);
    l.push_back({g.player, from, to, x, y, false, -1, true}), g.guns(std::move(l));
    std::string who;                                            // whose attack goes in meanwhile, and has no guns
    for (const Moment& m : watching_.all) if (m.kind == Moment::Next && m.at < to && m.at + 30 > from && std::hypot(double(m.x - x), double(m.y - y)) > 900 && who.empty()) who = m.text.substr(0, m.text.find(" attacks")) + " goes in at " + clock(m.at) + " without them.";
    call(g, capital(batteries(r.batteries)) + " on " + words_.goal(g, x, y) + ", " + clock(from) + " to " + clock(to) + ".", shoots(g, r.minutes) + who, at);
    g.report("guns on: " + wire_ + " " + wireSays_);
    return true;
}
bool Ui::sendReserve(app::Game& g, int32_t x, int32_t y) {
    const int h = staffHere(g);
    Battle* b = h < 0 ? nullptr : g.orders();
    if (!b) return false;
    const Sent s = b->sendIn(h, x, y);
    const Spot at{g.scene.x + x, g.scene.y + y};
    if (s.battalion < 0) { call(g, "Nobody is in hand.", "Whoever has attacked rests for some hours, who has an order carries it out, and who is in touch with the enemy cannot leave.", at), g.report("reserve: none"); return false; }
    const int left = int(b->inHand(h, true).size());
    call(g, Words::bare(g, b->battalions[size_t(s.battalion)]) + (s.attacks ? " attacks " + words_.goal(g, x, y) + " at " : " goes to " + words_.goal(g, x, y) + " and is there at ") + clock(s.at) + ".", left ? capital(battalions(left)) + (left == 1 ? " is" : " are") + " left in hand." : "Nobody is left in hand.", at);
    g.report("reserve sent: " + wire_ + " " + wireSays_);
    return true;
}

// ---- Questions ----------------------------------------------------------------------------------------------------------
void Ui::fightAsk(app::Game& g) {
    Watching& w = watching_;
    Quest& q = w.quest;
    const Battle& b = *g.before();
    if (q.on && q.holds && !q.holds(*g.now())) q.on = false, g.report("no question any more");      // he has settled it another way, or it has settled itself
    if (q.on && b.tick > q.until) {                             // no word from him: what happens is what would have happened
        q.on = false, w.asked = b.tick;
        note(b.tick, q.lapse, 0, q.at), g.report("lapsed: " + q.lapse);
    }
    if (q.on || w.looked == b.tick) return;
    w.looked = b.tick;
    const int h = w.hq;
    if (h < 0) return;
    const Headquarters& s = b.headquarters[size_t(h)];
    if (!s.automatic || s.asks || lead_.stage == Leading::Called || lead_.stage == Leading::Coming) return;
    auto mine = [&](int n) { return n >= 0 && b.battalions[size_t(n)].hq == h; };
    auto name = [&](int n) { return Words::bare(g, b.battalions[size_t(n)]); };
    auto open = [&](Quest n) {
        if (n.holds && !n.holds(*g.now())) return;              // settled already
        q = std::move(n), q.on = true, q.since = time_, w.asked = b.tick;
        if (onFrom_ >= 0) stopRun(g, "a decision");
        g.pace.hold(60, 12), sound::play(sound::Cue::Telephone), g.report("asks: " + q.say + " " + q.below);
    };
    const auto& hand = w.hand;
    // Does this battalion still have an attack before it, or a place to go to, by its staff's orders?
    auto ordered = [h](const Battle& t, int n, bool attack) {
        const Battalion& m = t.battalions[size_t(n)];
        if (!t.headquarters[size_t(h)].automatic || m.held) return false;
        for (size_t k = size_t(std::max(0, m.task)); k < m.plan.size(); ++k) if (const Task& f = m.plan[k]; f.by == h && (f.mission == Mission::Attack ? int(k) > m.task || m.phase < PullingBack : !attack && f.go)) return true;
        return false;
    };
    auto leads = [h](const Battle& t) { const Headquarters& k = t.headquarters[size_t(h)]; return k.automatic && k.calm <= t.tick && k.step != Headquarters::Leaving; };
    const std::string rest = hand.empty() ? "Nobody is left in hand then." : capital(battalions(int(hand.size()))) + (hand.size() == 1 ? " is" : " are") + " left in hand then.";
    // The staff has sent somebody off on the word of the man on the spot: he may call him back.
    for (size_t k = b.events.size(); k-- > 0 && b.tick - b.events[k].tick <= 3;) {
        const Event& e = b.events[k];
        const bool gap = e.text.ends_with(" goes into the gap"), shut = e.text.ends_with(" closes the gap"), dug = e.text.ends_with(" lie pinned"), spent = dug || e.text.ends_with(" lie stopped");
        if (e.company >= 0 || !mine(e.battalion) || !(gap || shut || spent) || w.told.count({e.battalion, e.tick})) continue;
        w.told.insert({e.battalion, e.tick});
        const int n = e.battalion;
        const int32_t x = e.x, y = e.y;
        Quest z;
        z.say = (spent ? (dug ? "They lie pinned in their holes " : "They lie stopped ") + place(g, x, y) + ". " : "Our line is open " + place(g, x, y) + ". ") + name(n) + (shut ? " goes there and holds." : " goes at them.");
        z.below = rest, z.at = {g.scene.x + x, g.scene.y + y}, z.company = b.battalions[size_t(n)].companies[0], z.until = b.tick + 14, z.lapse = "No word from you: " + name(n) + " goes.";
        z.choices.push_back({"Let it go", "fight:yes", [] {}});
        z.holds = [ordered, n](const Battle& t) { return ordered(t, n, false); };
        auto back = [this, &g, h, n] { Battle* t = g.orders(); const bool ok = t && t->callBack(h, n); if (!ok) call(g, name_(g, n) + " cannot be called back any more.", "", {}); else watching_.offered = t->tick; g.report(ok ? "called back" : "too late"); return ok; };
        z.choices.push_back({"Keep it in hand", "fight:keep", [back] { back(); }});
        if (const Reach r = reach(g, x, y); !shut && r.batteries && r.ours < 0) z.choices.push_back({"Guns on them instead", "fight:guns", [this, &g, back, x, y] { if (gunsOn(g, x, y)) back(); }});
        return open(std::move(z));
    }
    // What he keeps in his own hand, and there is work for it.
    if (!w.kept.empty() && b.tick >= w.offered + 30) if (const Chance c = b.chance(h, w.kept); c.kind) {
        w.offered = b.tick;
        Quest z;
        z.say = (c.kind == Chance::Spent ? c.dug ? "They lie pinned in their holes " : "They lie stopped " : "Our line is open ") + place(g, c.x, c.y) + ". " + name(c.who[0]) + (c.who.size() > 1 ? " and " + some(int(c.who.size()) - 1, "more", "more") : "") + " can be there at " + clock(c.at) + ".";
        z.below = "You have kept it in hand. Shall it go?", z.at = {g.scene.x + c.x, g.scene.y + c.y}, z.company = b.battalions[size_t(c.who[0])].companies[0], z.until = b.tick + 14, z.lapse = "No word from you: " + name(c.who[0]) + " stays in hand.";
        z.holds = [h, n = c.who[0]](const Battle& t) { return t.battalions[size_t(n)].hq == h && t.duty(n) == Battle::Duty::Kept; };
        z.choices.push_back({"It goes", "fight:yes", [this, &g, h, c] {
            Battle* t = g.orders();
            const auto go = t ? t->seize(h, c, true) : std::vector<int>{};
            if (go.empty()) call(g, "Nobody can go there any more.", "", {});
            g.report(go.empty() ? "nobody goes" : "it goes");
        }});
        z.choices.push_back({"It stays", "fight:keep", [] {}});
        if (const Reach r = reach(g, c.x, c.y); c.kind != Chance::Close && r.batteries && r.ours < 0) z.choices.push_back({"Guns on them", "fight:guns", [this, &g, c] { gunsOn(g, c.x, c.y); }});
        return open(std::move(z));
    }
    if (b.tick - w.asked < kGap) return;
    // An attack of ours has been thrown back.
    for (size_t k = b.events.size(); k-- > 0 && b.tick - b.events[k].tick <= 3;) {
        const Event& e = b.events[k];
        if (e.company >= 0 || !mine(e.battalion) || !(e.text.ends_with(" is stopped and pulls back") || e.text.ends_with(" breaks off")) || s.calm > b.tick || w.told.count({e.battalion, e.tick})) continue;
        w.told.insert({e.battalion, e.tick});
        const Battalion& n = b.battalions[size_t(e.battalion)];
        if (n.task < 0 || size_t(n.task) >= n.plan.size()) continue;
        const Task t = n.plan[size_t(n.task)];
        int men = 0;
        for (int i : n.companies) men += b.companies[size_t(i)].men;
        Quest z;
        z.holds = leads;
        z.say = name(e.battalion) + (e.text.ends_with(" breaks off") ? " has broken off its attack " : " is thrown back ") + place(g, t.x, t.y) + (n.began - men >= 10 ? ", " + std::to_string(n.began - men) + " men lost" : "") + ".";
        z.below = hand.empty() ? "Nobody is in hand to go again before some hours have passed." : capital(battalions(int(hand.size()))) + (hand.size() == 1 ? " stands" : " stand") + " behind.";
        z.at = {g.scene.x + t.x, g.scene.y + t.y}, z.company = n.companies[0], z.until = b.tick + 25, z.lapse = "No word from you: the staff goes on by its own plan.";
        if (!hand.empty()) z.choices.push_back({"Send in the next", "fight:again", [this, &g, x = t.x, y = t.y] { sendReserve(g, x, y); }});
        if (const Reach r = reach(g, t.x, t.y); r.batteries && r.ours < 0) z.choices.push_back({"Guns on them", "fight:guns", [this, &g, x = t.x, y = t.y] { gunsOn(g, x, y); }});
        z.choices.push_back({"Break off everywhere", "fight:off", [this, &g, h] { fightOff(g, h); }});
        z.choices.push_back({"The staff decides", "fight:staff", [] {}});
        return open(std::move(z));
    }
    // One of ours goes in soon: with more fire first, or not at all.
    for (const Moment& m : w.all) if (m.kind == Moment::Next && m.at - b.tick <= 45 && m.at - b.tick >= 8 && mine(b.companies[size_t(m.company)].battalion)) {
        const int n = b.companies[size_t(m.company)].battalion;
        // What he has ordered himself, and what was sent off on the word of the man on the spot, which is asked by itself, is no question.
        const auto& news = g.now()->events;
        if (g.now()->told(n) || !ordered(*g.now(), n, true) || std::any_of(news.rbegin(), news.rend(), [&](const Event& e) { return e.battalion == n && b.tick - e.tick < 60 && (e.text.ends_with(" lie stopped") || e.text.ends_with(" lie pinned") || e.text.ends_with(" goes into the gap")); })) continue;
        if (b.tick < w.later && std::hypot(double(m.x - w.laterX), double(m.y - w.laterY)) < 2500) continue;        // he has said when
        if (w.told.count({n, m.x / 1000 * 100 + m.y / 1000}) || s.mission != Mission::Attack) continue;
        w.told.insert({n, m.x / 1000 * 100 + m.y / 1000});
        int there = 0, dug = 0;
        for (const Company& e : b.companies) if (e.side != g.player && !e.gone() && e.knownTick >= 0 && b.tick - e.knownTick < 120 && std::hypot(e.knownX / 10.0 - m.x, e.knownY / 10.0 - m.y) < 900) ++there, dug += e.seen >= 600 && e.dug > 300;
        const Reach r = reach(g, m.x, m.y);
        Quest z;
        z.say = m.text + (m.more ? " with " + battalions(m.more) + " more," : "") + " " + place(g, m.x, m.y) + " at " + clock(m.at) + ": " + (there ? companies(there) + " known there" + (dug * 2 > there ? ", most of them dug in" : "") : "nobody known there now") + ".";
        z.below = r.batteries ? capital(batteries(r.batteries)) + " can reach the place, with shells for " + (r.minutes < 20 ? "less than one shoot" : some(r.minutes / 20, "shoot", "shoots")) + " of twenty minutes." : "No battery reaches the place.";
        z.at = {g.scene.x + m.x, g.scene.y + m.y}, z.company = m.company, z.until = std::min(m.at - 5, b.tick + 25), z.lapse = "No word from you: the attack goes in as planned.";
        z.holds = [ordered, n](const Battle& t) { return ordered(t, n, true); };
        z.choices.push_back({"As planned", "fight:yes", [] {}});
        if (r.batteries && there && r.ours < 0) z.choices.push_back({"40 minutes of guns first", "fight:later", [this, &g, h, x = m.x, y = m.y, who = m.who] { Battle* t = g.orders(); const int at = t ? t->postpone(h, 40, who) : -1; if (at >= 0) watching_.later = at + 30, watching_.laterX = x, watching_.laterY = y, call(g, "The attack goes in at " + clock(at) + ".", "The guns fire until then, from " + clock(t->tick + 10) + " on.", {}); g.report("postponed: " + (at < 0 ? std::string("nobody") : clock(at))); }});
        z.choices.push_back({"Call it off", "fight:off", [this, &g, h, who = m.who] {
            Battle* t = g.orders();
            int kept = 0;
            if (t) for (int k : who) kept += t->callBack(h, k);
            call(g, kept ? "Called off. " + capital(battalions(kept)) + (kept == 1 ? " stays" : " stay") + " in your hand." : "It is too late: they are going in.", "", {}), g.report(kept ? "called off" : "too late");
        }});
        return open(std::move(z));
    }
    // They come at one of ours that is to hold.
    if (s.mission == Mission::Hold && !s.stands) for (const Moment& m : w.all) if (m.kind == Moment::Coming && m.coming >= 2 && mine(b.companies[size_t(m.company)].battalion)) {
        const int n = b.companies[size_t(m.company)].battalion;
        if (auto it = w.came.find(n); it != w.came.end() && b.tick - it->second < 90) continue;
        w.came[n] = b.tick;
        Quest z;
        z.say = m.text + ".", z.at = m.place, z.company = m.company, z.until = b.tick + 14, z.lapse = "No word from you: the staff leads on by itself.";
        z.holds = [h, line = s.line](const Battle& t) { const Headquarters& k = t.headquarters[size_t(h)]; return k.automatic && !k.stands && k.line == line && k.mission == Mission::Hold && k.step != Headquarters::Leaving; };
        z.below = hand.empty() ? "Nobody is in hand behind the line." : capital(battalions(int(hand.size()))) + (hand.size() == 1 ? " is" : " are") + " in hand behind the line.";
        if (const Reach r = reach(g, m.x, m.y); r.batteries && r.ours < 0) z.choices.push_back({"Guns on them", "fight:guns", [this, &g, x = m.x, y = m.y] { gunsOn(g, x, y); }});
        z.choices.push_back({"Hold at any cost", "fight:stand", [this, &g, h] { fightStand(g, h, true); }});
        // Going back pays before they are at the line; once somebody has run it costs more than it saves (docs/design.md, section 6): then he is not offered it, though the button on the strip stays.
        const Company& c = b.companies[size_t(m.company)];
        const bool early = std::hypot(c.x / 10.0 - m.x, c.y / 10.0 - m.y) > 600 && std::none_of(w.ran.begin(), w.ran.end(), [&](const Watching::Ran& r) { return b.tick - r.tick < 60; });
        if (w.behind && early) z.choices.push_back({"Back to the next line", "fight:back", [this, &g, h] { fightBack(g, h); }});
        z.choices.push_back({"The staff decides", "fight:staff", [] {}});
        return open(std::move(z));
    }
}
std::string Ui::name_(const app::Game& g, int battalion) const { return Words::bare(g, g.now()->battalions[size_t(battalion)]); }

void Ui::fightOff(app::Game& g, int h) {
    Battle* b = g.orders();
    if (!b) return;
    const bool any = b->breakOff(h, 180);
    call(g, any ? "Broken off. Nobody attacks again before " + clock(b->headquarters[size_t(h)].calm) + "." : "No attack before " + clock(b->headquarters[size_t(h)].calm) + ".", "Whom you have sent to hold a place stays there.", {});
    sound::play(sound::Cue::Pencil), g.report("broken off");
}
void Ui::fightStand(app::Game& g, int h, bool yes) {
    Battle* b = g.orders();
    if (!b) return;
    b->stand(h, yes);
    call(g, yes ? "Held at any cost." : "They may give way again.", yes ? "No company slips back while it can still: who breaks there breaks for good." : "", {});
    sound::play(sound::Cue::Stamp), g.report(yes ? "held at any cost" : "may give way");
}
void Ui::fightBack(app::Game& g, int h) {
    Battle* b = g.orders();
    if (!b) return;
    Option o = b->nextLine(h, true);
    if (o.tasks.empty()) { call(g, "There is no line behind this one.", "", {}); return; }
    for (auto& [n, t] : o.tasks) t.his = true;
    // A staff thinks before it does that, and writes orders; he has thought already, and the line has been chosen long ago. Twenty minutes until the first go, as long as any order of his takes.
    int first = INT32_MAX, last = 0;
    for (auto& [n, t] : o.tasks) first = std::min(first, t.start);
    for (auto& [n, t] : o.tasks) t.start -= std::max(0, first - b->tick - 20);
    for (auto& [n, t] : o.tasks) last = std::max(last, t.start);
    b->stand(h, false), b->adopt(h, o);
    call(g, "Back to the next line.", "The first go at " + clock(std::min(first, b->tick + 20)) + (last > b->tick + 20 ? ", whoever has them before him at " + clock(last) : "") + ".", {});
    sound::play(sound::Cue::Pencil), g.report("back a line");
}

// ---- The strip ------------------------------------------------------------------------------------------------------------
bool Ui::fightRuns(app::Game& g, double gone) {                  // while N runs on in the field: true, it has stopped
    Watching& w = watching_;
    moments(g);
    if (w.quest.on && w.quest.since > w.ranAt) { stopRun(g, "a decision"); return true; }
    for (const Moment& m : w.all) {
        const auto was = w.passed.find(m.key);
        const bool new_ = was == w.passed.end() || (m.at >= 0 && std::abs(m.at - was->second.at) > 15), due = m.at >= 0 && g.minutes() >= m.at - kBefore && new_, fresh = m.at < 0 && m.weight >= 55 && (m.kind != Moment::Coming || m.coming >= 3) && m.kind != Moment::Attack && new_;
        if (!due && !fresh) continue;
        w.passed[m.key] = {m.at, w.tick};
        if (gone < 1 && fresh) continue;                        // it went on already when he pressed
        stopRun(g, m.at >= 0 ? clock(m.at) + " " + m.text : m.text), watchMoment(g, m, true);
        return true;
    }
    return false;
}
void Ui::fightStrip(Paint& p, app::Game& g) {
    if (!g.now() || aloft_ || modal() || briefing_ || proposing(g) >= 0) return;
    if (std::none_of(g.now()->headquarters.begin(), g.now()->headquarters.end(), [&](const Headquarters& h) { return ownStaff(g, int(&h - g.now()->headquarters.data())); })) return;
    Watching& w = watching_;
    moments(g), fightFollow(g), fightAsk(g);
    if (!papers_ && !w.quest.on) return;                        // with the papers away only what he is asked lies there
    const float s = p.s, l = std::max(1.0f, s);
    const int h = w.hq;
    const Battle& b = *g.now();
    Quest& q = w.quest;
    const float wide = kWideStrip * s, x0 = std::floor(p.v.w / 2 - wide / 2), x1 = x0 + wide, in = wide - 28 * s;
    const auto head = q.on ? p.wrap(q.say, 13.5f, in) : std::vector<std::string>{};
    const float rows = float(w.all.size() + !w.kept.empty()) * 19, ask = q.on ? float(head.size()) * 17 + (q.below.empty() ? 0 : 16) + 36 : 0;
    const float tall = (papers_ ? rows + ask + 44 : ask + 6) * s, y1 = p.v.h - 34 * s, y0 = y1 - tall;          // what a button means is written below it
    const Rect r{x0, y0, x1, y1};
    const Laid laid = lay(p, 44);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 9 * s, s, 44);
    hots_.push_back({r, {}, {}, "fight"});
    const float x = x0 + 14 * s;
    float y = y0 + 6 * s;
    if (q.on) {
        p.t.box(x0, y0, x0 + 4 * s, y0 + (ask + 2) * s, kBlue);
        y += 12 * s;
        for (auto& t : head) p.type(x, y, t, 13.5f), y += 17 * s;
        if (!q.below.empty()) p.sign(x, y, q.below, 12.5f, kBlue), y += 16 * s;
        y -= 7 * s;
        float at = x;
        for (size_t k = 0; k < q.choices.size(); ++k) {
            const float bw = p.t.width(q.choices[k].word, {13 * s, 0, 0, 0.012f, Text::Sign}) + 24 * s;
            button(p, {at, y, at + bw, y + 23 * s}, q.choices[k].word.c_str(), 0, !k, [this, &g, k] {
                const auto act = watching_.quest.choices[k].act;
                g.report("said: " + watching_.quest.choices[k].word), watching_.quest.on = false, watching_.asked = g.now() ? g.now()->tick : 0, sound::play(sound::Cue::Slide), act();
            }, kBlue, q.choices[k].name);
            at += bw + 7 * s;
        }
        const Rect go{x1 - 60 * s, y, x1 - 12 * s, y + 23 * s};
        button(p, go, "Look", 0, false, [this, &g] { const Quest& z = watching_.quest; watchMoment(g, {Moment::Coming, -1, z.say, z.at, -1, 0, 0, 0, 1}, true); }, kInk, "fight:look");
        p.sign(go.x0 - 8 * s, y + 16 * s, say("until %s", clock(q.until).c_str()), 11.5f, kFaint, Right);
        y += 27 * s;
        if (!papers_) return;
        p.t.box(x, y, x1 - 14 * s, y + l, kRule), y += 3 * s;
    }
    if (!w.kept.empty()) {                                      // whom he keeps, and the way back to their staff
        const Rect row{x0 + 8 * s, y, x1 - 8 * s, y + 18.5f * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash), hint_ = "Give them back: the staff plans with them again";
        std::string t = "Kept in your hand: ";
        for (size_t k = 0; k < w.kept.size(); ++k) t += (k ? ", " : "") + name_(g, w.kept[k]);
        while (t.size() > 6 && p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}) > wide - 110 * s) chop(t);
        p.type(x, y + 14 * s, t, 12.5f, kBlue), p.sign(x1 - 14 * s, y + 14 * s, "give back", 12, kBlue, Right);
        hots_.push_back({row, [this, &g, h] { if (Battle* t = g.orders(); t && h >= 0) t->keep(h, {}); watching_.kept.clear(), sound::play(sound::Cue::Pencil), g.report("given back to the staff"); }, {}, "fight:give"});
        y += 19 * s;
    }
    for (size_t k = 0; k < w.all.size(); ++k) {
        const Moment& m = w.all[k];
        const Rect row{x0 + 8 * s, y, x1 - 8 * s, y + 18.5f * s};
        const bool here = w.follow && m.key == w.key;
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        p.type(x, y + 14 * s, m.at < 0 ? "now" : clock(m.at), 12.5f, m.at < 0 ? kRed : kInk);
        std::string t = m.text + (m.more ? ", " + battalions(m.more) + " more" : "");
        const bool goes = m.kind == Moment::Attack || m.kind == Moment::Next;       // where it goes, not where they stand now
        const std::string where = place(g, goes ? m.x : int32_t(m.place.x - g.scene.x), goes ? m.y : int32_t(m.place.y - g.scene.y));
        const float to = x1 - 34 * s - p.t.width(where, {12 * s, 0, 0, 0.012f, Text::Sign});
        while (t.size() > 6 && p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}) > to - x - 56 * s) chop(t);
        p.type(x + 46 * s, y + 14 * s, t, 12.5f, m.kind == Moment::Shaking || m.kind == Moment::Broken ? kRed : kInk);
        p.sign(x1 - 30 * s, y + 14 * s, where, 12, kFaint, Right);
        const float ax = x1 - 24 * s, ay = y + 9.5f * s;
        if (here) p.t.disc(ax + 5 * s, ay, 4 * s, kBlue, 0);
        else p.t.line(ax, ay, ax + 6 * s, ay, 1.6f * s, kBlue), p.t.line(ax + 5 * s, ay, ax + 11 * s, ay, 7 * s, 0, {kBlue});
        hots_.push_back({row, [this, &g, m] { watchMoment(g, m, true), sound::play(sound::Cue::Slide), g.report("look: " + m.text); }, {}, say("fight:%zu", k + 1)});
        y += 19 * s;
    }
    y += 5 * s;
    // What he can say at any time, and N.
    const Moment* next = nullptr;
    for (const Moment& m : w.all) if (m.at >= 0 && !next && m.at - kBefore > b.tick) next = &m;
    const std::string on = onFrom_ >= 0 ? "Stop" : next ? "On to " + clock(next->at - kBefore) : "On to the next";
    const float gap = 6 * s, first = 128 * s, each = (x1 - 14 * s - x - first - gap * 4) / 4;
    auto at = [&](int i) { return i ? Rect{x + first + gap + float(i - 1) * (each + gap), y, x + first + gap + float(i - 1) * (each + gap) + each, y + 24 * s} : Rect{x, y, x + first, y + 24 * s}; };
    if (button(p, at(0), on.c_str(), 0, onFrom_ >= 0, [this, &g] { runOn(g); }, kBlue, "fight:next")) hint_ = "The clock runs on to just before the next thing here, and the map goes there (N)";
    const bool leads = h >= 0 && b.headquarters[size_t(h)].automatic && b.headquarters[size_t(h)].step != Headquarters::Leaving;
    const bool any = std::any_of(b.companies.begin(), b.companies.end(), [&](const Company& c) { return c.side == g.player && !c.gone() && types[c.type].branch == Branch::Artillery && c.arms[0] > 0; });
    if (button(p, at(1), "Guns on...", 0, tool_ == Tool::GunsOn, any ? std::function<void()>([this] { tool_ = tool_ == Tool::GunsOn ? Tool::None : Tool::GunsOn; }) : std::function<void()>{}, kBlue, "fight:shells")) hint_ = std::string("Every battery in reach, for twenty minutes, in ten. What they fire today is missing tomorrow.") + (b.keen ? " Meanwhile they answer nobody else, and who fires on from one place is found" : "");
    const auto& hand = w.hand;
    if (button(p, at(2), hand.empty() ? "Nobody in hand" : say("Send in (%zu)", hand.size()).c_str(), 0, tool_ == Tool::SendIn, hand.empty() ? std::function<void()>{} : [this] { tool_ = tool_ == Tool::SendIn ? Tool::None : Tool::SendIn; }, kBlue, "fight:reserve")) hint_ = "The nearest battalion in hand goes where you point: at them, if they are there, else to hold the place";
    if (!leads) return;
    const Headquarters& s_ = b.headquarters[size_t(h)];
    if (s_.mission == Mission::Attack) {
        const bool calm = s_.calm > b.tick;
        if (button(p, at(3), calm ? say("Quiet until %s", clock(s_.calm).c_str()).c_str() : "Break off", 0, calm, [this, &g, h, calm] { if (!calm) return fightOff(g, h); if (Battle* t = g.orders()) t->headquarters[size_t(h)].calm = 0, t->headquarters[size_t(h)].look = t->tick + 1; call(g, "The staff may attack again.", "", {}), g.report("on again"); }, kInk, "fight:break")) hint_ = calm ? "The staff may attack again" : "All attacks of the division: whoever is in comes back, and for three hours nobody goes";
    } else {
        if (button(p, at(3), "Hold at any cost", 0, s_.stands, [this, &g, h, yes = !s_.stands] { fightStand(g, h, yes); }, kInk, "fight:hold")) hint_ = s_.stands ? "They may give way again" : "No step back: who can still slip away does not, and whoever breaks there breaks for good";
        if (button(p, at(4), "Back a line", 0, false, !w.behind ? std::function<void()>{} : [this, &g, h] { fightBack(g, h); }, kInk, "fight:line")) hint_ = "The next line behind; half of them stay half an hour longer. It saves men before they are at the line, hardly any after";
    }
}
// Whoever flies up to the map leaves the field to its staffs: nobody stands idle there because he is not to be asked.
void Ui::fightAway(app::Game& g) {
    Watching& w = watching_;
    if (!aloft_) { w.left = -1; return; }
    if (w.left < 0) w.left = time_;
    if (time_ - w.left < 8 || w.table != table(g)) return;
    for (size_t h = 0; h < g.now()->headquarters.size(); ++h) if (ownStaff(g, int(h)) && !g.now()->headquarters[h].kept.empty()) if (Battle* b = g.orders()) b->keep(int(h), {}), note(b->tick, "You have left the field: the staff plans with all its battalions again.", 0, {}), g.report("left: given back to the staff");
    w.quest.on = false;
}
// The same numbers on the ground, where the lines point.
void Ui::drawMoments(Paint& p, app::Game& g) {
    if (watching_.table != table(g) || !papers_) return;
    const float s = p.s;
    for (const Moment& m : watching_.all) if (m.at >= 0 || m.kind == Moment::Broken) if (const Pixel q = p.at({g.scene.x + m.x, g.scene.y + m.y}); q.ok && p.v.camera.dist > 700) {
        p.t.disc(q.x, q.y, 5 * s, m.kind == Moment::Broken ? kRed : kBlue, kPaper);
        p.sign(q.x + 9 * s, q.y + 4 * s, m.at >= 0 ? clock(m.at) : m.open ? "open" : "", 12, m.kind == Moment::Broken ? kRed : kBlue, Left, kHalo);
    }
}
}  // namespace ui
