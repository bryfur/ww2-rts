// The battle simulation. One tick is one game minute. No graphics, no files, no clocks: the same orders and seed
// always give the same battle. Rules are described in docs/design.md, sections 5 to 7.
#pragma once
#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace sim {

// ---- What things are ------------------------------------------------------------------------------------------
enum class Side : uint8_t { Germany, Poland };
enum class Branch : uint8_t { Rifle, Cavalry, MotorRifle, MachineGun, AntiTank, Artillery, Tank, ArmouredCar, Tankette, Engineer, Train, AntiAir };

struct Weapon {
    const char* name;
    int range;                      // metres
    float soft;                     // men hit per weapon per minute, lying in the open at a third of the range
    float noise;                    // how much it keeps heads down, against its killing power
    float shots;                    // aimed rounds a minute at armour
    float hit500;                   // chance to hit a tank at 500 m
    float pierce100, pierce500, pierce1000;     // millimetres
    bool indirect;                  // can fire at what others see
    int minutes;                    // ammunition, in minutes of full fire
    int least;                      // nearer than this it cannot fire over a hill
    bool smoke;                     // has smoke shells
    float shell = 0;                // kilograms of what it throws; 0: bullets, or not known
    float calibre = 0, speed = 0;   // millimetres; metres a second at the muzzle; 0: not known
    float airRange = 0, air = 0;    // metres; aircraft one gun brings down in a minute of fire within it
    float rate = 0;                 // rounds a minute at a good target; small arms only, and only for rounds()
};
struct Vehicle { const char* name; float front, side; int road, cross, crew, weapon, gun; float tonnes = 0; const char* like = nullptr; };      // km/h; -1 for no gun; tonnes 0: not known; like: the vehicle whose model is drawn for it, if it has none of its own

// Of the men a minute's fire would hit if it all went where it was meant to, so many are really hit; the rest is noise, and
// that they fear. Fitted to what divisions lost in a day of fighting in 1939: a few men in a hundred.
constexpr float kBlood = 0.5f;

constexpr int kGroups = 4, kKinds = 3;
enum class Usual : uint8_t { No, Rifle, Gun, Tank };              // the common one of its nation, for guesses about an unknown enemy
struct CompanyType {
    const char* name;
    const char* nation;
    Branch branch;
    int men;
    struct { int weapon, count; } group[kGroups];               // weapon -1: none
    struct { int vehicle, count; } vehicles[kKinds];            // vehicle -1: none
    int march, assault;                                          // metres a minute out of contact and in it
    Usual usual;
};
extern const Weapon* weapons;                                   // from data/oob: see data.cpp
extern const Vehicle* vehicles;
extern const CompanyType* types;
int typeByName(const char* name);
int typeCount();
int weaponCount();
int usualType(const char* nation, Usual what);                  // -1 if the tables name none
// A vehicle that no table has (src/campaign/arsenal.cpp), with its gun, behind all others; and for each company of tanks of that nation one more, "light tank company, NAME", in which it takes the place of the
// vehicle there is most of. A name that is there already gets these numbers. What stands in the tables stays where it is, so battles that are fought meanwhile notice nothing.
void equip(const Vehicle& v, const Weapon& gun, const std::string& nation);
int typeWith(int type, const std::string& vehicle);             // the company like that one with this vehicle; -1: there is none
// Other tables than those built in, before any battle is made. Nothing changes if they are wrong.
bool define(const std::string& weaponsTsv, const std::string& vehiclesTsv, const std::string& companiesTsv, std::string& error);

// ---- The ground -----------------------------------------------------------------------------------------------
enum Cover : uint8_t { Open, Wood, Buildings, Water };
enum Edge : uint8_t { None, Bank, Crossing };                   // a railway bank or cutting, and ways through it

// A large array that copies of a battle share until one of them writes to it. The ground does not change every minute.
template <class T> class Shared {
public:
    void assign(size_t n, T v) { data_ = std::make_shared<T[]>(n, v), n_ = n; }
    size_t size() const { return n_; }
    bool empty() const { return !n_; }
    const T& operator[](size_t i) const { return data_[i]; }
    T& operator[](size_t i) {
        if (data_.use_count() > 1) { auto d = std::make_shared<T[]>(n_); std::copy_n(data_.get(), n_, d.get()), data_ = std::move(d); }
        return data_[i];
    }
private:
    std::shared_ptr<T[]> data_;
    size_t n_ = 0;
};

// Numbers of regions, a square each: in 16 bits, for hardly any ground has more than some hundred; in 32 where they do not fit.
class Regions {
public:
    void assign(const std::vector<int32_t>& v, int32_t most) {
        small_ = {}, large_ = {}, most_ = most;
        if (most <= 0xffff) { small_.assign(v.size(), 0); uint16_t* o = v.empty() ? nullptr : &small_[0]; for (size_t i = 0; i < v.size(); ++i) o[i] = uint16_t(v[i]); }
        else { large_.assign(v.size(), 0); int32_t* o = &large_[0]; for (size_t i = 0; i < v.size(); ++i) o[i] = v[i]; }
    }
    int32_t most() const { return most_; }
    int32_t operator[](size_t i) const { return large_.empty() ? int32_t(small_[i]) : large_[i]; }
private:
    Shared<uint16_t> small_;
    Shared<int32_t> large_;
    int32_t most_ = 0;
};

// Who wants to pass, and whom a bridge lets over. Light: vehicles up to ten tonnes, or whose weight nobody knows. Whoever carries Heavy carries all.
enum class Mover : uint8_t { Men, Light, Heavy, kMovers };
enum class Carry : uint8_t { None, Men, Light, All };
inline bool carries(Carry c, Mover m) { return int(c) > int(m); }

