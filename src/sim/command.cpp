// What headquarters do. A battalion follows the lines of its plan with a few drills: form up, attack two companies
// up, press on or give up, pull back, gather, and try again if there is time.
#include "sim.hpp"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace sim {
namespace { 
enum Phase { Forming, Attacking, PullingBack, Gathering, Holding };
constexpr int kAttack = 105;                                    // an attack is not broken off for the hour alone before that. Ours
constexpr int kFormUp = 45;                                     // minutes given to form up before an attack
}

// Enough left to shoot with for a quarter of an hour of attack.
static bool armed(const Company& c) {
    if (c.vehiclesRunning()) return c.ammo[0] >= 100;
    for (int g = 0; g < kGroups; ++g) if (c.arms[g] > 0 && c.ammo[g] >= 100) return true;
    return false;
}

bool Battle::effective(const Company& c) const {
    return c.state == State::Ready || c.state == State::Stalled;
}

// Is there an enemy we know of, still fit to fight, this close?
bool Battle::known(Side side, int32_t x, int32_t y, int reach) const {
    return nearby(x * 10, y * 10, reach * 10 - 1, reach * 10 - 1, [&](int, const Quick& e) { return e.side != uint8_t(side) && e.flags & fEffective && e.seen >= 300; });
}

// Is anybody believed within an attack's reach of this place: reported, or expected by the staff above it?
bool Battle::expected(const Battalion& b, int32_t x, int32_t y) const {
    for (int j : work_.known) if (const Company& e = companies[size_t(j)]; e.side != b.side && e.knownTick >= 0 && std::hypot(float(e.knownX) / 10 - float(x), float(e.knownY) / 10 - float(y)) < 900) return true;
    if (b.hq >= 0) for (const Guess& g : headquarters[size_t(b.hq)].guesses) if (!g.dropped && std::hypot(float(g.x - x), float(g.y - y)) < 900) return true;
    return false;
}

// Lay the battalion out around a point: companies in line across the front, or two up and the rest behind.
void Battle::place(Battalion& b, int32_t x, int32_t y, int width, Order o, int delay, bool twoUp) {
    float fx = float(b.faceX) / 1000, fy = float(b.faceY) / 1000;
    std::vector<int> go;
    for (int i : b.companies) if (effective(companies[size_t(i)])) go.push_back(i);
    // The strongest lead.
    std::stable_sort(go.begin(), go.end(), [&](int a, int c) { return companies[size_t(a)].cohesion / 100 > companies[size_t(c)].cohesion / 100; });
    int n = int(go.size()), up = twoUp ? std::min(2, n) : n;
    for (int k = 0; k < n; ++k) {
        int row = twoUp ? k / 2 : 0, in = twoUp ? std::min(2, n - row * 2) : up, col = twoUp ? k % 2 : k;
        float side = in > 1 ? (float(col) / float(in - 1) - 0.5f) * float(width) * (twoUp ? 0.55f : 0.9f) : 0, back = float(row) * 450;
        order(go[size_t(k)], o, x + int32_t(fy * side - fx * back), y + int32_t(-fx * side - fy * back), delay);
    }
}

