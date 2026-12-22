// The one calendar of this program. Day 0 is 1 January 1936, for every start and every library; hour 0 is its midnight, month 0 its January. So no
// day that matters is negative, and -1 can go on meaning "never". Nothing but whole numbers: the same on every machine.
//
// When a war begins is not written here: it belongs to that war (campaign::Campaign::start, from data/starts.tsv), so that a copied war and a
// test with two starts can live side by side. Chance, and every rhythm that is not of the day itself, count from there.
#pragma once
#include <cstdio>
#include <string>

namespace calendar {

struct Date { int year, month, day; };

constexpr int serial(int y, int m, int d) {                     // days since some fixed day, by the Gregorian rules
    y -= m <= 2;
    const int era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy;
}
constexpr int kZero = serial(1936, 1, 1);
constexpr int dayOf(int year, int month, int day) { return serial(year, month, day) - kZero; }
constexpr int dayOf(Date d) { return dayOf(d.year, d.month, d.day); }
constexpr int daysIn(int y, int m) { return serial(m == 12 ? y + 1 : y, m == 12 ? 1 : m + 1, 1) - serial(y, m, 1); }
constexpr Date dateOf(int day) {
    int z = day + kZero;                                        // the inverse of serial()
    const int era = (z >= 0 ? z : z - 146096) / 146097, doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153, m = mp + (mp < 10 ? 3 : -9);
    return {yoe + era * 400 + (m <= 2), m, doy - (153 * mp + 2) / 5 + 1};
}
constexpr int monthOf(int day) { const Date d = dateOf(day); return (d.year - 1936) * 12 + d.month - 1; }        // months since January 1936
constexpr Date dateOfMonth(int m) { const int y = m >= 0 ? m / 12 : -((11 - m) / 12); return {1936 + y, m - y * 12 + 1, 1}; }        // its first day
constexpr int dayOfYear(int day) { const Date d = dateOf(day); return serial(d.year, d.month, d.day) - serial(d.year, 1, 1); }        // 0 is 1 January

inline const char* monthName(int month) {                       // 1 to 12
    static const char* const names[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    return names[(month + 11) % 12];
}
inline std::string words(int day) { const Date d = dateOf(day); return std::to_string(d.day) + " " + monthName(d.month) + " " + std::to_string(d.year); }        // "1 September 1939"
inline bool read(const char* text, int& day) {                  // "1939-09-01"
    int y, m, d;
    if (std::sscanf(text, "%d-%d-%d", &y, &m, &d) != 3 || m < 1 || m > 12 || d < 1 || d > daysIn(y, m)) return false;
    day = dayOf(y, m, d);
    return true;
}

static_assert(dayOf(1939, 9, 1) == 1339 && dateOf(1339).year == 1939 && dateOf(1339).month == 9 && dateOf(1339).day == 1 && monthOf(1339) == 44 && dateOfMonth(44).month == 9);
static_assert(dayOf(1936, 1, 1) == 0 && dateOf(-1).year == 1935 && dateOf(-1).month == 12 && monthOf(-1) == -1 && dateOfMonth(-1).month == 12 && dateOf(dayOf(1940, 2, 29)).day == 29);

}  // namespace calendar
