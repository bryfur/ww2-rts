// The strip at the foot of a battle: where something happens or is about to, what the staff is about to do with him looking on, and the four or five things he can say to it at any time. A click on a
// line takes the map there and it goes with those men until he moves it himself; N runs on to just before the next line that has an hour. A question lies there for some minutes of the battle and then
// lapses, with what was done instead in the diary; it holds up nothing else. All of it from what he can know: his own plans and men, and the enemy who has been seen. docs/design.md, section 6.
#include "ui.hpp"
#include "attack.hpp"
#include "sound/cue.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace sim;
namespace {
constexpr double kClose = 520;                                  // metres of camera distance
constexpr int kBefore = 3, kGap = 12;                           // minutes before its hour that a run ends; between two questions
constexpr float kWideStrip = 640;
bool front(const Company& c) { const Branch k = types[c.type].branch; return k != Branch::Artillery && k != Branch::Train && k != Branch::AntiAir; }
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
// The battle as it takes an order of his; what the strip says of it is asked anew in the next picture.
Battle* Ui::tell(app::Game& g) {
    watching_.tick = -1;
    return g.orders();
}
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
    w.hq = staffHere(g), w.look = w.hq < 0 ? Battle::Outlook{} : plans.outlook(w.hq);        // as it stands now, with what he has just said, though the clock may stand still
    auto put = [&](Moment m) { w.all.push_back(std::move(m)); };
    std::vector<int> ours;
    for (size_t k = 0; k < b.battalions.size(); ++k) if (ownBattalion(g, int(k))) ours.push_back(int(k));
    for (const auto& h : b.happenings(ours)) {                  // what the battle says of them, in words
        using H = Battle::Happening;
        const std::string who = Words::bare(g, b.battalions[size_t(h.who[0])]);
        const uint64_t key = uint64_t(h.who[0]) * 8;
        Moment m{Moment::Attack, h.at, "", {}, h.company, h.x, h.y, 0, key};
        g.toMap(b.companies[size_t(h.company)], m.place.x, m.place.y);
        m.who = h.who, m.more = int(h.who.size()) - 1, m.coming = h.coming, m.metres = h.metres;
        switch (h.kind) {
        case H::Attack: m.text = who + " attacks" + (h.metres > 250 ? ", " + far_(h.metres) + " to go" : ", at its objective"), m.weight = 60, m.key += 1; break;
        case H::Next: m.kind = Moment::Next, m.text = who + " attacks", m.key += 2; break;
        case H::Forming: m.kind = Moment::Forming, m.text = who + " is still forming up to attack", m.weight = 45, m.key += 7; break;
        case H::Shaking: m.kind = Moment::Shaking, m.text = Words::bare(g, b.companies[size_t(h.company)]) + (shelled(g, h.company) ? " is close to breaking under shells" : " is close to breaking"), m.weight = 75, m.key += 3; break;
        case H::Coming: m.kind = Moment::Coming, m.text = capital(companies(h.coming)) + (h.coming == 1 ? " is approaching " : " are approaching ") + who + ", " + far_(h.metres) + " away", m.weight = 58 + 3 * std::min(5, h.coming), m.key += 4; break;
        case H::UnderFire: m.kind = Moment::Coming, m.text = who + " is under fire", m.weight = front(b.companies[size_t(h.company)]) ? 35 : 50, m.key += 5; break;
        }
        put(std::move(m));
    }
    std::map<int, std::vector<const Watching::Ran*>> gone;     // those of one battalion are one line
    for (const auto& r : w.ran) if (b.tick - r.tick < 20 && size_t(r.company) < b.companies.size()) gone[b.companies[size_t(r.company)].battalion].push_back(&r);
    for (auto& [n, all] : gone) {
        const auto& r = *all.back();                            // the last of them
        bool stands = false;                                    // somebody of ours who has not run
        for (const Company& c : b.companies) stands |= c.side == g.player && front(c) && (c.state == State::Ready || c.state == State::Stalled) && std::hypot(g.scene.x + c.x / 10.0 - r.at.x, g.scene.y + c.y / 10.0 - r.at.y) < 1000;
        const std::string text = all.size() > 1 && n >= 0 ? capital(companies(int(all.size()))) + " of " + Words::bare(g, b.battalions[size_t(n)]) + " have broken and run, the last at " + clock(r.tick) : Words::bare(g, b.companies[size_t(r.company)]) + " has broken and run, " + clock(r.tick);
        put({Moment::Broken, -1, text, r.at, -1, int32_t(r.at.x - g.scene.x), int32_t(r.at.y - g.scene.y), 66 - (b.tick - r.tick) + 4 * int(all.size()), size_t(r.company) * 8 + 6, 0, 0, 0, {}, !stands});
    }
    for (const Strike& s : plans.strikes) if (s.side == g.player && s.tick > b.tick && !s.picked) { put({Moment::Raid, s.tick, "Dive bombers", {g.scene.x + s.x, g.scene.y + s.y}, -1, s.x, s.y, 0, size_t(s.tick) * 8 + 7}); break; }
    const FireTask* fire = nullptr;
    for (const FireTask& f : plans.fires) if (f.side == g.player && !f.smoke && f.firm && !f.his && f.start > b.tick && (!fire || f.start < fire->start)) fire = &f;
    if (fire) put({Moment::Fire, fire->start, "Our artillery opens fire", {g.scene.x + fire->x, g.scene.y + fire->y}, -1, fire->x, fire->y, 0, size_t(fire->start) * 8});
    std::stable_sort(w.all.begin(), w.all.end(), [](const Moment& a, const Moment& c) { return (a.at >= 0) != (c.at >= 0) ? a.at < 0 : a.at < 0 ? a.weight > c.weight : a.at < c.at; });
    // A thing that has been gone for ten minutes is a new one when it comes again.
    for (const Moment& m : w.all) if (auto it = w.passed.find(m.key); it != w.passed.end()) it->second.seen = b.tick;
    std::erase_if(w.passed, [&](auto& p) { return b.tick - p.second.seen > 10; });
    // The first shots of a fight: a battalion that has fired at nobody for half an hour, and nobody of ours near it either. N stops there and not when all is over.
    const bool begun = w.shotAt >= 0;
    w.first = -1;
    std::vector<std::pair<int, int>> now;                       // battalion, company
    for (int n : ours) for (int i : b.battalions[size_t(n)].companies) if (const Company& c = b.companies[size_t(i)]; !c.gone() && front(c) && ((c.fired && c.target >= 0) || c.lost > 0 || c.suppression > 150)) { now.push_back({n, i}); break; }
    for (auto [n, i] : now) {
        const Company& c = b.companies[size_t(i)];
        const auto was = w.shot.find(n);
        if (begun && w.first < 0 && (was == w.shot.end() || b.tick - was->second > 30) && std::none_of(w.shot.begin(), w.shot.end(), [&](auto& o) {
                if (b.tick - o.second > 20 || o.first == n || size_t(o.first) >= b.battalions.size()) return false;
                for (int k : b.battalions[size_t(o.first)].companies) if (const Company& q = b.companies[size_t(k)]; !q.gone() && std::hypot(q.x - c.x, q.y - c.y) < 20000) return true;
                return false; })) w.first = i;
    }
    for (auto [n, i] : now) w.shot[n] = b.tick;
    w.shotAt = b.tick;
    // Three lines, the worst first; what comes later only where there is room for it.
    if (w.all.size() > 3) w.all.resize(3);
    // One thing the staff would do about it, if it is worth asking for.
    w.advice = {};
    if (!w.quest.on) for (const Moment& m : w.all) if (m.at < 0 && w.advice.word.empty()) w.advice = remedy(g, m);
}

