// What stands behind the line, and what it is good for. Between two plans of a staff things happen that wait for no plan: an attack lies stopped in the open, its men out of breath and without
// holes; a company has run and nobody stands where it stood. Whoever has a battalion in hand uses the one and closes the other within a quarter of an hour, on the word of the man on the spot;
// whoever has sent everybody in can do neither. The same for both sides and for all armies, and only in battles a player has asked for (Battle::keen). Also here: the four things the player can
// say to a staff at any time. docs/design.md, section 6.
#include "sim.hpp"
#include "staff.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace {
// All of these are ours.
constexpr int kWord = 10;                                       // minutes until such a battalion sets out
constexpr float kReach = 3500, kRound = 700;                    // metres: from so far it is sent; so far round a man counts who stands beside him
constexpr float kOdds = 1.4f;                                   // it goes if it is so much stronger than what it is sent against
constexpr float kShaken = 0.4f, kNew = 0.7f;                    // what a company counts for that lies pinned, has stopped or is giving way; one that has no holes yet
constexpr int kAgain = 30;
constexpr int kThick = 5;                                       // companies seen within kClose metres of one place: that is worth every gun in reach
constexpr float kClose = 380;
constexpr float kQuiet = 2500;                                  // metres: nobody known so near in the last two hours: a battalion in the line can be spared, one of three
enum Phase { Forming, Attacking, PullingBack, Gathering, Holding };      // of command.cpp
}  // namespace

// The interface asks these of a copy that has never been stepped: they read the companies themselves and none of the lists of the minute.
std::vector<int> Battle::inHand(int index) const {
    const Headquarters& h = headquarters[size_t(index)];
    std::vector<int> out, spare;
    int front = 0;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        const Branch k = branchOf(*this, b);
        if (b.held || b.arrives >= 0 || !(k == Branch::Tank || foot(k)) || (b.taken >= 0 && tick - b.taken < 180) || (b.stopped >= 0 && tick - b.stopped < 300)) continue;
        const bool any = b.task >= 0 && size_t(b.task) < b.plan.size();
        const bool lined = h.mission != Mission::Attack && !(any && b.plan[size_t(b.task)].mission == Mission::Reserve);
        front += lined;
        bool busy = false;
        for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) busy |= b.plan[q].mission == Mission::Attack && (int(q) > b.task ? b.plan[q].start < tick + 90 : b.phase < Holding);
        int fit = 0;
        for (int i : b.companies) {
            const Company& c = companies[size_t(i)];
            if (!effective(c) || c.held) continue;
            for (const Company& e : companies) if (e.side != h.side && !e.gone() && e.knownTick >= 0 && tick - e.knownTick < 120) busy |= std::hypot(float(e.knownX - c.x), float(e.knownY - c.y)) < (lined ? kQuiet : effective(e) && tick - e.knownTick < 15 ? 800 : 0) * 10;       // he has somebody before him
            fit += c.cohesion > 700 && c.fatigue < 500 && share(c) > 0.5f;
        }
        if (!busy && fit >= std::min(2, int(b.companies.size())) && fit) (lined ? spare : out).push_back(n);
    }
    // Whoever lies in the line stays in it, but where nobody has shown himself for two hours one battalion of three can be spared.
    if (int(spare.size()) > front / 3) spare.resize(size_t(front / 3));
    if (h.stands) spare.clear();
    out.insert(out.end(), spare.begin(), spare.end());
    return out;
}

