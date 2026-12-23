// What an army remembers of blows that gained nothing. A staff that holds a front strikes at whoever has gone too far on its land, again and again for as long as the
// odds look good to it; what the last blow cost it did not know. Now it does: each man lost in a counter-attack makes the next one ask for better odds, and it is forgotten
// slowly. The same holds for a demonstration made to relieve an ally: it goes on for as long as it is cheap. True for every country. An army that is to conquer
// something is not bound by it, nor one the player has given an order, nor his attacks out of a front (strike.cpp has its own price) or his raids: they do not add to it either.
// The raids the others' staffs send over (quiet.cpp, sally()) are remembered with the rest, and asked better chances of.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
namespace {
// Ours, all three.
constexpr int kDear = 50;                                       // one man in so many lost without ground: twice the usual odds are asked for
constexpr float kMost = 3;                                      // and never more than three times
constexpr int kForgets = 15;                                    // of what is remembered a fifteenth goes every day: half in ten days
constexpr int kShow = 200;                                      // a demonstration that has cost one man in so many stops where it is
}  // namespace

int64_t Campaign::menOf(int h) const {
    int64_t men = 0;
    for (int i : under_[size_t(h)]) if (const Unit& u = units[size_t(i)]; !u.gone_() && u.state != State::Mobilising) men += u.men;
    return men;
}
float Campaign::wary(int h) const {
    const int a = leads(h);
    if (a < 0 || !hqs[size_t(a)].bled || hqs[size_t(a)].runs) return 1;
    return std::min(kMost, 1 + float(hqs[size_t(a)].bled) * kDear / float(std::max<int64_t>(1000, menOf(a))));
}
bool Campaign::shown(int h) const { const int a = ends(h); return a >= 0 && int64_t(hqs[size_t(a)].bled) * kShow > menOf(a); }

// Hourly, after the fighting and before rest() puts the losses to the books.
void Campaign::remember() {
    if (hour % 24 == 0) for (Hq& q : hqs) if (q.bled) q.bled -= (q.bled + kForgets - 1) / kForgets;
    for (const Unit& u : units) if (u.lost > 0 && u.assault >= 0 && !u.told && !u.goes && war(u.nation) && (!u.gone_() || u.endHour == hour)) if (const int a = leads(u.hq); a >= 0)
        if (Hq& q = hqs[size_t(a)]; !q.runs && q.leave != Hq::ByCourse && (q.stance == Stance::Hold || q.stance == Stance::Demonstrate)) q.bled += u.lost;
}
}  // namespace campaign
