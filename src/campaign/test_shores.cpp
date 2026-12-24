// The rules of landings against what is known: moon and tide in June 1944, Omaha, Utah, Dieppe, Sicily, Narvik, Dunkirk, Crete, Cherbourg; and the sum by which staffs weigh a shore, with numbers of
// 1940 to 1944 and no names. A second, no map. Sources: shores.hpp.
#include "calendar.hpp"
#include "command/command.hpp"
#include "shores.hpp"
#include <cstdio>
#include <string>
using namespace campaign;

static int failed = 0;
static void check(double is, double low, double high, const char* what, const char* history) { const bool ok = is >= low && is <= high; printf("%s %-98s %9.1f   (%s)\n", ok ? "ok   " : "OFF  ", what, is, history), failed += !ok; }

struct End { double hours = 0, fallen = 0, lost = 0, ashore = 0; bool won = false; };
// So many men with strength `power` when whole land at `rate` an hour against so many.
static End landing(double men, double power, double rate, double theirs, double strength, double shield, double ready, shores::Kind k, double guns, double heavy, double sky, bool surprise = false) {
    End e;
    double heart = 950, his = 900, ashore = 0;
    for (; e.hours < 48 && heart > 400 && his > 400; ++e.hours) {
        ashore = std::min(men, ashore + rate);
        shores::Fight f;
        f.ashore = power * (ashore - e.fallen) / men * (0.25 + 0.75 * heart / 1000), f.guns = guns, f.heavy = heavy, f.sky = sky, f.stands = strength * (theirs - e.lost) / theirs * (0.25 + 0.75 * his / 1000), f.shield = shield, f.ready = ready, f.hours = e.hours, f.shore = k, f.surprise = surprise;
        const auto r = shores::round(f);
        e.fallen += r.fallen, e.lost += r.lost, heart -= r.shaken, his -= r.shakes;
    }
    e.won = his <= 400, e.ashore = ashore;
    return e;
}