// What could be done about it, in one click: shells on whoever fires there, somebody beside them who goes at him, back into cover; or a reserve where the line has gone.
Ui::Advice Ui::remedy(const app::Game& g, const Moment& m) const {
    const Watching& w = watching_;
    const Battle& b = *g.now();
    // A proposal is taken at its word by whoever does not know the game: played through as such a one on 24 December 2026 it sent a whole reserve to one place, and one tank company into the guns. So only what is
    // likely to help: one battalion to a place, and only if it is there within the hour; the guns on one target at a time; nobody at whoever he cannot hurt, or who would knock him out first.
    if (m.kind == Moment::Broken) {
        if (!m.open || w.look.hand.empty() || b.tick - w.reserved < 60) return {};
        float near = 1e9f;
        for (int n : w.look.hand) for (int i : b.battalions[size_t(n)].companies) if (const Company& c = b.companies[size_t(i)]; !c.gone()) near = std::min(near, std::hypot(float(c.x / 10 - m.x), float(c.y / 10 - m.y)) / float(std::max(1, types[c.type].march)));
        if (near > 45) return {};
        return {Advice::Reserve, "The nearest battalion of the reserve goes there, about " + std::to_string(std::max(5, int(near) / 5 * 5 + 15)) + " minutes", m.x, m.y};
    }
    if ((m.kind != Moment::Shaking && m.kind != Moment::Coming) || m.company < 0 || size_t(m.company) >= b.companies.size()) return {};
    const Company& c = b.companies[size_t(m.company)];
    if (c.gone() || !own(g, m.company) || c.held) return {};
    int foe = -1;
    float most = 0;
    for (auto& [who, a] : w.aims) if (who.second == m.company && size_t(who.first) < b.companies.size() && !b.companies[size_t(who.first)].gone() && b.companies[size_t(who.first)].seen >= 300 && a.much > most) most = a.much, foe = who.first;
    if (foe >= 0 && std::none_of(w.errands.begin(), w.errands.end(), [&](const Errand& d) { return !d.over && d.foe == foe; })) {
        const Company& e = b.companies[size_t(foe)];
        const bool train = types[e.type].branch == Branch::Train;       // it is gone before the first shell falls
        const bool laid = std::any_of(b.fires.begin(), b.fires.end(), [&](const FireTask& f) { return f.side == g.player && f.his && !f.smoke && f.end > b.tick; });       // they have something to do
        if (!laid && !train && shootAt(g, e.x / 10, e.y / 10).can()) return {Advice::Shell, "Our guns on " + (e.seen >= 600 ? "the " + foeName(g, foe) : std::string("whoever")) + (e.seen >= 600 ? " that fires at " : " fires at ") + Words::bare(g, c), e.x / 10, e.y / 10, -1, foe};
        if (const int k = train ? -1 : helper(g, foe, {m.company}, true); k >= 0 && helps(g, k, foe)) return {Advice::Help, Words::bare(g, b.companies[size_t(k)]) + " goes at the " + foeName(g, foe) + " that fires at " + Words::bare(g, c), e.x / 10, e.y / 10, k, foe};
    }
    if (m.kind == Moment::Shaking && c.state == State::Ready && c.order != Order::FallBack && !c.under(Word::Back, b.tick)) return {Advice::Back, Words::bare(g, c) + " goes back into cover before it breaks", c.x / 10, c.y / 10, m.company};
    return {};
}
// Would this company go in at him with some hope?
bool Ui::helps(const app::Game& g, int company, int foe) const {
    const Battle& b = *g.now();
    const Company &c = b.companies[size_t(company)], &e = b.companies[size_t(foe)];
    const Assault a = attackOn(b, {company}, foe);
    if (!a.known || !a.useless.empty() || (a.bites && !a.rush) || (a.hard && !armoured(c))) return false;
    if (std::hypot(float(c.x - e.x), float(c.y - e.y)) > 12000 || (armoured(c) ? c.vehiclesRunning() < 8 : c.men < e.men * 2 / 3)) return false;
    int others = 0;                                             // whoever of his stands about him
    for (const Company& o : b.companies) others += o.side == e.side && &o != &e && !o.gone() && o.state != State::Routed && o.seen >= 300 && ::ui::line(o) == 0 && std::hypot(float(o.x - e.x), float(o.y - e.y)) < 5000;
    return others < 2;
}
void Ui::follow(app::Game& g, const Advice& a) {
    g.report("advice: " + a.word);
    if (a.kind == Advice::Shell) gunsOn(g, a.x, a.y);
    if (a.kind == Advice::Help) strikeAt(g, {a.company}, a.foe);
    if (a.kind == Advice::Reserve) watching_.reserved = g.now()->tick, sendReserve(g, a.x, a.y);
    if (a.kind == Advice::Back) if (Battle* b = tell(g)) b->call(a.company, Word::Back), sound::play(sound::Cue::Pencil), call(g, Words::bare(g, b->companies[size_t(a.company)]) + " is called back into cover.", "", {}), note(b->tick, "You: " + a.word, 0, {g.scene.x + a.x, g.scene.y + a.y});
    watching_.advice = {};
}

