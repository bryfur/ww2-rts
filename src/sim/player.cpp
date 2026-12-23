// The player's hand in the command of a battalion: companies under direct orders, orders and new plans on their way
// down, and lines of a plan that wait for something to happen.
#include "sim.hpp"
#include <algorithm>
#include <cmath>

namespace sim {
namespace { constexpr int kAttacking = 1, kPullingBack = 2, kHolding = 4; }      // the phases of command.cpp

// That the player has led some of this battalion himself, once: what it did then the battle has not written down as an attack, and whoever tells of it afterwards must know (decided.cpp).
void Battle::byHand(int battalion) {
    if (battalion < 0 || size_t(battalion) >= battalions.size()) return;
    for (const Event& e : events) if (e.battalion == battalion && e.company < 0 && e.text == kByHand) return;
    say(kByHand, battalion);
}
// An order for one company. Until it arrives, the company goes on with what it is doing.
void Battle::tell(int i, Order o, int32_t x, int32_t y, int delay) {
    Company& c = companies[size_t(i)];
    byHand(c.battalion);
    if (c.battalion >= 0 && battalions[size_t(c.battalion)].hq >= 0) std::erase(headquarters[size_t(battalions[size_t(c.battalion)].hq)].kept, c.battalion);
    c.held = true, c.bridge = 0, c.told = {o, x, y, tick + delay, {}};
    if (std::abs(x * 10 - c.x) + std::abs(y * 10 - c.y) >= 400 && !ground.path(c.x / 10, c.y / 10, x, y, types[c.type].vehicles[0].vehicle >= 0 ? std::max(moverOf(c), Mover::Light) : Mover::Men, c.told.path)) c.told.path.clear();
    if (size_t(i) < work_.quick.size()) sync(size_t(i));
}
void Battle::hear() {
    for (size_t i = 0; i < work_.quick.size(); ++i) if (work_.quick[i].heed & 1) heed(int(i));
}
void Battle::heed(int i) {
    Company& c = companies[size_t(i)];
    if (c.told.at >= 0 && tick >= c.told.at) {
        c.told.at = -1, c.told.path.clear();
        if (effective(c)) order(i, c.told.order, c.told.x, c.told.y, 0);
    }
    if (c.word != Word::None && tick >= c.wordUntil) {          // worn off
        const bool back = c.word == Word::Back;
        c.word = Word::None;
        if (back && !c.held && effective(c)) order(i, c.resume.order, c.resume.x, c.resume.y, 0);
    }
    if (c.call.at >= 0 && seconds() >= c.call.at) {
        const Word w = c.call.word;
        c.call.at = -1;
        if (effective(c)) {
            c.word = w, c.wordUntil = tick + kWordLasts, c.wordAt = c.call.target;
            if (w == Word::Smoke) {
                c.word = Word::None;
                if (c.candles > 0) --c.candles, smokes.push_back({(c.x + c.faceX * 8 / 10) / 10, (c.y + c.faceY * 8 / 10) / 10, 80, tick + 6});       // 80 m ahead
            }
            if (w == Word::Back) backToCover(i);
        }
    }
    if (c.held && c.state == State::Ready && c.path.empty()) c.order = Order::Hold;         // arrived: dig in
    sync(size_t(i));
}

// Tank and armoured car companies have radio; the rest shout and send runners. Invented, like the seconds.
int Battle::callDelay(int i) const {
    const Company& c = companies[size_t(i)];
    return (types[c.type].vehicles[0].vehicle >= 0 ? 10 : 20) + c.suppression / 200 * 10;
}
void Battle::call(int i, Word w, int target) {
    Company& c = companies[size_t(i)];
    c.call.word = w, c.call.target = target, c.call.at = seconds() + callDelay(i);
    if (size_t(i) < work_.quick.size()) sync(size_t(i));
}
// The nearest wood, village or fold in the ground from which none of the enemies we know of can be seen, and not towards them.
void Battle::backToCover(int i) {
    Company& c = companies[size_t(i)];
    c.resume.order = c.order, c.resume.x = c.goalX / 10, c.resume.y = c.goalY / 10;
    std::vector<std::pair<int32_t, int32_t>> foes;
    nearby(c.x, c.y, 15000, 15000, [&](int, const Quick& q) { if (q.side != uint8_t(c.side) && !(q.flags & fGone) && q.seen >= 300) foes.push_back({q.x / 10, q.y / 10}); return false; });
    std::sort(foes.begin(), foes.end());
    const int32_t px = c.x / 10, py = c.y / 10;
    float best = 1e9f;
    int32_t bx = px - c.faceX * 300 / 1000, by = py - c.faceY * 300 / 1000;       // nothing better: straight back
    for (int v = -8; v <= 8; ++v) for (int u = -8; u <= 8; ++u) {
        const int32_t x = px + u * 64, y = py + v * 64;
        if (!ground.inside(x / ground.cell, y / ground.cell) || ground.coverAt(x, y) == Water) continue;
        float cost = std::hypot(float(u), float(v)) * 64;
        const bool hidden = ground.coverAt(x, y) != Open;
        for (auto [fx, fy] : foes) {
            const float now = std::hypot(float(fx - px), float(fy - py)), then = std::hypot(float(fx - x), float(fy - y));
            if (then < now - 60) cost += 2000;
            if (ground.view(fx, fy, x, y) > 0) cost += hidden ? 60 : 400;
        }
        if (cost < best) best = cost, bx = x, by = y;
    }
    order(i, Order::FallBack, bx, by, 0);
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
        const size_t noted = events.size();
        tell(i, Order::Move, int32_t(x + b.faceY * side / 1000), int32_t(y - b.faceX * side / 1000), 5);
        c.held = false, events.resize(noted);                   // going back is no order of his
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
    std::erase_if(b.companies, [&](int c) { return companies[size_t(c)].held || companies[size_t(c)].under(Word::Back, tick); });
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
    byHand(battalion);
    if (b.hq >= 0) std::erase(headquarters[size_t(b.hq)].kept, battalion);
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
    if (h.step != Headquarters::Leaving) h.step = Headquarters::Watching, h.look = std::max(h.look, tick + 25);      // whatever it was weighing or about to say is out of date
}

void Battle::take(int index, bool player) {
    Headquarters& h = headquarters[size_t(index)];
    if (h.automatic == !player) return;
    h.stands = false, h.calm = 0, h.kept.clear();               // what he has told the staff was told to the staff
    h.automatic = !player, h.study = {}, h.options.clear(), h.look = tick, h.decided = -1;
    if (h.step != Headquarters::Leaving) h.step = Headquarters::Watching;       // orders still on their way down are called back
}

void Battle::direct(int index, Mission m, int32_t x, int32_t y, const std::vector<Line>& lines, int start, int end) {
    Headquarters& h = headquarters[size_t(index)];
    auto same = [&] {
        if (h.mission != m || std::abs(h.goalX - x) + std::abs(h.goalY - y) > 300) return false;
        if (m == Mission::Withdraw && lines.empty()) return true;               // it keeps the lines it holds until then
        if (h.lines.size() != lines.size()) return false;
        for (size_t k = 0; k < lines.size(); ++k) if (std::abs(h.lines[k].x0 - lines[k].x0) + std::abs(h.lines[k].y0 - lines[k].y0) + std::abs(h.lines[k].x1 - lines[k].x1) + std::abs(h.lines[k].y1 - lines[k].y1) > 600) return false;
        return true;
    };
    h.end = end;
    if (same()) { if (m == Mission::Withdraw) h.start = start; return; }         // earlier or later than was said
    h.stands = false, h.calm = 0, h.kept.clear();               // said about the order before
    if (m == Mission::Withdraw && h.mission == Mission::Hold && lines.empty()) {
        h.mission = m, h.goalX = x, h.goalY = y, h.start = start, h.wish = -1, h.look = std::min(h.look, tick + 1);
        return;                                                 // whatever it is about to do in its line goes on
    }
    h.mission = m, h.goalX = x, h.goalY = y, h.lines = lines, h.start = start, h.line = 0, h.wish = -1;
    h.step = Headquarters::Watching, h.study = {}, h.options.clear(), h.look = tick, h.decided = -1, h.gunners = -1;
}

void Battle::leave(const std::vector<int>& who) {
    for (int i : who) {
        Company& c = companies[size_t(i)];
        if (c.gone()) continue;
        c.state = State::Left, c.path.clear(), c.moving = c.fired = false, c.target = -1, c.held = false, c.told.at = c.call.at = -1, c.word = Word::None;
        forget(i);
    }
    changed();                                                  // fire of theirs, or at them, ends by itself
}
}  // namespace sim
