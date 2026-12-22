// Runs the war in Europe from 1 September 1939 by itself and compares it with history.
//   campaign [--runs N] [--seed S] [--days D] [--log] [--units] [--watch NAME] [--map PREFIX] [--save FILE] [--load FILE] [--data DIR] [--oob DIR] [--threads T]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <thread>
using namespace campaign;

namespace {
struct Marks {                                                  // what one run came to; hours, -1 for never
    std::string first;                                          // the first German division before Warsaw
    int reached = -1, fell = -1, ended = -1, soviets = -1;
    int trapped = 0;                                            // per cent of the Polish army's men who never got away from west of Vistula and San
    int polishDead = 0, polishTaken = 0, polishOut = 0, germanDead = 0, germanTanks = 0, germanPlanes = 0;
    int westChanged = 0, westDead = 0;                          // squares that changed hands in the west; men lost there
    int beyond = 0;                                             // divisions caught in pockets of three or more
};
struct Places { int warsaw = -1; uint8_t germany = 0, poland = 0, france = 0, britain = 0, soviet = 0; std::vector<std::pair<double, double>> river; };

// West of the lower and middle Vistula and the San, at this northing?
bool west(const Campaign& c, const Places& p, int cell) {
    double x = c.ground->mapX(cell), y = c.ground->mapY(cell);
    auto& r = p.river;
    if (y > r.front().second) return x < r.front().first;
    for (size_t i = 0; i + 1 < r.size(); ++i) if (y <= r[i].second && y > r[i + 1].second)
        return x < r[i].first + (r[i + 1].first - r[i].first) * (y - r[i].second) / (r[i + 1].second - r[i].second);
    return x < r.back().first;
}
Places find(const Campaign& c) {
    Places p;
    for (size_t i = 1; i < c.nations.size(); ++i) {
        auto& n = c.nations[i].name;
        if (n == "Germany") p.germany = uint8_t(i);
        if (n == "Poland") p.poland = uint8_t(i);
        if (n == "France") p.france = uint8_t(i);
        if (n == "United Kingdom") p.britain = uint8_t(i);
        if (n == "Soviet Union") p.soviet = uint8_t(i);
    }
    for (auto& t : c.ground->cities) if (t.capital && t.country == p.poland) p.warsaw = t.cell;
    for (auto [lon, lat] : {std::pair{18.9, 54.3}, {18.8, 53.6}, {18.6, 53.0}, {19.4, 52.6}, {20.6, 52.45}, {21.05, 52.2}, {21.7, 51.6}, {21.8, 51.1}, {21.75, 50.6}, {22.3, 50.2}, {22.8, 49.8}, {22.4, 49.3}}) {
        double x, y;
        map::project(lon, lat, x, y), p.river.push_back({x, y});
    }
    return p;
}
void watch(const Campaign& c, const Places& p, Marks& m) {
    if (m.reached < 0) for (auto& u : c.units) if (u.nation == p.germany && u.inField() && c.ground->apart(u.cell, p.warsaw) <= 2) { m.reached = c.hour, m.first = u.name; break; }
    if (m.fell < 0 && c.owner[size_t(p.warsaw)] != p.poland) m.fell = c.hour;
    if (m.ended < 0) m.germanPlanes = c.nations[p.germany].planesLost;                   // until the end in Poland, as the 285 are counted
    if (m.ended < 0 && c.nations[p.poland].fallen) m.ended = c.hour;
    if (m.soviets < 0 && c.enemies(p.soviet, p.poland)) m.soviets = c.hour;
}
void finish(const Campaign& c, const Places& p, Marks& m) {
    auto& po = c.nations[p.poland];
    auto& ge = c.nations[p.germany];
    int64_t all = 0, in = 0;
    for (auto& u : c.units) if (u.nation == p.poland) {
        all += u.start;
        if (u.gone_() && u.state != State::Interned && west(c, p, u.endCell)) in += u.start;
    }
    m.trapped = int(in * 100 / std::max<int64_t>(1, all));
    m.polishDead = po.dead, m.polishTaken = po.prisoners, m.polishOut = po.interned, m.germanDead = ge.dead, m.germanTanks = ge.tanksLost;
    for (int q : c.ground->landCells) if (c.ground->home[size_t(q)] != p.poland && c.owner[size_t(q)] != c.ground->home[size_t(q)]) ++m.westChanged;
    m.westDead = c.nations[p.france].dead + c.nations[p.britain].dead;
}
int median(std::vector<int> v) { std::sort(v.begin(), v.end()); return v.empty() ? -1 : v[v.size() / 2]; }
int part(std::vector<int> v, double q) { std::sort(v.begin(), v.end()); return v.empty() ? -1 : v[size_t(q * double(v.size() - 1))]; }

// The front as a picture, for looking at a run without the game: PPM, 4 pixels a square, middle Europe.
void picture(const Campaign& c, const std::string& file) {
    const Ground& g = *c.ground;
    double x, y;
    map::project(20.3, 51.6, x, y);
    int mid = g.cellAt(x, y), W = 150, H = 112, S = 7, X0 = g.x(mid) - W / 2, Y0 = g.y(mid) - H / 2;
    std::vector<uint8_t> px(size_t(W * H * S * S) * 3);
    auto dot = [&](int cx, int cy, int u, int v, int r, int gg, int b) {
        int a = (cx - X0) * S + u, d = (H - 1 - (cy - Y0)) * S + (S - 1 - v);
        if (a < 0 || d < 0 || a >= W * S || d >= H * S) return;
        auto* o = &px[size_t(d * W * S + a) * 3];
        o[0] = uint8_t(r), o[1] = uint8_t(gg), o[2] = uint8_t(b);
    };
    auto colour = [&](uint8_t n) -> std::array<int, 3> {
        auto& s = c.nations[n].name;
        if (s == "Germany") return {150, 160, 150};
        if (s == "Poland") return {225, 170, 165};
        if (s == "Soviet Union") return {215, 130, 110};
        if (!n) return {120, 160, 200};
        return {225, 220, 195};
    };
    for (int cy = Y0; cy < Y0 + H; ++cy) for (int cx = X0; cx < X0 + W; ++cx) {
        if (cx < 0 || cy < 0 || cx >= g.w || cy >= g.h) continue;
        int q = cy * g.w + cx;
        auto k = g.land[size_t(q)] ? colour(c.owner[size_t(q)]) : std::array<int, 3>{120, 160, 200};
        for (int v = 0; v < S; ++v) for (int u = 0; u < S; ++u) {
            bool river = ((g.great[size_t(q)] & 1) && u == S - 1) || ((g.great[size_t(q)] & 4) && v == S - 1);
            bool rail = g.rail[size_t(q)] && c.track[size_t(q)] >= 100 && u == S / 2 && v == S / 2;
            if (river) dot(cx, cy, u, v, 60, 90, 220);
            else if (rail) dot(cx, cy, u, v, 90, 90, 90);
            else dot(cx, cy, u, v, k[0], k[1], k[2]);
        }
        if (int t = g.city[size_t(q)]; t >= 0 && g.cities[size_t(t)].people >= 150) for (int v = 2; v < 5; ++v) for (int u = 2; u < 5; ++u) dot(cx, cy, u, v, 255, 255, 0);
    }
    for (auto& u : c.units) if (u.inField()) {
        auto& s = c.nations[u.nation].name;
        int r = s == "Germany" ? 20 : s == "Poland" ? 200 : s == "Soviet Union" ? 150 : 90, gg = s == "Germany" ? 40 : 0, b = s == "Germany" ? 60 : s == "Poland" ? 30 : 0;
        bool fast = c.types[size_t(u.type)].motorised;
        for (int v = 1; v < S - 1; ++v) for (int w = 1; w < S - 1; ++w) {
            bool edge = v == 1 || w == 1 || v == S - 2 || w == S - 2;
            if (edge || fast) dot(g.x(u.cell), g.y(u.cell), w, v, r, gg, b);
            else if (u.assault >= 0) dot(g.x(u.cell), g.y(u.cell), w, v, 255, 140, 0);
            else dot(g.x(u.cell), g.y(u.cell), w, v, 240, 240, 240);
        }
    }
    std::ofstream f(file, std::ios::binary);
    f << "P6\n" << W * S << ' ' << H * S << "\n255\n";
    f.write(reinterpret_cast<const char*>(px.data()), std::streamsize(px.size()));
}
}  // namespace

