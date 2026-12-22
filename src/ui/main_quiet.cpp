// quiet --country "France" --start 1936-01-01 --from DAY --days N [--seed S] [--companies]: how fast a war goes by when nobody looks on, month by month, and
// what would stop a player who lets it run on (quiet.hpp). Nobody answers: his government does as it means to.
#include "campaign/war.hpp"
#include "campaign/fights.hpp"
#include "map/world.hpp"
#include "quiet.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
using namespace campaign;

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", country, start, error;
    int from = 0, days = 30;
    uint64_t seed = 0;
    bool companies = false, all = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        auto value = [&] { return i + 1 < argc ? argv[++i] : ""; };
        if (a == "--country") country = value();
        else if (a == "--start") start = value();
        else if (a == "--from") from = std::atoi(value());
        else if (a == "--days") days = std::atoi(value());
        else if (a == "--seed") seed = std::strtoull(value(), nullptr, 10);
        else if (a == "--companies") companies = true;
        else if (a == "--all") all = true;
        else return fprintf(stderr, "quiet [--country NAME] [--start ID] [--from DAY] [--days N] [--seed S] [--companies] [--all]\n"), 2;
    }
    setvbuf(stdout, nullptr, _IOLBF, 0);
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto base = readGround(world, error);
    auto w = base ? battlefield::begin(world, findFiles("."), *base, {start, country, seed, companies}, nullptr, error) : nullptr;
    if (!w) return fprintf(stderr, "%s\n", error.c_str()), 1;
    Campaign& c = *w->campaign;
    const uint8_t me = c.player;
    printf("%s from %s\n", c.nations[me].name.c_str(), calendar::words(c.hour / 24).c_str());
    static const char* const kinds[] = {"", "war", "attacked", "division lost", "town lost", "a staff asks", "order arrived", "order carried out", "division ready", "a country gives up", "raid"};
    ui::Quiet q;
    q.begin(c, me);
    using Clock = std::chrono::steady_clock;
    double month = 0, worst = 0;
    int stops = 0, last = 0, longest = 0, quiet = 0, n = 0;
    std::map<int, int> by;
    for (int h = 0; h < (from + days) * 24; ++h) {
        const auto t = Clock::now();
        c.step();
        if (w->fights) w->fights->until(c.hour * 60, 4), w->fights->hour(c);
        const double ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count();
        const auto t2 = Clock::now();
        const auto why = q.hour(c);
        static double own = 0;
        own += std::chrono::duration<double, std::milli>(Clock::now() - t2).count();
        if (h < from * 24) { last = h; continue; }
        month += ms, worst = std::max(worst, ms), ++n, quiet += !q.moving(c);
        if (all && std::getenv("WHO") && c.hour % 240 == 0) { int n = 0; for (int q : c.ground->landCells) n += c.nations[c.owner[size_t(q)]].name == std::getenv("WHO"); printf("     %d squares\n", n); }
        if (all && std::getenv("WHO") && c.hour % 240 == 0) for (auto& u : c.units) if (c.nations[u.nation].name == std::getenv("WHO") && !u.gone_()) printf("      %s: state %d men %d at %s cut %d\n", u.name.c_str(), int(u.state), u.men, c.place(u.cell).c_str(), u.cut);
        if (why) {
            if (all) printf("  %s %02d:00  [%s] %s\n", calendar::words(c.hour / 24).c_str(), c.hour % 24, kinds[why.kind], why.text.c_str());
            ++by[why.kind], ++stops, longest = std::max(longest, h - last), last = h;
        }
        if (n == 30 * 24 || h == (from + days) * 24 - 1) {
            printf("%-18s %6.1f ms a day, the worst hour %5.1f; watching %.2f ms a day; quiet %3d %%; %d stops, longest run %.1f days:", calendar::words(c.hour / 24).c_str(), month / n * 24, worst, own / n * 24, quiet * 100 / n, stops, longest / 24.0);
            for (auto& [k, m] : by) printf(" %s %d,", kinds[k], m);
            puts("");
            month = worst = own = 0, n = stops = longest = quiet = 0, by.clear();
        }
    }
}
