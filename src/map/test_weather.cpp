// The weather against what is known of those years, and against itself. Needs europe.sky: WW2_DATA or ~/ww2-data.
#include "weather.hpp"
#include "calendar.hpp"
#include "world.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
using namespace map;
int failures = 0;
void check(bool ok, const char* what, double got) { printf("%s  %-70s %.2f\n", ok ? "ok  " : "FAIL", what, got), failures += !ok; }
constexpr int kWar = calendar::dayOf(1939, 9, 1);              // days below are counted from here
int main() {
    const char *d = getenv("WW2_DATA"), *h = getenv("HOME");
    const std::string file = std::string(d ? d : std::string(h ? h : ".") + "/ww2-data") + "/europe.sky";
    if (!std::filesystem::exists(file)) return puts("no europe.sky: nothing tested"), 0;
    Weather w;
    std::string error;
    if (!w.open(file, error)) return puts(error.c_str()), 1;
    auto mean = [&](double lon, double lat, int from, int days, auto f) { double x, y, s = 0; project(lon, lat, x, y); for (int k = 0; k < days * 4; ++k) s += f(w.at((kWar + from + k / 4.0) * 24 + 1, x, y)); return s / (days * 4); };
    // As it was. Days since 1 September 1939.
    w.start(1, 1 << 30, kWar);
    auto mud = [](const Sky& s) { return double(s.mud); };
    check(mean(18.9, 51, 0, 14, [](const Sky& s) { return s.rain * 24; }) < 2.0, "Poland, first half of September 1939: dry, mm a day", mean(18.9, 51, 0, 14, [](const Sky& s) { return s.rain * 24; }));
    check(mean(18.9, 51, 0, 14, mud) < 0.2, "    and the ground firm", mean(18.9, 51, 0, 14, mud));
    check(mean(18.9, 51, 0, 14, [](const Sky& s) { return s.celsius; }) > 14, "    and warm, C", mean(18.9, 51, 0, 14, [](const Sky& s) { return s.celsius; }));
    check(mean(21, 52, 122, 31, [](const Sky& s) { return s.celsius; }) < -7, "Warsaw, January 1940: one of the coldest, C", mean(21, 52, 122, 31, [](const Sky& s) { return s.celsius; }));
    check(mean(21, 52, 135, 20, [](const Sky& s) { return s.ice; }) > 25, "    with ice that carries lorries, cm", mean(21, 52, 135, 20, [](const Sky& s) { return s.ice; }));
    check(mean(5, 50, 252, 20, mud) < 0.35, "The west, 10 to 30 May 1940: firm ground", mean(5, 50, 252, 20, mud));
    check(mean(34, 55, 771, 21, mud) > 0.45, "Before Moscow, 11 to 31 October 1941: mud", mean(34, 55, 771, 21, mud));
    check(mean(37, 55.7, 822, 20, [](const Sky& s) { return s.celsius; }) < -9, "Moscow, December 1941: hard frost, C", mean(37, 55.7, 822, 20, [](const Sky& s) { return s.celsius; }));
    check(mean(37, 55.7, 822, 20, [](const Sky& s) { return s.snow; }) > 8, "    and snow, cm", mean(37, 55.7, 822, 20, [](const Sky& s) { return s.snow; }));
    {   // Rain falls in bands: the mean stays, but it pours somewhere.
        double x, y, sum = 0, flat = 0, most = 0, some = 0, any = 0; int n = 0;
        project(21, 51, x, y);
        for (int day = 0; day < 60; ++day) for (int h = 0; h < 24; h += 3) for (int i = -2; i <= 2; ++i) for (int j = -2; j <= 2; ++j) {
            const Sky a = w.at((kWar + day) * 24 + h, x + i * 37000, y + j * 41000), b = w.broad((kWar + day) * 24 + h, x + i * 37000, y + j * 41000);
            sum += a.rain, flat += b.rain, most = std::max(most, double(a.rain)), any += b.rain > 0, some += a.rain > 0, ++n;
        }
        check(std::fabs(sum / flat - 1) < 0.15, "rain in bands brings as much as the table says, times", sum / flat);
        check(most > 2.5, "    the worst downpour of autumn 1939 in Poland, mm an hour", most);
        check(some < 0.6 * any, "    share of wet hours that are wet at one place", some / any);
    }
    // Light: sunrise near Mokra on 1 September 1939 was about 04:53 by German time, sunset about 18:31.
    auto rise = [&](double lon, double lat, double from, double step) { float a, t; for (double hour = from;; hour += step) { Weather::sunAt(kWar * 24 + hour, lon, lat, a, t); if (a > -0.0145f) return hour; } };
    check(std::fabs(rise(18.9, 51, 0, 1 / 60.0) - 4.88) < 0.12, "sunrise at Mokra, 1 September, hours", rise(18.9, 51, 0, 1 / 60.0));
    check(std::fabs(rise(18.9, 51, 23, -1 / 60.0) - 18.52) < 0.12, "sunset at Mokra, 1 September, hours", rise(18.9, 51, 23, -1 / 60.0));
    float a, t;
    Weather::sunAt(kWar * 24 + 11.75, 18.9, 51, a, t);
    check(std::fabs(std::fabs(t) - 3.1416) < 0.08, "the sun stands in the south at noon, radians", t);
    // Seeds: the first two weeks are the same, later ones are not; the same seed twice is the same.
    auto differ = [&](uint32_t s1, uint32_t s2, int from, int days) { double x, y, sum = 0; project(20, 52, x, y); std::vector<float> one; w.start(s1, 14, kWar); for (int k = 0; k < days; ++k) one.push_back(w.at((kWar + from + k) * 24 + 12, x, y).celsius); w.start(s2, 14, kWar); for (int k = days; k--;) sum += std::fabs(w.at((kWar + from + k) * 24 + 12, x, y).celsius - one[size_t(k)]); return sum / days; };
    check(differ(1, 2, 0, 13) == 0, "two seeds, first two weeks: the same", differ(1, 2, 0, 13));
    check(differ(1, 2, 20, 60) > 1, "two seeds, later: different, C", differ(1, 2, 20, 60));
    check(differ(7, 7, 20, 200) == 0, "one seed twice, asked in another order: the same", differ(7, 7, 20, 200));
    w.start(3, 14, kWar);
    check(mean(21, 52, 122, 31, [](const Sky& s) { return s.celsius; }) < 3, "a drawn January is still winter, C", mean(21, 52, 122, 31, [](const Sky& s) { return s.celsius; }));
    // A war that begins before the table does: seasons, not a wall of one day; and another seed another year.
    {
        w.start(3, 14, 0);
        const double january = mean(21, 52, -kWar, 31, [](const Sky& s) { return s.celsius; }), july = mean(21, 52, 182 - kWar, 31, [](const Sky& s) { return s.celsius; });
        check(january < 4 && january > -20, "Warsaw, January 1936, drawn from other years: winter, C", january);
        check(july > 14 && july < 26, "    and July: summer, C", july);
        check(w.at(12, 0, 0).celsius == w.at(12, 0, 0).celsius, "    the first day of the calendar can be asked for", w.at(12, 0, 0).celsius);
        w.start(3, 14, kWar);
    }
    // Forecasts
    double x, y;
    int right[4] = {}, n = 0;
    for (int day = kWar; day < kWar + 300; ++day) for (double lon : {0.0, 12.0, 24.0, 36.0}) { project(lon, 51, x, y); ++n; for (int k = 1; k <= 3; ++k) right[k] += w.forecast(day * 24 + 6, day * 24 + 6 + k * 24, x, y).celsius == w.at(day * 24 + 6 + k * 24, x, y).celsius; }
    check(std::fabs(right[1] / double(n) - 0.8) < 0.05, "forecasts right for the next day, share", right[1] / double(n));
    check(right[3] < right[1], "    and for the third, share", right[3] / double(n));
    Sky dry, wet;
    wet.mud = 1;
    check(Weather::going(dry, Surface::Dirt, Mover::Wheels) == 100 && Weather::going(wet, Surface::Dirt, Mover::Wheels) < 15 && Weather::going(wet, Surface::Dirt, Mover::Horse) > 40, "lorries stick in the mud, horses get through, per cent", Weather::going(wet, Surface::Dirt, Mover::Horse));
    printf("%d failures\n", failures);
    return failures != 0;
}
