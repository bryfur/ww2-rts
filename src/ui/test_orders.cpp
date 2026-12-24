// The player's hold on the battle: direct orders, release, changed plans, and formations. No map needed.
#include "attack.hpp"
#include <cstdio>
#include <memory>
#include <set>

using namespace sim;
static int bad = 0;
static void check(bool ok, const char* what) { printf("%s  %s\n", ok ? "ok " : "BAD", what), bad += !ok; }

static std::unique_ptr<Battle> field() {                        // 12.8 km of open ground, a battalion in the south-west
    auto b = std::make_unique<Battle>();
    b->ground.w = b->ground.h = 400;
    size_t n = 400 * 400;
    b->ground.height.assign(n, 0), b->ground.cover.assign(n, Open), b->ground.edge.assign(n, None);
    b->tick = 300;
    Battalion a;
    a.name = "I./Test", a.side = Side::Germany;
    a.plan = {{400, Mission::Attack, 6000, 3000, 3500, 3000, 1000, 520}, {700, Mission::Reserve, 3000, 3000, 0, 0, 1000, 0}};
    b->battalions.push_back(a);
    for (int i = 0; i < 3; ++i) b->add("motorised rifle company", std::to_string(i + 1), 0, 2000, 2600 + 300 * i, 500, 0);
    b->add("German machine-gun company", "4", 0, 1800, 3000, 500, 0), b->add("105 mm battery", "5", 0, 1500, 3000, 500, 0);
    return b;
}
static int east(const Battle& b, int c) { return b.companies[size_t(c)].x / 10; }

