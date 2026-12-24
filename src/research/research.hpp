// What each country's laboratories and works develop, and how its army fights: docs/research.md. A library of its own: whole numbers, no map, no clock, and no files but
// data/research (load.cpp). One step is one day. history.tsv is the weight: whoever is not led follows it, with the luck of his trials; whoever is led has teams of his own beside it.
// What it changes is said against history (edge()): 1000 is what the country had on that day then. Chance is a function of seed, country, programme and try.
#pragma once
#include "calendar.hpp"
#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace research {
enum Field : uint8_t { Tanks, Guns, Aircraft, Ships, Radio, Home, kFields };
extern const char* const kFieldId[kFields];
// Where a programme or a way to fight is felt. The campaign says where each one goes: src/campaign/lab.cpp.
enum Measure : uint8_t { Tank, AntiTank, Artillery, Foot, Fighter, Bomber, Warning, Submarine, Escort, Ship, Read, Talk, Heal, Bridge, TankWorks, PlaneWorks, ShipWorks, Fuel, Rubber,
    Together, Spread, Pursue, SetPiece, QuickFire, Stand, Spare, Step, Orders, Sweep, Cover, Support, Rails, Convoy, Hunt, kMeasures };
extern const char* const kMeasureId[kMeasures];
enum Arm : uint8_t { Armour, Guns_, Defence, Command, Fighters, Bombers, Sea, kArms };
extern const char* const kArmId[kArms];
constexpr int kStages = 4;                      // drawing board, prototype, trials, production line
constexpr int kStage[kStages] = {300, 550, 750, 1000};          // thousandths of the work at the end of each. Ours
constexpr int kReach = 300, kMends = 240;       // days until a model has reached the troops; until its faults are mended. Ours

struct Gain { Measure what; int by; };
struct Facts {                                  // what a model can do; 0: not said
    int pierce[3] = {}, front = 0, road = 0, close = 0, from = 0;       // plate at 100, 500 and 1000 m; armour; a charge thrown or fired from so many metres
    int speed = 0, reach = 0, bombs = 0, range = 0, sees = 0, rate = 0;          // range in hundreds of metres
};
struct Programme {
    std::string id, name, line, tells, sketch, wrong;
    Field field = Tanks;
    int days = 0, risk = 0, ripe = 0;           // of one team; thousandths; the day before which what it is made of does not exist
    std::vector<int> needs, after;              // after: those that need it
    std::vector<Gain> gives;
    std::string shop;                           // of the economy, and thousandths of its floor for one team from the prototype on
    int takes = 0;
    int own = -1;                               // one that somebody has drawn up himself (src/arsenal): the country whose it is. These stand behind all others, for this war alone
    Facts facts;                                // of such a one; the others' are in their rows
    std::vector<std::string> designs;
};
struct Row {                                    // of history.tsv
    int country = 0, programme = 0, begun = 0, ready = 0;
    std::string title, who, source, confidence, truth;
    std::vector<std::string> designs;
    Facts facts;
    int faults = 0;                             // it went to the troops in a hurry then too
    bool gift = false;                          // it began with what another country gave: lend()
};
struct Country {
    std::string id, name;
    int war = 1 << 20, until = 1 << 20;
    std::vector<std::pair<int, int>> teams;
    bool away = false, closed = false;           // beyond the map; no foreigner hears of what is tried out there
    std::vector<std::pair<int, int>> friends;   // country, from which day on
};
struct Way { std::string id, name, line, tells; Arm arm = Armour; int days = 0, needs = -1; std::vector<Gain> gives; };
struct Habit { int country = 0, way = 0, from = 0, learnt = 0; };
struct Data {
    std::vector<Programme> programmes;
    std::vector<Row> rows;                      // by country, then by day of beginning
    std::vector<Country> countries;
    std::vector<Way> ways;
    std::vector<Habit> habits;                  // by country and day
    std::vector<int> row;                       // [country * programmes + programme]; -1
    int programme(std::string_view id) const;
    int country(std::string_view id) const;
    int way(std::string_view id) const;
    int tables = 0;                             // so many programmes are of the files
    void own(const std::vector<Programme>& all);               // these, and no others, behind them
    const Row* of(int c, int p) const { const int r = row[size_t(c) * programmes.size() + size_t(p)]; return r < 0 ? nullptr : &rows[size_t(r)]; }
};
bool load(const std::string& folder, Data& d, std::string& error);

