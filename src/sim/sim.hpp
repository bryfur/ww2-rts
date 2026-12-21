// The battle simulation. One tick is one game minute. No graphics, no files, no clocks: the same orders and seed
// always give the same battle. Rules are described in docs/design.md, sections 5 to 7.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace sim {

// ---- What things are ------------------------------------------------------------------------------------------
enum class Side : uint8_t { Germany, Poland };
enum class Branch : uint8_t { Rifle, Cavalry, MotorRifle, MachineGun, AntiTank, Artillery, Tank, ArmouredCar, Tankette, Engineer, Train };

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
};
struct Vehicle { const char* name; float front, side; int road, cross, crew, weapon, gun; };      // km/h; -1 for no gun

constexpr int kGroups = 4, kKinds = 3;
struct CompanyType {
    const char* name;
    Branch branch;
    int men;
    struct { int weapon, count; } group[kGroups];               // weapon -1: none
    struct { int vehicle, count; } vehicles[kKinds];            // vehicle -1: none
    int march, assault;                                          // metres a minute out of contact and in it
};
extern const Weapon weapons[];
extern const Vehicle vehicles[];
extern const CompanyType types[];
int typeByName(const char* name);

// ---- The ground -----------------------------------------------------------------------------------------------
enum Cover : uint8_t { Open, Wood, Buildings, Water };
enum Edge : uint8_t { None, Bank, Crossing };                   // a railway bank or cutting, and ways through it

struct Ground {
    int w = 0, h = 0, cell = 32;                                // cells; metres
    std::vector<int16_t> height;                                // decimetres
    std::vector<uint8_t> cover, edge;
    bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < w && y < h; }
    size_t at(int x, int y) const { return size_t(y) * size_t(w) + size_t(x); }
    Cover coverAt(int32_t x, int32_t y) const;                  // metres
    // Share (0..1) of a company 240 m wide at b that can be seen from a.
    float sight(int32_t ax, int32_t ay, int32_t bx, int32_t by) const;
    bool path(int32_t x0, int32_t y0, int32_t x1, int32_t y1, bool vehicle, std::vector<int32_t>& out) const;
private:
    bool line(int32_t ax, int32_t ay, int32_t bx, int32_t by) const;
};

// ---- Orders ---------------------------------------------------------------------------------------------------
enum class Order : uint8_t { Hold, Move, Assault, FallBack };
enum class Mission : uint8_t { Hold, Attack, Reserve, Support };

struct Task {                                                   // one line of a plan
    int start;                                                  // tick; for an attack, when it goes in
    Mission mission;
    int32_t x, y;                                               // objective, or centre of the position
    int32_t fromX, fromY;                                       // where an attack forms up
    int width;                                                  // metres
    int end;                                                    // give up after this tick
    bool go = false;                                            // march there, even if it is a reserve or the first line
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
    int task = -1, phase = 0, since = 0, tries = 0;
    int32_t faceX = 0, faceY = 0;                               // towards the enemy
    std::vector<Cue> cues;
    int taken = -1, stopped = -1;                               // when it last took an objective, or was thrown back
    std::vector<Task> coming;                                   // a new plan on its way down, and when it gets here
    std::vector<Cue> comingCues;
    int arrives = -1;
    bool held = false;                                          // the player has given it a plan: headquarters plan around it
};

// Shells asked for: high explosive, or smoke to blind whoever stands behind it. Batteries in range see to it.
struct FireTask { Side side; int start, end; int32_t x, y; bool smoke = false; };

// ---- A company ------------------------------------------------------------------------------------------------
enum class State : uint8_t { Ready, Stalled, Withdrawing, Routed, Gone };

struct Company {
    std::string name;
    int type = 0, battalion = -1;
    Side side = Side::Germany;
    int32_t x = 0, y = 0;                                       // decimetres from the ground's south-west corner
    int32_t faceX = 1000, faceY = 0;                            // unit vector, thousandths
    int16_t men = 0, start = 0;
    int16_t arms[kGroups] = {};
    int16_t ammo[kGroups] = {};                                 // minutes of fire left, times ten
    int16_t running[kKinds] = {}, broken[kKinds] = {}, wrecked[kKinds] = {};       // vehicles
    int16_t suppression = 0, cohesion = 1000, fatigue = 0, experience = 500, dug = 0;
    int16_t seen = 0;                                           // how well the enemy knows of it: 300 suspected, 600 located
    State state = State::Ready;
    Order order = Order::Hold;
    int32_t goalX = 0, goalY = 0;
    int16_t wait = 0;                                           // minutes until the order arrives
    std::vector<int32_t> path;                                  // metres, x y pairs, next last
    bool moving = false, fired = false;
    int target = -1;                                            // whom it shot at last, for drawing
    int lost = 0;                                               // men lost in the last minute
    bool held = false;                                          // under direct orders: its headquarters leaves it alone
    struct Told { Order order = Order::Hold; int32_t x = 0, y = 0; int at = -1; std::vector<int32_t> path; } told;     // an order on its way: metres, tick
    int vehiclesRunning() const { return running[0] + running[1] + running[2]; }
    bool gone() const { return state == State::Gone; }
};

struct Event { int tick; std::string text; int battalion = -1, company = -1; };       // whom it is about

class Battle {
public:
    Ground ground;
    std::vector<Company> companies;
    std::vector<Battalion> battalions;
    std::vector<FireTask> fires;
    std::vector<Event> events;
    struct Tally { double men[2] = {}; int machines[2] = {}; };         // by the side that lost them; for tuning only
    Tally tally[20];                                            // by weapon
    std::vector<int32_t> rail;                                  // metres, x y pairs: where an armoured train can go
    int tick = 0;                                               // minutes since midnight, 1 September 1939
    uint64_t seed = 1;

    int add(const char* type, std::string name, int battalion, int32_t xMetres, int32_t yMetres, int experience, int dug);
    void step();
    uint64_t hash() const;                                      // of everything that matters
    void order(int company, Order o, int32_t xMetres, int32_t yMetres, int delay);
    // The player's orders: player.cpp
    void tell(int company, Order o, int32_t xMetres, int32_t yMetres, int delay);       // held from now on; goes on as before until the order is there
    void release(const std::vector<int>& companies);
    void replan(int battalion, std::vector<Task> plan, std::vector<Cue> cues, int delay);       // a whole new plan; what has not changed goes on
    float light() const;                                        // 0 night .. 1 day

private:
    struct Harm { float men = 0, noise = 0, flank = 0; int broken[kKinds] = {}, wrecked[kKinds] = {}; int crew = 0; bool overrun = false; };
    void look();
    void shoot();
    void suffer();
    void move();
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
    bool contested(const Company& c, int32_t x, int32_t y) const;
    float unit(int company, int purpose, int k) const;          // random 0..1, a function of its arguments only
    int draw(float expected, int company, int purpose, int k) const;    // a whole number with that mean
    float sight(int a, int b);
    bool planned(Side side, int battery, int32_t& x, int32_t& y) const;
    struct Seen { int32_t ax = -1, ay = -1, bx = -1, by = -1; float share = 0; };
    std::vector<Seen> cache_;
    std::vector<Harm> harm_;
    std::vector<int16_t> spotted_;
};

}  // namespace sim