// Is it shells that fall on this company, most of all?
bool Ui::shelled(const app::Game& g, int company) const {
    float guns = 0, others = 0;
    for (auto& [who, a] : watching_.aims) if (who.second == company && size_t(who.first) < g.now()->companies.size()) (types[g.now()->companies[size_t(who.first)].type].branch == Branch::Artillery ? guns : others) += a.much;
    if (const Company& c = g.now()->companies[size_t(company)]; true) for (auto& [who, a] : watching_.aims) if (who.second < 0 && std::hypot(double(a.x - c.x / 10), double(a.y - c.y / 10)) < 300) guns += a.much / 4;
    return guns > others;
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
    if (!w.follow && !his && lead_.stage == Leading::There && !lead_.free && !lead_.tour && lead_.company >= 0 && lead_.table == table(g) && time_ - lead_.since > 14 && w.begun != lead_.table) {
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
    if (time_ - w.since > 12 && time_ - w.quiet > 6 && !g.paused) for (const Moment& m : w.all) if ((m.at < 0 ? m.weight >= 40 : m.at - b.tick <= 2 * kBefore) && m.key != w.key && !(w.been.count(m.key) && time_ - w.been[m.key] < 75)) { w.been[w.key] = w.been[m.key] = time_, watchMoment(g, m, false), g.report("the map goes to: " + m.text); return; }
    if (!c) return;
    Spot to = where(g, w.company);
    to.x += c->faceX * 0.11, to.y += c->faceY * 0.11;           // a little before them
    const double k = 1 - std::exp(-2.5 * dt);
    if (std::hypot(to.x - w.eye.x, to.y - w.eye.y) > 700) w.eye = to; else w.eye.x += (to.x - w.eye.x) * k, w.eye.y += (to.y - w.eye.y) * k;
    if (std::hypot(w.eye.x - lookX_, w.eye.y - lookY_) > 25 || w.high > 0) g.lookAt(w.eye.x, w.eye.y, w.high);
    if (time_ - w.since > 4) w.high = 0;                        // he is there: the height is his
}

// ---- The guns ---------------------------------------------------------------------------------------------------------
Battle::Shoot Ui::shootAt(const app::Game& g, int32_t x, int32_t y) const {
    const int from = (g.now()->tick + app::Game::kGunDelay + 4) / 5 * 5;
    return g.now()->shoot(g.player, x, y, from, from + 20);
}
std::string Ui::shoots(const app::Game& g, int minutes) const {
    const int more = minutes / 20 - 1;
    std::string s = more > 0 ? "Shells for " + some(more, "more barrage", "more barrages") + " like this" : "These are their last shells";
    // A battery of the division he speaks to: what its columns bring once the fight is over, by the road it has. While a battle he has opened goes on nothing comes up.
    const int h = staffHere(g);
    if (!g.war || g.war->companies || h < 0 || g.stands.empty()) return s + ". ";
    for (int n : g.now()->headquarters[size_t(h)].battalions) for (int i : g.now()->battalions[size_t(n)].companies) if (size_t(i) < g.stands[0].ids.size() && g.stands[0].ids[size_t(i)] >= 0) {
        const int unit = g.stands[0].ids[size_t(i)] / app::Stand::kIds;
        if (size_t(unit) >= g.war->units.size()) continue;
        const auto& u = g.war->units[size_t(unit)];
        const int brought = g.war->shellsIn(u, std::min<int>(u.ammo, 500), 12) / 10;       // of its hundred minutes in the column, once half of that is gone
        return s + (brought < 10 ? "; the columns can bring almost none overnight. " : brought < 20 ? "; overnight the columns can bring enough for half of one, once the fighting stops. " : "; overnight the columns can bring enough for " + word(brought / 20) + ", once the fighting stops. ");
    }
    return s + ". ";
}
bool Ui::gunsOn(app::Game& g, int32_t x, int32_t y) {
    const Battle::Shoot r = shootAt(g, x, y);
    const Spot at{g.scene.x + x, g.scene.y + y};
    if (r.near >= 0) { call(g, Words::bare(g, g.now()->companies[size_t(r.near)]) + " is too close: we do not fire within 300 m of our own men.", "Smoke can still be laid there; or call them back first.", at), g.report("guns: too near"); return false; }
    if (r.guns.empty()) { call(g, r.late ? "No battery can fire there in time: " + batteries(r.late) + " in reach " + (r.late == 1 ? "is" : "are") + " changing position or pinned down." : "No battery that has shells can reach " + words_.goal(g, x, y) + ".", "", at), g.report("guns: none"); return false; }
    const int from = (g.now()->tick + app::Game::kGunDelay + 4) / 5 * 5, to = from + 20;
    auto l = guns(g);
    l.push_back({g.player, from, to, x, y, false, -1, true}), g.guns(std::move(l)), watching_.tick = -1;
    std::string who;                                            // whose attack goes in meanwhile, and has no guns
    for (const Moment& m : watching_.all) if (m.kind == Moment::Next && m.at < to && m.at + 30 > from && std::hypot(double(m.x - x), double(m.y - y)) > 900 && who.empty()) who = m.text.substr(0, m.text.find(" attacks")) + " attacks at " + clock(m.at) + " without their support.";
    const std::string rest = (r.late ? capital(some(r.late, "more is", "more are")) + " changing position or pinned down. " : "") + (r.others ? "They divide their fire between this target and " + some(r.others, "other", "others") + " you have named. " : "");
    call(g, capital(batteries(int(r.guns.size()))) + " on " + words_.goal(g, x, y) + ", " + clock(from) + " to " + clock(to) + ".", rest + shoots(g, r.minutes) + who, at);
    g.report("guns on: " + wire_ + " " + wireSays_);
    Errand d;                                                     // and what comes of it
    d.kind = Errand::Guns, d.since = from, d.until = to, d.at = at, d.what = "shells " + words_.at(at.x, at.y) + ", " + clock(from) + " to " + clock(to);
    for (size_t i = 0; i < g.before()->companies.size(); ++i) if (const Company& c = g.before()->companies[i]; c.side != g.player && !c.gone() && c.seen >= 300 && std::hypot(c.x / 10 - x, c.y / 10 - y) < 400) d.under[int(i)] = c.men;
    note(g.now()->tick, "You: " + d.what, 0, at), errand(g, std::move(d));
    return true;
}
// Smoke: no shell of it hurts anybody, so it may fall before our own men.
bool Ui::smokeOn(app::Game& g, int32_t x, int32_t y) {
    const Battle::Shoot r = shootAt(g, x, y);
    const Spot at{g.scene.x + x, g.scene.y + y};
    int with = 0;
    for (int i : r.guns) with += weapons[types[g.now()->companies[size_t(i)].type].group[0].weapon].smoke;
    if (!with) { call(g, r.guns.empty() ? "No battery that has shells can reach " + words_.goal(g, x, y) + " in time." : "Those that reach it have no smoke shells.", "", at), g.report("smoke: none"); return false; }
    const int from = (g.now()->tick + app::Game::kGunDelay + 4) / 5 * 5, to = from + 30;
    auto l = guns(g);
    l.push_back({g.player, from, to, x, y, true, -1, true}), g.guns(std::move(l)), watching_.tick = -1;
    call(g, capital(batteries(with)) + (with == 1 ? " lays" : " lay") + " smoke " + words_.at(at.x, at.y) + ", " + clock(from) + " to " + clock(to) + ".", "Whoever attacks behind it should be close by then.", at);
    note(g.now()->tick, "You: smoke " + words_.at(at.x, at.y) + ", " + clock(from) + " to " + clock(to), 0, at), g.report("smoke on: " + wire_);
    return true;
}
// Dive bombers that are on their way already go where they are told, as long as they have not picked their mark.
bool Ui::diveOn(app::Game& g, int32_t x, int32_t y) {
    const Spot at{g.scene.x + x, g.scene.y + y};
    if (const int near = g.now()->tooNear(g.player, x, y); near >= 0) { call(g, Words::bare(g, g.now()->companies[size_t(near)]) + " is too close: nothing is dropped within 300 m of our own men.", "", at), g.report("raid: too near"); return false; }
    Battle* b = tell(g);
    for (Strike& s : b->strikes) if (s.side == g.player && !s.picked && s.tick - Strike::kPicks > b->tick) {
        s.x = x, s.y = y;
        call(g, "The dive bombers go to " + words_.goal(g, x, y) + ", " + clock(s.tick) + ".", "", at), note(b->tick, "You: dive bombers " + words_.at(at.x, at.y) + " at " + clock(s.tick), 0, at), g.report("raid sent: " + wire_);
        return true;
    }
    call(g, "It is too late: they have picked their mark.", "", at), g.report("raid: too late");
    return false;
}
int Ui::allowed(const app::Game& g, int32_t& x, int32_t& y) const {
    const Battle& b = *g.now();
    if (b.tooNear(g.player, x, y) < 0) return 0;
    for (int out = 40; out <= 520; out += 40) {
        int best = -1, foes = -1;
        for (int k = 0; k < 24; ++k) {                          // of all as near as that the one with the most of him under it
            const auto u = int32_t(x + out * std::cos(k * 0.261799)), v = int32_t(y + out * std::sin(k * 0.261799));
            if (b.tooNear(g.player, u, v) >= 0 || !b.ground.inside(u / b.ground.cell, v / b.ground.cell)) continue;
            int n = 0;
            for (const Company& c : b.companies) n += c.side != g.player && visible(g, c) && std::hypot(c.x / 10.0 - u, c.y / 10.0 - v) < 250;
            if (n > foes) foes = n, best = k;
        }
        if (best >= 0) { x += int32_t(out * std::cos(best * 0.261799)), y += int32_t(out * std::sin(best * 0.261799)); return out; }
    }
    return -1;
}
// While he points: where they would fall, who would fire, or why nobody can.
void Ui::drawPointing(Paint& p, app::Game& g) {
    Spot to;
    if ((tool_ != Tool::GunsOn && tool_ != Tool::SmokeOn && tool_ != Tool::DiveOn) || !inside_ || hot(mx_, my_) || !p.v.pick(mx_, my_, to.x, to.y)) return;
    auto x = int32_t(to.x - g.scene.x), y = int32_t(to.y - g.scene.y);
    const float s = p.s;
    const bool smoke = tool_ == Tool::SmokeOn, dive = tool_ == Tool::DiveOn;
    const int close = smoke ? -1 : g.now()->tooNear(g.player, x, y), off = close < 0 ? 0 : allowed(g, x, y);
    if (off > 0) {                                              // here not: there it can be done, and the click means that place
        const Text::Pen no{kRed, kHalo, 1 * s, 6 * s, false};
        const Spot there{g.scene.x + x, g.scene.y + y};
        p.stroke(p.ring(to, 60, 60), 1.4f * s, 1.4f * s, no), p.arrow(p.path({to, there}), 1.2f * s, 1.6f * s, 9 * s, {kBlue, kHalo, 1 * s, 0, false});
        to = there;
    }
    const Battle::Shoot r = shootAt(g, x, y);
    std::vector<int> fire;
    for (int i : r.guns) if (!smoke || weapons[types[g.now()->companies[size_t(i)].type].group[0].weapon].smoke) fire.push_back(i);
    const int near = smoke ? -1 : dive ? g.now()->tooNear(g.player, x, y) : r.near;
    const bool can = near < 0 && (dive || !fire.empty());
    const uint32_t ink = can ? kBlue : kRed;
    p.stroke(p.ring(to, 250, 250), 2 * s, 2 * s, {ink, kHalo, 1.5f * s, can ? 0 : 7 * s, false});
    if (!dive) for (int i : fire) p.arrow(p.path({where(g, i), to}), 0.8f * s, 1.4f * s, 8 * s, {alpha(ink, 0.55f), alpha(kHalo, 0.4f), 1 * s, 0, false});
    int under = 0, hit = 0;
    for (size_t i = 0; i < g.now()->companies.size(); ++i) if (const Company& c = g.now()->companies[i]; c.side != g.player && visible(g, c) && std::hypot(c.x / 10.0 - x, c.y / 10.0 - y) < 250) {
        ++under;
        if (can) p.stroke(p.ring(where(g, int(i)), 110, 110), 1.6f * s, 1.6f * s, {kRed, kHalo, 1 * s, 0, false}), ++hit;
    }
    const int from = (g.now()->tick + app::Game::kGunDelay + 4) / 5 * 5;
    double reach = 0, least = 1e18;                             // how much it is too far
    for (auto& c : g.now()->companies) if (c.side == g.player && !c.gone() && types[c.type].branch == Branch::Artillery && c.arms[0] > 0) if (const double d = std::hypot(c.x / 10.0 - x, c.y / 10.0 - y), k = weapons[types[c.type].group[0].weapon].range; d - k < least) least = d - k, reach = k;
    if (near >= 0) hint_ = Words::bare(g, g.now()->companies[size_t(near)]) + " stands within 300 m: nobody fires there. Smoke may fall there";
    else if (can) hint_ = (off > 0 ? Words::bare(g, g.now()->companies[size_t(close)]) + " stands within 300 m of there: " + far_(off) + " further on. " : std::string()) + (dive ? std::string("Dive bombers") : capital(batteries(int(fire.size())))) + (dive ? "" : ", " + clock(from) + " to " + clock(from + (smoke ? 30 : 20))) + (smoke ? "" : under ? "; " + companies(under) + " of his there" : "; nobody known there");
    else hint_ = least > 0 && reach > 0 ? "Out of range by " + far_(least) : smoke && !r.guns.empty() ? "No smoke shells with those that reach it" : r.late ? "Those in range are moving or pinned down" : "No battery can fire there";
}
bool Ui::sendReserve(app::Game& g, int32_t x, int32_t y) {
    const int h = staffHere(g);
    Battle* b = h < 0 ? nullptr : tell(g);
    if (!b) return false;
    const Sent s = b->sendIn(h, x, y);
    const Spot at{g.scene.x + x, g.scene.y + y};
    if (s.battalion < 0) { call(g, "No battalion is in reserve.", "Battalions that have attacked rest for some hours, those with orders carry them out, and those in contact with the enemy cannot leave.", at), g.report("reserve: none"); return false; }
    const int left = int(b->outlook(h).hand.size());
    call(g, Words::bare(g, b->battalions[size_t(s.battalion)]) + (s.attacks ? " attacks " + words_.goal(g, x, y) + " at " : " goes to " + words_.goal(g, x, y) + " and can be there at ") + clock(s.at) + ".", left ? capital(battalions(left)) + (left == 1 ? " is" : " are") + " left in reserve." : "Nothing is left in reserve.", at);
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
    if (!w.look.leads || lead_.stage == Leading::Called || lead_.stage == Leading::Coming) return;
    auto mine = [&](int n) { return n >= 0 && b.battalions[size_t(n)].hq == h; };
    auto name = [&](int n) { return Words::bare(g, b.battalions[size_t(n)]); };
    auto open = [&](Quest n) {
        if (n.holds && !n.holds(*g.now())) return;              // settled already
        q = std::move(n), q.on = true, q.since = time_, w.asked = b.tick;
        if (onFrom_ >= 0) stopRun(g, "a decision");
        g.pace.hold(60, 12), sound::play(sound::Cue::Telephone), g.report("asks: " + q.say + " " + q.below);
    };
    const auto& hand = w.look.hand;                             // whom he keeps too: they are his to send
    std::vector<int> kept;                                      // and of those whoever stands ready
    for (auto& k : w.look.kept) if (k.duty == Battle::Duty::Kept) kept.push_back(k.battalion);
    // Does this battalion still have an attack before it, or a place to go to, by its staff's orders?
    auto ordered = [h](const Battle& t, int n, bool attack) {
        const Battalion& m = t.battalions[size_t(n)];
        if (!t.headquarters[size_t(h)].automatic || m.held) return false;
        for (size_t k = size_t(std::max(0, m.task)); k < m.plan.size(); ++k) if (const Task& f = m.plan[k]; f.by == h && (f.mission == Mission::Attack ? int(k) > m.task || m.phase < PullingBack : !attack && f.go)) return true;
        return false;
    };
    auto leads = [h](const Battle& t) { const Headquarters& k = t.headquarters[size_t(h)]; return k.automatic && k.calm <= t.tick && k.step != Headquarters::Leaving; };
    const std::string rest = hand.empty() ? "Nothing is left in reserve then." : capital(battalions(int(hand.size()))) + (hand.size() == 1 ? " is" : " are") + " left in reserve then.";
    // The staff has sent somebody off on the word of the man on the spot: he may call him back.
    for (size_t k = b.events.size(); k-- > 0 && b.tick - b.events[k].tick <= 3;) {
        const Event& e = b.events[k];
        const bool gap = e.text.ends_with(" goes into the gap"), shut = e.text.ends_with(" closes the gap"), dug = e.text.ends_with(" lie pinned"), spent = dug || e.text.ends_with(" lie stopped");
        if (e.company >= 0 || !mine(e.battalion) || !(gap || shut || spent) || w.told.count({e.battalion, e.tick})) continue;
        // Whoever goes to the same place in the same minute is one matter; and what he has ordered himself is none.
        std::vector<int> go;
        for (const Event& f : b.events) if (f.tick == e.tick && f.x == e.x && f.y == e.y && f.company < 0 && mine(f.battalion) && std::find(go.begin(), go.end(), f.battalion) == go.end()) w.told.insert({f.battalion, f.tick}), go.push_back(f.battalion);
        std::erase_if(go, [&](int k) { return g.now()->told(k); });
        if (go.empty()) continue;
        const int n = go[0];
        const int32_t x = e.x, y = e.y;
        Quest z;
        z.say = (spent ? (dug ? "The enemy is pinned down in his foxholes " : "The enemy has been stopped ") + place(g, x, y) + ". " : "There is a gap in our line " + place(g, x, y) + ". ") + name(n) + (go.size() > 1 ? " and " + some(int(go.size()) - 1, "more", "more") : "") + (shut ? go.size() > 1 ? " go there and hold." : " goes there and holds." : go.size() > 1 ? " counter-attack." : " counter-attacks.");
        z.below = rest, z.at = {g.scene.x + x, g.scene.y + y}, z.company = b.battalions[size_t(n)].companies[0], z.until = b.tick + 14, z.lapse = "No answer from you: " + name(n) + (go.size() > 1 ? " and " + some(int(go.size()) - 1, "more go.", "more go.") : " goes.");
        z.choices.push_back({"Agree", "fight:yes", [] {}});
        z.holds = [ordered, go](const Battle& t) { return std::any_of(go.begin(), go.end(), [&](int k) { return ordered(t, k, false); }); };
        auto back = [this, &g, h, go] {
            Battle* t = tell(g);
            int stay = 0;
            std::string late;
            if (t) for (int k : go) { if (t->callBack(h, k)) ++stay; else late = name_(g, k); }
            if (!late.empty()) call(g, late + " can no longer be called back.", "", {});
            if (stay) watching_.offered = t->tick;
            g.report(stay ? "called back" : "too late");
        };
        z.choices.push_back({go.size() > 1 ? "Keep them in reserve" : "Keep it in reserve", "fight:keep", [back] { back(); }});
        if (!shut && shootAt(g, x, y).can()) z.choices.push_back({"Shell them instead", "fight:guns", [this, &g, back, x, y] { if (gunsOn(g, x, y)) back(); }});
        return open(std::move(z));
    }
    // What he keeps in his own hand, and there is work for it.
    if (!kept.empty() && b.tick >= w.offered + 30) if (const Chance c = b.chance(h, kept); c.kind) {
        w.offered = b.tick;
        Quest z;
        z.say = (c.kind == Chance::Spent ? c.dug ? "The enemy is pinned down in his foxholes " : "The enemy has been stopped " : "There is a gap in our line ") + place(g, c.x, c.y) + ". " + name(c.who[0]) + (c.who.size() > 1 ? " and " + some(int(c.who.size()) - 1, "more", "more") : "") + " can be there at " + clock(c.at) + ".";
        z.below = c.who.size() > 1 ? "You kept them in reserve. Send them now?" : "You kept it in reserve. Send it now?", z.at = {g.scene.x + c.x, g.scene.y + c.y}, z.company = b.battalions[size_t(c.who[0])].companies[0], z.until = b.tick + 14, z.lapse = "No answer from you: " + name(c.who[0]) + (c.who.size() > 1 ? " and " + some(int(c.who.size()) - 1, "more stay", "more stay") : " stays") + " in reserve.";
        z.holds = [h, n = c.who[0]](const Battle& t) { return t.battalions[size_t(n)].hq == h && t.duty(n) == Battle::Duty::Kept; };
        z.choices.push_back({c.who.size() > 1 ? "Send them" : "Send it", "fight:yes", [this, &g, h, c] {
            Battle* t = tell(g);
            const auto go = t ? t->seize(h, c, true) : std::vector<int>{};
            if (go.empty()) call(g, "Nobody can get there any more.", "", {});
            g.report(go.empty() ? "nobody goes" : "it goes");
        }});
        z.choices.push_back({c.who.size() > 1 ? "Hold them back" : "Hold it back", "fight:keep", [] {}});
        if (c.kind != Chance::Close && shootAt(g, c.x, c.y).can()) z.choices.push_back({"Shell them", "fight:guns", [this, &g, c] { gunsOn(g, c.x, c.y); }});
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
        z.say = name(e.battalion) + (e.text.ends_with(" breaks off") ? " has broken off its attack " : " has been thrown back ") + place(g, t.x, t.y) + (n.began - men >= 10 ? ", " + std::to_string(n.began - men) + " men lost" : "") + ".";
        z.below = hand.empty() ? "No battalion is in reserve, and it will be hours before one can attack again." : capital(battalions(int(hand.size()))) + (hand.size() == 1 ? " is" : " are") + " in reserve.";
        z.at = {g.scene.x + t.x, g.scene.y + t.y}, z.company = n.companies[0], z.until = b.tick + 25, z.lapse = "No answer from you: the staff carries on with its own plan.";
        if (!hand.empty()) z.choices.push_back({"Send in the next", "fight:again", [this, &g, x = t.x, y = t.y] { sendReserve(g, x, y); }});
        if (shootAt(g, t.x, t.y).can()) z.choices.push_back({"Shell them", "fight:guns", [this, &g, x = t.x, y = t.y] { gunsOn(g, x, y); }});
        z.choices.push_back({"Break off all attacks", "fight:off", [this, &g, h] { fightOff(g, h); }});
        z.choices.push_back({"Let the staff decide", "fight:staff", [] {}});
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
        const Battle::Shoot r = b.shoot(g.player, m.x, m.y, b.tick + 10, b.tick + 30);
        Quest z;
        z.say = m.text + (m.more ? " with " + battalions(m.more) + " more," : "") + " " + place(g, m.x, m.y) + " at " + clock(m.at) + ": " + (there ? companies(there) + " known there" + (dug * 2 > there ? ", most of them dug in" : "") : "no enemy known there now") + ".";
        z.below = !r.guns.empty() ? capital(batteries(int(r.guns.size()))) + " can fire on it, with shells for " + (r.minutes < 20 ? "less than one barrage" : some(r.minutes / 20, "barrage", "barrages")) + " of twenty minutes." : r.late ? "No battery can fire on it now." : "No battery can reach it.";
        z.at = {g.scene.x + m.x, g.scene.y + m.y}, z.company = m.company, z.until = std::min(m.at - 5, b.tick + 25), z.lapse = "No answer from you: the attack goes ahead as planned.";
        z.holds = [ordered, n](const Battle& t) { return ordered(t, n, true); };
        z.choices.push_back({"As planned", "fight:yes", [] {}});
        if (r.can() && there) z.choices.push_back({"Shell them for 40 minutes first", "fight:later", [this, &g, h, x = m.x, y = m.y, who = m.who] { Battle* t = tell(g); const int at = t ? t->postpone(h, 40, who) : -1; if (at >= 0) watching_.later = at + 30, watching_.laterX = x, watching_.laterY = y, call(g, "The attack goes in at " + clock(at) + ".", "The artillery fires until then, from " + clock(t->tick + 10) + " on." + (t->shoot(g.player, x, y, t->tick + 10, at).others ? " It divides its fire between this and your other targets." : ""), {}); g.report("postponed: " + (at < 0 ? std::string("nobody") : clock(at))); }});
        z.choices.push_back({"Call it off", "fight:off", [this, &g, h, who = m.who] {
            Battle* t = tell(g);
            int kept = 0;
            if (t) for (int k : who) kept += t->callBack(h, k);
            call(g, kept ? "Called off. " + capital(battalions(kept)) + (kept == 1 ? " stays" : " stay") + " in reserve." : "It is too late: they are already attacking.", "", {}), g.report(kept ? "called off" : "too late");
        }});
        return open(std::move(z));
    }
    // They come at one of ours that is to hold.
    if (s.mission == Mission::Hold && !s.stands) for (const Moment& m : w.all) if (m.kind == Moment::Coming && m.coming >= 2 && mine(b.companies[size_t(m.company)].battalion)) {
        const int n = b.companies[size_t(m.company)].battalion;
        if (auto it = w.came.find(n); it != w.came.end() && b.tick - it->second < 90) continue;
        w.came[n] = b.tick;
        Quest z;
        z.say = m.text + ".", z.at = m.place, z.company = m.company, z.until = b.tick + 14, z.lapse = "No answer from you: the staff carries on by itself.";
        z.holds = [h, line = s.line](const Battle& t) { const Headquarters& k = t.headquarters[size_t(h)]; return k.automatic && !k.stands && k.line == line && k.mission == Mission::Hold && k.step != Headquarters::Leaving; };
        z.below = hand.empty() ? "No battalion is in reserve behind the line." : capital(battalions(int(hand.size()))) + (hand.size() == 1 ? " is" : " are") + " in reserve behind the line.";
        if (shootAt(g, m.x, m.y).can()) z.choices.push_back({"Shell them", "fight:guns", [this, &g, x = m.x, y = m.y] { gunsOn(g, x, y); }});
        z.choices.push_back({"Hold at all costs", "fight:stand", [this, &g, h] { fightStand(g, h, true); }});
        // Going back pays before they are at the line; once somebody has run it costs more than it saves (docs/design.md, section 6): then he is not offered it, though the button on the strip stays.
        const bool early = m.metres > 600 && std::none_of(w.ran.begin(), w.ran.end(), [&](const Watching::Ran& r) { return b.tick - r.tick < 60; });
        if (!w.look.back.empty() && early) z.choices.push_back({"Fall back to the next line", "fight:back", [this, &g, h] { fightBack(g, h); }});
        z.choices.push_back({"Let the staff decide", "fight:staff", [] {}});
        return open(std::move(z));
    }
}
std::string Ui::name_(const app::Game& g, int battalion) const { return Words::bare(g, g.now()->battalions[size_t(battalion)]); }

void Ui::fightOff(app::Game& g, int h) {
    Battle* b = tell(g);
    if (!b) return;
    const bool any = b->breakOff(h, 180);
    call(g, any ? "All attacks are broken off. None begins again before " + clock(b->headquarters[size_t(h)].calm) + "." : "No attack before " + clock(b->headquarters[size_t(h)].calm) + ".", "Battalions you have sent to hold a place stay there.", {});
    sound::play(sound::Cue::Pencil), g.report("broken off");
}
void Ui::fightStand(app::Game& g, int h, bool yes) {
    Battle* b = tell(g);
    if (!b) return;
    b->stand(h, yes);
    const bool stepping = yes && b->outlook(h).stepping;
    call(g, yes ? "The line is to be held at all costs." : "They may fall back again.", stepping ? "Those already falling back go on to the next line and the others follow; from there nobody retreats." : yes ? "No company slips away while it still can, and one that breaks is lost for good." : "", {});
    sound::play(sound::Cue::Stamp), g.report(yes ? "held at any cost" : "may give way");
}
void Ui::fightBack(app::Game& g, int h) {
    Battle* b = tell(g);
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
    call(g, "Falling back to the next line.", "The first move at " + clock(std::min(first, b->tick + 20)) + (last > b->tick + 20 ? ", those in contact with the enemy at " + clock(last) : "") + ".", {});
    sound::play(sound::Cue::Pencil), g.report("back a line");
}

// ---- The strip ------------------------------------------------------------------------------------------------------------
bool Ui::fightRuns(app::Game& g, double gone) {                  // while N runs on in the field: true, it has stopped
    Watching& w = watching_;
    moments(g);
    if (w.quest.on && w.quest.since > w.ranAt) { stopRun(g, "a decision"); return true; }
    if (w.first >= 0) {
        const int i = std::exchange(w.first, -1), n = g.before()->companies[size_t(i)].battalion;
        const std::string who = n >= 0 ? name_(g, n) : Words::bare(g, g.before()->companies[size_t(i)]);
        call(g, "The first shots: " + who + " has met the enemy.", "", where(g, i));
        stopRun(g, "the first shots, " + who), watchMoment(g, {Moment::Coming, -1, who, where(g, i), i, 0, 0, 0, uint64_t(i) + 7000000}, true);
        return true;
    }
    for (const Moment& m : w.all) {
        const auto was = w.passed.find(m.key);
        const bool new_ = was == w.passed.end() || (m.at >= 0 && std::abs(m.at - was->second.at) > 15), due = m.at >= 0 && g.minutes() >= m.at - kBefore && new_, fresh = m.at < 0 && m.weight >= 55 && (m.kind != Moment::Coming || m.coming >= 3) && m.kind != Moment::Attack && m.kind != Moment::Forming && new_;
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
    if (w.errandsAt != g.before()->tick) w.errandsAt = g.before()->tick, errands(g);
    if (!papers_ && !w.quest.on) return;                        // with the papers away only what he is asked lies there
    const float s = p.s, l = std::max(1.0f, s);
    const int h = w.hq;
    const Battle& b = *g.now();
    Quest& q = w.quest;
    const float wide = kWideStrip * s, x0 = std::floor(p.v.w / 2 - wide / 2), x1 = x0 + wide, in = wide - 28 * s;
    const auto head = q.on ? p.wrap(q.say, 13.5f, in) : std::vector<std::string>{};
    // What he has ordered himself and what has come of it: the last two of them, and of the last what would help.
    std::vector<const Errand*> mine;
    for (auto d = w.errands.rbegin(); d != w.errands.rend() && mine.size() < 2; ++d) if (d->told >= 0 || !d->over) mine.push_back(&*d);
    std::reverse(mine.begin(), mine.end());
    const Errand* aided = nullptr;
    for (const Errand* d : mine) if (!d->over && !d->help.empty()) aided = d;
    const auto words = aided ? p.lines(aided->help, 12.5f, in) : std::vector<std::string>{};
    const bool advised = !q.on && !w.advice.word.empty();
    const bool could = aided && (aided->aid >= 0 || aided->smoke || aided->shells);
    const float rows = float(1 + w.all.size() + mine.size() + !w.look.kept.empty() + (w.look.quiet >= 0 && !w.look.attacks)) * 19 + float(words.size()) * 15 + (could ? 27 : 0) + (advised ? 27 : 0), ask = q.on ? float(head.size()) * 17 + (q.below.empty() ? 0 : 16) + 36 : 0;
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
    {                                                           // how it stands: men lost on both sides, and what is left in each before it gives way
        int64_t men[2] = {}, gone[2] = {}, weight[2] = {}, heart[2] = {};
        for (auto& m : b.companies) { const int k = m.side == g.player ? 0 : 1; men[k] += m.start, gone[k] += std::max(0, m.start - m.men), weight[k] += std::max<int>(1, m.start), heart[k] += int64_t(std::max<int>(1, m.start)) * (m.gone() || m.state == State::Routed ? 0 : std::clamp<int>((m.cohesion - 250) * 1000 / 700, 0, 1000)); }
        const float us = weight[0] ? float(heart[0]) / float(weight[0]) / 1000 : 0, them = weight[1] ? float(heart[1]) / float(weight[1]) / 1000 : 0, lean = us - them;
        auto round_ = [](int64_t n) { return thousands(n < 100 ? (n + 5) / 10 * 10 : n < 1000 ? (n + 25) / 50 * 50 : (n + 50) / 100 * 100); };
        const std::string t = (gone[0] < 10 ? std::string("Hardly any losses yet") : "We have lost " + thousands(gone[0]) + " of " + thousands((men[0] + 50) / 100 * 100) + " men") + (gone[1] >= 20 ? ", the enemy about " + round_(gone[1]) : "");
        p.t.disc(x + 5 * s, y + 10 * s, 4.5f * s, lean > 0.08f ? kWell : lean < -0.08f ? kRed : kAmber, 0), p.type(x + 16 * s, y + 14 * s, t, 12.5f);
        const float bx1 = x1 - 14 * s, bx0 = bx1 - 150 * s, mid = (bx0 + bx1) / 2, half = 74 * s;
        p.t.box(bx0, y + 6 * s, bx1, y + 13 * s, alpha(kInk, 0.10f)), p.t.box(mid - 1 * s - half * us, y + 6 * s, mid - 1 * s, y + 13 * s, kBlue), p.t.box(mid + 1 * s, y + 6 * s, mid + 1 * s + half * them, y + 13 * s, kRed);
        if (over({bx0, y, bx1, y + 19 * s})) hint_ = say("What is left in both sides before they give way: ours %.0f %%, theirs about %.0f %%", 100 * us, 100 * them);
        y += 19 * s;
    }
    auto state = [&](std::string t, const char* what, const char* hint, const char* id, std::function<void()> click) {        // something he has said that still holds, and the way to take it back
        const Rect row{x0 + 8 * s, y, x1 - 8 * s, y + 18.5f * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash), hint_ = hint;
        while (t.size() > 6 && p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}) > wide - 110 * s) chop(t);
        p.type(x, y + 14 * s, t, 12.5f, kBlue), p.sign(x1 - 14 * s, y + 14 * s, what, 12, kBlue, Right);
        hots_.push_back({row, std::move(click), {}, id});
        y += 19 * s;
    };
    if (!w.look.kept.empty()) {
        std::string t = "Kept in reserve by you: ";
        for (auto& k : w.look.kept) t += (&k != &w.look.kept[0] ? ", " : "") + name_(g, k.battalion) + (k.duty == Battle::Duty::Fighting ? " (in contact)" : k.duty == Battle::Duty::Spent ? " (exhausted)" : k.duty == Battle::Duty::Kept ? "" : " (under way)");
        state(t, "give back", "Give them back: the staff can use them again", "fight:give", [this, &g, h] { if (Battle* t = tell(g); t && h >= 0) t->keep(h, {}); watching_.look.kept.clear(), sound::play(sound::Cue::Pencil), g.report("given back to the staff"); });
    }
    auto resume = [this, &g, h] { if (Battle* t = tell(g)) t->headquarters[size_t(h)].calm = 0, t->headquarters[size_t(h)].look = t->tick + 1, watching_.look.quiet = -1; call(g, "The staff may attack again.", "", {}), g.report("on again"); };
    if (w.look.quiet >= 0 && !w.look.attacks) state("No attacks before " + clock(w.look.quiet), "take back", "The staff may attack again", "fight:resume", resume);
    for (size_t k = 0; k < mine.size(); ++k) {
        const Errand* d = mine[k];
        const Rect row{x0 + 8 * s, y, x1 - 8 * s, y + 18.5f * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash), hint_ = d->what;
        const uint32_t ink = d->mark == 1 ? kWell : d->mark == 2 ? kRed : kInk;
        const float says = p.t.width(d->says, {12.5f * s, 0, 0, 0.012f, Text::Sign});
        std::string t = "You: " + d->what;
        while (t.size() > 8 && p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}) > x1 - 26 * s - says - x) chop(t);
        p.type(x, y + 14 * s, t, 12.5f, kBlue), p.sign(x1 - 14 * s, y + 14 * s, d->says, 12.5f, ink, Right);
        hots_.push_back({row, [this, &g, at = d->at] { if (backDist_ <= 0) back_ = {lookX_, lookY_}, backDist_ = lookDist_; stay(), g.lookAt(at.x, at.y, std::min(lookDist_, 1500.0)); }, {}, say("fight:you:%zu", k + 1)});
        y += 19 * s;
    }
    if (aided) {
        for (auto& t : words) p.sign(x, y + 12 * s, t, 12.5f, kInk), y += 15 * s;
        if (could) {
            float at = x;
            auto offer = [&](const std::string& word, const char* id, const char* hint, std::function<void()> act) {
                const float bw = p.t.width(word, {13 * s, 0, 0, 0.012f, Text::Sign}) + 22 * s;
                if (button(p, {at, y + 2 * s, at + bw, y + 24 * s}, word.c_str(), 0, false, std::move(act), kBlue, id)) hint_ = hint;
                at += bw + 7 * s;
            };
            const int foe = aided->foe;
            if (aided->aid >= 0) offer("Send " + Words::bare(g, b.companies[size_t(aided->aid)]) + " too", "fight:aid", "It goes in beside them", [this, &g, foe, k = aided->aid] { strikeAt(g, {k}, foe, true); });
            if (aided->smoke) offer("Smoke before them", "fight:candles", "They throw smoke eighty metres ahead: he cannot aim for six minutes, and neither can they", [this, &g, who = aided->who] {
                Battle* t = tell(g);
                int n = 0;
                if (t) for (int i : who) if (Company& c = t->companies[size_t(i)]; !c.gone() && c.candles > 0) t->call(i, Word::Smoke), ++n;
                for (Errand& d : watching_.errands) d.smoke = false;
                call(g, n ? "Smoke before them in half a minute." : "They have no smoke left.", "", {}), sound::play(sound::Cue::Pencil), g.report(n ? "candles" : "no candles");
            });
            if (aided->shells) offer("Shell him first", "fight:shellhim", "Every battery in reach, for twenty minutes; they wait meanwhile", [this, &g, foe, who = aided->who] {
                Battle* t = tell(g);
                if (!t) return;
                const Company e = t->companies[size_t(foe)];
                if (!gunsOn(g, e.x / 10, e.y / 10)) return;
                for (int i : who) if (const Company& c = t->companies[size_t(i)]; !c.gone() && c.state == State::Ready) g.order(i, Order::Hold, g.scene.x + c.x / 10.0, g.scene.y + c.y / 10.0);
            });
            y += 27 * s;
        }
    }
    for (size_t k = 0; k < w.all.size(); ++k) {
        const Moment& m = w.all[k];
        const Rect row{x0 + 8 * s, y, x1 - 8 * s, y + 18.5f * s};
        const bool here = w.follow && m.key == w.key;
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        p.type(x, y + 14 * s, m.at < 0 ? "now" : clock(m.at), 12.5f, m.at < 0 ? kRed : kInk);
        std::string t = m.text + (m.more ? ", " + battalions(m.more) + " more" : "");
        const bool goes = m.kind == Moment::Attack || m.kind == Moment::Next || m.kind == Moment::Forming;       // where it goes, not where they stand now
        const std::string where = place(g, goes ? m.x : int32_t(m.place.x - g.scene.x), goes ? m.y : int32_t(m.place.y - g.scene.y));
        const float to = x1 - 34 * s - p.t.width(where, {12 * s, 0, 0, 0.012f, Text::Sign});
        while (t.size() > 6 && p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}) > to - x - 56 * s) chop(t);
        p.type(x + 46 * s, y + 14 * s, t, 12.5f, m.kind == Moment::Shaking || m.kind == Moment::Broken ? kRed : kInk);
        p.sign(x1 - 30 * s, y + 14 * s, where, 12, kFaint, Right);
        const float ax = x1 - 24 * s, ay = y + 9.5f * s;
        if (here) p.t.disc(ax + 5 * s, ay, 4 * s, kBlue, 0);
        else p.t.line(ax, ay, ax + 6 * s, ay, 1.6f * s, kBlue), p.t.line(ax + 5 * s, ay, ax + 11 * s, ay, 7 * s, 0, {kBlue});
        hots_.push_back({row, [this, &g, m] { watchMoment(g, m, true), sound::play(sound::Cue::Slide), g.report("look: " + m.text); }, {}, say("fight:%zu", k + 1)});
        if (m.kind == Moment::Raid && m.at - Strike::kPicks > b.tick) {        // they can still be sent elsewhere
            const float bx = x + 52 * s + p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter});
            const Rect to_{bx, y + 1 * s, bx + 92 * s, y + 18 * s};
            if (button(p, to_, "Send elsewhere", 0, tool_ == Tool::DiveOn, [this] { tool_ = tool_ == Tool::DiveOn ? Tool::None : Tool::DiveOn; }, kBlue, "fight:dive")) hint_ = "Then click where they are to drop their bombs";
        }
        y += 19 * s;
    }
    if (advised) {                                              // the staff would do this about it
        const Rect go{x1 - 76 * s, y + 3 * s, x1 - 14 * s, y + 24 * s};
        std::string t = "The staff proposes: " + w.advice.word;
        while (t.size() > 20 && p.t.width(t, {12.5f * s, 0, 0, 0.012f, Text::Sign}) > go.x0 - 8 * s - x) chop(t);
        p.sign(x, y + 17 * s, t, 12.5f, kInk);
        button(p, go, "Do it", 0, false, [this, &g, a = w.advice] { follow(g, a); }, kBlue, "fight:do");
        y += 27 * s;
    }
    y += 5 * s;
    // What he can say at any time, and N.
    const Moment* next = nullptr;
    for (const Moment& m : w.all) if (m.at >= 0 && !next && m.at - kBefore > b.tick) next = &m;
    const std::string on = onFrom_ >= 0 ? "Stop" : next ? "On to " + clock(next->at - kBefore) : "Next event";
    const int many = w.look.leads && !w.look.attacks ? 5 : 4;
    const float gap = 6 * s, first = (many > 4 ? 108 : 124) * s, each = (x1 - 14 * s - x - first - gap * float(many)) / float(many);
    auto at = [&](int i) { return i ? Rect{x + first + gap + float(i - 1) * (each + gap), y, x + first + gap + float(i - 1) * (each + gap) + each, y + 24 * s} : Rect{x, y, x + first, y + 24 * s}; };
    if (button(p, at(0), on.c_str(), 0, onFrom_ >= 0, [this, &g] { runOn(g); }, kBlue, "fight:next")) hint_ = "Runs the clock to just before the next event here, and shows it on the map (N)";
    const bool leads = w.look.leads;
    const bool any = std::any_of(b.companies.begin(), b.companies.end(), [&](const Company& c) { return c.side == g.player && !c.gone() && types[c.type].branch == Branch::Artillery && c.arms[0] > 0; });
    if (button(p, at(1), "Artillery...", 0, tool_ == Tool::GunsOn, any ? std::function<void()>([this] { tool_ = tool_ == Tool::GunsOn ? Tool::None : Tool::GunsOn; }) : std::function<void()>{}, kBlue, "fight:shells")) hint_ = std::string("Every battery in reach fires for twenty minutes, starting in ten. What they fire today is missing tomorrow.") + (b.keen ? " Meanwhile they answer no other calls, and batteries that keep firing from one place are found" : "");
    if (button(p, at(2), "Smoke...", 0, tool_ == Tool::SmokeOn, any ? std::function<void()>([this] { tool_ = tool_ == Tool::SmokeOn ? Tool::None : Tool::SmokeOn; }) : std::function<void()>{}, kBlue, "fight:smoke")) hint_ = "Smoke shells for half an hour, starting in ten minutes: nobody aims through them";
    const auto& hand = w.look.hand;
    if (button(p, at(3), hand.empty() ? "No reserve" : say("Send in (%zu)", hand.size()).c_str(), 0, tool_ == Tool::SendIn, hand.empty() ? std::function<void()>{} : [this] { tool_ = tool_ == Tool::SendIn ? Tool::None : Tool::SendIn; }, kBlue, "fight:reserve")) hint_ = "The nearest battalion in reserve goes where you point: it attacks the enemy there, or holds the place if there is none";
    if (!leads) return;
    if (w.look.attacks) {
        const bool calm = w.look.quiet >= 0;
        if (button(p, at(4), calm ? say("Quiet until %s", clock(w.look.quiet).c_str()).c_str() : "Break off", 0, calm, [this, &g, h, calm, resume] { calm ? resume() : fightOff(g, h); }, kInk, "fight:break")) hint_ = calm ? "The staff may attack again" : "Breaks off all attacks of the division: those attacking come back, and nobody attacks for three hours";
    } else {
        if (button(p, at(4), "Hold fast", 0, w.look.stands, [this, &g, h, yes = !w.look.stands] { fightStand(g, h, yes); }, kInk, "fight:hold")) hint_ = w.look.stands ? "They may fall back again" : "No retreat: companies that could still slip away do not, and those that break are lost for good";
        if (button(p, at(5), "Fall back", 0, false, w.look.back.empty() ? std::function<void()>{} : [this, &g, h] { fightBack(g, h); }, kInk, "fight:line")) hint_ = "To the next line behind; half of them stay half an hour longer. It saves men before the enemy reaches the line, hardly any afterwards";
    }
}
// Whoever flies up to the map leaves the field to its staffs: nobody stands idle there because he is not to be asked.
void Ui::fightAway(app::Game& g) {
    Watching& w = watching_;
    if (!aloft_) { w.left = -1; return; }
    const int now = g.before()->tick;                           // by the clock of the battle: a look at the map while it stands still leaves nothing
    if (w.left < 0) w.left = now;
    if (now - w.left < 10 || w.table != table(g)) return;
    for (size_t h = 0; h < g.now()->headquarters.size(); ++h) if (ownStaff(g, int(h)) && !g.now()->headquarters[h].kept.empty()) if (Battle* b = tell(g)) b->keep(int(h), {}), note(b->tick, "You have left the battle: the staff has all its battalions again.", 0, {}), g.report("left: given back to the staff");
    if (w.quest.on) w.quest.on = false, note(now, w.quest.lapse, 0, w.quest.at), g.report("lapsed: " + w.quest.lapse);
}
// The same numbers on the ground, where the lines point.
void Ui::drawMoments(Paint& p, app::Game& g) {
    if (watching_.table != table(g) || !papers_) return;
    const float s = p.s;
    // What the strip speaks of and the picture does not show: a small arrow at the edge, with what is there and how far. Red to him, blue to ours.
    if (p.v.camera.dist < 4000) {
        const Rect in{306 * s, 104 * s, p.v.w - 306 * s, p.v.h - 236 * s};
        const Pixel mid = p.at({lookX_, lookY_});
        int n = 0;
        for (const Moment& m : watching_.all) if (m.at < 0 && mid.ok && n < 3) {
            const bool his = m.kind == Moment::Coming && m.coming > 0;
            const Spot to = his ? Spot{g.scene.x + m.x, g.scene.y + m.y} : m.place;
            const double dx = to.x - lookX_, dy = to.y - lookY_, l = std::hypot(dx, dy);
            if (const Pixel q = p.at(to); l < 60 || (q.ok && q.x > in.x0 && q.x < in.x1 && q.y > in.y0 && q.y < in.y1)) continue;
            const double step = std::min(0.15 * p.v.camera.dist, l);
            const Pixel q = p.at({lookX_ + dx / l * step, lookY_ + dy / l * step});
            const float ux = q.x - mid.x, uy = q.y - mid.y, ul = std::hypot(ux, uy);
            if (!q.ok || ul < 0.5f) continue;
            const float cx = (in.x0 + in.x1) / 2, cy = (in.y0 + in.y1) / 2, k = std::min((in.x1 - cx) / std::max(1e-3f, std::fabs(ux / ul)), (in.y1 - cy) / std::max(1e-3f, std::fabs(uy / ul)));
            const float ex = cx + ux / ul * k, ey = cy + uy / ul * k;
            const uint32_t ink = his ? kRed : kBlue;
            const Text::Pen pen{ink, kHalo, 1.5f * s, 0, false};
            p.t.line(ex - ux / ul * 26 * s, ey - uy / ul * 26 * s, ex - ux / ul * 11 * s, ey - uy / ul * 11 * s, 3 * s, 3 * s, pen), p.t.line(ex - ux / ul * 12 * s, ey - uy / ul * 12 * s, ex, ey, 13 * s, 0, pen);
            const std::string word = (his ? companies(m.coming) + ", " : m.company >= 0 && size_t(m.company) < g.now()->companies.size() ? Words::bare(g, g.now()->companies[size_t(m.company)]) + ", " : std::string()) + far_(l);
            p.sign(std::clamp(ex - ux / ul * 34 * s, in.x0 + 50 * s, in.x1 - 50 * s), ey - uy / ul * 34 * s + (uy > 0 ? -4 : 12) * s, word, 12.5f, ink, Centre, kHalo), ++n;
        }
    }
    for (const Moment& m : watching_.all) if (m.at >= 0 || m.kind == Moment::Broken) if (const Pixel q = p.at({g.scene.x + m.x, g.scene.y + m.y}); q.ok && p.v.camera.dist > 700) {
        p.t.disc(q.x, q.y, 5 * s, m.kind == Moment::Broken ? kRed : kBlue, kPaper);
        p.sign(q.x + 9 * s, q.y + 4 * s, m.at >= 0 ? clock(m.at) : m.open ? "open" : "", 12, m.kind == Moment::Broken ? kRed : kBlue, Left, kHalo);
    }
}
}  // namespace ui