Chance Battle::chance(int index, const std::vector<int>& who) const {
    const Headquarters& h = headquarters[size_t(index)];
    Chance out;
    const int hour = tick % 1440;
    if (h.step == Headquarters::Leaving || h.mission == Mission::Withdraw || hour < weather.dawn - 10 || hour > weather.dusk - 45) return out;
    struct Man { int n; float x, y, w, pace; };
    std::vector<Man> men;
    for (int n : who) {
        Man m{n, 0, 0, 0, branchOf(*this, battalions[size_t(n)]) == Branch::Tank ? 140.0f : 75.0f};
        int k = 0;
        for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; effective(c) && !c.held) m.x += float(c.x) / 10, m.y += float(c.y) / 10, m.w += worthOf(c.type, share(c), c.cohesion), ++k;
        m.x /= float(k), m.y /= float(k), men.push_back(m);
    }
    if (men.empty()) return out;
    // What has been seen of him within twenty minutes. Whoever sees a man clearly sees whether he lies pinned and whether he has dug himself in; of the rest a staff thinks as in its plans.
    struct Foe { float x, y, w, all; uint32_t id; bool ran; };
    std::vector<Foe> foes;
    int plain = usualType(against(h.side), Usual::Rifle);
    if (plain < 0) plain = typeByName("German rifle company");
    for (const Company& e : companies) {
        if (e.side == h.side || e.gone() || e.knownTick < 0 || tick - e.knownTick > 20 || (e.state == State::Routed && e.seen >= 600)) continue;
        const int type = e.knownAs >= 0 ? e.knownAs : plain;
        if (types[type].branch == Branch::Train) continue;
        const bool clear = e.seen >= 600;
        const float all = worthOf(type, 0.95f * (e.knownAs >= 0 && e.knownSize ? float(e.knownSize) / 10 : 0.9f), 850), dug = clear ? float(e.dug) : h.mission == Mission::Attack ? 500.0f : 0.0f;
        const bool shaken = clear && (e.state != State::Ready || e.suppression > 450);
        foes.push_back({float(e.knownX) / 10, float(e.knownY) / 10, all * (1 + dug / 700) * (e.knownWorks ? 3.0f : 1.0f) * (shaken ? kShaken : clear && dug < 150 && h.mission != Mission::Attack ? kNew : 1.0f), all, e.id, shaken});
    }
    if (foes.empty()) return out;
    std::sort(foes.begin(), foes.end(), [](const Foe& a, const Foe& b) { return a.id < b.id; });
    // Places where one of ours has run and he is near: nobody stands there now.
    auto open = [&](const Foe& e) {
        bool ran = false, guard = false;
        for (int n : h.battalions) for (int i : battalions[size_t(n)].companies) {
            const Company& c = companies[size_t(i)];
            if (c.gone() || types[c.type].branch == Branch::Artillery || types[c.type].branch == Branch::Train) continue;
            const float d = std::hypot(float(c.x) / 10 - e.x, float(c.y) / 10 - e.y);
            if (effective(c)) guard |= d < 1000; else ran |= d < 1500;
        }
        return ran && !guard;
    };
    // How far one runs after him: not out of one's own position.
    auto near = [&](const Foe& e) {
        if (h.mission == Mission::Attack || h.lines.empty()) return true;
        const Line& l = h.lines[size_t(std::min<int>(h.line, int(h.lines.size()) - 1))];
        const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0), k = std::clamp(((e.x - float(l.x0)) * dx + (e.y - float(l.y0)) * dy) / (dx * dx + dy * dy + 1), 0.0f, 1.0f);
        return std::hypot(e.x - float(l.x0) - dx * k, e.y - float(l.y0) - dy * k) < 2000 || std::hypot(e.x - float(h.goalX), e.y - float(h.goalY)) < 2500;
    };
    const Foe *best = nullptr, *hole = nullptr;
    std::vector<Man> go, block;
    float most = 0, least = 1e9f;
    for (const Foe& e : foes) {
        if (!near(e)) continue;
        const bool gap = open(e);
        float w = 0, all = 0, shaken = 0;
        for (const Foe& f : foes) if (std::hypot(f.x - e.x, f.y - e.y) < kRound) w += f.w, all += f.all, shaken += f.ran ? f.all : 0;
        std::vector<Man> by = men;
        std::erase_if(by, [&](const Man& m) { return std::hypot(m.x - e.x, m.y - e.y) > kReach; });
        if (by.empty()) continue;
        std::stable_sort(by.begin(), by.end(), [&](const Man& a, const Man& b) { return std::hypot(a.x - e.x, a.y - e.y) < std::hypot(b.x - e.x, b.y - e.y); });
        if (gap) if (const float d = std::hypot(by[0].x - e.x, by[0].y - e.y); d < least) least = d, hole = &e, block = {by[0]};
        if (!gap && (shaken * 2 < all || h.calm > tick)) continue;                 // he stands, and ours stand before him: that is for the staff to think about
        float mine = 0;
        size_t k = 0;
        while (k < by.size() && k < 3 && mine < kOdds * w) mine += by[k++].w;
        if (mine < kOdds * w || all <= most) continue;
        by.resize(k), most = all, best = &e, go = by;
    }
    if (best) {
        out.kind = hole == best ? Chance::Gap : Chance::Spent, out.x = int32_t(best->x), out.y = int32_t(best->y);
        for (const Man& m : go) out.who.push_back(m.n), out.at = std::max(out.at, tick + kWord + int(std::max(0.0f, std::hypot(m.x - best->x, m.y - best->y) - 900) / m.pace));
    } else if (hole) {
        const Man& m = block[0];
        const float dx = float(h.mission == Mission::Attack ? int32_t(m.x) : h.goalX) - hole->x, dy = float(h.mission == Mission::Attack ? int32_t(m.y) : h.goalY) - hole->y, l = std::hypot(dx, dy) + 1, off = std::min(600.0f, l);
        out.kind = Chance::Close, out.x = int32_t(hole->x + dx / l * off), out.y = int32_t(hole->y + dy / l * off), out.who = {m.n};
        out.at = tick + kWord + int(std::hypot(m.x - float(out.x), m.y - float(out.y)) / m.pace);
    }
    return out;
}