void Battle::run(Battalion& b, int index) {
    // The newest line of the plan whose time has come.
    for (Trigger& t : b.triggers) {
        if (t.used) continue;
        if (!known(b.side, t.x, t.y, t.reach)) continue;
        t.used = true;
        Task k = t.then;
        k.start = tick, b.plan.insert(b.plan.begin() + (b.task + 1), k);
        say(b.name + " is committed", index);
    }
    int next = b.task;
    auto due = [&](const Task& k) { return k.start - (k.mission == Mission::Attack ? kFormUp : 0) <= tick; };     // time to form up
    while (next + 1 < int(b.plan.size()) && due(b.plan[size_t(next + 1)])) ++next;
    // In the middle of an assault nobody turns to what comes after it: that is for when the place is taken. A staff's orders only; the player's come when he says.
    if (next != b.task && b.task >= 0 && b.phase == Attacking) if (const Task &now = b.plan[size_t(b.task)], &then = b.plan[size_t(next)]; now.mission == Mission::Attack && now.by >= 0 && then.by == now.by && tick <= std::max(now.end, b.since + kAttack)) next = b.task;
    if (next != b.task) {
        b.task = next, b.heart = 0, b.phase = Forming, b.since = tick, b.tries = 0;
        const Task& t = b.plan[size_t(next)];
        if (t.mission == Mission::Attack) {
            float dx = float(t.x - t.fromX), dy = float(t.y - t.fromY), l = std::sqrt(dx * dx + dy * dy) + 1;
            b.faceX = int32_t(dx / l * 1000), b.faceY = int32_t(dy / l * 1000);
            place(b, t.fromX, t.fromY, t.width, Order::Move, b.delay, true);
        } else if (t.mission == Mission::Scout) {
            float dx = float(t.x - b.rallyX), dy = float(t.y - b.rallyY), l = std::sqrt(dx * dx + dy * dy) + 1;
            b.faceX = int32_t(dx / l * 1000), b.faceY = int32_t(dy / l * 1000);
            place(b, t.x, t.y, t.width, Order::Move, b.delay, false);
        } else if (t.mission == Mission::Withdraw) place(b, t.x, t.y, t.width, Order::FallBack, b.delay, false);
        else if ((next > 0 && t.mission != Mission::Support) || t.go) place(b, t.x, t.y, t.width, Order::Move, b.delay, false);
    }
    if (b.task < 0) return;
    const Task& t = b.plan[size_t(b.task)];
    int fit = 0, whole = 0, arrived = 0, there = 0;
    float heart = 0, filled = 0;
    int men = 0;
    bool tanks = false;
    for (int i : b.companies) {
        const Company& c = companies[size_t(i)];
        if (c.gone()) continue;
        men += c.men;
        filled += c.reserve > 0 ? float(c.ammo[c.vehiclesRunning() ? 0 : 1]) / float(std::max(1, capacity(c, c.vehiclesRunning() ? 0 : 1))) : 1;
        ++whole, heart += c.cohesion, tanks |= types[c.type].branch == Branch::Tank;
        if (effective(c)) fit += (c.state == State::Ready || c.cohesion > 640) && armed(c), arrived += c.path.empty();
        if (std::abs(c.x / 10 - t.x) < 350 && std::abs(c.y / 10 - t.y) < 350 && effective(c)) ++there;
    }
    if (!whole) return;
    heart /= float(whole);

    if (t.mission == Mission::Scout) {                          // look, and come away once they shoot
        for (int i : b.companies) {
            Company& c = companies[size_t(i)];
            if (c.gone() || c.order != Order::Move || (c.suppression < 250 && c.cohesion > 750 && tick < t.end)) continue;
            order(i, Order::FallBack, b.rallyX, b.rallyY, 1);
        }
        if (tick >= t.end) b.phase = Holding;
        return;
    }
    // Nobody lies under fire who has nothing to do there: reserves, and those who are forming up or gathering, slip back behind
    // the next wood, house or fold of the ground, unless they have dug themselves in.
    if (t.mission == Mission::Reserve || (t.mission == Mission::Attack && (b.phase == Forming || b.phase == Gathering))) for (int i : b.companies) {
        const Company& c = companies[size_t(i)];
        if (c.state == State::Ready && c.order != Order::FallBack && c.suppression >= 250 && c.dug < 300 && c.word == Word::None && !armoured(c)) backToCover(i);
    }
    if (t.mission != Mission::Attack) {
        // Men who ran and have pulled themselves together stay where they gathered, and dig in.
        for (int i : b.companies) {
            Company& c = companies[size_t(i)];
            if (c.state == State::Ready && c.path.empty() && c.order != Order::Hold) c.order = Order::Hold;
        }
        return;
    }
    switch (b.phase) {
    case Forming:
        if (tick >= t.end) { b.phase = Holding; break; }
        if (tick < t.start || fit * 2 < whole) break;
        if (tick < t.start + 45 && filled < 0.6f * float(whole)) break;     // nobody goes in again with half-empty racks
        if (arrived >= whole - 1 || tick - b.since > 60) {
            // Nobody is believed there any more: he has gone, or never was. Then it is no assault, and one walks in, ready to meet him.
            if (t.by >= 0 && !expected(b, t.x, t.y)) {
                Task walk{tick, Mission::Reserve, t.x, t.y, 0, 0, t.width, t.his ? tick + 180 : 0, true, t.by, 0, false, t.his};
                b.plan[size_t(b.task)] = walk, b.phase = Holding, b.since = tick, b.tries = 1, b.heart = std::max(1, int(heart));
                say(b.name + " finds the way free and marches", index), place(b, walk.x, walk.y, walk.width, Order::Move, 3, true);
                break;
            }
            b.phase = Attacking, b.since = tick, ++b.tries, b.began = men;
            say(b.name + (b.tries > 1 ? " attacks again" : " attacks"), index);
            place(b, t.x, t.y, t.width, Order::Assault, 3, true);
        }
        break;
    case Attacking: {
        if (there >= std::min(2, whole) && tick - b.since > 5) {
            if (!known(b.side, t.x, t.y, 400)) { b.phase = Holding, b.since = tick, b.heart = int(heart), say(b.name + " takes its objective", index); place(b, t.x, t.y, t.width, Order::Hold, 0, false); break; }
        }
        // The rest pass through those that stopped; a company that recovered goes on.
        for (size_t k = 0; k < b.companies.size(); ++k) {
            Company& c = companies[size_t(b.companies[k])];
            if (c.state != State::Ready || !c.path.empty()) continue;
            if (!armed(c)) { if (c.order != Order::FallBack) order(b.companies[k], Order::FallBack, t.fromX, t.fromY, 0); continue; }      // back for more
            if (std::abs(c.x / 10 - t.x) < 250 && std::abs(c.y / 10 - t.y) < 250) continue;
            int side = (int(k) % 3 - 1) * t.width / 4;
            order(b.companies[k], Order::Assault, t.x + b.faceY * side / 1000, t.y - b.faceX * side / 1000, 2);
        }
        // A staff's attack that set out late, or has far to go, is given its two hours all the same.
        const int until = t.by >= 0 ? std::max(t.end, b.since + kAttack) : t.end;
        const bool dear = t.limit && (b.began - men) * 100 > b.began * t.limit;       // not worth more
        if (fit * 2 < whole || tick > until || dear) {
            b.phase = PullingBack, b.since = tick;
            if (t.by >= 0) {
                Task home;                                      // but its own stretch of the line it goes back to all the same, and at once
                if (int(b.plan.size()) > b.task + 1 && (b.plan.back().home || (keen && b.plan.back().mission == Mission::Withdraw))) home = b.plan.back(), home.home = true, home.start = std::min(home.start, tick + 45);
                while (int(b.plan.size()) > b.task + 1 && b.plan.back().by == t.by) b.plan.pop_back();      // what was to follow had this place for its beginning
                if (home.home) b.plan.push_back(home);
            }
            say(b.name + (tick > until ? " breaks off" : " is stopped and pulls back"), index);
            for (int i : b.companies) if (effective(companies[size_t(i)])) order(i, Order::FallBack, t.fromX, t.fromY, 2);
        }
        break;
    }
    case PullingBack:
        if (tick - b.since > 40) b.phase = Gathering, b.since = tick;
        break;
    case Gathering:
        for (int i : b.companies) { Company& c = companies[size_t(i)]; if (c.state == State::Ready && c.path.empty()) c.order = Order::Hold; }
        if (tick < t.end - 40 && ((heart > 720 && tick - b.since > 20) || tick - b.since > 100) && fit * 2 >= whole)
            b.phase = Forming, b.since = tick, place(b, t.fromX, t.fromY, t.width, Order::Move, b.delay, true);
        break;
    case Holding:                                               // tanks do not hold ground under the fire of guns they cannot find, or with empty racks
        if (b.tries && tanks && (heart < float(b.heart - 60) || (filled < 0.3f * float(whole) && tick - b.since > 10))) {
            b.phase = PullingBack, b.since = tick, say(b.name + " draws back out of the fire", index);
            for (int i : b.companies) if (effective(companies[size_t(i)])) order(i, Order::FallBack, t.fromX, t.fromY, 2);
        }
        break;
    }
}

