// The war above the battlefield: every division in Europe from 1 September 1939. One tick is one hour. Rules, sources
// and what the numbers mean are in docs/campaign.md.
//
// campaign.cpp, move.cpp, combat.cpp, supply.cpp, command.cpp, air.cpp and save.cpp are the simulation: no graphics,
// files or clocks, stored state is integers, and the same start and seed always give the same war. ground.cpp and
// load.cpp prepare a start from the map and the text files; layer/ draws it.
#pragma once
#include "nation/nation.hpp"
#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace map { class World; }

namespace campaign {

// ---- The ground: squares of 8 km ------------------------------------------------------------------------------
constexpr int kCell = 8000;                                     // metres
enum class Land : uint8_t { Sea, Plain, Wood, Marsh, Hills, Mountain };
// Directions, anticlockwise from east. The opposite of d is d ^ 4.
constexpr int kDx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, kDy[8] = {0, 1, 1, 1, 0, -1, -1, -1};

struct City { std::string name; int cell; int people; uint8_t country; bool capital; int garrison = 0; };     // people in thousands, 1939 where we know it; men it raises when the enemy comes near

struct Ground {                                                 // never changes; shared by every copy of a war
    int w = 0, h = 0;
    double x0 = 0, y0 = 0;                                      // map metres of the south-west corner
    std::vector<uint8_t> land, wood;                            // class; per cent under trees
    std::vector<uint8_t> river, great;                          // bit d: a river, a large one, lies between here and the neighbour d
    std::vector<uint8_t> rail;                                  // bit d: a line runs to the neighbour d
    std::vector<uint8_t> home;                                  // country in 1939; 0 is sea
    std::vector<uint8_t> fort;                                  // works built before the war, 0..100
    std::vector<uint8_t> road;                                  // how good the roads are, per cent of western Europe's
    std::vector<uint8_t> pact;                                  // 1 beyond the line Germany and the Soviet Union agreed on
    std::vector<int16_t> city;                                  // index, or -1
    std::vector<City> cities;
    std::vector<int32_t> landCells;
    size_t size() const { return land.size(); }
    int cellAt(double mapX, double mapY) const;                 // -1 off the grid
    int x(int c) const { return c % w; }
    int y(int c) const { return c / w; }
    double mapX(int c) const { return x0 + (x(c) + 0.5) * kCell; }
    double mapY(int c) const { return y0 + (y(c) + 0.5) * kCell; }
    int step(int c, int d) const;                               // the neighbour, or -1
    int apart(int a, int b) const;                              // in squares, the longer side
    double metres(int a, int b) const;
    int direction(int from, int to) const;                      // nearest of the eight
};

// ---- Who fights -----------------------------------------------------------------------------------------------
struct Type {                                                   // data/oob/division_types.tsv
    std::string name;
    uint8_t nation = 0;
    int men = 0, horses = 0, trucks = 0, tanks = 0, guns = 0, antiTank = 0, battalions = 0, speed = 25;    // km a day
    bool motorised = false, armoured = false;
    enum Kind : uint8_t { Infantry, Cavalry, Mountain, Motor, Panzer, Fortress } kind = Infantry;          // read from the name
};

constexpr int kNations = 64;                                    // country ids on the map are below this
struct Nation {
    std::string name;
    int8_t skill = 0;                                           // per cent better or worse than its numbers. Invented, see docs
    int8_t planHours = 24;                                      // from a decision at the top to movement below
    int16_t boldness = 150;                                     // attacks at this many per cent of the enemy's strength
    int16_t replace = 0;                                        // men a day a division gets back, supplied and at rest
    uint64_t foes = 0, friends = 0;                             // by country id
    int32_t warSince = -1;                                      // hour
    int32_t dead = 0, prisoners = 0, interned = 0, tanksLost = 0, planesLost = 0;      // men lost: killed, wounded and missing
    int32_t start = 0;                                          // men under arms at the start or since, for shares
    bool fallen = false;                                        // no army left in the field
};

enum class Mission : uint8_t { Stand, Hold, Attack, Reserve, Withdraw, Refuge };        // Refuge: to a neutral border, and be interned
enum class State : uint8_t { Mobilising, Ready, Withdrawing, Routed, Away, OnTrain, Destroyed, Captured, Interned, Disbanded };   // Away: in a sector opened as a company battle
enum class Rail : uint8_t { None, Marching, Loading, Riding, Unloading };

struct Unit {                                                   // a division, or a brigade that fights by itself
    std::string id, name;
    int16_t type = 0, hq = -1;                                  // corps or army it answers to
    uint8_t nation = 0;
    State state = State::Ready;
    Mission mission = Mission::Stand;
    Rail train = Rail::None;
    bool held = false;                                          // the player commands it: its headquarters leaves it alone
    int32_t cell = -1, next = -1;                               // on the way to `next`
    int32_t gone = 0;                                           // metres towards it
    int32_t target = -1;                                        // where it has been told to go or stand
    int32_t assault = -1;                                       // the square it attacks
    int32_t ready = 0;                                          // hour it can fight
    int32_t detached = 0;                                       // on a task of its own until this hour: its staff leaves it alone
    int32_t men = 0, start = 0;
    int16_t tanks = 0, broken = 0, guns = 0;
    int16_t cohesion = 1000, supply = 1000, fatigue = 0, dug = 0, experience = 500;
    int16_t wait = 0;                                           // hours until the order reaches it, or a train leaves
    int8_t facing = 0;                                          // towards the enemy
    int8_t front = 0;                                           // squares of front it holds
    int16_t cut = 0;                                            // hours without a way home
    int32_t lost = 0;                                           // men, in the last hour
    int16_t ammo = 1000, fuel = 1000;                           // as `supply`, which is food and fodder: 1000 is all its columns carry
    int16_t formation = -1;                                     // in the economy that raised it
    int32_t toll = 0;                                           // men lost since the economy last counted
    int32_t endCell = -1, endHour = -1;                         // where and when it ceased to exist
    std::vector<int32_t> path;                                  // squares, next last
    bool gone_() const { return state >= State::Destroyed; }
    bool inField() const { return state < State::OnTrain; }     // holds ground
};

struct Leg { std::string name; int32_t cell = -1, end = -1; };  // a place to take, or a line to hold from cell to end
enum class Stance : uint8_t { Stand, Attack, Hold, Demonstrate };       // Demonstrate: only where the enemy is weak, and not far
struct Hq {
    std::string id, name, commander;
    uint8_t nation = 0, level = 0;                              // 1 corps, 2 army, 3 army group or front
    int16_t parent = -1;
    Stance stance = Stance::Stand;
    std::vector<Leg> legs;                                      // the intention it starts the war with
    int16_t leg = 0;
    int32_t cell = -1;                                          // where the staff is
    // The plan now running
    enum Plan : uint8_t { None, Drive, Trap, Broad, Halt, Line, Strike, FallBack, Flee, kPlans } plan = None;
    int32_t objective = -1;
    int32_t until = 0, hold = 0;                                // looks again at this hour; hour the plan began
    int16_t score = 0;
};

// What a nation knows of another's divisions.
struct Report { int32_t cell = -1, hour = -1; int16_t power = 0; };

// ---- In the air -----------------------------------------------------------------------------------------------
constexpr int kZone = 16;                                       // squares a side: 128 km
enum class Role : uint8_t { Fighter, Bomber, Dive, Recon };
enum class Sortie : uint8_t { Rest, Superiority, Support, Interdiction, Scout };
struct Wing {
    std::string name;
    uint8_t nation = 0;
    Role role = Role::Fighter;
    int16_t planes = 0, start = 0, quality = 100, reach = 300;  // kilometres
    int32_t cell = -1;                                          // airfield
    int16_t zone = -1;
    Sortie sortie = Sortie::Rest;
};
constexpr int kSides = 4;                                       // groups of friends at war
struct Zone { int16_t support[kSides] = {}, harm[kSides] = {}; int8_t control = -1; };        // by the side that flies; per cent

// ---- The rest of the world ------------------------------------------------------------------------------------
struct Turn {                                                   // one line of data/oob/timeline.tsv
    int32_t hour = 0;
    uint8_t nation = 0;
    enum What : uint8_t { Note, War, Mobilise, Enter, Peace } what = Note;
    uint8_t against = 0;
    std::string text, condition, fallback;
    int8_t done = 0;                                            // 1 happened, 2 did not
};
struct Passage { int unit; int32_t hour, cell; };              // by sea, on a known date: the British Expeditionary Force
struct Event { int32_t hour; int32_t cell; std::string text; };

// ---- A sector handed to the company battle, and what comes back -----------------------------------------------
struct Force { int unit; int men, tanks, guns, cohesion, supply, fatigue, dug, experience, facing; Mission mission; int cell, assault, ammo, fuel; };
struct Sector { int cell, reach, hour; std::vector<Force> forces; };
struct Outcome { struct Line { int unit, men, tanks, broken, guns, cohesion, supply, fatigue, cell, ammo = -1, fuel = -1; }; std::vector<Line> lines;      // -1: as before
    int hours = 0; };

// ---- The country behind an army: Germany's war economy, src/nation ---------------------------------------------
// Once a day the campaign tells it what the fronts used and lost and which regions are held; it answers with shells, fuel,
// men, weapons and new divisions. Without `files` there is none: transport alone limits supply, and men come as Nation::replace says.
int64_t shellLoad(const Type& t);                              // kilograms its columns carry when full
int64_t fuelLoad(const Type& t);
constexpr int kParts[nation::kShells] = {180, 330, 300, 50, 50, 90};     // how an army's shells divide; the same as in data/nation/events_history.tsv
struct Country {
    std::shared_ptr<const nation::Files> files;                 // these three never change
    std::vector<std::vector<int32_t>> regions;                  // [region]: squares that decide who holds it
    std::vector<std::vector<int16_t>> kinds;                    // [Type]: divisions of the economy it stands for
    uint8_t nation = 0;
    nation::Economy economy;
    uint8_t following = 1;                                      // history's decisions, until the player signs his own
    std::vector<uint8_t> taken;                                 // [event of the economy's file]: done
    struct Depot {                                              // at the railheads of a front, kilograms and men
        int64_t shells[nation::kShells] = {}, fuel = 0, avgas = 0, men = 0;
        int64_t usedShells = 0, usedFuel = 0, usedAvgas = 0;    // today
        int64_t dayShells = 0, dayFuel = 0, dayAvgas = 0;       // a usual day
    } depot[nation::kFronts];
    int64_t tanks = 0, guns = 0, planes[4] = {};                // arrived and not yet handed out, thousandths; planes by Role
    int32_t countedTanks = 0, countedPlanes = 0, countedGuns = 0;       // written off so far; guns with the troops yesterday
    int32_t metres = 0;                                         // of track the railway troops can relay in a day
    nation::Demand asked;                                       // on a usual day lately; for forecasts, not saved
    explicit operator bool() const { return files != nullptr; }
};

class Campaign {
public:
    std::shared_ptr<const Ground> ground;
    std::vector<Type> types;                                    // never changes either
    std::vector<Passage> passages;                              // nor these two: what is still to come
    std::vector<Unit> later;                                    // divisions raised after 1 September; they join `units` when ready
    std::vector<Nation> nations;                                // by country id
    std::vector<Hq> hqs;
    std::vector<Unit> units;
    std::vector<Wing> wings;
    std::vector<Turn> timeline;
    std::vector<Event> events;
    std::vector<uint8_t> owner;                                 // country that holds each square
    std::vector<uint8_t> track;                                 // state of the railway, 0..100; trains run at 100
    std::vector<int16_t> trains;                                // booked over each square and not yet through
    std::vector<int16_t> stock;                                 // stores in cities, in division-days
    std::vector<uint8_t> flow;                                  // supply that reaches a square, 0..100
    std::vector<int16_t> haul;                                  // kilometres from the nearest working railhead by road; -1: cut off
    std::vector<std::vector<Report>> known;                     // [nation][unit], empty for nations at peace
    Country home;
    int32_t hour = 0;                                           // since midnight, 1 September 1939
    int32_t version = 0;                                        // counts changes of ownership, for drawing
    uint64_t seed = 1;