void Battle::seize(int index, const Chance& c) {
    Headquarters& h = headquarters[size_t(index)];
    for (size_t k = 0; k < c.who.size(); ++k) {
        const int n = c.who[k];
        Battalion& b = battalions[size_t(n)];
        const Task was = b.task >= 0 && size_t(b.task) < b.plan.size() ? b.plan[size_t(b.task)] : Task{};
        for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (b.plan[q].by == index || b.plan[q].start >= tick) b.plan.erase(b.plan.begin() + long(q));
        b.wake = tick, std::erase(h.kept, n);                   // it is spent now
        const char* what = c.kind == Chance::Close ? " closes the gap" : c.kind == Chance::Gap ? " goes into the gap" : " goes at them while they lie stopped";
        events.push_back({tick, b.name + what, n, -1, -1, c.x, c.y});
        if (c.kind == Chance::Close) { b.plan.push_back({tick + kWord, h.mission == Mission::Attack ? Mission::Reserve : Mission::Hold, c.x, c.y, 0, 0, 1000, 0, true, index}); continue; }
        float x = 0, y = 0;
        int of = 0;
        for (int i : b.companies) if (const Company& q = companies[size_t(i)]; effective(q)) x += float(q.x) / 10, y += float(q.y) / 10, ++of;
        if (!of) continue;
        x /= float(of), y /= float(of);
        const float dx = float(c.x) - x, dy = float(c.y) - y, l = std::hypot(dx, dy) + 1, side = (float(k) - float(c.who.size() - 1) / 2) * 600, back = std::min(l, 900.0f);
        const int32_t tx = int32_t(float(c.x) - dy / l * side), ty = int32_t(float(c.y) + dx / l * side), fx = int32_t(float(tx) - dx / l * back), fy = int32_t(float(ty) - dy / l * back);
        const bool men = foot(branchOf(*this, b));
        const int T = tick + kWord + int(std::max(0.0f, l - back) / (men ? 75.0f : 140.0f));
        b.plan.push_back({T, Mission::Attack, tx, ty, fx, fy, 700, T + 75, false, index, men ? 2 * dear(*this, b) : 0, true});
        if (h.mission == Mission::Attack) continue;
        if (b.task >= 0 && was.mission == Mission::Hold) { Task home = was; home.start = T + 80, home.go = true, home.by = index, b.plan.push_back(home); }       // to its own stretch of the line
        else b.plan.push_back({T + 80, Mission::Withdraw, fx, fy, 0, 0, 1000, 0, false, index});        // back behind the line
    }
    h.quick = tick + kAgain;
}

