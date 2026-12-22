// Life behind the front in September 1939: who is on the roads round some places, that nobody jumps, that people go away from
// the enemy and columns come from a railway, and what it costs. Needs the map: WW2_DATA or ~/ww2-data.
//   test_rear [--at LON:LAT:DAY:HOUR]
//   test_rear --find airfields [COUNTRY [HOURS]]                        # on 5 September at 10:00, or so many hours after the war began
//   test_rear --find camps                                              # hospitals, ammunition points, railheads, headquarters
//   test_rear --find prisoners|wounded|ambulances|refugees|supply      # where some can be seen on each day, for taking pictures: --advance and --shot
#include "map/world.hpp"
#include "camp.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
using namespace campaign;

namespace {
int faults = 0;
void check(bool ok, const std::string& what, double got = 0) { printf("  %-4s %s (%g)\n", ok ? "ok" : "OFF", what.c_str(), got), faults += !ok; }
using Clock = std::chrono::steady_clock;
double since(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }
const char* const names[] = {"supply columns", "ambulances", "walking wounded", "prisoners", "refugees"};
struct Look { const char* name; double lon, lat; int day, hour; };
}  // namespace

int main(int argc, char** argv) {
    std::vector<Look> looks = {{"Czestochowa", 19.12, 50.81, 2, 11}, {"Lodz", 19.46, 51.77, 5, 10}, {"Garwolin", 21.62, 51.90, 7, 11}, {"Tarnow", 20.98, 50.01, 6, 15}, {"Siedlce", 22.27, 52.17, 8, 23}, {"Radom", 21.15, 51.40, 13, 9}, {"Lowicz", 19.94, 52.11, 19, 10}};
    Look own{"there", 0, 0, 1, 12};
    if (argc > 2 && !std::strcmp(argv[1], "--at") && std::sscanf(argv[2], "%lf:%lf:%d:%d", &own.lon, &own.lat, &own.day, &own.hour) == 4) looks = {own};
    const char *data = std::getenv("WW2_DATA"), *home = std::getenv("HOME");
    const std::string dir = data ? data : std::string(home ? home : ".") + "/ww2-data";
    map::World world;
    std::string error;
    if (!world.open(dir + "/europe.map", dir + "/europe.vec", error)) return printf("no map, nothing tested: %s\n", error.c_str()), 0;
    auto ground = readGround(world, error);
    Campaign c;
    std::vector<std::string> notes;
    const Files files = findFiles(argv[0]);
    battlefield::Layout layout;
    if (!ground || !readStart(files, world, ground, c, error, notes) || !battlefield::readLayout(files.oob, c, layout, error)) return printf("%s\n", error.c_str()), 1;
    deploy::Chart chart(world);
    deploy::Losses losses;
    const uint64_t untouched = c.hash();
    { auto s = deploy::behind(deploy::glimpse(c, losses, 0, 0), layout, 20e3); check(c.hash() == untouched, "looking changes nothing", double(s.size())); }

    if (argc > 2 && !std::strcmp(argv[1], "--find")) {
        for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == "Germany") c.player = uint8_t(i);        // as in the game
        if (!std::strcmp(argv[2], "airfields")) {
            while (c.since() < (argc > 4 ? std::atoi(argv[4]) : 4 * 24 + 10)) c.step(), losses.hear(c);
            std::map<int, int> at;
            for (auto& w : c.wings) if (w.planes > 0 && (argc < 4 || !*argv[3] || c.nations[w.nation].name == argv[3])) at[w.cell] += w.planes;
            for (auto [cell, planes] : at) {
                const double x = c.ground->mapX(cell), y = c.ground->mapY(cell);
                const auto news = deploy::glimpse(c, losses, x, y);
                const auto q = deploy::camps(chart, news, layout, {}, world.bases, 5000);
                double mx = 0, my = 0, lon, lat;
                int n = 0, away = 0, soon = 1 << 30;
                deploy::Flown f;
                for (auto& p : q.planes) if (c.ground->cellAt(p.stand.x, p.stand.y) == cell) mx += p.stand.x, my += p.stand.y, ++n, away += !deploy::where(p, c.hour * 3600.0, f) || f.z > 0;
                for (auto& p : q.planes) for (auto& [out, back] : p.flights) if (out >= c.hour * 60 && c.ground->cellAt(p.stand.x, p.stand.y) == cell) soon = std::min(soon, out);
                if (n) map::unproject(mx / n, my / n, lon, lat), printf("--advance %d --shot FILE:%.4f:%.4f:900  %d of %d aircraft, %d in the air:", c.since() * 60 - 285, lon, lat, n, planes, away);
                for (auto& w : c.wings) if (n && w.cell == cell && w.planes > 0) printf(" %s %s %d;", w.name.c_str(), w.plane.c_str(), w.planes);
                if (n && soon < 1 << 30) printf(" next take-off --advance %d", soon - (c.hour - c.since()) * 60 - 285);
                if (n && soon < 1 << 30) for (auto& p : q.planes) if (deploy::where(p, soon * 60.0 + 200, f) && std::hypot(f.at.x - p.stand.x, f.at.y - p.stand.y) > 20) {       // where the first ones are three minutes later
                    map::unproject(f.at.x, f.at.y, lon, lat), printf(", then at %.4f:%.4f, %.0f m up", lon, lat, f.z);
                }
                if (n) puts("");
            }
            return 0;
        }
        if (!std::strcmp(argv[2], "camps")) {                   // hospitals, ammunition points, railheads, headquarters
            for (const int day : {2, 5, 8, 12}) {
                while (c.since() < (day - 1) * 24 + 10) c.step(), losses.hear(c);
                std::map<int, int> told;
                for (size_t i = 0; i < c.units.size(); i += 3) if (const Unit& u = c.units[i]; u.inField() && u.cell >= 0 && c.hostileNear(u.cell, u.nation)) {
                    const auto news = deploy::glimpse(c, losses, c.ground->mapX(u.cell), c.ground->mapY(u.cell));
                    for (auto& q : deploy::camps(chart, news, layout, deploy::behind(news, layout, 25e3), world.bases, 20e3).crews) if (q.folk > deploy::Airmen && ++told[q.folk] <= 3) {
                        double lon, lat;
                        map::unproject(q.at.x, q.at.y, lon, lat);
                        printf("%s: --advance %d --shot FILE:%.4f:%.4f:150\n", deploy::folk[q.folk].name, c.since() * 60 - 285, lon, lat);
                    }
                }
            }
            return 0;
        }
        int kind = -1;
        for (int k = 0; k < 5; ++k) if (std::strstr(names[k], argv[2])) kind = k;
        while (c.since() < 40 * 24) {
            c.step(), losses.hear(c);
            if (c.hour % 24 != 10 && c.hour % 24 != 14) continue;
            // Round those who have lost most, or laid down their arms last.
            std::vector<std::pair<float, int>> best;
            for (size_t i = 0; i < c.units.size(); ++i) {
                const Unit& u = c.units[i];
                const bool gone = u.gone_() && u.endCell >= 0 && c.hour - u.endHour < 24;
                if (gone || (u.inField() && u.cell >= 0)) best.push_back({gone ? 1e6f - float(u.endHour) : losses.lately[i], int(i)});
            }
            std::sort(best.rbegin(), best.rend());
            int told = 0;
            for (size_t b = 0; b < best.size() && b < 30 && told < 2; ++b) {
                const Unit& u = c.units[size_t(best[b].second)];
                const int cell = u.gone_() ? u.endCell : u.cell;
                const double x = c.ground->mapX(cell), y = c.ground->mapY(cell);
                deploy::Rear r(chart, c.ground);
                r.hear(deploy::behind(deploy::glimpse(c, losses, x, y), layout, 20e3), c.hour * 60), r.to(c.hour * 60), r.place(x, y, 20e3);
                std::map<int, int> each;
                for (auto& p : r.parties()) if (p.here && p.stream->kind == kind) ++each[p.stream->unit];
                for (auto& p : r.parties()) if (p.here && p.moving && p.stream->kind == kind && p.folk != deploy::Guards) {
                    double lon, lat;
                    map::unproject(p.at.x, p.at.y, lon, lat);
                    printf("%d September %02d:00  --no-battle --advance %d --shot FILE:%.4f:%.4f:150  %d groups on the way, %s\n", c.since() / 24 + 1, c.since() % 24, c.since() * 60 - 285, lon, lat, each[p.stream->unit],
                           p.stream->unit < 0 ? "" : c.units[size_t(p.stream->unit)].name.c_str()), ++told;
                    break;
                }
            }
        }
        return 0;
    }

    double worst = 0, asked = 0, thought = 0, stepped = 0;
    int total[5] = {}, wrong = 0, late = 0, pairs = 0, through = 0;
    for (auto& l : looks) {
        while (c.since() < (l.day - 1) * 24 + l.hour) c.step(), losses.hear(c);
        double x, y;
        map::project(l.lon, l.lat, x, y);
        deploy::Rear r(chart, c.ground);
        std::map<uint64_t, deploy::Point> was;
        int streams[5] = {}, parties[5] = {}, men = 0, down = 0, most = 0;
        if (argc > 2) for (auto& u : c.units) if (!u.gone_() && u.cell >= 0 && std::hypot(c.ground->mapX(u.cell) - x, c.ground->mapY(u.cell) - y) < 40e3)
            printf("       [%d] %s (%s), %.0f km off: railhead %d km, supply %d, shells %d, fuel %d, lost %.1f an hour, cut off %d h\n", u.been.empty() ? -1 : int(u.been.back().kind), u.name.c_str(), c.nations[u.nation].name.c_str(), std::hypot(c.ground->mapX(u.cell) - x, c.ground->mapY(u.cell) - y) / 1000, c.haul[size_t(u.cell)], u.supply, u.ammo, u.fuel, double(losses.lately[size_t(&u - c.units.data())]), u.cut);
        for (int h = 0; h < 3; ++h) {
            auto t0 = Clock::now();
            const auto news = deploy::glimpse(c, losses, x, y);
            asked = std::max(asked, since(t0)), t0 = Clock::now();
            auto s = deploy::behind(news, layout, 14e3);
            thought = std::max(thought, since(t0));
            for (auto& q : s) {
                if (!h) ++streams[q.kind];
                if (!h && argc > 2 && q.kind != deploy::Stream::Refugees) printf("       %s for %s: %zu squares, one every %.0f minutes\n", deploy::folk[q.folk].name, q.unit < 0 ? "" : c.units[size_t(q.unit)].name.c_str(), q.cells.size(), q.every);
                if (q.kind == deploy::Stream::Supply) wrong += c.haul[size_t(q.cells[0])] != 0;
                if (q.kind == deploy::Stream::Refugees && c.owner[size_t(q.cells[0])] == q.nation) late += c.hostileNear(q.cells.back(), q.nation) > 0;       // into the enemy's arms
            }
            r.hear(std::move(s), c.hour * 60);
            for (int m = c.hour * 60; m < c.hour * 60 + 60; ++m) {
                t0 = Clock::now();
                r.to(m), r.place(x, y, 12e3);
                stepped = std::max(stepped, since(t0));
                std::map<uint64_t, deploy::Point> now;
                int here = 0;
                for (auto& p : r.parties()) if (p.here) {
                    now[p.id] = p.at, ++here, down += p.down;
                    if (auto it = was.find(p.id); it != was.end()) if (const double d = std::hypot(p.at.x - it->second.x, p.at.y - it->second.y) / p.stream->pace; d > worst) worst = d;
                    if (m == c.hour * 60 && !h) {
                        ++parties[p.stream->kind], ++total[p.stream->kind];
                        men += deploy::folk[p.folk].men;
                    }
                }
                // Nobody walks through somebody of the same kind.
                if (m % 20 == 0) for (auto& p : r.parties()) if (p.here && p.moving) for (auto& q : r.parties()) if (&p < &q && q.here && q.moving && p.stream->kind == q.stream->kind && p.back == q.back && p.folk != deploy::Guards && q.folk != deploy::Guards) {
                    ++pairs, through += std::hypot(p.at.x - q.at.x, p.at.y - q.at.y) < p.stream->length / 3;
                }
                most = std::max(most, here), was = std::move(now);
            }
            c.step(), losses.hear(c);
        }
        printf("  %s, %d September, %02d:00, within 12 km: %d people;", l.name, l.day, l.hour, men);
        for (int k = 0; k < 5; ++k) printf(" %d %s of %d streams;", parties[k], names[k], streams[k]);
        printf(" at most %d groups; %d group-minutes under aircraft\n", most, down);
    }
    // On the fields: nobody on top of another, nobody in a house, and everything that flies does so smoothly and comes home.
    {
        int planes = 0, close = 0, walls = 0, barred = 0, fields = 0, cut = 0, flown = 0, night = 0, low = 0, over = 0;
        double jump = 0, turn = 0, high = 0;
        std::map<int, int> at;
        for (auto& w : c.wings) if (w.planes > 0 && w.sortie != Sortie::Rest) ++at[w.cell];
        int look = 0;
        for (auto [cell, n] : at) if (++look <= 40) {
            const auto q = deploy::camps(chart, deploy::glimpse(c, losses, c.ground->mapX(cell), c.ground->mapY(cell)), layout, {}, world.bases, 3000);
            if (!q.planes.empty()) {                            // the strip they roll over: about as long as it is from where they start to the other edge
                const auto& p = q.planes[0];
                int bars = 0;
                for (double d = 0; d < 500; d += 20) bars += chart.barred(p.start.x + p.ahead.x * d, p.start.y + p.ahead.y * d);
                ++fields, cut += bars > 0;
                double lon, lat;
                if (bars) map::unproject(p.start.x, p.start.y, lon, lat), printf("       a railway or a stream across the field at %.4f:%.4f\n", lon, lat);
            }
            for (size_t i = 0; i < q.planes.size(); ++i) {
                const auto& p = q.planes[i];
                ++planes, barred += chart.barred(p.stand.x, p.stand.y);
                for (size_t k = i + 1; k < q.planes.size(); ++k) close += std::hypot(q.planes[k].stand.x - p.stand.x, q.planes[k].stand.y - p.stand.y) < (deploy::span(q.planes[k].name) + deploy::span(p.name)) / 2 + 2;
                walls += chart.cover(p.stand.x, p.stand.y) == sim::Buildings || chart.cover(p.stand.x, p.stand.y) == sim::Water;
                deploy::Flown f, was;
                const double dawn = double(c.hour / 24) * 86400;
                night += !deploy::where(p, dawn + 2 * 3600, f) || f.z > 0;
                if (p.flights.empty() || i % 5) continue;
                ++flown;
                bool had = false;
                for (double t = dawn + 5 * 3600; t < dawn + 21 * 3600; t += 1) {
                    const bool here = deploy::where(p, t, f);
                    if (here && had) jump = std::max(jump, std::hypot(f.at.x - was.at.x, f.at.y - was.at.y)), turn = std::max(turn, std::fabs(double(std::remainder(f.yaw - was.yaw, 6.2831853f)))), high = std::max(high, std::fabs(double(f.z - was.z)));
                    // Below thirty metres over a house?
                    if (here && had && f.pitch != 0 && f.z < 30) ++low, over += chart.cover(f.at.x, f.at.y) == sim::Buildings;
                    had = here, was = f;
                }
            }
        }
        printf("  %d aircraft on their fields, %d of them watched for a day\n", planes, flown);
        check(planes > 100, "aircraft are there", planes);
        check(!close, "with a wing in the next one", close);
        check(barred * 100 <= planes, "on rails or in a stream", barred);
        check(cut * 10 <= fields, "fields with a railway or a stream across the strip, of " + std::to_string(fields), cut);
        check(walls * 50 <= planes, "in houses or water", walls);
        check(over * 100 <= low, "seconds low over houses", over);
        check(!night, "in the air at two in the morning", night);
        check(jump < 75 && high < 9, "metres an aircraft makes in a second at most", jump);
        check(turn < 1.2, "radians it turns in a second at most", turn);
    }
    check(!wrong, "columns that set out where no railway is", wrong);
    check(!late, "refugees who go to the enemy", late);
    check(worst < 6, "longest way in a minute, in times of a group's pace", worst);
    check(through * 100 <= pairs, "of all pairs, those in one another's place", through);
    check(argc > 1 || (total[0] && total[2] && total[4]), "there are columns, wounded and refugees", total[0] + total[2] + total[4]);
    printf("  dearest: %.2f ms to ask the war, in the frame; %.1f ms to see who goes where and %.0f ms for a minute, in a thread\n", asked, thought, stepped);
    printf("%d failures\n", faults);
    return faults > 0;
}
