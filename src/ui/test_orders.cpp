// The player's hold on the battle: direct orders, release, changed plans, and formations. No map needed.
#include "formation.hpp"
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
        b.replan(0, plan, 25);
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
        b.replan(0, plan, 1);
        b.step(), b.step();
        check(phase == 1 && b.battalions[0].phase == 1 && b.battalions[0].plan[0].end == 600, "more time does not stop an attack");
        plan.erase(plan.begin());                               // called off: only the reserve is left
        b.replan(0, plan, 1);
        b.step(), b.step(), b.step();
        int at = east(b, 1);
        for (int i = 0; i < 20; ++i) b.step();
        check(b.battalions[0].task == -1 && east(b, 1) == at, "an attack that is called off stops where it is");
    }
    {
        auto p = field();
        Battle& b = *p;
        Task t{305, Mission::Reserve, 5000, 5000, 0, 0, 800, 0, true};
        b.replan(0, {t}, 0);
        while (b.tick < 420) b.step();
        check(std::abs(east(b, 1) - 5000) < 600, "a reserve sent somewhere goes there");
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
    return bad != 0;
}
