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
constexpr int kAgain = 30, kStay = 180;                        // minutes: until it looks again; whom one sent to close a gap or to hold a place stays there
constexpr int kThick = 5;                                       // companies seen within kClose metres of one place: that is worth every gun in reach
constexpr float kClose = 380;
constexpr float kQuiet = 2500;                                  // metres: nobody known so near in the last two hours: a battalion in the line can be spared, one of three
enum Phase { Forming, Attacking, PullingBack, Gathering, Holding };      // of command.cpp
// Out of whatever its staff weighs or is about to tell. But when a line is given up everybody in it goes.
void unplan(Headquarters& h, int n) { for (Option& o : h.options) if (o.name != "fall back to the next line") std::erase_if(o.tasks, [&](auto& t) { return t.first == n; }); }
}  // namespace

// The interface asks these of a copy that has never been stepped: they read the companies themselves and none of the lists of the minute.
bool Battle::told(int n) const {
    const Battalion& b = battalions[size_t(n)];
    for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) {
        const Task& t = b.plan[q];
        if (!t.his) continue;
        if (int(q) > b.task) return true;
        if (t.mission == Mission::Attack ? b.phase == Attacking || (b.phase == Forming && tick < t.end) : t.end > tick) return true;
        if (t.mission == Mission::Withdraw) for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c) && (tick < t.start + 10 || !c.path.empty())) return true;
    }
    return false;
}
bool Battle::plans(int n) const {
    const Battalion& b = battalions[size_t(n)];
    if (b.held || told(n)) return false;
    return b.hq < 0 || std::find(headquarters[size_t(b.hq)].kept.begin(), headquarters[size_t(b.hq)].kept.end(), n) == headquarters[size_t(b.hq)].kept.end();
}
Battle::Duty Battle::duty(int n) const {
    const Battalion& b = battalions[size_t(n)];
    int able = 0, his = 0, fit = 0;
    bool foe = false;
    for (int i : b.companies) {
        const Company& c = companies[size_t(i)];
        if (!effective(c)) continue;
        ++able;
        if (c.held) { ++his; continue; }
        fit += c.cohesion > 700 && c.fatigue < 500 && share(c) > 0.5f;
        for (const Company& e : companies) if (e.side != b.side && !foe && effective(e) && e.knownTick >= 0 && tick - e.knownTick < 15) foe = std::hypot(float(e.knownX - c.x), float(e.knownY - c.y)) < 8000;
    }
    if (!able) return Duty::Gone;
    if (b.held || b.arrives >= 0 || his == able) return Duty::His;
    const Task* now = b.task >= 0 && size_t(b.task) < b.plan.size() ? &b.plan[size_t(b.task)] : nullptr;
    if (foe || (now && now->mission == Mission::Attack && b.phase == Attacking)) return Duty::Fighting;
    if (told(n)) return Duty::Told;
    for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) {
        const Task& t = b.plan[q];
        const bool on = int(q) == b.task;
        if (t.mission == Mission::Attack ? on ? b.phase == Forming && tick < t.end : t.start < tick + 90 : t.go && t.end > tick) return Duty::Sent;
    }
    if ((b.taken >= 0 && tick - b.taken < 180) || (b.stopped >= 0 && tick - b.stopped < 300) || fit < std::max(1, std::min(2, int(b.companies.size())))) return Duty::Spent;
    if (b.hq < 0) return Duty::Free;
    const Headquarters& h = headquarters[size_t(b.hq)];
    if (std::find(h.kept.begin(), h.kept.end(), n) != h.kept.end()) return Duty::Kept;
    return h.mission != Mission::Attack && !(now && now->mission == Mission::Reserve) ? Duty::Line : Duty::Free;
}

