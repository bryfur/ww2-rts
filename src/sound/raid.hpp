// Dive bombers: when each one comes, dives, lets go and leaves. Drawn by src/units, heard through src/sound, both from
// here. The battle knows beforehand when and where they are sent. Ten minutes before their time they pick their mark; where a battle
// does not say so, it is known only in the minute itself where the bombs fall.
#pragma once
#include "app/pace.hpp"
#include "physics/mark.hpp"
#include "sim/sim.hpp"
#include <vector>

namespace sound {
constexpr float kFastest = float(app::Reel::kFastest);

struct Point { float x, y; };
struct Raid {
    float px, py, x, y, dir;                                    // sent to; hit; flight direction. Metres on the battle's ground
    int tick, aircraft;
    sim::Side side;
    enum State : uint8_t { Coming, Hits, Nothing } state = Coming;      // Nothing: they saw nothing, and fly on
    double found = 0;                                           // the minute in which (x, y) became known; 0: when the bombs fall
    std::vector<physics::Mark> marks;                           // where the record of shelled ground has each plane's bombs; empty: nobody has looked it up
    std::vector<Point> falls;                                   // the same from (x, y), five for a plane
    // Real seconds since the bombs of one aircraft struck. They dive one after another over most of a minute.
    float since(int plane, const app::Reel& reel) const { return float(reel.since(tick * 60.0)) - 2.5f - float(plane) * std::max(50 / (float(aircraft) * float(reel.stretch(tick * 60.0))), 0.28f); }
    Point target(int plane) const;                              // from where the raid as a whole falls
    Point guess(int plane) const;                               // before it is known
    Point small(int plane, uint32_t which) const;               // from its target: where the four small bombs of a plane fall
    Point over(int plane, const app::Reel& reel) const;         // where that plane is flying to
    Point aim(const app::Reel& reel) const;                     // where it is flying to, as well as anybody can tell at the moment
    // Until its minute has come an aircraft is where it must be to arrive in time at today's pace. While the pace changes
    // it would race or fly backwards, so it is out of sight then: 0 gone, 1 there.
    float there(int plane, const app::Reel& reel) const {
        const float open = std::clamp(1 - float(reel.since(tick * 60.0)), 0.0f, 1.0f);
        return std::clamp(1.4f + 2 * float(reel.unrest()) * open * std::min(0.0f, since(plane, reel) + 2.5f), 0.0f, 1.0f);
    }
};
// Where a dive bomber is: metres past its target, metres above it, and which way it points, down positive.
struct Plane { float ahead, up, pitch; };
Plane planeAt(float since, bool dives);
constexpr float kComes = -22, kGone = 16;                       // seconds before and after its bombs that it is about

void follow(std::vector<Raid>& raids, const sim::Battle& before, const sim::Battle& now);      // once a beat or a minute
}  // namespace sound
