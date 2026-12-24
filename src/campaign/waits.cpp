// The player's armies wait for him (docs/orders.md, "His armies wait"). An army of his country without a word of his holds what it has: it defends itself, closes small
// gaps in its line and begins nothing. When it has something to ask, it asks once: Hq::wants and Hq::said, with an event. What he may answer: go by your staff's plan
// (trust), one course of its staff (propose, approve), an order of his own (direct), or wait here (stay). Nothing in this file runs unless Campaign::waits is set.
#include "campaign.hpp"
#include "states/phrase.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace campaign {

namespace {
std::string count(int64_t n) { std::string s = std::to_string(n); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string days(int n) { static const char* w[] = {"no days", "a day", "two days", "three days", "four days", "five days", "six days"}; return n >= 0 && n < 7 ? w[n] : std::to_string(n) + " days"; }
std::string lower(std::string s) { if (!s.empty()) s[0] = char(std::tolower(static_cast<unsigned char>(s[0]))); return s; }
constexpr int kBetter = 15;                                     // points of its staff's reckoning by which another course has to be the better one before it asks. Ours
std::string losses(int n) { return n < 50 ? " Losses were very light." : " " + count(n < 1000 ? (n + 5) / 10 * 10 : (n + 50) / 100 * 100) + " men lost."; }
}  // namespace

void Campaign::setWaits(bool on) {
    if (on == waits) return;
    if (!on) give(pool(), -1);
    waits = on;
    for (Hq& q : hqs) if (q.nation == player) {
        if (q.leave == Hq::ByCourse) q.chosen = {};
        if (!on) lapse(int(&q - hqs.data()));                   // quiet.cpp: they are led by their staffs in quiet weeks too
        q.leave = Hq::Unsaid, q.asked = -1, begun(q, 0), q.since = -1, q.cost = 0, q.nearAt = -1;
        if (!q.held) q.until = std::min(q.until, hour);
        if (on && q.phase == Hq::Stands) come(int(&q - hqs.data()), Hq::HeldUp, stopped(int(&q - hqs.data()), Hq::End(q.ended)));         // that is still to be answered
    }
}
// Whose word a division under this staff goes by: its corps, where that has one of its own, else its army.
int Campaign::leads(int h) const {
    for (int k = h, n = 0; k >= 0 && n < 8 && hqs[size_t(k)].level < 2; k = hqs[size_t(k)].parent, ++n) if (apart(k)) return k;
    return ends(h);
}
int Campaign::ends(int h) const {
    int last = -1;
    for (int k = 0; h >= 0 && k < 8; h = hqs[size_t(h)].parent, ++k) { if (hqs[size_t(h)].level <= 2) last = h; if (hqs[size_t(h)].level == 2) break; }
    return last;
}
bool Campaign::idles(int h) const {
    if (!waits || h < 0) return false;
    const Hq& q = hqs[size_t(h)];
    return q.nation == player && q.level <= 2 && !q.runs && q.leave != Hq::ByStaff && q.leave != Hq::ByCourse;
}
bool Campaign::ordered(int h) const {
    if (!waits || h < 0) return false;
    const Hq& q = hqs[size_t(h)];
    return q.nation == player && !q.runs && q.leave == Hq::ByCourse && (q.chosen.plan == Hq::Drive || q.chosen.plan == Hq::Trap || q.chosen.plan == Hq::Broad);
}
bool Campaign::rests(int h) const {
    if (!waits || h < 0) return false;
    for (int k = h, n = 0; k >= 0 && n < 8 && hqs[size_t(k)].level < 2; k = hqs[size_t(k)].parent, ++n) if (apart(k)) return idles(k);
    return idles(ends(h));
}

bool Campaign::apart(int h) const {
    const Hq& q = hqs[size_t(h)];
    if (q.runs) return true;
    return waits && q.nation == player && q.level == 1 && q.since >= 0 && q.leave != Hq::ByStaff && q.orderIn < 0;
}

// Somebody it could meet: his land within some days' march of one of its divisions.
bool Campaign::faces(int h) const {
    const Ground& g = *ground;
    const uint8_t me = hqs[size_t(h)].nation;
    std::vector<int> seen;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.fresh < 0) {
        if (std::any_of(seen.begin(), seen.end(), [&](int c) { return g.apart(c, u.cell) <= 3; })) continue;
        seen.push_back(u.cell);
        for (int y = -10; y <= 10; ++y) for (int x = -10; x <= 10; ++x) {
            const int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            if (const int c = qy * g.w + qx; g.land[size_t(c)] && owner[size_t(c)] && against(me, owner[size_t(c)]) && !beyond(me, c)) return true;
        }
    }
    return false;
}