std::vector<int> Battle::inHand(int index, bool his) const {
    const Headquarters& h = headquarters[size_t(index)];
    std::vector<int> out, spare;
    int front = 0;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        if (const Branch k = branchOf(*this, b); !(k == Branch::Tank || foot(k))) continue;
        const Duty d = duty(n);
        if (d == Duty::Free || (his && d == Duty::Kept)) out.push_back(n);
        front += h.mission != Mission::Attack && d != Duty::Gone && d != Duty::Free && d != Duty::Kept;
        if (d != Duty::Line) continue;
        bool quiet = true;
        for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c)) for (const Company& e : companies) if (e.side != h.side && !e.gone() && e.knownTick >= 0 && tick - e.knownTick < 120) quiet &= std::hypot(float(e.knownX - c.x), float(e.knownY - c.y)) >= kQuiet * 10;
        if (quiet) spare.push_back(n);
    }
    // Whoever lies in the line stays in it, but where nobody has shown himself for two hours one battalion of three can be spared.
    if (int(spare.size()) > front / 3) spare.resize(size_t(front / 3));
    if (h.stands) spare.clear();
    out.insert(out.end(), spare.begin(), spare.end());
    return out;
}
int Battle::tooNear(Side side, int32_t x, int32_t y) const {
    for (size_t i = 0; i < companies.size(); ++i) if (const Company& c = companies[i]; c.side == side && !c.gone() && std::abs(c.x - x * 10) <= 3000 && std::abs(c.y - y * 10) <= 3000) return int(i);
    return -1;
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
        if (!k) continue;
        m.x /= float(k), m.y /= float(k), men.push_back(m);
    }
    if (men.empty()) return out;
    // What has been seen of him within twenty minutes. Whoever sees a man clearly sees whether he lies pinned and whether he has dug himself in; of the rest a staff thinks as in its plans.
    struct Foe { float x, y, w, all; uint32_t id; bool ran, dug; };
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
        foes.push_back({float(e.knownX) / 10, float(e.knownY) / 10, all * (1 + dug / 700) * (e.knownWorks ? 3.0f : 1.0f) * (shaken ? kShaken : clear && dug < 150 && h.mission != Mission::Attack ? kNew : 1.0f), all, e.id, shaken, clear && e.dug > 300});
    }
    if (foes.empty()) return out;
    std::sort(foes.begin(), foes.end(), [](const Foe& a, const Foe& b) { return a.id < b.id; });
    // Places of a line that is held, where one of ours has run and he is near: nobody stands there now. Whoever attacks has no line, and the men who ran from before a trench have left no gap.
    auto open = [&](const Foe& e) {
        if (h.mission == Mission::Attack) return false;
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
        const bool gap = open(e), calm = h.calm > tick;
        float w = 0, all = 0, shaken = 0;
        for (const Foe& f : foes) if (std::hypot(f.x - e.x, f.y - e.y) < kRound) w += f.w, all += f.all, shaken += f.ran ? f.all : 0;
        std::vector<Man> by = men;
        std::erase_if(by, [&](const Man& m) { return std::hypot(m.x - e.x, m.y - e.y) > kReach; });
        if (by.empty()) continue;
        std::stable_sort(by.begin(), by.end(), [&](const Man& a, const Man& b) { return std::hypot(a.x - e.x, a.y - e.y) < std::hypot(b.x - e.x, b.y - e.y); });
        if (gap) if (const float d = std::hypot(by[0].x - e.x, by[0].y - e.y); d < least) least = d, hole = &e, block = {by[0]};
        if (calm || (!gap && shaken * 2 < all)) continue;                 // he stands, and ours stand before him: that is for the staff to think about
        float mine = 0;
        size_t k = 0;
        while (k < by.size() && k < 3 && mine < kOdds * w) mine += by[k++].w;
        if (mine < kOdds * w || all <= most) continue;
        by.resize(k), most = all, best = &e, go = by;
    }
    if (best) {
        out.kind = hole == best ? Chance::Gap : Chance::Spent, out.dug = best->dug && hole != best, out.x = int32_t(best->x), out.y = int32_t(best->y);
        for (const Man& m : go) out.who.push_back(m.n), out.at = std::max(out.at, tick + kWord + int(std::max(0.0f, std::hypot(m.x - best->x, m.y - best->y) - 900) / m.pace));
    } else if (hole) {
        const Man& m = block[0];
        const float dx = float(h.goalX) - hole->x, dy = float(h.goalY) - hole->y, l = std::hypot(dx, dy) + 1, off = std::min(600.0f, l);
        out.kind = Chance::Close, out.x = int32_t(hole->x + dx / l * off), out.y = int32_t(hole->y + dy / l * off), out.who = {m.n};
        out.at = tick + kWord + int(std::hypot(m.x - float(out.x), m.y - float(out.y)) / m.pace);
    }
    return out;
}

