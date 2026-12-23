// What decided a battle, in one sentence that is true: worked out from what happened, never made up. src/sim/decided.cpp
#pragma once
#include "sim.hpp"

namespace sim {
struct Decided {
    std::string say;                                            // "Their guns were silenced by 09:20."; empty: nothing stood out
    int ours = 0, theirs = 0, tanks = 0, theirTanks = 0;        // men and tanks each side lost, prisoners too
    enum Turn : int { Nothing = 0, Line = 1, Place = 2, Dusk = 4, Stand = 8 };
    int turns = 0, lineAt = -1;                                 // what has been settled by now: a line given up, the place in one hand alone, the day over; and when the line was given up
    bool lineTheirs = false, placeOurs = false;                 // whose line it was; whose the place is by the rule the war goes by: won()
    bool stands = false;                                        // who came for the place is on it, and the other is still too strong to give it up
    bool his = false;                                           // most of those who hold it are of the division he asked about
    int foes = 0;                                               // divisions on the other side
    int metres = -1;                                            // from the foremost of his to the place they were to take; -1: they had none to take
};
// `won`: his side has what it fought for. For the end of the battle, or for how it stands.
Decided decided(const Battle& b, Side his, bool won);
// This side stands on the place and five companies of it within two kilometres, where the other has at most one to four, and one straggler at the place itself.
bool holds(const Battle& b, Side side, int32_t x, int32_t y);
// One rule for the slip, the map and the diary: the place this staff came for is held, and its side has twice the other's strength left (men by their spirit): then the other gives the square up.
bool won(const Battle& b, const Headquarters& h);
// Does anybody of this side who came for a place hold it, won or not?
bool stands(const Battle& b, Side side);
// The same while it goes on: `since` is the minute he came. `won` it finds by itself, from who has the place his staff was told to take or to keep.
// hq: the staff of the division he was called to; -1: the first that attacks, else the first.
Decided standing(const Battle& b, Side his, int since, int hq = -1);
}  // namespace sim