std::string Campaign::aim(const Hq& q, int cell) const {
    for (auto& k : hqs) if (&k == &q || (k.parent >= 0 && &hqs[size_t(k.parent)] == &q)) for (auto* legs : {&k.legs, &k.ownLegs}) for (auto& l : *legs) if (l.cell == cell && l.end < 0 && l.name.find("Vistula") == std::string::npos) return english(l.name);
    return place(cell);
}

void Campaign::come(int h, Hq::Wants why, std::string said) {
    Hq& q = hqs[size_t(h)];
    q.wants = why, q.asked = hour, q.said = std::move(said);
    say(Event::Asks, q.nation, q.cell, why == Hq::Begins ? 0 : 2, q.said, true).hq = h;
}
void Campaign::begun(Hq& q, int n) { q.since = hour, q.due = n > 0 ? hour + n * 24 : -1, q.cost = 0, q.near = 999, q.nearAt = hour, q.wants = Hq::Nothing, q.said.clear(); }

void Campaign::passed(int h) {
    const uint8_t me = hqs[size_t(h)].nation;
    if (war(me)) for (size_t k = 0; k < hqs.size(); ++k) if (Hq& q = hqs[k]; (int(k) == h || q.parent == h) && (q.stance == Stance::Attack || q.stance == Stance::Demonstrate)) while (size_t(q.leg) < q.legs.size() && !enemies(me, owner[size_t(q.legs[size_t(q.leg)].cell)])) ++q.leg;
}

void Campaign::goOn(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    Hq& q = hqs[size_t(h)];
    if (q.wants == Hq::Pressed) q.asked = hour + 72;            // he knows: not every second day
    else q.asked = std::max(q.asked, hour);
    q.wants = Hq::Nothing, q.said.clear();
    if (q.phase == Hq::Stands) resume(h); else if (q.ended) answer(h, After::Hold);        // its attack has stopped, or is where he sent it: strike.cpp
}
void Campaign::trust(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    for (size_t k = 0; k < hqs.size(); ++k) if (hqs[size_t(h)].level > 2 && hqs[k].parent == h) trust(int(k));
    Hq& q = hqs[size_t(h)];
    if (q.held) releaseHq(h);
    lapse(h);                                                   // what its men do in quiet weeks is its staff's to say as well: quiet.cpp
    underWay(h);
    quit(h), q.prepared = false;                                // what he says last counts, also against an attack prepared in peace
    q.leave = Hq::ByStaff, q.asked = std::max(q.asked, hour), q.chosen = {}, q.until = hour, q.plan = Hq::None, begun(q, 0), passed(h);
    if (q.level == 1) if (const int a = ends(h); a >= 0 && a != h) hqs[size_t(a)].until = std::min(hqs[size_t(a)].until, hour);        // a corps: its army has it again
    astray();
}
void Campaign::stay(int h) {
    if (h < 0 || size_t(h) >= hqs.size()) return;
    underWay(h);
    Hq& q = hqs[size_t(h)];
    if (q.held) {                                               // what it does in quiet weeks stays as he has said it
        const Hq was = q;
        releaseHq(h), q.duty = was.duty, q.ordered = was.ordered, q.wish = was.wish, q.wished = was.wished, q.dutySince = was.dutySince, q.word = was.word, q.week = was.week;
    }
    quit(h), q.prepared = false;
    q.leave = Hq::Stays, q.asked = std::max(q.asked, hour), q.chosen = {}, q.until = hour, q.plan = Hq::None, begun(q, 0);
    astray();
}

