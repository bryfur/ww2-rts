// Where every company of a division is, at any minute: in the line, resting in the villages, on the road or at a station.
// One answer for whoever asks: the picture of a division nobody fights, and the battle that opens around it, so that
// troops fight from where they were seen. It follows from the war's state alone (campaign::Unit::been and ::stood), never
// from a camera, from who asked before, or from chance.
//
//   Chart chart(world);                                 // what the ground is like; one for everybody
//   Division d(chart, war, unfold(layout, war, unit, notes), war.units[unit]);
//   d.to(minute);                                       // then d.roll().companies and d.bodies()
//
// The theatre moves by the hour. A division is shown an hour and some minutes behind it, so that where it will be next is
// known and nobody jumps: when the war's hour changes something, companies walk there at the pace of their kind.
#pragma once
#include "battlefield.hpp"
#include "campaign.hpp"
#include <array>
#include <atomic>
#include <map>
#include <mutex>
#include <unordered_map>

namespace deploy {

struct Point { double x = 0, y = 0; };                          // map metres
struct Way {                                                    // a line on the ground with its length
    std::vector<Point> p;
    std::vector<double> at;
    double length() const { return at.empty() ? 0 : at.back(); }
    void add(Point q);
    Point point(double s, Point* heading = nullptr) const;      // of its ends, beyond them; heading: a unit vector
    double nearest(Point q, double from, double to, double* off = nullptr) const;
};

// Cover, roads and villages at 31 m, read from the map when they are needed and kept. Any thread.
class Chart {
public:
    explicit Chart(map::World& world) : world_(world), serial_(++made_) {}
    // The day of the war whose troops ask, for the roads that were open then. Never called: as the map shows it. Not while others read.
    void on(int day) { day_ = day; }
    sim::Cover cover(double x, double y);
    bool road(double x, double y);
    bool barred(double x, double y);                            // a railway or running water in that cell, however narrow: cover() knows only what is wide
    double height(double x, double y);                          // metres
    std::vector<Point> villages(double x0, double y0, double x1, double y1);        // the largest first
    Point station(double x, double y);                          // the nearest place on a railway; the place itself if there is none within 12 km
    Point crossroads(double x, double y);                       // where a column through here would pass: on the best road near by
    Point dry(double x, double y, double reach, bool open);     // the nearest dry place; open: neither in a wood nor on a road or among houses
    Point street(double x, double y, double reach);            // the nearest place on a road; the nearest dry one, if there is no road that near
    std::shared_ptr<const Way> way(Point a, Point b);           // by road if there is one, over bridges, else across country. Never empty
    std::shared_ptr<const Way> line(Point a, Point b);          // the same by rail, between two stations
    // Where the barracks of a town stand, the `place`-th of them: at its edge, on open and level ground, the gate towards the town. Always the same.
    struct Yard { Point at, ahead; };
    Yard yard(double townX, double townY, int place);
    Yard camp(const Yard& y);                                   // where the regiment that lives there pitches its tents in summer: open ground a kilometre or two behind it
    // The ground around (x, y) made of so many whole sheets of 8 km each way. For drawing; not prepared for finding ways.
    void ground(double x, double y, int tiles, sim::Ground& g, scenario::Scene& at);
    // Height and cover of so many whole sheets, just as scenario::Field::cut() has them, but from what has been read already.
    void cut(int tileX, int tileY, int wide, int high, sim::Ground& g, scenario::Scene& at);