std::vector<int> Battle::seize(int index, const Chance& c, bool his) {
    Headquarters& h = headquarters[size_t(index)];
    std::vector<int> go;
    for (int n : c.who) if (const Duty d = duty(n); d == Duty::Free || d == Duty::Line || (his && d == Duty::Kept)) go.push_back(n);
    for (size_t k = 0; k < go.size(); ++k) {
        const int n = go[k];
        Battalion& b = battalions[size_t(n)];
        const Task was = b.task >= 0 && size_t(b.task) < b.plan.size() ? b.plan[size_t(b.task)] : Task{};
        for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (b.plan[q].by == index || b.plan[q].start >= tick) b.plan.erase(b.plan.begin() + long(q));
        unplan(h, n);                                           // what its staff was about to tell it is out of date
        b.wake = tick, std::erase(h.kept, n);                   // it is spent now
        const char* what = c.kind == Chance::Close ? " closes the gap" : c.kind == Chance::Gap ? " goes into the gap" : c.dug ? " goes at them while they lie pinned" : " goes at them while they lie stopped";
        events.push_back({tick, b.name + what, n, -1, -1, c.x, c.y});
        // Where it belongs when that is over: its own stretch of the line, or behind it as the reserve it was.
        Task home{0, Mission::Reserve, h.goalX, h.goalY, 0, 0, 1200, 0, true, index};
        if (b.task >= 0 && (was.mission == Mission::Hold || was.mission == Mission::Reserve)) home = was, home.go = true, home.by = index, home.end = 0;
        home.home = true, home.his = false;
        if (c.kind == Chance::Close) {
            b.plan.push_back({tick + kWord, h.mission == Mission::Attack ? Mission::Reserve : Mission::Hold, c.x, c.y, 0, 0, 1000, tick + kStay, true, index, 0, false, his});
            if (h.mission != Mission::Attack) home.start = tick + kStay, b.plan.push_back(home);
            continue;
        }
        float x = 0, y = 0;
        int of = 0;
        for (int i : b.companies) if (const Company& q = companies[size_t(i)]; effective(q)) x += float(q.x) / 10, y += float(q.y) / 10, ++of;
        x /= float(of), y /= float(of);                         // whoever is on duty has somebody
        const float dx = float(c.x) - x, dy = float(c.y) - y, l = std::hypot(dx, dy) + 1, side = (float(k) - float(go.size() - 1) / 2) * 600, back = std::min(l, 900.0f);
        const int32_t tx = int32_t(float(c.x) - dy / l * side), ty = int32_t(float(c.y) + dx / l * side), fx = int32_t(float(tx) - dx / l * back), fy = int32_t(float(ty) - dy / l * back);
        const bool men = foot(branchOf(*this, b));
        const int T = tick + kWord + int(std::max(0.0f, l - back) / (men ? 75.0f : 140.0f));
        b.plan.push_back({T, Mission::Attack, tx, ty, fx, fy, 700, T + 75, false, index, men ? 2 * dear(*this, b) : 0, true, his});
        if (h.mission == Mission::Attack) continue;
        home.start = T + 80, b.plan.push_back(home);
    }
    homes(index);                                               // the line may have been given up since
    h.quick = tick + kAgain;
    return go;
}

// And where he does not stand thick the guns are not silent for all that: on whoever has been seen nearest to our men, one place after another, as long as they have two thirds of their shells. The rest is for when he comes.
// Whoever calls for them meanwhile gets them; only what is firm, or what the player has ordered, holds them to one place.
void Battle::busy(int index) {
    const Headquarters& h = headquarters[size_t(index)];
    if (std::any_of(fires.begin(), fires.end(), [&](const FireTask& f) { return f.side == h.side && (f.by == index || f.his || f.firm) && !f.smoke && f.end > tick; })) return;
    int full = 0, left = 0;
    std::vector<const Company*> guns, men;
    for (int n : h.battalions) for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; effective(c)) {
        if (types[c.type].branch != Branch::Artillery) { men.push_back(&c); continue; }
        if (c.arms[0] <= 0 || !laid(c)) continue;
        full += capacity(c, 0) + 1000, left += c.ammo[0] + c.reserve, guns.push_back(&c);
    }
    if (guns.empty() || left * 3 < full * 2) return;
    const Company* mark = nullptr;
    float least = 40000;                                        // decimetres
    for (int j : work_.known) if (const Company& e = companies[size_t(j)]; e.side != h.side && !e.gone() && !(e.knownAs >= 0 && armoured(e)) && e.seen >= 600 && tick - e.knownTick <= 15 && tooNear(h.side, e.knownX / 10, e.knownY / 10) < 0) {
        float d = 1e9f;
        for (const Company* c : men) d = std::min(d, std::hypot(float(c->x - e.knownX), float(c->y - e.knownY)));
        if (d < least || (d == least && mark && e.id < mark->id)) least = d, mark = &e;
    }
    if (!mark || std::none_of(guns.begin(), guns.end(), [&](const Company* c) { return std::hypot(float(c->x - mark->knownX), float(c->y - mark->knownY)) < 10 * float(weapons[types[c->type].group[0].weapon].range); })) return;
    fires.push_back({h.side, tick + 8, tick + 23, mark->knownX / 10, mark->knownY / 10, false, index});
}