struct Ground {
    int w = 0, h = 0, cell = 32;                                // cells; metres
    Shared<int16_t> height;                                     // decimetres
    Shared<uint8_t> cover, edge;
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    size_t at(int x, int y) const { return size_t(y) * size_t(w) + size_t(x); }
    Cover coverAt(int32_t x, int32_t y) const;                  // metres
    // Share (0..1) of a company 240 m wide at b that can be seen from a.
    float sight(int32_t ax, int32_t ay, int32_t bx, int32_t by) const;
    float view(int32_t ax, int32_t ay, int32_t bx, int32_t by) const;       // the same from cell to cell, remembered
    // The cheapest way, as x y pairs in metres, next last. If there is none, as near as one can get, and false.
    bool passes(int32_t x, int32_t y, Mover who) const;         // is there a way for him over this place, metres? After prepare()
    bool path(int32_t x0, int32_t y0, int32_t x1, int32_t y1, Mover who, std::vector<int32_t>& out) const;
    bool gap(int32_t x, int32_t y) const;                       // at a way through a bank or over a river
    const std::vector<std::pair<int32_t, int32_t>>& ways() const { return ways_; }     // the middle of every crossing, metres
    struct Load { int32_t x, y; Carry carry; };
    std::vector<Load> loads;                                    // what crossings carry, by a point in the middle; one that is not here carries all. Given before prepare()
    void prepare();                                             // after the cells or the loads were changed; the battle does it once by itself
    // What this way of ways() carries from now on: a bridge is blown, or mended. Between two minutes; it takes well under a millisecond.
    void carry(size_t way, Carry c);
    Carry carried(size_t way) const { return carry_[way]; }
    bool prepared() const { return !cost_[0].empty(); }
    uint32_t stamp() const { return stamp_; }                   // the same number, the same ground
private:
    uint32_t stamp_ = 0;
    std::vector<std::pair<int32_t, int32_t>> ways_;
    std::vector<Carry> carry_;                                  // of each
    static constexpr int S = 2;                                 // ways are looked for over squares of S x S cells
    bool line(int32_t ax, int32_t ay, int32_t bx, int32_t by) const;
    bool search(int start, int goal, Mover who, std::vector<int32_t>& out) const;
    int squareCost(int x, int y, bool vehicle, bool shut = false) const;       // shut: its crossings carry nobody
    void regions(const Shared<uint8_t>& cost, Regions& out, bool vehicle) const;
    static constexpr size_t kMovers = size_t(Mover::kMovers);
    Shared<uint8_t> cost_[kMovers], gap_;                       // cost of a square by who goes, 255 for no way; near a crossing
    // Squares with the same number can reach each other without using any crossing: men, and vehicles. 0: a crossing, or no way.
    Regions side_[2];
    // The crossings' own squares, in order, and which way each belongs to: a square may be part of two.
    struct Part { int32_t square; int32_t way; };
    std::shared_ptr<const std::vector<Part>> parts_;
    std::shared_ptr<const std::vector<int32_t>> squares_;
    // Which sides the crossings join for whom: a number for each side, and for each of squares_; the same number, and there is a way.
    struct Links { std::vector<int32_t> side, square; };
    std::shared_ptr<const Links> links_[kMovers];
    uint32_t waysStamp_ = 0;                                   // another one after every change of what crossings carry
    static size_t kind(Mover who) { return who != Mover::Men; }
    int32_t region(Mover who, size_t square) const;
    void open(Mover who);                                       // costs of the crossings' squares, by carry_
    void link(Mover who);
};

// ---- Orders ---------------------------------------------------------------------------------------------------
enum class Order : uint8_t { Hold, Move, Assault, FallBack };
enum class Mission : uint8_t { Hold, Attack, Reserve, Support, Scout, Withdraw };

struct Task {                                                   // one line of a plan
    int start;                                                  // tick; for an attack, when it goes in
    Mission mission;
    int32_t x, y;                                               // objective, or centre of the position
    int32_t fromX, fromY;                                       // where an attack forms up
    int width;                                                  // metres
    int end;                                                    // give up after this tick
    bool go = false;                                            // march there, even if it is a reserve or the first line
    int by = -1;                                                // the headquarters that ordered it; -1: a script or the player
    int limit = 0;                                              // break the attack off when so many of a hundred are lost; 0: go on
    bool called = false;                                        // an attack for which the guns had no time to prepare: they fire only at what is seen
    bool his = false;                                           // the player's word to a staff: no plan of the staff's touches it until it is done (Battle::told)
    bool home = false;                                          // back to its own place after it, whatever came of what was before
    bool operator==(const Task&) const = default;
};
struct Trigger { int32_t x, y; int reach; Task then; bool used = false; };     // enemy this close to a point: do that

struct Cue {                                                    // a line of a plan that waits for something: player.cpp
    enum When : uint8_t { Enemy, Taken, Stopped } when = Enemy; // an enemy near a point; a battalion takes its objective, or is thrown back
    int32_t x = 0, y = 0;
    int reach = 500, battalion = -1;
    Task then{};                                                // its end is how long it may take
    int since = -1;                                             // counts from here on; -1: from when it reaches the battalion
    bool used = false;
    bool operator==(const Cue&) const = default;
};

struct Battalion {                                              // or a regiment's group; the lowest headquarters
    std::string name;
    Side side;
    std::vector<int> companies;
    std::vector<Task> plan;
    std::vector<Trigger> triggers;
    int32_t rallyX = 0, rallyY = 0;
    int delay = 15;                                             // minutes from decision to movement
    // How the current task goes
    int task = -1, phase = 0, since = 0, tries = 0, heart = 0, began = 0;    // began: men when the attack went in; heart: mean cohesion when the objective was taken
    int32_t faceX = 0, faceY = 0;                               // towards the enemy
    std::vector<Cue> cues;
    int taken = -1, stopped = -1;                               // when it last took an objective, or was thrown back
    int hq = -1;                                                // the headquarters above
    int wake = 0;                                               // out of contact: when to look again
    bool held = false;                                          // the player has given it a plan: headquarters plan around it
    std::vector<Task> coming;                                   // a new plan on its way down, and when it gets here
    std::vector<Cue> comingCues;
    int arrives = -1;
};

// Shells asked for: high explosive, or smoke to blind whoever stands behind it. Batteries in range see to it.
struct FireTask { Side side; int start, end; int32_t x, y; bool smoke = false; int by = -1; bool his = false, firm = false; };       // by: the headquarters that asked for it; his: the player did, and nobody but he takes it away; firm, or his: the batteries fire there and answer nobody else
// Dive bombers over a point at a certain minute.
struct Strike {                                                  // a raid of dive bombers
    Side side; int tick; int32_t x, y; int aircraft;            // where they were sent; once they have picked their mark, that
    bool picked = false;                                        // they pick it so long before they drop, and what has moved away since is missed
    int32_t sentX = 0, sentY = 0;                               // and then where they had been sent, so that whoever drew them coming knows them again
    static constexpr int kPicks = 10;                           // minutes
};
struct Downed { Side side; int tick; int32_t x, y; int aircraft; };                  // shot down over this place

