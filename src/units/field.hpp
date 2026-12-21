// What the picture of a battle has to remember from minute to minute: how each company stands, who has fallen where,
// what burns, where shells came down. It listens to the battle and never changes it.
#pragma once
#include "cast.hpp"
#include "land.hpp"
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
    float mx = 0, my = 0;                       // the middle of it as drawn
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
    int16_t host = -1;                          // moves with this item both at the start and at the end
    int32_t route = -1, steps = 0;              // offsets to the left in Track::routes, when something stands in the way
    float gone = 0;                             // metres it has moved before this minute, for wheels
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
    std::vector<float> routes;
    int cached = -1, tiles = -1;                // the minute the bodies are for, and how much of the land was known
    struct Kept { float ax = 1e9f, ay = 0, dir = 0, x = 0, y = 0; };
    std::vector<Kept> kept[3];                  // places found for each item in the last minutes, so as not to look again
    // Has this item gone for good, f of the way through the minute?
    bool left(size_t item, float f) const {
        if (out[item] == 2) for (auto& [k, when] : leaving) if (k == int(item) && f >= when) return true;
        return out[item] == 1;
    }
};
struct Fallen {
    enum Kind : uint8_t { Man, Beast, Burnt, Broken, Gun } kind;
    Model model;
    uint8_t clip;
    bool known;                                 // to the other side
    sim::Side side;
    int company, item;                          // item -1: from before we were watching
    float x, y, ox, oy;                         // lies at x + ox * drawn size: beside its gun, or along its train
    float heading, aim;
    float born;                                 // minutes since midnight, 1 September
    uint32_t hash;
    bool settled = false;                       // its place has been looked at for trees and water
    float z = 0, nx = 0, ny = 0;
    int placed = -100;
};
constexpr float kStretch = 90, kSmokeLife = 6.7f;         // game seconds in a second on screen, at most; seconds shell smoke hangs
struct Burst { float x, y, born, size; int from; bool known; };         // a shell coming down; size 1 is a 105 mm
struct Hole { float x, y, size, born; float z = 0; int placed = -100; };

class Field {
public:
    void sync(const sim::Battle& before, const sim::Battle& now, bool restart);      // make sure it fits these two
    void minute(const sim::Battle& before, const sim::Battle& now);
    const std::vector<Body>& bodies(int company);
    // Position and heading of a figure of a company at f (0..1) of the minute, when things are drawn at a size.
    // bodies() must have been called. Everything that draws asks here, so that fire comes from where the gun is seen.
    void at(int company, size_t item, float f, float size, float& x, float& y, float& heading, bool& moving) const;
    Spot middle(int company, float f) const;                    // of a company as drawn
    void lies(const Fallen& f, float size, float& x, float& y) const;
    bool shows(const Fallen& f, sim::Side to) const;            // does this side know of it?
    static float drawnAs(const Cast& c, float size) { return c.travel == Travel::Rail ? std::min(size, 1.5f) : size; }      // wagons grow less
    float drawnAs(const Fallen& f, float size) const { return drawnAs(*tracks[size_t(f.company)].cast, size); }

    std::vector<Track> tracks;
    std::vector<Fallen> fallen;
    std::vector<Burst> bursts;
    std::vector<Hole> holes;
    int tick = -1;
    Land land;

private:
    void stand(const sim::Battle& b, const sim::Battle* before, int company, Stance& out);
    void spread(const sim::Battle& b);
    void casualties(const sim::Battle& before, const sim::Battle& now, int company);
    void shells(const sim::Battle& before, const sim::Battle& now, int company);
    void layout(Track& t, const Stance& s, uint32_t seed, int memory);
    static float room(const Item& it, const Stance& s, Travel travel);
    struct Place { float x, y, ox, oy, h; bool hide; };
    std::vector<Place> places_, p0_, p1_;
    size_t check_ = 0;
};

bool seeAll();                                  // WW2_SEE_ALL: both sides, for looking at the pictures
// Whose name stands for several companies: the first the player really knows, if any.
template <class F> int speaker(const std::vector<int>& companies, F vague) {
    for (int i : companies) if (!vague(i)) return i;
    return companies[0];
}
float turnBy(float from, float to, float k);    // between two headings, the short way round
Clip posture(const Item& it, const Stance& s, uint32_t hash);

}  // namespace units
