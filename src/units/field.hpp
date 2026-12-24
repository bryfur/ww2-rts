// What the picture of a battle has to remember from beat to beat: how each company stands, who has fallen where,
// what burns, where shells came down. It listens to the battle and never changes it.
#pragma once
#include "cast.hpp"
#include <algorithm>
#include <array>
#include "works.hpp"
#include "land.hpp"
#include "physics/drive.hpp"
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
inline float drawnSize(float d) { return std::clamp(std::pow(std::max(d, 1.0f) / 80, 0.55f), 1.0f, 5.5f); }
constexpr float kFigureReach = 7200;
// Beyond this much hurry a man at an attack's pace seems to run faster than any man can, and is a counter instead. With the
// brake on that never happens below 2.4 km, where the pace reaches twenty. [invented]
constexpr float kTooFast = 5.2f;

// A company at the end of a beat, as it is drawn.
struct Stance {
    float x = 0, y = 0;                         // metres on the battle's ground; pushed aside where companies stand on one another
    float dir = 0;                              // the formation's front
    float face = 0, aim = 0;                    // where the men look; where the guns point
    Form form = Line;
    bool moving = false, firing = false, alert = false, assault = false, fleeing = false;
    int16_t suppression = 0, dug = 0, seen = 0;
    int16_t wire = 0, posts = 0;                // before it, thousandths of what was laid; works that stand and have room for sixteen men each
    float step = 0;                             // metres a minute, in the beat that ended here
    std::vector<Spot> way;                      // the road a column stands on, from the rear forwards
    float here = 0;                             // how far along it the company's middle is
    bool back = false;                          // it has turned about: the rear leads
    float mx = 0, my = 0;                       // the middle of it as drawn
    float side = 0;                             // to the left of it, when another column uses it too
    // Near the camera a column keeps to the roads: then this is its way instead, and `here` counts along it. It stays the
    // same from minute to minute and only grows ahead of the column, so that everybody follows its bends.
    bool led = false, turned = false;           // turned: end for end in this beat, or a new way altogether
    Way road;
    float was = 0;                              // where along it the middle was when the beat began
    float off = 0;                              // 1: they halt, and have left the road to others
    Way street;                                 // of a company at rest near one: its vehicles stand along it, from `kerb` on
    float kerb = 0;
};
// One figure during the beat between two stances: it sets out from where it was left, for its place at the end, and gets as far
// as it can at its own pace. What is left of the way it makes in the next beat.
struct Body {
    float x0, y0, x1, y1;                       // without the host's offset
    float ox0, oy0, ox1, oy1;                   // offset from the host, which grows with the drawn size
    float h0, hm, h1;                           // headings: as it was, on the move, at the end
    float t0, dt;                               // when it moves, as shares of the beat
    uint8_t clip0, clip1, clipMove;
    bool hide0, hide1, hideMove, march0, march1;
    bool grooms = false;                        // stands at a horse's flank
    float z = 0, nx = 0, ny = 0;
    bool placed = false;
    float dark = -1;                            // how much darker his cloth is drawn from afar, for he stands on stubble; -1: not looked yet
    uint32_t rides = 0;                         // render::Models::Instance::pose, of a vehicle
    int16_t host = -1;                          // moves with this item both at the start and at the end
    int32_t route = -1, steps = 0;              // offsets to the left in Track::routes, when something stands in the way
    int16_t drive = -1;                         // of a vehicle off the road: its way, in Track::drives
    float gone = 0;                             // metres it has moved before this beat, for dust
    float far = 0;                              // and in it
    float reach = 1;                            // the share of the way to its place that it makes in this beat
    bool led = false;                           // along Stance::road: from a0 to a1, l0 to l1 to the left; hx, hy: from its host
    float a0 = 0, a1 = 0, l0 = 0, l1 = 0, hx = 0, hy = 0;
    // When it moves within the beat, if that is ours to say: all the time, by bounds, or once to its new place.
    enum Timing : uint8_t { Whole, Bounds, Settle } timing = Whole;
    uint8_t wave = 0;                           // in bounds: with whom he goes, group after group
    bool crawls = false;                        // a metre or so, flat on the ground
    float need = 1, lot = 0;                    // the share of the beat it takes at its natural speed; its luck
    // Vehicles: how fast they came into this beat (metres a second), and the shares of dt they take to set off and to stop.
    float came = 0, up = 0, down = 0;
    struct Push { float at, lasts, pull; } push[4] = {{-99, 0, 0}, {-99, 0, 0}, {-99, 0, 0}, {-99, 0, 0}};       // setting off and stopping, the last first: seconds of the beat, below 0 before it; metres a second in a second
    // How much of its way in this beat it has made at f: 0..1.
    float share(float f) const { const float v = std::clamp((f - t0) / dt, 0.0f, 1.0f); return up > 0 || down > 0 ? physics::eased(v, up, down) : v; }
    // Kept by whoever draws it: legs and wheels turn by the way made on screen, so nobody slides at any pace or size.
    float stride = 0, roll = 0, way = 0;        // steps, metres rolled at its size, and how much of this beat's way that covers
};
// What a man did last, on the screen: kept by whoever draws him, so that one movement goes over into the next.
struct Memory {
    int16_t clip = -1, was = -1;                // movements of the file: this one, and the one it came from
    float phase = 0, wasPhase = 0;
    double since = -1;                          // seconds on screen
    bool moved = false;                         // he was on the move in the last picture
    double arrived = -100;                      // when he came to a stop
    float aim = 0, turned = 0;                  // where he looks, and by how much his feet have gone after it
    bool aims = false;
    float lift = -1;                            // of a gun: where its barrel stands; below 0: not yet known
};
// Where a figure was left, at the end of the last beat it was worked out for.
struct Left {
    float x, y, ox, oy, h;
    float a, l, hx, hy;                         // on the road, if led
    bool led, hide, going;                      // going: it was still on its way
    uint8_t clip;
};
struct Track {
    const Cast* cast = nullptr;
    Stance s[3];                                // the one before that, before, now
    Works works;                                // Field::worksOf(), for worksFor; worksTurn counts how often it was anew
    std::array<float, 5> worksFor{};
    uint32_t worksTurn = 0;
    std::vector<Spot> trail;                    // where it has been, newest last
    enum : uint8_t { Here, Gone, Going, Away }; // Going: in this beat; Away: with a Party
    std::vector<uint8_t> out;                   // items
    std::vector<std::pair<int, float>> leaving; // who goes in this minute, and when
    Spot push{0, 0};
    float mid = 0;                              // where along its road the battle has it; it may have to wait for others there
    float halted = 0;                           // minutes
    bool astray = false;                        // it needs a road or a street, and there was no time to look for one: see seek()
    bool near = false;                          // somebody may be looking
    // For the queues: five places of the column on its road, where the battle has it and where it waits; and what they were worked out for.
    struct Marks { float middle = -1, length = -1; const Spot* road = nullptr; int at = -1; Spot spots[5] = {}; };
    mutable Marks marks[2] = {};
    float lag = 0;                              // metres behind its place on the road, for those in front
    bool arrived = false;                       // it has just been put on its road, see queued()
    bool beside = false;                        // it marches in the field along the road, since another column has that
    float quiet = 99;                           // minutes since it was last in contact
    int men = 0;                                // as drawn
    float secs = 60;                            // how long the beat is
    std::vector<Body> bodies;
    std::vector<Left> left_;
    Spot seen0{0, 0}, seen1{0, 0};              // the middle of its men or fighting vehicles as they are drawn, when the beat begins and ends
    std::vector<Memory> memory;                 // by item; empty until somebody draws it
    std::vector<float> routes;
    std::vector<physics::Drive> drives;
    int driven = 0;                             // how many of them count in this beat
    float brisk = 1, retimed = 0;               // how much the bodies' moves are drawn out; since when in this beat
    float late = 0;                             // of somebody who sets out in the middle of a beat: when
    int16_t number = 0;                         // of a German tank company: painted on its tanks, before platoon and vehicle
    uint32_t seed = 0;                          // what makes its men differ: from its name, so that it is the same company in any battle
    int shown = -2;                             // the beat its stances are for, by its end
    int cached = -1, tiles = -1;                // the beat the bodies are for, by its end; and how much of the land was known
    bool held = false;                          // the bodies are still those of the beat before, at its end
    int land = -1;                              // Land::seen then
    bool anew = true;                           // they were put in their places then, and did not come from where they were left
    int turn = 0;                               // of `kept`
    struct Kept { float ax = 1e9f, ay = 0, dir = 0, x = 0, y = 0; uint8_t by = 0; };
    std::vector<Kept> kept[3];                  // places found for each item in the last beats, so as not to look again
    // Has this item gone for good, f of the way through the beat?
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
    int company, item;                          // company -1: of nobody here. item -1: from before we were watching
    float most = 1e9f;                          // it is drawn no larger than this
    float x, y, ox, oy;                         // lies at x + ox * drawn size: beside its gun, or along its train
    float heading, aim;
    double born;                                // minutes on the calendar
    uint32_t hash;
    uint16_t look = 0;                          // and who it was, as in Figures::Pose: it lies there as it stood
    uint32_t who = 0;
    bool settled = false;                       // its place has been looked at for trees and water
    float px = 0, py = 0;                       // a burst has thrown him so far, metres: where he lies, less where he stood
    float z = 0, nx = 0, ny = 0;
    int placed = -100;
};
constexpr float kThrown = 0.7f;                 // seconds on screen that it takes
constexpr float kSmokeLife = 10.5f;              // seconds on screen that shell smoke hangs
// A shot of src/sound's list, tied to who is seen to fire it. The muzzle is at (s.x + ox * size, s.y + oy * size), `up * size`
// above the ground; what it strikes at (s.tx, s.ty).
struct Round {
    sound::Shot s;
    float ox = 0, oy = 0, up = 1, aim = 0, lift = 0;      // lift: of the barrel above level
    int16_t item = -1;                          // -1: nobody was near enough to look, and s.x, s.y are only about right
    bool unseen = false;                        // its gun is on somebody's shoulder at that moment, but where it falls is counted: no flash
};
struct Volley { int from = 0, until = 0; std::vector<Round> shots; std::vector<uint32_t> first; std::vector<uint8_t> placed; };      // a beat's fire, by company; seconds

