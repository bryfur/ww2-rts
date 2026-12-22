// What the picture of a battle has to remember from minute to minute: how each company stands, who has fallen where,
// what burns, where shells came down. It listens to the battle and never changes it.
#pragma once
#include "cast.hpp"
#include "land.hpp"
#include "roads.hpp"
#include "sim/sim.hpp"
#include "sound/fire.hpp"
#include "sound/raid.hpp"
#include <deque>
#include <functional>
#include <memory>

namespace units {

// Small things are drawn larger from further away, or nobody would see them; and shrink to nothing where counters take over.
// A man is some 23 pixels tall from 200 m, 13 from 600 and 7 from 2 km, on a screen of 1080 lines.
// WW2_SIZE=a, b or c, to compare: a as it is; b less, with lighter ground under everything; c in between, with it under men only.
inline float drawnSize(float d) {
    static const char way = std::getenv("WW2_SIZE") ? *std::getenv("WW2_SIZE") : 'a';
    return way == 'a' ? std::clamp(std::pow(std::max(d, 1.0f) / 80, 0.55f), 1.0f, 5.5f) : way == 'b' ? std::clamp(std::pow(std::max(d, 1.0f) / 110, 0.42f), 1.0f, 3.2f) : std::clamp(std::pow(std::max(d, 1.0f) / 85, 0.48f), 1.0f, 4.2f);
}
constexpr float kFigureReach = 7200;
// Beyond this much hurry a man at an attack's pace seems to run faster than any man can, and is a counter instead. With the
// brake on that never happens below 2.4 km, where the pace reaches twenty. [invented]
constexpr float kTooFast = 5.2f;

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
    // Near the camera a column keeps to the roads: then this is its way instead, and `here` counts along it. It stays the
    // same from minute to minute and only grows ahead of the column, so that everybody follows its bends.
    bool led = false, turned = false;           // turned: end for end in this minute, or a new way altogether
    Way road;
    float was = 0;                              // where along it the middle was when the minute began
    float off = 0;                              // 1: they halt, and have left the road to others
    Way street;                                 // of a company at rest near one: its vehicles stand along it, from `kerb` on
    float kerb = 0;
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
    float gone = 0;                             // metres it has moved before this minute, for dust
    float far = 0;                              // and in it
    bool led = false;                           // along Stance::road: from a0 to a1, l0 to l1 to the left; hx, hy: from its host
    float a0 = 0, a1 = 0, l0 = 0, l1 = 0, hx = 0, hy = 0;
    // When it moves within the minute, if that is ours to say: not at all, by bounds, or once to its new place.
    enum Timing : uint8_t { Whole, Bounds, Settle } timing = Whole;
    float need = 1, lot = 0;                    // the share of the minute it takes at its natural speed; its luck
    // Kept by whoever draws it: legs and wheels turn by the way made on screen, so nobody slides at any pace or size.
    float stride = 0, roll = 0, way = 0;        // steps, metres rolled at its size, and how much of this minute's way that covers
};
struct Track {
    const Cast* cast = nullptr;
    Stance s[3];                                // two minutes ago, before, now
    std::vector<Spot> trail;                    // where it has been, newest last
    enum : uint8_t { Here, Gone, Going, Away }; // Going: in this minute; Away: with a Party
    std::vector<uint8_t> out;                   // items
    std::vector<std::pair<int, float>> leaving; // who goes in this minute, and when
    Spot push{0, 0};
    float mid = 0;                              // where along its road the battle has it; it may have to wait for others there
    int halted = 0;                             // minutes
    bool near = false;                          // somebody may be looking
    float lag = 0;                              // metres behind its place on the road, for those in front
    int quiet = 99, men = 0;                    // minutes since it was last in contact; men as drawn
    std::vector<Body> bodies;
    std::vector<float> routes;
    float brisk = 1, retimed = 0;               // how much the bodies' moves are drawn out; since when in this minute
    float late = 0;                             // of somebody who sets out in the middle of a minute: when
    uint32_t seed = 0;                          // what makes its men differ: from its name, so that it is the same company in any battle
    int cached = -1, tiles = -1;                // the minute the bodies are for, and how much of the land was known
    struct Kept { float ax = 1e9f, ay = 0, dir = 0, x = 0, y = 0; uint8_t by = 0; };
    std::vector<Kept> kept[3];                  // places found for each item in the last minutes, so as not to look again
    // Has this item gone for good, f of the way through the minute?
    bool left(size_t item, float f) const {
        if (out[item] == 2) for (auto& [k, when] : leaving) if (k == int(item) && f >= when) return true;
        return out[item] == Gone || out[item] == Away || f < late;
    }
};
// People and vehicles on their own: prisoners led off, their guards going back, a mended tank driving home.
struct Party {
    std::unique_ptr<Cast> cast;
    Track t;
    sim::Side side;                             // of the guards, or the owner
    int home = -1;                              // the company whose items are lent, and which ones; -1 for a prisoner
    std::vector<int> lent;
    std::vector<Spot> way;
    float gone = 0, length = 0, pace = 0;       // metres, metres, metres a minute
    float haste = 0;                            // runs this far first
    bool prisoners = false, over = false;
    uint32_t id = 0;
};
struct Fallen {
    enum Kind : uint8_t { Man, Beast, Burnt, Broken, Gun } kind;
    Model model;
    uint8_t clip;
    bool known;                                 // to the other side
    sim::Side side;
    int company, item;                          // item -1: from before we were watching
    float most = 1e9f;                          // it is drawn no larger than this
    float x, y, ox, oy;                         // lies at x + ox * drawn size: beside its gun, or along its train
    float heading, aim;
    float born;                                 // minutes since midnight, 1 September
    uint32_t hash;
    bool settled = false;                       // its place has been looked at for trees and water
    float z = 0, nx = 0, ny = 0;
    int placed = -100;
};
constexpr float kSmokeLife = 6.7f;              // seconds on screen that shell smoke hangs
// A shot of src/sound's list, tied to who is seen to fire it. The muzzle is at (s.x + ox * size, s.y + oy * size), `up * size`
// above the ground; what it strikes at (s.tx, s.ty).
struct Round {
    sound::Shot s;
    float ox = 0, oy = 0, up = 1, aim = 0;
    int16_t item = -1;                          // -1: nobody was near enough to look, and s.x, s.y are only about right
};
struct Volley { int tick = 0; std::vector<Round> shots; std::vector<uint32_t> first; std::vector<uint8_t> placed; };      // a minute's fire, by company
struct Hole { float x, y, size, born; float z = 0; int placed = -100; };