int main() {
    {
        auto p = field();
        Battle& b = *p;
        b.companies[0].held = true;
        while (b.tick < 425) b.step();
        check(east(b, 0) == 2000, "a held company stays when its battalion attacks");
        check(east(b, 1) > 3700, "the others attack without it");
        check(b.battalions[0].companies.size() == 5, "the battalion still has all its companies");
        b.companies[0].held = false;
        while (b.tick < 440) b.step();
        check(east(b, 0) > 2300, "released, it follows the plan");
    }
    {
        auto p = field();
        Battle& b = *p;
        auto plan = b.battalions[0].plan;
        plan[0].y = 6000, plan[0].fromY = 6000;
        b.replan(0, plan, {}, 25);
        while (b.tick < 325) b.step();
        check(b.battalions[0].plan[0].y == 3000, "a new plan takes time to arrive");
        while (b.tick < 510) b.step();
        check(b.battalions[0].plan[0].y == 6000 && b.companies[1].y / 10 > 5000, "then the battalion goes where it says");
    }
    {
        auto p = field();
        Battle& b = *p;
        while (b.tick < 430) b.step();
        int phase = b.battalions[0].phase;
        auto plan = b.battalions[0].plan;
        plan[0].end = 600;
        b.replan(0, plan, {}, 1);
        b.step(), b.step();
        check(phase == 1 && b.battalions[0].phase == 1 && b.battalions[0].plan[0].end == 600, "more time does not stop an attack");
        plan.erase(plan.begin());                               // called off: only the reserve is left
        b.replan(0, plan, {}, 1);
        b.step(), b.step(), b.step();
        int at = east(b, 1);
        for (int i = 0; i < 20; ++i) b.step();
        check(b.battalions[0].task == -1 && east(b, 1) == at, "an attack that is called off stops where it is");
    }
    {
        auto p = field();
        Battle& b = *p;
        Task t{305, Mission::Reserve, 5000, 5000, 0, 0, 800, 0, true};
        b.replan(0, {t}, {}, 0);
        while (b.tick < 420) b.step();
        check(std::abs(east(b, 1) - 5000) < 600, "a reserve sent somewhere goes there");
    }
    {
        auto p = field();
        Battle& b = *p;
        b.tell(0, Order::Move, 2000, 5000, 0);
        b.step(), b.step();
        const int y = b.companies[0].y;
        b.tell(0, Order::Move, 5000, 2600, 6);
        for (int i = 0; i < 5; ++i) b.step();
        check(b.companies[0].y > y + 5000, "a company on the move goes on until the new order arrives");
        while (b.tick < 330) b.step();
        check(east(b, 0) > 4500 && b.companies[0].order == Order::Hold, "then it obeys, and digs in there");
        b.release({0});
        while (b.tick < 354) b.step();
        check(!b.companies[0].held && std::hypot(east(b, 0) - east(b, 1), (b.companies[0].y - b.companies[1].y) / 10) < 1500, "released, it goes back to its battalion");
    }
    {
        auto p = field();
        Battle& b = *p;
        Battalion second;
        second.name = "II./Test", second.side = Side::Germany;
        b.battalions.push_back(second);
        int c = b.add("motorised rifle company", "6", 1, 2000, 5000, 500, 0);
        Cue q;
        q.when = Cue::Taken, q.battalion = 0;
        q.then = {0, Mission::Hold, 6000, 5000, 0, 0, 800, 0, true};
        b.replan(1, {}, {q}, 10);
        while (b.tick < 400) b.step();
        check(east(b, c) == 2000 && b.battalions[1].cues.size() == 1, "a line with a cue waits");
        while (b.tick < 520) b.step();
        check(b.battalions[0].taken > 400 && b.battalions[1].cues[0].used && east(b, c) > 5500, "and goes in when the others have taken their objective");
    }
    {
        auto p = field();
        Battle& b = *p;
        Battalion foe;
        foe.name = "Foe", foe.side = Side::Poland;
        b.battalions.push_back(foe);
        int e = b.add("uhlan squadron", "E", 1, 4000, 6000, 500, 0);
        Cue q;
        q.x = 4000, q.y = 6000, q.then = {0, Mission::Reserve, 1000, 1000, 0, 0, 800, 0, true};
        b.replan(0, {}, {q}, 0);
        for (int i = 0; i < 3; ++i) b.companies[size_t(e)].seen = 0, b.step();
        check(!b.battalions[0].cues[0].used, "an enemy nobody has seen starts nothing");
        b.companies[size_t(e)].seen = 900;
        b.step(), b.step();
        check(b.battalions[0].cues[0].used && b.battalions[0].task == 0, "one that is seen does");
    }
    {
        auto p = field();
        Battle& b = *p;
        auto s = ui::formation(b, {0, 1, 2, 3, 4}, 6000, 3000);
        std::set<int> who;
        double front = 1e9, second = 0, guns = 0, near = 1e9;
        for (auto& k : s) {
            who.insert(k.company);
            if (k.company < 3) front = std::min(front, k.x);
            if (k.company == 3) second = k.x;
            if (k.company == 4) guns = k.x;
            for (auto& q : s) if (q.company != k.company) near = std::min(near, std::hypot(q.x - k.x, q.y - k.y));
        }
        check(who.size() == 5 && s.size() == 5, "everybody has a place");
        check(front > second && second > guns, "rifles in front, machine guns behind them, the battery last");
        check(near > 200, "nobody on top of another");
        check((s[0].y < s[1].y) == (b.companies[size_t(s[0].company)].y < b.companies[size_t(s[1].company)].y), "nobody crosses over");
        auto one = ui::formation(b, {2}, 1234, 5678);
        check(one.size() == 1 && one[0].x == 1234 && one[0].y == 5678, "one company goes exactly where it is sent");
    }
    {                                                           // "attack him": riflemen go in at him together, tanks stop before a gun that can hurt them, and who cannot hurt him is named
        auto p = field();
        Battle& b = *p;
        Battalion his;
        his.name = "Theirs", his.side = Side::Poland;
        b.battalions.push_back(his);
        const int gun = b.add("German anti-tank company", "guns", 1, 3000, 3000, 500, 500);
        b.companies[size_t(gun)].seen = 700;
        b.ground.prepare();
        const auto a = ui::attackOn(b, {0, 1, 2, 3}, gun);
        check(a.known && !a.hard && a.blows.size() == 4 && a.useless.empty(), "four companies are sent at an anti-tank company");
        int in = 0;
        double wide = 0;
        for (auto& w : a.blows) if (w.how == ui::Blow::Storm) ++in, wide = std::max(wide, std::hypot(w.x - 3000, w.y - 3000));
        check(in == 3 && wide <= 101, "the riflemen go in at him and not past him");
        for (auto& w : a.blows) if (w.company == 3) check(w.how != ui::Blow::Storm && std::hypot(w.x - 3000, w.y - 3000) <= 960 && std::hypot(w.x - 3000, w.y - 3000) >= 200, "the machine guns stop where they can hit him");
        const int tanks = b.add("light tank company", "tanks", 0, 2000, 3400, 500, 0);
        const auto t = ui::attackOn(b, {tanks}, gun);
        check(t.bites && !t.rush && t.blows.size() == 1 && t.blows[0].metres >= 190 && t.blows[0].metres <= 440, "tanks stop before many guns that go through their plate");
        b.companies[size_t(gun)].suppression = 600, b.companies[size_t(tanks)].x = 28000, b.companies[size_t(tanks)].y = 30000;
        const auto rush = ui::attackOn(b, {tanks}, gun);
        check(rush.rush && rush.blows[0].how == ui::Blow::Close, "they go in when those lie pinned close by");
        b.companies[size_t(tanks)].x = 20000, b.companies[size_t(tanks)].y = 34000;
        b.companies[size_t(tanks)].seen = 700;
        const auto back = ui::attackOn(b, {0}, tanks);
        check(back.hard && back.blows.size() == 1 && back.blows[0].how != ui::Blow::Storm, "riflemen do not run at tanks");
        double x = 2000, y = 2000;
        check(!ui::toCover(b, x, y), "there is no cover in a bare field");
        b.ground.cover[b.ground.at(64, 62)] = Wood;
        check(ui::toCover(b, x, y) && b.ground.coverAt(int(x), int(y)) == Wood, "men take the wood beside the place they are sent to");
    }
    return bad != 0;
}
