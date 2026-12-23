// What decided a battle, in one sentence that is true: worked out from what happened, never made up. src/sim/decided.cpp
#pragma once
#include "sim.hpp"

namespace sim {
struct Decided {
    std::string say;                                            // "Their guns were silenced by 09:20."; empty: nothing stood out
    int ours = 0, theirs = 0, tanks = 0, theirTanks = 0;        // men and tanks each side lost, prisoners too
    int metres = -1;                                            // from the foremost of his to the place they were to take; -1: they had none to take
};
// `won`: his side has what it fought for. For the end of the battle, or for how it stands.
Decided decided(const Battle& b, Side his, bool won);
}  // namespace sim