    void begin();                                               // once, when everything above is filled in
    void step();
    uint64_t hash() const;                                      // of everything that is saved
    std::vector<uint8_t> save() const;
    bool load(const std::vector<uint8_t>& bytes);               // onto the same ground, types and start

    // The player's hand. Mission Attack or Hold towards a square; the unit is his until released.
    bool order(int unit, Mission m, int cell);
    void release(int unit);
    bool entrain(int unit, int cell);                           // by rail; false when no line leads there

    // Open a sector as a company battle: its units stand still here until the result comes back.
    Sector open(int cell, int reach);
    void close(const Outcome& o);

    bool enemies(uint8_t a, uint8_t b) const { return nations[a].foes >> b & 1; }
    bool friends(uint8_t a, uint8_t b) const { return a == b || (nations[a].friends >> b & 1); }
    float power(const Unit& u, bool attacking) const;           // before ground; a full German infantry division is about 28
    int stores(const Unit& u) const { const int s = std::min(u.supply, u.ammo); return types[size_t(u.type)].motorised ? std::min<int>(s, u.fuel) : s; }      // the shortest of what it needs
    nation::Front frontOf(int cell) const { return nation::Front(front_.empty() ? 0 : front_[size_t(cell)]); }
    float shield(const Unit& u) const;                          // what the ground and digging multiply a defender by
    const std::vector<int>& at(int cell) const { static const std::vector<int> none; return slot_[size_t(cell)] < 0 ? none : piles_[size_t(slot_[size_t(cell)])]; }     // units holding ground there
    int hostileNear(int cell, uint8_t nation) const { return threat_[nation].empty() ? 0 : threat_[nation][size_t(cell)]; }
    bool war(uint8_t n) const { return nations[n].foes != 0; }
    int zoneOf(int cell) const { return ground->y(cell) / kZone * zonesWide_ + ground->x(cell) / kZone; }
    const std::vector<Zone>& zones() const { return zones_; }
    int side(uint8_t n) const { return side_.empty() ? -1 : side_[n]; }
    int harried(int cell, uint8_t nation) const;                // per cent slower for the enemy's aircraft, by day
    bool night() const { int h = hour % 24; return h < 5 || h >= 20; }

private:
    // campaign.cpp
    void index();
    void history();
    void happen(Turn& t);
    void rest();
    void garrisons();
    void arrivals();
    void enlist(Unit u);
    void hold();
    void say(int cell, std::string text) { events.push_back({hour, cell, std::move(text)}); }
    float unit(int who, int purpose, int k = 0) const;          // random 0..1, a function of its arguments and the hour
    int draw(float expected, int who, int purpose, int k = 0) const;
    void leave(Unit& u, State end, int percentCaptured);
    void take(int cell, uint8_t nation);
    void put(int unit, int cell);                               // moves it in the index as well
    void believe();                                             // fear_ and seen_ from known
    bool meets(const Turn& t) const;
    int landing(int cell, uint8_t nation) const;                // nearest square of land it may stand on
    // move.cpp
    void move();
    void ride(Unit& u);
    float cost(const Unit& u, int from, int d) const;           // hours for one step; negative: no way
    bool route(Unit& u, int to, bool avoid, int slack = 0);
    bool lineTo(int from, int to, uint8_t nation, std::vector<int32_t>& path) const;
    void arrive(Unit& u, int index);
    // combat.cpp
    void fight();
    void retreat(int index, int from);
    // supply.cpp
    void supplies();
    void feed(Unit& u, float points, const float (&share)[nation::kFronts][2]);
    void rations(float (&share)[nation::kFronts][2]) const;
    // economy.cpp
    void muster();                                              // ties the divisions of the first morning to the economy's
    void account();                                             // once a day
    void recruit(const nation::Supply::Arrival& a);
    // command.cpp
    void look();
    void command();
    void attack(int hq);
    void corps(const std::vector<int>& divisions, int objective, int lane, int delay);
    void drill(int unit);
    void reserves();
    void defend(int hq);
    void line(int hq, const Leg& l, Mission m, int delay);
    int breakout(const Unit& u) const;
    int refuge(const Unit& u) const;
    void send(Unit& u, Mission m, int cell, int delay);
    float expected(uint8_t nation, int cell, int reach) const;  // strength it believes stands within reach
    float worth(uint8_t nation, int cell) const;                // of what it believes stands on a square, with the ground's help
    // air.cpp
    void air();