// ---- Higher headquarters ----------------------------------------------------------------------------------------
// What a headquarters believes stands somewhere before anyone has seen it.
struct Guess { int type; int32_t x, y; int dug; bool dropped = false; };
struct Line { int32_t x0, y0, x1, y1; };                        // metres
struct Option {                                                 // one plan the staff has thought about
    std::string name;
    std::vector<std::pair<int, Task>> tasks;                    // battalion, what it does
    std::vector<FireTask> fires;
    float quick = 0, score = 0;                                 // by rule of thumb; by playing it through on the map
    int games = 0;                                              // times played through
    int start = 0;                                              // when its first attack goes in
    float price = 0;                                            // of giving something up for it: a reserve, a prepared position
};
// What a battalion in hand could be used for this minute, and who would go: reserve.cpp.
struct Chance {
    enum Kind : uint8_t { None, Spent, Gap, Close } kind = None;       // at him while he lies stopped; at him where nobody of ours stands any more; there, to hold
    bool dug = false;                                           // Spent: not stopped in the open, but pinned in his holes
    int32_t x = 0, y = 0;                                       // metres
    std::vector<int> who;                                       // battalions
    int at = 0;                                                 // when they can be there
};
struct Sent { int battalion = -1; bool attacks = false; int at = 0; };         // -1: nobody could go
class Battle;
struct Study {                                                  // a plan being played through on the staff's map
    std::shared_ptr<const Battle> base, before;                 // what was believed when the staff sat down; as the game began
    std::shared_ptr<Battle> map;
    int option = -1, until = 0, due = 0;                        // due: the tick at which it has to decide
};
struct Headquarters {                                           // of a regiment, brigade or division
    std::string name;
    Side side;
    std::vector<int> battalions;                                // everything below it
    bool automatic = true;                                      // false: somebody else gives the orders
    bool asks = false;                                          // thinks, but leaves the choice to the player: see options
    bool plays = false;                                         // plays its plans through on the map, as one that asks always does; else
                                                                // it decides by rule of thumb, no worse and at no cost. Never set by who is watching
    Mission mission = Mission::Hold;                            // Attack: take the goal. Hold: keep the enemy from it. Withdraw: hold until `start`, then go there
    int32_t goalX = 0, goalY = 0;
    int start = 0, end = 0;                                     // when it may begin, when it must be done
    int delay = 45;                                             // minutes from a decision to the battalions' orders
    std::vector<Line> lines;                                    // positions to hold, the foremost first
    int32_t awayX = 0, awayY = 0;                               // where to go after the end; 0 0: stay
    std::vector<Guess> guesses;
    // At work
    std::vector<Option> options;                                // the last ones considered, the chosen one first when done
    enum Step : uint8_t { Watching, Weighing, Telling, Leaving } step = Watching;     // Telling: the orders are on their way down
    Study study;
    int line = 0, look = 0, decided = -1, rounds = 0;
    int failed = 0;                                             // attacks in a row that took nothing
    int rest = 0;                                               // no new attack before this minute
    int gunners = -1;                                           // since when they have been working on the next fire plan; -1: from when the staff sits down
    // The day of whoever holds. In the evening he judges it, and if it was a bad one asks the war above for leave to break off in
    // the night; he moves nobody without an answer, which is a Mission::Withdraw. Whoever answers, or says no, sets it to -1.
    int wish = -1;                                              // the minute he asked; -1: he will stay
    int counted = -1, morning = 0, judged = -1;                 // the day of the count, his men that morning, the day last judged
    // What the player has said to it (reserve.cpp); a staff left alone never sets these.
    bool stands = false;                                        // at any cost: no step back, neither by the staff nor by a company that could still slip away
    int calm = 0;                                               // broken off: no attack before this minute, but for what reserves() does
    std::vector<int> kept;                                      // battalions the player keeps in his own hand: neither plan nor reserves() uses them, he is asked
    int quick = 0;                                              // when reserves() looks again
};

// ---- Weather, smoke, and what is left on the field --------------------------------------------------------------
struct Weather {
    int dawn = 290, dusk = 1105;                                // sunrise and sunset, minutes of the day
    int sight = 20000;                                          // metres one can see
    int mist = 0, clears = 0;                                   // metres one can see before dawn mist lifts; when it is gone
    int windX = 0, windY = 0;                                   // metres a minute
    bool flying = true;
};
struct Smoke { int32_t x, y; int radius, until; bool fixed = false; };              // metres, tick
struct Hulk { int32_t x, y; int company, kind, number, since; bool wrecked; };     // decimetres; a tank lying where it was hit

// ---- A company ------------------------------------------------------------------------------------------------
enum class State : uint8_t { Ready, Stalled, Withdrawing, Routed, Gone, Left };      // Left: off this field, alive, and somebody else's concern
// Words called to a company on the spot. They reach it in seconds, change how it does what it is doing, and wear off by
// themselves after ten minutes: it does not have to be released.
enum class Word : uint8_t { None, Halt, Down, Push, FireAt, Smoke, Back };       // Back: to the nearest cover behind it
constexpr int kWordLasts = 10;                                  // minutes