int main(int argc, char** argv) {
    std::string data = getenv("WW2_DATA") ? getenv("WW2_DATA") : std::string(getenv("HOME") ? getenv("HOME") : ".") + "/ww2-data", pictures, save, load, oob;
    int runs = 50, days = 63, threads = 5;
    uint64_t seed = 1;
    bool log = false, list = false;
    std::string eye;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--data") data = value();
        else if (a == "--oob") oob = value();
        else if (a == "--runs") runs = std::max(1, atoi(value()));
        else if (a == "--seed") seed = strtoull(value(), nullptr, 10);
        else if (a == "--days") days = std::max(1, atoi(value()));
        else if (a == "--threads") threads = std::max(1, atoi(value()));
        else if (a == "--log") log = true;
        else if (a == "--units") list = true;
        else if (a == "--watch") eye = value(), log = true;
        else if (a == "--map") pictures = value(), log = true;
        else if (a == "--save") save = value(), log = true;
        else if (a == "--load") load = value(), log = true;
        else return fprintf(stderr, "campaign [--runs N] [--seed S] [--days D] [--log] [--units] [--watch NAME] [--map PREFIX] [--save FILE] [--load FILE] [--data DIR] [--oob DIR] [--threads T]\n"), 2;
    }
    using Clock = std::chrono::steady_clock;
    auto since = [](Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); };
    map::World world;
    std::string error, terrain = data + "/europe.map";
    if (!std::filesystem::exists(terrain)) terrain = data + "/europe8.map";
    if (!world.open(terrain, data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto t0 = Clock::now();
    auto ground = readGround(world, error);
    if (!ground) return fprintf(stderr, "%s\n", error.c_str()), 1;
    double groundTime = since(t0);
    Campaign start;
    std::vector<std::string> notes;
    Files files = findFiles(argv[0]);
    if (!oob.empty()) files.oob = oob;
    if (!readStart(files, world, ground, start, error, notes)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (log) for (auto& n : notes) printf("note: %s\n", n.c_str());
    const Places places = find(start);
    if (places.warsaw < 0) return fprintf(stderr, "no Warsaw on this map\n"), 1;
    int count[kNations] = {};
    for (auto& u : start.units) ++count[u.nation];
    printf("%d by %d squares of 8 km read in %.1f s; %zu divisions and brigades from %s:", ground->w, ground->h, groundTime, start.units.size(), files.oob.c_str());
    for (auto n : {places.germany, places.poland, places.soviet, places.france, places.britain}) printf(" %s %d", start.nations[n].name.c_str(), count[n]);
    printf(", %zu notes\n", notes.size());

    auto run = [&](uint64_t s, Marks& m, Campaign* keep, bool draw) {
        Campaign c = start;
        c.seed = s;
        if (!load.empty()) {
            std::ifstream f(load, std::ios::binary);
            if (!c.load({std::istreambuf_iterator<char>(f), {}})) { fprintf(stderr, "%s does not fit this map\n", load.c_str()); exit(1); }
        }
        while (c.hour < days * 24) {
            if (draw && !pictures.empty()) for (int d : {1, 4, 8, 12, 17, 21, 28, 35}) if (c.hour == (d - 1) * 24 + 12) picture(c, pictures + std::to_string(d / 10) + std::to_string(d % 10) + ".ppm");
            if (draw && c.hour % 24 == 12 && !eye.empty()) for (auto& u : c.units) if (u.name.find(eye) != std::string::npos && c.war(u.nation)) {
                double lon, lat, tx = 0, ty = 0;
                map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat);
                if (u.target >= 0) map::unproject(ground->mapX(u.target), ground->mapY(u.target), tx, ty);
                printf("%2d %-34s %.1f %.1f  to %.1f %.1f  men %5d tanks %3d+%3d coh %4d sup %4d fat %4d dug %4d state %d mission %d wait %d assault %d near %d cut %d flow %d\n", c.hour / 24 + 1, u.name.c_str(), lon, lat, tx, ty, u.men, u.tanks, u.broken, u.cohesion, u.supply, u.fatigue, u.dug, int(u.state), int(u.mission), u.wait, u.assault >= 0, c.hostileNear(u.cell, u.nation), u.cut, c.flow[size_t(u.cell)]);
            }
            c.step();
            watch(c, places, m);
        }
        finish(c, places, m);
        if (keep) *keep = std::move(c);
    };
    auto day = [](int h) { return h < 0 ? 0 : h / 24 + 1; };    // of September; 31 is 1 October

    if (log) {
        Marks m;
        Campaign c;
        t0 = Clock::now();
        run(seed, m, &c, true);
        double secs = since(t0);
        for (auto& e : c.events) printf("%-18s %02d:00  %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.text.c_str());
        if (list) for (auto& u : c.units) if (c.war(u.nation)) {
            const char* st[] = {"mobilising", "ready", "withdrawing", "routed", "away", "on train", "destroyed", "captured", "interned", "broken up"};
            const char* mi[] = {"stand", "hold", "attack", "reserve", "withdraw", "refuge"};
            double lon, lat;
            map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat);
            printf("  %-14s %-40s %6d of %6d men %4d tanks  coh %4d sup %4d fat %4d  %-11s %-8s %.1f E %.1f N\n", c.nations[u.nation].name.c_str(), u.name.c_str(), u.men, u.start, u.tanks, u.cohesion, u.supply, u.fatigue, st[int(u.state)], mi[int(u.mission)], lon, lat);
        }
        printf("%.1f s for %d days. Warsaw reached %d (%s), fell %d, end %d September; Soviet entry %d; %d %% of the Polish army lost west of Vistula and San\n", secs, days, day(m.reached), m.first.c_str(), day(m.fell), day(m.ended), day(m.soviets), m.trapped);
        printf("Poland: %d killed and wounded, %d prisoners, %d interned. Germany: %d killed and wounded, %d tanks and %d aircraft lost. West: %d squares changed hands, %d men lost by France and Britain\n",
               m.polishDead, m.polishTaken, m.polishOut, m.germanDead, m.germanTanks, m.germanPlanes, m.westChanged, m.westDead);
        if (c.home) for (auto& q : c.home.economy.months()) {   // what the front and the works told each other
            auto kt = [](const int64_t* v, int n) { int64_t s = 0; for (int i = 0; i < n; ++i) s += v[i]; return double(s) / 1e6; };
            printf("month %2d: shells asked %5.1f sent %5.1f made %5.1f kt; petrol and diesel asked %5.0f sent %5.0f, left %4.0f %4.0f; spirit asked %4.0f sent %4.0f; %6lld dead, %6lld hurt, %6lld replaced; %d divisions, %d forming; men %d weapons %d supplied %d, worth %d\n", q.month, kt(q.shellsAsked, nation::kShells), kt(q.fired, nation::kShells), kt(q.shells, nation::kShells),
                   double(q.fuelAsked[1][0] + q.fuelAsked[2][0]) / 1e6, double(q.fuel[1][0] + q.fuel[2][0]) / 1e6, double(q.stock[nation::Petrol]) / 1e6, double(q.stock[nation::Diesel]) / 1e6, double(q.fuelAsked[0][1]) / 1e6, double(q.fuel[0][1]) / 1e6,
                   (long long)q.dead, (long long)q.hurt, (long long)q.replaced, q.divisions, q.forming, q.manned, q.armed, q.supplied, q.power);
        }
        if (!save.empty()) { auto b = c.save(); std::ofstream(save, std::ios::binary).write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size())); printf("saved %zu bytes, hash %016llx\n", b.size(), (unsigned long long)c.hash()); }
        return 0;
    }

    t0 = Clock::now();
    std::vector<Marks> r(static_cast<size_t>(runs));
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < std::min(threads, runs); ++t) pool.emplace_back([&] { for (int i; (i = next++) < runs;) run(seed + uint64_t(i), r[size_t(i)], nullptr, false); });
    for (auto& t : pool) t.join();
    printf("%d campaigns of %d days in %.1f s\n", runs, days, since(t0));
    auto all = [&](auto f) { std::vector<int> v; for (auto& m : r) if (int x = f(m); x >= 0) v.push_back(x); return v; };
    int bad = 0;
    auto line = [&](const char* what, std::vector<int> v, const char* unit, int lo, int hi, const char* history) {
        int got = median(v);
        bool ok = !v.empty() && got >= lo && got <= hi;
        printf("  %-4s %-46s %6d%s  (%d-%d)  want %d-%d   history: %s\n", ok ? "ok" : "OFF", what, got, unit, part(v, 0.1), part(v, 0.9), lo, hi, history), bad += !ok;
    };
    auto share = [&](const char* what, int yes, int lo, const char* history) { int p = yes * 100 / runs; printf("  %-4s %-46s %6d %% of runs     want at least %d   history: %s\n", p >= lo ? "ok" : "OFF", what, p, lo, history), bad += p < lo; };
    puts("  days count from 1 September: 31 is 1 October. Median, and in brackets the middle eight tenths of the runs");
    int inTime = 0, reached = 0, late = 0;
    for (auto& m : r) inTime += m.ended >= 28 * 24 && m.ended < 49 * 24 + 24, reached += m.reached >= 7 * 24 && m.reached < 15 * 24, late += m.fell >= 20 * 24 && m.fell < 36 * 24;
    share("organised resistance ends in week 4 to 7", inTime, 60, "6 October, week 6");
    share("first Germans before Warsaw 8-15 September", reached, 60, "8 September");
    share("Warsaw falls 21 September to 5 October", late, 60, "28 September");
    line("day the first Germans stand before Warsaw", all([&](Marks& m) { return m.reached < 0 ? -1 : day(m.reached); }), "", 7, 15, "8");
    line("day Warsaw falls", all([&](Marks& m) { return m.fell < 0 ? -1 : day(m.fell); }), "", 21, 35, "28");
    line("day the last resistance ends", all([&](Marks& m) { return m.ended < 0 ? -1 : day(m.ended); }), "", 28, 49, "36");
    line("Polish army lost west of Vistula and San", all([](Marks& m) { return m.trapped; }), " %", 50, 85, "most of it");
    line("Polish killed and wounded, thousands", all([](Marks& m) { return m.polishDead / 1000; }), "", 100, 280, "about 200");
    line("Polish prisoners, thousands", all([](Marks& m) { return m.polishTaken / 1000; }), "", 350, 850, "about 420 by Germany, 240 by the Soviet Union");
    line("Polish troops interned, thousands", all([](Marks& m) { return m.polishOut / 1000; }), "", 20, 150, "about 85, with airmen and staffs");
    line("German killed and wounded, thousands", all([](Marks& m) { return m.germanDead / 1000; }), "", 25, 70, "about 45");
    line("German tanks lost for good", all([](Marks& m) { return m.germanTanks; }), "", 120, 450, "217 to 236");
    line("German aircraft lost", all([](Marks& m) { return m.germanPlanes; }), "", 150, 450, "285");
    line("squares of 64 sq km that changed hands in the west", all([](Marks& m) { return m.westChanged; }), "", 0, 12, "about 3, for a month");
    line("men lost by France and Britain, thousands", all([](Marks& m) { return m.westDead / 1000; }), "", 0, 6, "about 2");
    // The same seed must give the same war, whatever else the machine is doing.
    Marks a, b;
    Campaign c1, c2;
    std::thread other([&] { run(seed, a, &c1, false); });
    run(seed, b, &c2, false), other.join();
    bool same = c1.hash() == c2.hash();
    printf("  %s\n", same ? "ok   the same seed gives the same war" : "OFF  the same seed gave two different wars");
    return bad || !same;
}
