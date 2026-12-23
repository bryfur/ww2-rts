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
    const std::string his = d.headquarters.empty() || d.headquarters[0].battalions.empty() ? "" : d.battalions[size_t(d.headquarters[0].battalions[0])].name;
    const size_t staffs = c.headquarters.size();
    if (!his.empty()) d.headquarters[0].kept = {d.headquarters[0].battalions[0]}, d.keen = true, d.fires.push_back({d.headquarters[0].side, d.tick + 5, d.tick + 9, 9000, 9000, false, 0, true});
    Battle e = d;
    e.step();
    check(!c.absorb(std::move(e)), "but not when their clocks differ", 1);
    check(c.absorb(std::move(d)) && c.companies.size() == 2 * n && men(c) == before, "and become one: men", men(c));
    check(c.torn.size() == 2 && c.torn[0].count[0] == 5 && c.torn[0].count[1] == 1 && c.torn[0].lit == 800, "and their shelled ground is one", (long long)c.torn.size());
    if (!his.empty()) check(c.keen && c.headquarters[staffs].kept.size() == 1 && c.battalions[size_t(c.headquarters[staffs].kept[0])].hq == int(staffs) && c.fires.back().by == int(staffs), "whom he keeps in his hand is still the same battalion, and his fires are his", c.headquarters[staffs].kept[0]);
    else check(false, "no staff in this battle: nothing tested");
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

    {   // What each side wants of a bridge or a work, and what it has seen, holds after two battles have become one, whichever takes the other in (93).
        const Side me = Side::Poland, he = Side::Germany;
        for (const bool mine : {false, true}) {
            Battle g = small(3), k = small(5);
            const std::vector<Bridge> stand{{.id = 1, .x = 2000, .y = 2000, .length = 50}, {.id = 2, .x = 2000, .y = 6000, .length = 50, .state = Bridge::Prepared, .by = he, .since = 700}, {.id = 3, .x = 6000, .y = 2000, .length = 50, .state = Bridge::Prepared, .by = me, .since = 700, .fuse = 800}, {.id = 4, .x = 6000, .y = 6000, .length = 50, .state = Bridge::Blown, .by = he, .known = 1, .since = 700}};
            std::vector<Bunker> works(2);
            for (int w = 0; w < 2; ++w) works[size_t(w)].id = uint64_t(w + 1), works[size_t(w)].x = 7000, works[size_t(w)].y = 7000 + w * 200, works[size_t(w)].stands = works[size_t(w)].built = 200, works[size_t(w)].side = me;
            works[1].state = Bunker::Blown, works[1].by = me, works[1].since = 700, works[1].known = 1 << int(me);
            for (Battle* b : {&g, &k}) b->add(stand), b->add(works);
            Battle& his = mine ? g : k;                         // the one he leads
            check(his.spare(0, me, true) && his.spare(2, me, true) && his.spareWork(0, me, true), "wishes are given", mine);
            his.bridges[1].known |= 4 << int(me), his.bridges[3].known |= 1 << int(me), his.bunkers[1].known |= 1 << int(he);
            check(g.absorb(std::move(k)) && g.bridges.size() == 4 && g.bunkers.size() == 2, "two battles over the same bridges become one", mine);
            check(g.bridgeAs(g.bridges[0], me).spared && !g.bridgeAs(g.bridges[0], he).spared, "a bridge he wants to stand is still to stand (93)", mine);
            check(g.bridgeAs(g.bridges[1], me).state == Bridge::Prepared && g.bridgeAs(g.bridges[1], me).by == he, "    charges his engineers have found are still known (93)", mine);
            check(g.bridgeAs(g.bridges[2], me).spared && g.bridges[2].fuse < 0, "    and his own charges wait for his word, not for a minute of the other battle (92, 93)", mine);
            check(g.bridgeAs(g.bridges[3], me).state == Bridge::Blown, "    and what he has seen he has seen", mine);
            check(g.bunkersAs(me)[0].spared && !g.bunkersAs(he)[0].spared && g.bunkersAs(he)[1].gone(), "    the same of works (93)", mine);
        }
    }
    printf("%d failures\n", failed);
    return failed != 0;
}