// An armoured train runs along its line to the place from which it sees most of the enemy, not too near his tanks and
// guns, and leaves for the far end when it has been hurt.
void Battle::train(Company& c) {
    c.moving = false;
    if (rail.size() < 4 || c.gone()) return;
    if (c.wait > 0) { c.wait = int16_t(c.wait - (beat == beats - 1)); return; }
    auto on = [&](float y, float& x) {                          // the line at this northing
        for (size_t k = 0; k + 3 < rail.size(); k += 2) {
            const float y0 = float(rail[k + 1]), y1 = float(rail[k + 3]);
            if ((y - y0) * (y - y1) <= 0 && y0 != y1) { x = float(rail[k]) + float(rail[k + 2] - rail[k]) * (y - y0) / (y1 - y0); return true; }
        }
        return false;
    };
    const float py = float(c.y) / 10, end0 = float(std::min(rail[1], rail[rail.size() - 1])), end1 = float(std::max(rail[1], rail[rail.size() - 1]));
    float want = py;
    if (c.state == State::Withdrawing || c.state == State::Routed) want = py - end0 < end1 - py ? end0 : end1;
    else if (int(c.id % uint32_t(beats)) != beat) want = float(c.goalY) / 10;       // it looks about once a minute
    else {
        struct Foe { float x, y, weight; bool gun; };
        std::vector<Foe> foes;
        nearby(c.x, c.y, 50000, 80000, [&](int, const Quick& e) {
            if (e.side != uint8_t(c.side) && !(e.flags & fGone) && e.seen >= 300) foes.push_back({float(e.x) / 10, float(e.y) / 10, e.flags & fHard ? 1.5f : 1.0f, (e.flags & (fHard | fGuns)) != 0});
            return false;
        });
        std::sort(foes.begin(), foes.end(), [](const Foe& a, const Foe& b) { return std::tie(a.x, a.y) < std::tie(b.x, b.y); });
        float best = 0;
        for (int k = -20; k <= 20 && !foes.empty(); ++k) {      // 300 m, a minute's run, at a time
            const float y = py + float(k) * 300;
            float x, value = 0;
            if (!on(y, x)) continue;
            for (const Foe& f : foes) {
                const float d = std::hypot(f.x - x, f.y - y);
                if (d > 4500) continue;
                value += f.weight * (ground.view(int32_t(x), int32_t(y), int32_t(f.x), int32_t(f.y)) + 0.05f) * (f.gun && d < 500 ? -1.0f : 1000 / (600 + d));
            }
            value *= 1 - 0.02f * float(std::abs(k));            // rather here than far away
            if (value > best) best = value, want = y;
        }
    }
    c.goalY = int32_t(want * 10);
    const float run = 300 / float(beats), ny = py + std::clamp(want - py, -run, run);
    float x;
    if (std::fabs(ny - py) <= 60 / float(beats) || !on(ny, x)) return;
    c.moving = true, c.x = int32_t(x * 10), c.y = int32_t(ny * 10);
}