// Without a word of his.
void Campaign::await(int h) {
    Hq& q = hqs[size_t(h)];
    const Ground& g = *ground;
    const uint8_t me = q.nation;
    std::vector<int> mine;
    for (int i : under_[size_t(h)]) if (Unit& u = units[size_t(i)]; u.inField() && u.state != State::Mobilising && u.train == Rail::None && !u.held && hour >= u.detached && (u.cut < 24 || u.told || law[size_t(u.cell)] != me) && (u.hq == h || u.hq < 0 || !apart(u.hq))) mine.push_back(i);
    if (q.plan != Hq::Line) q.plan = Hq::Line, q.objective = -1, q.hold = hour;
    for (Hq& k : hqs) if (k.parent == h && !apart(int(&k - hqs.data()))) k.plan = Hq::Line, k.objective = -1;
    for (int i : mine) {
        Unit& u = units[size_t(i)];
        if (u.nextTarget >= 0 && u.nextMission == Mission::Attack && !u.nextTold) u.nextTarget = -1;       // an order of its staff that was still on the wire
        if ((u.mission == Mission::Attack || u.mission == Mission::Stand || u.mission == Mission::Reserve) && u.nextTarget < 0) send(u, Mission::Hold, u.cell, hour < nations[me].warSince + 8 ? 0 : 1);
    }
    if (q.asked < 0 && q.orderIn < 0 && !mine.empty() && faces(h) && !propose({h}).empty()) come(h, Hq::Begins, q.name + " is waiting for your orders.");
    defend(h);
    if (mine.empty()) return;
    // Small gaps: a square of ours beside the enemy with nobody within reach of it. Whoever has no enemy before him, and is near, goes and stands there.
    int sent = 0;
    for (int i : mine) if (Unit& u = units[size_t(i)]; sent < 2 && u.state == State::Ready && u.nextTarget < 0 && u.target == u.cell && u.cohesion > 560 && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress && !hostileNear(u.cell, me)) {
        int best = -1;
        double far = 1e18;
        for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) {
            const int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int c = qy * g.w + qx;
            if (!g.land[size_t(c)] || !friends(me, owner[size_t(c)]) || expected(me, c, 3) <= 0) continue;
            bool edge = false, held = false;
            for (int d = 0; d < 8; ++d) if (int e = g.step(c, d); e >= 0) edge |= enemies(me, owner[size_t(e)]);
            if (!edge) continue;
            for (const Unit& o : units) if (&o != &u && friends(me, o.nation) && o.inField() && (g.apart(o.cell, c) <= 1 || (o.target >= 0 && g.apart(o.target, c) <= 1) || (o.nextTarget >= 0 && g.apart(o.nextTarget, c) <= 1))) { held = true; break; }
            if (held) continue;
            if (const double d = g.metres(c, u.cell); d < far) far = d, best = c;
        }
        if (best >= 0) send(u, Mission::Hold, best, 3), ++sent;
    }
}