// Where he stands thick, in the open or before our line, every gun that reaches him, for a quarter of an hour: a regiment that goes in with all its battalions on one road is a mark no battery misses.
void Battle::barrage(int index) {
    const Headquarters& h = headquarters[size_t(index)];
    if (h.step == Headquarters::Leaving) return;
    struct Man { float x, y; uint32_t id; };
    std::vector<Man> all;
    for (const Company& e : companies) if (e.side != h.side && effective(e) && !armoured(e) && e.seen >= 600 && e.knownTick >= 0 && tick - e.knownTick <= 5 && e.dug < 300 && !e.works) all.push_back({float(e.knownX) / 10, float(e.knownY) / 10, e.id});
    if (int(all.size()) < kThick) return;
    std::sort(all.begin(), all.end(), [](const Man& a, const Man& b) { return a.id < b.id; });
    int most = 0;
    float bx = 0, by = 0;
    for (const Man& e : all) {
        int n = 0;
        float x = 0, y = 0;
        for (const Man& f : all) if (std::hypot(f.x - e.x, f.y - e.y) < kClose) ++n, x += f.x, y += f.y;
        if (n > most) most = n, bx = x / float(n), by = y / float(n);
    }
    if (most < kThick || std::hypot(bx - float(h.goalX), by - float(h.goalY)) > 8000) return;
    for (const FireTask& f : fires) if (f.side == h.side && !f.smoke && f.end > tick && std::hypot(float(f.x) - bx, float(f.y) - by) < 900) return;       // somebody has asked for it
    if (nearby(int32_t(bx * 10), int32_t(by * 10), 3300, 3300, [&](int, const Quick& q) { return q.side == uint8_t(h.side) && !(q.flags & fGone); })) return;
    int guns = 0;
    for (int n : h.battalions) for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; types[c.type].branch == Branch::Artillery && effective(c) && laid(c) && c.arms[0] > 0 && c.ammo[0] > 100) guns += std::hypot(float(c.x) / 10 - bx, float(c.y) / 10 - by) < float(weapons[types[c.type].group[0].weapon].range);
    if (!guns) return;
    fires.push_back({h.side, tick + 8, tick + 23, int32_t(bx), int32_t(by)});
    events.push_back({tick, h.name + ": all guns where they stand thick", -1, -1, int(h.side), int32_t(bx), int32_t(by)});
}

// Every five minutes, for a staff that leads. What the player keeps in his own hand it leaves there: he is asked.
void Battle::reserves(int index) {
    Headquarters& h = headquarters[size_t(index)];
    if (tick < h.quick) return;
    h.quick = tick + 5;
    barrage(index);
    std::vector<int> who = inHand(index);
    std::erase_if(who, [&](int n) { return std::find(h.kept.begin(), h.kept.end(), n) != h.kept.end(); });
    if (who.empty()) return;
    if (const Chance c = chance(index, who); c.kind) seize(index, c);
}

// ---- What the player says to a staff -------------------------------------------------------------------------------
void Battle::stand(int index, bool yes) {
    Headquarters& h = headquarters[size_t(index)];
    if (h.stands == yes) return;
    h.stands = yes;
    if (yes) {
        h.wish = -1;
        if (!h.options.empty() && h.options[0].name == "fall back to the next line" && h.step == Headquarters::Telling) h.step = Headquarters::Watching, h.options.clear();
        else std::erase_if(h.options, [&](const Option& o) { return h.step == Headquarters::Watching && o.name == "fall back to the next line"; });
    }
    events.push_back({tick, h.name + (yes ? " holds at any cost" : " may give way again"), -1, -1, int(h.side), h.goalX, h.goalY});
}
void Battle::keep(int index, std::vector<int> who) { headquarters[size_t(index)].kept = std::move(who); }

bool Battle::breakOff(int index, int minutes) {
    Headquarters& h = headquarters[size_t(index)];
    bool any = h.step == Headquarters::Weighing || h.step == Headquarters::Telling;
    for (int n : h.battalions) {
        Battalion& b = battalions[size_t(n)];
        if (b.held) continue;
        const bool on = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission == Mission::Attack && b.phase < Holding;
        for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (b.plan[q].by >= 0) any |= b.plan[q].mission == Mission::Attack, b.plan.erase(b.plan.begin() + long(q));
        if (!on) continue;
        any = true;
        const Task t = b.plan[size_t(b.task)];
        if (b.phase == Attacking) {
            b.stopped = tick, say(b.name + " breaks off", n);
            for (int i : b.companies) if (effective(companies[size_t(i)]) && !companies[size_t(i)].held) order(i, Order::FallBack, t.fromX, t.fromY, b.delay / 2);
        }
        b.plan[size_t(b.task)].end = tick, b.phase = b.phase == Attacking ? PullingBack : b.phase, b.since = tick, b.wake = tick;
    }
    std::erase_if(fires, [&](const FireTask& f) { return f.side == h.side && f.start > tick; });
    h.study = {}, h.options.clear(), h.calm = tick + minutes, h.decided = -1;
    if (h.step != Headquarters::Leaving) h.step = Headquarters::Watching;
    h.look = tick + 1;
    return any;
}