void Battle::command() {
    Work& w = work_;
    const size_t n = battalions.size();
    w.awake.assign(n, 0), wanted_.clear();
    for (int i : w.active) if (companies[size_t(i)].battalion >= 0) w.awake[size_t(companies[size_t(i)].battalion)] = 1;
    for (size_t i = 0; i < headquarters.size(); ++i) if (headquarters[i].automatic && tick >= headquarters[i].look) staff(int(i));
    if (keen) for (size_t i = 0; i < headquarters.size(); ++i) if (headquarters[i].automatic) reserves(int(i));
    for (size_t i = 0; i < n; ++i) {
        if (!w.awake[i] && tick < battalions[i].wake) continue;
        Battalion& b = battalions[i];
        lead(b, int(i));
        // Out of contact: again in ten minutes, or when the plan has something to say.
        b.wake = tick + 10;
        if (size_t(b.task + 1) < b.plan.size()) b.wake = std::min(b.wake, std::max(tick + 1, b.plan[size_t(b.task + 1)].start - kFormUp));
        if (b.arrives >= 0) b.wake = std::min(b.wake, b.arrives);
        for (const Cue& q : b.cues) if (!q.used) b.wake = tick + 1;             // it is waiting for something
        if (b.task < 0) continue;
        const Task& t = b.plan[size_t(b.task)];
        if (t.mission != Mission::Attack) continue;
        b.wake = std::min(b.wake, b.phase == Attacking ? tick + 1 : std::max(tick + 1, t.start));     // an attack under way is led every minute
        // Shells from shortly before the attack until our men are close: on the positions we know of near the objective,
        // or over the whole of it if we know of none.
        if (b.phase > Attacking || (b.phase == Forming ? tick < t.start - 12 || tick > t.start + 60 : tick - b.since > 30)) continue;
        auto free = [&](int32_t x, int32_t y, int room) { return !nearby(x, y, room, room, [&](int, const Quick& q) { return q.side == uint8_t(b.side) && !(q.flags & fGone); }); };
        // For an attack nobody has prepared the guns with a battery to four companies and not to two, and fire only at whom somebody has seen
        // within the last half hour: there is no plan for the ground in between.
        const bool called = t.called && !(without & Gunnery);
        const size_t first = wanted_.size();
        bool any = called;
        for (int j : w.known) {
            const Company& e = companies[size_t(j)];
            if (e.side == b.side || e.knownTick < 0 || tick - e.knownTick > (called ? 30 : 720) || std::abs(e.knownX / 10 - t.x) > 900 || std::abs(e.knownY / 10 - t.y) > 900) continue;
            if (e.knownAs >= 0 && armoured(e)) continue;
            any = true;
            if (free(e.knownX, e.knownY, 3000)) wanted_.push_back({b.side, e.knownX / 10, e.knownY / 10, 220, false, 0});
        }
        if (!any && free(t.x * 10, t.y * 10, 5499)) wanted_.push_back({b.side, t.x, t.y, 350, false, 0});
        int strong = 0;
        for (int c : b.companies) strong += effective(companies[size_t(c)]);
        for (size_t k = first; k < wanted_.size(); ++k) wanted_[k].share = strong * (called ? 50 : 100) / int(wanted_.size() - first);
    }
    std::sort(wanted_.begin(), wanted_.end(), [](const Fire& a, const Fire& b) { return std::tie(a.x, a.y, a.side) < std::tie(b.x, b.y, b.side); });
    asked_ = int(wanted_.size());
    auto clear = [&](const FireTask& f) { return !nearby(f.x * 10, f.y * 10, 3000, 3000, [&](int, const Quick& q) { return q.side == uint8_t(f.side) && !(q.flags & fGone); }); };
    for (const FireTask& f : fires) if (f.start <= tick && tick < f.end && (f.smoke || clear(f))) wanted_.push_back({f.side, f.x, f.y, 250, f.smoke, 0, uint8_t(f.his ? 2 : f.firm)});
}