// Every five minutes, for a staff that leads. What the player keeps in his own hand it leaves there: he is asked.
void Battle::reserves(int index) {
    Headquarters& h = headquarters[size_t(index)];
    if (tick < h.quick) return;
    h.quick = tick + 5;
    barrage(index);
    const std::vector<int> who = inHand(index);
    if (who.empty()) return;
    if (const Chance c = chance(index, who); c.kind) seize(index, c);
}

// Where he stands thick, in the open or before our line, every gun that reaches him, for a quarter of an hour: a regiment that goes in with all its battalions on one road is a mark no battery misses.
void Battle::barrage(int index) {
    const Headquarters& h = headquarters[size_t(index)];
    if (h.step == Headquarters::Leaving) return;
    // A battery that they have found and hit goes somewhere else: limbering up, the way, and laying anew cost it the better part of an hour. So nobody fires all day from one place at an enemy who has guns.
    for (int n : h.battalions) if (!battalions[size_t(n)].held) {
        bool goes = false;
        for (int i : battalions[size_t(n)].companies) if (Company& c = companies[size_t(i)]; types[c.type].branch == Branch::Artillery && c.state == State::Ready && !c.held && c.path.empty() && c.loud >= 15 && c.suppression > 350) backToCover(i), c.loud = 0, goes = true;
        if (goes) say(battalions[size_t(n)].name + " changes position under their fire", n);
    }
    struct Man { float x, y; uint32_t id; };
    std::vector<Man> all;
    for (const Company& e : companies) if (e.side != h.side && effective(e) && !armoured(e) && e.seen >= 600 && e.knownTick >= 0 && tick - e.knownTick <= 5 && e.dug < 300 && !e.works) all.push_back({float(e.knownX) / 10, float(e.knownY) / 10, e.id});
    if (int(all.size()) < kThick) return busy(index);
    std::sort(all.begin(), all.end(), [](const Man& a, const Man& b) { return a.id < b.id; });
    int most = 0;
    float bx = 0, by = 0;
    for (const Man& e : all) {
        int n = 0;
        float x = 0, y = 0;
        for (const Man& f : all) if (std::hypot(f.x - e.x, f.y - e.y) < kClose) ++n, x += f.x, y += f.y;
        if (n > most) most = n, bx = x / float(n), by = y / float(n);
    }
    if (most < kThick) return busy(index);
    if (std::hypot(bx - float(h.goalX), by - float(h.goalY)) > 8000) return;
    for (const FireTask& f : fires) if (f.side == h.side && !f.smoke && f.end > tick && std::hypot(float(f.x) - bx, float(f.y) - by) < 900) return;       // somebody has asked for it
    if (nearby(int32_t(bx * 10), int32_t(by * 10), 3300, 3300, [&](int, const Quick& q) { return q.side == uint8_t(h.side) && !(q.flags & fGone); })) return;
    int guns = 0;
    for (int n : h.battalions) for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; types[c.type].branch == Branch::Artillery && effective(c) && laid(c) && c.arms[0] > 0 && c.ammo[0] > 100) guns += std::hypot(float(c.x) / 10 - bx, float(c.y) / 10 - by) < float(weapons[types[c.type].group[0].weapon].range);
    if (!guns) return;
    fires.push_back({h.side, tick + 8, tick + 23, int32_t(bx), int32_t(by), false, index, false, true});
    events.push_back({tick, h.name + ": all guns on their thickest mass", -1, -1, int(h.side), int32_t(bx), int32_t(by)});
}