struct Company {
    std::string name;
    uint32_t id = 0;                                            // its own chance: results do not depend on the order of the list
    int type = 0, battalion = -1;
    Side side = Side::Germany;
    int32_t x = 0, y = 0;                                       // decimetres from the ground's south-west corner
    int32_t faceX = 1000, faceY = 0;                            // unit vector, thousandths
    int16_t men = 0, start = 0;
    int16_t arms[kGroups] = {};
    int16_t ammo[kGroups] = {};                                 // minutes of fire left, times ten; falls in every minute of firing
                                                                // of vehicles: 0 for their machine guns, 1 for their guns
    int16_t running[kKinds] = {}, broken[kKinds] = {}, wrecked[kKinds] = {};       // vehicles
    int16_t reserve = 2000;                                     // more ammunition with the column, thousandths of a full load
    int16_t captured = 0;                                       // men taken prisoner, already taken off
    int16_t kills = 0;                                          // vehicles it has put out of action
    int16_t suppression = 0, cohesion = 1000, fatigue = 0, experience = 500, dug = 0;
    int16_t seen = 0;                                           // how well the enemy knows of it: 300 suspected, 600 located
    // What the enemy believes: where it was last seen, when (-1: never), and as what type (-1: only that it is there).
    int32_t knownX = 0, knownY = 0;
    int knownTick = -1, knownAs = -1;
    bool cut = false;                                           // the enemy stands across its way back
    State state = State::Ready;
    Order order = Order::Hold;
    int32_t goalX = 0, goalY = 0;
    int16_t wait = 0;                                           // minutes until the order arrives
    std::vector<int32_t> path;                                  // metres, x y pairs, next last
    int updated = 0;                                            // tick; companies far from any enemy are looked after once an hour
    bool moving = false, fired = false;
    int target = -1;                                            // whom it shot at last, for drawing
    // For drawing, one minute at a time: where a battery put its shells when that was not simply its target. Metres.
    int32_t aimX = 0, aimY = 0;
    bool aimed = false, aimSmoke = false;
    int lost = 0;                                               // men lost in its last minute
    // The minute under way; its own minutes begin at beat id mod 6.
    int8_t press = 0;                                           // sixteenths of suppression
    struct { int16_t lost = 0, machines = 0; int32_t noise = 0, flank = 0; } since;
    Word word = Word::None;
    int wordUntil = 0, wordAt = -1;                             // tick; the company to fire at
    struct { Order order = Order::Hold; int32_t x = 0, y = 0; } resume;      // what it was doing before it was called back, metres
    int8_t candles = 2;                                         // smoke candles left
    struct { Word word = Word::None; int at = -1, target = -1; } call;       // a word on its way; seconds since midnight
    bool under(Word w, int tick) const { return word == w && tick < wordUntil; }
    bool held = false;                                          // under direct orders: its headquarters leaves it alone
    // What it lies in and behind: works.cpp. Worked out from the works it holds, Battle::bunkers, which stay where they are when it marches off.
    // Wire before a mere trench is still its own, and is lost when it leaves.
    int16_t works = 0;                                          // the calibre of which its works stand one hit, in millimetres; 0: a hole in the ground
    int8_t posts = 0;                                           // how many of them it holds
    int16_t wire = 0, mines = 0;                                // before it, thousandths of what was laid
    int8_t knownSize = 0;                                       // how many the enemy took it for when he saw it clearly: tenths of a full company; 0: he has not
    int16_t knownWorks = 0;                                     // what the enemy has seen of them
    int16_t worksX = 0, worksY = 0;                             // where its works look, thousandths; 0 0: all round
    uint64_t work = 0;                                          // of engineers: the work the player has sent them to blow up, by Bunker::id; 0: none
    uint64_t bridge = 0;                                        // of engineers: the bridge at which the player has sent them to lay charges, by Bridge::id; 0: none
    int8_t loud = 0;                                            // of a battery, in keen battles: minutes it has fired from this place, less those it was silent: who fires long is found by ear and by its flashes
    int found = -10000, halted = -10000;                        // the minute the enemy last made out where it is; the minute it last moved
    struct Told { Order order = Order::Hold; int32_t x = 0, y = 0; int at = -1; std::vector<int32_t> path; } told;     // an order on its way: metres, tick
    int vehiclesRunning() const { return running[0] + running[1] + running[2]; }
    bool gone() const { return state >= State::Gone; }           // it takes no more part, lost or not
};

bool armoured(const Company& c);
void shelter(Company& c, int stands, int posts = 0);            // puts it into works that stand one hit of so many millimetres; posts 0: one to every dozen men. The battle builds them round it when it begins
float punch(const Weapon& w);                                   // of what calibre a howitzer's shell would do the same to a wall
Mover moverOf(const Company& c);                                // by the heaviest vehicle that still runs; whoever is not armoured goes as men do
bool crewed(const Company& c);                                  // lives by its guns

struct Event {
    int tick;
    std::string text;
    int battalion = -1, company = -1;                           // whom it is about
    int side = -1;                                              // of a headquarters or aircraft, which are neither; and where, metres
    int32_t x = 0, y = 0;
};

// Fire in the air. A company aims once a minute; what comes of it lands over the beats that follow, so whoever has a volley
// here is firing now, and at whom. Where x, y and spread are set it is laid on a place and not on a company.
struct Volley { int shooter, target, weapon; int32_t men, noise, flank; int left; int32_t x = 0, y = 0; int spread = 0; };      // left: beats
struct Hit { int shooter, target, weapon, kind; bool wrecked; int crew, in; };  // a vehicle about to be put out of action, in so many beats

// A bridge on the ground of a battle. Blown it carries nobody; what else a whole one carries, and whom not, is not reckoned with yet.
struct Bridge {
    enum State : uint8_t { Whole, Prepared, Blown, kStates };
    uint64_t id = 0;                                            // map::Bridge::id: the same in the war and on the map
    int32_t x = 0, y = 0;                                       // its middle, metres
    int32_t length = 0;
    State state = Whole;
    Side by = Side::Germany;                                    // who prepared or blew it
    uint8_t known = 0;                                          // what each side has seen of it: 1 << side, that it is blown; 4 << side, the other's charges on it
    int32_t since = -1;                                         // the minute in which it came to that; -1: as it always was
    int32_t fuse = -1;                                          // prepared: the minute in which it is to go, or as soon after as nobody of theirs is on it; -1: none set
    bool rail = false;
    uint8_t spared = 0;                                         // 1 << side: it is not to go, whoever comes, is that side's order. It binds that side alone, and the other never hears of it
    Carry carry() const { return state == Blown ? Carry::None : Carry::All; }
};
// A work of concrete, brick or logs, with the wire and the mines before it. It belongs to its place: whoever stands there takes it, whoever marches leaves it. works.cpp
struct Bunker {
    enum State : uint8_t { Whole, Prepared, Broken, Blown, kStates };       // Prepared: charges are laid in it
    uint64_t id = 0;                                            // the same in every battle, in the war and on the map: placeId() of where it stands
    int32_t x = 0, y = 0;                                       // metres
    int16_t faceX = 0, faceY = 0;                               // where its loopholes look, thousandths; 0 0: all round
    int16_t stands = 0, built = 0;                              // the calibre of which it stands one hit: now, and when it was new
    int16_t wire = 0, mines = 0;                                // before it, thousandths of what was laid
    State state = Whole;
    Side side = Side::Germany;                                  // whose it is: of whoever was in it last, before that of whoever built it
    Side by = Side::Germany;                                    // who prepared or blew it
    uint8_t spared = 0;                                         // 1 << side: it is not to go, whoever comes, is that side's order; it binds that side alone
    uint8_t known = 0;                                          // a bit for each side that knows that it is gone
    int32_t holder = -1;                                        // the company in it; -1: empty
    int32_t left = -1;                                          // since when it has been empty; -1: as long as anybody knows
    int32_t since = -1;                                         // when it came to its state
    int32_t laid = 0;                                           // charges: thousandths
    bool gone() const { return state >= Broken; }
};
uint64_t placeId(double x, double y);                           // of a place on the map, metres
inline bool byHand(uint64_t id) { return id >> 56 == 0x7f; }     // made for one battle, by shelter(): no place of the map lies so far east
struct Blown { uint64_t id; int when; };                        // for drawing: which, and in which second