// Where a battery without a target of its own should fire: what it was told to first, then what the attacks need.
// Batteries share the places out among themselves.
const Battle::Fire* Battle::planned(const Company& a) const {
    const float range = float(weapons[types[a.type].group[0].weapon].range);
    auto reach = [&](const Fire& f) { float dx = float(f.x - a.x / 10), dy = float(f.y - a.y / 10); return f.side == a.side && dx * dx + dy * dy < range * range && (!f.smoke || weapons[types[a.type].group[0].weapon].smoke); };
    for (int told = 1; told >= 0; --told) {
        const size_t from = told ? size_t(asked_) : 0, to = told ? wanted_.size() : size_t(asked_);
        uint32_t n = 0;
        uint8_t firm = 0;                                       // the player's word comes before a staff's, and a place named before whatever a staff has thought of for idle guns
        for (size_t k = from; k < to; ++k) if (reach(wanted_[k])) firm = std::max(firm, wanted_[k].firm);
        for (size_t k = from; k < to; ++k) n += reach(wanted_[k]) && wanted_[k].firm == firm;
        if (!n) continue;
        uint32_t pick = (a.id + uint32_t(since() / 10)) % n;       // shift after ten minutes
        for (size_t k = from; k < to; ++k) if (reach(wanted_[k]) && wanted_[k].firm == firm && !pick--) return &wanted_[k];
    }
    return nullptr;
}
// A battery for every two companies that attack, no more: a patrol does not get the whole division's shells. Turns every
// ten minutes. What was ordered by name everybody serves.
bool Battle::serves(const Company& a) const {
    const float range = float(weapons[types[a.type].group[0].weapon].range);
    int want = 0, have = 0;
    for (size_t k = 0; k < wanted_.size(); ++k) {
        const Fire& f = wanted_[k];
        const float dx = float(f.x - a.x / 10), dy = float(f.y - a.y / 10);
        if (f.side != a.side || dx * dx + dy * dy > range * range) continue;
        if (k >= size_t(asked_)) return true;
        want += f.share;
    }
    if (!want) return false;
    nearby(a.x, a.y, 60000, 60000, [&](int, const Quick& q) { have += q.side == uint8_t(a.side) && q.flags & fEffective && q.flags & fGuns && q.reach == 2; return false; });
    return want >= have * 200 || chance(a.id, 50, since() / 10) * float(have * 200) < float(want);
}
bool Battle::wanted(Side side, int32_t x, int32_t y) const {
    for (const Fire& f : wanted_) if (f.side == side && !f.smoke && std::abs(f.x - x / 10) < 500 && std::abs(f.y - y / 10) < 500) return true;
    return false;
}
}  // namespace sim
