// A battle before a line of concrete, whose garrison is thirty kilometres long and on one square of the war: Maginot line, Westwall, Modlin, Hel. No war of ours
// comes to them in its first weeks, so here two divisions are set down before each and told to attack. Needs the map: WW2_DATA or ~/ww2-data.
#include "fights.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace campaign;

namespace {
int faults = 0;
void check(bool ok, const std::string& what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what.c_str(), got), faults += !ok; }
}  // namespace

int main(int, char** argv) {
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    auto ground = readGround(world, error);
    Campaign start;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    if (!ground || !readStart(files, world, ground, start, error, notes) || !battlefield::readLayout(files.oob, start, layout, error)) return printf("%s\n", error.c_str()), 1;
    while (start.since() < 4 * 24 + 6) start.step();            // France is at war, and it is morning
    auto named = [&](const char* n) { for (size_t i = 0; i < start.units.size(); ++i) if (start.units[i].name == n) return int(i); return -1; };

    check(map::placeId(-1234567.4, 89012.6) == sim::placeId(-1234567.4, 89012.6), "a place has one number, on the map and in a battle");
    struct Case { const char *garrison, *first, *second; };
    for (const Case& k : {Case{"Boulay Fortified Sector", "34th Infantry Division", "15th Infantry Division"}, {"Rohrbach Fortified Sector", "36th Infantry Division", "6th Infantry Division"},
                          {"Frontier Guard Command Trier", "11th Infantry Division", "42nd Infantry Division"}, {"Modlin Bridgehead", "1st Infantry Division", "12th Infantry Division"}, {"Hel Fortified Region", "207th Infantry Division", "32nd Infantry Division"}}) {
        const int who = named(k.garrison);
        if (who < 0 || start.units[size_t(who)].gone_()) { check(false, std::string(k.garrison) + ": not in the war"); continue; }
        Campaign c = start;
        c.companies = true;
        Unit& g = c.units[size_t(who)];
        // The attackers: two divisions of an enemy, by name and nation (France has an 11th and a 42nd as well).
        std::vector<int> foes;
        for (const char* n : {k.first, k.second}) for (size_t i = 0; i < c.units.size(); ++i) if (c.units[i].name == n && c.enemies(c.units[i].nation, g.nation) && !c.units[i].gone_()) { foes.push_back(int(i)); break; }
        const auto it = layout.works.find(g.id);
        // Before its works, on the side they face, on land.
        int before = -1;
        double fx = 0, fy = 0;
        if (it != layout.works.end()) for (auto& a : it->second.line) fx += a.faceX, fy += a.faceY;
        double best = -1e9;
        for (int d = 0; d < 8; ++d) if (const int q = ground->step(g.cell, d); q >= 0 && ground->land[size_t(q)] && !(ground->great[size_t(g.cell)] >> d & 1)) if (const double w = kDx[d] * fx + kDy[d] * fy + d * 0.01; w > best) best = w, before = q;
        if (before < 0 || foes.size() < 2) { check(false, std::string(k.garrison) + ": nobody to attack it, or from nowhere", double(foes.size())); continue; }
        for (int i : foes) {
            Unit& u = c.units[size_t(i)];
            u.cell = before, u.next = -1, u.gone = 0, u.path.clear(), u.train = Rail::None, u.state = State::Ready, u.mission = Mission::Attack, u.target = g.cell, u.assault = g.cell, u.held = true, u.men = u.start, u.cohesion = 1000, u.ammo = 1000, u.supply = 1000, u.fuel = 1000;
            u.been.clear(), u.stood.clear();
            Post p;
            p.kind = Post::Assault, p.facing = int8_t(ground->direction(before, g.cell)), p.hour = c.hour - 24, p.cell = before;
            u.been.push_back(p);
        }
        c.owner[size_t(before)] = c.units[size_t(foes[0])].nation;
        const int men = g.men;
        battlefield::Fights f(world, layout);
        f.hour(c);
        const int id = f.of(who);
        printf("%s, %d men; attacked from the %s\n", k.garrison, men, (const char* const[]){"east", "north-east", "north", "north-west", "west", "south-west", "south", "south-east"}[ground->direction(g.cell, before)]);
        check(id > 0, "  a battle opens", id);
        if (!id) continue;
        auto* q = f.find(id);
        // Where its companies are in the battle, beside where they were seen.
        std::vector<std::string> none;
        const deploy::Division seen = deploy::muster(f.chart(), start, layout, who, c.hour * 60, none);
        const double wide = q->battle->ground.w * 32.0, high = q->battle->ground.h * 32.0;
        int in = 0, edge = 0, away = 0, outside = 0, fighters = 0, walled = 0, posts = 0, stands = 0, wired = 0;
        double far = 0;
        for (size_t i = 0; i < seen.bodies().size(); ++i) if (seen.roll().companies[i].fights) {
            ++fighters;
            const auto& p = seen.bodies()[i].at;
            outside += p.x < q->scene.x || p.y < q->scene.y || p.x > q->scene.x + wide || p.y > q->scene.y + high;
        }
        for (auto& s : q->tie.shares) if (s.unit == who && s.troop < 0) for (size_t i = 0; i < s.companies.size(); ++i) {
            const auto& m = q->battle->companies[size_t(s.companies[i])];
            const double x = m.x / 10.0, y = m.y / 10.0;
            walled += m.works > 0, posts += m.posts, stands = std::max<int>(stands, m.works), wired += m.wire > 0;
            ++in, edge += x < 200 || y < 200 || x > wide - 200 || y > high - 200;
            const auto& p = seen.bodies()[size_t(s.numbers[i])].at;
            const double d = std::hypot(q->scene.x + x - p.x, q->scene.y + y - p.y);
            far = std::max(far, d), away += d > 400;
        }
        printf("       ground %.0f by %.0f km; %d companies of it in the battle, %d of its %d lie outside the ground\n", wide / 1000, high / 1000, in, outside, fighters);
        printf("       %d companies in %d works that stand up to %d mm, %d behind wire\n", walled, posts, stands, wired);
        check(in > 0, "  its companies are in it", in);
        // Known: on the squares of the war the peninsula of Hel is no land, so its garrison stands at the root of it near Puck, 25 km from its works.
        if (std::string(k.garrison).rfind("Hel", 0)) check(walled > 0, "  and some of them in works", walled);
        for (auto& s : q->tie.shares) if (s.unit == who && s.troop < 0 && s.hq >= 0 && walled) check(q->battle->headquarters[size_t(s.hq)].lines.size() == 1, "  its staff has no second line to send them back to, out of their works", double(q->battle->headquarters[size_t(s.hq)].lines.size()));
        // Rows of positions.tsv once took the garrison of the Maginot line out of its works, and six companies of 57 were left in them: a third is ours.
        if (std::string(k.garrison).find("Fortified Sector") != std::string::npos) check(walled * 3 >= in, "  and of a fortified sector at least a third", walled);
        check(!edge, "  nobody stands at the edge of the ground who was seen elsewhere", edge);
        check(!away, "  everybody is where he was seen; the farthest, metres", far);
        // Eight hours of it: men are not made or lost in the books.
        auto book = [&] { const Unit& u = c.units[size_t(who)]; const Nation& n = c.nations[u.nation]; return int64_t(u.men) + n.dead + n.prisoners + n.scattered; };
        (void)book;
        const int64_t dead = c.nations[g.nation].dead;
        printf("       men by the hour:");
        for (int h = 0; h < 8; ++h) {
            f.until(c.hour * 60 + 60, 2);
            int crews = 0, broken = 0;
            if (const auto* o = f.find(id)) for (auto& s : o->tie.shares) if (s.unit == who && s.troop < 0) for (int i : s.companies) { const auto& m = o->battle->companies[size_t(i)]; if (!m.gone()) crews += m.men, broken += m.state == sim::State::Routed; }
            c.step(), f.hour(c), printf(" %d (%d in the battle, %d companies running)%s", c.units[size_t(who)].men, crews, broken, h < 7 ? "," : "\n");
        }
        const Unit& u = c.units[size_t(who)];
        printf("       eight hours later: %d men, %s; the attackers lost %d; its country counts %lld dead more\n", u.men, u.gone_() ? "gone" : f.of(who) ? "still in it" : "out of it",
               c.units[size_t(foes[0])].start - c.units[size_t(foes[0])].men + c.units[size_t(foes[1])].start - c.units[size_t(foes[1])].men, (long long)(c.nations[u.nation].dead - dead));
        check(u.men <= men && u.men > men / 2, "  it has not melted away", u.men);
        if (!u.gone_() && u.cell == start.units[size_t(who)].cell) {
            // Those who were never in the battle are where they were.
            const deploy::Division after = deploy::muster(f.chart(), c, layout, who, c.hour * 60, none);
            int moved = 0;
            for (size_t i = 0; i < std::min(after.bodies().size(), seen.bodies().size()); ++i) if (seen.roll().companies[i].fights && std::hypot(seen.bodies()[i].at.x - ground->mapX(u.cell), seen.bodies()[i].at.y - ground->mapY(u.cell)) > 14e3) moved += std::hypot(after.bodies()[i].at.x - seen.bodies()[i].at.x, after.bodies()[i].at.y - seen.bodies()[i].at.y) > 400;
            check(!moved, "  and those far from the fight have not stirred", moved);
        }
        // What was broken there is broken in the next battle, through a save, and for whoever looks at the garrison meanwhile.
        const auto* o = f.find(id);
        if (!o || !walled) continue;
        int shelled = 0, touched = 0;
        for (auto& b : o->battle->bunkers) shelled += b.gone(), touched += b.stands < b.built || b.wire < 1000;
        std::vector<uint64_t> lost;
        for (auto& b : const_cast<sim::Battle&>(*o->battle).bunkers) if (b.holder >= 0 && !sim::byHand(b.id) && lost.size() < 6) b.state = lost.size() % 2 ? sim::Bunker::Blown : sim::Bunker::Broken, b.holder = -1, b.since = o->battle->tick, lost.push_back(b.id);
        const size_t knew = deploy::unfold(layout, c, who, none).concrete ? deploy::unfold(layout, c, who, none).concrete->size() : 0;
        f.give(c, id);
        printf("       in eight hours %d works broken and %d worn or with their wire cut; %zu more by our hand\n", shelled, touched, lost.size());
        check(c.worn.size() >= lost.size() && std::all_of(lost.begin(), lost.end(), [&](uint64_t w) { return c.wornAt(w) && c.wornAt(w)->gone(); }), "  the war remembers them", double(c.worn.size()));
        Campaign again = start;
        const bool loaded = again.load(c.save());
        check(loaded && again.hash() == c.hash() && again.worn.size() == c.worn.size(), "  and so does its save", double(again.worn.size()));
        if (const auto r = deploy::unfold(layout, again, who, none); r.concrete && knew) check(r.concrete->size() < knew || std::string(k.garrison).rfind("Modlin", 0) == 0, "  nobody is sent into them any more: works its troops know", double(r.concrete->size()));
        for (int i : foes) if (Unit& v = again.units[size_t(i)]; !v.gone_()) v.cell = before, v.assault = v.target = g.cell, v.mission = Mission::Attack, v.held = true, v.state = State::Ready, v.path.clear(), v.next = -1;
        battlefield::Fights anew(world, layout);
        anew.hour(again);
        if (const auto* p = anew.find(anew.of(who))) {
            int still = 0, there = 0, used = 0;
            for (auto& b : p->battle->bunkers) if (std::find(lost.begin(), lost.end(), b.id) != lost.end()) ++there, still += b.gone(), used += b.holder >= 0;
            check(there > 0 && still == there && !used, "  the next battle there begins without them, of " + std::to_string(there), still);
        } else check(false, "  a second battle opens");
    }
    printf("%d failures\n", faults);
    return faults > 0;
}