    std::vector<int32_t> trainLine(const sim::Ground& g, const scenario::Scene& at) const;       // x y pairs, metres on that ground; empty if there is none

private:
    static constexpr int N = 256;                               // cells along a sheet: a map tile of 8 km
    struct Piece { float x0, y0, x1, y1; uint8_t cls; };        // from the sheet's corner
    // Small enough to keep the whole front: some 400 kilobytes.
    struct Sheet {
        std::vector<int16_t> height;                            // decimetres
        std::vector<uint8_t> cover;
        std::vector<uint16_t> piece;                            // the best road in a cell, or kNone
        std::vector<Piece> pieces;
        std::vector<bool> bar;                                  // see barred()
        std::vector<uint16_t> cost, best;                       // of crossing four cells in one, for the longer ways; and their piece
    };
    static constexpr uint16_t kNone = 65535;
    std::shared_ptr<const Way> find(Point a, Point b, bool rails);
    std::shared_ptr<const Sheet> sheet(int x, int y);
    const Sheet& here(double x, double y, size_t& cell);
    static std::atomic<uint64_t> made_;
    map::World& world_;
    const uint64_t serial_;
    int day_ = map::World::kShown;
    std::mutex mutex_;
    struct Kept { std::shared_ptr<const Sheet> sheet; uint64_t used; };
    std::unordered_map<uint64_t, Kept> sheets_;
    // All of them look at roads, so each is kept with World::quarter() of the day: a motorway may have been opened since.
    std::map<std::array<int, 4>, Yard> yards_;                  // [town, place, quarter]
    std::map<std::array<int, 3>, Yard> camps_;                  // by the yard's place, quarter
    std::map<std::array<int, 3>, Point> crossroads_;            // [place, rounded; quarter]
    struct Walk { int64_t ax, ay, bx, by; bool rails; uint8_t open; bool operator==(const Walk&) const = default; };
    struct Hash { size_t operator()(const Walk& w) const { return size_t(((uint64_t(w.ax) * 0x9e3779b97f4a7c15ull ^ uint64_t(w.ay)) * 0xbf58476d1ce4e5b9ull) ^ (uint64_t(w.bx) * 0x94d049bb133111ebull ^ uint64_t(w.by) ^ uint64_t(w.rails) << 40 ^ uint64_t(w.open) << 48)); } };
    struct Found { std::shared_ptr<const Way> way; uint64_t used; };
    std::unordered_map<Walk, Found, Hash> ways_;
    uint64_t clock_ = 0;
};

// ---- What a division is made of -------------------------------------------------------------------------------
struct Company {
    std::string name;                                           // "3./2. Infantry 31st Infantry Division"
    int type = 0;                                               // sim::types: what it fights as
    int kind = -1;                                              // Layout::kinds: what it is; -1: its type says it all
    int group = 0;                                              // battalion
    float guns = 1;                                             // times those of its type
    bool fights = true;                                         // false: the battle has no use for it: aircraft guns, staffs, columns
    double length = 100, pace = 75;                             // metres on the road, metres a minute
    int troop = -1, number = 0;                                 // of lent troops: which, and its number among them. `number` else is its place in Roll::companies
    int tanks = -1;                                             // of lent tank troops: as many as the war still has of them
    float strength = 1;                                         // of lent troops: men there of those that should be; the division's own go by the division's
};
struct Group {
    std::string name;
    std::vector<int> companies;
    enum Job : uint8_t { Line, Guns, AntiTank, Scouts, Engineers, Tanks, Services, Machine } job = Line;     // Machine: a corps' machine gunners
    int troop = -1;                                             // Campaign::troops: lent by its corps or army
};
// The n-th company is always the n-th, whoever is left of it. Those who fight come first, then staffs and columns, then what
// corps and army have lent it at the moment.
struct Station { Point at, face; double width = 0; bool line = false; };        // width 0: nothing known
struct Roll {
    std::vector<Group> groups;
    std::vector<Company> companies;
    int men = 0, tanks = 0;                                     // of those that fight, at full strength
    int origin = -1;                                            // the square it was on when the war began; there its groups have
    std::shared_ptr<const std::vector<battlefield::Works::At>> concrete;       // the fortified lines of its country
    std::shared_ptr<const std::vector<battlefield::Layout::Ring>> rings;       // and its old forts
    bool garrison = false;                                      // of a line longer than any battle: `stations` along it
    std::vector<battlefield::Quarter> quarters;                 // its barracks, and which of them each group lives in: [group], -1 for whoever does not exist in peace
    std::vector<int> lodges;
    std::vector<battlefield::Layout::Rest> rests;               // when nobody drills there
    std::vector<Station> stations;                              // the places they had in history, as far as they are known: [group], or empty
};
Roll unfold(const battlefield::Layout& l, const campaign::Campaign& c, int unit, std::vector<std::string>& notes);

// ---- Where they are ------------------------------------------------------------------------------------------
class Division {
public:
    // Takes what it needs from the war; hear() when an hour has passed there.
    Division(Chart& chart, std::shared_ptr<const campaign::Ground> ground, Roll roll, const campaign::Unit& u);
    void hear(const campaign::Unit& u);
    int until(int hour) const { return hour * 60 + 59 + lag_; } // the last minute for which the war's state at this hour is enough
    void to(int minute);                                        // forwards; the first call may name any minute
    int minute() const { return minute_; }
    struct Body {
        Point at, face{1, 0};
        bool here = true, moving = false, settled = false;      // here: false on a train, or not in the field; settled: in its place
        bool column = false;                                    // marches with the others, or halts on the road
        float out = 1;                                          // in its garrison: the share of its men who are out of doors with it; whoever works in the yard is not counted
        bool drill = false;                                     // an exercise: it goes forward as if there were an enemy
        int men = -1;                                           // as many as a battle left it, until it has been made up again; -1: by the division's strength
    };
    const std::vector<Body>& bodies() const { return now_; }
    const Roll& roll() const { return roll_; }
    const std::vector<double>& columns() const { return long_; }       // metres of road each of its columns takes
    const campaign::Unit& unit() const { return unit_; }
    double homeX() const { return ground_->mapX(std::max(0, unit_.cell)); }
    double homeY() const { return ground_->mapY(std::max(0, unit_.cell)); }
    const campaign::Post& post() const { return post_; }        // what it is about at that minute
    void ahead(int company, double metres, std::vector<Point>& out) const;      // the way it goes on, from where it is
    // The places of its battalions and companies when it stands: `centres` one for each group.
    static void places(Chart& chart, const campaign::Ground& g, const Roll& r, const campaign::Post& p, std::vector<Point>& companies, std::vector<Point>& centres, std::vector<Point>& faces);

private:
    // column: marches with the others once it has come to the road, at `enter` along it. wait: minutes before it sets out.
    struct Walker { std::shared_ptr<const Way> way; double gone = 0, enter = 0; int wait = 0; bool column = false; int since = -1; };      // since: when it set out, or was last where it should be
    struct Lane {                                               // one of the roads it marches on
        std::vector<int> cells, which;                          // squares, and which crossroads of each: see crossing()
        std::vector<std::shared_ptr<const Way>> legs;           // between them
        std::vector<double> at;                                 // where each crossroads lies along it
        Point point(double s, Point* heading = nullptr) const;
        double nearest(Point q, double from, double to) const;
    };
    void begin(int minute);
    void routine(int minute);                                   // a day in the garrison: barracks.cpp
    void plan(int hour);
    void step(int minute);
    void see();
    void send(int company, Point to, int wait);
    void join(int company);                                     // to the road, from where it is
    void march(const campaign::Post& p);                        // the roads
    Point crossing(int cell, int which);
    double along(const Lane& l, const campaign::Post& p) const;
    const campaign::Post& postAt(int hour) const;