// ---- What the player says to a staff -------------------------------------------------------------------------------
void Battle::stand(int index, bool yes) {
    Headquarters& h = headquarters[size_t(index)];
    if (h.stands == yes) return;
    h.stands = yes;
    if (yes) {
        // No step back: neither the one that is being weighed, nor the one on its way down, nor what has not begun of the last.
        h.wish = -1;
        const bool had = std::erase_if(h.options, [](const Option& o) { return o.name == "fall back to the next line"; });
        if (h.step == Headquarters::Weighing || (had && h.step == Headquarters::Telling)) h.step = Headquarters::Watching, h.study = {}, h.options.clear(), h.look = tick + 1, h.decided = -1;
        bool off = false, gone = false;
        std::vector<int> out;
        // Once the first have gone the others follow them, and it is the next line that is held: half of a division in each of two is held nowhere.
        for (int n : h.battalions) {
            const Battalion& b = battalions[size_t(n)];
            gone |= b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission == Mission::Withdraw && !b.plan[size_t(b.task)].home && b.plan[size_t(b.task)].by == index;
        }
        for (int n : h.battalions) {
            Battalion& b = battalions[size_t(n)];
            for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (Task& t = b.plan[q]; t.mission == Mission::Withdraw && t.by == index) {
                off = true;
                if (gone) continue;
                if (b.plan[size_t(std::max(0, b.task))].mission == Mission::Attack) t.home = t.go = true, t.his = false, t.mission = Mission::Hold, out.push_back(n); else b.plan.erase(b.plan.begin() + long(q));      // who is out before the line still has to come back into it
            }
        }
        if (off && !gone && h.line > 0) --h.line;
        if (off) homes(index);
    }
    events.push_back({tick, h.name + (yes ? " holds at all costs" : " may fall back again"), -1, -1, int(h.side), h.goalX, h.goalY});
}
void Battle::homes(int index) {
    const Headquarters& h = headquarters[size_t(index)];
    if (h.lines.empty()) return;
    const Line& l = h.lines[size_t(std::min<int>(h.line, int(h.lines.size()) - 1))];
    const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0);
    auto belongs = [&](Task& t) {                               // to the nearest place of the line that holds now
        const float k = std::clamp((float(t.x - l.x0) * dx + float(t.y - l.y0) * dy) / (dx * dx + dy * dy + 1), 0.0f, 1.0f);
        t.x = l.x0 + int32_t(dx * k), t.y = l.y0 + int32_t(dy * k);
    };
    for (int n : h.battalions) {
        Battalion& b = battalions[size_t(n)];
        if (b.held || b.plan.empty()) continue;
        for (size_t q = size_t(std::max(0, b.task + 1)); q < b.plan.size(); ++q) if (Task& t = b.plan[q]; !t.his && !t.end && t.mission == Mission::Hold) belongs(t);
        // And whoever stands there and has not been told to go, because all of it has run just now: when it has pulled itself together it belongs to the new line too.
        if (const Task t = b.plan.back(); int(b.plan.size()) == b.task + 1 && !t.his && !t.end && t.mission == Mission::Hold) {
            Task home = t;
            home.start = tick, home.go = home.home = true, home.by = index, belongs(home);
            if (std::hypot(float(home.x - t.x), float(home.y - t.y)) > 300) b.plan.push_back(home), b.wake = tick;
        }
    }
}
void Battle::keep(int index, std::vector<int> who) {
    Headquarters& h = headquarters[size_t(index)];
    std::erase_if(who, [&](int n) { return std::find(h.battalions.begin(), h.battalions.end(), n) == h.battalions.end() || told(n) || battalions[size_t(n)].held; });
    for (int n : who) {
        unplan(h, n);
        for (Task& t : battalions[size_t(n)].plan) t.his = false;       // what he told it before is done
        Battalion& b = battalions[size_t(n)];                   // nor does it go to what its staff has laid on for tomorrow
        for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (b.plan[q].by == index && !b.plan[q].home && b.plan[q].mission != Mission::Withdraw) b.plan.erase(b.plan.begin() + long(q));
    }
    h.kept = std::move(who);
}