// The world as the campaign has it, once a day. Bits are countries of Data.
struct World {
    struct Side { bool war = false, gone = false; uint32_t friends = 0, foes = 0, meets = 0; int losses = 0, bread = 100, petrol = 999; };     // meets: enemies whose troops stand before ours; losses: men in ten thousand, yesterday; bread: per cent of what its people need, petrol: days in store, where books are kept
    std::vector<Side> of;
    int day = 0;
};

enum class Pace : uint8_t { Careful, Steady, Hurried };
struct Run {                                    // a programme on its way
    int32_t programme = 0, begun = 0;
    int64_t work = 0, need = 0;                 // thousandths of a team's day
    uint8_t plan = 0, teams = 0;                // the ministries' own people are at it; teams of his
    Pace pace = Pace::Steady;
    uint8_t tried = 0, passed = 0, asks = 0;    // trials so far; it is through them; they failed and he has not said what now
    int32_t still = 0, faults = 0, since = 0;   // days its team still needs to find its way in; thousandths that it will take to the troops; the day it asked
    int32_t help = 0;                           // thousandths of the work that others have saved us
};
struct Have { int32_t programme = 0, day = 0, faults = 0; };
struct Learning { int8_t way = -1, old = -1; uint8_t own = 0, drill = 1; int32_t learnt = 1000000; };          // millionths; own: he has decided here, history no longer does
struct Heard { int32_t country = 0, programme = 0, day = 0; };
struct Event { enum What : uint8_t { Ready, Failed, Sent, Told, Learnt, Lent } what = Ready; int32_t day = 0, country = 0, programme = 0, number = 0, number2 = 0, tried = 0; uint32_t serial = 0; };       // Sent: it went to the troops with its faults; Told: of another country's; Lent: a friend or a wreck has saved us work; Learnt: programme is a way; number2: his own teams were at it; tried: trials that had failed before

enum class Can : uint8_t { Has, Runs, Asks, Begin, Needs, Teams };       // Needs: another one first; Teams: none is free
struct Span { int first = 0, last = 0; };
struct Proposal {                               // what his staff would begin
    int programme = -1;
    enum Why : uint8_t { Pierce, Armour, Speed, Boats, Night, Blind, Wounded, Orders, Usual, Bread, Lice, Petrol } why = Usual;
    int theirs = 0, ours = 0, whose = -1, by = -1;      // the two numbers of the reason; the country, and its programme
};

class Research {
public:
    std::shared_ptr<const Data> data;
    bool luck = true;                           // off: every trial goes as in history. For tests
    int32_t led = -1;                           // the country that somebody plays
    std::vector<std::vector<int>> built;        // [country][programme]: thousandths of its kind that the troops have of it, where books are kept; -1 or empty: nobody counts. The campaign says so every day

    explicit operator bool() const { return data != nullptr; }
    void begin(std::shared_ptr<const Data> d, int day, uint64_t seed);
    void step(const World& w);                  // one day
    int today() const { return day_; }

    // What he can do. All of it for the country that is led.
    bool start(int p);                          // with one team
    bool team(int p, int by);                   // one more or one fewer
    void pace(int p, Pace x);
    void drop(int p);                           // no more people for it, neither his nor the ministries'
    void answer(int p, int what);               // of trials that failed: 0 to the drawing board, 1 to the troops as it is, 2 give it up
    void take(int way);                         // the army is to learn it
    void drill(Arm a, int how);                 // 0 few exercises, 1 the usual, 2 many
    void renumber(int from, int by);            // programmes from that one on have moved by so many places: a file written with other tables
    void handBack();                            // the ministries do it all by themselves again; what runs goes on
    bool touched() const { return touched_ != 0; }
    void spur(int c, int p, int saved);         // its government gives a programme people and money: so many thousandths of the work that is left are saved, below 0: added. It is begun if it can be and is not
    void lend(int c, int p);                    // another country gives what it knows: what is a gift in history.tsv goes as in history from now on