// Shelled ground, by cells of 64 m from the ground's corner; only those that were hit. It is remembered for whoever draws the
// field and this count has no effect on the fighting. Where in its cell the n-th shell of a kind fell follows from the cell and n
// (src/physics), so whoever comes later sees the same craters and ruins as whoever watched.
struct Torn {
    static constexpr int kCell = 64;
    enum Kind : uint8_t { Light, Heavy, Huge, Load, kKinds };   // shells up to ten kilograms, up to a hundred, and over; what one dive bomber carries
    int32_t x = 0, y = 0;                                       // may lie outside of the ground, when that was made anew elsewhere
    uint16_t count[kKinds] = {};                                // stops at its greatest number
    int32_t lit = -1;                                           // the tick in which houses here caught fire
};
// Adds the shelled cells of one list to another, moved by so many cells: for battles that come together, and for whoever keeps the war's.
void addTorn(std::vector<Torn>& to, const std::vector<Torn>& from, int dx, int dy);
struct Burst { int shooter, weapon; Torn::Kind kind; int32_t x, y; uint16_t number; int when; };       // for drawing: a shell on its way to that cell, there the how manieth; -1 -1: a load of bombs; seconds

// Guns that take part from outside: a ship's, on water and often off this ground. It is told where to fire, or finds itself a mark among what its
// side knows of; nothing here can hit it. Who runs the war fills the list, hour by hour, and settles what was fired. outside.cpp
struct Outside {
    uint32_t id = 0;                                            // its own chance, never a company's number: kOutside + anything
    Side side = Side::Germany;
    int weapon = 0, guns = 0;                                   // a row of weapons.tsv: see shipGun()
    int32_t x = 0, y = 0;                                       // metres on this ground's axes, may lie beyond its edge
    int rounds = 0;                                             // still to be fired
    int start = 0, end = 0;                                     // tick
    int32_t aimX = 0, aimY = 0;                                 // metres; 0 0: whatever is known
    int spread = 150;                                           // metres
    int heavy = 0;                                              // men it has put out of action, thousandths: for whoever books it
};
constexpr uint32_t kOutside = 1u << 30;
int shipGun(int calibre);                                       // the row of weapons.tsv for a ship's or a coast battery's gun of so many millimetres

class Battle {
public:
    Ground ground;
    std::vector<Company> companies;
    std::vector<Battalion> battalions;
    std::vector<Headquarters> headquarters;
    std::vector<FireTask> fires;
    std::vector<Strike> strikes;
    std::vector<Outside> outside;
    std::vector<Strike> bombed;                                 // for drawing: those that flew this minute, where the bombs really fell
    Weather weather;
    std::vector<Smoke> smokes;
    std::vector<Hulk> hulks;
    std::vector<Bridge> bridges;                                // by id: src/sim/bridges.cpp. Whoever cuts the ground gives them, with add() and span()
    std::vector<Bunker> bunkers;                                // by id: works.cpp. Whoever cuts the ground gives them, with add(); those of shelter() come by themselves
    std::vector<Downed> downed;                                 // in this minute, for drawing
    int planes[2] = {};                                         // aircraft each side has lost over this battle: whoever runs the war books what is new
    std::vector<Blown> blown;                                   // in this minute, for drawing
    std::vector<Torn> torn;                                     // by y, then x: torn.cpp
    std::vector<Burst> bursts;                                  // for drawing, neither saved nor hashed: the shells of this minute as far as it has gone
    std::vector<Event> events;
    struct Tally { double men[2] = {}; int machines[2] = {}; };         // by the side that lost them; for tuning only
    std::vector<Tally> tally;                                   // by weapon
    enum Other { byBombs, byTracks, byStorm, kOthers };
    Tally besides[kOthers];                                     // and by what is none
    std::vector<int32_t> rail;                                  // metres, x y pairs: where an armoured train can go
    int tick = 0;                                               // minutes on the one calendar, src/calendar.hpp: since midnight, 1 January 1936
    int begins = 0;                                             // midnight of the war's first day: chance counts from there, so that the same war is fought whenever it is dated
    int beat = 0, beats = 6;                                    // within the minute; ten seconds each
    std::vector<Volley> volleys;
    std::vector<Hit> landing;
    uint64_t seed = 1;
    std::string scene;                                          // which ground this is fought on, for loading
    bool keen = false;                                          // both sides use at once what stands behind their line: reserve.cpp. Set for the battles a player has asked for; without one the war is fought as before

    // Rules taken away, to learn what each does to a battle (battle --without NAME). Nothing in the game sets this.
    enum Rule : uint32_t { Gaps = 1, Digging = 2, Woods = 4, Stealth = 8, Fear = 16, Ammunition = 32, Weariness = 64, Recovery = 128, Shells = 256, Racks = 512, Patrols = 1024, Works = 2048, Wire = 4096, Gunnery = 8192 };
    uint32_t without = 0;
    static uint32_t rule(const std::string& name);              // "gaps", "digging" ...; 0 if there is none

