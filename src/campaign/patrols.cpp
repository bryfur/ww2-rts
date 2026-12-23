// A front where nobody attacks: patrols, mines, snipers and the guns of the other side take a few men a day all the same, more before works of concrete.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
namespace {
// Men lost by a thousand in an hour of daylight. Before works: fitted to the Saar, where some ten French divisions of about 17,000 lay before the Westwall from 9 September to
// 17 October 1939 and lost about 2,000 killed, wounded and sick, the Germans 196 killed, 356 wounded and 114 missing to the 18th, a third as many
// (en.wikipedia.org/wiki/Saar_Offensive, simple.wikipedia.org the same). 2,000 / (10 divisions x 17 thousand x 39 days x 15 hours) = 0.02. For any works and any army.
constexpr float kWorks = 0.020f;
// The Germans come out with fewer because fewer of their divisions lie next to the enemy, not because one loses less.
constexpr float kQuiet = 0.002f;                                // elsewhere: a tenth of it. Ours
constexpr float kMines = 3;                                     // times as much on the first day in a square: the way in has to be found. Ours
constexpr int kDay = 24;
}  // namespace

// After fight(): whoever was in one this hour has Unit::lost and is left out. Booked like the frost in rest(), without tiring anybody.
void Campaign::patrols() {
    if (night()) return;
    for (size_t i = 0; i < units.size(); ++i) {
        Unit& u = units[i];
        if (!u.inField() || u.state == State::Away || u.state == State::Mobilising || u.cell < 0 || u.lost > 0 || u.assault >= 0 || !war(u.nation) || hostileNear(u.cell, u.nation) <= 0) continue;
        int theirs = 0;                                         // works the enemy near by stands in, per cent
        for (int d = 0; d < 8; ++d) if (const int c = ground->step(u.cell, d); c >= 0 && fort(c) > 0 && enemies(u.nation, owner[size_t(c)])) theirs = std::max<int>(theirs, fort(c));
        const int ours = friends(u.nation, owner[size_t(u.cell)]) && ground->home[size_t(u.cell)] && friends(u.nation, ground->home[size_t(u.cell)]) ? fort(u.cell) : 0;
        float rate = kQuiet + (kWorks - kQuiet) * float(std::max(ours, theirs)) / 100;
        if (theirs > 0 && !u.been.empty() && u.been.back().cell == u.cell && hour - u.been.back().hour < kDay && !friends(u.nation, ground->home[size_t(u.cell)])) rate *= kMines;
        if (calms) {                                            // quiet.cpp: who goes over every night pays for it, and so does he who is visited
            bool visited = false;
            for (int d = 0; d < 8 && !visited; ++d) if (const int c = ground->step(u.cell, d); c >= 0) for (int j : at(c)) visited |= enemies(u.nation, units[size_t(j)].nation) && dutyOf(units[size_t(j)]) == Duty::Patrol;
            rate += (dutyOf(u) == Duty::Patrol ? 0.006f : 0.0f) + (visited ? 0.003f : 0.0f);
        }
        const int n = std::min<int>(u.men, draw(rate * float(u.men) / 1000, int(i), 210));
        u.men -= n, u.toll += n, nations[u.nation].dead += n;
        if (calms && n) if (const int h = ends(u.hq); h >= 0) hqs[size_t(h)].week.lost += n;
    }
}
}  // namespace campaign
