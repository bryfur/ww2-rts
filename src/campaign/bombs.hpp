// What bombs on a town do, and what a raid costs those who fly it: five short rules, held against what is known of 1939 to 1941 by test_bombs.cpp. No state, no map: numbers in, numbers out.
//
// What they are held against (the figures as these pages give them):
// - Germany in 1940: 7,022 tons on Germany by 11,071 aircraft, 215 of them missing (lancaster-archive.com/bc_stats1.htm, after the Air Ministry's tables of 1964); 950 people killed (R. Overy, essay on the Blitz,
//   civilservant.org.uk/as/2-the_blitz.pdf: "It took 10 tonnes of bombs to kill one German but only 1.3 tonnes to kill a Briton").
// - The Butt report of August 1941: of the crews who said they had attacked one in three came within five miles of the target, over the Ruhr one in ten, on moonless nights one in fifteen (en.wikipedia.org/wiki/Butt_Report);
//   of all bombs of May 1940 to May 1941 49 in 100 fell in open country (the same).
// - London, 7 September 1940 to May 1941: 18,291 tons in major raids (en.wikipedia.org/wiki/The_Blitz); killed in the London region 13,596 in 1940 and 6,487 in 1941 (Titmuss, Problems of Social Policy, appendix 8, on ibiblio.org).
// - Coventry, 14 November 1940: 503 tons (Collier, The Defence of the United Kingdom, appendix XXX), 554 or 568 killed, by beams under a full moon.
// - Rotterdam, 14 May 1940: 1,150 bombs of 50 and 158 of 250 kilograms, 97 tonnes, by day on the middle of a town without shelters; 711 killed by the list of 2022, some 850 to 900 in older books (en.wikipedia.org/wiki/German_bombing_of_Rotterdam).
// - Wilhelmshaven, 18 December 1939, by day without fighters: 12 of 22 Wellingtons shot down (bombercommandmuseumarchives.ca).
// - The north of England, 15 August 1940, by day: 16 of 123 bombers and 7 of 34 heavy fighters lost (ne-diary.genuki.uk/Inc/ISeq_06.html) to five squadrons and more; how many of these came up is ours.
// - Accidents cost Bomber Command about as many aircraft at night in those years as the enemy did: from the usual histories, no page found; to be checked.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace campaign::bombs {
struct Raid {
    double tons = 0, km = 400;                                  // over the target; from the airfield to it
    bool night = false, beams = false, haze = false, works = true;             // beams: Knickebein, Gee; haze: over a country of furnaces and small towns, as the Ruhr; works: aimed at them, else at the middle of the town
    double moon = 0.5;                                          // how much of it is lit; nights are bright at 1
    double people = 300, round = 0;                             // thousands in the town; and in all towns within 40 km of it, itself included
    double before = 0, war = 0;                                 // tonnes that have fallen on that country's towns; days it has been at war
};
// How far from the target the bombs of a crew fall, kilometres. By map and stars the error grows with the way: 2 or 3 in 100 of it.
inline double stray(const Raid& r) { return !r.night ? 1.3 : std::max(1.0, r.km * 0.025 * (1.4 - 0.8 * r.moon) * (r.haze ? 1.45 : 1) * (r.beams ? 0.3 : 1)); }
inline double within(const Raid& r, double km) { const double e = km / stray(r); return 1 - std::exp(-e * e / 2); }          // the share that falls no farther off than that
inline double radius(double thousands) { return std::sqrt(thousands / (3.14159 * 4.5)); }        // of a town: some 4,500 people to a square kilometre
// The share that falls among houses: of the town, and, half as thick, of the others round it.
inline double houses(const Raid& r) {
    const double in = within(r, radius(r.people)), others = std::min(0.6, std::max(0.0, r.round - r.people) / (3.14159 * 1600 * 4.5));
    return in * (r.night || !r.works ? 1 : 0.6) + (1 - in) * (0.02 + 0.5 * others);
}
// People killed. Where shelters and sirens are, about one by each tonne among houses; six times as many where nobody has thought of it yet, and that ends with the first 300 tonnes or some weeks of war.
inline double killed(const Raid& r) { return r.tons * houses(r) * 1.1 * std::min(1.0, 0.3 + r.people / 150) * (1 + 5.3 * std::exp(-r.before / 300 - r.war / 20)); }
// Tonnes that come near enough to works to break something: by day four in ten, by night whoever comes within a mile.
inline double near(const Raid& r) { return r.tons * (r.night ? within(r, 1.6) : 0.4); }
// Of those who fly, the share that does not come back. By night the enemy takes two in a hundred on a long way, and wind, ice and one's own hills as many. By day it hangs on the fighters: against
// those near the target, less the escort; and five of them bring down one, so that many bombers together lose a smaller part. fighters: of the enemy that come up; escort: ours beside the bombers.
inline double lost(bool night, double km, double fighters, double escort, double planes) {
    if (night) return std::clamp(km / 480, 0.4, 1.8) * (0.019 + 0.019);
    return 0.02 + std::min(0.6 * fighters / (fighters + 1.5 * escort + 25), 0.2 * fighters / std::max(1.0, planes));
}
// The last raid of that country by day, no older than five days, from which more than a fifth did not come back: its groups are made up again before they fly another. No air force went on after such a
// day: the RAF gave up raids by day without fighters after 18 December 1939. `all`: campaign::Strike in order; the days and the fifth are ours.
template <class S> const S* bled(const std::vector<S>& all, int by, int hour) {
    for (size_t i = all.size(); i-- > 0 && hour - all[i].hour < 5 * 24;) if (const S& s = all[i]; s.by == by && !s.night && s.lost >= 4 && s.lost * 5 > s.planes) return &s;
    return nullptr;
}
// How much of the moon is lit on a day of the calendar (src/calendar.hpp): new on 6 January 2000, and every 29.53 days before and after.
inline double moon(double day) { constexpr double kNew = 23381.76; double p = std::fmod(day - kNew, 29.530589) / 29.530589; if (p < 0) p += 1; return (1 - std::cos(p * 6.2831853)) / 2; }
}  // namespace campaign::bombs