    int add(const char* type, std::string name, int battalion, int32_t xMetres, int32_t yMetres, int experience, int dug);
    void step();                                                // to the end of the minute
    void pulse();                                               // one beat
    int since() const { return tick - begins; }
    int seconds() const { return tick * 60 + beat * 60 / beats; }
    // How many rounds one kind of weapon of a company fires in this beat, for the picture and the sound; the fighting does not count
    // rounds. slot: 0 to kGroups - 1 its weapons on foot, then for each kind of vehicle the machine guns and the gun.
    int rounds(int company, int slot) const;
    uint64_t hash(bool shelled = true) const;                   // of everything that matters, whatever the order of companies. shelled: `torn` too, which changes nothing
    // Everything but the ground. load() wants the same ground in place, and refuses damaged bytes without harm.
    std::vector<uint8_t> save(int version = 0) const;           // 0: today's; an older one writes the fields it had, for tests
    bool load(const std::vector<uint8_t>& bytes);
    template <class T, class W> void rows(T type, W weapon);    // calls them for every row of the tables of types and weapons this battle names, those of the staffs' maps too
    static std::string sceneOf(const std::vector<uint8_t>& bytes);      // which ground to put there first; empty if it is no battle
    void order(int company, Order o, int32_t xMetres, int32_t yMetres, int delay);
    // The player's orders: player.cpp
    void tell(int company, Order o, int32_t xMetres, int32_t yMetres, int delay);       // held from now on; goes on as before until the order is there
    // A word on the spot. It arrives after callDelay() seconds: a runner takes twice as long as the radio, and fire slows both.
    void call(int company, Word w, int target = -1);
    int callDelay(int company) const;
    void release(const std::vector<int>& companies);
    void replan(int battalion, std::vector<Task> plan, std::vector<Cue> cues, int delay);       // a whole new plan; what has not changed goes on
    void adopt(int headquarters, const Option& plan);           // carry out what the staff has proposed
    // Everybody who has not been in, at once, and the guns first: a division that attacks sends all that wait behind at the enemy it knows of on its way, one that holds its two nearest
    // reserves at one who stands at the door. No tasks: nobody waits, or nobody is known. It is a choice laid before the player; throwIn() gives the orders, and the staff goes on from there.
    // which: 0 the enemy nearest to the way, 1 the next one at least 1.8 km beside him, if there is one.
    // everybodyAt(): against this place, whoever is known there; `only`: of these battalions, all if empty. at: where the option goes.
    Option everybody(int headquarters, int which = 0, int32_t* at = nullptr) const;
    Option everybodyAt(int headquarters, int32_t x, int32_t y, const std::vector<int>& only = {}) const;
    std::vector<int> throwIn(int headquarters, int32_t x, int32_t y, const std::vector<int>& only = {});        // the battalions that go; none: nobody can
    // reserve.cpp. Whose is this battalion now, and what is it at? The one answer, for staffs, rules and the interface alike.
    enum class Duty : uint8_t {
        Gone,                                                   // nobody left who could obey
        His,                                                    // he leads it himself, by its companies or with a plan of his own
        Told,                                                   // he has told its staff what it is to do, and it is not done
        Fighting,                                               // it attacks, or has the enemy before it
        Sent,                                                   // an attack or an errand of its staff's lies before it
        Spent,                                                  // it rests from an attack, or is too worn to go
        Kept,                                                   // it stands ready, and he has kept it for himself
        Line,                                                   // it holds a stretch of the line
        Free                                                    // it stands ready
    };
    Duty duty(int battalion) const;
    // All that is said to the player of a staff, and what he could tell it now: outlook.cpp. The interface puts it into words and reckons nothing of it for itself, and test_orderwalk looks whether it comes true.
    struct Outlook {
        bool leads = false, attacks = false, stands = false;    // its staff gives orders; it attacks, or it holds; at any cost
        int quiet = -1;                                         // none of it attacks before this minute; -1: nothing was broken off
        std::vector<int> hand;                                  // whom he can send now, those he keeps too
        struct Kept { int battalion; Duty duty; };
        std::vector<Kept> kept;                                 // whom he keeps, as long as there is somebody left, and what it is at
        std::vector<int> back;                                  // who would go if he said: back a line
        bool stepping = false;                                  // some of it are on the way back to the next line, or are to go
    };
    Outlook outlook(int headquarters) const;
    struct Shoot {                                              // fire on one place
        std::vector<int> guns;                                  // batteries that will fire there: in reach, laid by then, with shells for it
        int late = 0;                                           // in reach too, but moving, pinned, or not laid in time
        int minutes = 0;                                        // of fire each of them has left
        int near = -1;                                          // a company of ours that lies too near: then nobody fires
        int others = 0;                                         // places on which the same batteries have been laid for these minutes too: they turn between them
        bool can() const { return near < 0 && !guns.empty(); }
    };
    Shoot shoot(Side side, int32_t x, int32_t y, int start, int end) const;
    struct Happening {
        enum Kind : uint8_t { Attack, Next, Forming, Shaking, Coming, UnderFire } kind = Attack;       // Next: it has its hour; Forming: that is past, and it is not ready
        int at = -1;                                            // the hour it was given; -1: it goes on now
        std::vector<int> who;                                   // battalions of one staff; the first is the one it is about
        int company = -1;                                       // the foremost, or the one it is about
        int32_t x = 0, y = 0;                                   // the place it goes against, or where the enemy is: metres
        int metres = 0, coming = 0;                             // to there; companies of theirs that come
    };
    std::vector<Happening> happenings(const std::vector<int>& battalions) const;
    static constexpr int kLay = 15;                             // minutes until a battery that has halted fires at what others see. Ours
    bool told(int battalion) const;                             // an order of his is not done yet
    bool plans(int battalion) const;                            // may its staff plan with it?
    // Who stands in hand: the free ones, and of a line before which nobody has been seen for two hours one battalion of three; his: those he keeps as well. What there is for them to do; and the order for it.
    std::vector<int> inHand(int headquarters, bool his = false) const;
    Chance chance(int headquarters, const std::vector<int>& battalions) const;
    std::vector<int> seize(int headquarters, const Chance& c, bool his = false);     // those that go: whoever cannot any more does not
    Sent sendIn(int headquarters, int32_t x, int32_t y, int battalion = -1);       // the nearest in hand, or this one: at whoever is known near the place, else to hold it
    bool callBack(int headquarters, int battalion);             // it stays in hand; false: it has gone in already
    int postpone(int headquarters, int minutes, const std::vector<int>& battalions);   // the next attack of these goes in so much later, with the guns on the place until then. When; -1: there is none
    int tooNear(Side side, int32_t x, int32_t y) const;         // a company of theirs so near to this place that no gun fires on it; -1: none
    void stand(int headquarters, bool yes);                     // at any cost
    void keep(int headquarters, std::vector<int> battalions);   // these he keeps in his own hand; none: the staff plans with all again
    bool breakOff(int headquarters, int minutes);               // whoever attacks comes back to where he set out, and nobody attacks again for so long. False: nobody was about to
    Option nextLine(int headquarters, bool his = false) const;                    // back to the next line; no tasks: there is none, or nobody to go. adopt() carries it out
    static constexpr const char* kByHand = "led by hand";       // an event of a battalion the player gave orders to: not for his diary
    // The player takes a headquarters over, or gives it back. While he has it the battalions go on with the plans they have;
    // given back, its staff thinks afresh in the next minute, round the battalions and companies he still holds.
    void take(int headquarters, bool player);
    // For whoever runs the war above this battle, between two minutes. A new task for a headquarters: it drops what it was
    // weighing and thinks again. The same task as before changes nothing, so it can be given every hour.
    void direct(int headquarters, Mission m, int32_t goalX, int32_t goalY, const std::vector<Line>& lines, int start, int end);
    void leave(const std::vector<int>& companies);              // they march off the field with what is left of them
    // join.cpp. The same battle on other ground, every place shifted by so many metres; and another battle, on the same ground at
    // the same minute, whose troops come behind ours. False if it cannot be done; both drop what the staffs were weighing.
    bool move(Ground to, int32_t dx, int32_t dy);
    bool absorb(Battle&& other);
    // Bridges: src/sim/bridges.cpp. Only between two minutes.
    void add(const std::vector<Bridge>& more);                  // of ground that is new, or of another battle there; for one that is known the later state counts
    void span();                                                // the ground lets over them whom they carry: after prepare(), load() and every change
    bool prepare(size_t bridge, Side by);                       // charges are laid
    bool blow(size_t bridge, Side by);                          // false while troops of its own are on it or near it: ask again
    bool clear(const Bridge& b, Side of) const;                 // none of theirs on it, nor within 150 m
    int wayOf(const Bridge& b) const;                           // which of ground.ways() it is; -1: none
    // For the player: engineers go to a bridge and lay charges there; he has them fired. A bridge made ready goes by itself too when the enemy is there, as with a staff.
    int charge(size_t bridge, Side by, int company = -1);       // which company goes, -1: none can. company: this one and no other
    bool fire(size_t bridge, Side by);                          // now, or as soon as nobody of ours is on it
    bool spare(size_t bridge, Side by, bool yes);               // it stands until he says otherwise; false: not his to say
    // What these would come to. They change nothing, and cost some ways: ask when the slip opens.
    struct Charging { int company = -1; float metres = 0; int minutes = 0; bool underFire = false; };      // who would go, how far by the way it takes, until about when it is ready; under fire nobody lays
    struct Firing { enum Why : uint8_t { NoCharges, NoEngineers, OursOnIt, Now } why = NoCharges; std::vector<int> cutOff, goRound; };      // ours that could not come back any more, and those that would have to go round
    Charging wouldCharge(size_t bridge, Side by, int company = -1) const;
    Firing wouldFire(size_t bridge, Side by) const;
    // What a side knows of a bridge, asked in one place: the slip, the picture, the diary, the staffs and every order go by it. `spared` is that side's own wish.
    Bridge bridgeAs(const Bridge& b, Side side) const;
    bool seemsWhole(const Bridge& b, Side side) const { return bridgeAs(b, side).state == Bridge::Whole; }
    static bool seemsWhole(const Bunker& b, Side side) { return b.state == Bunker::Whole || (b.gone() && !(b.known >> int(side) & 1)) || (b.state == Bunker::Prepared && b.by != side); }       // the same of a work
    std::vector<Bridge> bridgesAs(Side side) const;             // as that side knows them
    // Works: src/sim/works.cpp. Only between two minutes.
    void add(const std::vector<Bunker>& more);                  // of ground that is new, or of another battle there; for one that is known the later state counts
    void garrison(bool now = false);                            // who leaves works and who goes into them, once a minute; now: before the first one, by whoever stands beside them
    // For the player, as with a bridge: engineers go and lay charges in a work nobody else is in; he has them fired, or it is to stand.
    int chargeWork(size_t bunker, Side by, int company = -1);   // which company goes, -1: none can
    bool fireWork(size_t bunker, Side by);
    bool spareWork(size_t bunker, Side by, bool yes);
    Charging wouldChargeWork(size_t bunker, Side by, int company = -1) const;
    std::vector<Bunker> bunkersAs(Side side) const;             // as that side knows them; whether the enemy sits in one it does not say
    float light() const;                                        // 0 night .. 1 day
    int visibility() const;                                     // metres, for mist and haze
    // The battle as this side imagines it: its own troops as they are, the enemy as last seen or guessed. Nothing else.
    Battle believed(Side side) const;
    // Plays a plan through on that map a few times. For the staffs, and for anyone who wants to know what they would say.
    float judge(int headquarters, const Option& plan, int games) const;
    float worth(const Headquarters& h, const Battle& before) const;      // how much better that side stands now, by its headquarters' lights
    void changed() { work_ = Work(); }                              // call after writing to companies from outside
    int capacity(const Company& c, int store) const;            // what ammo[store] is when full
    int inContact() const { return int(work_.active.size()); }  // companies looked after this minute
    int toil() const;                                           // roughly what this minute cost to work out, the same on every machine

private:
    // Harm is summed in whole numbers, so that it does not matter who shoots first.
    static constexpr float kPart = 4096;
    struct Harm { int32_t men = 0, noise = 0; int16_t broken[kKinds] = {}, wrecked[kKinds] = {}; int16_t crew = 0; int32_t flank = 0; bool overrun = false; int16_t breached = 0, wear = 0, cut = 0, swept = 0; };       // works broken through, worn; wire and mines cleared
    // What the scans over many companies read: 16 bytes instead of a whole company.
    enum : uint8_t { fGone = 1, fEffective = 2, fHard = 4, fGuns = 8, fFired = 16, fMoving = 32, fRouted = 64 };
    struct Quick { int32_t x, y; int16_t seen, suppression; uint8_t side, flags, reach, heed; };        // heed: 1 it is held, or orders or a word are on their way; 2 it attacks
    // Where shells are wanted this minute; from `asked_` on, by order. Worked out as the minute begins, and kept until it ends.
    struct Fire { Side side; int32_t x, y; int spread; bool smoke; int share; uint8_t firm = 0; };       // firm: 2 by the player's word, 1 by a staff's for good; batteries go by the greater       // share: attacking companies, hundredths
    std::vector<Fire> wanted_;
    int asked_ = 0;
    // Scratch space, worked out from the state above. Copies of a battle start without it.
    struct Work {
        std::vector<Quick> quick;
        std::vector<int> start, list;                           // companies by square of kSquare
        std::vector<uint8_t> sides, near;                       // by sector: who is there; whose enemies are close
        int sw = 0, sh = 0, zw = 0, zh = 0;
        bool hush = false;
        std::vector<int> turn;                                  // of the active ones: whose minute begins with this beat
        std::vector<int> active, march, slot;                   // in contact; elsewhere but moving; company to place in active
        std::vector<Harm> harm;                                 // by place in active
        std::vector<int16_t> spotted;
        std::vector<Smoke> shells;
        std::vector<uint8_t> awake;                             // battalions with a company in contact
        std::vector<int> known;                                 // companies their enemy has seen
        struct Dent { int bunker, breached, wear; };
        std::vector<Dent> dents;                                // what this beat did to walls
        Work() = default;
        Work(const Work&) {}
        Work& operator=(const Work&) { return *this = Work(); }
        Work(Work&&) = default;
        Work& operator=(Work&&) = default;
    } work_;
    template <class A> void visit(A& a, bool studies);
    bool sound() const;
    static constexpr int kSquare = 20000, kSector = 60000;      // decimetres
    void sync(size_t company);
    void sort();
    void look();
    void shoot();
    void aim(int company, float share, int only);
    void grapple();
    Harm& harm(int company);
    void suffer();
    void strike(int company, const Harm& h);
    void settle(int company, bool alone);
    void feed(int company);
    void waver(int company);
    // works.cpp
    float roofed(const Company& c) const;
    float through(const Company& t, const Weapon& w, bool behind = false) const;
    float dulled(const Company& t, const Weapon& w, bool behind = false) const;
    static bool behind(const Company& t, const Company& from);  // does he come from where its works do not look?
    float fired(const Volley& v) const;                         // rounds in this beat
    void pound(const Volley& v, float rounds);
    void hole(int company, float force, bool same, uint32_t key, int k, const Company* from = nullptr);
    void dent(int bunker, int breached, int wear);
    std::vector<int> heldBy(int company) const;                 // its works, by id
    void house(int company);                                    // what it has of them
    void found(int company);                                    // those of shelter()
    void crumble();                                             // what came down on empty ones
    void fall(size_t bunker, Bunker::State s, Side by);
    void stray(const Weapon* w, int32_t x, int32_t y);          // a shell, or without one a load of bombs, among empty ones
    int nearest(const std::vector<int>& of, const Company& from) const;
    void collapse();                                            // engineers lay their charges, and those that are due go
    bool hands(const Bunker& b, Side by) const;                 // is somebody there to fire it?
    void shellAt(int company, const Weapon& w, float metres, uint32_t key, int k);
    void bombs(int company, float near, uint32_t key);
    int bury(int company, const Harm& h);
    static void leaveWorks(Company& c);
    bool holds(int company);
    float tangled(const Company& c) const;
    void cut(int company, int before);
    float storm(int company, int target, float heads);
    static void press(Company& c, float suppression);
    void heed(int company);
    void backToCover(int company);
    void rest(Company& c, int minutes, bool alone = true);
    void move();
    void move(int company, bool contact);
    void command();
    void run(Battalion& b, int index);
    void lead(Battalion& b, int index);                         // run() with what the player has changed: player.cpp
    void receive(Battalion& b);
    void hear();
    bool happened(Side side, const Cue& q) const;
    void train(Company& c);
    void say(std::string text, int battalion = -1, int company = -1) { events.push_back({tick, std::move(text), battalion, company}); }
    void place(Battalion& b, int32_t x, int32_t y, int width, Order o, int delay, bool twoUp);
    bool effective(const Company& c) const;
    bool known(Side side, int32_t x, int32_t y, int reach) const;
    bool contested(const Company& c, int32_t x, int32_t y) const;
    float unit(uint32_t id, int purpose, int k) const;          // random 0..1, a function of its arguments only
    float chance(uint32_t id, int purpose, int k) const;        // the same, but not of the minute
    int draw(float expected, uint32_t id, int purpose, int k) const;    // a whole number with that mean
    float sight(int a, int b);
    float clear(int32_t ax, int32_t ay, int32_t bx, int32_t by) const;      // what smoke leaves of a view
    bool supplied(int company) const;
    bool cutOff(const Company& c) const;
    std::pair<int32_t, int32_t> haven(const Company& c) const;      // where it goes when it breaks
    void bomb(const Strike& s);
    void offshore();                                            // a beat of the guns outside
    void sky();
    void salvage();
    void forget(int company);
    void burn(int32_t x, int32_t y);
    void notice();                                              // who sees that a bridge is gone
    void pick(Strike& s);                                       // their mark
    void flak(const Strike& s);                                 // what is fired at them
    void demolitions();                                         // whoever holds or goes back has them blown: demolition.cpp
    void lay(int company, size_t bridge);
    int sappers(int32_t x, int32_t y, Side by, int company) const;       // the engineers who can be there first, metres
    std::pair<float, int> walk(const Company& c, float x, float y) const;        // how far that is by the way it takes, and how many minutes
    std::pair<float, float> bank(const Bridge& b, const Company& c) const;
    std::pair<float, float> post(const Headquarters& h, const Bridge& b) const;
    void tear(int shooter, int weapon, Torn::Kind k, int32_t x, int32_t y);        // one falls there, metres
    void tear(const Volley& v);                                 // this beat's shells of a volley
    void kindle(int32_t x, int32_t y);
    Torn& cell(int32_t x, int32_t y);
    // The staff at work: staff.cpp
    struct Spot { float x, y, weight; int type, dug; bool hard; int works = 0; float size = 0.9f; };          // an enemy as the staff's map has it, metres
    void staff(int index);
    void homes(int index);                                      // whoever is out before the line comes back into the one that holds now
    void reserves(int index), barrage(int index), busy(int index);               // reserve.cpp
    void byHand(int battalion);
    Option everybodyAt(int index, int32_t x, int32_t y, const std::vector<int>& only, int32_t* place) const;
    bool occupy(int index);
    bool expected(const Battalion& b, int32_t x, int32_t y) const;      // is anybody believed within an attack's reach of this place?
    const char* against(Side side) const;                       // the army it is at war with here
    std::vector<Spot> picture(const Headquarters& h) const;
    void attackOptions(int index, const std::vector<int>& stay);        // stay: battalions that keep what they have
    void holdOptions(int index);
    int lay(const Headquarters& h, int index, const Option& plan, int game);    // puts a plan on this map; when to stop playing
    void weigh(int index);
    void carryOut(int index, const Option& o);
    void retire(int index, int32_t x, int32_t y);
    void evening(int index);                                    // how was the day?
    int firePlan(const Headquarters& h) const;                  // minutes to prepare one
    bool laid(const Company& battery) const;                    // has it stood long enough to fire at what others see?
    bool follow(int index);                                     // nobody in the way: on, marching
    const Fire* planned(const Company& battery) const;
    bool serves(const Company& battery) const;                  // is it one of those that fire for the attacks now?
    bool wanted(Side side, int32_t x, int32_t y) const;          // is somebody about to attack there? Decimetres
    // Calls f(index, quick) for companies in squares touching the box, until it returns true. Positions in decimetres.
    template <class F> bool nearby(int32_t x, int32_t y, int32_t rx, int32_t ry, F f) const {
        const Work& w = work_;
        const int x0 = std::clamp((x - rx) / kSquare, 0, w.sw - 1), x1 = std::clamp((x + rx) / kSquare, 0, w.sw - 1);
        const int y0 = std::clamp((y - ry) / kSquare, 0, w.sh - 1), y1 = std::clamp((y + ry) / kSquare, 0, w.sh - 1);
        for (int j = y0; j <= y1; ++j) {
            const int row = j * w.sw;
            for (int k = w.start[size_t(row + x0)]; k < w.start[size_t(row + x1 + 1)]; ++k) {
                const int i = w.list[size_t(k)];
                const Quick& q = w.quick[size_t(i)];
                if (std::abs(q.x - x) <= rx && std::abs(q.y - y) <= ry && f(i, q)) return true;
            }
        }
        return false;
    }
};

}  // namespace sim