    Chart& chart_;
    std::shared_ptr<const campaign::Ground> ground_;
    Roll roll_;
    campaign::Unit unit_;
    int lag_ = 0, minute_ = -1, hour_ = -1, since_ = 0;         // since: when the present task began
    campaign::Post post_;
    int hold_ = -1;                                             // until this minute they stay where a battle left them
    std::vector<Body> now_;
    std::vector<Point> faces_;                                  // of each company in its place
    std::vector<Walker> walk_;
    std::vector<Lane> lanes_;
    std::vector<int> lane_;                                     // of each company
    std::vector<double> long_;
    std::vector<double> behind_;                                // metres behind the head of its column
    // The day in the garrison the companies were last given their tasks for, and what each does: leaves with the minute, goes this way, and is on the road back from then on.
    struct Outing { int leave = -1, back = -1; std::shared_ptr<const Way> way; };
    bool arrives_ = false;                                      // those on their way come from elsewhere, and are seen when they have come
    int outDay_ = -(1 << 20);
    std::vector<Outing> outings_;
    std::vector<Point> home_;                                   // where each falls in
    std::vector<Point> today_, front_;                          // the same for this day: before its house, or before its tents
    std::vector<double> from_, to_;                             // where each lane's head is when the hour begins and ends
};

// The vehicles that run in a company of lent tanks, kind by kind, when it has fewer than it should.
void running(const Company& e, int16_t (&n)[sim::kKinds]);
// Before the houses of a barracks: the place of its n-th company.
Point before(const Chart::Yard& y, int n);
// And before the head of its regiment's camp: battalion 0 to 2, company 0 to 3. In both the head of the camp is ahead.
Point tented(const Chart::Yard& camp, int battalion, int company);
// The camp of the battalion that has this barracks: that of its regiment's first one.
Chart::Yard campOf(Chart& chart, const std::vector<battlefield::Quarter>& all, const battlefield::Quarter& q);

// ---- By rail -------------------------------------------------------------------------------------------------
// A division takes some sixty trains, one every half hour. The theatre has the first of them; the others follow on the line it
// has come, and go on arriving while it gets off. While it gets on, one stands in the station.
struct Train { int number = 0; std::shared_ptr<const Way> line; double before = 0, now = 0; };          // where along it the engine is at the minute asked for, and at the next
std::vector<Train> trains(Chart& chart, const campaign::Ground& ground, const campaign::Unit& u, int minute);

// ---- Into a battle -------------------------------------------------------------------------------------------
struct Aim { bool attacks = false; double x = 0, y = 0; sim::Side side = sim::Side::Germany; };        // map metres: the foe, or the goal
// Gives a company at `at` that has dug in there the works of concrete and the wire that are there: for a battle, and for those one only sees.
void behindWalls(sim::Company& m, const Roll& r, bool fortress, const Group& o, Point at);

// Appends the division's battalions, companies and headquarters to a battle that is being made or has long been running, at
// minute b.tick, where they are then, and the troops its corps and army have lent it, a share for each. Whoever is outside
// the battle's ground comes in at the edge.
std::vector<battlefield::Share> put(Chart& chart, sim::Battle& b, const scenario::Scene& at, const campaign::Campaign& c, const battlefield::Layout& l, int unit, const Aim& aim, std::vector<std::string>& notes);
// The same in two steps, for whoever has to know where they are before he can cut the ground: extent(muster(...)), then put().
Division muster(Chart& chart, const campaign::Campaign& c, const battlefield::Layout& l, int unit, int minute, std::vector<std::string>& notes);
std::vector<battlefield::Share> put(Chart& chart, sim::Battle& b, const scenario::Scene& at, const campaign::Campaign& c, const Division& d, int unit, const Aim& aim);
// A battle made by hand knows nothing of numbers: its companies are taken for the first of their kind in their division, Share::numbers says which.
void recognise(battlefield::Tie& t, const campaign::Campaign& c, const battlefield::Layout& l, const sim::Battle& b);
// When a battle ends: its companies stay where it left them, until the war sends them on. Writes Unit::stood; call it before Campaign::close().
void leave(campaign::Campaign& c, const battlefield::Layout& l, const battlefield::Tie& t, const sim::Battle& b);
// Where its companies are at a minute, from corner to corner, for choosing the ground of a battle: whoever is outside it when
// put() is called appears at its edge, and that can be seen.
struct Extent { double x0, y0, x1, y1; };
Extent extent(const Division& d);
}  // namespace deploy