void Campaign::onward(int h) {
    Hq& q = hqs[size_t(h)];
    const uint8_t me = q.nation;
    const bool order = q.runs;
    const int goal = order ? q.running.objective : q.chosen.plan == Hq::Halt ? -1 : q.chosen.objective;       // whoever rests goes nowhere
    auto over = [&](Hq::Wants why, std::string said) {
        // What its divisions were told for that place is over with it; they hold until he has answered. An order he has signed meanwhile stays on the wire.
        if (order && q.orderIn >= 0) { q.runs = false, q.wants = Hq::Nothing, say(Event::Done, me, goal, 2, std::move(said), true).hq = h; return await(h); }
        const int since = q.since, due = q.due, cost = q.cost;
        if (order) releaseHq(h);
        q.chosen = {}, q.leave = Hq::Unsaid, q.since = since, q.due = due, q.cost = cost;
        come(h, why, std::move(said));
        await(h);
    };
    int near = 999, stuck[9] = {}, all = 0, cut = 0;
    if (goal >= 0) for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; u.inField() && !u.held && u.state != State::Mobilising) near = std::min(near, ground->apart(u.cell, goal)), ++stuck[size_t(u.reason)], ++all, cut += u.cut >= 24;
    if (near < q.near) q.near = near, q.nearAt = hour;
    // A place is taken when it is ours and nobody of theirs is about, or when one of his has stood on it for a day: before a front somebody is always about.
    const bool about = goal >= 0 && expected(me, goal, 2) > 0;
    if (goal >= 0 && !enemies(me, owner[size_t(goal)]) && (order || !about || (q.chosen.plan == Hq::Drive && near == 0 && q.near == 0 && hour >= q.nearAt + 24))) {
        std::string s = q.name + " has reached " + aim(q, goal);
        if (q.due >= 0) {
            const int early = (std::abs(q.due - hour) + 12) / 24;
            s += !early ? ", as planned" : ", " + days(early) + (q.due > hour ? " earlier than planned" : " later than planned");
        }
        // A place on the way of the plan it has: it goes on to the next by itself, and says so. He is asked where the plan ends.
        if (!order && q.chosen.plan == Hq::Drive && size_t(q.leg) < q.legs.size() && enemies(me, owner[size_t(q.legs[size_t(q.leg)].cell)]) && !beyond(me, q.legs[size_t(q.leg)].cell)
            && std::any_of(q.legs.begin(), q.legs.begin() + q.leg, [&](const Leg& l) { return ground->apart(l.cell, goal) <= 1; })) {
            const int cost = q.cost, next = q.legs[size_t(q.leg)].cell;
            const auto courses = propose({h});
            if (const auto mine = courses.find(h); mine != courses.end()) for (const Hq::Option& o : mine->second) if (o.plan == Hq::Drive && ground->apart(o.objective, next) <= 1) {
                q.chosen = {};
                if (!approve(h, o)) break;
                hqs[size_t(h)].cost = cost;
                say(Event::Done, me, goal, 1, s + (about ? ", though the enemy is still close," : s.find(", ") != std::string::npos ? "," : "") + " and goes on to " + aim(hqs[size_t(h)], next) + "." + losses(cost), true).hq = h;
                return;
            }
        }
        return over(Hq::Reached, s + "." + (about && !order ? " The enemy is still close." : "") + losses(q.cost));
    }
    if (!order && hour >= q.chosenUntil && !faces(h)) return stay(h), await(h);                      // nobody left before it: nothing to ask
    // On a front where it only stands guard his word is carried out, and then it holds again: no question every five days.
    if (!order && hour >= q.chosenUntil && q.stance == Stance::Hold && q.chosen.plan == Hq::Broad) {
        say(Event::Note, me, q.cell, 1, q.name + " has attacked along its whole front for five days and is now holding." + losses(q.cost), true).hq = h;
        return stay(h), await(h);
    }
    if (!order && hour >= q.chosenUntil) return over(Hq::Rested, q.name + (q.chosen.plan == Hq::Halt ? " has rested and brought up supplies." : q.chosen.plan == Hq::Broad ? " has attacked along its whole front for five days." + losses(q.cost) : " could not carry out its order: " + q.chosen.name + "." + losses(q.cost)));
    if (goal < 0 || !all) return;
    if (cut * 4 >= all && q.wants == Hq::Nothing && hour > q.asked + 48) return come(h, Hq::Pressed, q.name + " has advanced too far: " + count(cut) + " of its " + count(all) + " " + formation(q.nation) + "s " + (cut == 1 ? "is" : "are") + " cut off." + losses(q.cost));
    if ((near > 0 || q.chosen.plan != Hq::Drive) && hour - q.nearAt >= 72 && q.wants == Hq::Nothing) {
        size_t most = 0;
        for (size_t k = 1; k < std::size(stuck); ++k) if (stuck[k] && (!most || stuck[k] > stuck[most])) most = k;
        std::string s = q.name + " has been held up " + (near <= 1 ? "before " : std::to_string(near * 8) + " km from ") + aim(q, goal) + " for three days.";
        if (most && stuck[most] * 3 >= all) { s += " " + count(stuck[most]) + " of its " + count(all) + " " + formation(q.nation) + "s " + (stuck[most] == 1 ? "reports" : "report") + ": " + words(Reason(most)) + "."; }
        // It goes on trying, and the arrow shows it (bouts.cpp). A question is what has another answer than "go on": its staff would do something else by now, or a week has gone by; and nobody asks what to do before
        // a great town that is being starved. Else it is told once.
        const bool siege = goal >= 0 && stronghold(goal), other = !q.options.empty() && !order && q.options.front().plan != Hq::Halt && (q.options.front().plan != q.chosen.plan || ground->apart(q.options.front().objective < 0 ? goal : q.options.front().objective, goal) > 3) && q.options.front().score > q.score + kBetter;
        const int stood = hour - q.nearAt;
        if (!other && (siege || stood < 7 * 24)) {
            if (stood < 72 + 14 && std::none_of(events.rbegin(), events.rbegin() + std::min<ptrdiff_t>(ptrdiff_t(events.size()), 4000), [&](const Event& e) { return e.hq == h && e.hour > hour - 72 && e.text.find(" has been held up ") != std::string::npos; })) say(Event::Note, me, goal, 1, s + (siege ? " It is a siege, and takes its time." : " It goes on trying.") + losses(q.cost), true).hq = h;
            return;
        }
        q.nearAt = hour + 4 * 24;                               // the next word about it no sooner than a week from now
        if (other) s += " Its staff would rather " + lower(q.options.front().name) + ".";
        return come(h, Hq::HeldUp, s + losses(q.cost));
    }
    // A pocket to be closed beside the way.
    if (order || q.wants != Hq::Nothing || q.chosen.plan != Hq::Drive || hour < q.since + 24 || hour < q.asked + 48) return;
    int now = -999;
    for (auto& o : q.options) if (o.plan == Hq::Drive) now = std::max<int>(now, o.score);
    for (auto& o : q.options) if (o.plan == Hq::Trap && o.score > now + 12 && o.chance >= 45) {
        std::string s = o.name;
        s[0] = char(s[0] | 32);
        return come(h, Hq::Chance, q.name + " sees a chance beside its advance: to " + s + ".");
    }
}

