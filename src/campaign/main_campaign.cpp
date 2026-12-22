// Runs the war in Europe from 1 September 1939 by itself and compares it with history.
//   campaign --why DAY [--seed S]                    what every staff weighed and every division does at noon of that day of September
//   campaign --mokra                                the battle of Mokra as a sector of the war, and what follows from it
//   campaign --sectors N [--hours H] [--days D]     N sectors as company battles, against the theatre's own rules
//   campaign [--runs N] [--seed S] [--days D] [--log] [--units] [--watch NAME] [--map PREFIX] [--save FILE] [--load FILE] [--data DIR] [--oob DIR] [--threads T] [--orders]
#include "battlefield.hpp"
#include "campaign.hpp"
#include "fights.hpp"
#include "deploy.hpp"
#include "savefile.hpp"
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
struct Town { const char* name; int day; };                  // when it was taken; days count from 1 September
constexpr Town kTowns[] = {{"Częstochowa", 3}, {"Katowice", 4}, {"Kielce", 5}, {"Bydgoszcz", 5}, {"Kraków", 6}, {"Toruń", 7}, {"Radom", 8}, {"Łódź", 9}, {"Poznań", 10}, {"Rzeszów", 9},
    {"Gdynia", 14}, {"Białystok", 15}, {"Lublin", 18}, {"Wilno", 19}, {"Grodno", 22}, {"Lwów", 22}, {"Warszawa", 28}, {"Modlin", 29}};
constexpr int kTownCount = int(sizeof kTowns / sizeof *kTowns);
// Watched as well, but in no mark: small places with a battle to their name (data/oob/battles.tsv).
struct Spot { const char* name; int day; double lon, lat; };
constexpr Spot kSpots[] = {{"Tomaszów Mazowiecki", 6, 20.009, 51.531}, {"Tomaszów Lubelski", 20, 23.417, 50.448}};
constexpr int kSeen = kTownCount + int(sizeof kSpots / sizeof *kSpots);
constexpr const char* nameOf(int i) { return i < kTownCount ? kTowns[i].name : kSpots[i - kTownCount].name; }
constexpr int dayOfTown(int i) { return i < kTownCount ? kTowns[i].day : kSpots[i - kTownCount].day; }

struct Marks {                                                  // what one run came to; hours, -1 for never
    std::string first;                                          // the first German division before Warsaw
    int reached = -1, ended = -1, soviets = -1;
    int town[kSeen];                                            // taken for good; the last time it changed hands
    int retaken = 0;                                            // towns won back by Poland
    int west = 0;                                               // per cent of the Polish army lost west of Vistula and San by 22 September, Warsaw and Modlin apart
    int bzura = 0, radom = 0;                                   // men of the divisions lost there in time, thousands
    int taken22 = 0;                                            // prisoners by the end of 22 September
    int polishDead = 0, polishTaken = 0, polishOut = 0, scattered = 0, germanDead = 0, germanTanks = 0, germanPlanes = 0;
    int saar = 0, alsace = 0, westLost = 0;                     // most German squares France held at a time, French squares Germany did; French and British losses, prisoners too
    int crowdHour = 0, crowdCell = -1;
    int crowd = 0;                                              // most divisions of one side on a square, after the first day
    Marks() { std::fill(town, town + kSeen, -1); }
    int fell() const { return town[kTownCount - 2]; }
};
struct Places { int warsaw = -1, modlin = -1, bzura = -1, radom = -1; int town[kSeen]; uint8_t germany = 0, poland = 0, france = 0, britain = 0, soviet = 0; std::vector<std::pair<double, double>> river; };

