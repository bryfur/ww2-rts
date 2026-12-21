// What headquarters do. A battalion follows the lines of its plan with a few drills: form up, attack two companies
// up, press on or give up, pull back, gather, and try again if there is time.
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace { 
enum Phase { Forming, Attacking, PullingBack, Gathering, Holding };
constexpr int kFormUp = 45;                                     // minutes given to form up before an attack
}

bool Battle::effective(const Company& c) const {
    return c.state == State::Ready || c.state == State::Stalled;
}

// Is there an enemy we know of, still fit to fight, this close?
bool Battle::known(Side side, int32_t x, int32_t y, int reach) const {
    return nearby(x * 10, y * 10, reach * 10 - 1, reach * 10 - 1, [&](int, const Quick& e) { return e.side != uint8_t(side) && e.flags & fEffective && e.seen >= 300; });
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
        say(b.name + " is committed");
    }
    int next = b.task;
    auto due = [&](const Task& k) { return k.start - (k.mission == Mission::Attack ? kFormUp : 0) <= tick; };     // time to form up
    while (next + 1 < int(b.plan.size()) && due(b.plan[size_t(next + 1)])) ++next;
    if (next != b.task) {
        b.task = next, b.phase = Forming, b.since = tick, b.tries = 0;
        const Task& t = b.plan[size_t(next)];
        if (t.mission == Mission::Attack) {
            float dx = float(t.x - t.fromX), dy = float(t.y - t.fromY), l = std::sqrt(dx * dx + dy * dy) + 1;
            b.faceX = int32_t(dx / l * 1000), b.faceY = int32_t(dy / l * 1000);
            place(b, t.fromX, t.fromY, t.width, Order::Move, b.delay, true);
        } else if (t.mission == Mission::Hold && next > 0) place(b, t.x, t.y, t.width, Order::Move, b.delay, false);
    }
    if (b.task < 0) return;
    const Task& t = b.plan[size_t(b.task)];
    int fit = 0, whole = 0, arrived = 0, there = 0;
    float heart = 0;
    for (int i : b.companies) {
        const Company& c = companies[size_t(i)];
        if (c.gone()) continue;
        ++whole, heart += c.cohesion;
        if (effective(c)) fit += c.state == State::Ready || c.cohesion > 640, arrived += c.path.empty();
        if (std::abs(c.x / 10 - t.x) < 350 && std::abs(c.y / 10 - t.y) < 350 && effective(c)) ++there;
    }
    if (!whole) return;
    heart /= float(whole);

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
        if (arrived >= whole - 1 || tick - b.since > 60) {
            b.phase = Attacking, b.since = tick, ++b.tries;
            say(b.name + (b.tries > 1 ? " attacks again" : " attacks"));
            place(b, t.x, t.y, t.width, Order::Assault, 3, true);
        }
        break;
    case Attacking: {
        if (there >= 2 && tick - b.since > 5) {
            if (!known(b.side, t.x, t.y, 400)) { b.phase = Holding, b.since = tick, say(b.name + " takes its objective"); place(b, t.x, t.y, t.width, Order::Hold, 0, false); break; }
        }
        // The rest pass through those that stopped; a company that recovered goes on.
        for (size_t k = 0; k < b.companies.size(); ++k) {
            Company& c = companies[size_t(b.companies[k])];
            if (c.state != State::Ready || !c.path.empty()) continue;
            if (std::abs(c.x / 10 - t.x) < 250 && std::abs(c.y / 10 - t.y) < 250) continue;
            int side = (int(k) % 3 - 1) * t.width / 4;
            order(b.companies[k], Order::Assault, t.x + b.faceY * side / 1000, t.y - b.faceX * side / 1000, 2);
        }
        if (fit * 2 < whole || tick > t.end) {
            b.phase = PullingBack, b.since = tick;
            say(b.name + (tick > t.end ? " breaks off" : " is stopped and pulls back"));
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
    default: break;
    }
    (void)index;
}

