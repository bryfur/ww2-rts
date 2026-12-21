// What the picture of a battle has to remember from minute to minute: how each company stands, who has fallen where,
// what burns, where shells came down. It listens to the battle and never changes it.
#pragma once
#include "cast.hpp"
#include "houses.hpp"
#include "sim/sim.hpp"

namespace units {

// A company at the end of a minute, as it is drawn.
struct Stance {
    float x = 0, y = 0;                         // metres on the battle's ground; pushed aside where companies stand on one another
    float dir = 0;                              // the formation's front
    float face = 0, aim = 0;                    // where the men look; where the guns point
    Form form = Line;
    bool moving = false, firing = false, alert = false, assault = false, fleeing = false;
    int16_t suppression = 0, dug = 0, seen = 0;
    float step = 0;                             // metres gone in the minute that ended here
    std::vector<Spot> way;                      // the road a column stands on, from the rear forwards
    float here = 0;                             // how far along it the company's middle is
    bool back = false;                          // it has turned about: the rear leads
    float side = 0;                             // to the left of it, when another column uses it too
};
// One figure during the minute between two stances.
struct Body {
    float x0, y0, x1, y1;                       // without the host's offset
    float ox0, oy0, ox1, oy1;                   // offset from the host, which grows with the drawn size
    float h0, hm, h1;                           // headings: as it was, on the move, at the end
    float t0, dt;                               // when it moves, as shares of the minute
    uint8_t clip0, clip1, clipMove;
    bool hide0, hide1, hideMove, march0, march1;
    float z = 0, nx = 0, ny = 0;
    bool placed = false;
};
struct Track {
    const Cast* cast = nullptr;
    Stance s[3];                                // two minutes ago, before, now
    std::vector<Spot> trail;                    // where it has been, newest last
    std::vector<uint8_t> out;                   // items: 0 here, 1 gone, 2 goes in this minute
    std::vector<std::pair<int, float>> leaving; // who goes in this minute, and when
    Spot push{0, 0};
    float lag = 0;                              // metres behind its place on the road, for those in front
    int quiet = 99, men = 0;                    // minutes since it was last in contact; men as drawn
    std::vector<Body> bodies;
    int cached = -1;
};
struct Fallen {
    enum Kind : uint8_t { Man, Beast, Burnt, Broken, Gun } kind;
    Model model;
    uint8_t clip;
    bool known;                                 // to the other side
    sim::Side side;
    int company;
    float x, y, heading, aim;
    float born;                                 // minutes since midnight, 1 September
    uint32_t hash;
    float z = 0, nx = 0, ny = 0;
    int placed = -100;
};
struct Burst { float x, y, born, size; int from; bool known; };         // a shell coming down; size 1 is a 105 mm
struct Hole { float x, y, size, born; float z = 0; int placed = -100; };

class Field {
public:
    void sync(const sim::Battle& before, const sim::Battle& now, bool restart);      // make sure it fits these two
    void minute(const sim::Battle& before, const sim::Battle& now);
    const std::vector<Body>& bodies(int company);
    // Position and heading of a figure at f (0..1) of the minute, drawn at a size.
    static void at(const Body& b, float f, float size, float& x, float& y, float& heading, bool& moving);

    std::vector<Track> tracks;
    std::vector<Fallen> fallen;
    std::vector<Burst> bursts;
    std::vector<Hole> holes;
    int tick = -1;
    Houses houses;

private:
    void stand(const sim::Battle& b, const sim::Battle* before, int company, Stance& out);
    void spread(const sim::Battle& b);
    void casualties(const sim::Battle& before, const sim::Battle& now, int company);
    void shells(const sim::Battle& now, int company);
    void layout(const Track& t, const Stance& s, uint32_t seed);
    struct Place { float x, y, ox, oy, h; bool hide; };
    std::vector<Place> places_, p0_, p1_;
    size_t check_ = 0;
};

float turnBy(float from, float to, float k);    // between two headings, the short way round
Clip posture(const Item& it, const Stance& s, uint32_t hash);

}  // namespace units