    // To read.
    const std::vector<Run>& runs(int c) const { return at(c).runs; }
    const std::vector<Have>& haves(int c) const { return at(c).have; }
    const Run* run(int c, int p) const { for (auto& r : at(c).runs) if (r.programme == p) return &r; return nullptr; }
    const Have* has(int c, int p) const { for (auto& h : at(c).have) if (h.programme == p) return &h; return nullptr; }
    int teams(int c) const;                     // that he can lead
    int busy(int c) const { int n = 0; for (auto& r : at(c).runs) n += r.teams; return n; }
    Can can(int c, int p) const;
    int lacking(int c, int p) const;            // the first programme it needs and has not; -1
    int early(int c, int p, int day) const;     // days before its time
    int planned(int c, int p) const;            // the day on which the ministries mean to begin it; -1
    Span span(int c, int p, int more = 0) const;       // when it will be ready: of one that runs, or if it is begun today; more: teams on top of those it has
    Span planSpan(int c, int p) const;          // of one the ministries will begin later
    int stage(const Run& r) const;
    int risk(int c, int p, Pace x) const;       // thousandths, of the next trials
    int slower(int c, int more = 0) const;      // thousandths of the usual speed at which the ministries' own programmes go on
    int helped(int c, int p, int& by) const;    // thousandths of the work somebody saves us; by: whose
    bool dropped(int c, int p) const { auto& v = at(c).dropped; return std::find(v.begin(), v.end(), p) != v.end(); }
    const Learning& learning(int c, Arm a) const { return at(c).arms[a]; }
    int learnt(int c, Arm a) const { return int(at(c).arms[a].learnt / 1000); }          // thousandths
    int learnDays(int c, Arm a) const;          // until it can do it
    const std::vector<Heard>& heard() const { return heard_; }
    bool knows(int o, int p) const { return std::any_of(heard_.begin(), heard_.end(), [&](auto& h) { return h.country == o && h.programme == p; }); }
    std::vector<Proposal> proposals() const;    // two or three, the most pressing first
    enum Key { Pierces, Front, Speed, Reach, Bombs };
    int best(int c, Key k, int field = -1, bool rumours = false) const;        // the programme of the model it has that does most; -1. rumours: what is being tried out counts too, as far as one hears of it
    const Facts& facts(int c, int p) const;     // of its own model; where history has none, of the first anybody made
    static int does(const Facts& f, Key k) { return k == Pierces ? f.pierce[1] : k == Front ? f.front : k == Speed ? f.speed : k == Reach ? f.reach : f.bombs; }
    bool friends(int a, int b) const;
    bool foes(int a, int b) const { return size_t(a) < world_.of.size() && (world_.of[size_t(a)].foes >> b & 1); }
    bool rumour(int o, int p) const { const Run* r = run(o, p); return r && stage(*r) >= 2 && !secret(p) && !data->countries[size_t(o)].closed && roll(o, p, 7) < 600; }
    bool secret(int p) const { for (auto& g : data->programmes[size_t(p)].gives) if (g.what == Read) return true; return false; }       // whoever reads a cipher tells nobody but his friends
    int later(int c, int p, int more) const;    // days by which one of the ministries' programmes comes later if so many more teams are taken from them
    int edge(int c, Measure m) const { return size_t(c * kMeasures + m) < edge_.size() ? edge_[size_t(c * kMeasures + m)] : 1000; }
    int takes(int c, std::string_view shop) const;               // thousandths of that floor beyond what history's programmes took on this day
    int due(int c, int p) const;                // the day on which it was ready, or will be if nothing goes wrong; 1 << 20: nobody is at it. Not to be shown: span() is what the staff knows
    int value(int c, Measure m) const;          // of today: 1000 and what it has
    int then(int c, Measure m) const;           // the same as history had it
    std::vector<Event> events;                  // the last of them, for the country that is led; in no file
    uint32_t told = 0;                          // the serial number of the last

