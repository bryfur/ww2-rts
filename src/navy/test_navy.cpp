// The war at sea on the real map: ways, berths, the first morning, a save in the middle, the same war twice, and orders of the player.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include <bit>
#include <chrono>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <set>
#include <map>
#include <tuple>
using namespace navy;

static int failed = 0;
static void check(bool ok, const char* what, double n = 0) { printf("%s %-80s %g\n", ok ? "ok   " : "OFF  ", what, n), failed += !ok; }

// test_navy overseas: the last third alone, a British player's ships on far stations, with convoys and before harbours, and the ships of 1936. The whole takes more than two minutes.
int main(int argc, char** argv) {
    const bool whole = argc < 2 || std::string(argv[1]) != "overseas";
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
    if (whole) {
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
    {   // Cut off behind the straits there is no way, and that is known at once: whoever is cut off asks for it nine times an hour.
        Water::Ship s;
        s.draught = 60, s.length = 150;
        for (size_t i = 0; i < book.water.passages.size() && i < 64; ++i) if (book.water.passages[i].name == "Bosporus" || book.water.passages[i].name == "Dardanelles") s.shut |= uint64_t(1) << i;
        double x = 0, y = 0;
        map::project(31.5, 45.5, x, y);
        const Point odessa{int32_t(x), int32_t(y)};
        const auto t = std::chrono::steady_clock::now();
        size_t none = 0;
        for (int i = 0; i < 200; ++i) none += book.water.way(lane("Sevastopol"), lane("Taranto"), s).size();
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count() / 200;
        check(!none && ms < 1, "with the straits shut there is none out of the Black Sea, and that costs nothing: milliseconds", ms);
        check(book.water.way(lane("Sevastopol"), odessa, s).size() > 1 && book.water.way(lane("Taranto"), lane("Leith"), s).size() > 1, "elsewhere there still is one");
    }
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
    // Mines: whoever can carry them takes them on board in port, for the player too.
    int layer = -1;
    for (int k = 0; k < int(c.sea.squadrons.size()) && layer < 0; ++k) if (const Squadron& q = c.sea.squadrons[size_t(k)]; q.nation == c.player && q.port >= 0 && c.sea.fit(q) > 0 && (q.kind == Kind::Destroyer || q.kind == Kind::Submarine) && c.sea.book->classes[size_t(c.sea.ships[size_t(q.ships[0])].type)].mines > 0) layer = k;
    if (layer >= 0) {
        Task t;
        t.order = Order::Lay, t.at = lane("Swinemünde"), t.at.y += 60000;
        const auto r = c.considerSea(layer, t);
        check(r.ok, r.ok ? "a squadron in port can be sent to lay mines" : r.no.c_str(), r.arrives);
        const size_t fields = c.sea.mines.size();
        c.orderSea(layer, t);
        campaign::Campaign d = c;
        bool laid = false;
        for (int h = 0; h < 24 * 25 && !laid; ++h) { d.step(); for (auto& m : d.sea.mines) laid |= apart(m.a, t.at) < 9000 && m.nation == d.player; }
        check(laid, "and they lie where he wanted them", double(fields));
        c.releaseSea(layer);
    }
    // Guns on the shore keep their pits when a war is opened again that was saved in the middle of a fight of theirs.
    {
        campaign::Campaign d = war;
        int fights = 0, lost = 0;
        for (int h = 0; h < 24 * 6; ++h) {
            d.step();
            if (std::none_of(d.sea.clashes.begin(), d.sea.clashes.end(), [](const Clash& x) { return !x.batteries.empty(); })) continue;
            campaign::Campaign e = war;
            check(e.load(d.save()), "opened in the middle of a fight with the shore"), e.step(), ++fights;
            for (size_t i = 0; i < e.sea.batteries.size(); ++i) lost += e.sea.batteries[i].pits.size() != war.sea.batteries[i].pits.size() || e.sea.batteries[i].facing != war.sea.batteries[i].facing;
            if (fights >= 2) break;
        }
        check(fights > 0 && !lost, "batteries that lose their pits by that", lost);
    }
    // Trade: some hundred ships are under way, and routes shut by ice or war are shut.
    std::vector<Merchant> all;
    c.sea.merchants({0, 0}, 5e6, 0, all);
    check(all.size() > 200 && all.size() < 6000, "merchant ships under way", double(all.size()));
    check(c.sea.flow("ore_narvik") > 800 && c.sea.flow("ger_usa") < 400 && c.sea.flow("nowhere") == -1, "ore comes from Narvik, and little from America: thousandths", c.sea.flow("ger_usa"));
    // The war economy lives by it.
    if (c.home) {
        const auto& routes = c.home.files->data->routes;
        int told = 0, cut = 0;
        for (size_t i = 0; i < routes.size(); ++i) if (!routes[i].sea.empty()) told += c.home.economy.sailed(int(i)), cut += routes[i].blockade && c.sea.flow(routes[i].sea) < 200;
        check(told >= 5 && cut >= 3, "routes of the war economy that go by what the ships do", told);
    }
    int dry = 0;
    for (auto& m : all) dry += !c.sea.book->water.sea(c.sea.book->water.at({int32_t(m.x), int32_t(m.y)}));
    printf("      %d of %zu merchants are where the grid of the sea has none\n", dry, all.size());
    std::set<int> kinds;
    for (auto& m : all) kinds.insert(m.look);
    check(kinds.size() >= 4 && !kinds.count(-1), "kinds of merchant ships to be seen", double(kinds.size()));
    // Convoys: ships that sail together at one speed, with their escorts beside them, without a leap when the clock strikes.
    while (c.hour < c.start + 9 * 24) c.step();
    std::map<std::tuple<int, int, bool>, std::vector<Merchant>> convoys, later;
    auto gather = [&](double second, auto& into) { all.clear(), into.clear(), c.sea.merchants({0, 0}, 5e6, second, all); for (auto& m : all) if (m.convoy >= 0) into[{m.route, m.convoy, m.back}].push_back(m); };
    size_t most = 0, watched = 0, coast = 0;
    double spread = 0, leap = 0, near = 0;
    for (int h = 0; h < 48; ++h) {
        gather(3600, later), c.step(), gather(0, convoys);
        for (auto& [key, ships] : convoys) {
            most = std::max(most, ships.size());
            for (auto& m : ships) {
                spread = std::max(spread, std::hypot(m.x - ships[0].x, m.y - ships[0].y));
                for (auto& o : later[key]) if (o.number == m.number) leap = std::max(leap, std::hypot(m.x - o.x, m.y - o.y));
            }
            if (c.sea.book->routes[size_t(std::get<0>(key))].id != "uk_east_coast" || ships.size() < 10) continue;
            ++coast;
            double d = 1e9;
            for (size_t k = 0; k < c.sea.squadrons.size(); ++k) if (const Squadron& q = c.sea.squadrons[k]; q.sea() && !c.sea.convoyed(q).empty()) { const Pose p = c.sea.lead(int(k), 0); for (auto& m : ships) d = std::min(d, std::hypot(p.x - m.x, p.y - m.y)); }
            if (d < 4000) ++watched, near = std::max(near, d);
        }
    }
    // Nobody lies stopped at sea on his way into port, as squadrons did that had lost their way in a fight.
    int idle = 0, moving = 0;
    std::vector<int> still(c.sea.squadrons.size(), 0);
    for (int h = 0; h < 24 * 6; ++h) {
        c.step();
        for (size_t k = 0; k < c.sea.squadrons.size(); ++k) if (const Squadron& q = c.sea.squadrons[k]; q.sea() && !q.ships.empty() && c.sea.fit(q) && (q.task.order == Order::Stay || q.task.order == Order::Move)) { ++moving; still[k] = c.sea.lead(int(k), 1800).speed < 0.3 ? still[k] + 1 : 0; if (still[k] > 3) ++idle; } else still[k] = 0;
    }
    check(moving > 200 && idle * 100 < moving, "hours stopped on the way home, of so many", double(idle));
    campaign::Campaign later_ = war, on = c;
    check(later_.load(c.save()) && later_.hash() == c.hash(), "a war with convoys at sea is saved and opened again");
    for (int h = 0; h < 30; ++h) later_.step(), on.step();
    check(later_.hash() == on.hash(), "and goes the same way");
    int interned = 0, astray = 0;
    for (auto& i : c.sea.ships) if (i.state == State::Interned) { ++interned; bool port = false; for (auto& p : c.sea.book->ports) port |= !p.station && (apart(p.at, i.end) < 20000 || (!p.lane.empty() && apart(p.lane.back(), i.end) < 20000)); astray += !port; }
    printf("      %d ships interned\n", interned);
    check(!astray, "interned ships that are not in a harbour", astray);
    check(most >= 12 && most <= 40, "ships in the largest convoy", double(most));
    check(spread < 14000, "they keep together: metres between two at most", spread);
    check(leap < 5, "and do not leap at the full hour: metres", leap);
    check(coast > 40 && watched * 10 > coast * 6, "hours of convoys off the east coast of England with escorts in sight, per cent", double(watched) * 100 / double(std::max<size_t>(1, coast)));
    }
    // A British player: his fleet does not run off to one harbour, he can call ships home from overseas, send some with a convoy, and watch a harbour.
    campaign::Campaign uk;
    notes.clear();
    if (campaign::readStart(campaign::findFiles("."), world, ground, uk, error, notes, "", "United Kingdom")) {
        int away = -1, sloop = -1;
        for (int k = 0; k < int(uk.sea.squadrons.size()); ++k) { const Squadron& q = uk.sea.squadrons[size_t(k)]; if (q.nation != uk.player || q.ships.empty()) continue; if (q.station >= 0 && uk.sea.book->ports[size_t(q.station)].name == "Freetown" && away < 0) away = k; }
        Task t;
        t.order = Order::Move, t.port = uk.sea.book->port("Plymouth");
        const auto r = away >= 0 ? uk.orderSea(away, t) : Navy::Reply{};
        check(r.ok && r.hours > 48 && r.hours < 24 * 14, "ships on a station overseas can be called home: hours", r.hours);
        // He is asked by his government, says nothing, and is at war.
        const uint8_t foe = war.player;
        while (uk.hour < uk.start + 24 * 12) uk.step();
        check(uk.enemies(uk.player, foe), "Britain is at war");
        check(away >= 0 && uk.sea.squadrons[size_t(away)].port == t.port, "and come");
        int crowd = 0, all_ = 0;
        for (auto& q : uk.sea.squadrons) if (q.nation == uk.player && !q.ships.empty() && q.kind == Kind::Destroyer && q.station < 0) ++all_, crowd += q.home >= 0 && uk.sea.book->ports[size_t(q.home)].name == "Glasgow";
        check(crowd * 3 < all_, "destroyer squadrons gone to Glasgow, of forty", crowd);
        const Nations us = uk.nations[uk.player].friends | Nations{uk.player};
        if (whole) {
        // A division over the Channel: asked, ordered, saved on the way, landed and sent on by rail; and a second one called back.
        auto unit = [&](const char* id) { for (int i = 0; i < int(uk.units.size()); ++i) if (uk.units[size_t(i)].id == id) return i; return -1; };
        const int first_ = unit("gbr_d1"), second_ = unit("gbr_d2");
        double x = 0, y = 0;
        map::project(3.08, 50.37, x, y);
        const int douai = ground->cellAt(x, y);
        if (first_ >= 0 && second_ >= 0) {
            const auto none = uk.hash();
            const auto w = uk.considerVoyage(first_, douai);
            check(w.ok && uk.hash() == none, w.ok ? "a division can go to France: hours until it is ashore" : w.no.c_str(), w.lands);
            printf("      %d ships of %d tons in all, from %s to %s, at sea in %d hours, %d such at one time\n", w.ships, w.tons, uk.sea.book->ports[size_t(std::max(0, w.from))].name.c_str(), uk.sea.book->ports[size_t(std::max(0, w.to))].name.c_str(), w.sails, w.most);
            check(uk.orderVoyage(first_, douai).ok && uk.orderVoyage(first_, douai).ok && uk.orderVoyage(second_, douai).ok && uk.sea.voyages.size() == 2, "ordered, and told once more: one voyage each");
            const int men = uk.units[size_t(first_)].men, since = uk.hour;
            bool aboard = false, same = true, seen_ = false, watched_ = false;
            int hours = 0;
            for (; hours < 24 * 20 && (!aboard || uk.units[size_t(first_)].state == campaign::State::OnShip); ++hours) {
                uk.step();
                if (hours == 30) uk.stopVoyage(second_);
                if (!aboard && uk.units[size_t(first_)].state == campaign::State::OnShip) aboard = true;
                if (const Voyage* v = uk.sea.voyage(first_); v && v->leg == Voyage::Sailing) {
                    if (!seen_) { campaign::Campaign other = uk; same = other.load(uk.save()) && other.hash() == uk.hash(); other.step(); campaign::Campaign on_ = uk; on_.step(); same &= other.hash() == on_.hash(); }
                    seen_ = true;
                    for (auto& k : uk.sea.convoys()) watched_ |= k.name == uk.units[size_t(first_)].name && k.ships == v->ships && k.escorts > 0;
                }
            }
            const campaign::Unit& u = uk.units[size_t(first_)];
            check(aboard && u.inField() && hours <= w.lands + 72, "it is ashore after so many hours", uk.hour - since);
            check(seen_ && same, "saved at sea and opened, and goes on the same");
            check(watched_, "with escorts");
            check(u.men > men * 8 / 10, "of a hundred men have come over", u.men * 100.0 / std::max(1, men));
            check(uk.owner[size_t(u.cell)] != uk.player, "and stands in France");
            const campaign::Unit& t = uk.units[size_t(second_)];
            for (int h = 0; h < 24 * 8 && t.state == campaign::State::OnShip; ++h) uk.step();
            check(t.inField() && uk.owner[size_t(t.cell)] == uk.player, "the other, called back, is at home");
        } else check(false, "the 1st and 2nd Division");
        // Every man of a division is somewhere in the end: with it, drowned, taken or picked up; and the war, the books and the news say the same.
        {
            double sx, sy;
            map::project(-1.2, 60.3, sx, sy);
            const int shetland = ground->cellAt(sx, sy);
            int counted = 0, wrong = 0, sunk = 0, gone_ = 0, told = 0;
            for (int seed = 1; seed <= 6; ++seed) {
                campaign::Campaign g_ = war;
                g_.seed = uint64_t(seed);
                while (g_.hour < g_.start + 12 * 24) g_.step();
                int i = -1;
                for (int k = 0; k < int(g_.units.size()); ++k) if (g_.units[size_t(k)].id == "ger_d10") i = k;
                if (i < 0) continue;
                if (const auto r_ = g_.orderVoyage(i, shetland); !r_.ok) { printf("      seed %d: %s\n", seed, r_.no.c_str()); continue; }
                Voyage last;
                int before = 0, toll = 0;
                for (int h = 0; h < 24 * 30 && g_.sea.voyage(i); ++h) { last = *g_.sea.voyage(i), before = g_.units[size_t(i)].men, toll = g_.units[size_t(i)].toll + g_.units[size_t(i)].lost; g_.step(); }
                if (g_.units[size_t(i)].state == campaign::State::OnShip) before = g_.units[size_t(i)].men, toll = g_.units[size_t(i)].toll + g_.units[size_t(i)].lost, g_.step();
                const campaign::Unit& u = g_.units[size_t(i)];
                int said = 0;
                for (auto& e : g_.events) if (e.text.find(u.name) == 0) {
                    int a = 0, b = 0, d = 0;
                    const size_t at_ = e.text.find(u.gone_() ? ": " : ", ");
                    if (at_ == std::string::npos) continue;
                    if (u.gone_() && std::sscanf(e.text.c_str() + at_, ": %d men drowned or killed, %d taken, %d picked up", &a, &b, &d) == 3) said = a + b + d;
                    else if (!u.gone_() && std::sscanf(e.text.c_str() + at_, ", %d men lost at sea, %d", &a, &b) > 0) said = a + b;
                    else if (!u.gone_() && std::sscanf(e.text.c_str() + at_, ", %d taken prisoner", &b) == 1) said = b;
                }
                ++counted, sunk += std::popcount(last.sunk);
                // Of a division that is no more Unit::toll holds the last hour already, and Unit::lost says once more what it was; none of it left: the economy has just counted it.
                const int books = u.gone_() ? (u.toll ? u.toll - toll : before) : u.toll + u.lost - toll;
                const bool closed = g_.hour % 24 == 0 && !u.gone_();        // landed in the hour in which the economy closes its day: toll has just begun anew
                const int kept = closed ? u.toll + u.lost : books;
                const bool off_ = before - u.men != said || kept != said;
                if (off_) printf("      seed %d: %d men before, %d after, %d in the books (toll %d, last hour %d, before it %d), %d in the news, state %d, %d hours after the start\n", seed, before, u.men, kept, u.toll, u.lost, toll, said, int(u.state), g_.hour - g_.start);
                u.gone_() ? void(++gone_) : void(told += said);
                wrong += off_;
            }
            check(counted >= 4 && sunk > 10 && !wrong, ("divisions sent to the Shetlands whose men do not add up, of " + std::to_string(counted) + ", " + std::to_string(gone_) + " lost, ships sunk " + std::to_string(sunk) + ", men the others lost " + std::to_string(told)).c_str(), wrong);
        }
        // What was true at the order is asked again every hour.
        {
            const int i = unit("gbr_d2");
            const auto take = [&](campaign::Campaign& w, double lon0, double lat0, double lon1, double lat1) { for (int q : ground->landCells) { double lon, lat; map::unproject(ground->mapX(q), ground->mapY(q), lon, lat); if (lon > lon0 && lon < lon1 && lat > lat0 && lat < lat1 && w.nations[w.owner[size_t(q)]].name == "France") w.owner[size_t(q)] = foe; } };
            const auto run_ = [&](Voyage::Leg leg, int hours, double lon0, double lat0, double lon1, double lat1) {
                campaign::Campaign w = uk;
                if (!w.orderVoyage(i, douai).ok) return std::string("no voyage");
                int h = 0;
                for (; h < 400 && w.sea.voyage(i) && w.sea.voyage(i)->leg != leg; ++h) w.step();
                for (int k = 0; k < hours; ++k) w.step();
                const int men = w.units[size_t(i)].men;
                take(w, lon0, lat0, lon1, lat1);
                for (h = 0; h < 24 * 25 && w.sea.voyage(i); ++h) w.step();
                w.step();
                const campaign::Unit& u = w.units[size_t(i)];
                if (w.sea.voyage(i)) return std::string("still at sea");
                if (u.gone_()) return std::string("gone");
                const uint8_t o = w.owner[size_t(u.cell)];
                return (o == foe ? "on the enemy's ground" : w.nations[o].name) + (u.men > men * 9 / 10 ? "" : ", few");
            };
            const auto a = run_(Voyage::Sailing, 2, -0.6, 49.2, 0.7, 49.9), b = run_(Voyage::Loading, 5, -0.6, 49.2, 0.7, 49.9), d = run_(Voyage::Gathering, 2, -0.6, 49.2, 0.7, 49.9), e = run_(Voyage::Sailing, 2, -6, 42, 9, 52);
            check(a == "France" && b == "France" && d == "France", ("Le Havre is lost while they are at sea, on the quay, on the way: they land in " + a + ", " + b + ", " + d).c_str());
            check(e == "United Kingdom", ("all harbours of France are lost: they come home to " + e).c_str());
            // Ships sunk at the quay leave the men on it; a voyage given up there keeps its losses.
            campaign::Campaign w = uk;
            w.orderVoyage(i, douai);
            for (int h = 0; h < 400 && w.sea.voyage(i) && w.sea.voyage(i)->leg != Voyage::Loading; ++h) w.step();
            campaign::Campaign x_ = w;
            const int men = w.units[size_t(i)].men;
            for (auto& v : w.sea.voyages) if (v.what.cargo == i) v.sunk = (1ull << v.ships) - 1, v.lostMen = 40;
            w.step(), w.step();
            check(w.units[size_t(i)].inField() && w.units[size_t(i)].men == men - 40, "all ships sunk while loading: men left", w.units[size_t(i)].men);
            for (auto& v : x_.sea.voyages) if (v.what.cargo == i) v.lostMen = 300, v.lostTanks = 2;
            const int tanks = x_.units[size_t(i)].tanks;
            const bool ended = x_.stopVoyage(i) == Navy::Halt::Ended;
            x_.step();
            check(ended && x_.units[size_t(i)].men == men - 300 && x_.units[size_t(i)].tanks == tanks - 2, "called back at the quay, with its losses");
        }
        // An open shore: somebody has come there meanwhile; and the war is over before they are there.
        {
            double sx, sy;
            map::project(-1.2, 60.3, sx, sy);
            const int shetland = ground->cellAt(sx, sy);
            for (bool peace : {false, true}) {
                campaign::Campaign g_ = war;
                while (g_.hour < g_.start + 12 * 24) g_.step();
                int i = -1, j = -1;
                for (int k = 0; k < int(g_.units.size()); ++k) if (g_.units[size_t(k)].id == "ger_d10") i = k; else if (g_.units[size_t(k)].id == "gbr_d54") j = k;
                const bool went = i >= 0 && j >= 0 && g_.orderVoyage(i, shetland).ok;
                for (int h = 0; h < 400 && g_.sea.voyage(i) && g_.sea.voyage(i)->leg != Voyage::Sailing; ++h) g_.step();
                const uint8_t him = g_.units[size_t(i)].nation, other = g_.units[size_t(j)].nation;
                if (peace) for (int n = 0; n < kNations; ++n) { g_.nations[size_t(n)].foes.drop(him); if (n == him) g_.nations[size_t(n)].foes = {}; }
                else g_.units[size_t(j)].cell = g_.units[size_t(j)].target = shetland, g_.units[size_t(j)].next = -1, g_.units[size_t(j)].path.clear();
                const bool loaded = g_.load(g_.save());         // the index by squares is made anew
                for (int h = 0; h < 24 * 25 && g_.sea.voyage(i); ++h) g_.step();
                g_.step();
                const campaign::Unit& u = g_.units[size_t(i)];
                const bool alone = u.gone_() || std::none_of(g_.at(u.cell).begin(), g_.at(u.cell).end(), [&](int k) { return g_.units[size_t(k)].nation == other; });
                check(went && loaded && !g_.sea.voyage(i) && alone && (!peace || (u.inField() && g_.owner[size_t(u.cell)] == him)), peace ? "peace before the landing: they are at home again" : u.gone_() ? "a held shore: they are lost" : g_.owner[size_t(u.cell)] == him && g_.nations[him].name == "Germany" && ground->apart(u.cell, shetland) > 4 ? "a held shore: they turned back" : "a held shore: they stand beside it");
            }
        }
        // Many at once: France has ships for one of three from Africa, the others wait until those are home.
        {
            campaign::Campaign f = uk;
            std::vector<int> list;
            for (int i = 0; i < int(f.units.size()) && list.size() < 3; ++i) if (const campaign::Unit& u = f.units[size_t(i)]; f.nations[u.nation].name == "France" && u.state == campaign::State::Ready && u.cell >= 0 && f.types[size_t(u.type)].men > 9000 && f.types[size_t(u.type)].kind != campaign::Type::Fortress) { double lon, lat; map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat); if (lat < 37.6 && lon > -2) list.push_back(i); }
            double x_ = 0, y_ = 0;
            map::project(5.4, 43.5, x_, y_);
            const int aix = ground->cellAt(x_, y_);
            const auto t0 = std::chrono::steady_clock::now();
            const auto w = f.considerVoyages(list, aix);
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
            check(list.size() == 3 && w.go >= 1 && w.wait >= 1 && w.go + w.wait == 3 && w.last > w.first, ("three from Africa: " + std::to_string(w.go) + " go, " + std::to_string(w.wait) + " wait, ashore after " + std::to_string(w.first) + " to " + std::to_string(w.last) + " h; milliseconds to ask: " + w.no).c_str(), ms);
            // A pointer that moves asks for an army: a dozen British divisions at once.
            std::vector<int> army;
            for (int i = 0; i < int(f.units.size()) && army.size() < 12; ++i) if (const campaign::Unit& u = f.units[size_t(i)]; u.nation == f.player && u.cell >= 0 && f.types[size_t(u.type)].men > 9000 && !u.gone_() && f.owner[size_t(u.cell)] == f.player) army.push_back(i);
            for (int i : army) if (f.units[size_t(i)].state == campaign::State::Mobilising) f.units[size_t(i)].state = campaign::State::Ready;
            const auto t1 = std::chrono::steady_clock::now();
            const auto many_ = f.considerVoyages(army, douai);
            const double ms_ = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t1).count();
            check(army.size() == 12 && many_.go + many_.wait > 8 && ms_ < 60, ("a dozen at once: " + std::to_string(many_.go) + " go, " + std::to_string(many_.wait) + " wait; milliseconds to ask").c_str(), ms_);
            f.orderVoyages(list, aix);
            campaign::Campaign g_ = f;
            check(g_.load(f.save()) && g_.hash() == f.hash(), "who waits is saved");
            int there = 0, h = 0;
            auto count = [&] { there = 0; for (int i : list) if (const campaign::Unit& u = f.units[size_t(i)]; u.inField() && u.cell >= 0) { double lon, lat; map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat); there += lat > 42; } return there; };
            for (; h < 24 * 90 && count() < 3; ++h) f.step();
            check(there == 3, "and all come over in the end: hours", h);
        }
        // The enemy's escorts are not offered it, and cannot be sent with it.
        {
            int found = 0, wrong = 0;
            for (auto& v : uk.sea.convoys()) if (v.name.find("Southend") != std::string::npos) {
                ++found, wrong += uk.sea.convoyNear({int32_t(v.at.x), int32_t(v.at.y)}, 5000, uk.nations[foe].friends | Nations{foe}) == v.code;
                campaign::Campaign theirs = uk;
                theirs.player = foe;
                Task e;
                e.order = Order::Escort, e.squadron = v.code;
                for (int k = 0; k < int(theirs.sea.squadrons.size()); ++k) if (const Squadron& q = theirs.sea.squadrons[size_t(k)]; q.nation == foe && q.kind == Kind::Destroyer) wrong += theirs.considerSea(k, e).ok;
            }
            check(found && !wrong, "German destroyers sent with a British convoy", wrong);
        }
        // Sent far out to a convoy from the ocean: the order stands until its escort begins, and somebody comes with it.
        {
            campaign::Campaign sea_ = uk;
            int k = -1, far_ = 0;
            bool kept = true, met_ = false;
            for (int h = 0; h < 24 * 10 && k < 0; ++h) {
                for (auto& v : sea_.sea.convoys()) if (k < 0 && v.name.find("Halifax") == 0 && !v.escorts) {
                    Task e;
                    e.order = Order::Escort, e.squadron = v.code;
                    for (int j = 0; j < int(sea_.sea.squadrons.size()) && k < 0; ++j) if (const Squadron& q = sea_.sea.squadrons[size_t(j)]; q.nation == uk.player && q.port >= 0 && q.kind == Kind::Destroyer) if (const auto r_ = sea_.considerSea(j, e); r_.ok && r_.hours > 14) k = j, far_ = r_.hours, sea_.orderSea(j, e);
                }
                if (k < 0) sea_.step();
            }
            const int32_t code_ = k < 0 ? 0 : sea_.sea.squadrons[size_t(k)].next.squadron;
            for (int h = 0; h < 80 && k >= 0 && kept && !met_; ++h) {
                sea_.step();
                const Squadron& q = sea_.sea.squadrons[size_t(k)];
                if (q.nextIn >= 0) continue;
                kept = q.task.order == Order::Escort && q.task.squadron == code_;
                const Pose p = sea_.sea.lead(k, 0);
                met_ = kept && q.sea() && sea_.sea.convoyNear({int32_t(p.x), int32_t(p.y)}, 5000, us) == code_;
            }
            check(k >= 0 && met_, k < 0 ? "nobody can be sent far out to a convoy" : kept ? "a convoy from the ocean is met, after so many hours of way" : "the order is dropped on the way", far_);
        }
        // What was sunk yesterday: a line without a place, and what aircraft sank is not told of submarines.
        {
            campaign::Campaign day = uk;
            while (day.hour % 24 != 6) day.step();
            day.sea.losses.clear(), day.events.clear();
            Loss l{};
            l.hour = day.hour - 2, l.nation = uk.player, l.by = foe, l.kind = Kind::Merchant, l.tons = 1200, l.ship = -1, l.cause = uint8_t(Cause::Bombs);
            day.sea.losses.push_back(l);
            for (int h = 0; h < 3; ++h) day.step();
            int lines = 0, bad = 0, air = 0;
            for (auto& e : day.events) if (e.text.find("since yesterday") != std::string::npos) ++lines, bad += e.cell >= 0 || e.text.find("submarines") != std::string::npos, air += e.text.find("Sunk at sea by our aircraft") == 0;
            check(lines == 2 && air == 1 && !bad, "the morning's report: lines, no place on the map, aircraft by themselves", lines);
        }
        }
        // Overseas: a second order begins a new journey, from where they are.
        {
            campaign::Campaign o = uk;
            int k = -1;
            for (int j = 0; j < int(o.sea.squadrons.size()); ++j) if (const Squadron& q = o.sea.squadrons[size_t(j)]; q.nation == uk.player && !q.ships.empty() && q.station >= 0 && q.back < 0 && k < 0) k = j;
            Task near_, far_;
            near_.order = far_.order = Order::Move;
            const std::string at_ = k < 0 ? "" : o.sea.book->ports[size_t(o.sea.squadrons[size_t(k)].station)].name;
            near_.port = o.sea.book->port(at_ == "Bermuda" ? "Halifax" : "Bermuda"), far_.port = o.sea.book->port(at_ == "Colombo" ? "Freetown" : "Colombo");
            const auto a = k < 0 ? Navy::Reply{} : o.orderSea(k, near_);
            for (int h = 0; h < 8; ++h) o.step();
            const auto b = k < 0 ? Navy::Reply{} : o.orderSea(k, far_);
            int n = 0;
            for (; b.ok && n < 24 * 60 && o.sea.squadrons[size_t(k)].station != far_.port; ++n) o.step();
            check(a.ok && b.ok && std::abs(a.hours - 8 - b.hours) > 24 && std::abs(n - b.hours) < 8, ("from " + at_ + " and sent elsewhere on the way: hours, as promised").c_str(), n - b.hours);
            // Called home after two days of the way out: two days back, not at once.
            campaign::Campaign p = uk;
            k = -1;
            Task out_, home_;
            out_.order = home_.order = Order::Move, out_.port = p.sea.book->port("Freetown"), home_.port = p.sea.book->port("Plymouth");
            for (int j = 0; j < int(p.sea.squadrons.size()) && k < 0; ++j) if (const Squadron& q = p.sea.squadrons[size_t(j)]; q.nation == uk.player && q.port >= 0 && q.kind == Kind::Cruiser && p.considerSea(j, out_).ok) k = j, p.orderSea(j, out_);
            for (n = 0; k >= 0 && n < 24 * 12 && p.sea.squadrons[size_t(k)].station < 0; ++n) p.step();
            for (n = 0; k >= 0 && n < 48; ++n) p.step();
            const auto c_ = k < 0 ? Navy::Reply{} : p.orderSea(k, home_);
            for (n = 0; c_.ok && n < 24 * 12 && p.sea.squadrons[size_t(k)].station >= 0; ++n) p.step();
            check(c_.ok && n >= 44 && n <= 56, c_.ok ? "called back after two days of the way out: hours until they are at the edge of the map" : c_.no.c_str(), n);
        }
        // A convoy, and somebody to go with it. Some are too near their end when they are asked for; one of the next is met.
        bool with = false;
        for (int day = 0; day < 6 && !with; ++day) {
            sloop = -1;
            for (auto& v : uk.sea.convoys()) if (sloop < 0 && v.name.find("Southend") != std::string::npos) {
                Task e;
                e.order = Order::Escort, e.squadron = v.code;
                check(uk.sea.convoyNear({int32_t(v.at.x), int32_t(v.at.y)}, 5000, us) == v.code, "a convoy is found where it is said to be");
                for (int k = 0; k < int(uk.sea.squadrons.size()) && sloop < 0; ++k) if (const Squadron& q = uk.sea.squadrons[size_t(k)]; q.nation == uk.player && q.port >= 0 && q.kind == Kind::Destroyer && uk.considerSea(k, e).ok) sloop = k, uk.orderSea(k, e);
            }
            for (int h = 0; h < 24 && !with; ++h) {
                uk.step();
                if (sloop < 0) continue;
                const Squadron& q = uk.sea.squadrons[size_t(sloop)];
                if (!q.sea() || uk.sea.convoyed(q).empty()) continue;
                const Pose p = uk.sea.lead(sloop, 0);
                with = uk.sea.convoyNear({int32_t(p.x), int32_t(p.y)}, 4000, us) == q.task.squadron;
            }
            if (sloop >= 0 && !with) uk.releaseSea(sloop);
        }
        check(with, "a squadron is sent with a convoy and finds it");
        int hears = 0, foreign = 0;
        for (auto& e : uk.events) if (e.what == campaign::Event::Sea && uk.hears(uk.player, e)) { ++hears; foreign += e.weight < 2 && !uk.friends(uk.player, e.nation) && !uk.friends(uk.player, e.other); }
        check(hears > 20 && !foreign, "news from the sea he hears, none of them the small news of strangers", hears);
    } else check(false, error.c_str());
    // The other start has the ships of its own year.
    campaign::Campaign early;
    notes.clear();
    if (campaign::readStart(campaign::findFiles("."), world, ground, early, error, notes, "1936-01-01")) {
        auto count = [&](const char* who, Kind kind) { int n = 0; for (auto& s : early.sea.ships) n += early.nations[s.nation].name == who && s.kind == kind && s.state == State::Ready; return n; };
        check(count("Germany", Kind::Destroyer) == 0 && count("Germany", Kind::Submarine) == 14, "January 1936: Germany has no destroyer yet, and submarines", count("Germany", Kind::Submarine));
        check(count("United Kingdom", Kind::Destroyer) > 120 && count("France", Kind::Submarine) > 55 && count("Spain", Kind::Submarine) == 14, "the others have theirs", count("United Kingdom", Kind::Destroyer));
        for (int h = 0; h < 24 * 20; ++h) early.step();
        campaign::Campaign again = early;
        check(again.load(early.save()) && again.hash() == early.hash(), "twenty days of peace at sea, saved and opened");
    } else check(false, error.c_str());
    printf("%d failures\n", failed);
    return failed != 0;
}
