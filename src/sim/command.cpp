// What headquarters do. A battalion follows the lines of its plan with a few drills: form up, attack two companies
// up, press on or give up, pull back, gather, and try again if there is time.
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace { enum Phase { Forming, Attacking, PullingBack, Gathering, Holding }; }

bool Battle::effective(const Company& c) const {
    return c.state == State::Ready || c.state == State::Stalled;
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
        for (const Company& e : companies)
            if (e.side != b.side && !e.gone() && effective(e) && e.seen >= 300 && std::abs(e.x / 10 - t.x) < t.reach && std::abs(e.y / 10 - t.y) < t.reach) {
                t.used = true;
                Task k = t.then;
                k.start = tick, b.plan.insert(b.plan.begin() + (b.task + 1), k);
                say(b.name + " is committed", index);
                break;
            }
    }
    int next = b.task;
    auto due = [&](const Task& k) { return k.start - (k.mission == Mission::Attack ? 45 : 0) <= tick; };     // time to form up
    while (next + 1 < int(b.plan.size()) && due(b.plan[size_t(next + 1)])) ++next;
    if (next != b.task) {
        b.task = next, b.phase = Forming, b.since = tick, b.tries = 0;
        const Task& t = b.plan[size_t(next)];
        if (t.mission == Mission::Attack) {
            float dx = float(t.x - t.fromX), dy = float(t.y - t.fromY), l = std::sqrt(dx * dx + dy * dy) + 1;
            b.faceX = int32_t(dx / l * 1000), b.faceY = int32_t(dy / l * 1000);
            place(b, t.fromX, t.fromY, t.width, Order::Move, b.delay, true);
        } else if ((t.mission == Mission::Hold && next > 0) || t.go) place(b, t.x, t.y, t.width, Order::Move, b.delay, false);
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
            say(b.name + (b.tries > 1 ? " attacks again" : " attacks"), index);
            place(b, t.x, t.y, t.width, Order::Assault, 3, true);
        }
        break;
    case Attacking: {
        if (there >= 2 && tick - b.since > 5) {
            bool clear = true;
            for (const Company& e : companies)
                if (e.side != b.side && effective(e) && e.seen >= 300 && std::abs(e.x / 10 - t.x) < 400 && std::abs(e.y / 10 - t.y) < 400) clear = false;
            if (clear) { b.phase = Holding, b.since = tick, say(b.name + " takes its objective", index); place(b, t.x, t.y, t.width, Order::Hold, 0, false); break; }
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
            say(b.name + (tick > t.end ? " breaks off" : " is stopped and pulls back"), index);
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
}

// An armoured train runs along its line to where the enemy is, keeps some distance, and backs away when hurt.
void Battle::train(Company& c) {
    if (rail.size() < 4 || c.gone()) return;
    const float px = float(c.x) / 10, py = float(c.y) / 10;
    float want = py, best = 0;
    for (const Company& e : companies) {
        if (e.side == c.side || e.gone() || e.seen < 300) continue;
        float dx = float(e.x) / 10 - px, dy = float(e.y) / 10 - py;
        if (std::fabs(dx) > 4000 || std::fabs(dy) > 7000) continue;
        float v = (e.vehiclesRunning() ? 2.0f : 1.0f) / (600 + std::fabs(dx));
        if (v > best) best = v, want = float(e.y) / 10;
    }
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

// A new plan reaches the battalion. If it changes what the battalion is doing now, the companies stop and wait for it.
void Battle::replan(int battalion, std::vector<Task> plan, int delay) {
    Battalion& b = battalions[size_t(battalion)];
    b.coming = std::move(plan), b.arrives = tick + delay;
}
void Battle::receive(Battalion& b) {
    int same = 0;
    for (; same < int(std::min(b.plan.size(), b.coming.size())); ++same) {
        Task was = b.plan[size_t(same)];
        if (same == b.task) was.end = b.coming[size_t(same)].end;       // more or less time does not stop an attack
        if (!(was == b.coming[size_t(same)])) break;
    }
    b.plan = std::move(b.coming), b.coming.clear(), b.arrives = -1;
    if (same > b.task) return;
    b.task = same - 1, b.phase = Holding, b.since = tick;
    for (int i : b.companies) {
        Company& c = companies[size_t(i)];
        if (!c.held && effective(c) && !c.path.empty()) order(i, Order::Hold, c.x / 10, c.y / 10, 0);
    }
}

void Battle::command() {
    for (size_t i = 0; i < battalions.size(); ++i) {
        Battalion& b = battalions[i];
        if (b.arrives >= 0 && tick >= b.arrives) receive(b);
        // It plans with the companies it commands. Those under direct orders do as they are told, then dig in there.
        std::vector<int> all = b.companies;
        std::erase_if(b.companies, [&](int c) { return companies[size_t(c)].held; });
        run(b, int(i));
        b.companies = std::move(all);
    }
    for (Company& c : companies) if (c.held && c.state == State::Ready && c.path.empty()) c.order = Order::Hold;
    for (Company& c : companies) if (types[c.type].branch == Branch::Train) train(c);
}
}  // namespace sim