bool Battle::breakOff(int index, int minutes) {
    Headquarters& h = headquarters[size_t(index)];
    bool any = h.step == Headquarters::Weighing || h.step == Headquarters::Telling;
    for (int n : h.battalions) {
        Battalion& b = battalions[size_t(n)];
        if (b.held) continue;
        const bool on = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission == Mission::Attack && b.phase < Holding;
        for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (Task& t = b.plan[q]; t.by == index) {
            any |= t.mission == Mission::Attack;
            if (t.home && b.task >= 0 && b.plan[size_t(b.task)].mission == Mission::Attack) t.start = std::min(t.start, tick + (b.phase < Holding ? b.phase == Attacking ? 45 : 0 : INT32_MAX / 2));       // out of where it has got to at its own hour
            else if (t.mission == Mission::Attack || !(t.his || t.home || t.mission == Mission::Withdraw || t.mission == Mission::Hold)) b.plan.erase(b.plan.begin() + long(q));        // whom he has sent to hold a place goes on
        }
        if (!on) continue;
        any = true;
        const Task t = b.plan[size_t(b.task)];
        if (b.phase == Attacking) {
            b.stopped = tick, say(b.name + " breaks off", n);
            for (int i : b.companies) if (effective(companies[size_t(i)]) && !companies[size_t(i)].held) order(i, Order::FallBack, t.fromX, t.fromY, b.delay / 2);
        }
        b.plan[size_t(b.task)].end = tick, b.plan[size_t(b.task)].his = false, b.phase = b.phase == Attacking ? PullingBack : b.phase, b.since = tick, b.wake = tick;
    }
    std::erase_if(fires, [&](const FireTask& f) { return f.side == h.side && f.by == index && (f.his || f.start > tick); });        // the forty minutes before an attack end with it; the shoots he has asked for by themselves (by -1) fall
    h.study = {}, h.options.clear(), h.calm = tick + minutes, h.decided = -1;
    if (h.step != Headquarters::Leaving) h.step = Headquarters::Watching;
    h.look = tick + 1;
    return any;
}

Sent Battle::sendIn(int index, int32_t x, int32_t y, int only) {
    std::vector<int> all = inHand(index, true);
    if (only >= 0) std::erase_if(all, [&](int n) { return n != only; });
    Sent out;
    float least = 1e9f, most = 0;
    for (int n : all) for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; effective(c)) if (const float d = std::hypot(float(c.x) / 10 - float(x), float(c.y) / 10 - float(y)); d < least) least = d, out.battalion = n;
    if (out.battalion < 0) return out;
    Battalion& b = battalions[size_t(out.battalion)];
    for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c)) most = std::max(most, std::hypot(float(c.x) / 10 - float(x), float(c.y) / 10 - float(y)));       // there is who is there with its last company
    bool foe = false;
    for (const Company& e : companies) if (e.side != b.side && !e.gone() && e.knownTick >= 0 && tick - e.knownTick < 120) foe |= std::hypot(float(e.knownX) / 10 - float(x), float(e.knownY) / 10 - float(y)) < 900;
    Chance c;
    c.kind = foe ? Chance::Spent : Chance::Close, c.x = x, c.y = y, c.who = {out.battalion};
    const size_t was = events.size();
    if (seize(index, c, true).empty()) return {};
    events.resize(was), events.push_back({tick, b.name + (foe ? " is sent in" : " is sent forward"), out.battalion, -1, -1, x, y});
    out.attacks = foe, out.at = tick + kWord + b.delay + int(most / 70);
    for (const Task& t : b.plan) if (foe && t.his && t.mission == Mission::Attack) out.at = t.start;
    return out;
}