// Men lost, by the armies that have a task. Before rest(), which puts them to the books.
void Campaign::tally() {
    for (const Unit& u : units) if (u.nation == player && u.lost > 0 && (!u.gone_() || u.endHour == hour)) for (int h = u.hq, k = 0; h >= 0 && k < 8; h = hqs[size_t(h)].parent, ++k) if (hqs[size_t(h)].level <= 2 && hqs[size_t(h)].since >= 0) hqs[size_t(h)].cost += u.lost;
}

// ---- What its staff proposes --------------------------------------------------------------------------------------
std::map<int, std::vector<Hq::Option>> Campaign::propose(const std::vector<int>& list) const {
    std::map<int, std::vector<Hq::Option>> out;
    if (list.empty()) return out;
    const uint8_t n = hqs[size_t(list[0])].nation;
    if (!war(n)) {                                              // on the eve staffs plan for the morning
        if (n >= eve_.size() || !eve_[n]) return out;
        Campaign next = *this;
        for (int k = 0; k < 24 && !next.war(n) && next.eve_[n]; ++k) next.step();
        return next.war(n) ? next.propose(list) : out;
    }
    const Ground& g = *ground;
    for (int h : list) {
        const Hq& q = hqs[size_t(h)];
        const Force f = gather(h);
        if (f.units.empty()) continue;
        std::vector<Hq::Option> all = options(h, f), best;
        if (idles(h)) for (auto& o : q.options) if ((o.plan == Hq::Strike || o.plan == Hq::FallBack) && (q.wants == Hq::Chance || q.wants == Hq::Pressed)) best.push_back(o);      // what it came for
        // Not through a neutral country.
        auto open = [&](int to) {
            int shut = 0;
            for (int s = 1; s <= 12; ++s) { const int c = (g.y(f.cell) + (g.y(to) - g.y(f.cell)) * s / 12) * g.w + g.x(f.cell) + (g.x(to) - g.x(f.cell)) * s / 12; if (const uint8_t o = owner[size_t(c)]; g.land[size_t(c)] && o && !passes(n, o) && !enemies(n, o)) ++shut; }
            return shut < 2;
        };
        auto twin = [&](int cell) { return std::any_of(best.begin(), best.end(), [&](auto& o) { return o.objective >= 0 && cell >= 0 && g.apart(o.objective, cell) <= 4; }); };
        auto drive = [&](int to, std::string name) {
            Hq::Option o;
            float against = 0;
            for (int s = 1; s <= 4; ++s) { const int c = (g.y(f.cell) + (g.y(to) - g.y(f.cell)) * s / 4) * g.w + g.x(f.cell) + (g.x(to) - g.x(f.cell)) * s / 4; against = std::max(against, s == 4 ? expected(n, c, 2) + 0.4f * worth(n, to) : expected(n, c, 2)); }
            o.name = std::move(name), o.plan = Hq::Drive, o.objective = to, o.chance = int16_t(std::clamp(100 * f.strength / (f.strength + 1.3f * against + 3), 0.0f, 99.0f));
            o.days = int16_t(std::ceil(float(g.apart(f.cell, to)) / (f.fast > f.strength * 0.3f ? 4.5f : 3.0f)));
            share(h, f, o, false);
            return o;
        };
        // From the middle of an army a place looks further off than it is for the corps that goes first.
        auto lasts = [&](Hq::Option& o) {
            if (o.plan != Hq::Drive || o.objective < 0) return;
            int near = 999;
            for (int i : f.units) near = std::min(near, g.apart(units[size_t(i)].cell, o.objective));
            o.days = int16_t(std::max(1, int(std::ceil(float(near + 3 * g.apart(f.cell, o.objective)) / 4 / (f.fast > f.strength * 0.3f ? 4.5f : 3.0f)))));
        };
        // That is the pace of an army before which everybody gives way. Whoever is not much stronger than what stands on the way fights for each day's march: at three to one it
        // goes as fast, at three to two at a third of that, and never slower than a seventh. Ours; the staffs weigh their own courses without it.
        auto fights = [&](Hq::Option& o) {
            if ((o.plan != Hq::Drive && o.plan != Hq::Trap) || o.objective < 0) return;
            const float odds = 1.3f * float(o.chance) / float(std::max(1, 100 - o.chance));
            o.days = int16_t(std::min(60, int(std::ceil(float(o.days) / std::clamp((odds - 0.8f) / 2.2f, 0.15f, 1.0f)))));
        };
        const bool tired = f.supply < 260 || f.cohesion < 560;
        for (auto& o : all) {
            if (o.plan == Hq::Halt ? !tired : best.size() >= 2 || (o.objective >= 0 && (!open(o.objective) || g.apart(f.cell, o.objective) > 32 || twin(o.objective)))) continue;
            if (o.plan == Hq::Broad && o.arrows.empty()) continue;
            if (o.plan == Hq::Trap && !enemies(n, owner[size_t(o.objective)]) && expected(n, o.objective, 2) <= 0) continue;      // ours, and nobody there: old news
            if (std::none_of(best.begin(), best.end(), [&](auto& k) { return k.plan == o.plan; })) best.push_back(o);
            if (o.plan == Hq::Drive && best.back().plan == Hq::Drive) best.back().name = phrase::towards(aim(q, o.objective));
        }
        // The far one: straight for the end of its intention.
        if (q.stance == Stance::Attack && size_t(q.leg) + 1 < q.legs.size() && best.size() < 3) if (const int to = q.legs.back().cell; enemies(n, owner[size_t(to)]) && !beyond(n, to) && g.byLand(f.cell, to) && !twin(to)) best.push_back(drive(to, "Attack straight towards " + aim(q, to)));
        // Another town within reach.
        int to = -1;
        float most = -1e9f;
        for (auto& t : g.cities) if (t.people >= 20 && enemies(n, owner[size_t(t.cell)]) && !beyond(n, t.cell) && g.byLand(f.cell, t.cell) && !twin(t.cell) && g.apart(f.cell, t.cell) <= (best.empty() ? 60 : 22) && open(t.cell)) if (const float v = std::min(60.0f, float(t.people) / 10) - 3.0f * float(g.apart(f.cell, t.cell)); v > most) most = v, to = t.cell;
        if (to >= 0 && best.size() < 3) best.push_back(drive(to, phrase::towards(place(to))));
        for (auto& o : best) lasts(o), fights(o);
        if (!best.empty()) out[h] = std::move(best);
    }
    return out;
}