    // All of this is worked out again from the state above, so it is not saved.
    std::vector<int16_t> slot_;                                 // [cell]: index into piles_, or -1
    std::vector<std::vector<int>> piles_;
    std::vector<int> used_;                                     // cells with a pile
    std::vector<std::vector<uint8_t>> threat_;                  // [nation][cell]: enemy divisions there or next to it
    std::vector<std::vector<int16_t>> fear_;                    // [nation][cell]: strength it believes stands there
    std::vector<std::vector<uint8_t>> dread_;                   // [nation][cell]: next to a square it fears
    std::vector<std::vector<std::pair<int, int>>> seen_;        // [nation]: cell and strength of each fresh report
    std::vector<std::pair<int, int>> edge_;                     // squares along the borders of 1939, and the square beyond
    std::vector<int> at_war_;                                   // countries at war
    std::vector<std::vector<int>> under_;                       // units below each headquarters, at any depth
    std::vector<uint8_t> front_;                                // [cell]: the economy's front it belongs to
    std::vector<Zone> zones_;
    int zonesWide_ = 0, zonesHigh_ = 0;
    uint8_t soviet_ = 0;
    std::vector<int8_t> side_;                                  // [nation]
    std::vector<int16_t> spirit_;                               // [nation]: the most cohesion its troops can hold, falling with the country
    uint64_t against_[kSides] = {};                             // countries each side fights
    template <class A> void visit(A& a);
};

std::string dateOf(int day);                                    // 0 is 1 September 1939: "1 September 1939"

// ---- Preparing a start (ground.cpp, load.cpp) -----------------------------------------------------------------
std::shared_ptr<Ground> readGround(map::World& world, std::string& error);
struct Files { std::string oob, own; };                         // folders: data/oob and data/campaign
bool readStart(const Files& f, map::World& world, std::shared_ptr<Ground> g, Campaign& c, std::string& error, std::vector<std::string>& notes);
Files findFiles(const std::string& program);                    // looks beside the program and up from the current folder

}  // namespace campaign
