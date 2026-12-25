// The net of the seas against the shores of the globe and against tables of distances: a second. test_oceans FROM TO: that way, point by point. test_oceans war: a squadron of September 1939 on its way over the oceans, half a minute. test_oceans fleets [DAYS] [SEED] [START]: the
// navies of the world alone, without a war on land: Japan resolves on war with America, Britain and the Netherlands for the sixtieth day; what they do, and what it costs.
// test_oceans pacific [DAYS]: the same powers put at war in a whole campaign of September 1939, with the account of the land; saved in the middle.
#include "campaign/campaign.hpp"
#include "map/globe.hpp"
#include "map/world.hpp"
#include "net.hpp"
#include "navy.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

namespace {
using namespace navy;
struct Calm : Shore {                                           // a shore on which every harbour is his who uses it, for asking about ways
    uint8_t owner(Point) const override { return 0; }
    bool stands(const std::string&, uint8_t, Point) const override { return true; }
};
int war() {
    int bad = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "BAD ", what.c_str()), bad += !ok; };
    map::World world;
    std::string error;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = campaign::readGround(world, error);
    std::vector<std::string> notes;
    campaign::Campaign c;
    if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, c, error, notes, "", "United Kingdom")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("ocean") != std::string::npos || n.find("chart") != std::string::npos) puts(n.c_str());
    const Navy& sea = c.sea;
    // Steamers of ten knots and of sixteen, over the days in which convoys went that way.
    const int home = sea.book->port("Liverpool"), rangoon = sea.book->port("Rangoon");
    {
        Calm v;
        v.hour = c.hour;
        const auto a = sea.course(home, rangoon), b = sea.course(home, rangoon, &v, c.player);
        printf("      Liverpool to Rangoon: %d miles, %d days at 10 knots, by", a.left(), a.takes(10) / 24);
        for (int16_t p : a.way.by) printf(" %s,", sea.book->net.points[size_t(p)].name.c_str());
        puts("");
        check(a && a.left() > 7500 && a.left() < 8400, "through Suez some 7,900 miles");
        check(b.left() == a.left(), "in peace nobody goes round");
        // At war with Italy: its fleet lies across the way, and from its harbours nobody gets through the canal.
        uint8_t italy = 0;
        for (size_t n = 1; n < sea.book->nations.size(); ++n) if (sea.book->nations[n] == "Italy") italy = uint8_t(n);
        v.foes[c.player].add(italy), v.foes[italy].add(c.player);
        const auto d = sea.course(home, rangoon, &v, c.player, 0, true), e = sea.course(sea.book->port("Napoli"), rangoon, &v, italy);
        printf("      round Africa: %d miles, %d days; Napoli to Rangoon %d\n", d.left(), d.takes(10) / 24, e.left());
        check(d.left() > 11000 && d.left() < 12500, "at war with Italy a steamer goes round Africa, some 11,700 miles");
        check(e.left() > 11000, "and an Italian one cannot go through Suez");
    }
    // Cruisers from home to Singapore; saved half way; called to Bombay from the middle of the Indian Ocean.
    int k = -1;
    Task out;
    out.order = Order::Move, out.port = sea.book->port("Singapore");
    for (int j = 0; j < int(sea.squadrons.size()) && k < 0; ++j) if (const Squadron& q = sea.squadrons[size_t(j)]; q.nation == c.player && q.port >= 0 && q.kind == Kind::Cruiser && c.considerSea(j, out).ok) k = j;
    if (k < 0) return check(false, "somebody who can go to Singapore"), bad;
    const auto r = c.orderSea(k, out);
    int n = 0, left = 1 << 30, wrong = 0;
    campaign::Campaign other = c;
    bool saved = false, same = false;
    for (; n < 24 * 60 && !(sea.squadrons[size_t(k)].station == out.port && sea.squadrons[size_t(k)].back < 0); ++n) {
        c.step();
        Navy::Abroad a;
        if (!sea.abroad(k, a)) continue;
        if (a.by) { wrong += a.left > left, left = a.left; if (n % 48 == 0) printf("      hour %d: %s, %d miles to go\n", n, sea.placeAbroad(a.at).c_str(), a.left); }
        if (!saved && a.by && a.left < 4000) {
            // With a paper on a neighbour's land in it as well (part 33 before our 34), as such a war may have.
            c.inward.host = c.player, c.inward.since = 1;
            const auto bytes = c.save();
            saved = true, same = other.load(bytes) && other.hash() == c.hash() && other.inward.since == 1 && other.sea.ocean.crossings.size() == c.sea.ocean.crossings.size() && !other.sea.ocean.crossings.empty();
            c.inward = {}, other.inward = {};
            for (int h = 0; h < 5 && same; ++h) c.step(), other.step(), ++n;
            same = same && other.hash() == c.hash();
            Task b = out;
            b.port = sea.book->port("Bombay");
            const auto on = other.considerSea(k, b), far = other.considerSea(k, [&] { Task h = out; h.port = other.sea.book->port("Plymouth"); return h; }());
            Navy::Abroad where;
            other.sea.abroad(k, where);
            printf("      from %s to Bombay %d hours, home %d\n", other.sea.placeAbroad(where.at).c_str(), on.hours, far.hours);
            const double straight = seaMiles(where.at, other.sea.book->net.points[size_t(other.sea.book->ports[size_t(b.port)].point)].at);
            check(on.ok && far.ok && on.hours * 40 > straight && on.hours < far.hours, "whoever is called elsewhere on the way goes on from where he is");
        }
    }
    check(saved && same, "a war with a squadron on the oceans is saved, opened, and goes the same way");
    check(!wrong, "it comes nearer every hour");
    check(std::abs(n - r.hours - r.arrives) < 60, "there after " + std::to_string(n) + " hours, " + std::to_string(r.hours) + " were promised");
    return bad;
}
int fleets(int days, int seed, const std::string& start) {
    map::World world;
    std::string error;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = campaign::readGround(world, error);
    std::vector<std::string> notes;
    campaign::Campaign c;
    if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, c, error, notes, start, "United Kingdom")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    for (auto& n : notes) if (n.find("ocean") != std::string::npos || n.find("Europe") != std::string::npos) printf("note: %s\n", n.c_str());
    Navy sea = c.sea;
    const Book& book = *sea.book;
    int bad = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "BAD ", what.c_str()), bad += !ok; };
    auto id = [&](const std::string& n) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
    const uint8_t jp = id("Japan"), us = id("United States"), gb = id("United Kingdom"), nl = id("Netherlands"), au = id("Australia");
    auto show = [&](const char* when) {
        printf("%s\n", when);
        for (uint8_t n : {jp, us, gb, nl}) {
            std::map<std::string, std::map<Kind, int>> at;
            for (size_t k = 0; k < sea.squadrons.size(); ++k) if (const Squadron& q = sea.squadrons[k]; q.nation == n && q.station >= 0) for (int i : q.ships) if (sea.ships[size_t(i)].fit()) { Navy::Abroad a; const bool ok = sea.abroad(int(k), a); ++at[!ok ? "?" : a.force ? std::string("at sea, ") + words(a.force->what) : a.by ? "under way" : book.net.points[size_t(a.from)].name][sea.ships[size_t(i)].kind]; }
            printf("  %s\n", c.nations[n].name.c_str());
            for (auto& [where, all] : at) { printf("    %-26s", where.c_str()); for (auto& [k, m] : all) printf(" %d %s", m, words(k)); puts(""); }
        }
    };
    show("on the first day");
    check(jp && us && [&] { const size_t was = sea.ships.size(); sea.enlist(); return sea.ships.size() == was; }(), "nobody is counted twice");
    Calm v;
    Shore::Afar afar;
    afar.alarm = [&](uint8_t a, uint8_t b) { return (a == jp || b == jp) && a != b ? 400 : 0; };
    afar.holds.assign(book.ports.size(), 0);
    v.afar = &afar, v.seed = uint64_t(seed);
    const int first = c.hour, due = first + 60 * 24 + 6;
    v.start = first * 60;
    for (uint8_t o : {us, gb, nl}) afar.dues.push_back({jp, o, due});
    const std::vector<uint8_t> allies{us, gb, nl, au};
    size_t lost = sea.losses.size();
    double worst = 0, all_ = 0;
    int slow = 0;
    for (int h = 1; h <= days * 24; ++h) {
        v.hour = first + h;
        if (v.hour == due) { afar.dues.clear(); for (uint8_t a : allies) if (a) { v.foes[a].add(jp), v.foes[jp].add(a); for (uint8_t b : allies) if (b && a != b) v.friends[a].add(b); } printf("---- war, day %d\n", h / 24); }
        // Landings as an account of the land might have them: Malaya and the Philippines at once, the Indies later.
        if (h == 61 * 24) afar.lifts = {{jp, gb, int16_t(book.net.find("Singapore"))}, {jp, us, int16_t(book.net.find("Manila"))}};
        if (h == 95 * 24) afar.lifts = {{jp, nl, int16_t(book.net.find("Soerabaja"))}, {jp, nl, int16_t(book.net.find("Balikpapan"))}};
        const auto t0 = std::chrono::steady_clock::now();
        sea.plan(v), sea.settle(v);
        if (const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count(); ms > worst) worst = ms, slow = h;
        all_ += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        for (auto& n : sea.news) if (n.weight >= 1 && (n.nation >= kFar || n.other >= kFar || n.text.find("Battle") == 0)) printf("  day %3d %02dh %d %s\n", h / 24, h % 24, n.weight, n.text.c_str());
        sea.news.clear();
        for (auto& f : sea.ocean.failed) printf("  day %3d: the landing of %s off %s has lost its cover\n", h / 24, c.nations[f.by].name.c_str(), book.net.points[size_t(f.point)].name.c_str()), std::erase_if(afar.lifts, [&](auto& l) { return l.point == f.point; });
        sea.ocean.failed.clear();
    }
    show("at the end");
    std::map<uint8_t, std::map<Kind, int>> gone;
    std::map<uint8_t, int64_t> tons;
    for (; lost < sea.losses.size(); ++lost) { const Loss& l = sea.losses[lost]; if (l.nation == jp || std::find(allies.begin(), allies.end(), l.nation) != allies.end()) ++gone[l.nation][l.kind], tons[l.nation] += l.kind == Kind::Merchant ? l.tons : 0; }
    for (auto& [n, all] : gone) { printf("%s has lost", c.nations[n].name.c_str()); for (auto& [k, m] : all) printf(" %d %s,", m, words(k)); printf(" %lld tons of steamers; oil burnt %d tons\n", (long long)tons[n], sea.ocean.burnt[n]); }
    printf("the longest hour took %.1f ms, day %d %02dh; the mean %.2f\n", worst, slow / 24, slow % 24, all_ / (days * 24));
    return bad;
}
int pacific(int days) {
    map::World world;
    std::string error;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = campaign::readGround(world, error);
    std::vector<std::string> notes;
    campaign::Campaign c;
    if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, c, error, notes, "", "Switzerland")) return fprintf(stderr, "%s\n", error.c_str()), 1;
    int bad = 0;
    auto check = [&](bool ok, const std::string& what) { printf("%s  %s\n", ok ? "ok  " : "BAD ", what.c_str()), bad += !ok; };
    auto id = [&](const std::string& n) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
    const uint8_t jp = id("Japan"), us = id("United States"), gb = id("United Kingdom"), nl = id("Netherlands");
    size_t quays = 0, stations = 0;
    for (auto& p : c.sea.book->ports) if (p.station && p.name != "Atlantic Ocean") ++stations, quays += c.farLand->quays.count(p.name);
    check(quays * 10 > stations * 7, std::to_string(quays) + " of " + std::to_string(stations) + " harbours lie in somebody's land");
    for (uint8_t a : {us, gb, nl}) { c.nations[a].foes.add(jp), c.nations[jp].foes.add(a); for (uint8_t b : {us, gb, nl}) if (a != b) c.nations[a].friends.add(b); }
    size_t told = c.events.size();
    campaign::Campaign other = c;
    bool same = false;
    const int first = c.hour;
    for (int h = 1; h <= days * 24; ++h) {
        c.step();
        if (h == days * 12) {
            const auto t = c.save();
            same = other.load(t) && other.hash() == c.hash() && !other.sea.ocean.forces.empty();
            printf("      %zu forces at sea, %zu bytes\n", c.sea.ocean.forces.size(), t.size());
            for (int k = 0; k < 30 && same; ++k, ++h) c.step(), other.step();
            same = same && other.hash() == c.hash();
        }
        for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; (e.nation >= kFar || e.other >= kFar) && e.weight >= 1) printf("  day %2d %s\n", (c.hour - first) / 24, e.text.c_str());
    }
    check(same, "saved with forces at sea, opened, and goes the same way");
    for (uint8_t n : {jp, us, gb, nl}) { int lost = 0, all = 0; for (auto& s : c.sea.ships) if (s.nation == n) lost += s.gone(), ++all; printf("      %s: %d of %d warships lost, oil %d days\n", c.nations[n].name.c_str(), lost, all, int(c.farWord(n).oil)); }
    return bad;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "war")) return war() > 0;
    if (argc >= 2 && !std::strcmp(argv[1], "pacific")) return pacific(argc > 2 ? std::atoi(argv[2]) : 24) > 0;
    if (argc >= 2 && !std::strcmp(argv[1], "fleets")) return fleets(argc > 2 ? std::atoi(argv[2]) : 120, argc > 3 ? std::atoi(argv[3]) : 1, argc > 4 ? argv[4] : "") > 0;
    Net net;
    std::string error;
    const Files f = findFiles();
    if (!net.read(f.navy, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    int bad = 0;
    auto show = [&](const Net::Way& w) { for (size_t i = 0; i < w.by.size(); ++i) printf("%s%s", i ? " - " : "  ", net.points[size_t(w.by[i])].name.c_str()); puts(""); };
    if (argc == 3) {
        const auto w = net.way(net.find(argv[1]), net.find(argv[2]));
        show(w), printf("%d miles, %d hours at 10 knots\n", w.miles, w.takes(10));
        return !w;
    }
    // The shores, 2,048 to a turn.
    map::Globe globe;
    const std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".";
    if (globe.open(data + "/world.globe")) {
        globe.shore.resize(2048 * 1024);
        for (auto& c : globe.chunks) if (const auto& p = globe.pictures[c.picture]; p.name == "coast" && p.width >> c.level == 2048) if (std::vector<uint8_t> b; globe.read(c, b)) std::memcpy(globe.shore.data() + size_t(c.row) * 2048, b.data(), b.size());
        for (size_t i = 0; i < net.points.size(); ++i) for (auto& l : net.points[i].links) if (l.to > int(i)) {
            const auto &a = net.points[i], &b = net.points[size_t(l.to)];
            const Net::Way w{{int16_t(i), l.to}, l.miles, 0};
            if (a.hours || b.hours) continue;                   // a canal
            int dry = 0;
            double lon = 0, lat = 0;
            // Off a harbour, in a strait and among islands the picture is too coarse: the first and last thirty miles are not asked for.
            for (double m = 30; m < l.miles - 30; m += 8) { double x, y; map::ball::lonLat(net.along(w, m), x, y); if (globe.land(x, y)) { if (!dry) lon = x, lat = y; ++dry; } }
            if (dry > 3) printf("LAND: %s - %s, %d miles, from %.1f %.1f on for %d\n", a.name.c_str(), b.name.c_str(), l.miles, lon, lat, dry * 8), ++bad;
        }
    } else puts("no globe: the shores are not looked at");
    for (auto& p : net.points) if (p.links.empty() || !net.way(net.find("Atlantic, 50 N"), net.find(p.name))) printf("nobody gets to %s\n", p.name.c_str()), ++bad;
    // Sea miles from harbour to harbour: Distances Between Ports, Pub. 151, 11th edition (U.S. National Geospatial-Intelligence Agency, 2001; a work of the American government). Its ways end at the quays, ours where open water begins:
    // of Saigon the 45 miles of river are taken off. Pearl Harbor stands for Honolulu, Yokosuka for Yokohama, Simonstown for Cape Town.
    const struct { const char *a, *b; int miles; } table[] = {{"San Francisco", "Pearl Harbor", 2091}, {"San Francisco", "Yokosuka", 4536}, {"San Francisco", "Manila", 6221}, {"Pearl Harbor", "Manila", 4767}, {"Pearl Harbor", "Yokosuka", 3395}, {"Yokosuka", "Truk", 1832}, {"Kobe", "Shanghai", 789}, {"Hong Kong", "Manila", 631}, {"Hong Kong", "Singapore", 1454}, {"Singapore", "Colombo", 1581}, {"Singapore", "Rangoon", 1109}, {"Singapore", "Saigon", 604}, {"Colombo", "Aden", 2094}, {"Colombo", "Rangoon", 1268}, {"Colombo", "Fremantle", 3122}, {"New York", "Simonstown", 6786}, {"New York", "Rio de Janeiro", 4770}, {"Balboa", "San Francisco", 3245}, {"Balboa", "Sydney", 7674}, {"Sydney", "Auckland", 1280}, {"Sydney", "Pearl Harbor", 4420}, {"Yokosuka", "Singapore", 2889}, {"Yokosuka", "Hong Kong", 1585}, {"Vladivostok", "Kobe", 805}, {"Durban", "Colombo", 3704}, {"Aden", "Port Said", 1400}, {"Rangoon", "Port Said", 4696}, {"Manila", "Davao", 831}};
    for (auto& t : table) {
        const auto w = net.way(net.find(t.a), net.find(t.b));
        const bool ok = w && std::abs(w.miles - t.miles) <= 40 + t.miles * 5 / 100;
        if (!ok) printf("%s to %s: %d miles, the table has %d\n", t.a, t.b, w.miles, t.miles), show(w), ++bad;
    }
    printf("%zu points; %s\n", net.points.size(), bad ? "FAILED" : "passed");
    return bad > 0;
}