// West of the lower and middle Vistula and the San, at this northing? Warsaw, on both banks, counts as west.
bool west(const Campaign& c, const Places& p, int cell) {
    if (c.ground->apart(cell, p.warsaw) <= 1) return true;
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
    auto at = [&](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return c.ground->cellAt(x, y); };
    for (int i = 0; i < kTownCount; ++i) { p.town[i] = -1; for (auto& t : c.ground->cities) if (t.name == kTowns[i].name) p.town[i] = t.cell; }
    for (int i = kTownCount; i < kSeen; ++i) p.town[i] = at(kSpots[i - kTownCount].lon, kSpots[i - kTownCount].lat);
    p.warsaw = p.town[kTownCount - 2], p.modlin = p.town[kTownCount - 1], p.bzura = at(19.75, 52.25), p.radom = at(21.05, 51.25);
    for (auto [lon, lat] : {std::pair{18.9, 54.3}, {18.8, 53.6}, {18.6, 53.0}, {19.4, 52.6}, {20.6, 52.45}, {21.05, 52.2}, {21.7, 51.6}, {21.8, 51.1}, {21.75, 50.6}, {22.3, 50.2}, {22.8, 49.8}, {22.4, 49.3}}) {
        double x, y;
        map::project(lon, lat, x, y), p.river.push_back({x, y});
    }
    return p;
}
void watch(const Campaign& c, const Places& p, Marks& m) {
    if (m.reached < 0) for (auto& u : c.units) if (u.nation == p.germany && u.inField() && c.ground->apart(u.cell, p.warsaw) <= 2) { m.reached = c.since(), m.first = u.name; break; }
    for (int i = 0; i < kSeen; ++i) if (p.town[i] >= 0) {
        const bool polish = c.owner[size_t(p.town[i])] == p.poland;
        if (polish && m.town[i] >= 0) m.town[i] = -1, m.retaken += i < kTownCount;
        else if (!polish && m.town[i] < 0) m.town[i] = c.since();
    }
    if (m.ended < 0) m.germanPlanes = c.nations[p.germany].planesLost;                   // until the end in Poland, as the 285 are counted
    if (m.ended < 0 && c.nations[p.poland].fallen) m.ended = c.since();
    if (m.soviets < 0 && c.enemies(p.soviet, p.poland)) m.soviets = c.since();
    if (c.since() == 22 * 24) m.taken22 = c.nations[p.poland].prisoners;
    if (c.hour % 24 == 12 && c.since() > 24) {
        int saar = 0, alsace = 0;
        for (int q : c.ground->landCells) {
            uint8_t h = c.ground->home[size_t(q)], o = c.owner[size_t(q)];
            saar += h == p.germany && (o == p.france || o == p.britain), alsace += h == p.france && o == p.germany;
            int most[2] = {};
            for (int j : c.at(q)) ++most[c.units[size_t(j)].nation == p.poland];
            if (int k = std::max(most[0], most[1]); k > m.crowd) {
                m.crowd = k, m.crowdHour = c.since(), m.crowdCell = q;
            }
        }
        m.saar = std::max(m.saar, saar), m.alsace = std::max(m.alsace, alsace);
    }
}
void finish(const Campaign& c, const Places& p, Marks& m) {
    auto& po = c.nations[p.poland];
    auto& ge = c.nations[p.germany];
    int64_t all = 0, in = 0, bz = 0, ra = 0;
    for (auto& u : c.units) if (u.nation == p.poland) {
        all += u.start;
        if (!u.gone_() || u.state == State::Interned) continue;
        const int far = std::min(c.ground->apart(u.endCell, p.warsaw), p.modlin >= 0 ? c.ground->apart(u.endCell, p.modlin) : 99);
        if (u.endHour - c.midnight() < 22 * 24 && far > 2 && west(c, p, u.endCell)) in += u.start;
        if (u.endHour - c.midnight() < 22 * 24 && far > 2 && c.ground->metres(u.endCell, p.bzura) < 75000) bz += u.start;
        if (u.endHour - c.midnight() < 16 * 24 && c.ground->metres(u.endCell, p.radom) < 60000) ra += u.start;
    }
    m.west = int(in * 100 / std::max<int64_t>(1, all)), m.bzura = int(bz / 1000), m.radom = int(ra / 1000);
    m.polishDead = po.dead, m.polishTaken = po.prisoners, m.polishOut = po.interned, m.scattered = po.scattered, m.germanDead = ge.dead, m.germanTanks = ge.tanksLost;
    for (auto n : {p.france, p.britain}) m.westLost += c.nations[n].dead + c.nations[n].prisoners;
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
    double railX = 0, railY = 0, toX = 0, toY = 0;
    std::string data = getenv("WW2_DATA") ? getenv("WW2_DATA") : std::string(getenv("HOME") ? getenv("HOME") : ".") + "/ww2-data", pictures, save, load, oob;
    int runs = 50, days = 63, threads = 5;
    uint64_t seed = 1;
    bool log = false, orders = false, list = false;
    int sectors = 0, hours = 12, why = 0;
    bool mokra = false, companies = false;
    int keepDay = 0;                                            // every battle that is going on when this day begins is written into `keepAt`
    std::string keepAt, single;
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
        else if (a == "--orders") orders = true;
        else if (a == "--rail") { railX = std::atof(value()), railY = std::atof(value()), toX = std::atof(value()), toY = std::atof(value()); }      // LON LAT LON LAT: whether a line leads there on the map
        else if (a == "--units") list = true;
        else if (a == "--why") why = atoi(value()), log = true;
        else if (a == "--mokra") mokra = true;
        else if (a == "--companies") companies = true;
        else if (a == "--keep") keepDay = atoi(value()), keepAt = value(), companies = true;
        else if (a == "--battle") single = value();
        else if (a == "--sectors") sectors = std::max(1, atoi(value()));
        else if (a == "--hours") hours = std::max(1, atoi(value()));
        else if (a == "--watch") eye = value(), log = true;
        else if (a == "--map") pictures = value(), log = true;
        else if (a == "--save") save = value(), log = true;
        else if (a == "--load") load = value(), log = true;
        else return fprintf(stderr, "campaign [--runs N] [--seed S] [--days D] [--log] [--units] [--watch NAME] [--map PREFIX] [--save FILE] [--load FILE] [--data DIR] [--oob DIR] [--threads T] [--orders] [--companies] [--keep DAY DIR] [--battle FILE [--hours N] [--log]]\n"), 2;
    }
    using Clock = std::chrono::steady_clock;
    auto since = [](Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); };
    map::World world;
    std::string error, terrain = data + "/europe.map";
    if (!std::filesystem::exists(terrain)) terrain = data + "/europe8.map";
    if (!world.open(terrain, data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!single.empty()) {                                      // one battle out of a war, by itself: no orders, shells or aircraft come from above
        std::ifstream f(single, std::ios::binary);
        const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        sim::Battle b;
        scenario::Scene at;
        if (!battlefield::ground(world, sim::Battle::sceneOf(bytes), b, at, calendar::dayOf(1939, 9, 1)) || !b.load(bytes)) return fprintf(stderr, "%s: not a battle\n", single.c_str()), 1;
        size_t told = b.events.size();
        for (int h = 0; h <= hours; ++h) {
            int men[2] = {}, there[2] = {}, contact = b.inContact(), fired = 0;
            for (auto& m : b.companies) men[int(m.side)] += m.men, there[int(m.side)] += !m.gone(), fired += m.fired;
            printf("%s %02d:%02d  Germany's side %d men in %d companies, the other %d in %d; %d in contact, %d firing\n", dateOf(b.tick / 1440).c_str(), b.tick / 60 % 24, b.tick % 60, men[0], there[0], men[1], there[1], contact, fired);
            for (int m = 0; m < 60 && h < hours; ++m) b.step();
            for (; log && told < b.events.size(); ++told) printf("    %02d:%02d %s\n", b.events[told].tick / 60 % 24, b.events[told].tick % 60, b.events[told].text.c_str());
        }
        return 0;
    }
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
    if (railY) {
        const Ground& g = *ground;
        double ax, ay, bx, by, lon, lat;
        map::project(railX, railY, ax, ay), map::project(toX, toY, bx, by);
        const int from = g.cellAt(ax, ay), to = g.cellAt(bx, by);
        auto near = [&](int c, const std::vector<int>& of) { int best = -1; for (int q : of) if (best < 0 || g.metres(q, c) < g.metres(best, c)) best = q; return best; };
        std::vector<int> all;
        for (int c : g.landCells) if (g.rail[size_t(c)]) all.push_back(c);
        std::vector<int> line{near(from, all)};
        std::vector<uint8_t> in(g.size());
        in[size_t(line[0])] = 1;
        for (size_t k = 0; k < line.size(); ++k) for (int d = 0; d < 8; ++d) if (g.rail[size_t(line[k])] >> d & 1) if (const int q = g.step(line[k], d); q >= 0 && !in[size_t(q)]) in[size_t(q)] = 1, line.push_back(q);
        const int end = near(to, line);
        map::unproject(g.mapX(end), g.mapY(end), lon, lat);
        printf("nearest line %.0f km from the first place; %zu squares hang together with it; it comes within %.0f km of the second, at %.2f %.2f; land of %s\n", g.metres(line[0], from) / 1000, line.size(), g.metres(end, to) / 1000, lon, lat, start.nations[g.home[size_t(end)]].name.c_str());
        return 0;
    }
    const Places places = find(start);
    if (places.warsaw < 0) return fprintf(stderr, "no Warsaw on this map\n"), 1;
    int count[kNations] = {};
    for (auto& u : start.units) ++count[u.nation];
    printf("%d by %d squares of 8 km read in %.1f s; %zu divisions and brigades from %s:", ground->w, ground->h, groundTime, start.units.size(), files.oob.c_str());
    for (auto n : {places.germany, places.poland, places.soviet, places.france, places.britain}) printf(" %s %d", start.nations[n].name.c_str(), count[n]);
    int planes[kNations] = {};
    for (auto& w : start.wings) planes[w.nation] += w.planes;
    printf(", %zu notes\n%zu groups of aircraft: Germany %d, Poland %d, Soviet Union %d, France %d, United Kingdom %d\n", notes.size(), start.wings.size(), planes[places.germany], planes[places.poland], planes[places.soviet], planes[places.france], planes[places.britain]);

    // With --companies every fight is a battle, and --threads go to the battles of one war after another.
    battlefield::Layout unfold;
    if (companies && !battlefield::readLayout(files.oob, start, unfold, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto run = [&](uint64_t s, Marks& m, Campaign* keep, bool draw, int crew = 0, uint64_t* whole = nullptr) {
        Campaign c = start;
        c.seed = s;
        if (orders) for (auto& t : c.timeline) if (t.nation == c.player && !t.choice) t.choice = 1;          // the player gives every order that history has him give
        std::unique_ptr<battlefield::Fights> fights;
        if (companies) fights = std::make_unique<battlefield::Fights>(world, unfold), c.companies = true, fights->threads = crew ? crew : threads;
        double inBattles = 0, inTheatre = 0;
        auto began = Clock::now();
        if (!load.empty()) {
            savefile::File f;
            std::string why = "it holds no theatre, or one of another map";
            if (!savefile::read(load, f, why) || !f.find("theatre") || !c.load(f.find("theatre")->bytes)) { fprintf(stderr, "%s: %s\n", load.c_str(), why.c_str()); exit(1); }
        }
        while (c.since() < days * 24) {
            if (draw && !pictures.empty()) for (int d : {1, 4, 8, 12, 17, 21, 28, 35}) if (c.since() == (d - 1) * 24 + 12) picture(c, pictures + std::to_string(d / 10) + std::to_string(d % 10) + ".ppm");
            if (draw && c.hour % 24 == 12 && !eye.empty()) for (auto& u : c.units) if (u.name.find(eye) != std::string::npos && c.war(u.nation)) {
                double lon, lat, tx = 0, ty = 0;
                map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat);
                if (u.target >= 0) map::unproject(ground->mapX(u.target), ground->mapY(u.target), tx, ty);
                printf("%2d %-34s %.1f %.1f  to %.1f %.1f  men %5d tanks %3d+%3d coh %4d sup %4d fat %4d dug %4d state %d mission %d wait %d assault %d near %d cut %d flow %d\n", c.since() / 24 + 1, u.name.c_str(), lon, lat, tx, ty, u.men, u.tanks, u.broken, u.cohesion, u.supply, u.fatigue, u.dug, int(u.state), int(u.mission), u.wait, u.assault >= 0, c.hostileNear(u.cell, u.nation), u.cut, c.flow[size_t(u.cell)]);
            }
            if (draw && why && c.since() == why * 24 - 12) {               // what the staffs know and want, at noon of one day
                static const char* mi[] = {"stand", "hold", "attack", "reserve", "withdraw", "refuge"};
                printf("---- %s, noon: headquarters\n", dateOf(c.hour / 24).c_str());
                for (size_t h = 0; h < c.hqs.size(); ++h) {
                    const Hq& q = c.hqs[h];
                    if (!c.war(q.nation) || q.cell < 0 || q.options.empty()) continue;
                    printf("%s, %s: at %s; %s for %d hours\n", c.nations[q.nation].name.c_str(), q.name.c_str(), c.place(q.cell).c_str(), q.objective >= 0 ? c.place(q.objective).c_str() : "no objective", c.hour - q.hold);
                    for (auto& o : q.options) printf("    %4d %s%s, chance %d %%, %d days\n", o.score, o.name.c_str(), o.plan == q.plan ? " *" : "", o.chance, o.days);
                }
                puts("---- divisions");
                for (size_t i = 0; i < c.units.size(); ++i) {
                    const Unit& u = c.units[i];
                    if (!c.war(u.nation) || !u.inField() || (u.nation != places.germany && u.nation != places.poland) || ground->mapX(u.cell) < -900e3 + 0) continue;
                    double lon, lat;
                    map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat);
                    const Progress p = c.progress(int(i));
                    printf("%-3s %-34s %-22s %.1f %.1f  %s to %s, %s %s, %d h; coh %d sup %d fat %d cut %d near %d here %zu\n", u.nation == places.germany ? "GER" : "POL", u.name.c_str(), u.hq >= 0 ? c.hqs[size_t(u.hq)].name.c_str() : "", lon, lat,
                        mi[int(u.mission)], c.place(u.target).c_str(), words(p.doing), words(p.reason), p.hours, u.cohesion, u.supply, u.fatigue, u.cut, c.hostileNear(u.cell, u.nation), c.at(u.cell).size());
                }
            }
            if (fights && draw && keepDay && c.since() == (keepDay - 1) * 24) {
                std::filesystem::create_directories(keepAt);
                std::ofstream list(keepAt + "/list.txt");
                list << "Battles at the beginning of " << dateOf(c.hour / 24) << ", seed " << s << ". Side 0 is Germany's in all of them.\nfile\tname\tsince hour\tdivisions of side 0\tof side 1\n";
                for (auto& f : fights->list) {
                    const std::string name = std::to_string(f.id) + ".battle";
                    const auto bytes = f.battle->save();
                    std::ofstream(keepAt + "/" + name, std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
                    list << name << '\t' << f.name << '\t' << f.hour - c.midnight();
                    for (int side = 0; side < 2; ++side) {
                        list << '\t';
                        for (auto& m : f.members) if (m.here && int(m.side) == side) list << c.units[size_t(m.unit)].name << ' ' << c.units[size_t(m.unit)].men << (c.units[size_t(m.unit)].assault >= 0 ? " attacks" : "") << "; ";
                    }
                    list << '\n';
                }
                printf("%zu battles kept in %s\n", fights->list.size(), keepAt.c_str());
            }
            if (fights) {
                auto t = Clock::now();
                fights->until(c.hour * 60 + 60, crew ? crew : threads);
                inBattles += since(t), t = Clock::now();
                c.step(), fights->hour(c);
                inTheatre += since(t);
                if (draw && c.hour % 24 == 0) {
                    int n = 0;
                    for (auto& f : fights->list) for (auto& q : f.battle->companies) n += !q.gone();
                    const Nation &de = c.nations[places.germany], &pl = c.nations[places.poland];
                    printf("%s: %zu battles, %d companies; day %.1f s, battles %.1f, war and openings %.1f; Germany %d dead and wounded, %d tanks, Poland %d and %d prisoners; opened %d, joined %d, merged %d, closed %d, no room %d\n", dateOf(c.hour / 24).c_str(), fights->list.size(), n, since(began), inBattles, inTheatre,
                        de.dead, de.tanksLost, pl.dead, pl.prisoners, fights->tally.opened, fights->tally.joined, fights->tally.merged, fights->tally.closed, fights->tally.refused);
                    for (auto& w : fights->notes) printf("    %s\n", w.c_str());
                    for (auto& w : fights->journal) printf("    %s\n", w.c_str());
                    fights->journal.clear(), fights->notes.clear(), inBattles = inTheatre = 0, began = Clock::now();
                    fflush(stdout);
                }
            } else c.step();
            watch(c, places, m);
        }
        if (whole) *whole = fights ? fights->hash(c) : c.hash();
        finish(c, places, m);
        if (keep) *keep = std::move(c);
    };
    auto day = [](int h) { return h < 0 ? 0 : h / 24 + 1; };    // of September; 31 is 1 October

    // Mokra as a sector of the war: opened at 05:00, fought to the evening beside the theatre, saved and loaded on the way, closed.
    if (mokra) {
        Campaign c = start;
        c.seed = seed;
        while (c.since() < 5) c.step();
        sim::Battle b;
        scenario::Scene scene;
        if (!scenario::mokra(world, b, scene, {.day = c.start / 24})) return fprintf(stderr, "no railway at Mokra\n"), 1;
        b.seed = seed;
        battlefield::Tie tie = battlefield::joinMokra(c, b, scene), again;
        if (tie.shares.size() != 2) return fprintf(stderr, "the divisions of Mokra are not in the orders of battle\n"), 1;
        while (b.since() < 19 * 60) {
            b.step();
            if (b.tick % 60 == 0 && c.hour < b.tick / 60) c.step();
        }
        if (!again.load(tie.save()) || again.save() != tie.save()) return fprintf(stderr, "the tie does not survive saving\n"), 1;
        auto o = battlefield::settle(c, again, b);
        c.close(o);
        for (auto& f : tie.forces) {
            const Unit& u = c.units[size_t(f.unit)];
            printf("%-28s men %5d to %5d, tanks %3d to %3d and %d in the workshops, guns %2d to %2d, cohesion %4d, supply %4d, now %s\n", u.name.c_str(), f.men, u.men, f.tanks, u.tanks, u.broken, f.guns, u.guns, u.cohesion, u.supply, c.place(u.cell).c_str());
        }
        for (int h = 0; h < 72; ++h) c.step();
        for (auto& f : tie.forces) { const Unit& u = c.units[size_t(f.unit)]; printf("three days later %-28s men %5d, %s, %s\n", u.name.c_str(), u.men, c.place(u.cell).c_str(), words(c.progress(f.unit).doing)); }
        return 0;
    }

    // Opens sectors as company battles in the first days of the war, fights them out, and compares each with what the theatre's own
    // rules make of the same divisions over the same hours.
    if (sectors) {
        battlefield::Layout layout;
        deploy::Chart chart(world);
        if (!battlefield::readLayout(files.oob, start, layout, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
        Campaign c = start;
        c.seed = seed;
        double men[2][2] = {}, held[2] = {};
        int done = 0;
        for (int d = 0; done < sectors && c.since() < days * 24; ++d) {
            while (c.since() < 5 + 24 * d || c.hour % 24 != 6) c.step();
            auto all = battlefield::clashes(c, places.germany);
            for (size_t i = 0; i < all.size() && i < 2 && done < sectors; ++i, ++done) {
                auto& k = all[i];
                Campaign here = c, theirs = c;
                t0 = Clock::now();
                auto f = battlefield::raise(world, chart, layout, here, k, error);
                if (!f.battle) { printf("%s\n", error.c_str()); continue; }
                double build = since(t0);
                size_t companies = f.battle->companies.size();
                t0 = Clock::now();
                for (int h = 0; h < hours * 60; ++h) f.battle->step();
                double fought = since(t0);
                auto o = battlefield::settle(here, f.tie, *f.battle);
                for (int h = 0; h < hours; ++h) here.step(), theirs.step();
                here.close(o);
                printf("%s, %02d:00, %s: %zu companies, ground %.1f s, %d hours fought in %.1f s\n", dateOf(c.hour / 24).c_str(), c.hour % 24, c.place(k.cell).c_str(), companies, build, hours, fought);
                for (auto& n : f.notes) printf("    %s\n", n.c_str());
                for (auto& x : f.tie.shares) if (x.troop >= 0) printf("    with %s: %s, %zu companies, %d men\n", c.units[size_t(x.unit)].name.c_str(), c.troops[size_t(x.troop)].name.c_str(), x.companies.size(), x.men);
                bool stood[2] = {};
                for (auto& q : f.tie.forces) {
                    const Unit &b = here.units[size_t(q.unit)], &t = theirs.units[size_t(q.unit)];
                    const bool def = std::find(k.defenders.begin(), k.defenders.end(), q.unit) != k.defenders.end();
                    printf("  %-34s %6d men %3d tanks  battle: lost %5d men %3d tanks, cohesion %4d%s   theatre: lost %5d men %3d tanks, cohesion %4d%s\n", b.name.c_str(), q.men, q.tanks,
                        q.men - b.men, q.tanks - b.tanks, b.cohesion, def && b.cell != q.cell ? ", gave way" : "", q.men - t.men, q.tanks - t.tanks, t.cohesion, def && t.cell != q.cell ? ", gave way" : "");
                    men[def][0] += q.men - b.men, men[def][1] += q.men - t.men;
                    if (def) stood[0] |= b.cell == q.cell, stood[1] |= t.cell == q.cell;
                }
                held[0] += stood[0], held[1] += stood[1];
            }
        }
        printf("%d sectors. Attackers lost %.0f men in the battles and %.0f by the theatre's rules, defenders %.0f and %.0f; the defence stood in %.0f and %.0f\n", done, men[0][0], men[0][1], men[1][0], men[1][1], held[0], held[1]);
        return 0;
    }

    if (log) {
        Marks m;
        Campaign c;
        t0 = Clock::now();
        run(seed, m, &c, true);
        double secs = since(t0);
        for (auto& e : c.events) printf("%-18s %02d:00  %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.text.c_str());
        if (list) for (auto& u : c.units) if (c.war(u.nation)) {
            const char* st[] = {"mobilising", "ready", "withdrawing", "routed", "away", "on train", "destroyed", "captured", "interned", "disbanded"};
            const char* mi[] = {"stand", "hold", "attack", "reserve", "withdraw", "refuge"};
            double lon, lat;
            map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), lon, lat);
            printf("  %-14s %-40s %6d of %6d men %4d tanks  coh %4d sup %4d fat %4d  %-11s %-8s %.1f E %.1f N\n", c.nations[u.nation].name.c_str(), u.name.c_str(), u.men, u.start, u.tanks, u.cohesion, u.supply, u.fatigue, st[int(u.state)], mi[int(u.mission)], lon, lat);
        }
        printf("%.1f s for %d days. Warsaw reached %d (%s), fell %d, end %d September; Soviet entry %d; %d %% of the Polish army lost west of Vistula and San by the 22nd\n", secs, days, day(m.reached), m.first.c_str(), day(m.fell()), day(m.ended), day(m.soviets), m.west);
        printf("Poland: %d killed and wounded, %d prisoners, %d interned, %d scattered. Germany: %d killed and wounded, %d tanks and %d aircraft lost. France and Britain: %d men; held %d German squares, lost %d\n",
               m.polishDead, m.polishTaken, m.polishOut, m.scattered, m.germanDead, m.germanTanks, m.germanPlanes, m.westLost, m.saar, m.alsace);
        // Formations that became others: never both at once.
        int twice = 0, done = 0, waiting = 0, came = 0, never = 0;
        for (size_t i = 0; i < c.changes.size(); ++i) {
            const uint8_t w = i < c.changed.size() ? c.changed[i] : 0;
            done += w == 1, waiting += w == 0 && c.changes[i].hour < c.hour;
            if (list && w == 0 && c.changes[i].hour < c.hour) printf("  still to change: %s\n", c.changes[i].id.c_str());
            if (c.changes[i].what == Change::Into) for (auto& a : c.units) if (a.id == c.changes[i].id && !a.gone_()) for (auto& b : c.units) if (!b.gone_() && std::find(c.changes[i].into.begin(), c.changes[i].into.end(), b.id) != c.changes[i].into.end()) ++twice, printf("  both exist: %s and %s\n", a.name.c_str(), b.name.c_str());
        }
        for (size_t k = 0; k < c.later.size(); ++k) { const uint8_t w = k < c.joined.size() ? c.joined[k] : 0; came += w == 1, never += w == 2; if (list && w != 1 && c.later[k].ready < c.hour) printf("  %s: %s\n", w ? "not raised" : "no place yet", c.later[k].name.c_str()); }
        printf("%d changes made, %d overdue, %d formations twice; %d new divisions, %d not raised\n", done, waiting, twice, came, never);
        printf("Bzura %d and Radom %d thousand men of divisions lost in time; most divisions on one square %d (%s, day %d); towns taken for good:", m.bzura, m.radom, m.crowd, c.place(m.crowdCell).c_str(), day(m.crowdHour));
        for (int i = 0; i < kSeen; ++i) printf(" %s %d (%d)", nameOf(i), day(m.town[i]), dayOfTown(i));
        puts("");
        if (c.home) for (auto& q : c.home.economy.months()) {   // what the front and the works told each other
            auto kt = [](const int64_t* v, int n) { int64_t s = 0; for (int i = 0; i < n; ++i) s += v[i]; return double(s) / 1e6; };
            printf("month %2d: shells asked %5.1f sent %5.1f made %5.1f kt; petrol and diesel asked %5.0f sent %5.0f, left %4.0f %4.0f; spirit asked %4.0f sent %4.0f; %6lld dead, %6lld hurt, %6lld replaced; %d divisions, %d forming; men %d weapons %d supplied %d, worth %d\n", q.month, kt(q.shellsAsked, nation::kShells), kt(q.fired, nation::kShells), kt(q.shells, nation::kShells),
                   double(q.fuelAsked[1][0] + q.fuelAsked[2][0]) / 1e6, double(q.fuel[1][0] + q.fuel[2][0]) / 1e6, double(q.stock[nation::Petrol]) / 1e6, double(q.stock[nation::Diesel]) / 1e6, double(q.fuelAsked[0][1]) / 1e6, double(q.fuel[0][1]) / 1e6,
                   (long long)q.dead, (long long)q.hurt, (long long)q.replaced, q.divisions, q.forming, q.manned, q.armed, q.supplied, q.power);
        }
        if (!save.empty()) {
            savefile::File f;
            f.head.minutes = c.hour * 60, f.head.line = dateOf(c.hour / 24), f.parts.push_back({"theatre", c.save()});
            std::string why;
            if (!savefile::write(save, f, why)) return fprintf(stderr, "%s\n", why.c_str()), 1;
            printf("saved %zu bytes, hash %016llx\n", f.parts[0].bytes.size(), (unsigned long long)c.hash());
        }
        return 0;
    }

    t0 = Clock::now();
    std::vector<Marks> r(static_cast<size_t>(runs));
    std::atomic<int> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < (companies ? 1 : std::min(threads, runs)); ++t) pool.emplace_back([&] { for (int i; (i = next++) < runs;) run(seed + uint64_t(i), r[size_t(i)], nullptr, false); });
    for (auto& t : pool) t.join();
    printf("%d campaigns of %d days in %.1f s\n", runs, days, since(t0));
    auto all = [&](auto f) { std::vector<int> v; for (auto& m : r) if (int x = f(m); x >= 0) v.push_back(x); return v; };
    int bad = 0;
    // The range wanted is around history, not around what the program does. The ratio shows how far off the middle run is.
    auto line = [&](const char* what, std::vector<int> v, const char* unit, int lo, int hi, double history, const char* note) {
        int got = median(v);
        bool ok = !v.empty() && got >= lo && got <= hi;
        char ratio[24] = "    ";
        if (history >= 5) snprintf(ratio, sizeof ratio, "%4.2f", got / history);
        printf("  %-4s %-52s %5d%-2s (%d-%d)  history %g%s, ratio %s  want %d-%d%s%s\n", ok ? "ok" : "OFF", what, got, unit, part(v, 0.1), part(v, 0.9), history, unit, ratio, lo, hi, *note ? "   " : "", note), bad += !ok;
    };
    auto share = [&](const char* what, int yes, int lo, const char* history) { int p = yes * 100 / runs; printf("  %-4s %-52s %5d %% of runs   want at least %d   history: %s\n", p >= lo ? "ok" : "OFF", what, p, lo, history), bad += p < lo; };
    puts("  Days count from 1 September: 31 is 1 October. Median, and in brackets the middle eight tenths of the runs.");
    int inTime = 0, reached = 0, late = 0, quiet = 0;
    for (auto& m : r) inTime += m.ended >= 28 * 24 && m.ended < 49 * 24 + 24, reached += m.reached >= 7 * 24 && m.reached < 15 * 24, late += m.fell() >= 20 * 24 && m.fell() < 36 * 24, quiet += m.alsace == 0;
    share("organised resistance ends in week 4 to 7", inTime, 60, "6 October, week 6");
    share("first Germans before Warsaw 8-15 September", reached, 60, "8 September");
    share("Warsaw falls 21 September to 5 October", late, 60, "28 September");
    share("Germany takes no French ground", quiet, 95, "none that autumn");
    auto when = [&](int i) { return all([&, i](Marks& m) { return m.town[i] < 0 ? -1 : day(m.town[i]); }); };
    line("day the first Germans stand before Warsaw", all([&](Marks& m) { return m.reached < 0 ? -1 : day(m.reached); }), "", 7, 11, 8, "");
    line("day Warsaw falls", when(kTownCount - 2), "", 23, 35, 28, "");
    line("day Modlin falls", when(kTownCount - 1), "", 23, 36, 29, "after Warsaw");
    line("day the last resistance ends", all([&](Marks& m) { return m.ended < 0 ? -1 : day(m.ended); }), "", 30, 44, 36, "Kock");
    line("days wrong for the middle one of 18 towns", all([&](Marks& m) { std::vector<int> v; for (int i = 0; i < kTownCount; ++i) if (int d = m.town[i] < 0 ? 63 : day(m.town[i]); true) v.push_back(std::abs(d - kTowns[i].day)); return median(v); }), "", 0, 3, 0, "taken for good");
    line("towns won back by Poland", all([](Marks& m) { return m.retaken; }), "", 0, 4, 1, "none for long");
    line("Polish army lost in the west by 22 September", all([](Marks& m) { return m.west; }), " %", 30, 60, 45, "Vistula and San, without Warsaw and Modlin; our sum of the divisions lost");
    line("lost on the Bzura by 22 September, thousands", all([](Marks& m) { return m.bzura; }), "", 110, 240, 180, "men of its divisions; about 170 thousand prisoners");
    line("lost around Radom by 16 September, thousands", all([](Marks& m) { return m.radom; }), "", 35, 100, 65, "men of its divisions; about 60 thousand prisoners");
    line("Polish prisoners by 22 September, thousands", all([](Marks& m) { return m.taken22 / 1000; }), "", 260, 520, 390, "our estimate from Bzura, Radom, the Corridor and the Soviet entry");
    line("Polish prisoners in all, thousands", all([](Marks& m) { return m.polishTaken / 1000; }), "", 460, 860, 660, "420 by Germany, 240 by the Soviet Union");
    line("Polish killed and wounded, thousands", all([](Marks& m) { return m.polishDead / 1000; }), "", 140, 280, 200, "");
    line("Polish troops interned, thousands", all([](Marks& m) { return m.polishOut / 1000; }), "", 60, 120, 85, "with airmen and staffs");
    line("German killed and wounded, thousands", all([](Marks& m) { return m.germanDead / 1000; }), "", 32, 63, 45, "");
    line("German tanks lost for good", all([](Marks& m) { return m.germanTanks; }), "", 160, 320, 227, "217 to 236");
    line("German aircraft lost", all([](Marks& m) { return m.germanPlanes; }), "", 200, 400, 285, "");
    line("German squares France held at most", all([](Marks& m) { return m.saar; }), "", 1, 6, 3, "the Saar, 200 sq km");
    line("men lost by France and Britain, thousands", all([](Marks& m) { return m.westLost / 1000; }), "", 0, 4, 2, "prisoners too");
    line("most divisions of one side on a square of 8 km", all([](Marks& m) { return m.crowd; }), "", 0, 6, 4, "ours");
    printf("  towns, day taken for good, median (history):");
    for (int i = 0; i < kSeen; ++i) printf(" %s %d (%d)%s", nameOf(i), median(when(i)), dayOfTown(i), i + 1 < kSeen ? "," : "\n");
    // The same seed must give the same war, whatever else the machine is doing.
    Marks a, b;
    uint64_t h1 = 0, h2 = 1;
    std::thread other([&] { run(seed, a, nullptr, false, 1, &h1); });
    run(seed, b, nullptr, false, 6, &h2), other.join();
    bool same = h1 == h2;
    printf("  %s\n", same ? "ok   the same seed gives the same war" : "OFF  the same seed gave two different wars");
    return bad || !same;
}