int main() {
    auto day = [](int y, int m, int d) { return double(calendar::dayOf(y, m, d)); };
    // Moon and tide.
    const double d6 = day(1944, 6, 6) + 0.25;
    const int year = calendar::dayOfYear(calendar::dayOf(1944, 6, 6));
    const shores::Tide bay{-0.9, 49.4, 6.5, 9.4};
    check(100 * shores::lit(d6), 97, 100, "6 June 1944: the moon is lit, per cent", "full that evening");
    check(shores::light(49.4, year), 2.8, 3.9, "first light, hours by the sun", "about 05:15 on the clocks, two hours before");
    check(shores::hour(bay, d6, 49.4, year, false).at, 3.8, 5.6, "the first men ashore, by the sun", "04:30, and 06:30 on the clocks");
    int good = 0, from = 0;
    for (int d = 0; d < 30; ++d) if (const auto h = shores::hour(bay, d6 - 5 + d, 49.4, year - 5 + d, false); h.fits >= 0.8) good += 1, from = from ? from : 1 + d;
    check(good, 3, 11, "days of June that suit, of thirty", "5 to 7 June, and again two weeks later");
    check(from, 1, 6, "the first of them, June", "5 June");

    // The fight. Strength as Campaign::power(): a full infantry division of 1939 has 28, one of 1944 with its tanks 45.
    { const End e = landing(34000, 75, 2000, 7800, 15, 1.2 * 2.6, 0.9, shores::Hills, 150, 60, 15); check(e.won, 1, 1, "two divisions against four battalions in works below bluffs: ashore", "Omaha"), check(e.fallen, 1200, 4500, "their dead, wounded and missing", "2,400"), check(e.hours, 5, 20, "hours", "the crest by noon, the day until it was safe"); }
    { const End e = landing(21000, 50, 2000, 2000, 3.5, 1.2 * 2.0, 0.7, shores::Open, 100, 40, 25); check(e.won, 1, 1, "one division against two battalions on a flat beach: ashore", "Utah"), check(e.fallen, 50, 700, "their dead, wounded and missing", "200"); }
    { const End e = landing(6100, 9, 1500, 3000, 6.5, 1.2 * 2.8, 0.95, shores::Cliff, 8, 0, 0); check(!e.won, 1, 1, "six thousand men against a regiment behind cliffs, without great guns: thrown back", "Dieppe"), check(e.hours, 5, 16, "hours", "9"), check(e.fallen, 500, 2500, "dead and wounded, without those who are taken on the beach", "some 1,500, and 1,950 taken"); }
    { const End e = landing(20000, 45, 1800, 4000, 3, 1.2 * 1.4, 0.3, shores::Open, 60, 20, 20); check(e.won, 1, 1, "a division against a coastal regiment that has no heart in it: ashore", "Sicily"), check(e.hours, 1, 9, "hours", "a morning"); }
    { const End e = landing(2000, 5, 1000, 450, 1.0, 1.3, 0.1, shores::Harbour, 25, 0, 0, true); check(e.won, 1, 1, "two thousand men out of destroyers against a garrison asleep", "Narvik"), check(e.hours, 1, 5, "hours", "2"); }

    // Coming away.
    double men = 0;
    for (int h = 0; h < 9 * 24; ++h) men += shores::away(4, 3, 40, h % 24 >= 4 && h % 24 < 20, h / 24 >= 3 && h / 24 != 4 && h / 24 != 5, false);
    check(men / 1000, 200, 420, "nine days from a harbour and 24 km of beach, 40 ships at a time: thousands of men", "Dunkirk 338");
    men = 0;
    for (int h = 0; h < 4 * 7; ++h) men += shores::away(0, 1, 9, false, true, false) + (h < 4 ? shores::away(3, 0, 8, false, true, false) : 0);
    check(men, 4000, 24000, "four short nights from one beach, and one from a harbour", "Crete 16,500");

    // Bread and shells.
    check(shores::overBeach(shores::Open, 15000, false), 1500, 3000, "tonnes a day over eight kilometres of beach with 15,000 men's craft", "an army's beach did three times that, with its engineers");
    check(shores::overQuay(5, 1, true), 200, 900, "a great harbour, wrecked, on the day after: tonnes", "Cherbourg 270"), check(shores::overQuay(5, 48, true), 5000, 9000, "and seven weeks later", "8,500");

    // The sum: what a staff knew, or believed, on that day. Strength in tenths of divisions.
    struct Case { const char* what; command::Coast c; bool yes; };
    auto coast = [](int aim, int ours, int theirs, int later, int theirLater, int ships, int craft, int sea, int sky, int fed, int air, int hours, bool surprise) { command::Coast c; c.aim = int16_t(aim), c.ours = ours, c.theirs = theirs, c.oursLater = later, c.theirsLater = theirLater, c.ships = int16_t(ships), c.craft = int16_t(craft), c.sea = int16_t(sea), c.sky = int16_t(sky), c.fed = int16_t(fed), c.air = int16_t(air), c.hours = int16_t(hours), c.surprise = surprise; return c; };
    const Case all[] = {
        {"harbours of a neutral that is not under arms, across a sea his fleet does not rule, his bombers near", coast(350, 25, 10, 70, 45, 100, 100, -230, 300, 80, 15, 50, true), true},
        {"the same without aircraft near, and expected", coast(350, 25, 30, 70, 90, 100, 100, -230, -100, 60, 0, 50, false), false},
        {"an island behind 60 km of water, that ends the war: fleet and fighters unbeaten", coast(500, 60, 120, 200, 260, 90, 100, -260, -30, 40, 10, 14, false), false},
        {"the same with its fighters beaten", coast(500, 60, 120, 200, 260, 90, 100, -260, 250, 40, 10, 14, false), false},
        {"and with its fleet gone as well", coast(500, 60, 80, 220, 220, 90, 100, 250, 250, 75, 10, 14, false), true},
        {"an island taken from the air, its garrison thought to be weak, his ships at sea around it", coast(350, 22, 12, 32, 14, 60, 30, -300, 450, 50, 80, 16, true), true},
        {"a large island before his mainland, 1943: ships, craft and sky in plenty", coast(400, 80, 45, 130, 100, 100, 90, 300, 200, 90, 8, 40, false), true},
        {"the coast of an occupied country, 1944, works and reserves behind it", coast(500, 120, 125, 350, 380, 100, 80, 400, 500, 95, 15, 14, false), true},
        {"the same coast two years earlier: craft for a division and a half, no harbour to be had", coast(500, 25, 80, 90, 300, 90, 30, 250, 0, 25, 5, 14, false), false},
        {"an empty island in the ocean, out of reach of any fighter of his, their fleet between", coast(150, 10, 5, 15, 40, 80, 60, -400, -300, 5, 0, 110, true), false},
    };
    for (auto& k : all) { const command::Landing l = command::shore(k.c); printf("%s %-104s %4d = worth %d chance %d ships %d sea %d sky %d food %d surprise %d\n", l.goes() == k.yes ? "ok   " : "OFF  ", k.what, l.all() / 10, k.c.aim / 10, l.chance / 10, l.ships / 10, l.sea / 10, l.sky / 10, l.food / 10, l.surprise / 10), failed += l.goes() != k.yes; }
    printf("%s\n", failed ? "OFF" : "all well");
    return failed != 0;
}