bool Battle::callBack(int index, int n) {
    Headquarters& h = headquarters[size_t(index)];
    Battalion& b = battalions[size_t(n)];
    const Duty d = duty(n);
    if (b.hq != index || d == Duty::Gone || d == Duty::His) return false;
    for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) if (b.plan[q].his && b.plan[q].mission == Mission::Withdraw && !b.plan[q].home && told(n)) return false;       // it goes back with its line, as he has ordered
    const bool any = b.task >= 0 && size_t(b.task) < b.plan.size();
    const bool on = any && b.plan[size_t(b.task)].by == index && (b.plan[size_t(b.task)].his || b.plan[size_t(b.task)].mission == Mission::Attack || (b.plan[size_t(b.task)].go && b.plan[size_t(b.task)].end > 0)) && b.plan[size_t(b.task)].mission != Mission::Support;
    if (on && b.plan[size_t(b.task)].mission == Mission::Attack && b.phase == Attacking) return false;       // too late
    bool home = false;
    for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (Task& t = b.plan[q]; t.by == index && (t.home || t.mission != Mission::Withdraw)) {      // the way back to the next line it goes all the same
        if (on && t.home) t.start = tick, t.his = false, home = true;          // it has set out: back to its own place
        else b.plan.erase(b.plan.begin() + long(q));
    }
    unplan(h, n);
    if (on) b.plan[size_t(b.task)].his = false, b.plan[size_t(b.task)].end = tick;
    float x = 0, y = 0;
    int of = 0;
    for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c)) x += float(c.x) / 10, y += float(c.y) / 10, ++of;
    homes(index);
    if (on && !home) b.plan.push_back({tick, Mission::Reserve, int32_t(x / float(of)), int32_t(y / float(of)), 0, 0, 900, 0, true, index});
    b.wake = tick;
    if (std::find(h.kept.begin(), h.kept.end(), n) == h.kept.end()) h.kept.push_back(n);
    events.push_back({tick, b.name + " stays in reserve", n});
    // The guns that were to fire until its attack goes in: not for an attack that nobody makes.
    std::erase_if(fires, [&](const FireTask& f) {
        if (f.side != h.side || f.by != index || !f.his) return false;
        for (int k : h.battalions) for (size_t q = size_t(std::max(0, battalions[size_t(k)].task)); q < battalions[size_t(k)].plan.size(); ++q)
            if (const Task& t = battalions[size_t(k)].plan[q]; t.mission == Mission::Attack && t.end > tick && (int(q) > battalions[size_t(k)].task || battalions[size_t(k)].phase < PullingBack) && std::hypot(float(t.x - f.x), float(t.y - f.y)) < 1500) return false;
        return true;
    });
    return true;
}

int Battle::postpone(int index, int minutes, const std::vector<int>& who) {
    int first = INT32_MAX;
    Headquarters& h = headquarters[size_t(index)];
    std::vector<std::pair<int32_t, int32_t>> marks;
    auto next = [&](const Battalion& b) { for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) if (b.plan[q].by == index && b.plan[q].mission == Mission::Attack && b.plan[q].start > tick && (int(q) > b.task || b.phase == Forming)) return int(q); return -1; };
    for (int n : who) if (const Battalion& b = battalions[size_t(n)]; !b.held && b.hq == index) if (const int q = next(b); q >= 0) first = std::min(first, b.plan[size_t(q)].start), marks.push_back({b.plan[size_t(q)].x, b.plan[size_t(q)].y});
    if (marks.empty()) return -1;
    auto near = [&](int32_t x, int32_t y, float m) { return std::any_of(marks.begin(), marks.end(), [&](auto& k) { return std::hypot(float(x - k.first), float(y - k.second)) < m; }); };
    for (int n : who) if (Battalion& b = battalions[size_t(n)]; !b.held && b.hq == index) if (const int from = next(b); from >= 0) for (size_t q = size_t(from); q < b.plan.size(); ++q) if (b.plan[q].by == index) {
        Task& t = b.plan[q];
        t.start += minutes, t.his |= t.mission == Mission::Attack, std::erase(h.kept, n);           // the hour is his now
        if (t.end) t.end += minutes;
    }
    for (FireTask& f : fires) if (f.by == index && !f.his && f.start > tick && f.start < first + 60 && near(f.x, f.y, 2500)) f.start += minutes, f.end += minutes;
    // The guns meanwhile: on whoever is known at the places it goes against, else on the places.
    std::vector<std::pair<int32_t, int32_t>> at;
    for (const Company& e : companies) if (e.side != h.side && !e.gone() && e.knownTick >= 0 && tick - e.knownTick < 120 && near(e.knownX / 10, e.knownY / 10, 700)) at.push_back({e.knownX / 10, e.knownY / 10});
    std::sort(at.begin(), at.end());
    if (at.empty()) at = marks;
    for (auto [x, y] : at) fires.push_back({h.side, tick + 10, first + minutes, x, y, false, index, true});
    return first + minutes;
}
}  // namespace sim
