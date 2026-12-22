// A battle moved to other ground goes on as if nothing had happened, and two that grow together keep everything they had.
#include "sim.hpp"
#include <cstdio>
#include <cstdlib>
using namespace sim;

static int failed = 0;
static void check(bool ok, const char* what, long long n = 0) { failed += !ok; printf("%-5s %-90s %lld\n", ok ? "ok" : "FAIL", what, n); }

static Ground plain(int wide, int high) {
    Ground g;
    g.w = wide, g.h = high;
    g.height.assign(size_t(wide) * size_t(high), 0), g.cover.assign(g.height.size(), Open), g.edge.assign(g.height.size(), None);
    g.prepare();
    return g;
}
// Two battalions against one, 1,200 m apart.
static Battle small(uint64_t seed) {
    Battle b;
    b.ground = plain(256, 256), b.tick = 12 * 60, b.seed = seed;
    for (int k = 0; k < 3; ++k) {
        Battalion n;
        n.name = k < 2 ? "attacker" : "defender", n.side = k < 2 ? Side::Germany : Side::Poland, n.hq = k < 2 ? 0 : 1;
        n.rallyX = k < 2 ? 1500 : 6500, n.rallyY = 3500 + k * 900;
        const int32_t y = 3400 + (k < 2 ? k : 0) * 1200;
        if (k < 2) n.plan = {{b.tick + 5, Mission::Attack, 5000, y, 3000, y, 900, b.tick + 400}};
        else n.plan = {{b.tick, Mission::Hold, 5000, 4000, 0, 0, 1800, 0}};
        b.battalions.push_back(n);
        for (int c = 0; c < 4; ++c) b.add(k < 2 ? "motorised rifle company" : "Polish rifle company", "c", k, k < 2 ? 3400 : 5000, (k < 2 ? y : 3100) + c * 400, 600, k < 2 ? 0 : 500);
    }
    for (int k = 0; k < 2; ++k) {
        Headquarters h;
        h.name = "staff", h.side = Side(k), h.battalions = k ? std::vector<int>{2} : std::vector<int>{0, 1}, h.mission = k ? Mission::Hold : Mission::Attack;
        h.goalX = 5000, h.goalY = 4000, h.end = b.tick + 600, h.automatic = false;
        b.headquarters.push_back(h);
    }
    b.changed();
    return b;
}
static int men(const Battle& b) { int n = 0; for (auto& c : b.companies) n += c.men; return n; }

int main() {
    Battle a = small(7);
    const int whole = men(a);
    check(whole > 1000, "companies on the field: men", whole);
    for (int i = 0; i < 60; ++i) a.step();
    a.torn = {{-3, 2, {4, 0, 1}, -1}, {10, 40, {9, 2, 0}, 700}};
    Battle b = a;
    check(a.move(a.ground, 0, 0) && b.move(plain(512, 768), 32 * 128, 32 * 256), "a battle can be put on larger ground", b.ground.w);
    bool same = true;
    for (size_t i = 0; i < a.companies.size(); ++i) same &= b.companies[i].x == a.companies[i].x + 128 * 320 && b.companies[i].y == a.companies[i].y + 256 * 320;
    check(same, "and everybody stands where he stood", 1);
    check(b.torn.size() == 2 && b.torn[0].x == -3 + 64 && b.torn[0].y == 2 + 128 && b.torn[1].x == 74 && b.torn[1].count[0] == 9 && b.torn[1].lit == 700, "and the shelled ground is where it was", (long long)b.torn.size());
    check(b.move(b.ground, -32 * 128, -32 * 256) && b.torn[0].x == -3 && b.torn[0].count[2] == 1 && b.move(b.ground, 32 * 128, 32 * 256), "    also what lay outside for a while", 1);
    for (int i = 0; i < 90; ++i) a.step(), b.step();
    int off = 0, far = 0;
    for (size_t i = 0; i < a.companies.size(); ++i) off += std::abs(a.companies[i].men - b.companies[i].men), far = std::max(far, std::abs(b.companies[i].x - a.companies[i].x - 128 * 320) + std::abs(b.companies[i].y - a.companies[i].y - 256 * 320));
    check(men(a) < whole - 50, "it goes on: men lost", whole - men(a));
    check(off == 0 && far == 0, "to the same losses, man by man, in the same places", off + far);

    Battle c = small(7), d = small(9);
    for (int i = 0; i < 45; ++i) c.step(), d.step();
    const int before = men(c) + men(d);
    const size_t n = c.companies.size();
    check(c.move(plain(512, 512), 0, 0) && d.move(c.ground, 8000, 8000), "two battles come onto one ground", 1);
    c.torn = {{130, 130, {2, 0, 0}, -1}}, d.torn = {{130, 130, {3, 1, 0}, 800}, {131, 130, {1, 0, 0}, -1}};
    Battle e = d;
    e.step();
    check(!c.absorb(std::move(e)), "but not when their clocks differ", 1);
    check(c.absorb(std::move(d)) && c.companies.size() == 2 * n && men(c) == before, "and become one: men", men(c));
    check(c.torn.size() == 2 && c.torn[0].count[0] == 5 && c.torn[0].count[1] == 1 && c.torn[0].lit == 800, "and their shelled ground is one", (long long)c.torn.size());
    bool ids = true, sound = true;
    for (size_t i = 0; i < c.companies.size(); ++i) for (size_t j = 0; j < i; ++j) ids &= c.companies[i].id != c.companies[j].id;
    for (size_t i = 0; i < c.battalions.size(); ++i) for (int k : c.battalions[i].companies) sound &= c.companies[size_t(k)].battalion == int(i);
    for (size_t i = 0; i < c.headquarters.size(); ++i) for (int k : c.headquarters[i].battalions) sound &= c.battalions[size_t(k)].hq == int(i);
    check(ids && sound, "with every company under its battalion, and no two with one chance", 1);
    Battle f;
    f.ground = c.ground;
    check(f.load(c.save()) && f.hash() == c.hash(), "it can be saved and opened", 1);
    for (int i = 0; i < 60; ++i) c.step(), f.step();
    check(f.hash() == c.hash() && men(c) < before, "and fights on: men lost", before - men(c));
    printf("%d failures\n", failed);
    return failed != 0;
}
