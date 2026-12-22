// What stands behind the front: airfields with their aircraft, crews and guns, railheads, ammunition points, field hospitals,
// headquarters. Where each of them is follows from the war (campaign::Wing, Hq, the streams of rear.hpp) and the ground; how it is laid
// out is ours. Aircraft fly by the clock: when their group has a task that day they taxi out, take off one after the other, and
// come back, as many as the war says are left.
#pragma once
#include "map/world.hpp"
#include "rear.hpp"

namespace deploy {

struct Fixed { uint64_t id; Point at; float yaw; std::string name; uint8_t nation; };       // name: a model, or a name of data/units/looks.tsv
struct Crew { uint64_t id; Point at, face; Folk folk; int kind; uint8_t nation; };          // kind: Layout::kinds, if it is one of those; else -1
struct Plane {
    uint64_t id;
    std::string name;                                           // its type, "Ju 87B"
    uint8_t nation;
    Point stand, start, ahead;                                  // where it is parked; where it begins its run, and a unit vector along that
    float yaw;                                                  // parked
    int turn = 0;                                               // the how manieth to take off
    std::vector<std::pair<int, int>> flights;                   // minutes: the first of the group rolls, and the first touches down again
};
struct Camps { std::vector<Fixed> things; std::vector<Crew> crews; std::vector<Plane> planes; std::vector<map::Plot> plots; std::vector<std::pair<int, int>> elsewhere; };        // plots: the ground under it, mown and level in the picture; elsewhere: Campaign::wings, and how many of its aircraft found no room on the field
// Within reach of the place asked for. In any thread.
Camps camps(Chart& chart, const Glimpse& c, const battlefield::Layout& l, const std::vector<Stream>& streams, const std::vector<map::Base>& bases, double reach);

double span(const std::string& plane);                          // metres from wing tip to wing tip, by the name of its type
struct Flown { Point at; float yaw, z, pitch, roll; };
bool where(const Plane& p, double seconds, Flown& out);         // seconds on the calendar. False: it is in the air and out of sight
}  // namespace deploy