// An armoured train runs along its line to where the enemy is, keeps some distance, and backs away when hurt.
void Battle::train(Company& c) {
    if (rail.size() < 4 || c.gone()) return;
    const float px = float(c.x) / 10, py = float(c.y) / 10;
    float want = py, best = 0;
    uint32_t whom = 0;
    nearby(c.x, c.y, 40000, 70000, [&](int i, const Quick& e) {
        if (e.side == uint8_t(c.side) || e.flags & fGone || e.seen < 300) return false;
        const float v = (e.flags & fHard ? 2.0f : 1.0f) / (600 + std::fabs(float(e.x) / 10 - px));
        const uint32_t id = companies[size_t(i)].id;
        if (v > best || (v == best && id < whom)) best = v, whom = id, want = float(e.y) / 10;
        return false;
    });
    if (c.cohesion < 550) want = py < float(rail[1] + rail[rail.size() - 1]) / 2 ? float(std::min(rail[1], rail[rail.size() - 1])) : float(std::max(rail[1], rail[rail.size() - 1]));
    float step = std::clamp(want - py, -300.0f, 300.0f);
    c.moving = std::fabs(step) > 60;
    if (!c.moving) return;
    float ny = py + step;
    for (size_t k = 0; k + 3 < rail.size(); k += 2) {
        float y0 = float(rail[k + 1]), y1 = float(rail[k + 3]);
        if ((ny - y0) * (ny - y1) <= 0 && y0 != y1) {
            c.x = int32_t((float(rail[k]) + float(rail[k + 2] - rail[k]) * (ny - y0) / (y1 - y0)) * 10), c.y = int32_t(ny * 10);
            break;
        }
    }
}

void Battle::command() {
    Work& w = work_;
    const size_t n = battalions.size();
    w.awake.assign(n, 0), w.fires.clear();
    if (w.wake.size() != n) w.wake.assign(n, 0);
    for (int i : w.active) if (companies[size_t(i)].battalion >= 0) w.awake[size_t(companies[size_t(i)].battalion)] = 1;
    for (size_t i = 0; i < n; ++i) {
        if (!w.awake[i] && tick < w.wake[i]) continue;
        Battalion& b = battalions[i];
        run(b, int(i));
        // Out of contact: again in ten minutes, or when the plan has something to say.
        w.wake[i] = tick + 10;
        if (size_t(b.task + 1) < b.plan.size()) w.wake[i] = std::min(w.wake[i], std::max(tick + 1, b.plan[size_t(b.task + 1)].start - kFormUp));
        if (b.task < 0) continue;
        const Task& t = b.plan[size_t(b.task)];
        if (t.mission != Mission::Attack) continue;
        if (t.start > tick) w.wake[i] = std::min(w.wake[i], t.start);
        // Shells on the objective from shortly before the attack until our men are close.
        if (b.phase > Attacking || (b.phase == Forming && tick < t.start - 12)) continue;
        if (nearby(t.x * 10, t.y * 10, 5499, 5499, [&](int, const Quick& q) { return q.side == uint8_t(b.side) && !(q.flags & fGone); })) continue;
        w.fires.push_back({b.side, int(i), t.x, t.y});
    }
}

// Where a battery without a target of its own should fire. Batteries share the attacks out among themselves.
bool Battle::planned(const Company& a, int32_t& x, int32_t& y) const {
    const float range = float(weapons[types[a.type].group[0].weapon].range);
    auto inReach = [&](const Work::Fire& f) { float dx = float(f.x - a.x / 10), dy = float(f.y - a.y / 10); return f.side == a.side && dx * dx + dy * dy < range * range; };
    uint32_t n = 0;
    for (const Work::Fire& f : work_.fires) n += inReach(f);
    if (!n) return false;
    uint32_t pick = a.id % n;
    for (const Work::Fire& f : work_.fires) if (inReach(f) && !pick--) { x = f.x, y = f.y; return true; }
    return false;
}
}  // namespace sim
