// Landings on an enemy's shore, and coming away from one: moon and tide, how fast men get over a beach or a quay, an hour of the fight for it, how a beachhead is fed. No state, no map: numbers in,
// numbers out, held against what is known by test_shores.cpp in a second. What uses them: landing.cpp. docs/landings.md.
//
// What they are held against (from memory of the usual histories where no page is named; to be checked):
// - Normandy, 6 June 1944: full moon that day; low water off Omaha about 05:25, the first men ashore at 06:30, high water about 10 (double summer time, two hours before the sun's). 133,000 men by sea in the
//   day over five beaches; some 2,400 dead, wounded and missing of 34,000 at Omaha, some 200 of 21,000 at Utah. The staffs could choose 5, 6 or 7 June, or two weeks later.
// - Dieppe, 19 August 1942: 6,100 men, of whom 3,600 were lost, in nine hours, against a regiment behind cliffs.
// - Sicily, 10 July 1943: seven divisions in one morning against coastal divisions that hardly fought; 160,000 men in three days.
// - Norway, 9 April 1940: some 8,800 men in the first wave, by warships straight into six harbours; Narvik was theirs within two hours.
// - Dunkirk, 26 May to 4 June 1940: 338,226 men, 239,000 of them from the harbour and 99,000 from the beaches; 2,500 guns and 64,000 lorries stayed. Crete, 28 May to 1 June 1941: some 16,500 in four
//   nights, 4,000 of them in one night from the harbour of Heraklion, the others from the beach at Sphakia.
// - Food and shells for a division in battle: 500 to 700 American short tons a day with all that stands behind it, about half of that for others. Over Omaha 9,000 to 10,000 tons a day at the end of June, with
//   an army of beach engineers; Cherbourg, taken on 27 June, wrecked, 270 tons a day at first, 8,500 in the middle of August. The harbour towed to Arromanches: 6,800 a day.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace campaign::shores {
constexpr double kPi = 3.14159265358979, kMonth = 29.530589, kHalfTide = 6.21;

// ---- Moon and tide ------------------------------------------------------------------------------------------------
inline double age(double day) { double a = std::fmod(day - 23381.76, kMonth); return a < 0 ? a + kMonth : a; }                // days since new moon, by the calendar of the game (new on 6 January 2000)
inline double lit(double day) { return (1 - std::cos(age(day) / kMonth * 2 * kPi)) / 2; }
struct Tide { double lon = 0, lat = 0, range = 0, high = 0; };  // data/navy/tides.tsv. range: metres at springs; high: the hour of high water, by the sun, on the days of full and new moon
// 1 at springs, 0 at neaps: springs come a day and a half after full and new moon.
inline double springs(double day) { return (1 + std::cos((age(day) - 1.5) / kMonth * 4 * kPi)) / 2; }
inline double range(const Tide& t, double day) { return t.range * (0.5 + 0.5 * springs(day)); }
// The first high water of that day: 50 minutes later from day to day.
inline double highWater(const Tide& t, double day) {
    const double a = std::fmod(age(day) + 0.25, kMonth / 2);
    return std::fmod(t.high + 0.81 * (a > kMonth / 2 - 3 ? a - kMonth / 2 : a) + 4 * kHalfTide, 2 * kHalfTide);
}
// First light and nightfall by the sun, and so the hours of night; 0 where it never gets dark.
inline double night(double lat, int dayOfYear) {
    const double tilt = -23.44 * std::cos((dayOfYear + 10) / 365.25 * 2 * kPi) * kPi / 180, phi = std::clamp(lat, -89.0, 89.0) * kPi / 180;
    const double c = (std::sin(-6 * kPi / 180) - std::sin(phi) * std::sin(tilt)) / (std::cos(phi) * std::cos(tilt));             // the sun six degrees down
    return c <= -1 ? 0 : c >= 1 ? 24 : 24 - 2 * std::acos(c) * 12 / kPi;
}
inline double light(double lat, int dayOfYear) { return std::max(1.0, night(lat, dayOfYear) / 2); }                            // first light, hours by the sun
// The hour for the first men, and how well that day suits: 0 not at all, 1 as one would wish it. Ashore soon after first light; where the tide is great on a rising one, an hour or two after low water, for then the
// obstacles are seen and the boats float off again. A moon for the crossing, for whoever drops from the air, and to find the way; none of it for whoever wants to come unseen.
struct Hour { double at = 6, fits = 1; bool tide = false; };
inline Hour hour(const Tide& t, double day, double lat, int dayOfYear, bool unseen) {
    const double first = light(lat, dayOfYear), up = range(t, day);
    Hour h;
    h.at = first + 0.5, h.fits = 0.7 + 0.3 * (unseen ? 1 - lit(day) : lit(day)), h.tide = up >= 2.5;
    if (!h.tide) return h;
    const double low = highWater(t, day) + kHalfTide;           // one of them, the others every 12.42 hours
    double best = 1e9;
    for (int k = -3; k <= 2; ++k) if (const double a = low + k * 2 * kHalfTide + 1.2; a >= first && a < best) best = a;
    h.at = best, h.fits *= std::clamp(1.15 - (best - first) / 6, 0.2, 1.0);          // later than an hour after first light the coast is awake
    return h;
}

