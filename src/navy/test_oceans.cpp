// The net of the seas against the shores of the globe and against tables of distances: a second. test_oceans FROM TO: that way, point by point. test_oceans war: a squadron of September 1939 on its way over the oceans, half a minute.
#include "campaign/campaign.hpp"
#include "map/globe.hpp"
#include "map/world.hpp"
#include "net.hpp"
#include "navy.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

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
        if (a.on) { wrong += a.left > left, left = a.left; if (n % 48 == 0) printf("      hour %d: %s, %d miles to go\n", n, sea.placeAbroad(a.at).c_str(), a.left); }
        if (!saved && a.on && a.left < 4000) {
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
}  // namespace

int main(int argc, char** argv) {
    if (argc == 2 && !std::strcmp(argv[1], "war")) return war() > 0;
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
