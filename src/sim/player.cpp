// The player's hand in the command of a battalion: companies under direct orders, orders and new plans on their way
// down, and lines of a plan that wait for something to happen.
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace { constexpr int kAttacking = 1, kPullingBack = 2, kHolding = 4; }      // the phases of command.cpp

// An order for one company. Until it arrives, the company goes on with what it is doing.
void Battle::tell(int i, Order o, int32_t x, int32_t y, int delay) {
    Company& c = companies[size_t(i)];
    c.held = true, c.told = {o, x, y, tick + delay, {}};
    if (std::abs(x * 10 - c.x) + std::abs(y * 10 - c.y) >= 400 && !ground.path(c.x / 10, c.y / 10, x, y, types[c.type].vehicles[0].vehicle >= 0, c.told.path)) c.told.path.clear();
}
void Battle::hear() {
    for (size_t i = 0; i < companies.size(); ++i) {
        Company& c = companies[i];
        if (c.told.at >= 0 && tick >= c.told.at) {
            c.told.at = -1, c.told.path.clear();
            if (effective(c)) order(int(i), c.told.order, c.told.x, c.told.y, 0);
        }
        if (c.held && c.state == State::Ready && c.path.empty()) c.order = Order::Hold;         // arrived: dig in
    }
}

// Back to their battalions: to where the rest of it is, or if all of it was away, to where its task wants it.
void Battle::release(const std::vector<int>& who) {
    for (int i : who) companies[size_t(i)].held = false, companies[size_t(i)].told.at = -1, companies[size_t(i)].told.path.clear();
    for (int i : who) {
        Company& c = companies[size_t(i)];
        if (c.battalion < 0 || !effective(c)) continue;
        const Battalion& b = battalions[size_t(c.battalion)];
        int64_t x = 0, y = 0;
        int n = 0, place = 0;
        for (size_t k = 0; k < b.companies.size(); ++k) {
            const Company& o = companies[size_t(b.companies[k])];
            if (b.companies[k] == i) place = int(k);
            if (!effective(o) || o.held || std::find(who.begin(), who.end(), b.companies[k]) != who.end()) continue;
            x += o.x / 10, y += o.y / 10, ++n;
        }
        if (n) x /= n, y /= n;
        else if (b.task >= 0) {
            const Task& t = b.plan[size_t(b.task)];
            const bool back = t.mission == Mission::Attack && b.phase != kAttacking && b.phase != kHolding;
            x = back ? t.fromX : t.x, y = back ? t.fromY : t.y;
        } else continue;
        if (std::abs(c.x / 10 - x) + std::abs(c.y / 10 - y) < 900) { if (!c.path.empty()) order(i, Order::Hold, c.x / 10, c.y / 10, 0); continue; }
        const int64_t side = (int64_t(place) * 2 + 1 - int64_t(b.companies.size())) * 130;      // beside the others, not on them
        tell(i, Order::Move, int32_t(x + b.faceY * side / 1000), int32_t(y - b.faceX * side / 1000), 5);
        c.held = false;
    }
}

// A battalion plans with the companies it commands. Those under direct orders do as they are told.
void Battle::lead(Battalion& b, int index) {
    if (b.arrives >= 0 && tick >= b.arrives) receive(b);
    for (Cue& q : b.cues) if (!q.used && happened(b.side, q)) {
        q.used = true;
        Task t = q.then;
        t.end = t.end ? tick + t.end : 0, t.start = tick;                   // a cue's end is how long it may take
        b.plan.insert(b.plan.begin() + (b.task + 1), t);
        say(b.name + " is committed", index);
    }
    const std::vector<int> all = b.companies;
    std::erase_if(b.companies, [&](int c) { return companies[size_t(c)].held; });
    struct Was { Order order; int32_t x, y; int16_t wait; std::vector<int32_t> path; };
    std::vector<Was> was;
    if (b.held) for (int i : b.companies) { const Company& c = companies[size_t(i)]; was.push_back({c.order, c.goalX, c.goalY, c.wait, c.path}); }
    const int phase = b.phase, task = b.task;
    run(b, index);
    if (task == b.task && phase == kAttacking && b.phase == kHolding) b.taken = tick;
    if (task == b.task && phase == kAttacking && b.phase == kPullingBack) b.stopped = tick;
    // With the player's plans too, a company on the move keeps moving until its new order is there.
    for (size_t k = 0; k < was.size(); ++k) {
        Company& c = companies[size_t(b.companies[k])];
        Was& w = was[k];
        if (c.goalX == w.x && c.goalY == w.y) continue;
        c.told.at = -1, c.told.path.clear();
        if (c.wait < 5 || w.path.empty() || w.wait > 0) continue;
        c.told = {c.order, c.goalX / 10, c.goalY / 10, tick + c.wait, std::move(c.path)};
        c.order = w.order, c.goalX = w.x, c.goalY = w.y, c.wait = 0, c.path = std::move(w.path);
        if (size_t(b.companies[k]) < work_.quick.size()) sync(size_t(b.companies[k]));
    }
    b.companies = all;
}

bool Battle::happened(Side side, const Cue& q) const {
    if (q.when == Cue::Enemy)
        return known(side, q.x, q.y, q.reach);
    if (q.battalion < 0 || size_t(q.battalion) >= battalions.size()) return false;
    const Battalion& o = battalions[size_t(q.battalion)];
    return (q.when == Cue::Taken ? o.taken : o.stopped) >= std::max(q.since, 0);
}

void Battle::replan(int battalion, std::vector<Task> plan, std::vector<Cue> cues, int delay) {
    Battalion& b = battalions[size_t(battalion)];
    b.coming = std::move(plan), b.comingCues = std::move(cues), b.arrives = tick + delay, b.held = true;
    b.wake = std::min(b.wake, b.arrives);                       // it may be far from everything and asleep
    for (int i : b.companies) companies[size_t(i)].held = false, companies[size_t(i)].told.at = -1;
}
// The new plan is here. If it changes what the battalion is doing now, the companies stop, unless there is something new to do.
void Battle::receive(Battalion& b) {
    int same = 0;
    for (; same < int(std::min(b.plan.size(), b.coming.size())); ++same) {
        Task was = b.plan[size_t(same)];
        if (same == b.task) was.end = b.coming[size_t(same)].end;       // more or less time does not stop an attack
        if (!(was == b.coming[size_t(same)])) break;
    }
    for (Cue& q : b.comingCues) if (q.since < 0) q.since = tick;
    b.plan = std::move(b.coming), b.coming.clear(), b.cues = std::move(b.comingCues), b.comingCues.clear(), b.arrives = -1;
    if (same > b.task) return;
    b.task = same - 1, b.phase = kHolding, b.since = tick, b.tries = 0;
    if (size_t(same) < b.plan.size() && b.plan[size_t(same)].start - (b.plan[size_t(same)].mission == Mission::Attack ? 45 : 0) <= tick) return;
    for (int i : b.companies) {
        Company& c = companies[size_t(i)];
        if (!c.held && effective(c) && !c.path.empty()) order(i, Order::Hold, c.x / 10, c.y / 10, 0);
    }
}

void Battle::adopt(int index, const Option& plan) {
    Headquarters& h = headquarters[size_t(index)];
    const Option chosen = plan;                                 // it may be one of h.options
    if (chosen.name == "fall back to the next line") ++h.line;
    carryOut(index, chosen);
    h.options.clear(), h.study = {};
}
}  // namespace sim
