// The player's hand in the command of a battalion: companies under direct orders, and new plans on their way down.
#include "sim.hpp"

namespace sim {

// A battalion plans with the companies it commands. Those under direct orders do as they are told, then dig in there.
void Battle::lead(Battalion& b, int index) {
    if (b.arrives >= 0 && tick >= b.arrives) receive(b);
    const std::vector<int> all = b.companies;
    std::erase_if(b.companies, [&](int c) { return companies[size_t(c)].held; });
    run(b, index);
    b.companies = all;
    for (int i : all) if (Company& c = companies[size_t(i)]; c.held && c.state == State::Ready && c.path.empty()) c.order = Order::Hold;
}

void Battle::replan(int battalion, std::vector<Task> plan, int delay) {
    Battalion& b = battalions[size_t(battalion)];
    b.coming = std::move(plan), b.arrives = tick + delay, b.held = true;
    b.wake = std::min(b.wake, b.arrives);                       // it may be far from everything and asleep
}
// The new plan is here. If it changes what the battalion is doing now, the companies stop and wait for it.
void Battle::receive(Battalion& b) {
    int same = 0;
    for (; same < int(std::min(b.plan.size(), b.coming.size())); ++same) {
        Task was = b.plan[size_t(same)];
        if (same == b.task) was.end = b.coming[size_t(same)].end;       // more or less time does not stop an attack
        if (!(was == b.coming[size_t(same)])) break;
    }
    b.plan = std::move(b.coming), b.coming.clear(), b.arrives = -1;
    if (same > b.task) return;
    b.task = same - 1, b.phase = 4 /* Holding, in command.cpp */, b.since = tick, b.tries = 0;
    for (int i : b.companies) {
        Company& c = companies[size_t(i)];
        if (!c.held && effective(c) && !c.path.empty()) order(i, Order::Hold, c.x / 10, c.y / 10, 0);
    }
}
}  // namespace sim