// ---- Over the beach -----------------------------------------------------------------------------------------------
enum Kind : uint8_t { Open, Marsh, Hills, Cliff, Harbour, kKinds };
inline const char* words(Kind k) { static const char* w[] = {"an open beach", "marsh behind the beach", "hills down to the water", "cliffs", "a harbour"}; return w[k < kKinds ? k : 0]; }
inline double wide(Kind k) { static const double w[] = {1, 0.6, 0.6, 0.15, 1}; return w[k]; }         // how much gets over it, against an open beach
inline double bared(Kind k) { static const double w[] = {1, 1.15, 1.35, 2.2, 1.2}; return w[k]; }     // how many more are hit on the way up
constexpr double kTurn = 2.5;                                   // hours a landing craft is away from her ship and back [ours]
constexpr double kExits = 2000;                                 // men an hour over eight kilometres of open beach with craft enough: five of them took 133,000 men in the sixteen hours of 6 June 1944
constexpr double kBoats = 60;                                   // men an hour for each steamer with nothing but her own boats [ours]
constexpr double kQuay = 450;                                   // and at a good quay: src/navy/troops.cpp has the same
// Men an hour: craft: what the landing craft for this beach hold in one go; steamers: ships before it; port: how large the harbour is, 0: none, 5: a great one.
inline double rate(Kind k, double craft, int steamers, int port, bool gale) {
    if (k == Harbour) return std::max(kQuay * std::clamp(port, 1, 5), kBoats * steamers);
    return std::min(kExits, craft / kTurn + kBoats * steamers) * wide(k) * (gale ? 0.25 : 1);
}

// ---- An hour of the fight for it: combat.cpp for men who come out of the water -----------------------------------------
struct Fight {
    double ashore = 0;                                          // strength of those who are on land by now, without guns before the third hour: Campaign::power()
    double guns = 0, heavy = 0;                                 // of the ships, as field guns: Campaign::fromSea()
    double sky = 0;                                             // per cent that aircraft add
    double stands = 0, shield = 1.2, ready = 0.5, help = 0;     // of the defenders: strength, what ground, trenches and works multiply it by, how far they are dug in and in heart, and strength next door
    double hours = 0;                                           // since the first man was ashore
    Kind shore = Open;
    bool night = false, surprise = false;
};
struct Round { double r = 1, fallen = 0, lost = 0, shaken = 0, shakes = 0; };       // odds; men who fall of those who land, and of those who defend; what an hour takes of the heart of either
constexpr double kWet = 2.5, kDrier = 1.2;                      // how many more are hit in the first three hours, and while the beach is all they have [ours, by Omaha and Utah]
inline Round round(const Fight& f) {
    Round o;
    const double open = std::min(0.45, f.heavy * 0.004 + (f.heavy > 0 ? 0.1 : 0)), shield = 1 + (f.shield - 1) * (1 - open);          // great guns open works, up to nearly a half
    const double attack = std::max(0.05, (f.ashore * (f.hours < 3 ? 0.75 : 1) + f.guns * 0.11) * (1 + f.sky / 100)), defence = std::max(0.3, (f.stands + 0.1 * f.help) * shield * (f.surprise ? 0.35 : 1));
    const double tempo = f.night ? 0.6 : 1, wet = (f.hours < 3 ? kWet : kDrier) * bared(f.shore);
    o.r = std::clamp(attack / defence, 0.1, 12.0);
    const double fire = 1.6 * defence / shield;
    o.fallen = 1.5 * (0.4 + 1.6 * f.ready) * std::min(fire, std::max(0.05, f.ashore) * 6) * wet * tempo;
    o.lost = 3 * (1.25 - 0.75 * f.ready) * attack / shield * tempo;
    o.shaken = std::min(90.0, 11 / std::pow(o.r, 0.7) * (0.5 + 0.5 * wet) * tempo), o.shakes = std::min(f.surprise ? 250.0 : 90.0, 14 * std::pow(o.r, 0.8) * tempo * (f.surprise ? 4 : 1));
    return o;
}

// ---- Coming away ---------------------------------------------------------------------------------------------------
constexpr double kMole = 230, kStrand = 45, kWhalers = 16;      // men an hour from a quay for each size of the harbour; from eight kilometres of beach with no boats but the ships'; and more for each ship that has sent hers
inline double away(int port, int beaches, int ships, bool day, bool theirSky, bool gale) {
    const double quay = port > 0 ? kMole * std::clamp(port, 1, 5) : 0, sand = (beaches * kStrand + (beaches ? kWhalers * std::min(ships, 40) : 0)) * (gale ? 0.2 : 1);
    return (quay + sand) * (day && theirSky ? 0.35 : 1);
}

// ---- How a beachhead is fed ---------------------------------------------------------------------------------------------
constexpr double kNeeds = 450;                                  // tonnes a day for a division in battle, with what stands behind it
inline double overBeach(Kind k, double craft, bool gale) { return (500 + std::min(1800.0, craft * 0.12)) * wide(k) * (gale ? 0.15 : 1); }        // tonnes a day over eight kilometres
inline double overQuay(int port, int days, bool wrecked) { return 1500.0 * std::clamp(port, 1, 5) * (wrecked ? std::clamp(0.05 + 0.018 * days, 0.05, 1.0) : std::clamp(0.4 + 0.04 * days, 0.4, 1.0)); }       // days since it was taken
constexpr double kTowed = 6000;                                 // of a harbour that is brought along
}  // namespace campaign::shores
