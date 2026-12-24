// The rules for raids on towns against what is known: Germany in 1940, London, Coventry, Rotterdam, Wilhelmshaven, the Butt report. Seconds, no map. Sources: bombs.hpp.
#include "bombs.hpp"
#include "calendar.hpp"
#include <cstdio>
using namespace campaign;

static int failed = 0;
static void check(double is, double low, double high, const char* what, double history) { const bool ok = is >= low && is <= high; printf("%s %-92s %8.0f   (history %.0f)\n", ok ? "ok   " : "OFF  ", what, is, history), failed += !ok; }

int main() {
    auto day = [](int y, int m, int d) { return double(calendar::dayOf(y, m, d)); };
    // Germany, 15 May to 31 December 1940: what Bomber Command flew against, and how far it is from Lincolnshire and Norfolk. A third of the tonnes on the Ruhr.
    struct Town { const char* name; double people, round, km, part; bool haze; };
    const Town towns[] = {{"Essen", 660, 5000, 480, 0.12, true}, {"Gelsenkirchen", 317, 5000, 490, 0.10, true}, {"Duisburg", 434, 5000, 465, 0.08, true}, {"Hamm", 59, 700, 530, 0.12, false}, {"Köln", 768, 1300, 500, 0.12, false}, {"Hamburg", 1700, 2000, 690, 0.12, false},
        {"Bremen", 424, 560, 590, 0.10, false}, {"Berlin", 4300, 4600, 920, 0.10, false}, {"Mannheim", 280, 700, 700, 0.08, false}, {"Osnabrück", 107, 160, 540, 0.06, false}};
    double dead = 0, before = 0, near[2] = {}, all[2] = {};      // [over the Ruhr]: within five miles, and all
    const double from = day(1940, 5, 15), days = 231, tons = 7022 * 1.016;
    for (int d = 0; d < int(days); ++d) for (auto& t : towns) {
        bombs::Raid r{tons / days * t.part, t.km, true, false, t.haze, true, bombs::moon(from + d + 0.9), t.people, t.round, before, from + d - day(1939, 9, 3)};
        dead += bombs::killed(r), before += r.tons, near[t.haze] += r.tons * bombs::within(r, 8), all[t.haze] += r.tons;
    }
    check(dead, 475, 1900, "Germany in 1940: people killed by 7,022 tons", 950);
    check(100 * near[1] / all[1], 5, 18, "of 100 bombs for the Ruhr so many fell within five miles", 10);
    check(100 * near[0] / all[0], 13, 40, "and elsewhere", 33);
    // London, from the middle of September 1940 to May 1941: 150 to 250 km from France, with beams.
    dead = 0, before = 2000;
    for (int d = 0; d < 246; ++d) { bombs::Raid r{18291 * 1.016 / 246, 230, true, true, false, true, bombs::moon(day(1940, 9, 7) + d + 0.9), 8600, 8800, before, day(1940, 9, 7) + d - day(1939, 9, 3)}; dead += bombs::killed(r), before += r.tons; }
    check(dead, 14000, 28000, "London in its eight months: people killed by 18,291 tons", 20083);
    { bombs::Raid r{503 * 1.016, 480, true, true, false, true, bombs::moon(day(1940, 11, 14) + 0.9), 240, 1300, 20000, 438}; check(bombs::killed(r), 280, 1100, "Coventry, 14 November 1940: 503 tons, beams, full moon", 568); }
    { bombs::Raid r{97, 380, false, false, false, false, 0, 600, 750, 0, 5}; check(bombs::killed(r), 450, 1000, "Rotterdam, 14 May 1940: 97 tonnes on the middle of the town, by day", 711); }
    check(22 * bombs::lost(false, 560, 45, 0, 22), 7, 13, "Wilhelmshaven, 18 December 1939: of 22 without fighters, by day", 12);
    check(123 * bombs::lost(false, 650, 90, 34, 123), 12, 25, "the north of England, 15 August 1940: of 123 bombers with 34 fighters, by day", 16);
    check(1000 * bombs::lost(true, 600, 0, 0, 1000), 30, 55, "of 1,000 sorties by night to Germany: enemy and accidents together", 39);
    printf("%s\n", failed ? "OFF" : "all well");
    return failed != 0;
}