// ---- New divisions ---------------------------------------------------------------------------------------------------
bool Campaign::newly(Unit& u) {
    const Type& t = types[size_t(u.type)];
    if (!waits || u.nation != player || !war(u.nation) || u.held || u.gone_() || t.kind == Type::Fortress || t.local) return false;
    if (const int a = ends(u.hq); a >= 0 && hqs[size_t(a)].leave == Hq::ByStaff) return false;       // its army is led by its staff, which has sent for it
    u.fresh = hour, u.held = true;
    return true;
}
// "14th Army" where they are numbered, else "Army of Lyon".
std::string Campaign::nextArmy(int cell) const {
    int most = 0, many = 0;
    for (auto& q : hqs) if (q.nation == player && q.level == 2) if (const int n = std::atoi(q.name.c_str()); n > 0 && n < 100 && q.name.find(" Army") != std::string::npos) most = std::max(most, n), ++many;
    const City* t = landmark(cell, law[size_t(cell)]);
    if (many < 3) return "Army of " + (t ? english(t->name) : place(cell));
    const int n = most + 1;
    return std::to_string(n) + (n % 10 == 1 && n % 100 != 11 ? "st" : n % 10 == 2 && n % 100 != 12 ? "nd" : n % 10 == 3 && n % 100 != 13 ? "rd" : "th") + " Army";
}
std::vector<int> Campaign::pool() const {
    std::vector<int> out;
    for (size_t i = 0; waits && i < units.size(); ++i) if (units[i].fresh >= 0 && !units[i].gone_() && units[i].nation == player) out.push_back(int(i));
    return out;
}
int Campaign::give(const std::vector<int>& list, int h) {
    // The general staff: to the army that has most before it for what it has, as long as somebody has half as much before him as he has himself; else to the one it was raised for, and stays at
    // home. No army is made of more than eighteen: then the next one is raised, with the next number.
    if (h < 0) {
        int n = 0;
        for (int i : list) if (i >= 0 && size_t(i) < units.size() && units[size_t(i)].fresh >= 0) {
            int best = -1, least = -1;
            float most = 0.5f;
            for (size_t k = 0; k < hqs.size(); ++k) if (const Hq& q = hqs[k]; q.nation == player && q.level == 2 && q.cell >= 0 && !under_[k].empty() && expedition(int(k)) < 0) {
                if (under_[k].size() < kFull && (least < 0 || ground->metres(q.cell, units[size_t(i)].cell) < ground->metres(hqs[size_t(least)].cell, units[size_t(i)].cell))) least = int(k);       // the nearest with room
                if (under_[k].size() >= kFull || !nears(int(k))) continue;
                float own = 10;
                for (int j : under_[k]) own += power(units[size_t(j)], false);
                if (const float v = expected(player, q.cell, 12) / own; v > most) most = v, best = int(k);
            }
            const int raised = ends(units[size_t(i)].hq);
            if (best < 0 && raised >= 0 && under_[size_t(raised)].size() < kFull) best = raised;
            if (best < 0 && raised < 0) { release(i), ++n; continue; }                  // reserves() finds it an army at night
            if (best < 0 && least >= 0 && ground->metres(hqs[size_t(least)].cell, units[size_t(i)].cell) < 1500e3) best = least;
            if (best < 0) best = raise(player, nextArmy(units[size_t(i)].cell), units[size_t(i)].cell);
            if (best < 0) best = raised;
            const int cell = hqs[size_t(best)].cell;
            const bool home = !nears(best) && cell >= 0 && ground->apart(cell, units[size_t(i)].cell) > 6;           // nobody travels to where there is no enemy
            if (home) { Unit& u = units[size_t(i)]; u.hq = int16_t(best), loosen(u), u.held = u.told = u.nextTold = false, u.fresh = -1, u.nextTarget = -1, ++n, rebuild(); }
            else n += give({i}, best);
        }
        return n;
    }
    if (size_t(h) >= hqs.size() || hqs[size_t(h)].nation != player) return 0;
    std::vector<int> to;
    if (hqs[size_t(h)].level <= 2) to = {h};
    else for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].parent == h && hqs[k].level == 2 && hqs[k].cell >= 0) to.push_back(int(k));
    std::map<int, float> own;
    for (int k : to) { float p = 10; for (int i : under_[size_t(k)]) if (units[size_t(i)].fresh < 0) p += power(units[size_t(i)], false); own[k] = p; }
    int sent = 0;
    for (int i : list) {
        if (i < 0 || size_t(i) >= units.size() || to.empty()) continue;
        Unit& u = units[size_t(i)];
        if (u.gone_() || u.nation != player) continue;
        int best = to[0];                                       // of an army group: the army with the most before it for what it has
        for (int k : to) if ((expected(player, hqs[size_t(k)].cell, 12) + 30) / own[k] > (expected(player, hqs[size_t(best)].cell, 12) + 30) / own[best]) best = k;
        own[best] += power(u, false);
        if (ends(u.hq) != best) u.hq = int16_t(best), loosen(u);           // in its own army it keeps its corps
        u.held = u.told = u.nextTold = false, u.fresh = -1, u.nextTarget = -1, ++sent;
        const int cell = hqs[size_t(best)].cell;
        if (cell >= 0 && ground->apart(u.cell, cell) > 6 && !entrain(i, cell)) send(u, Mission::Hold, cell, 3);
    }
    rebuild();
    return sent;
}
void Campaign::pooled() {
    int gone = 0;
    std::map<int, int> where;
    for (size_t i = 0; i < units.size(); ++i) if (Unit& u = units[i]; u.fresh >= 0 && !u.gone_()) {
        if (!u.held) { u.fresh = -1; continue; }                // he has let it go himself
        if (war(u.nation) && hour < u.fresh + kPool) continue;
        u.fresh = -1, u.held = false;
        if (!war(u.nation)) continue;
        ++gone;
        const int a = ends(u.hq);
        ++where[a];
        if (a >= 0 && hqs[size_t(a)].cell >= 0 && ground->apart(hqs[size_t(a)].cell, u.cell) > 10) entrain(int(i), hqs[size_t(a)].cell);
    }
    if (!gone) return;
    std::string s;
    int rest = 0;
    for (auto& [a, n] : where) if (a >= 0) s += (s.empty() ? "" : ", ") + std::to_string(n) + " to " + hqs[size_t(a)].name; else rest += n;
    if (rest) s += (s.empty() ? "" : ", ") + std::to_string(rest) + " where " + (rest == 1 ? "it is" : "they are") + " needed most";
    say(Event::Note, player, -1, 1, "The General Staff has assigned the new " + formation(player) + "s that were waiting: " + s, true);
}
}  // namespace campaign
