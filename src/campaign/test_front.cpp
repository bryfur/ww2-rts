// A front that armies hold, front.cpp. The gate of docs/orders.md, step 3: nothing is built on it before all of this holds. France in 1939, two armies
// along the border with Belgium and Luxembourg, in peace with both. Needs the map: WW2_DATA.
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
using namespace campaign;

namespace {
int failures = 0;
void check(bool ok, const std::string& what, double got) { printf("%s  %-108s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; }
}

int main(int, char** argv) {
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, "", "France")) return printf("FAIL  %s\n", error.c_str()), 1;
    const Ground& g = *ground;
    auto id = [&](const char* name) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == name) return uint8_t(i); return uint8_t(0); };
    const uint8_t fr = id("France"), be = id("Belgium"), lu = id("Luxembourg");
    const uint64_t both = 1ull << be | 1ull << lu;
    auto hours = [](Campaign& a, int n) { for (int i = 0; i < n; ++i) a.step(); };
    auto under = [](const Campaign& a, int h) { std::vector<int> v; for (size_t i = 0; i < a.units.size(); ++i) if (!a.units[i].gone_()) for (int k = a.units[i].hq; k >= 0; k = a.hqs[size_t(k)].parent) if (k == h) { v.push_back(int(i)); break; } return v; };
    hours(c, 40 * 24);                                          // until everybody has been called up
    check(!c.enemies(fr, be) && c.player == fr, "in peace with Belgium after forty days", c.nations[be].foes != 0);

    {   // The border itself: every square of ours that touches theirs, once, in order, and nothing else.
        const Border b = c.border(fr, both);
        std::set<int> want, have;
        for (int q : g.landCells) if (c.friends(fr, c.owner[size_t(q)])) for (int d = 0; d < 8; d += 2) if (const int o = g.step(q, d); o >= 0 && g.land[size_t(o)] && (both >> c.owner[size_t(o)] & 1)) want.insert(q);
        size_t jumps = 0, most = 0;
        for (auto& p : b.pieces) { have.insert(p.begin(), p.end()), most = std::max(most, p.size()); for (size_t k = 1; k < p.size(); ++k) jumps += g.apart(p[k - 1], p[k]) > 3; }
        for (auto& p : b.rings) have.insert(p.begin(), p.end());
        check(want == have && !jumps && b.pieces.size() == 1, "the border from the sea to the Moselle in one piece: squares", double(most));
        const auto& l = b.pieces[0];
        check(g.mapX(l.front()) < g.mapX(l.back()) && b.pieces == c.border(fr, both).pieces, "from left to right, as one who looks north sees it", 1);
    }

    // Two armies near it, of those that have the most divisions there.
    const Border all = c.border(fr, both);
    std::vector<std::pair<double, int>> near;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == fr && c.hqs[h].level == 2) if (const auto v = under(c, int(h)); v.size() >= 6) {
        double d = 1e18;
        for (int q : all.pieces[0]) d = std::min(d, g.metres(q, c.hqs[h].cell));
        near.push_back({d, int(h)});
    }
    std::sort(near.begin(), near.end());
    if (near.size() < 2) return printf("FAIL  no two armies there\n"), 1;
    const std::vector<int> armies{near[0].second, near[1].second};
    Directive d;
    d.stance = Stance::Hold, d.against = both;
    bool yes = true;
    for (int h : armies) yes &= bool(c.direct(h, d));
    printf("      %s and %s, %zu and %zu divisions\n", c.hqs[size_t(armies[0])].name.c_str(), c.hqs[size_t(armies[1])].name.c_str(), under(c, armies[0]).size(), under(c, armies[1]).size());
    std::vector<int> men, works;                                // those in works stay there
    for (int h : armies) for (int i : under(c, h)) (c.types[size_t(c.units[size_t(i)].type)].kind == Type::Fortress ? works : men).push_back(i);
    auto cells = [&](const Campaign& a) { std::map<int, int32_t> m; for (int i : men) if (!a.units[size_t(i)].gone_()) m[i] = a.units[size_t(i)].cell; return m; };
    auto posts = [&](const Campaign& a) { std::map<int, int32_t> m; for (int i : men) if (!a.units[size_t(i)].gone_() && !a.units[size_t(i)].held) m[i] = a.units[size_t(i)].post; return m; };
    auto covered = [&](const Campaign& a, int& gaps, float& worst) {
        const FrontView v = a.front(armies[0]);
        bool whole = !v.pieces.empty();
        gaps = 0, worst = 0;
        for (size_t p = 0; p < v.pieces.size(); ++p) {
            std::vector<int> by(v.pieces[p].size());
            for (auto& q : v.parts) if (q.piece == int(p)) { if (q.unit < 0) ++gaps; else worst = std::max(worst, q.load); for (int k = q.first; k <= q.last; ++k) ++by[size_t(k)]; }
            for (int n : by) whole &= n == 1;
        }
        return whole;
    };
    hours(c, 12 * 24);
    int gaps = 0, there = 0, back = 0;
    float worst = 0;
    const bool whole = covered(c, gaps, worst);
    for (int i : men) { const Unit& u = c.units[size_t(i)]; there += u.post >= 0 && u.cell == u.post, back += u.spare; }
    check(yes && whole && !gaps, "every square of the front has one division that answers for it: km a battalion at the thinnest", worst);
    printf("      of %zu divisions %d stand at their posts; on average %.1f km a battalion\n", men.size(), there, c.front(armies[0]).need / std::max(1.0f, c.front(armies[0]).men));
    auto who = [&](const Campaign& a) { for (int i : men) if (const Unit& u = a.units[size_t(i)]; !u.gone_() && u.cell != u.post) printf("      not at its post: %s, state %d, mission %d, %s%d squares from it, target %s, held %d, detached %d h, told %d, train %d, path %zu, reason %s, battalions %d\n", u.name.c_str(), int(u.state), int(u.mission), u.spare ? "reserve, " : "", u.post >= 0 ? g.apart(u.cell, u.post) : -1, u.target == u.post ? "its post" : a.place(u.target).c_str(), u.held, std::max(0, u.detached - a.hour), u.told, int(u.train), u.path.size(), words(u.reason), a.types[size_t(u.type)].battalions); };
    if (std::getenv("WW2_FIGHTS")) who(c);
    if (std::getenv("WW2_FIGHTS")) for (auto& p : c.front(armies[0]).parts) if (p.unit >= 0) { const Unit& u = c.units[size_t(p.unit)]; printf("      squares %2d to %2d: %-46s %-10s %2d battalions, %.1f km each\n", p.first, p.last, u.name.c_str(), u.hq >= 0 ? c.hqs[size_t(u.hq)].name.c_str() : "", c.types[size_t(u.type)].battalions, p.load); }
    int fourth = 0;                                             // one in four of each army, once it has four
    for (int h : armies) { int n = 0; for (int i : under(c, h)) n += std::find(men.begin(), men.end(), i) != men.end(); fourth += n / 4; }
    check(there >= int(men.size()) - 3 && back == fourth, "twelve days later they are at their posts, one in four behind the front: in reserve", back);
    {   // Corps together, armies side by side.
        const FrontView v = c.front(armies[0]);
        int changes = 0, corps = 0;
        std::set<int> staffs;
        int last = -1;
        for (auto& p : v.parts) if (std::find(men.begin(), men.end(), p.unit) != men.end()) { const int h = c.units[size_t(p.unit)].hq; staffs.insert(h); if (h != last) ++changes; last = h; }
        corps = int(staffs.size());
        check(changes == corps, "every corps in one stretch: corps", corps);
    }

    // Thirty quiet days, from when the last ones are there: up to three may still be on their way.
    for (int day = 0; day < 4 && [&] { for (int i : men) if (const Unit& u = c.units[size_t(i)]; !u.gone_() && u.cell != u.post) return true; return false; }(); ++day) hours(c, 24);
    Campaign half = c;
    {
        const auto was = cells(c), stood = posts(c);
        int walked = 0;
        std::set<int> told;
        for (int day = 0; day < 30; ++day) {
            hours(c, 24);
            if (day == 14) half = c;
            for (auto [i, q] : cells(c)) walked += q != was.at(i);
            for (auto [i, q] : posts(c)) if (q != stood.at(i) && told.insert(i).second) printf("      on day %d %s gets another post, %d squares off; in reserve %d; %d men of %d\n", day + 1, c.units[size_t(i)].name.c_str(), g.apart(q, stood.at(i)), c.units[size_t(i)].spare, c.units[size_t(i)].men, c.units[size_t(i)].start);
        }
        if (walked && std::getenv("WW2_FIGHTS")) puts("      after thirty days"), who(c);
        check(!walked, "thirty quiet days, and no division marches: division-days away from its place", walked);
        Campaign again = half;
        const bool read = again.load(half.save());
        hours(again, 15 * 24);
        check(read && again.hash() == c.hash(), "saved in the middle, read and gone on with: the same", 1);
    }
    {   // Two are taken out and one is destroyed: the line closes. Only limits and the reserve have changed.
        Campaign a = c;
        const FrontView v = a.front(armies[0]);
        std::vector<int> line;
        for (auto& p : v.parts) if (std::find(men.begin(), men.end(), p.unit) != men.end()) line.push_back(p.unit);
        const size_t m = line.size() / 2;
        const auto before = posts(a);
        std::set<int> spares;
        for (int i : men) if (a.units[size_t(i)].spare) spares.insert(i);
        // Out of the smaller army, until its reserve is more than one in four.
        std::vector<int> small, taken;
        for (int h : armies) { std::vector<int> v; for (int i : under(c, h)) if (std::find(men.begin(), men.end(), i) != men.end()) v.push_back(i); if (small.empty() || v.size() < small.size()) small = v; }
        size_t back = 0;
        for (int i : small) back += spares.count(i);
        for (int i : line) if (std::find(small.begin(), small.end(), i) != small.end() && (small.size() - taken.size()) / 4 >= back) taken.push_back(i);
        for (int i : taken) a.order(i, Mission::Hold, a.units[size_t(*spares.begin())].cell);
        printf("      taken out: %zu of %zu\n", taken.size(), small.size());
        size_t third = m;
        while (std::find(small.begin(), small.end(), line[third]) != small.end() && third + 1 < line.size()) ++third;
        Unit& dead = a.units[size_t(line[third])];
        dead.men = 0, dead.state = State::Destroyed, dead.next = -1, dead.path.clear();
        hours(a, 6 * 24);
        int moved = 0, used = 0, g2 = 0;
        float thin = 0;
        const bool closed = covered(a, g2, thin);
        for (auto [i, q] : posts(a)) if (before.count(i) && before.at(i) != q) spares.count(i) ? ++used : ++moved;
        check(used > 0, "and of the reserve goes in what is more than one in four", used);
        check(closed && !g2 && !moved, "some taken out and one destroyed: the line closes, and of those who stay nobody has moved but the reserve", moved);
        printf("      %d of the reserve went in; %.1f km a battalion at the thinnest\n", used, thin);
        // Given back, they go to their posts again.
        a.release(taken[0]);
        hours(a, 10 * 24);
        printf("      %s: post %d, before %d, %d squares from it, mission %d, held %d, told %d\n", a.units[size_t(taken[0])].name.c_str(), a.units[size_t(taken[0])].post, before.at(taken[0]), g.apart(a.units[size_t(taken[0])].cell, before.at(taken[0])), int(a.units[size_t(taken[0])].mission), a.units[size_t(taken[0])].held, a.units[size_t(taken[0])].told);
        check(a.units[size_t(taken[0])].cell == before.at(taken[0]), "one of them is given back: it goes to its old post", 1);
    }
    {   // Pushed back forty kilometres in one place: nobody further than two divisions away moves.
        Campaign a = c;
        const FrontView v = a.front(armies[0]);
        std::vector<int> line;
        for (auto& p : v.parts) if (std::find(men.begin(), men.end(), p.unit) != men.end()) line.push_back(p.unit);
        const size_t m = line.size() / 2;
        const int32_t at = a.units[size_t(line[m])].post;
        const auto before = posts(a);
        std::set<int> spares;
        for (int i : men) if (a.units[size_t(i)].spare) spares.insert(i);
        int lost = 0;
        for (int q : g.landCells) if (a.owner[size_t(q)] == fr && g.metres(q, at) < 41e3 && g.mapY(q) <= g.mapY(at) + 8000 && std::abs(g.mapX(q) - g.mapX(at)) < 12e3) a.owner[size_t(q)] = be, ++lost;
        hours(a, 6 * 24);
        int wrong = 0, near_ = 0, g2 = 0;
        float thin = 0;
        const bool closed = covered(a, g2, thin);
        for (size_t k = 0; k < line.size(); ++k) if (a.units[size_t(line[k])].post != before.at(line[k])) { const bool far = k + 2 < m || k > m + 2; far ? ++wrong : ++near_; if (far) printf("      %s, %d places off, moved %d squares\n", a.units[size_t(line[k])].name.c_str(), int(k) - int(m), g.apart(a.units[size_t(line[k])].post, before.at(line[k]))); }
        check(lost > 6 && closed && !g2 && !wrong && near_ > 0, "pushed back forty kilometres in one place: divisions farther than two away that moved", wrong);
        printf("      %d squares lost, %d divisions near by moved, %.1f km a battalion at the thinnest\n", lost, near_, thin);
    }
    {   // A corps he gives an order of its own does that, and the front of its army does not fetch it back. Findings 124 and 134.
        Campaign a = c;
        int corps = -1;
        std::vector<int> his;
        for (size_t h = 0; h < a.hqs.size() && his.size() < 2; ++h) if (a.hqs[h].level == 1 && std::find(armies.begin(), armies.end(), int(a.hqs[h].parent)) != armies.end()) { corps = int(h), his.clear(); for (int i : under(a, corps)) if (std::find(men.begin(), men.end(), i) != men.end()) his.push_back(i); }
        Directive e;
        e.stance = Stance::Hold, e.line = {a.ground->cellAt(a.ground->mapX(a.units[size_t(his[0])].cell) - 60e3, a.ground->mapY(a.units[size_t(his[0])].cell) - 60e3)};
        const bool good = bool(a.direct(corps, e));
        hours(a, 9 * 24);                                       // its divisions may lie a hundred kilometres apart since general staffs move them
        std::map<int, int32_t> to;
        int swings = 0, posts_ = 0, far = 0, gaps_ = 0;
        float thin = 0;
        for (int i : his) to[i] = a.units[size_t(i)].target;
        for (int h = 0; h < 48; ++h) { hours(a, 1); for (int i : his) swings += a.units[size_t(i)].target != to[i] || a.units[size_t(i)].nextTarget >= 0, posts_ += a.units[size_t(i)].post >= 0; }
        for (int i : his) far = std::max(far, g.apart(a.units[size_t(i)].cell, e.line[0]));
        const bool closed = covered(a, gaps_, thin);
        check(good && !swings && !posts_ && far <= 3 && closed, "a corps with an order of its own goes there and stays: hours in which it was told something else", swings);
    }
    {   // One is sent away by rail: it stays there, and its neighbours have what it held. Finding 126.
        Campaign a = c;
        int gone = -1;
        const int paris = [&] { for (auto& t : g.cities) if (t.name == "Paris") return int(t.cell); return -1; }();
        for (int i : men) if (gone < 0 && !a.units[size_t(i)].spare && a.byRail(i, paris)) gone = i;
        bool counted = false;
        for (auto& p : a.front(armies[0]).parts) counted |= p.unit == gone;
        hours(a, 12 * 24);
        check(gone >= 0 && !counted && g.apart(a.units[size_t(gone)].cell, paris) <= 6, "one is sent to Paris by rail, and is there twelve days later: squares off", gone < 0 ? 99 : g.apart(a.units[size_t(gone)].cell, paris));
        a.release(gone), hours(a, 14 * 24);
        check(a.units[size_t(gone)].post >= 0 && a.units[size_t(gone)].cell == a.units[size_t(gone)].post, "let go, it comes back to the front", 1);
    }
    {   // Sent home after a crisis, a division has no post any more; and an army that gets a front is not fetched elsewhere by its country. Findings 130 and 131.
        Campaign a = c;
        int i = -1;
        for (int k : men) if (i < 0 && !a.units[size_t(k)].spare && a.units[size_t(k)].camp >= 0 && g.apart(a.units[size_t(k)].camp, a.units[size_t(k)].post) > 8) i = k;
        Unit& u = a.units[size_t(i)];
        u.dismissed = a.hour, u.mission = Mission::Withdraw, u.target = u.camp, u.nextTarget = -1, u.path.clear();
        const int away = g.apart(u.cell, u.camp);
        int held = 0;
        for (int h = 0; h < 5 * 24; ++h) a.units[size_t(i)].dismissed = a.hour, hours(a, 1), held += a.units[size_t(i)].mission == Mission::Hold && a.units[size_t(i)].target != a.units[size_t(i)].camp;
        check(!held && a.units[size_t(i)].post < 0 && g.apart(a.units[size_t(i)].cell, a.units[size_t(i)].camp) < away, "one is sent home: hours in which the front fetched it back", held);
        Deployment e;
        e.hour = a.hour + 90 * 24, e.nation = fr, e.against = 1ull << id("Germany"), e.hqs = {armies[0], armies[1]}, e.place = {a.units[size_t(i)].camp, a.units[size_t(i)].camp};
        a.deployments.push_back(e);
        a.direct(armies[0], d);
        check(a.deployments.back().hqs == std::vector<int32_t>{armies[1]} && a.deployments.back().place.size() == 1, "an army with a front is out of what is gathered elsewhere", 1);
    }
    {   // Two on the last square of a piece: nobody's part lies beyond the end. Finding 132.
        Campaign a = c;
        const FrontView v = a.front(armies[0]);
        const size_t last = v.pieces[0].size() - 1;
        int k = 0;
        for (int i : men) if (k < 2 && !a.units[size_t(i)].spare) a.units[size_t(i)].post = v.pieces[0][last], ++k;
        int out = 0;
        for (auto& p : a.front(armies[0]).parts) out += p.first < 0 || size_t(p.first) >= v.pieces[size_t(p.piece)].size() || size_t(std::max(0, p.last)) >= v.pieces[size_t(p.piece)].size();
        check(!out, "two posts on the last square: parts that begin beyond it", out);
    }
    {   // Drawn again a little shorter: who stands on it stays. Finding 128.
        Campaign a = c;
        const auto line = a.front(armies[0]).pieces[0];
        Directive e = d;
        e.from = line[3], e.to = line.back();
        const auto before = posts(a);
        std::map<int, bool> back_;
        for (int i : men) back_[i] = a.units[size_t(i)].spare;
        bool good = true;
        for (int h : armies) good &= bool(a.direct(h, e));
        hours(a, 3 * 24);
        int moved = 0;
        for (auto [i, q] : posts(a)) if (std::find(line.begin(), line.begin() + 3, before.at(i)) == line.begin() + 3) { const bool dug = q == before.at(i) && a.units[size_t(i)].spare == back_[i]; moved += !dug; if (!dug) printf("      %s\n", a.units[size_t(i)].name.c_str()); }
        check(good && moved <= 1, "the front drawn again, three squares shorter: divisions that move though their post is still on it (one may, from the reserve)", moved);
    }
    {   // The country behind it is joined to ours: the front is over, and that is said once. Finding 125.
        Campaign a = c;
        for (int q : g.landCells) if (both >> a.owner[size_t(q)] & 1) a.owner[size_t(q)] = fr;
        const size_t said = a.events.size();
        hours(a, 3 * 24);
        int times = 0, left = 0;
        for (size_t k = said; k < a.events.size(); ++k) times += a.events[k].what == Event::Front;
        for (int i : men) left += a.units[size_t(i)].post >= 0;
        check(times == 1 && !left && a.hqs[size_t(armies[0])].running.stance == Stance::Halt, "the neighbour is gone: said so many times, and they halt", times);
    }
    {   // An army of his own, raised while the game runs, out of divisions of several corps.
        Campaign a = c;
        const int own = a.raise(fr, "Group of the North", a.hqs[size_t(armies[0])].cell);
        std::vector<int> mine;
        std::set<int> corps;
        for (int i : men) if (mine.size() < 6 && !corps.count(a.units[size_t(i)].hq)) corps.insert(a.units[size_t(i)].hq), mine.push_back(i);
        for (int i : men) if (mine.size() < 6 && std::find(mine.begin(), mine.end(), i) == mine.end()) mine.push_back(i);
        bool good = own >= 0;
        for (int i : mine) good &= a.assign(i, own) == Answer::Yes;
        Directive e;
        e.stance = Stance::Hold, e.against = both, e.from = all.pieces[0].front(), e.to = all.pieces[0][all.pieces[0].size() / 3];
        good &= bool(a.direct(own, e));
        hours(a, 5 * 24);
        Campaign b = c;
        const bool read = b.load(a.save()) && b.hash() == a.hash();
        hours(a, 5 * 24), hours(b, 5 * 24);
        int stands = 0;
        for (int i : mine) stands += a.units[size_t(i)].hq == own && a.units[size_t(i)].post >= 0;
        check(good && stands == int(mine.size()) && a.front(own).parts.size() >= 4, "an army of his own holds a third of the border: divisions with a post", stands);
        check(read && a.hash() == b.hash(), "and is saved with the war", 1);
        for (int i : mine) if (a.units[size_t(i)].origin >= 0) good &= a.assign(i, a.units[size_t(i)].origin) == Answer::Yes;
        int home = 0;
        for (int i : mine) home += a.units[size_t(i)].hq == c.units[size_t(i)].hq && a.units[size_t(i)].origin < 0;
        check(good && home == int(mine.size()), "given back, every division is with its old staff again", home);
    }
    printf("%d failures\n", failures);
    return failures != 0;
}