    static int metres(const int (&pierce)[3], int front);       // from how far a gun goes through such a plate; 0: not at all
    std::string title(int c, int p) const;      // "Panther", or the programme's own name
    template <class A> void visit(A& a);
    bool sound() const;
    uint64_t hash() const;
    int32_t beyond = 0;                         // so many programmes more than the tables have may be named by a file until they have been read from it too

private:
    struct Desk {
        std::vector<Run> runs;
        std::vector<Have> have;
        std::vector<int32_t> dropped;
        Learning arms[kArms];
        int32_t ahead = 0;                      // thirds of a day by which war has pushed its plan forward, or peace kept it back
        int32_t next = 0;                       // the first of its rows that is not begun
    };
    const Desk& at(int c) const { return desks_[size_t(c)]; }
    Desk& at(int c) { return desks_[size_t(c)]; }
    uint32_t roll(int c, int p, int what) const;       // 0 to 999
    int64_t need(int c, int p, int day, bool plan) const;       // the work it takes, luck included
    static int64_t again(int64_t need);
    static int speed(int people) { return people <= 0 ? 0 : people == 1 ? 1000 : people == 2 ? 1600 : 2000 + (people - 3) * 200; }        // more people do not do it in half the time. Ours
    static int pace(Pace x) { return x == Pace::Careful ? 800 : x == Pace::Steady ? 1000 : 1350; }
    int gain(const Desk& d, const Have& h, int c, const Gain& g) const;
    void goes(int c, Run& r);                   // the trials
    void tell(Event e) { e.serial = ++told, events.push_back(e); if (events.size() > 64) events.erase(events.begin()); }
    void ready(int c, Run& r);
    void habits(int c, const World::Side& s);
    void listen(const World& w);
    void weigh();                               // edge_
    int plans(int c) const { int n = 0; for (auto& r : at(c).runs) n += r.plan; return n; }
    int people(int c, int day) const;           // how many programmes its laboratories carried in history: the most of the last two years
    static int waySum(const Data& d, int way, Measure m, int learnt, bool half);

    int32_t day_ = 0;
    uint64_t seed_ = 0;
    uint8_t touched_ = 0;
    std::vector<Desk> desks_;
    std::vector<Heard> heard_;
    World world_;                               // of yesterday: not saved, the campaign shows it again
    std::vector<int32_t> edge_;
};

// A is a writer or a reader with number(): the campaign's, src/campaign/save.cpp.
template <class A> void Research::visit(A& a) {
    auto list = [&](auto& v, auto each) { auto n = uint32_t(v.size()); a.number(n); if (n > 100000) { a.ok = false; return; } v.resize(n); for (auto& e : v) each(e); };
    auto all = [&](auto&... v) { (a.number(v), ...); };
    all(day_, seed_, touched_, led);
    list(desks_, [&](Desk& d) {
        list(d.runs, [&](Run& r) { all(r.programme, r.begun, r.work, r.need, r.plan, r.teams, r.pace, r.tried, r.passed, r.asks, r.still, r.faults, r.since, r.help); });
        list(d.have, [&](Have& h) { all(h.programme, h.day, h.faults); });
        list(d.dropped, [&](int32_t& p) { all(p); });
        for (Learning& l : d.arms) all(l.way, l.old, l.own, l.drill, l.learnt);
        all(d.ahead, d.next);
    });
    list(heard_, [&](Heard& h) { all(h.country, h.programme, h.day); });
    list(edge_, [&](int32_t& e) { all(e); });                   // as it was reckoned in that night: what was built since is not in it yet
    if constexpr (A::reading) a.ok = a.ok && sound();
}
}  // namespace research