class Field {
public:
    void sync(const sim::Battle& before, const sim::Battle& now, bool restart);      // make sure it fits these two
    // The beat between these two, or the minute, wherever in the battle that is. If it is not the one after the last, everybody
    // is put in his place anew, on the move if he is, and only the dead, wrecks and craters seen so far remain.
    void show(const sim::Battle& before, const sim::Battle& now);
    // What each company is dressed as, if not as its type in the battle; set before the first minute. May be empty, or hold nulls.
    std::vector<const Cast*> dress;
    bool heir = false;                          // `fallen` come from whoever drew this ground before: beginning anew leaves them
    bool quiet = false;                         // nobody fights here by the battle's rules: whoever is missing is just not there
    std::string lands[2] = {"Germany", "Poland"};              // whose aircraft come for either side, as the map calls them
    void beat(const sim::Battle& before, const sim::Battle& now);
    const std::vector<Body>& bodies(int company, bool now = false) { return bodies(tracks[size_t(company)], tracks[size_t(company)].seed, now); }
    bool later() const { return !arrives_ && !seeks_ && clock >= 0 && most_ < 1e8 && sought_ > std::min(4.0, most_); }
    void picture(double most) { spent_ = 0, most_ = most; }     // another one begins; milliseconds for bodies() in it
    std::vector<Body>& bodies(Track& t, uint32_t seed, bool now = false);        // now: whatever it costs; else a company may have to wait for some pictures, see Track::held
    // Game seconds in one on screen, over how much larger than life things are drawn there: how much too fast the natural
    // speed of a man would look. A rush takes more of the beat then, up to nearly all of it. The way and the beat's
    // end stay what the battle says. When this changes, whoever is under way goes on from where he is.
    float hurry = 1;
    bool retime(Track& t, float f);             // true if it did; f: share of the beat shown
    // Position and heading of a figure of a company at f (0..1) of the beat, when things are drawn at a size.
    // bodies() must have been called. Everything that draws asks here, so that fire comes from where the gun is seen.
    static void at(const Track& t, size_t item, float f, float size, float& x, float& y, float& heading, bool& moving);
    void at(int company, size_t item, float f, float size, float& x, float& y, float& h, bool& moving) const { at(tracks[size_t(company)], item, f, size, x, y, h, moving); }
    // From now on somebody may see this company, or nobody can. A column is put on its road before he looks.
    // Metres from the nearest trunk or wall, 1 at most and where nothing is known; below 0 in a house and in water.
    float roomAt(float x, float y) const;
    const Works& worksOf(Track& t);             // the trenches and the wire of a company, as it stands at the end of this beat
    void attend(const sim::Battle& before, const sim::Battle& now, int company, bool near);
    void seek(const sim::Battle& now, int company);             // in the pictures after a beat: a road for whoever is Track::astray
    void queued(const sim::Battle& now);                        // after attend(), once all have been: who has just come to a road takes his place behind the others there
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
    // Where a led figure was `back` metres before it set out in this beat, for what trails behind it.
    static Spot behind(const Track& t, const Body& b, float back, float size);
    std::deque<Volley> volleys;                 // the last beats', newest last
    std::vector<Party> parties;
    std::vector<size_t> driven;                 // companies whose vehicles' ways have been worked out anew: whoever wants them takes them and clears this
    std::vector<sound::Raid> raids;
    double ox = 0, oy = 0;                      // map metres of the ground's south-west corner
    // How many shells of this kind lay in that cell before the battle: the war's record. None: none.
    std::function<int(int32_t cx, int32_t cy, int kind)> lain;
    int clock = -1;                             // the end of the beat being shown, seconds of the calendar
    Land land;
    std::shared_ptr<const Roads> roads;         // none: straight across country

private:
    struct Member { Model model; Item::Role role; float x, y, heading; uint16_t look = 0; };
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
    physics::Mark markOf(const sim::Burst& b) const;
    void mark(const sim::Battle& now, int company, std::vector<sound::Shot>& list);        // the shells among them go where the record has them
    // Whose shot put which vehicle out of action, and when: verdict.cpp.
    struct Verdict { int target, kind; bool wrecked; float f; size_t volley; uint32_t shot; };
    std::vector<Verdict> verdicts_;
    void judge(const sim::Battle& before, const sim::Battle& now);
    Round* sentence(int company, int kind, bool wrecked, float& f);
    void giveWay(Track& t);
    void layout(Track& t, const Stance& s, uint32_t seed, int memory);
    static float room(const Item& it, const Stance& s, Travel travel);
public:
    struct Place { float x, y, ox, oy, h; bool hide; float arc = 0, left = 0, hx = 0, hy = 0; uint8_t by = 0; bool grooms = false; };      // by: what shelters him, Land::Shelter
    const std::vector<Place>& places() const { return places_; }        // of the company laid out last, at the end of its beat
private:
    std::vector<Place> places_, p0_, p1_;
    std::vector<std::pair<float, float>> taken_;
    size_t check_ = 0;
    uint32_t serial_ = 0;
    int from_ = 0;                              // when the beat began
    float queue(const sim::Battle& b, int company);
    double spent_ = 0, most_ = 1e9;             // milliseconds in this picture, for bodies(), and how many it may have
    bool seeks_ = false, arrives_ = false, anew_ = false;       // attend() is at work; somebody has come to his road since queued()
    double sought_ = 0;                         // milliseconds in this beat, for new roads and streets: whoever comes too late for them waits for seek()
    int rounds_ = 0;                            // that queued() has still to make
    int grown_ = 0;                             // roads looked for in this beat, see follow()
    float secs_ = 60, span_ = 1;                // how long it is, in seconds and minutes
};

bool seeAll();                                  // WW2_SEE_ALL: both sides, for looking at the pictures
// Whose name stands for several companies: the first the player really knows, if any.
template <class F> int speaker(const std::vector<int>& companies, F vague) {
    for (int i : companies) if (!vague(i)) return i;
    return companies[0];
}
// A number of his own for everybody in a company, by which his face, mark or load is chosen, and which half of a half seen company is seen.
inline uint32_t whoIs(uint32_t company, size_t item) { return hashOf(company, uint32_t(item), 41); }
float turnBy(float from, float to, float k);    // between two headings, the short way round
Clip posture(const Item& it, const Stance& s, uint32_t hash);
// What somebody does who has nothing to do: by the hour, by his squad and by himself, for some forty minutes at a time.
// `first`: of his squad. NoAct: he just sits or stands.
Act pastime(const Item& it, uint32_t who, uint32_t squad, bool first, bool grooms, double minute);

}  // namespace units
