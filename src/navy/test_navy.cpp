// The war at sea on the real map: ways, berths, the first morning, a save in the middle, the same war twice, and orders of the player.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <set>
using namespace navy;

static int failed = 0;
static void check(bool ok, const char* what, double n = 0) { printf("%s %-80s %g\n", ok ? "ok   " : "OFF  ", what, n), failed += !ok; }

int main() {
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    std::string error;
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = campaign::readGround(world, error);
    campaign::Campaign war;
    std::vector<std::string> notes;
    if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, war, error, notes)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    check(bool(war.sea), "there are navies");
    if (!war.sea) { for (auto& n : notes) printf("  %s\n", n.c_str()); return 1; }
    const Navy& sea = war.sea;
    const Book& book = *sea.book;
    auto port = [&](const char* n) { return book.port(n); };
    auto lane = [&](const char* n) { return book.ports[size_t(port(n))].lane.front(); };
    auto miles = [&](const char* a, const char* b, int draught, int length, std::vector<int>* used = nullptr) {
        Water::Ship s;
        s.draught = draught, s.length = length;
        const auto w = book.water.way(lane(a), lane(b), s, used);
        double l = 0;
        for (size_t i = 0; i + 1 < w.size(); ++i) l += apart(w[i], w[i + 1]);
        return l / 1852;
    };
    // Ways.
    std::vector<int> used;
    double m = miles("Kiel", "Wilhelmshaven", 45, 120, &used);
    check(m > 90 && m < 130 && used.size() == 1, "a destroyer goes from Kiel to Wilhelmshaven by the canal: sea miles", m);
    m = miles("Kiel", "Wilhelmshaven", 99, 251, &used);
    check(m > 400 && m < 650, "Bismarck goes round Jutland", m);
    m = miles("Gdynia", "Leith", 35, 110);
    check(m > 780 && m < 950, "from Gdynia to Leith it is some 850 miles", m);
    m = miles("Sevastopol", "Taranto", 60, 150, &used);
    check(m > 950 && m < 1250 && used.size() == 1 + (used.size() > 1), "out of the Black Sea by the straits", m);
    // Who is where on the first morning.
    auto find = [&](const char* n) { for (int i = 0; i < int(sea.ships.size()); ++i) if (sea.ships[size_t(i)].name == n) return i; return -1; };
    const int old = find("Schleswig-Holstein"), storm = find("Wicher");
    check(old >= 0 && storm >= 0 && sea.ships.size() > 1500, "ships", double(sea.ships.size()));
    double lon, lat;
    Pose p = sea.at(old, 2700);
    map::unproject(p.x, p.y, lon, lat);
    check(p.moored && std::fabs(lat - 54.404) < 0.002 && std::fabs(lon - 18.672) < 0.004, "Schleswig-Holstein lies in the harbour canal of Danzig");
    bool fires = false;
    for (auto& v : sea.salvoes) fires |= v.by == old && v.second >= 46 * 60;
    check(fires && !sea.falls.empty(), "and fires on the shore in the first hour, after a quarter to five");
    for (auto& v : sea.salvoes) if (v.second < 45 * 60) { check(false, "nobody fires before the war begins", v.second); break; }
    int crowd = 0;
    std::set<std::pair<int, int>> berths;
    for (auto& s : sea.ships) if (s.berth >= 0 && !berths.insert({s.home, s.berth}).second) ++crowd;
    check(!crowd, "nobody shares a berth", crowd);
    // Places are smooth from minute to minute and from hour to hour.
    campaign::Campaign a = war, b;
    double worst = 0;
    for (int h = 0; h < 30; ++h) {
        const Navy old_ = a.sea;
        std::vector<Pose> was;
        for (int i = 0; i < int(a.sea.ships.size()); ++i) was.push_back(a.sea.there(i) ? a.sea.at(i, 3600) : Pose{});
        for (int i = 0; i < int(a.sea.ships.size()); i += 7) if (a.sea.there(i)) {
            Pose o = a.sea.at(i, 0);
            for (int t = 60; t <= 3600; t += 60) { const Pose q = a.sea.at(i, t); worst = std::max(worst, std::hypot(q.x - o.x, q.y - o.y)); o = q; }
        }
        a.step();
        for (int i = 0; i < int(a.sea.ships.size()); ++i) if (a.sea.there(i) && was[size_t(i)].x != 0) if (const Pose q = a.sea.at(i, 0); std::hypot(q.x - was[size_t(i)].x, q.y - was[size_t(i)].y) > 900 && a.sea.ships[size_t(i)].squadron == war.sea.ships[size_t(i)].squadron) {
            auto tell = [&](const Navy& n) { const Ship& s = n.ships[size_t(i)]; if (s.squadron < 0) return; const Squadron& u = n.squadrons[size_t(s.squadron)]; double l = 0; for (size_t e = 0; e + 1 < u.path.size(); ++e) l += apart(u.path[e], u.path[e + 1]); printf("        port %d home %d berth %d, %s to %d, path %zu of %.0f m, gone %d, run %d to %d, %zu ships, hull %d state %d\n", u.port, s.home, s.berth, words(u.task.order), u.task.port, u.path.size(), l, u.gone, u.run.empty() ? -1 : u.run.front().way, u.run.empty() ? -1 : u.run.back().way, u.ships.size(), s.hull, int(s.state)); };
            printf("      hour %d: %s leaps %.0f m\n", h, a.sea.ships[size_t(i)].name.c_str(), std::hypot(q.x - was[size_t(i)].x, q.y - was[size_t(i)].y)), tell(old_), tell(a.sea); { const Ship& s = a.sea.ships[size_t(i)]; if (s.gone()) { const Pose e = old_.at(i, s.endSecond); printf("        ended at %d %d second %d, was at %.0f %.0f, at last %.0f %.0f: %s\n", s.end.x, s.end.y, s.endSecond, e.x, e.y, old_.at(i, 3600).x, old_.at(i, 3600).y, s.fate.c_str()); for (auto& c : old_.clashes) printf("        %s %d-%d\n", c.name.c_str(), c.from, c.until); } } worst = std::max(worst, 5000.0); break; }
    }
    check(worst < 1600, "no ship leaps: metres in a minute at most", worst);
    // Saved in the middle and gone on with; the same seed, the same war.
    const auto bytes = a.save();
    b = war;
    check(b.load(bytes) && b.hash() == a.hash(), "a war with ships is saved and opened again");
    for (int h = 0; h < 60; ++h) a.step(), b.step();
    check(a.hash() == b.hash(), "and goes the same way");
    campaign::Campaign c = war;
    for (int h = 0; h < 90; ++h) c.step();
    check(c.hash() == a.hash(), "the same seed gives the same war");
    // An order of the player: nothing happens before it has arrived, and it is his until given back.
    int fleet = -1;
    for (int k = 0; k < int(c.sea.squadrons.size()); ++k) if (const Squadron& q = c.sea.squadrons[size_t(k)]; q.nation == c.player && q.kind == Kind::Destroyer && q.port >= 0 && c.sea.fit(q) > 0 && fleet < 0) fleet = k;
    check(fleet >= 0, "a flotilla in port");
    if (fleet >= 0) {
        Task t;
        t.order = Order::Patrol, t.reach = 15000, t.at = lane("Swinemünde");
        t.at.y += 60000;
        const auto before = c.hash();
        const auto r = c.considerSea(fleet, t);
        check(r.ok && c.hash() == before, "asking changes nothing");
        check(c.orderSea(fleet, t).ok && c.sea.squadrons[size_t(fleet)].held && c.sea.squadrons[size_t(fleet)].port >= 0, "an order is given and still on its way");
        for (int h = 0; h < 40; ++h) c.step();
        const Squadron& q = c.sea.squadrons[size_t(fleet)];
        check(q.task == t || q.ships.empty(), "forty hours later it is about it");
        c.releaseSea(fleet);
        check(!c.sea.squadrons[size_t(fleet)].held, "given back");
    }
    // Trade: some hundred ships are under way, and routes shut by ice or war are shut.
    std::vector<Merchant> all;
    c.sea.merchants({0, 0}, 5e6, 0, all);
    check(all.size() > 200 && all.size() < 6000, "merchant ships under way", double(all.size()));
    printf("%d failures\n", failed);
    return failed != 0;
}
