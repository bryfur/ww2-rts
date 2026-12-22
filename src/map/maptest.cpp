// Checks the map file against itself: neighbours agree along their edges, generated tiles sit on stored ones,
// known places are at the right height, and the projection inverts. Prints the cost of loading a tile.
#include "world.hpp"
#include "calendar.hpp"
#include "parts.hpp"
#include <memory>
#include <map>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace map;

int failures = 0;
void check(bool ok, const char* what, double got) {
    printf("%s  %-52s %.3f\n", ok ? "ok  " : "FAIL", what, got);
    failures += !ok;
}
int main(int argc, char** argv) {
    if (argc < 3) return puts("maptest TERRAIN VECTORS"), 2;
    World w;
    std::string err;
    if (!w.open(argv[1], argv[2], err)) return puts(err.c_str()), 1;
    double worst = 0;
    for (double lo = -24; lo < 60; lo += 7)
        for (double la = 34; la < 72; la += 3) {
            double x, y, a, b;
            project(lo, la, x, y), unproject(x, y, a, b);
            worst = std::max(worst, std::hypot(a - lo, b - la));
        }
    check(worst < 1e-9, "projection round trip, worst error in degrees", worst);

    auto a = std::make_unique<Tile>(), b = std::make_unique<Tile>();
    const double spots[][2] = {{18.96, 50.98}, {10.5, 46.8}, {21, 52.2}, {30.3, 59.9}, {-3.2, 56.7}, {42.4, 43.35}, {5.5, 52.5}, {44.5, 48.7}};
    for (int level = 3; level <= kFinest; ++level) {
        double edge = 0, child = 0;
        for (auto& s : spots) {
            double x, y;
            project(s[0], s[1], x, y);
            uint32_t tx = uint32_t((x - kX0) / tileSize(level)), ty = uint32_t((y - kY0) / tileSize(level));
            w.load(level, tx, ty, *a), w.load(level, tx + 1, ty, *b);
            for (int j = 1; j < kHeightN - 1; ++j)              // our east corner column is the neighbour's west one
                edge = std::max(edge, std::fabs(double(a->height[j * kHeightN + kCells + 1]) - b->height[j * kHeightN + 1]) * kHeightScale);
            if (level < kFinest) {
                w.load(level + 1, tx * 2, ty * 2, *b);
                double sum = 0;
                for (int j = 0; j < 128; j += 4) for (int i = 0; i < 128; i += 4)
                    sum += std::fabs(double(a->height[(j + 1) * kHeightN + i + 1]) - b->height[(2 * j + 1) * kHeightN + 2 * i + 1]) * kHeightScale;
                child = std::max(child, sum / 1024);
            }
        }
        char n[80];
        snprintf(n, sizeof n, "level %2d: worst step between neighbours, m", level);
        check(edge < std::max(0.11, level < w.leaf() ? tileSize(level) / kCells * 0.002 : 0.0), n, edge);
        snprintf(n, sizeof n, "level %2d: mean difference from the next level, m", level);
        check(child < (level < w.leaf() ? 60 : 14), n, child);
    }
    struct { const char* n; double lon, lat, lo, hi; } peaks[] = {
        {"Warsaw", 21.0122, 52.2297, 80, 125}, {"Mont Blanc", 6.8652, 45.8326, 4300, 4850}, {"Elbrus", 42.4392, 43.3499, 5000, 5700},
        {"Mokra", 18.905, 50.975, 220, 290}, {"Caspian Sea", 51, 42, -31, -26}, {"North Sea", 3, 56, -0.1, 0.1}, {"Flevoland (still water)", 5.5, 52.45, -0.6, 0.1}};
    for (auto& p : peaks) {
        double x, y;
        project(p.lon, p.lat, x, y);
        int l = w.leaf();
        double u = (x - kX0) / tileSize(l), v = (y - kY0) / tileSize(l);
        w.load(l, uint32_t(u), uint32_t(v), *a);
        float h = a->height[(int((v - floor(v)) * kCells) + 1) * kHeightN + int((u - floor(u)) * kCells) + 1] * kHeightScale + kHeightBase;
        check(h >= p.lo && h <= p.hi, p.n, h);
    }
    // The road network, if it is there. Known places, by today's coordinates.
    auto at = [&](double lon, double lat, double r, auto f) { double x, y; project(lon, lat, x, y); return f(x - r, y - r, x + r, y + r); };
    if (w.hasNet()) {
        auto length = [](const std::vector<Line>& v) { double m = 0; for (auto& l : v) for (size_t i = 1; i < l.size(); ++i) m += std::hypot(l.xy[2 * i] - l.xy[2 * i - 2], l.xy[2 * i + 1] - l.xy[2 * i - 1]); return m / 1000; };
        struct { const char* n; double lon, lat, r; RoadClass least; double lo, hi; } road[] = {
            {"a main road runs through Klobuck, km", 18.937, 50.907, 1500, RoadClass::Main, 2, 12}, {"streets of old Warsaw, km", 21.012, 52.249, 700, RoadClass::Street, 8, 60},
            {"Autobahn south of Berlin, km", 13.0, 52.29, 6000, RoadClass::Highway, 5, 60}, {"no motorway at Czestochowa (A1, 2019), km", 19.05, 50.85, 4000, RoadClass::Highway, 0, 0},
            {"no motorway round Paris (A86), km", 2.45, 48.80, 6000, RoadClass::Highway, 0, 0}, {"roads in Normandy, km", -0.62, 49.15, 3000, RoadClass::Minor, 20, 200},
            {"roads by Stalingrad, km", 44.5, 48.7, 8000, RoadClass::Secondary, 10, 400}, {"no roads in the North Sea, km", 3, 56, 9000, RoadClass::Track, 0, 0}};
        for (auto& q : road) { double km = at(q.lon, q.lat, q.r, [&](double a0, double b0, double a1, double b1) { return length(w.roads(a0, b0, a1, b1, q.least)); }); check(km >= q.lo && km <= q.hi, q.n, km); }
        struct { const char* n; double lon, lat, r, lo, hi; } river[] = {{"Vistula at Warsaw, width m", 21.03, 52.24, 1200, 200, 900}, {"Rhine at Cologne, width m", 6.965, 50.94, 900, 250, 600},
            {"Volga at Ulyanovsk without its reservoir, width m", 48.50, 54.32, 6000, 300, 1200}, {"Dnieper under the later Kremenchuk reservoir, width m", 32.8, 49.2, 6000, 250, 1300}, {"Vistula at Plock without its reservoir, width m", 19.69, 52.535, 1500, 200, 900},
            {"Danube at the Iron Gate without its dam, width m", 22.3, 44.65, 5000, 200, 1200}, {"Rhine at Breisach, width m", 7.575, 48.03, 2500, 60, 400}, {"Liswarta by Krzepice, width m", 18.73, 50.975, 2500, 2, 30}};
        for (auto& q : river) { double wide = 0; for (auto& l : at(q.lon, q.lat, q.r, [&](double a0, double b0, double a1, double b1) { return w.rivers(a0, b0, a1, b1); })) wide = std::max(wide, double(l.width)); check(wide >= q.lo && wide <= q.hi, q.n, wide); }
        size_t kinds[int(CrossingKind::Count)] = {};
        for (auto& c : at(18.95, 50.95, 20000, [&](double a0, double b0, double a1, double b1) { return w.crossings(a0, b0, a1, b1); })) ++kinds[int(c.kind)];
        check(kinds[int(CrossingKind::RoadBridge)] > 60, "road bridges within 20 km of Mokra", double(kinds[int(CrossingKind::RoadBridge)]));
        check(kinds[int(CrossingKind::Level)] > 20, "level crossings within 20 km of Mokra", double(kinds[int(CrossingKind::Level)]));
        check(kinds[int(CrossingKind::RailBridge)] > 3, "rail bridges within 20 km of Mokra", double(kinds[int(CrossingKind::RailBridge)]));
        // Bridges: their numbers are their own, lead back to them, and carry their state.
        {
            auto all = at(21.02, 52.24, 9000, [&](double a0, double b0, double a1, double b1) { return w.bridges(a0, b0, a1, b1); });
            std::vector<uint64_t> ids;
            size_t lost = 0, low = 0, great = 0;
            for (auto& b : all) {
                Bridge c;
                ids.push_back(b.id), lost += !w.bridge(b.id, c) || c.length != b.length, low += b.deck < b.below + 0.5f, great += b.length > 200 && b.kind == CrossingKind::RoadBridge;
            }
            std::sort(ids.begin(), ids.end());
            check(all.size() > 40, "bridges round Warsaw", double(all.size()));
            check(std::unique(ids.begin(), ids.end()) == ids.end() && !lost, "every bridge is found again by its number", double(lost));
            check(!low, "decks lower than what they cross", double(low));
// Poniatowski, Kierbedz and the Citadel, each where it stood, and none of the five built since or on the sites of others.
            size_t there = 0;
            for (auto [lon, lat] : {std::pair{21.0400, 52.2358}, {21.0220, 52.2493}, {21.0106, 52.2611}}) { double x, y; project(lon, lat, x, y); for (auto& b : all) if (b.length > 200 && b.kind == CrossingKind::RoadBridge && std::hypot(b.x - x, b.y - y) < 250) { ++there; break; } }
            check(there == 3, "the three great road bridges of Warsaw stand", double(there));
            check(great == 3, "    and no later one", double(great));
            double fx, fy;
            project(21.0256, 52.2463, fx, fy);
            check(std::none_of(all.begin(), all.end(), [&](auto& b) { return b.kind == CrossingKind::RoadBridge && std::hypot(b.x - fx, b.y - fy) < 150; }), "    nor the footbridge of 2024", 0);
            Bridge c;
            const uint32_t before = w.bridgeChanges();
            w.setBridge(all[0].id, BridgeState::Blown), w.setBridge(all[0].id, BridgeState::Blown);
            const auto saved = w.bridgeStates();
            bool ok = w.bridge(all[0].id, c) && c.state == BridgeState::Blown && c.carries() == 0 && w.bridgeChanges() == before + 1 && saved.size() == 1;
            w.setBridge(all[0].id, BridgeState::Whole), ok &= w.bridgeStates().empty();
            w.setBridgeStates(saved), ok &= w.bridge(all[0].id, c) && c.state == BridgeState::Blown;
            w.setBridgeStates({});
            check(ok, "a blown bridge stays blown, is saved, and can be whole again", ok);
        }
        // Pieces of one line meet at the edges of their squares, and every bed lies within reach of the ground.
        double off = 0, bed = 0;
        size_t pieces = 0;
        for (auto& l : at(18.95, 50.95, 20000, [&](double a0, double b0, double a1, double b1) { return w.railBeds(a0, b0, a1, b1); }))
            for (size_t i = 0; i < l.size(); ++i) { double d = std::fabs(l.z[i] - w.height(l.xy[2 * i], l.xy[2 * i + 1])); bed = std::max(bed, d), off += d, ++pieces; }
        check(pieces > 0 && bed < 16, "railway beds by Mokra: furthest from the ground, m", bed);
        check(pieces > 0 && off / double(pieces) < 3, "railway beds by Mokra: mean distance from the ground, m", off / double(std::max<size_t>(1, pieces)));
    } else printf("      no europe.net: roads not tested\n");
    constexpr int kWar = calendar::dayOf(1939, 9, 1);           // the days below count from here
    if (!w.areas.empty()) {     // Who held what before the war, and that putting it back gives September 1939 again.
        auto who = [&](double lon, double lat) { double x, y; project(lon, lat, x, y); const uint8_t o = w.owner[size_t((y - kY0) / 1000) * w.ownerSide + size_t((x - kX0) / 1000)]; for (auto& c : w.countries) if (c.id == o) return c.name; return std::string("nobody"); };
        struct { const char* n; double lon, lat; int day; const char* of; } was[] = {{"Vienna, January 1936", 16.37, 48.21, -1339, "Austria"}, {"Vienna, 14 March 1938", 16.37, 48.21, -536, "Germany"}, {"Prague, January 1936", 14.42, 50.09, -1339, "Czechoslovakia"},
            {"Reichenberg, January 1938", 15.06, 50.77, -608, "Czechoslovakia"}, {"Reichenberg, October 1938", 15.06, 50.77, -325, "Germany"}, {"Teschen beyond the Olza, September 1938", 18.60, 49.68, -345, "Czechoslovakia"}, {"Teschen beyond the Olza, October 1938", 18.60, 49.68, -320, "Poland"},
            {"Kaschau, October 1938", 21.26, 48.72, -320, "Czechoslovakia"}, {"Kaschau, December 1938", 21.26, 48.72, -260, "Hungary"}, {"Uzhok, January 1939", 23.2, 48.6, -230, "Czechoslovakia"}, {"Uzhok, April 1939", 23.2, 48.6, -140, "Hungary"},
            {"Brno, February 1939", 16.61, 49.20, -200, "Czechoslovakia"}, {"Brno, April 1939", 16.61, 49.20, -140, "Germany"}, {"Sillein, April 1939", 18.74, 49.22, -140, "Slovakia"}, {"Memel, January 1939", 21.14, 55.71, -230, "Lithuania"}, {"Memel, April 1939", 21.14, 55.71, -140, "Germany"}, {"Danzig, January 1936", 18.65, 54.35, -1339, "Danzig"}};
        const auto before = w.owner;
        for (auto& q : was) { w.setOwners(w.ownersOn(kWar + q.day)); const std::string is = who(q.lon, q.lat); check(is == q.of, (std::string(q.n) + ": " + is).c_str(), 0); }
        auto named = [&](const char* n) { return std::any_of(w.places.begin(), w.places.end(), [&](auto& p) { return p.name == n; }); };
        w.setOwners(w.ownersOn(0));
        check(named("Praha") && named("Karlovy Vary") && !named("Prag"), "Praha and Karlovy Vary in January 1936", 1);
        w.setOwners(w.ownersOn(kWar));
        check(named("Prag") && named("Karlsbad") && !named("Praha"), "Prag and Karlsbad in September 1939", 1);
        size_t off = 0;
        for (size_t i = 0; i < before.size(); ++i) off += before[i] != w.owner[i];
        check(!off, "owners of 1 September 1939 come back, square km that do not", double(off));
    } else printf("      no europe.areas: owners before 1939 not tested\n");
    if (w.hasNet()) {   // Streets of 1939 over today's.
        double x, y;
        project(18.8122, 54.0928, x, y);
        int road = 0, rail = 0;
        for (auto& b : w.bridges(x - 200, y - 200, x + 200, y + 200, 900)) (b.kind == CrossingKind::RoadBridge ? road : rail) += b.length < 1100;
        check(road == 1 && rail == 1, "both long bridges at Tczew stand", road + 10 * rail);
        {   // Bridges by hand (tools/map/plans/bridges.txt), each from its month on.
            struct { const char* n; double lon, lat; int least, most; } want[] = {{"the field bridge at Swidry Male", 21.1784, 52.1253, 380, 620}, {"the road bridge at Moerdijk", 4.6369, 51.7172, 900, 1250}, {"the bridge of boats at Doesburg", 6.1272, 52.0146, 60, 200}};
            auto length = [&](auto& q) { double u, v; project(q.lon, q.lat, u, v); for (auto& b : w.bridges(u - 250, v - 250, u + 250, v + 250, 50)) if (b.kind == CrossingKind::RoadBridge) return double(b.length); return 0.0; };
            for (auto& q : want) { const double l = length(q); check(l > q.least && l < q.most, q.n, l); }
            w.setDay(calendar::dayOf(1939, 3, 1));
            check(length(want[0]) == 0 && length(want[1]) > 0, "    not yet at Swidry in March 1939", length(want[0]));
            double u, v;
            project(want[0].lon, want[0].lat, u, v);
            const auto on = [&](int day) { return w.bridges(u - 250, v - 250, u + 250, v + 250, 50, day).size() * 1000 + w.roads(u - 4000, v - 4000, u + 4000, v + 4000, RoadClass::Track, day).size(); };
            const size_t early = on(calendar::dayOf(1939, 3, 1)), late = on(calendar::dayOf(1939, 9, 1));
            w.setDay(calendar::dayOf(1936, 1, 1));
            check(early != late && on(calendar::dayOf(1939, 3, 1)) == early && on(calendar::dayOf(1939, 9, 1)) == late, "    whoever names the day gets the roads of that day, whatever the map shows", double(late) - double(early));
            w.setDay(calendar::dayOf(1939, 9, 1));
        }
        project(20.9905, 52.2465, x, y);
        double along = 1e9, was = 1e9;
        for (auto& l : w.roads(x - 300, y - 300, x + 300, y + 300)) for (size_t i = 0; i + 1 < l.size(); ++i) {
            const double turn = std::remainder(std::atan2(l.xy[2 * i + 3] - l.xy[2 * i + 1], l.xy[2 * i + 2] - l.xy[2 * i]), 3.14159265), d = std::hypot((l.xy[2 * i] + l.xy[2 * i + 2]) / 2 - x, (l.xy[2 * i + 1] + l.xy[2 * i + 3]) / 2 - y);
            if (l.id >= 0xE0000000u) along = std::min(along, d); else if (l.cls <= uint8_t(RoadClass::Main) && std::fabs(turn) > 1) was = std::min(was, d);
        }
        check(along < 200 && was > 200, "Warsaw: Pawia and Dzielna, not the avenue of the fifties", along);
        w.load(kThings, uint32_t((x - kX0) / tileSize(kThings)), uint32_t((y - kY0) / tileSize(kThings)), *a);
        int lots = 0, homes = 0;
        for (auto& t : a->things) lots += t.kind == Lot || t.kind == Lotshort || t.kind == Corner || t.kind == Tenement, homes += t.kind == Cottage || t.kind == Barn || t.kind == TownHouse;
        check(lots > 500 && homes < 20, "    closed blocks there, houses to the square kilometre", lots);
    }
    {   // What was built in the years before the war.
        const auto fort = [&](const char* n) -> const Fort& { return *std::find_if(w.forts.begin(), w.forts.end(), [&](auto& f) { return f.name.starts_with(n); }); };
        const Fort& saar = fort("Westwall, Saar");
        auto number = [&](int level, double x, double y) { return w.changes(level, uint32_t((x - kX0) / tileSize(level)), uint32_t((y - kY0) / tileSize(level))); };
        const uint32_t before = number(kThings, saar.xy[0], saar.xy[1]), coarse = number(3, saar.xy[0], saar.xy[1]), far = number(kThings, 0, 0), owned = w.ownerChanges();
        w.setDay(0);
        check(w.built(fort("Westwall, Saar")) == 0 && w.built(fort("Hackenberg")) == 1 && number(kThings, saar.xy[0], saar.xy[1]) != before && number(3, saar.xy[0], saar.xy[1]) != coarse && number(kThings, 0, 0) == far && w.ownerChanges() == owned, "January 1936: no Westwall, a Maginot line", w.built(fort("Hackenberg")));
        const float half = (w.setDay(calendar::dayOf(1939, 1, 1)), w.built(fort("Westwall, Saar")));
        check(half > 0.3f && half < 0.7f && !w.stands(40), "January 1939: half of the Westwall on the Saar", half);
        w.setDay(calendar::dayOf(1939, 9, 1));
        check(w.built(fort("Westwall, Saar")) == 1 && w.stands(27), "September 1939: all of it", 1);
        const Pillbox b = pillboxes(saar)[pillboxes(saar).size() / 2];
        double lo, la;
        unproject(b.x, b.y, lo, la);
        printf("      one of them stands at %.4f %.4f\n", lo, la);
        auto count = [&] { w.load(kThings, uint32_t((b.x - kX0) / tileSize(kThings)), uint32_t((b.y - kY0) / tileSize(kThings)), *a); return std::count_if(a->things.begin(), a->things.end(), [](auto& t) { return t.kind == Bunker; }); };
        const auto now = count();
        w.setDay(0);
        const auto then = count();
        w.setDay(calendar::dayOf(1939, 9, 1));
        check(now > 0 && !then, "    bunkers in its square kilometre in September 1939, none in 1936", double(now));
    }
    {   // Harbours and depths.
        check(w.berths.size() > 25 && std::all_of(w.berths.begin(), w.berths.end(), [](auto& b) { return b.base >= 0; }), "berths, each of a port", double(w.berths.size()));
        size_t dry = 0;
        for (auto& b : w.berths) {          // a ship with 20 m of beam lies in water from bow to stern
            const double ux = std::cos(b.heading), uy = std::sin(b.heading), off = b.side == Berth::Buoy ? 0 : b.side == Berth::QuayLeft ? -12 : 12;
            for (double k : {-0.45, 0.0, 0.45}) if (!w.floats(b.x + ux * b.length * k - uy * off, b.y + uy * b.length * k + ux * off, b.depth - 1)) { ++dry; double lo, la; unproject(b.x, b.y, lo, la); printf("      dry: %s %.4f %.4f at %.2f of her length: %.1f m of water\n", b.harbour.c_str(), lo, la, k, w.depth(b.x + ux * b.length * k - uy * off, b.y + uy * b.length * k + ux * off)); break; }
        }
        check(dry == 0, "berths too shallow for their ships", double(dry));
        struct { const char* n; double lon, lat, lo, hi; } deep[] = {{"off Gdynia, metres of water", 18.70, 54.52, 15, 60}, {"Gulf of Danzig", 19.2, 54.75, 50, 115}, {"German Bight", 7.2, 54.4, 20, 50}, {"Strait of Dover", 1.5, 51.0, 20, 60}, {"Norwegian Sea", 3, 66, 500, 3000}, {"Vistula at Warsaw", 21.0256, 52.2463, 1, 6}, {"Mokra, dry land", 18.905, 50.975, 0, 0}};
        for (auto& q : deep) { double x, y; project(q.lon, q.lat, x, y); const double d = w.depth(x, y); check(d >= q.lo && d <= q.hi, q.n, d); }
    }
    {   // Bridges, works and airfields in parts: spans fill the bridge from end to end, whatever its state, and every size is sane.
        double wx, wy, gap = 0;
        project(21.02, 52.25, wx, wy);
        size_t n = 0, odd = 0;
        for (Bridge b : w.bridges(wx - 20000, wy - 20000, wx + 20000, wy + 20000, 6)) for (int s = 0; s < int(BridgeState::Count); ++s) {
            b.state = BridgeState(s);
            double run = 0;
            for (auto& p : parts(b)) {
                ++n;
                if (p.kind < PartKind::PierStone) run += p.sx * partType(p.kind).x;
                for (float k : {p.sx, p.sy, p.sz}) odd += !(k > 0.1f && k < 12);
            }
            gap = std::max(gap, std::fabs(run - b.length));
        }
        check(gap < 0.1 && odd == 0, "bridges in parts are as long as they should be, m", gap + double(odd));
        for (auto& k : w.works) n += parts(k, plainYards(k), [](float, float) { return 0.0f; }).size();
        for (auto& k : w.bases) n += parts(k, [](float, float) { return 0.0f; }).size();
        check(n > 5000, "parts of bridges, works and airfields", double(n));
        // No part of a works stands in water, by the tiles that are drawn.
        std::map<std::pair<uint32_t, uint32_t>, std::unique_ptr<Tile>> tiles;
        const double side = tileSize(kThings), c = side / kCells;
        auto water = [&](double x, double y) {
            const auto i = uint32_t((x - kX0) / side), j = uint32_t((y - kY0) / side);
            auto& t = tiles[{i, j}];
            if (!t) t = std::make_unique<Tile>(), w.bare(kThings, i, j, *t);
            const int u = int((x - kX0 - i * side) / c) + 1, v = int((y - kY0 - j * side) / c) + 1;
            return t->sea || (t->cover[(size_t(v) * kCoverN + size_t(u)) * 2] & 15) == Water;
        };
        size_t all = 0, was = 0, is = 0, moved = 0, sites = 0;
        double secs = 0;
        for (Work k : w.works) {
            k.built = 1, k.damage = k.output = 0;
            const auto t0 = std::chrono::steady_clock::now();
            const auto yards = w.yards(k), plain = plainYards(k);
            secs += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            auto wet = [&](const std::vector<WorkYard>& in) {
                size_t m = 0;
                for (auto& p : parts(k, in, [](float, float) { return 0.0f; })) {
                    bool any = false;
                    for (int q = 0; q < 9; ++q) { const float a = float(q % 3 - 1) * p.along / 2, b = float(q / 3 - 1) * p.across / 2, cs = std::cos(p.turn), sn = std::sin(p.turn); any |= water(k.x + p.x + a * cs - b * sn, k.y + p.y + a * sn + b * cs); }
                    m += any;
                }
                return m;
            };
            const size_t a = wet(plain), b = wet(yards);
            all += parts(k, yards, [](float, float) { return 0.0f; }).size(), was += a, is += b, sites += a > 0;
            float far = 0;
            for (size_t q = 0; q < yards.size(); ++q) far = std::max(far, std::hypot(yards[q].x - plain[q].x, yards[q].y - plain[q].y)), moved += yards[q].x != plain[q].x || yards[q].y != plain[q].y || yards[q].eighth || yards[q].mirrored;
            if (a || b || far > 0) printf("      %-34s in water %3zu, now %zu; %zu yards, moved up to %.0f m\n", k.id.c_str(), a, b, yards.size(), far);
            tiles.clear();
        }
        printf("      %zu works, %zu parts; %zu parts at %zu works stood in water, now %zu; %zu yards laid out anew; %.2f s\n", w.works.size(), all, was, sites, is, moved, secs);
        check(is == 0, "parts of works in water", double(is));
    }
    {   // How people build: known places against data/map/regions.tsv.
        struct { double lon, lat; const char* of; } spot[] = {{18.9, 50.97, "central Poland"}, {20.0, 49.3, "Carpathians"}, {24.0, 52.7, "eastern Poland"}, {25.3, 50.75, "Galicia and Volhynia"}, {17.0, 52.4, "Pomerelia and Posen"},
            {20.5, 53.8, "East Prussia"}, {17.0, 51.1, "Silesia, German"}, {-0.6, 49.1, "Normandy and Picardy"}, {30.5, 50.4, "Ukraine"}, {37.6, 55.7, "Russia"}, {7.75, 46.02, "Alps"}, {14.4, 50.1, "central Germany and Bohemia"}, {12.5, 41.9, "Italy"}, {-3.7, 40.4, "Spain and Portugal"}, {-1.5, 52.6, "Britain and Ireland"}};
        for (auto& q : spot) { double x, y; project(q.lon, q.lat, x, y); const int r = w.region(x, y); const std::string n = w.regions.empty() ? "no regions" : w.regions[size_t(r)].name; check(n == q.of, (std::string("houses of ") + q.of + (n == q.of ? "" : ", not " + n)).c_str(), r); }
    }
    if (w.landSide) {
        auto look = [&](double lon, double lat) { double x, y; project(lon, lat, x, y); return w.look(x, y); };
        check(look(-1.2, 48.9).divider() == Divider::Hedges, "hedges in the Normandy bocage", 1);
        check(look(18.9, 50.97).layout() == Layout::Strips && look(18.9, 50.97).style() == Style::Polish, "strip fields and Polish houses at Mokra", 1);
        check(look(32.1, 49.1).layout() == Layout::Huge, "collective farms in the Ukraine", 1);
        check(look(27, 63).conifer > 128 && look(-0.6, 49.1).conifer < 80, "conifers in Finland, not in Normandy", look(27, 63).conifer);
    }
    {   // Land put back to 1939: old water where polders are now, dry valleys where reservoirs are.
        struct { const char* n; double lon, lat; bool water; } spot[] = {{"Flevoland is water", 5.5, 52.45, true}, {"Tsimlyansk reservoir is land", 42.8, 48.0, false}, {"Kremenchuk reservoir is land", 32.75, 49.25, false},
            {"Rybinsk reservoir is land", 38.4, 58.5, false}, {"Solina reservoir is land", 22.47, 49.36, false}, {"Lake Ladoga is water", 31.5, 60.8, true}, {"Lake Geneva is water", 6.5, 46.45, true}, {"IJsselmeer is water", 5.3, 52.8, true}};
        for (auto& q : spot) { double x, y; project(q.lon, q.lat, x, y); check((w.cover(x, y) == Water) == q.water, q.n, w.cover(x, y)); }
    }
    if (w.ownerSide) {
        // Whose land a place was on 1 September 1939; borders are good to a kilometre or two.
        struct { const char* n; double lon, lat; const char* of; } spot[] = {{"Hyrsyla is Finnish", 32.597, 61.843, "Finland"}, {"Veshkelitsa is Soviet", 32.813, 61.921, "Soviet Union"}, {"Vyborg is Finnish", 28.75, 60.71, "Finland"},
            {"Danzig is by itself", 18.65, 54.35, "Danzig"}, {"Wilno is Polish", 25.28, 54.69, "Poland"}, {"Breslau is German", 17.03, 51.11, "Germany"}, {"Lwow is Polish", 24.03, 49.84, "Poland"}, {"Strasbourg is French", 7.75, 48.58, "France"}};
        for (auto& q : spot) {
            double x, y;
            project(q.lon, q.lat, x, y);
            constexpr double k = 1000;
            const uint8_t o = w.owner[size_t((y - kY0) / k) * w.ownerSide + size_t((x - kX0) / k)];
            std::string who;
            for (auto& c : w.countries) if (c.id == o) who = c.name;
            check(who.find(q.of) != std::string::npos, (std::string(q.n) + ": " + who).c_str(), o);
        }
    }
    {   // Plots: only drawn() has them, their ground is level and mown, and neighbouring tiles agree about them.
        double x, y;
        project(18.905, 50.975, x, y);
        const uint32_t tx = uint32_t((x - kX0) / tileSize(13)), ty = uint32_t((y - kY0) / tileSize(13));
        const double mx = kX0 + (tx + 1) * tileSize(13), my = kY0 + (ty + 0.5) * tileSize(13);        // on the seam of two tiles
        w.load(13, tx, ty, *b);
        w.setPlots(w.plan({{Plot::Yard, mx, my, 0.5f, 140, 110}, {Plot::Field, mx + 900, my + 700, 0.2f, 400, 400}}, nullptr));
        w.load(13, tx, ty, *a);
        check(!std::memcmp(a->height, b->height, sizeof a->height) && !std::memcmp(a->cover, b->cover, sizeof a->cover) && a->things.size() == b->things.size(), "load() knows nothing of plots", double(a->things.size()));
        w.drawn(13, tx, ty, *a), w.drawn(13, tx + 1, ty, *b);
        double edge = 0, lo = 1e9, hi = -1e9;
        int turf = 0, off = 0, grown = 0;
        const double c = tileSize(13) / kCells;
        for (int j = 1; j < kHeightN - 1; ++j) edge = std::max(edge, std::fabs(double(a->height[j * kHeightN + kCells + 1]) - b->height[j * kHeightN + 1]) * kHeightScale);
        auto in = [&](double u, double v, double by) { return std::fabs(u * std::cos(0.5) + v * std::sin(0.5)) < 140 - by && std::fabs(v * std::cos(0.5) - u * std::sin(0.5)) < 110 - by; };
        for (int j = 1; j <= kCells; ++j) for (int i = 1; i <= kCells; ++i) {
            const double u = kX0 + tx * tileSize(13) + (i - 0.5) * c - mx, v = kY0 + ty * tileSize(13) + (j - 0.5) * c - my;
            if (!in(u, v, 12)) continue;
            const double z = a->height[size_t(j + 1) * kHeightN + size_t(i)] * kHeightScale;
            ++turf, off += (a->cover[(size_t(j) * kCoverN + size_t(i)) * 2] & 15) != Turf, lo = std::min(lo, z), hi = std::max(hi, z);
        }
        for (auto& t : a->things) grown += in(kX0 + tx * tileSize(13) + t.x / 65535.0 * tileSize(13) - mx, kY0 + ty * tileSize(13) + t.y / 65535.0 * tileSize(13) - my, 3);
        check(turf > 500 && !off && !grown, "a yard is mown, and nothing grows there: cells", turf);
        check(hi - lo < 0.15, "and level, metres", hi - lo);
        check(edge < 0.11, "worst step between the two tiles it lies in, m", edge);
        w.setPlots(nullptr);
        w.drawn(13, tx, ty, *a), w.load(13, tx, ty, *b);
        check(!std::memcmp(a->height, b->height, sizeof a->height) && !std::memcmp(a->cover, b->cover, sizeof a->cover), "without plots drawn() is load()", 0);
    }
    for (bool city : {false, true}) for (int level : {4, 7, w.leaf(), 11, 13, 14}) {
        double x, y;
        city ? project(21.0, 52.23, x, y) : project(19.5, 50.8, x, y);
        auto t0 = std::chrono::steady_clock::now();
        int n = 24;
        for (int i = 0; i < n; ++i)
            w.load(level, uint32_t((x - kX0) / tileSize(level)) + i % 6, uint32_t((y - kY0) / tileSize(level)) + i / 6, *a);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / n;
        printf("      %s level %2d loads in %.2f ms, %zu things in the last\n", city ? "Warsaw:" : "       ", level, ms, a->things.size());
    }
    printf("%zu countries, %zu places, %d failures\n", w.countries.size(), w.places.size(), failures);
    return failures != 0;
}
