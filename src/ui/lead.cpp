// "Lead it?" Every few days of the war a slip: one of his divisions is about to fight somewhere worth seeing. Yes takes him from the map of Europe down to its men some ten
// minutes before its attack, and brings him back when he has seen what came of it; no, or nothing, and the staff does as it would have done. Going there gives nobody an order:
// the staff leads on, and whoever he chooses obeys him. docs/orders.md, section 6. When it asks: foresee.hpp.
#include "ui.hpp"
#include "foresee.hpp"
#include "sound/cue.hpp"
#include "sim/decided.hpp"
#include "campaign/fights.hpp"

namespace ui {
using namespace campaign;
namespace {
constexpr int kGap = 44, kAfterYes = 24, kAfterNo = 68;         // hours of the war between two slips. Ours
constexpr double kOften = 60, kRefused = 120;                   // and seconds of the running clock, however fast the days go by: since the last one, and since he has said no; but no longer than ten days of the war. Ours
constexpr double kLand = 330, kAbove = 4200, kRun = 900, kSlow = 10, kFollow = 15;         // metres of camera distance, in the end and while the clock runs on; game seconds a second on the way to the hour, and while he flies; seconds the map goes with the company
std::string foes(const Sighting* s) {
    if (!s || !s->known) return "an unidentified enemy";
    static const char* const kind[] = {"infantry", "cavalry", "mountain troops", "motorised troops", "tanks", "a garrison"};
    return kind[int(s->kind)];
}
std::string whole(const std::string& n) { return n.substr(0, n.find(" (")); }       // without what stands in brackets
std::string at(const std::string& place) { return (place.find(" of ") == std::string::npos ? "at " : "") + place; }
}  // namespace

// From one place and height to another as one would look: up first if it is far, and down again, the land passing at one pace (van Wijk and Nuij, 2003).
void Ui::Flight::go(Spot from, double high, Spot to, double low, double now) {
    a = from, b = to, w0 = high, w1 = low, begun = now, on = true;
    far = std::hypot(b.x - a.x, b.y - a.y);
    if (far > 0.01 * w1) {
        const double p = kBend * kBend, q = p * p * far * far, b0 = (w1 * w1 - w0 * w0 + q) / (2 * w0 * p * far), b1 = (w1 * w1 - w0 * w0 - q) / (2 * w1 * p * far);
        r0 = std::log(-b0 + std::sqrt(b0 * b0 + 1)), all = (std::log(-b1 + std::sqrt(b1 * b1 + 1)) - r0) / kBend;
    } else r0 = 0, all = std::fabs(std::log(w1 / w0)) / kBend;
    lasts = std::clamp(all * 0.6, 1.2, 6.0);
}
void Ui::Flight::where(double now, Spot& at, double& high) const {
    const double t = std::clamp((now - begun) / lasts, 0.0, 1.0), s = all * t * t * (3 - 2 * t);
    if (far > 0.01 * w1) {
        const double p = kBend * kBend, u = w0 / p * (std::cosh(r0) * std::tanh(kBend * s + r0) - std::sinh(r0)) / far;
        at = {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u}, high = w0 * std::cosh(r0) / std::cosh(kBend * s + r0);
    } else at = b, high = w0 * std::exp((w1 < w0 ? -1 : 1) * kBend * s);
    if (t >= 1) at = b, high = w1;
}

// Whether that company of the battle on the table belongs to the division he was called to.
static bool of(const app::Game& g, size_t i, int unit) { return !g.stands.empty() && i < g.stands[0].ids.size() && g.stands[0].ids[i] >= 0 && g.stands[0].ids[i] / app::Stand::kIds == unit; }

// What became of the battalions he sent in all at once; `still`: how many have neither taken their place nor been thrown back.
static std::string blow(const sim::Battle& b, const std::vector<int>& sent, int at, int& still) {
    int took = 0, back = 0, last = 0;
    for (int n : sent) {
        const auto& m = b.battalions[size_t(n)];
        if (m.taken > at && m.taken >= m.stopped) ++took, last = std::max(last, m.taken);
        else if (m.stopped > at) ++back, last = std::max(last, m.stopped);
    }
    const int all = int(sent.size());
    still = all - took - back;
    const std::string rest = still ? "; no word yet from " + std::string(still == 1 ? "the other" : "the others") + "." : ".";
    if (took == all) return (all == 1 ? "The battalion you sent" : all == 2 ? "Both battalions you sent" : "All " + std::to_string(all) + " battalions you sent") + std::string(" got through by ") + clock(last) + ".";
    if (back == all) return "Your attack was thrown back by " + clock(last) + ".";
    if (still == all) return "No word yet from the battalions you sent.";
    return std::to_string(took ? took : back) + " of the " + std::to_string(all) + " battalions you sent " + (took ? "got through" : back == 1 ? "was thrown back" : "were thrown back") + (took && back ? ", " + std::to_string(back) + (back == 1 ? " was" : " were") + " thrown back" : "") + rest;
}
// The next attack of ours in the battle on the table, by its staff's orders: the battalion, or -1.
static int nextAttack(const app::Game& g, int unit, int& start) {
    const sim::Battle& b = *g.now();
    int best = -1;
    bool his = false;
    for (size_t n = 0; n < b.battalions.size(); ++n) if (b.battalions[n].side == g.player && !b.battalions[n].companies.empty()) for (auto& t : b.battalions[n].plan) if (t.mission == sim::Mission::Attack && t.start >= b.tick) {
        const bool own = of(g, size_t(b.battalions[n].companies[0]), unit);
        if (best < 0 || (own && !his) || (own == his && t.start < start)) best = int(n), start = t.start, his = own;
    }
    return best;
}
// Where to look: at the company nearest to the enemy in the battalion that goes first; else at whoever of the division stands nearest to one we see, or to where he is reported.
Spot Ui::leadPlace(const app::Game& g, int& who) const {
    const sim::Battle& b = *g.now();
    int start = 0;
    const int first = nextAttack(g, lead_.meeting.unit, start);
    Spot to = spot(g, lead_.meeting.cell);
    if (const auto* k = sighted(lead_.meeting.foe); k && lead_.meeting.attacked) to = spot(g, k->cell);
    if (first >= 0) for (auto& t : b.battalions[size_t(first)].plan) if (t.mission == sim::Mission::Attack && t.start == start) to = {g.scene.x + t.x, g.scene.y + t.y};
    Spot best = to;
    double least = 1e18;
    for (const bool strict : {true, false}) {
        for (size_t i = 0; i < b.companies.size(); ++i) {
            const auto& c = b.companies[i];
            const auto kind = sim::types[c.type].branch;
            if (c.gone() || c.side != g.player || !of(g, i, lead_.meeting.unit) || kind == sim::Branch::Artillery || kind == sim::Branch::Train || c.men < 40) continue;
            if (strict && first >= 0 && c.battalion != first) continue;
            const Spot s = where(g, int(i));
            double d = std::hypot(s.x - to.x, s.y - to.y);
            if (first < 0) for (auto& e : b.companies) if (e.side != g.player && !e.gone() && e.seen >= 600) d = std::min(d, std::hypot(s.x - g.scene.x - e.x / 10.0, s.y - g.scene.y - e.y / 10.0));
            if (b.ground.coverAt(c.x / 10, c.y / 10) == sim::Wood) d += 800;        // under trees there is nothing to be seen of anybody
            if (c.fired) d -= 400;
            if (d < least) least = d, best = s, who = int(i);
        }
        if (least < 1e17) break;
    }
    return best;
}
bool Ui::leadYes(app::View& v, app::Game& g) {
    if (lead_.stage != Leading::Asked) return false;
    const Unit& u = g.war->units[size_t(lead_.meeting.unit)];
    if (backDist_ <= 0) back_ = {v.camera.x, v.camera.y}, backDist_ = v.camera.dist;       // Z brings him back from anywhere
    lead_.stage = Leading::Called, lead_.hands = g.look.hands, lead_.sent = g.look.sent, lead_.since = time_, lead_.men = u.men, lead_.tanks = u.tanks + u.broken, lead_.table = table(g), leadGap_ = kAfterYes;
    if (const auto* f = battle(g, lead_.meeting.unit)) g.focus = picked_ = f->key, pickedAt_ = spot(g, f->cell);
    else g.takeOver = lead_.meeting.unit;                       // by the theatre's rules there is a battle where he asks for one
    lead_.flight.go({v.camera.x, v.camera.y}, v.camera.dist, spot(g, u.cell), 26000, time_);
    g.paused = false, g.pace.run = kSlow, sound::play(sound::Cue::Slide), g.report("lead: yes");
    return true;
}
// Of his own accord, by the mark of a fight on the map: the same way down.
bool Ui::leadTo(app::Game& g, int unit, int foe, int cell, bool attacked) {
    if (!view_ || lead_.stage == Leading::Called || lead_.stage == Leading::Coming || g.war->units[size_t(unit)].gone_()) return false;
    lead_ = {}, lead_.stage = Leading::Asked, lead_.since = time_, lead_.meeting = {unit, foe, cell, 0, false, attacked};
    lead_.who = whole(g.war->units[size_t(unit)].name), lead_.place = at(g.war->place(cell)), leadHour_ = g.war->hour, leadRan_ = clockRan_;
    return leadYes(*view_, g);
}
void Ui::leadNo(app::Game& g) {
    lead_.stage = Leading::Quiet, leadGap_ = kAfterNo, leadWait_ = kRefused, g.pace.release();
    g.report("lead: no");
}

// Once a frame, after everybody else has said where to look.
void Ui::leadWatch(app::View& v, app::Game& g) {
    const Campaign& c = *g.war;
    if (leadWar_ != g.wars) leadWar_ = g.wars, lead_ = {}, leadHour_ = c.hour - kGap / 2, leadGap_ = kGap, leadRan_ = -1e9, leadWas_.clear(), leadSeen_ = -1;
    Leading& l = lead_;
    if (leadSeen_ != c.hour) {
        auto all = foresee(c, g.nation, seen_, leadWas_);
        std::erase_if(all, [&](const Meeting& m) { const auto* f = battle(g, m.unit); return f && f->hour < c.hour - 1; });       // where every fight is a battle: one that has gone on for long is nothing new
        if (!c.companies) dropIdle(all, c, g.nation);
        std::erase_if(all, [&](const Meeting& m) { return c.units[size_t(m.unit)].cohesion < 680 || c.units[size_t(m.foe)].cohesion < 600; });        // all but decided: over before he is there, with hardly a shot
        leadWas_.clear(), leadSeen_ = c.hour;
        for (auto& u : c.units) leadWas_.push_back(u.assault);
        const bool free = l.stage == Leading::Quiet && leadOn_ && !teaching(g) && c.war(g.nation) && !g.paused && !fronts() && !modal() && !g.sheet && (c.companies ? aloft_ : !g.now());        // not away from a battle he is at
        const bool soon = clockRan_ - leadRan_ < (!all.empty() && all[0].his ? kOften / 2 : leadWait_) && c.hour < leadHour_ + 10 * 24;
        if (const Meeting* m = free && !soon ? worthACall(all, c.hour, leadHour_, all.empty() || !all[0].his ? leadGap_ : std::min(leadGap_, kGap / 2)) : nullptr) {
            const std::string who = whole(c.units[size_t(m->unit)].name), place = at(c.place(m->cell)), foe = foes(sighted(m->foe));
            l = {}, l.stage = Leading::Asked, l.meeting = *m, l.since = time_, leadHour_ = c.hour, leadRan_ = clockRan_, leadWait_ = kOften;
            l.place = place, l.who = who;
            l.say = m->attacked ? who + " expects an attack " + place + " at any time, by " + foe + "." : who + " attacks " + foe + " " + place + " in about two hours.";
            l.below = m->his ? "It is where you have sent that army." : "Its staff can handle it, or you can see for yourself.";
            if (onFrom_ >= 0) stopRun(g, "a battle to see");
            if (run_.on) endDays(g, "", -1, true);              // or it would be gone in a blink, and count as a no
            wire_.clear();                                      // one slip at a time; what comes later lies above it and stays
            g.pace.hold(60, 20), sound::play(sound::Cue::Telephone), g.report("lead? " + l.say);
        }
    }
    // He has come by himself, by the button on a division's paper or out of a saved war: he hears the end of it all the same. Mokra has its own page.
    if (l.stage == Leading::Quiet && !c.companies && !aloft_ && g.now() && g.place != "Mokra" && leadTable_ != table(g) && !g.stands.empty()) {
        leadTable_ = table(g);
        for (size_t i = 0; l.stage == Leading::Quiet && i < g.stands[0].ids.size() && i < g.now()->companies.size(); ++i) if (const int id = g.stands[0].ids[i]; id >= 0 && own(g, int(i))) {
            const int unit = id / app::Stand::kIds;
            if (size_t(unit) >= c.units.size()) continue;
            const Unit& u = c.units[size_t(unit)];
            l = {}, l.stage = Leading::There, l.free = true, l.meeting = {unit, -1, u.assault >= 0 ? u.assault : u.cell, 0, false, u.assault < 0};        // by the theatre's rules no list of fights names the square
            l.who = whole(u.name), l.place = at(g.place), l.table = table(g), l.men = u.men, l.tanks = u.tanks + u.broken, l.from = g.minutes(), l.since = time_, l.hands = g.look.hands, l.sent = g.look.sent;
        }
    }
    if (l.stage == Leading::Quiet) return;
    const int unit = l.meeting.unit;
    if (l.stage == Leading::Over && l.open) if (const auto* f = battle(g, unit); c.companies ? !f || f->key != l.table : !g.now() || table(g) != l.table) l.stage = Leading::There, l.open = false;      // over in earnest meanwhile
    if (l.stage == Leading::Asked && ((c.hour > leadHour_ + 2 && time_ - l.since > 15) || c.units[size_t(unit)].gone_())) { leadNo(g); return; }
    // The flight. The wheel or the keys end it: main.cpp takes the wish away then. So does whatever sends him elsewhere by hand: Z, a line of the diary.
    if (l.stage != Leading::Asked && l.stage != Leading::Over && (g.look.sent != l.sent || (l.stage == Leading::There && l.flown && g.look.wanted && std::hypot(g.look.x - l.eye.x, g.look.y - l.eye.y) > 1))) {      // a battle that opens moves the map as well: on the way only what he did himself counts
        l.sent = g.look.sent;
        l.free = true, l.flight.on = l.flown = false;
        if (l.stage != Leading::There) {                        // on the way he has thought better of it
            if (g.takeOver == unit) g.takeOver = -1;
            g.pace.run = 0, l.stage = Leading::Quiet, g.report("lead: turned back");
            return;
        }
    }
    if (l.stage != Leading::Asked && l.stage != Leading::Over && !l.free && g.look.hands != l.hands) l.free = true, l.flight.on = l.flown = false;      // the wheel or the keys: the map is his
    if (l.flight.on) {
        if (l.flown && !g.look.wanted && (std::fabs(std::log(v.camera.dist / l.high)) > 0.6 || std::hypot(v.camera.x - l.eye.x, v.camera.y - l.eye.y) > 0.6 * v.camera.dist)) l.flight.on = l.flown = false, l.free = true;
        else {
            l.flight.where(time_, l.eye, l.high), l.flown = true;
            g.lookAt(l.eye.x, l.eye.y, l.high);
            if (time_ > l.flight.begun + l.flight.lasts) l.flight.on = l.flown = false;
        }
    } else if (l.tour && l.stage == Leading::There) leadTour(v, g);
    else if (!l.free && l.company >= 0 && (l.stage == Leading::Coming || (l.stage == Leading::There && time_ - l.since < kFollow)) && g.now() && table(g) == l.table && size_t(l.company) < g.now()->companies.size() && !g.now()->companies[size_t(l.company)].gone()) {
        // Then it goes with the company, until he takes it.
        if (l.flown && !g.look.wanted && std::hypot(v.camera.x - l.eye.x, v.camera.y - l.eye.y) > 0.5 * v.camera.dist) l.free = true;
        else l.eye = where(g, l.company), l.flown = true, pickedAt_ = l.eye, g.lookAt(l.eye.x, l.eye.y, l.stage == Leading::Coming ? kAbove : kLand);
    }
    if (l.stage == Leading::Called || l.stage == Leading::Coming || (l.stage == Leading::There && time_ - l.since < 1)) briefing_ = false;      // the battle's paper would lie over what he has come to see
    if (l.stage == Leading::Called) {
        const bool here = g.now() && table(g) >= 0 && table(g) != l.table && std::any_of(g.stands[0].ids.begin(), g.stands[0].ids.end(), [&](int id) { return id >= 0 && id / app::Stand::kIds == unit; });
        if (here || (g.now() && table(g) == l.table && battle(g, unit) && battle(g, unit)->key == l.table)) {
            l.stage = Leading::Coming, l.table = table(g), l.from = g.minutes(), l.since = time_, landing_ = -1;
            pickedAt_ = leadPlace(g, l.company);
            if (!l.free) l.flight.go({v.camera.x, v.camera.y}, v.camera.dist, pickedAt_, kAbove, time_);
            g.pace.run = kRun, g.report("lead: there");
        } else if (time_ - l.since > 8 && g.takeOver < 0 && !g.loading) {
            g.pace.run = 0, l.stage = Leading::Over, l.since = time_, l.say = "There was nobody " + l.place + ": the report was out of date, and " + l.who + " moves on.", l.below.clear(), leadGap_ = kGap;
            g.report("lead: nobody there");
        }
        return;
    }
    if (l.stage == Leading::Coming || l.stage == Leading::There) {
        const bool lies = g.now() && table(g) == l.table;
        const auto* f = battle(g, unit);
        if (c.companies ? !f || f->key != l.table : !lies) {    // it is over, or over for this division
            const Unit& u = c.units[size_t(unit)];
            const int men = std::max(0, l.men - u.men), tanks = std::max(0, l.tanks - u.tanks - u.broken);
            const bool ours = c.friends(g.nation, c.owner[size_t(l.meeting.cell)]) && !(l.meeting.attacked && !l.handed && u.cell != l.meeting.cell);        // who has left the place he held has lost it, though the map says so an hour later only
            if (l.handed) l.say = l.who + " fights on " + l.place + " under its own staff.";
            else if (u.gone_()) l.say = l.who + " no longer exists: it was destroyed " + l.place + ".";
            // The same words as the diary's, which has seen them before they left the field.
            bool we = false, they = false;
            for (size_t k = c.events.size(); k-- > 0 && c.hour - c.events[k].hour <= 2;) if (const auto& e = c.events[k]; e.what == Event::Fought && e.nation == g.nation && e.cell == l.meeting.cell) { we = e.text.find(battlefield::kWeStand) != std::string::npos, they = e.text.find(battlefield::kTheyStand) != std::string::npos; break; }
            if (!l.handed && !u.gone_()) l.say = "The battle " + l.place + " is over for " + l.who + ". " + (we ? "We are on the objective, but the enemy has not given it up." : they ? "The enemy is in our position, but we have not given it up." : ours ? "The position is ours." : l.meeting.attacked ? "The position is lost." : "The position is still in enemy hands.");
            sim::Decided d;
            if (l.fought) d = sim::decided(*l.fought, g.player, ours ? !they : we);
            if (l.handed && d.ours + d.theirs < 50) d = {};         // he left before anything had happened
            l.below = u.gone_() ? "" : men < 10 && !tanks ? "Losses were very light." : "It has lost " + thousands(men) + " of " + thousands(l.men) + " men" + (tanks ? " and " + std::to_string(tanks) + (tanks == 1 ? " tank" : " tanks") : "") + ".";
            if (!ours && !we && !l.handed && !l.meeting.attacked && !u.gone_() && d.metres >= 700) { char far[16]; std::snprintf(far, sizeof far, "%.1f", d.metres / 1000.0); l.say += " Our leading troops got within " + std::string(far) + " km of it."; }
            if (d.theirs >= 10 && !u.gone_()) l.below += " The enemy lost about " + thousands(d.theirs < 100 ? d.theirs / 10 * 10 : d.theirs / 50 * 50) + (d.theirTanks ? " and " + std::to_string(d.theirTanks) + (d.theirTanks == 1 ? " tank." : " tanks.") : ".");
            if (l.prisoners >= 10) l.below += " We took " + thousands(l.prisoners) + " prisoners.";
            if (l.fought && !l.thrown.empty() && !u.gone_()) { int still = 0; const std::string word = blow(*l.fought, l.thrown, l.threwAt, still); l.below += (l.below.empty() ? "" : " ") + word; }
            else if (!d.say.empty()) l.below += (l.below.empty() ? "" : " ") + d.say;
            l.fought.reset();
            if (l.stage == Leading::Coming) g.pace.run = 0;
            l.stage = Leading::Over, l.since = time_, l.flight.on = false, sound::play(sound::Cue::Typewriter), g.report("lead: over. " + l.say + " " + l.below);
            return;
        }
        if (!lies) return;                                      // he looks at another one
        l.fought = g.laid();
        const sim::Battle& b = *g.before();
        int taken = 0;
        bool touch = false;
        auto close = [](const sim::Company& q) { const auto k = sim::types[q.type].branch; return !q.gone() && k != sim::Branch::Artillery && k != sim::Branch::AntiAir && k != sim::Branch::Train; };        // the guns begin long before
        for (size_t i = 0; i < b.companies.size(); ++i) if (const auto& q = b.companies[i]; q.side != g.player) taken += q.captured; else touch |= close(q) && of(g, i, unit) && (q.fired || q.suppression > 250 || q.state == sim::State::Routed);
        l.prisoners = std::max(l.prisoners, taken);
        if (l.stage == Leading::There) {                        // has anything been settled: their line given up, the place taken or lost, the day over?
            if (b.tick == l.asked || time_ - l.since < 14) return;
            l.asked = b.tick;
            // What came of the blow he ordered: when the last of them has taken its place or been thrown back.
            if (!l.thrown.empty()) {
                int still = 0;
                const std::string word = blow(b, l.thrown, l.threwAt, still);
                if (still && b.tick < l.threwAt + 240) return;
                int men[2] = {};
                for (auto& q : b.companies) men[q.side != g.player] += q.start - q.men;
                const int ours = std::max(0, men[0] - l.lost[0]), theirs = std::max(0, men[1] - l.lost[1]);
                l.say = word, l.below = "Since then we have lost " + (ours < 10 ? "almost nobody" : thousands(ours) + " men") + ", and the enemy " + (theirs < 10 ? "almost nobody." : "about " + thousands(theirs < 100 ? theirs / 10 * 10 : theirs / 50 * 50) + ".");
                l.thrown.clear(), l.stage = Leading::Over, l.open = true, l.offer = false, l.since = time_;
                if (onFrom_ >= 0) stopRun(g, "the blow is over");
                g.pace.hold(60, 20), sound::play(sound::Cue::Typewriter), g.report("lead: the blow. " + l.say + " " + l.below);
                return;
            }
            // The staff of the division he was called to: it is about its place and nobody else's.
            l.hq = -1;
            for (size_t h = 0; h < b.headquarters.size() && l.hq < 0; ++h) if (const auto& q = b.headquarters[h]; q.side == g.player) for (int n : q.battalions) if (!b.battalions[size_t(n)].companies.empty() && of(g, size_t(b.battalions[size_t(n)].companies[0]), unit)) { l.hq = int(h); break; }
            if (l.hq < 0) return;
            const auto d = sim::standing(b, g.player, int(l.from), l.hq);
            using D = sim::Decided;
            const bool lost = (l.told & (D::Place | D::Stand)) && !(d.turns & (D::Place | D::Stand)) && !(l.told & 32);       // told that somebody has it, and now nobody has: said once
            const int now = d.turns & ~l.told, what = now & D::Place ? D::Place : now & D::Stand && !(l.told & D::Place) ? D::Stand : lost ? 32 : now & D::Line ? D::Line : now & D::Dusk;
            if (!what || d.ours + d.theirs < 20) {
                // The first attack is over and most stand behind: do all go in at once? Of a division that holds: he is at the door, and there is a reserve.
                if (!b.headquarters[size_t(l.hq)].automatic || l.threw >= 3 || b.tick - l.threwAt < 150 || (d.turns & sim::Decided::Place && d.placeOurs)) return;
                const auto& h = b.headquarters[size_t(l.hq)];
                const bool attacks = h.mission == sim::Mission::Attack;
                bool been = !attacks || b.tick > l.from + 100;
                for (int n : h.battalions) been |= b.battalions[size_t(n)].taken > l.from || b.battalions[size_t(n)].stopped > l.from;
                if (!been) return;
                const auto o = b.everybody(l.hq, 0, l.aim[0]);
                std::vector<int> asked;                         // battalions: each has an attack, and of a division that holds the way back as well
                for (auto& [n, t] : o.tasks) if (std::find(asked.begin(), asked.end(), n) == asked.end()) asked.push_back(n);
                const int many = int(asked.size());
                if (many < (attacks ? 3 : 1)) return;
                static const char* const word[] = {"No", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine", "Ten", "Eleven", "Twelve"};
                const std::string few = many <= 12 ? word[many] : std::to_string(many);
                // Where: the places by name, and how many are known to be there.
                for (int k : {0, 1}) {
                    l.where[k].clear();
                    const auto to = k ? b.everybody(l.hq, 1, l.aim[1]) : o;
                    if (to.tasks.empty()) continue;
                    const double gx = l.aim[k][0], gy = l.aim[k][1];
                    int there = 0;
                    for (auto& e : b.companies) there += e.side != g.player && !e.gone() && e.knownTick >= 0 && b.tick - e.knownTick < 120 && std::hypot(e.knownX / 10.0 - gx, e.knownY / 10.0 - gy) < 900;
                    l.where[k] = words_.near(g, int32_t(gx), int32_t(gy)) + ": " + (there ? std::to_string(there) + (there == 1 ? " company" : " companies") : "no known enemy");
                }
                const bool two = !l.where[1].empty();
                bool fresh = true;                              // only if it is true of every one of them
                l.asks.clear();
                for (int n : asked) {
                    const auto& m = b.battalions[size_t(n)];
                    l.asks.push_back(n), fresh &= m.taken < 0 && m.stopped < 0;
                    for (int i : m.companies) fresh &= !b.companies[size_t(i)].held;
                }
                for (auto& e : b.events) if (e.battalion >= 0 && e.company < 0 && std::find(l.asks.begin(), l.asks.end(), e.battalion) != l.asks.end()) fresh &= e.text != sim::Battle::kByHand && !e.text.ends_with(" attacks");
                l.say = attacks ? few + " battalions of " + l.who + (fresh ? " have not been in action yet. " : " are ready to attack. ") + (two ? "Send them all in at once, and where?" : "Send them all in at once?") : "The enemy is about to break in. " + few + (many == 1 ? " battalion stands" : " battalions stand") + " in reserve. Send " + (many == 1 ? "it" : "them") + " to throw the enemy back?";
                l.below = (o.fires.empty() ? "They attack at about " : "The artillery fires first, and they attack at about ") + clock(o.start) + (attacks && b.keen ? ". Nothing is left in reserve then, and so many men in one place draw all the enemy's fire." : ". Nothing is left in reserve then.");
                ++l.threw, l.threwAt = b.tick, l.stage = Leading::Over, l.open = l.offer = true, l.since = time_;
                if (onFrom_ >= 0) stopRun(g, "a decision");
                g.pace.hold(60, 20), sound::play(sound::Cue::Telephone), g.report("lead: all in? " + l.say + " " + l.below);
                return;
            }
            l.told |= what | (what == D::Place ? D::Line | D::Stand : 0);
            const bool attacks = b.headquarters[size_t(l.hq)].mission == sim::Mission::Attack;
            // The map goes by the same rule, sim::won(). Who only stands there is not said to have it.
            const std::string on = attacks ? "We are on the objective, but the enemy there is still too strong to give it up." : "The enemy is in our position, but we have not given it up.";
            char far[32];
            std::snprintf(far, sizeof far, "%.1f", d.metres / 1000.0);
            if (what == D::Place) l.say = !attacks ? "The enemy has taken the position." : d.his ? l.who + " has taken its objective." : "The objective is taken.";
            else if (what == D::Stand) l.say = on;
            else if (what == 32) l.say = attacks ? "We no longer hold the objective." : "The enemy no longer holds the position.";
            else if (what == D::Line) l.say = (!d.lineTheirs ? "We gave up our line at " : d.foes > 1 ? "One of the enemy's divisions gave up its line at " : "The enemy gave up its line at ") + clock(d.lineAt) + ".";
            else l.say = "The day is over. " + (d.stands ? on : attacks ? d.placeOurs ? "The objective is taken." : d.metres >= 700 ? "The objective is still in enemy hands, " + std::string(far) + " km ahead of our leading troops." : "Neither side holds the objective." : d.placeOurs ? "The position is ours." : "The enemy holds the position.");
            l.below = "So far we have lost " + (d.ours < 10 ? "almost nobody" : thousands(d.ours) + " men") + ", and the enemy " + (d.theirs < 10 ? "almost nobody" : "about " + thousands(d.theirs < 100 ? d.theirs / 10 * 10 : d.theirs / 50 * 50)) + "." + (d.say.empty() ? "" : " " + d.say);
            l.stage = Leading::Over, l.open = true, l.offer = false, l.since = time_;
            if (int one = -1; !l.free) if (const Spot at_ = leadPlace(g, one); one >= 0) l.company = one, l.flight.go({v.camera.x, v.camera.y}, v.camera.dist, at_, kLand, time_), pickedAt_ = at_;        // the fight has moved on: he sees where it is now
            if (onFrom_ >= 0) stopRun(g, "something is decided");
            g.pace.hold(60, 20), sound::play(sound::Cue::Typewriter), g.report("lead: so far. " + l.say + " " + l.below);
            return;
        }
        // On to ten minutes before the first of ours go; not into a fight that has begun; and not for ever, if nobody goes.
        int start = -1;
        const int first = nextAttack(g, unit, start);
        for (size_t i = 0; i < b.companies.size() && !touch; ++i) if (const auto& e = b.companies[i]; e.side != g.player && close(e) && e.seen >= 600)
            for (size_t k = 0; k < b.companies.size() && !touch; ++k) if (const auto& q = b.companies[k]; q.side == g.player && close(q) && of(g, k, unit)) touch = std::hypot(e.x - q.x, e.y - q.y) < 12000;
        const bool his = g.pace.run <= 0;                       // he has set the clock himself meanwhile
        if (!his && !touch && g.minutes() < l.from + 300 && (first < 0 || g.minutes() < start - 10)) { g.pace.run = kRun; return; }
        if (l.flight.on) { if (!his) g.pace.run = kSlow; return; }              // from up there the map's own pace would be hours
        g.pace.run = 0;
        l.stage = Leading::There, l.since = time_;
        if (const Spot at_ = leadPlace(g, l.company); !l.free) leadShow(v, g, at_), pickedAt_ = at_;
        l.say = first >= 0 && start - g.minutes() < 60 ? "First to attack: " + Words::bare(g, g.now()->battalions[size_t(first)]) + ", at " + clock(start) + "." : touch ? "They are in contact with the enemy." : "Nothing has started yet.";
        l.below = first >= 0 ? "The staff leads the battle, and any unit you select obeys you. N runs the clock on to the attack, Z returns to the map." : "The staff leads the battle, and any unit you select obeys you. Z returns to the map.";
        g.report("lead: " + l.say);
    }
}

// What he sees first when he has come: the ground between the two from high up, then his own men, then the enemy as far as anybody has seen him, and back to his men. The wheel or a key, and the map is his.
void Ui::leadShow(app::View& v, app::Game& g, Spot ours) {
    Leading& l = lead_;
    l.tour = 0, l.foe.clear();
    const sim::Battle& b = *g.before();
    double best = 6000;
    for (const auto& e : b.companies) if (e.side != g.player && !e.gone() && e.seen >= 300) {
        const Spot at_{g.scene.x + e.x / 10.0, g.scene.y + e.y / 10.0};
        if (const double d = std::hypot(at_.x - ours.x, at_.y - ours.y); d < best) best = d, l.him = at_, l.foe = e.seen >= 600 ? sim::types[e.type].name : "nobody can tell yet who they are";
    }
    if (!moves_ || l.company < 0) { l.flight.go({v.camera.x, v.camera.y}, v.camera.dist, ours, kLand, time_); return; }
    const Spot middle = l.foe.empty() ? ours : Spot{(ours.x + l.him.x) / 2, (ours.y + l.him.y) / 2};
    l.flight.go({v.camera.x, v.camera.y}, v.camera.dist, middle, std::clamp(1.35 * (l.foe.empty() ? 900.0 : best), 1100.0, 2600.0), time_);
    l.tour = 1, l.next = time_ + l.flight.lasts + 3.5;
}
void Ui::leadTour(app::View& v, app::Game& g) {
    Leading& l = lead_;
    const sim::Battle& b = *g.now();
    if (l.free || l.company < 0 || size_t(l.company) >= b.companies.size() || table(g) != l.table) { l.tour = 0; return; }
    const Spot ours = where(g, l.company), from{v.camera.x, v.camera.y};
    auto to = [&](int step, Spot at_, double high, double stays) { l.flight.go(from, v.camera.dist, at_, high, time_), l.tour = step, l.next = time_ + l.flight.lasts + stays; };
    if (time_ < l.next) {                                       // with his men, as they go
        if (l.tour == 2) l.eye = ours, l.flown = true, pickedAt_ = ours, g.lookAt(ours.x, ours.y, l.high);
        return;
    }
    const sim::Company& c = b.companies[size_t(l.company)];
    if (l.tour == 1) {
        to(2, ours, 150, 7);
        l.say = Words::bare(g, c) + (c.vehiclesRunning() ? ": " + std::to_string(c.vehiclesRunning()) + (c.vehiclesRunning() == 1 ? " vehicle" : " vehicles") : ": " + std::to_string(c.men) + " men") + ".";
    } else if (l.tour == 2 && !l.foe.empty()) {
        to(3, l.him, 280, 5);
        const double far = std::hypot(l.him.x - ours.x, l.him.y - ours.y);
        l.say = "The enemy, " + std::string(far < 950 ? say("%d m", std::max(1, int(std::lround(far / 100))) * 100) : say("%.1f km", far / 1000)) + " ahead: " + l.foe + ".";
    } else to(0, ours, kLand, 0), l.since = time_ - 10;
}

// The slip under the clock, in the place of the calls.
void Ui::leadSlip(Paint& p, app::Game& g) {
    if (!g.war || !begun_) return;
    leadWatch(p.v, g);
    Leading& l = lead_;
    const bool asks = l.stage == Leading::Asked, over_ = l.stage == Leading::Over, there = l.stage == Leading::There && (time_ - l.since < 14 || l.tour);
    // While the battle goes on a slip lies there for half an hour of it, and a question no longer than it can be answered: then it lapses, and what comes next is not kept waiting.
    if (over_ && l.open && g.now() && time_ - l.since > 12 && g.now()->tick > l.asked + 30) {
        if (l.offer) note(g.now()->tick, "No answer about the reserve: the staff carries on with its own plan.", 0, {}), g.report("lapsed: the reserve");
        l.stage = Leading::There, l.open = l.offer = false, l.since = time_ - 14;
        return;
    }
    auto stay = [this] { lead_.stage = lead_.open ? Leading::There : Leading::Quiet, lead_.open = false, lead_.since = time_ - 14; };
    if (l.say.empty() || !(asks || there || (over_ && time_ - l.since < 60)) || modal()) { if (over_ && time_ - l.since >= 60) stay(); return; }
    const float s = p.s, room = std::max(300 * s, p.v.w - 2 * (army_.x1 + 60 * s) - 44 * s);
    const auto head = p.wrap(l.say, 14, room), under = l.below.empty() ? std::vector<std::string>{} : p.wrap(l.below, 13, room);
    float w = asks ? 400 * s : over_ ? 330 * s : 0;
    for (auto& q : head) w = std::max(w, p.t.width(q, {14 * s, 0, 0, 0, Text::Typewriter}));
    for (auto& q : under) w = std::max(w, p.t.width(q, {13 * s, 0, 0, 0.012f, Text::Sign}));
    if (l.open && l.offer) { float all = (l.asks.size() >= 4 ? 242 : 138) * s; for (auto& q : l.where) if (!q.empty()) all += p.t.width(q, {13 * s, 0, 0, 0.012f, Text::Sign}) + 36 * s; w = std::max(w, all); }
    w += 34 * s;
    const float x = std::floor(p.v.w / 2 - w / 2), top = (wire_.empty() ? 50 : 118) * s + under_;
    const Rect r{x, top, x + w, top + (18 + 17 * float(head.size() + under.size()) + (there ? 0 : 36)) * s};
    const Laid laid = lay(p, 31);
    p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 10 * s, s, 31);
    p.t.box(r.x0, r.y0, r.x0 + 4 * s, r.y1, kBlue);
    hots_.push_back({r, {}, {}, "lead"});
    float y = top + 18 * s;
    for (auto& q : head) p.type(x + 16 * s, y, q, 14), y += 17 * s;
    for (auto& q : under) p.sign(x + 16 * s, y, q, 13, kBlue), y += 17 * s;
    if (there) return;
    y -= 4 * s;
    auto at_ = [&](float from, float wide) { return Rect{x + (16 + from) * s, y, x + (16 + from + wide) * s, y + 24 * s}; };
    if (asks) {
        button(p, at_(0, 124), "Take me there", 0, true, [this, &g] { leadYes(*view_, g); }, kBlue, "lead:yes");
        button(p, at_(132, 124), "Leave it to them", 0, false, [this, &g] { sound::play(sound::Cue::Slide), leadNo(g); }, kInk, "lead:no");
        button(p, at_(272, 108), "Stop asking", 0, false, [this, &g] { leadOn_ = false, leadNo(g), writeSettings(g); }, kFaint, "lead:never");
    } else if (l.open && l.offer) {
        float from = 0;
        for (int k : {0, 1}) if (!l.where[k].empty()) {
            const float wide = (p.t.width(l.where[k], {13 * s, 0, 0, 0.012f, Text::Sign}) + 28 * s) / s;
            button(p, at_(from, wide), l.where[k].c_str(), 0, !k, [this, &g, stay, k] {
                Leading& q = lead_;
                watching_.tick = -1, q.thrown = g.throwIn(q.hq, q.aim[k][0], q.aim[k][1], q.asks);        // that place and these battalions, however long he has thought
                if (q.thrown.empty()) {
                    q.say = "None of them can get there any more.", q.below = "The staff carries on as before.", q.offer = false, q.since = time_, --q.threw, q.threwAt -= 120;
                    sound::play(sound::Cue::Slide), g.report("lead: nobody can go");
                    return;
                }
                q.threwAt = g.now()->tick, q.lost[0] = q.lost[1] = 0;
                for (auto& c : g.now()->companies) q.lost[c.side != g.player] += c.start - c.men;
                sound::play(sound::Cue::Slide), stay();
            }, kBlue, k ? "lead:allin2" : "lead:allin");
            from += wide + 8;
        }
        // The nearer half goes, and the rest stays in his own hand: whoever comes at them, or lies stopped before them, finds somebody there, and he is asked.
        if (l.asks.size() >= 4) {
            button(p, at_(from, 96), "Send half", 0, false, [this, &g, stay] {
                Leading& q = lead_;
                const sim::Battle& b = *g.now();
                std::vector<int> go, rest;                      // of those who can still go
                for (auto& [n, t] : b.everybodyAt(q.hq, q.aim[0][0], q.aim[0][1], q.asks).tasks) if (std::find(go.begin(), go.end(), n) == go.end()) go.push_back(n);
                auto away = [&](int n) { const auto& c = b.companies[size_t(b.battalions[size_t(n)].companies[0])]; return std::hypot(c.x / 10.0 - q.aim[0][0], c.y / 10.0 - q.aim[0][1]); };
                std::stable_sort(go.begin(), go.end(), [&](int x, int y) { return away(x) < away(y); });
                rest.assign(go.begin() + long((go.size() + 1) / 2), go.end()), go.resize((go.size() + 1) / 2);
                q.thrown = go.empty() ? go : g.throwIn(q.hq, q.aim[0][0], q.aim[0][1], go);
                if (q.thrown.empty()) {
                    q.say = "None of them can get there any more.", q.below = "The staff carries on as before.", q.offer = false, q.since = time_, --q.threw, q.threwAt -= 120;
                    sound::play(sound::Cue::Slide), g.report("lead: nobody can go");
                    return;
                }
                if (sim::Battle* t = tell(g)) t->keep(q.hq, rest);
                q.threwAt = b.tick, q.lost[0] = q.lost[1] = 0;
                for (auto& c : b.companies) q.lost[c.side != g.player] += c.start - c.men;
                sound::play(sound::Cue::Slide), g.report("half in, half kept"), stay();
            }, kBlue, "lead:half");
            from += 104;
        }
        button(p, at_(from, 130), "Let the staff decide", 0, false, stay, kInk, "lead:staff");
    } else {
        // While it goes on, going back gives it to its staff; else it would be fought by nobody.
        if (backDist_ > 0) button(p, at_(0, 164), l.open ? "Leave it to them now" : "Back to where I was", 0, !l.open, [this, &g] { if (lead_.open && !g.war->companies) g.handOver = true; lead_.stage = Leading::Quiet, lead_.open = false, goBack(g); }, kBlue, "lead:back");
        button(p, at_(backDist_ > 0 ? 172 : 0, 90), l.open ? "Stay here" : "Close", 0, l.open, stay, kInk, "lead:good");
    }
}
}  // namespace ui