Sent Battle::sendIn(int index, int32_t x, int32_t y, int only) {
    std::vector<int> all = inHand(index);
    if (only >= 0) std::erase_if(all, [&](int n) { return n != only; });
    Sent out;
    float least = 1e9f;
    for (int n : all) for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; effective(c)) if (const float d = std::hypot(float(c.x) / 10 - float(x), float(c.y) / 10 - float(y)); d < least) least = d, out.battalion = n;
    if (out.battalion < 0) return out;
    Battalion& b = battalions[size_t(out.battalion)];
    bool foe = false;
    for (const Company& e : companies) if (e.side != b.side && !e.gone() && e.knownTick >= 0 && tick - e.knownTick < 120) foe |= std::hypot(float(e.knownX) / 10 - float(x), float(e.knownY) / 10 - float(y)) < 900;
    Chance c;
    c.kind = foe ? Chance::Spent : Chance::Close, c.x = x, c.y = y, c.who = {out.battalion};
    const size_t was = events.size();
    seize(index, c);
    events.resize(was), events.push_back({tick, b.name + (foe ? " is sent in" : " is sent forward"), out.battalion, -1, -1, x, y});
    out.attacks = foe, out.at = foe ? b.plan[b.plan.size() - (headquarters[size_t(index)].mission != Mission::Attack ? 2 : 1)].start : tick + kWord + int(least / 75);
    return out;
}

bool Battle::callBack(int index, int n) {
    Headquarters& h = headquarters[size_t(index)];
    Battalion& b = battalions[size_t(n)];
    const bool on = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].by == index && b.plan[size_t(b.task)].mission != Mission::Support;
    if (b.held || (on && b.plan[size_t(b.task)].mission == Mission::Attack && b.phase == Attacking)) return false;       // too late
    for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (b.plan[q].by == index) b.plan.erase(b.plan.begin() + long(q));
    float x = 0, y = 0;
    int of = 0;
    for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c)) x += float(c.x) / 10, y += float(c.y) / 10, ++of;
    if (!of) return false;
    if (on && b.plan[size_t(b.task)].mission != Mission::Reserve) b.plan.push_back({tick, Mission::Reserve, int32_t(x / float(of)), int32_t(y / float(of)), 0, 0, 900, 0, true, index});
    b.wake = tick;
    if (std::find(h.kept.begin(), h.kept.end(), n) == h.kept.end()) h.kept.push_back(n);
    events.push_back({tick, b.name + " stays in hand", n});
    return true;
}

int Battle::postpone(int index, int minutes) {
    int first = INT32_MAX;
    Headquarters& h = headquarters[size_t(index)];
    auto next = [&](const Battalion& b, size_t q) { return b.plan[q].by == index && b.plan[q].mission == Mission::Attack && b.plan[q].start > tick && (int(q) > b.task || b.phase == Forming); };
    for (int n : h.battalions) { const Battalion& b = battalions[size_t(n)]; if (!b.held) for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) if (next(b, q)) first = std::min(first, b.plan[q].start); }
    if (first == INT32_MAX) return -1;
    std::vector<std::pair<int32_t, int32_t>> marks;
    for (int n : h.battalions) {
        Battalion& b = battalions[size_t(n)];
        if (b.held) continue;
        for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) if (b.plan[q].by == index && b.plan[q].start > tick) {
            Task& t = b.plan[q];
            if (next(b, q) && t.start < first + 60) marks.push_back({t.x, t.y});
            t.start += minutes;
            if (t.end) t.end += minutes;
        }
    }
    for (FireTask& f : fires) if (f.side == h.side && f.start > tick && f.start < first + 60) f.start += minutes, f.end += minutes;
    // The guns meanwhile: on whoever is known at the places it goes against, else on the places.
    std::vector<std::pair<int32_t, int32_t>> at;
    for (const Company& e : companies) if (e.side != h.side && !e.gone() && e.knownTick >= 0 && tick - e.knownTick < 120)
        if (std::any_of(marks.begin(), marks.end(), [&](auto& m) { return std::hypot(float(e.knownX / 10 - m.first), float(e.knownY / 10 - m.second)) < 700; })) at.push_back({e.knownX / 10, e.knownY / 10});
    std::sort(at.begin(), at.end());
    if (at.empty()) at = marks;
    for (auto [x, y] : at) fires.push_back({h.side, tick + 10, first + minutes, x, y});
    return first + minutes;
}
}  // namespace sim