class Field {
public:
    void sync(const sim::Battle& before, const sim::Battle& now, bool restart);      // make sure it fits these two
    // The minute between these two, wherever in the battle that is. If it is not the one after the last, everybody is put in
    // his place anew, on the move if he is, and only the dead, wrecks and craters seen so far remain.
    void show(const sim::Battle& before, const sim::Battle& now);
    // What each company is dressed as, if not as its type in the battle; set before the first minute. May be empty, or hold nulls.
    std::vector<const Cast*> dress;
    bool quiet = false;                         // nobody fights here by the battle's rules: whoever is missing is just not there
    void minute(const sim::Battle& before, const sim::Battle& now);
    const std::vector<Body>& bodies(int company) { return bodies(tracks[size_t(company)], tracks[size_t(company)].seed); }
    std::vector<Body>& bodies(Track& t, uint32_t seed);
    // Game seconds in one on screen, over how much larger than life things are drawn there: how much too fast the natural
    // speed of a man would look. A rush takes more of the minute then, up to nearly all of it. The way and the minute's
    // end stay what the battle says. When this changes, whoever is under way goes on from where he is.
    float hurry = 1;
    bool retime(Track& t, float f);             // true if it did; f: share of the minute shown
    // Position and heading of a figure of a company at f (0..1) of the minute, when things are drawn at a size.
    // bodies() must have been called. Everything that draws asks here, so that fire comes from where the gun is seen.
    static void at(const Track& t, size_t item, float f, float size, float& x, float& y, float& heading, bool& moving);
    void at(int company, size_t item, float f, float size, float& x, float& y, float& h, bool& moving) const { at(tracks[size_t(company)], item, f, size, x, y, h, moving); }
    // From now on somebody may see this company, or nobody can. A column is put on its road before he looks.
    void attend(const sim::Battle& before, const sim::Battle& now, int company, bool near);
    void place(const sim::Battle& now, int company);            // ties a company's newest shots to its figures; bodies of both sides are worked out
    static Spot middle(const Track& t, float f);                // of a company as drawn
    Spot middle(int company, float f) const { return middle(tracks[size_t(company)], f); }
    void lies(const Fallen& f, float size, float& x, float& y) const;
    bool shows(const Fallen& f, sim::Side to) const;            // does this side know of it?
    // Who fights in the open has room to be drawn large. On the road, at rest and among the parked trucks there is less,
    // and wagons are coupled.
    static constexpr float kClose = 3.2f, kParked = 2.1f, kCoupled = 1.5f;
    static float drawnAs(const Track& t, size_t item, float f, float size);
    static float drawnAs(const Fallen& f, float size) { return std::min(size, f.most); }

    std::vector<Track> tracks;
    std::vector<Fallen> fallen;
    std::deque<Volley> volleys;                 // the last minutes', newest last
    std::vector<Hole> holes;
    std::vector<Party> parties;
    std::vector<sound::Raid> raids;
    int tick = -1;
    Land land;
    std::shared_ptr<const Roads> roads;         // none: straight across country

private:
    struct Member { Model model; Item::Role role; float x, y, heading; };
    Party* send(const sim::Battle& b, sim::Side side, std::vector<Member> who, int home, std::vector<int> lent, float toX, float toY, float pace, bool vehicle, float late = 0, float haste = 0);
    void walk(const sim::Battle& b);
    void bail(const sim::Battle& b, int company, int item, float when, int crew);
    void captives(const sim::Battle& b, int company, const std::vector<int>& items);
    int recall(int company, const std::function<bool(const Item&)>& fits);           // a lent item is wanted back
    void release(Party& p);
    void stand(const sim::Battle& b, const sim::Battle* before, int company, Stance& out, const sim::Battle* after = nullptr);
    void begin(const sim::Battle& b, const sim::Battle* after, bool keep);
    void spread(const sim::Battle& b);
    void lodge(const sim::Battle& b, int company, Stance& o, const Stance* p);
    bool follow(const sim::Battle& b, const sim::Company& c, Track& t, Stance& o, const Stance* p);
    void casualties(const sim::Battle& before, const sim::Battle& now, int company);
    void shoot(const sim::Battle& before, const sim::Battle& now);
    void layout(Track& t, const Stance& s, uint32_t seed, int memory);
    static float room(const Item& it, const Stance& s, Travel travel);
public:
    struct Place { float x, y, ox, oy, h; bool hide; float arc = 0, left = 0, hx = 0, hy = 0; uint8_t by = 0; };      // by: what shelters him, Land::Shelter
    const std::vector<Place>& places() const { return places_; }        // of the company laid out last, at the end of its minute
private:
    std::vector<Place> places_, p0_, p1_;
    std::vector<std::pair<float, float>> taken_;
    size_t check_ = 0;
    uint32_t serial_ = 0;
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
