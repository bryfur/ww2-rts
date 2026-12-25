// The war above the battlefield: every division in Europe from the day a war begins (data/starts.tsv). One tick is one hour. Rules, sources
// and what the numbers mean are in docs/campaign.md.
//
// campaign.cpp, move.cpp, combat.cpp, supply.cpp, command.cpp, air.cpp and save.cpp are the simulation: no graphics,
// files or clocks, stored state is integers, and the same start and seed always give the same war. ground.cpp and
// load.cpp prepare a start from the map and the text files; layer/ draws it.
#pragma once
#include "paged.hpp"
#include "bits.hpp"
#include "calendar.hpp"
#include "arsenal/arsenal.hpp"
#include "command/command.hpp"
#include "intelligence.hpp"
#include "people.hpp"
#include "nation/nation.hpp"
#include "navy/navy.hpp"
#include "research/research.hpp"
#include "peace/peace.hpp"
#include "states/states.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace map { class World; class Weather; class Globe; }

namespace sim { struct Torn; struct Bridge; struct Bunker; class Battle; enum class Branch : uint8_t; }
namespace campaign {

// ---- The ground: squares of 8 km ------------------------------------------------------------------------------
constexpr int kCell = 8000;                                     // metres
enum class Land : uint8_t { Sea, Plain, Wood, Marsh, Hills, Mountain };
constexpr float kField = 1.6f;                                  // what field works that are finished add to a defender's ground, beside 0.5 for men dug in and 2 for concrete of peace. Ours
// Directions, anticlockwise from east. The opposite of d is d ^ 4.
constexpr int kDx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, kDy[8] = {0, 1, 1, 1, 0, -1, -1, -1};

struct City { std::string name; int cell; int people; uint8_t country; bool capital; int garrison = 0; bool strong = false, suburb = false; };      // suburb: the map gave it the people of the town beside it, and nothing is called after it; strong: a place to be besieged, with stores, a garrison or the government in it. People in thousands, 1939 where we know it; men it raises when the enemy comes near

struct Field { int32_t cell = -1; int16_t size = 1; std::string name; };          // an airfield, 1 small to 5

struct Ground {                                                 // never changes; shared by every copy of a war
    int w = 0, h = 0;
    double x0 = 0, y0 = 0;                                      // map metres of the south-west corner
    std::vector<uint8_t> land, wood;                            // class; per cent under trees
    std::vector<uint8_t> river, great;                          // bit d: a river, a large one, lies between here and the neighbour d
    std::vector<uint8_t> rail;                                  // bit d: a line runs to the neighbour d
    std::vector<uint8_t> home;                                  // country at the start; 0 is sea. Whose it is by right now: Campaign::law
    std::vector<uint16_t> mass;                                 // which squares of land hang together: an island is one of its own. Empty: everything does
    // Europe, Asia and Africa are one land on this map, by the Caucasus, the Bosphorus and Suez: nobody marches from Spain to Morocco that way. 1: Europe, 2: Africa, 0: what lies between, from which one walks to both. Empty: a map without the south.
    std::vector<uint8_t> part;
    bool byLand(int a, int b) const { return mass.empty() || (mass[size_t(a)] == mass[size_t(b)] && (part.empty() || !part[size_t(a)] || !part[size_t(b)] || part[size_t(a)] == part[size_t(b)])); }
    int piece(int c) const { return mass.empty() ? 0 : mass[size_t(c)] * 3 + (part.empty() ? 0 : part[size_t(c)]); }        // a number for each
    std::vector<uint8_t> area;                                  // of map::World::areas: land that changes hands as a whole; 0: none
    std::vector<uint8_t> fort;                                  // works, 0..100, when all of them are built. What stands today: Campaign::fort()
    struct Works { int from = -1000000, to = -1000000; uint8_t strength = 0; std::vector<int32_t> cells; };       // days of the calendar
    std::vector<Works> works;                                   // what `fort` is made of, line by line; empty: all of it was always there
    std::vector<uint8_t> road;                                  // how good the roads are, per cent of western Europe's
    // Of the land south of 34 N alone, all empty without it. There roads count by the square, water is where there are wells, and ports have so many tons a day.
    std::vector<uint8_t> dry;                                   // kilometres to the nearest water, 255 at most; 0 in Europe and by rivers and towns
    struct Harbour { int32_t cell = -1; int tons = 0; std::string name; };     // tons a day that reach the quay in a war
    std::vector<Harbour> harbours;
    std::vector<std::pair<int32_t, std::string>> spots;         // the small places of the desert, for its names: there is no town for hundreds of kilometres
    std::vector<uint8_t> desert;                                // 1: a square of that land
    std::vector<uint16_t> lorries;                              // tons a day that columns can carry over that square, both ways of the road in use
    bool south() const { return !dry.empty(); }
    bool nobodys(int c) const { return south() && desert[size_t(c)] && dry[size_t(c)] > 90 && road[size_t(c)] < 45; }      // sand without water or road: no army stands there, and no front runs through it
    bool oasis(int c) const { return south() && desert[size_t(c)] && !dry[size_t(c)]; }      // water in it, in the south
    // The squares of the map before it had the south, a rectangle of these: whatever asks the dice about a square asks by its number there, so that a war in Europe goes the same way with the south on the map as without.
    int oldX = 0, oldY = 0, oldW = 0, oldH = 0;                 // oldW 0: this is that map
    int name(int c) const {
        if (!oldW) return c;
        const int i = x(c) - oldX, j = y(c) - oldY;
        return i >= 0 && j >= 0 && i < oldW && j < oldH ? j * oldW + i : oldW * oldH + c;
    }
    int zoneName(int z, int wide) const {                       // the same for a zone of the air, four squares a side
        if (!oldW) return z;
        const int i = z % wide - oldX / 4, j = z / wide - oldY / 4, w_ = oldW / 4 + 1;
        return i >= 0 && j >= 0 && i < w_ && j < oldH / 4 + 1 ? j * w_ + i : 1000000 + z;
    }
    std::vector<uint8_t> metalled;                              // per cent of its columns that find a made road: out of the two below, sumRoads()
    std::vector<uint8_t> hard, earth;                           // kilometres of made road and of earth road in the square, 1939: data/map/roads_1939.sq. Empty: nobody has counted them
    std::vector<uint8_t> pact;                                  // 1 beyond the line Germany and the Soviet Union agreed on
    std::vector<int16_t> city;                                  // index, or -1
    std::vector<City> cities;
    std::vector<Field> fields;
    std::vector<int32_t> landCells;
    size_t size() const { return land.size(); }
    int cellAt(double mapX, double mapY) const;                 // -1 off the grid
    int x(int c) const { return c % w; }
    int y(int c) const { return c / w; }
    // Charts beside Europe's lie in the same rectangle, as wide as Europe is and some empty rows behind it. So a square has one number everywhere, Europe's keep theirs, and whoever counts by rows and
    // columns goes on as before; only what turns a square into a place on the map, and measures from one chart to the other, has to know of it.
    struct Sheet { int row = 0, h = 0; double x0 = 0, y0 = 0; };      // its first row, and the metres on the table (map::kTable) of its south-west corner
    std::vector<Sheet> sheets;                                  // [map::chartOf]; empty: Europe alone
    std::vector<int16_t> pieces;                                // [square] from its first row on: of Afield::pieces the one it belongs to, -1: none
    int pieceOf(int c) const { const int64_t k = sheets.size() < 2 ? -1 : int64_t(c) - int64_t(sheets[1].row) * w; return k < 0 || size_t(k) >= pieces.size() ? -1 : pieces[size_t(k)]; }
    std::vector<uint16_t> earth16;                              // [square] of a further chart: of map::Globe::areas the one with most of its land, which says whose it is; 0: none, and in Europe. Empty: Europe alone
    static constexpr int kGap = 64, kAcross = 30000;            // rows between two of them, wider than anybody looks round himself; squares between two places on different charts, for whoever asks
    std::vector<std::pair<int32_t, uint8_t>> held;              // of a further chart: squares another than the owner holds on the first day
    int sheet(int c) const { int k = 0; for (size_t i = 1; i < sheets.size(); ++i) k += c >= sheets[i].row * w; return k; }
    double mapX(int c) const { return (sheets.empty() ? x0 : sheets[size_t(sheet(c))].x0) + (x(c) + 0.5) * kCell; }
    double mapY(int c) const { if (sheets.empty()) return y0 + (y(c) + 0.5) * kCell; const Sheet& q = sheets[size_t(sheet(c))]; return q.y0 + (y(c) - q.row + 0.5) * kCell; }
    int step(int c, int d) const { return size_t(c) < inner.size() && inner[size_t(c)] ? c + kDx[d] + kDy[d] * w : rimStep(c, d); }      // the neighbour, or -1
    int rimStep(int c, int d) const;
    std::vector<uint8_t> inner;                                 // [square]: it has all eight neighbours. Made with the ground; without it every step is worked out
    void round();                                               // makes it
    int apart(int a, int b) const {                             // in squares, the longer side
        if (sheets.size() > 1 && sheet(a) != sheet(b)) return kAcross;
        const int ya = a / w, yb = b / w;
        return std::max(std::abs((a - ya * w) - (b - yb * w)), std::abs(ya - yb));
    }
    double metres(int a, int b) const;                          // from one chart to the other farther than anything flies or marches; the way over the ball is Campaign::voyage's
    int direction(int from, int to) const;                      // nearest of the eight
};

// ---- The weather as the armies feel it: sky.cpp, docs/weather.md -----------------------------------------------
// The ground of one day in a square, and how fast somebody gets on over it, per cent of the pace on dry ground. Whole numbers, worked out anew each day out of the seed and the date; in no file.
struct Soil {
    uint8_t mud = 0, frost = 0, snow = 0, ice = 0;              // per cent; centimetres, 250 at most: of soil frozen, of snow lying, of ice on still water
    int8_t night = 10, noon = 18;                               // degrees
    uint8_t foot = 100, ski = 100, horse = 100, wheels = 100, tracks = 100;             // by the roads that are there
};
// How the ground looks to somebody who has to go over it, in one word.
enum class Going : uint8_t { Firm, Soft, Mud, Frozen, Snow, kGoings };
const char* words(Going g);                                     // "firm", "deep mud"
struct Season {                                                 // the tables: data/campaign/weather.tsv, winter.tsv, climate.tsv. Never changes
    std::map<std::string, int> rule;
    struct Kit { std::string nation; int32_t from = 0; int16_t coat = -8, skis = 0, engine = -12; };            // coat: degrees at night down to which men in the field keep well; skis: thousandths of the infantry that has them; engine: degrees down to which engines start
    std::vector<Kit> kits;                                      // by nation "" for all others, and by date
    enum What : uint8_t { Mean, Night, Mud, Frost, Snow, Ice, Low, Fog, Stuck, kWhats };
    std::vector<std::array<int16_t, 24>> usual[kWhats];         // [square of 256 km][half month]
    bool ready() const { return !usual[Mean].empty(); }
    int marsh = 25, column = 2, lorry = 5, tank = 12, ice = 12, flowing = 60, warming = 2, colder = 5, whiter = 160, hard = 10, stone = 40, deep = 40, soft = 15;         // those of the rules that are asked for at every step: readSeason() has them out of `rule`
    int get(const char* name, int otherwise) const { const auto i = rule.find(name); return i == rule.end() ? otherwise : i->second; }
};
struct Skies {                                                  // of one day. A square is worked out when somebody asks for it, with those beside it: in peace, and in most of a war, nobody asks for most of Europe. Any thread
    int32_t day = -1000000;
    const Soil& at(int cell) const { if (!there[size_t(cell) >> 6].load(std::memory_order_acquire)) fill(cell >> 6); return soil[size_t(cell)]; }
    void fill(int strip) const;                                 // 64 squares of a row
    mutable std::vector<Soil> soil;                             // [square]; at() alone may read it
    mutable std::unique_ptr<std::atomic<uint8_t>[]> there;      // [strip]
    mutable std::mutex one;
    std::shared_ptr<const Ground> ground;
    std::shared_ptr<const Season> season;
    std::vector<int16_t> great;                                 // [what][square of 256 km], as map::Weather::Whole has them; empty: there is no table of days
    std::vector<uint8_t> low;                                   // [square of 256 km]: map::Weather::Whole::low
    std::vector<uint8_t> light;                                 // [square of 256 km]: quarters of an hour of daylight
    std::vector<int16_t> farGreat;                              // the same three of the further chart; empty: it sleeps, or nobody knows its weather
    std::vector<uint8_t> farLow, farLight;
    std::vector<const Season::Kit*> kits;                       // [nation]: what it wears that day
};

// ---- Who fights -----------------------------------------------------------------------------------------------
struct Type {                                                   // data/oob/division_types.tsv
    std::string name, id;                                       // id: the column `type`, which names its companies in company_layout.tsv
    uint8_t nation = 0;
    int men = 0, horses = 0, trucks = 0, tanks = 0, guns = 0, antiTank = 0, battalions = 0, speed = 25;    // km a day
    bool motorised = false, armoured = false;
    bool local = false;                                         // frontier guards, home guards: older men of the district, without a train of supplies. They stay near home
    enum Kind : uint8_t { Infantry, Cavalry, Mountain, Motor, Panzer, Fortress } kind = Infantry;          // read from the name
    int16_t own = -1;                                           // one a player has drawn up: Campaign::designs. These stand behind all others
    std::string base;                                           // then: the one it was made from
    mutable int8_t counts = -1;                                 // what division() has found; not saved
    bool counted() const;
    bool division() const;                                      // its army calls it one; else a brigade, a garrison, a frontier guard: tally.cpp
    const std::string& staffs() const { return base.empty() ? id : base; }       // whose staffs and columns it has
};
struct Design {                                                 // a kind of division a player has drawn up (design.hpp): whole, so that a saved war needs nothing else
    uint8_t nation = 0, kind = 0;                               // Type::kind
    int16_t what = 0;                                           // the economy's kind of division it counts as: how long it is trained
    std::string name, base;                                     // "Assault Division"; Type::id of the one it was made from: its staffs and columns are of that kind
    struct Row { std::string company, role; int16_t count = 0; bool operator==(const Row&) const = default; };
    std::vector<Row> rows;                                      // what fights in it, as in data/oob/company_layout.tsv; "rifle battalions#8": eight battalions
    int32_t men = 0, horses = 0, trucks = 0, tanks = 0, guns = 0, antiTank = 0, battalions = 0, speed = 0;
    bool motorised = false, armoured = false;
    int32_t need[nation::kKinds] = {};                          // pieces
};

// A weapon that a country has drawn up itself (src/arsenal, docs/arsenal.md): the choices, and whole what came of them, so that a saved war needs no table for it. arsenal.cpp.
struct Drawing {
    enum Sort : uint8_t { Tank, Plane, Ship } sort = Tank;
    uint8_t nation = 0;
    std::string name, base, vehicle, look, line, sketch;        // base: the model of the economy whose place it takes; vehicle: the row of the battle's table it stands for; look: what is drawn for it; line: what it is, in a sentence; sketch: its drawing (src/ui/blueprint.hpp)
    std::vector<std::string> needs;                             // programmes of data/research
    uint8_t waits = 1, instead = 1;                             // its laboratories have still to begin with it; when it is ready the works make it in the place of `base` (2: they do)
    int32_t signedOn = 0, worth = 0, metal = 0, usual = 0;      // day; thousandths against what it replaces; kg of light metal; of a hundred of those it replaces, so many fall out on a march
    arsenal::TankDraft tank;
    arsenal::Tank is;
    arsenal::PlaneDraft plane;
    arsenal::Plane flies;
    arsenal::ShipDraft ship;
    arsenal::Vessel floats;
    int32_t range = 0, minutes = 0, noise = 0, shell = 0, velocity = 0, smoke = 0;       // of its gun, for the battle: metres, minutes, thousandths, grams, metres a second
    // Its first battles, for the diary: the hour of the first one that is over, how many were there, lost, broken down by themselves, and what the enemy lost there.
    int32_t met = -1, there = 0, lost = 0, failed = 0, theirs = 0;
    std::string where;
};

// A ship in a yard of a country whose yards are in somebody's hand: yards.cpp. Work and time in thousandths of days at the usual pace.
struct Keel {
    enum State : uint8_t { Waits, OnSlip, Afloat } state = Waits;           // for her day and a slip; on it; at the quay, being fitted out
    enum Told : uint8_t { Laid, Launched, Finished };
    uint8_t size = 2, kind = 0, stopped = 0, first = 0, own = 0;            // which sort of slip; arsenal::ShipKind; own: he had her laid down
    int32_t ship = -1;                                          // Navy::ships
    int16_t yard = 0, row = -1;                                 // arsenal::Data::yards; its row in Data::laid, while the yards are nobody's
    int32_t laid = 0, cost = 0, tons = 0, given = 1000;         // the day she was laid down, or is to be; thousands of Reichsmark; thousandths of her pace last night
    int64_t work = 0, slip = 0, need = 0;                       // done; until she leaves the slip; until she is ready
    int32_t mark = 0;                                           // of whoever runs it ahead: in no file
};
// Landing craft or troop transports, built in rows by small yards beside the slips: they take hands from the ships and nothing else. begins: the day the pattern stands. paid: towards the next one, Reichsmark.
struct Row {
    uint8_t kind = 0, stopped = 0, share = 25;                  // arsenal::Data::small; per cent of the work in the yards, at most
    int32_t left = 0, built = 0, begins = 0, given = 0;         // still to be built; ready; Reichsmark that went into them last night, thousands
    int32_t lost = 0;                                           // men that craft held which are no more
    int64_t paid = 0;
};
struct Docks { uint8_t nation = 0, repairs = 0; int64_t floor = 0; std::vector<Keel> keels; std::vector<std::string> broke; std::vector<Row> rows; };       // repairs: damaged ships first; floor: the shipyards' in its economy on the day he took them; broke: treaties, by id
struct ShipPlan { std::string name; int type = -1, kind = 0, tons = 0, cost = 0, days = 0, slip = 0, arm = -1; arsenal::Vessel floats; };        // what can be laid down: Book::classes; arm: one of his own

struct TroopType {                                              // data/oob/corps_troop_types.tsv
    std::string id;
    enum Arm : uint8_t { Artillery, Infantry, AntiTank, Engineer, Scouts, Tank, Train } arm = Artillery;
    enum Moves : uint8_t { Motor, Horse, Rail, Fixed } moves = Motor;
    int men = 0, guns = 0, tanks = 0, calibre = 0;              // calibre of its main guns, millimetres
};
struct Troop {                                                  // a battalion of a corps or an army: data/oob/corps_troops.tsv
    std::string id, name;
    int16_t type = 0, hq = -1;
    uint8_t nation = 0;
    int32_t men = 0, ready = 0;                                 // ready: hour
    int16_t guns = 0, tanks = 0;
    int32_t with = -1, there = 0, cell = -1;                    // the division it supports, from which hour on; where it is
    bool held = false;                                          // the player has lent it
};
struct Heavies { std::vector<int> troops; int guns = 0, days = 0; };       // batteries of armies on quiet fronts that could come to another: guns, and the day the last is there
struct Aid { float guns = 0, heavy = 0, tanks = 0, antiTank = 0, engineers = 0, men = 0; int count = 0; };       // what troops add to a division

constexpr int kDry = 30;                                        // Unit::fuel below which a division on wheels goes no further forward. Ours
// Per cent of the enemy's strength at which divisions attack that the player has sent, by a course he has signed or by an arrow (of that: careful all of it, steady two thirds): no
// more than this, whatever their country's staffs would ask for. France's want 230, and his first attack stood for a week before two companies of frontier guards. Ours.
constexpr int kSigned = 130;
constexpr float kFire = 1.6f;                                   // what a defence that can shoot costs whoever comes at it [ours, tried with kSpends in campaign.cpp]
constexpr int kStalled = 600;                                   // Unit::cohesion below which an attack stalls. Ours                                    // country ids on the map are below this
struct Nation {
    std::string name;
    int8_t skill = 0;                                           // per cent better or worse than its numbers. Invented, see docs
    int8_t planHours = 24;                                      // from a decision at the top to movement below
    int16_t boldness = 150;                                     // attacks at this many per cent of the enemy's strength
    int16_t replace = 0;                                        // men a day a division gets back, supplied and at rest
    Nations foes, friends;                                      // by country id
    Nations opens;                                              // whose troops may cross its land and stand on it, though it is no friend
    int32_t warSince = -1;                                      // hour; -1: at peace since the start
    int32_t dead = 0, prisoners = 0, interned = 0, tanksLost = 0, planesLost = 0;      // dead: killed and wounded
    int32_t scattered = 0;                                      // men of broken units who went home or hid
    int32_t start = 0;                                          // men under arms at the start or since, for shares
    int32_t rear = 0, rearLeft = 0;                             // army troops, depots, airmen: no division has them, and they share the army's fate
    bool fallen = false;                                        // no army left in the field
    bool plans = false;                                         // its staffs begin with intentions out of plans.tsv and go by those; the others by the rule in assemble.cpp. Of the start, not saved
};

enum class Mission : uint8_t { Stand, Hold, Attack, Reserve, Withdraw, Refuge };        // Refuge: to a neutral border, and be interned
enum class State : uint8_t { Mobilising, Ready, Withdrawing, Routed, Away, OnTrain, OnShip, Destroyed, Captured, Interned, Disbanded };   // Away: in a sector opened as a company battle. Disbanded: by its own side
enum class Rail : uint8_t { None, Marching, Loading, Riding, Unloading };
enum class Reason : uint8_t { None, Worn, Tired, NoSupply, TooStrong, NoWay, Neighbours, Surrounded, Overrun };       // why a division does not get on

// Where a division was and what it did at the end of an hour: what src/campaign/deploy.* needs to know to say where each of its
// companies is now. Kept until it no longer matters: some hours after it has settled down.
struct Post {
    enum Kind : uint8_t { Rest, Line, Assault, March, Loading, Riding, Unloading, Battle, Gone, Garrison } kind = Rest;        // Garrison: at peace, in the barracks of its towns
    int8_t facing = 0;
    uint8_t slot = 0, slots = 1;                                // several of one side share a square's width: the how manieth of how many
    uint8_t shut = 0;                                           // the land behind it is not its own: staffs and columns stay close
    int32_t hour = 0, cell = -1, next = -1;                     // from this hour on
    int32_t gone = 0;                                           // thousandths of the way to `next`; hours to load or unload a train
    bool same(const Post& o) const { return kind == o.kind && facing == o.facing && slot == o.slot && slots == o.slots && shut == o.shut && cell == o.cell && next == o.next && gone == o.gone; }
};
// Where a battle left a company. `number`: in its division, as deploy::unfold() counts them; or in the battalion `troop` lent to it. Map metres; a unit vector in thousandths.
struct Place { int16_t number = 0; int32_t x = 0, y = 0; int16_t men = 0, faceX = 1000, faceY = 0; int32_t troop = -1; };

struct Unit {                                                   // a division, or a brigade that fights by itself
    std::string id, name;
    int16_t type = 0, hq = -1;                                  // corps or army it answers to
    uint8_t nation = 0;
    State state = State::Ready;
    Mission mission = Mission::Stand;
    Rail train = Rail::None;
    bool held = false;                                          // the player commands it: its headquarters leaves it alone
    bool home = false;                                          // on furlough: a cadre until `ready`
    int32_t cell = -1, next = -1;                               // on the way to `next`
    int32_t gone = 0;                                           // metres towards it
    int32_t target = -1;                                        // where it has been told to go or stand
    int32_t assault = -1;                                       // the square it attacks
    int32_t ready = 0;                                          // hour it can fight; Campaign::kNever until it is called up
    int8_t wave = -1;                                           // of Campaign::waves, counted within its country; -1: always under arms
    int32_t dismissed = 0;                                      // hour at which it is one of peace again; 0: nobody has sent it home
    int32_t camp = -1, peace = 0;                               // its garrison town, and the men it has there in peace
    int32_t detached = 0;                                       // on a task of its own until this hour: its staff leaves it alone
    int32_t men = 0, start = 0;
    int16_t tanks = 0, broken = 0, guns = 0;
    int16_t cohesion = 1000, supply = 1000, fatigue = 0, dug = 0, experience = 500;
    int16_t wait = 0;                                           // hours until a train is loaded or empty
    Mission nextMission = Mission::Stand;                       // an order on its way: nothing is done about it before it arrives
    int32_t nextTarget = -1;                                    // its square, or -1 when none is coming
    int16_t nextIn = 0;                                         // hours until it does
    // Whose: the player's, given to the division itself or by the directive of a staff he leads. Then it is carried out at any odds, see drill().
    bool told = false, nextTold = false;                        // the mission it has; the order on its way
    int8_t waited = 0;                                          // hours beside the enemy for others under the same order
    int32_t post = -1;                                          // its place on a front the player has told its army to hold: front.cpp
    bool spare = false;                                         // in reserve there
    int32_t paid = 0, left = -1;                                // with that attack: men it has lost for the present price; metres it still had to go when its staff last looked, -1: it has only just come
    bool goes = false;                                          // with the attack its army makes out of that front, and has no post meanwhile: strike.cpp
    int16_t origin = -1;                                        // the staff it came from, when he has put it under another
    Reason reason = Reason::None;
    State was = State::Ready;                                   // before its sector was opened
    int32_t sector = 0;                                         // Sector::id it is fighting in
    int8_t facing = 0;                                          // towards the enemy
    int8_t front = 0;                                           // squares of front it holds
    int16_t cut = 0;                                            // hours without a way home
    int16_t siege = 0;                                          // hours enemy troops have stood all round it: `cut` only says who owns the land
    int32_t lost = 0;                                           // men, in the last hour
    int16_t ammo = 1000, fuel = 1000;                           // as `supply`, which is food and fodder: 1000 is all its columns carry
    int16_t formation = -1;                                     // in the economy that raised it
    int32_t toll = 0;                                           // men lost since the economy last counted
    int16_t spent = 0;                                          // what weeks of battle have left in its men, horses and engines, thousandths: half of it is off the most cohesion it can have. Fatigue is a matter of a night, this of weeks out of the line
    int16_t lay = 0;                                            // hours it has lain out of the line
    int32_t stand = -1;                                         // its place on a line he has drawn for its army, until it has got there: on foot, in a train, or put off one early
    int32_t endCell = -1, endHour = -1;                         // where and when it ceased to exist
    int32_t fresh = -1;                                         // the hour it was ready, while it waits for the player to give it to somebody: waits.cpp
    std::vector<int32_t> path;                                  // squares, next last
    std::vector<Post> been;                                     // the last at the back; empty only before the first record()
    std::vector<Place> stood;                                   // at the end of its last battle, until it has settled down after it or marched away
    // In peace, once the player has moved it: station.cpp. Saved in a part of their own, and only if there is anything of it.
    bool afoot = false;                                         // out of its barracks with the men it has in peace: on the way to another garrison, or on a front. Its reservists come to it when they are called
    bool lodged = false;                                        // he has given it a garrison of its own while its army held a front: that leaves it there
    bool tents = false;                                         // no barracks where its garrison is now
    int32_t district = -1;                                      // where its garrison was before he moved it, and its reservists live; -1: it is there
    int32_t bound = -1, leaves = 0;                             // the garrison it is to have; the hour it sets out, there or home
    int32_t parts = 0;                                          // stood down on a front: the hour its reservists go home; 0: there are none
    // On a front on which nothing moves: quiet.cpp. Saved in a part of their own, and only where Campaign::calms is set.
    int16_t weary = 0;                                          // of the line, the waiting and the work, thousandths: half of it is off the most cohesion it can have
    int16_t away = 0;                                           // of its men, thousandths: behind the line, at school or on leave; back within a day when it is attacked
    int16_t nose = 0;                                           // how well its patrols know what lies opposite, thousandths; ask knows(), for it is worth something only near the place where they learnt it
    int32_t nosed = -1;                                         // that place: where the division lay
    int32_t sent = -1;                                          // the hour its general staff last sent it to another part of the border: general.cpp
    int32_t raided = -1, foray = -1;                            // the hour somebody last raided it; the hour of its own last raid
    int16_t theatre = -1;                                       // which one of its country's book it belongs to: Theatre::id, supreme.cpp; -1: not in the book yet
    bool gone_() const { return state >= State::Destroyed; }
    bool inField() const { return state < State::OnTrain; }     // holds ground
};

struct Leg { std::string name; int32_t cell = -1, end = -1; };  // a place to take, or a line to hold from cell to end
// Demonstrate: only where the enemy is weak, and not far. Delay: give ground slowly. Withdraw: to the line at once. Halt: stop where they are.
enum class Stance : uint8_t { Stand, Attack, Hold, Demonstrate, Delay, Withdraw, Halt, kStances };
// What the player lays down for a headquarters. Everything but the stance may be left out, and is then the staff's to choose.
struct Directive {
    Stance stance = Stance::Hold;
    int32_t objective = -1;                                     // Attack: the square to take
    std::vector<int32_t> axis;                                  // Attack: squares to pass on the way there, in order
    std::vector<int32_t> line;                                  // Hold, Delay, Withdraw: the line to stand on, from one end to the other
    std::vector<int32_t> left, right;                           // boundaries, in the direction of the attack: its divisions stay between them
    // Hold: the border with these countries (bits), wherever it moves, in peace too: front.cpp. From one place of it to another, or all of it. 0: the line as it is drawn.
    Nations against;
    int32_t from = -1, to = -1;
    // Attack out of a front its army holds (`against`, `from` and `to` as there): some keep it manned, the others go, strike.cpp. When, and at what price in men.
    int32_t begins = -1;                                        // hour of the calendar; -1: as soon as it is there
    enum Price : uint8_t { Careful, Steady, Any, kPrices } price = Any;
    int16_t many = 0;                                           // divisions that shall go; 0: as many as the price allows
    // docs/orders.md step 5.
    bool ahead = false, onward = false;                         // saved, and not looked at yet
    std::vector<int32_t> after;                                 // the goals that follow
};
// A front as it lies today. pieces: our squares from left to right as we look at the enemy.
struct Border { std::vector<std::vector<int32_t>> pieces, rings; };
struct FrontView {
    std::vector<std::vector<int32_t>> pieces;
    struct Part { int32_t unit; int piece, first, last; float load, men; };     // squares `first` to `last` of a piece are this division's, -1: nobody's; km a battalion, a river or works counted as less, enemies known there as more; battalions fit to fight
    std::vector<Part> parts;
    float need = 0, men = 0;                                    // of all: kilometres, and battalions fit to fight
    std::vector<int32_t> reserve;                               // divisions
};
// What an army does while nothing moves before it: quiet.cpp. Usual: nobody has said anything, and it does a little of everything.
enum class Duty : uint8_t { Usual, Dig, Train, Patrol, Rest, kDuties };
// The account of one attack, strike.cpp. turn() makes it new: nothing of it outlives the attack. What each division has paid and how far it had to go stands with the division (Unit::paid, left).
struct Account {
    int32_t began = -1;                                         // the hour it set off
    int32_t total = 0, fallen = 0;                              // men lost with it in all; and of the present price, by divisions that are no more
    int32_t reckoned = 0, by = -1;                              // what its staff thought: men, and the hour it is there
    int32_t gain = 0, best = 0, bestAt = -1, dryAt = -1;        // metres they have come nearer on the average, the most so far, and when that was; since when most of them have nothing left to shoot or drive with
    uint8_t heard = 0;                                          // what he has been asked on the way already, bits: the way is open; a flank is bare
    int32_t beside = -1, lapsed = -1;                           // where that flank is, while the question lies there; the hour a question was no longer so
    bool through = false;                                       // his answer: those on wheels do not wait
};
struct Hq : Account {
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
    // The courses its staff weighed when it last looked, best first. The same data draws them, changes them and runs them.
    struct Arrow { int32_t hq = -1, from = -1, to = -1; };      // a corps (or the loose divisions of the army itself) and where it goes
    struct Option {
        std::string name;                                       // "Close the pocket at Radom"
        Plan plan = None;
        int32_t objective = -1;
        int16_t score = 0, chance = 0, days = 0;                // chance per cent, by the staff's reckoning
        std::vector<Arrow> arrows;
    };
    std::vector<Option> options;
    // The player's hand on it
    bool held = false;                                          // runs under `order`; its staff works out the details only
    bool asks = false;                                          // lays its options before the player and goes on as before until he approves one
    Directive order;
    int16_t orderIn = -1;                                       // hours until `order` arrives; -1: it has, or there is none
    // What it goes by. `order` is what he has signed last; until that arrives the one before it runs, or if there was none, its staff's own plan.
    bool runs = false;
    Directive running;
    // Its attack, strike.cpp. turn() alone changes the phase, and all that hangs on it.
    enum Phase : uint8_t { NoAttack, Signed, Gathers, Goes, Halted, Rests, Stands, kPhases };
    uint8_t phase = NoAttack;                                   // signed; those who go stand ready for its hour; on its way; halted by the player with its plan kept; rests until `begins`; has stopped by itself, and he is asked
    enum End : uint8_t { Under, AtGoal, Paid, Dry, Held, Alone, CutOff, Nobody, kEnds };        // the seven reasons of docs/orders.md, rule 17
    uint8_t ended = 0;                                          // why, an End. After it has reached its goal until he has answered
    bool own = false;                                           // this staff was raised by him
    int32_t settled = 0;                                        // until this hour a new staff is slow: groups.cpp
    Option chosen;                                              // approved by the player; plan None: nothing
    int32_t chosenUntil = 0;
    static constexpr int16_t kNever = -2;
    int16_t was = kNever;                                       // a corps he has put under another army: the one it came from, -1 none. groups.cpp
    Stance ownStance = Stance::Stand;                           // what its staff had in mind before the player took it
    std::vector<Leg> ownLegs;
    // Only in a war where the player's armies wait for him (Campaign::waits, waits.cpp): what he has said to this one, what it wants of him, and its task so far.
    enum Leave : uint8_t { Unsaid, Stays, ByStaff, ByCourse, kLeaves } leave = Unsaid;      // nothing yet; wait here; go by your staff's plan; one course, `chosen`, to its end
    enum Wants : uint8_t { Nothing, Begins, Reached, HeldUp, Chance, Pressed, Rested, kWants } wants = Nothing;
    int32_t asked = -1;                                         // the hour it last came to him; -1: never in this war
    int32_t since = -1, due = -1, cost = 0;                     // of the task: the hour it began, the hour its staff promised, men lost since
    int32_t near = 999, nearAt = -1;                            // the closest it has come to its goal, in squares, and when
    std::string said;                                           // what it has to say to him, one or two sentences
    // An attack he has signed in peace on somebody's land: station.cpp. It begins with that war, once most of its divisions have their men.
    bool prepared = false;
    Directive plan_;
    int32_t planSince = -1;                                     // the hour that war came
    Nations only;                                               // countries it has been sent against, and nobody else: resolve.cpp. 0: whoever is its enemy
    int32_t bled = 0;                                           // men lost in counter-attacks that gained nothing, as far as it remembers: restraint.cpp
    // While its front is quiet: quiet.cpp. Only where Campaign::calms is set.
    Duty duty = Duty::Usual;
    bool ordered = false;                                       // by the player; else its staff has chosen
    enum Wish : uint8_t { Content, Idle, Finished, Worn, kWishes } wish = Content;          // it asks what to do: nobody has told it; there is no more to be had from that; its men have had enough
    int32_t dutySince = -1, stirred = -1, wished = -1, warned = -1, shown = -1, thin = -1;  // hours: when that began; it last moved or fought; it asked last; it reported an attack being prepared; a thin place in his line, and which square that was
    struct Week { int32_t hour = -1, lost = 0; int16_t made = 0, skill = 0, heart = 0, named = 0; } week;       // as it was when it last reported; lost: men on patrols and raids since
    std::string word;                                           // what came of the last week, one sentence
    Nations foes;                                               // of its country when it was last looked at: another war is another front
    int32_t chance = -1, chanceAt = -1; int16_t chanceIs = 0;
    int16_t stood = 0; int32_t stoodAt = -1;                    // how many of their divisions really stood opposite, and when that was counted
     // the attack it last asked for while it had a duty or was told to wait: where, when, and how it stood, per cent
};

const std::string& adjectiveOf(const std::string& country);     // "German": of the names of data/oob
struct Sighting {                                               // everything an interface may show of a foreign division
    int32_t unit = -1;                                          // a handle, to keep a counter's place on the screen; nothing else may be read from it
    uint8_t nation = 0;
    int32_t cell = -1, hour = 0;                                // where it was, and when
    bool peacetime = false;                                     // from the files of peace: the place is good to 30 km at best
    bool old = false;                                           // nobody has seen it for days: on its card and no more
    Report::Source by = Report::Eyes;                           // who brought it
    int8_t heading = -1;                                        // one of the eight directions, if it was marching
    bool known = false;                                         // is the kind known?
    Type::Kind kind = Type::Infantry;
    bool brigade = false;
    int men = 0;                                                // an estimate, rounded to thousands; 0: no idea
    std::string name;                                           // empty until it has been identified
    int32_t hq = -1;                                            // its corps or army, when identified
};

// ---- In the air -----------------------------------------------------------------------------------------------
constexpr int kZone = 4;                                        // squares a side: 32 km
enum class Role : uint8_t { Fighter, Bomber, Dive, Recon, Transport };        // the economy counts the first four
// The last three only by an order: harbours and ships (the navy's rules: sea.cpp), works, and the sky over one's own country.
enum class Sortie : uint8_t { Rest, Superiority, Support, Interdiction, Scout, Rails, Airfields, Supply, Ports, Works, Home, kSorties };
struct AirOrder {                                               // for the troops of a corps, army or army group, or at a place. Rest: none of it flies
    Sortie what = Sortie::Rest;
    int hq = -1, cell = -1;
    int16_t reach = 0, keep = 0;                                // kilometres about `cell`: all that lies there; per cent of what is fit to fly that stays on its fields
    bool night = false, alone = false;                          // by night; alone: its fighters do not go with its bombers but stay over their own fields
};
// A raid on works, kept with what it did and what is known of it. Whoever flew it.
struct Strike {
    int32_t hour = 0, cell = -1, tons = 0;
    uint8_t by = 0, on = 0;
    bool night = false;
    int16_t planes = 0, lost = 0, dead = 0;                     // dead: people of the town
    int16_t harm = 0, claimed = 0, seen = -1;                   // thousandths of the works there out of action: in truth, as the crews reported, and as photographs show; -1: none yet
};
struct AirHq {                                                  // an air fleet, division, brigade or district: data/oob/air_units.tsv
    std::string id, name, commander;
    uint8_t nation = 0;
    int16_t parent = -1;
    bool held = false;                                          // it has an order, and all groups below it follow that
    AirOrder order;
};
struct AirMove { int32_t hour = 0, wing = 0, cell = 0; bool done = false; };       // a squadron that goes abroad once its country is at war: data/oob/air_moves.tsv
// What a group has done: aircraft sent out and lost, damaged so that they stand in the hangar, enemies destroyed on their fields (nobody counts those
// shot down in the air: the losses of both sides there come from one rate), junctions put out of use, tonnes brought.
struct AirToll { int32_t flown = 0, lost = 0, hurt = 0, shot = 0, cuts = 0, tons = 0; };
struct Wing {                                                   // a Gruppe, a squadron
    std::string name, plane;                                    // "I./StG 2", "Ju 87B"
    int16_t air = -1;                                           // its command, in airHqs
    int16_t ready = 0;                                          // of `planes`: fit to fly
    uint8_t nation = 0;
    Role role = Role::Fighter;
    int16_t planes = 0, start = 0, quality = 100, reach = 300;  // kilometres
    int32_t cell = -1;                                          // airfield
    int32_t zone = -1;
    Sortie sortie = Sortie::Rest;
    AirToll today, total;                                       // since five this morning; on all days before
};
constexpr int kSides = 4;                                       // groups of friends at war
struct Zone { int16_t support[kSides] = {}, harm[kSides] = {}, planes[kSides] = {}; int8_t control = -1; };        // by the side that flies; per cent

// ---- The rest of the world ------------------------------------------------------------------------------------
struct Turn {                                                   // one line of data/oob/timeline.tsv
    int32_t hour = 0;                                           // midnight of its day, on the calendar
    uint8_t nation = 0;
    enum What : uint8_t { Note, War, Mobilise, Enter, Peace } what = Note;
    int8_t choice = 0;                                          // the player's: 1 do it, -1 do not. 0: as history had it
    uint8_t against = 0;
    std::string text, condition, fallback;
    int8_t done = 0;                                            // 1 happened, 2 did not
};
struct Answers { uint8_t nation = 0, victim = 0, by = 0; int days = 0; bool war = true; std::string text; };       // one line of data/campaign/answers.tsv
struct Change {                                                 // one line of data/oob/unit_changes.tsv
    int32_t hour = 0, ready = 0;
    enum What : uint8_t { Rename, Convert, Into, Furlough, Disband } what = Rename;
    std::string id, name;                                       // of a division or a headquarters
    std::vector<std::string> into;
    int type = -1;
    std::string needs;                                          // what must have happened in this war first, see Campaign::caused(); empty: a decision of its staff, on its day
};
struct Rebuilt { std::string id; bool invaded = false; std::vector<std::string> from; };       // formed only because others were lost: data/oob/rebuilt.tsv
struct Passage { int unit; int32_t hour, cell; };              // by sea, on a known date: the British Expeditionary Force
struct Event {
    int32_t hour = 0, cell = -1;                                // -1: nowhere in particular
    std::string text;
    enum What : uint8_t { Note, War, TownFalls, Lost, Interned, FallsBack, Strikes, Arrives, Garrison, Fallen, Asks, Done, Stuck, Demand, Fought, Raid, Sea, Front, Line, Word, Treaty, Exile, Freed, Broken, Secret, Person, Shore } what = Note;       // Secret: what a service has heard, and what has become of its people: service.cpp. Person: of a commander: people.cpp
    uint8_t nation = 0, other = 0;                              // whose news it is, and against whom
    int8_t weight = 1;                                          // 0 detail, 1 worth a line, 2 worth slowing down for, 3 worth stopping for
    int32_t unit = -1, hq = -1;
    bool secret = false;                                        // only its own side knows
    int8_t minute = 0;                                          // of the hour, where that is known
    int32_t squadron = -1;                                      // of Sea: whose it is. Treaty: which of Affairs::treaties. Exile: a government goes abroad (other: to whom). Freed: a land is its own again (other: who had held it). Broken: an armistice or a peace (other: with whom). Word: what an ally answers to a request (nation: whose answer, other: who has asked)
};
// Losses of a day, for graphs. Totals are in Nation.
struct Toll { int32_t day = 0; uint8_t nation = 0; int32_t dead = 0, prisoners = 0, interned = 0, scattered = 0, tanks = 0, planes = 0; };

// ---- Answers to the player ------------------------------------------------------------------------------------
enum class Answer : uint8_t { Yes, Gone, InBattle, OnTrain, Mobilising, Fortress, Water, Neutral, NoWay, NoRail, Foreign, NoForces, NotNow, TooNear, NoStation, OnShip, Worn, Empty, Local, Treaty, Where, Ours, kAnswers };
const char* words(Answer a);                                    // "neutral ground", for the pointer
struct Reply {                                                  // to an order, or to the question what an order would do
    Answer answer = Answer::Yes;
    int arrives = 0;                                            // hours until the troops have it
    int march = 0;                                              // hours on the road after that; fighting not counted
    int contact = 0;                                            // of these until it stands before the enemy it is to attack
    int odds = 0;                                               // per cent: our strength near the target against what is known there. 0: nothing known
    // What the staff thinks of an attack. It is carried out all the same.
    int foe = 0, lose = 0;                                      // men known to stand there; men of ours it reckons to lose in the first day of it. 0: no idea
    bool works = false;                                         // they have works
    bool rail = false;                                          // it goes by train: considerStation()
    Reason lack = Reason::None;                                 // what the division is short of
    std::vector<int32_t> way;                                   // squares, from the unit to the target
    operator bool() const { return answer == Answer::Yes; }
};
struct Progress {                                               // how a division gets on with its task
    enum Doing : uint8_t { Idle, Marching, Fighting, Resting, Stuck, Arrived, ByRail, InBattle, Gone } doing = Idle;
    Mission mission = Mission::Stand;
    int target = -1, hours = 0;                                 // hours: still to march
    Mission nextMission = Mission::Stand;                       // an order on its way, if nextTarget >= 0
    int nextTarget = -1, arrives = 0;
    Reason reason = Reason::None;                               // when Resting or Stuck
};
const char* words(Reason r);                                    // "the enemy ahead is too strong"
const char* words(Progress::Doing d);
const std::string& english(const std::string& town);           // "Warsaw": the map has Warszawa, every sentence the name a reader of English knows
const char* words(Duty d);                                      // "digs and builds"
struct Decision { int turn; int hour; std::string text; bool taken, refused; };         // a step of the player's own country in the timeline


// ---- A sector handed to the company battle, and what comes back -----------------------------------------------
struct Force { int unit; int men, tanks, guns, cohesion, supply, fatigue, dug, experience, facing; Mission mission; int cell, assault, target = -1, ammo = 1000, fuel = 1000; };
struct Sector { int id = 0, cell = -1, reach = 0, hour = 0; std::vector<Force> forces; };
struct Outcome { struct Lent { int troop, men, guns, tanks, prisoners = 0; }; std::vector<Lent> troops; struct Line { int unit, men, tanks, broken, guns, cohesion, supply, fatigue, cell, prisoners = 0, ammo = -1, fuel = -1; }; std::vector<Line> lines; int hours = 0, sector = 0; };        // men: left; prisoners: of those lost; ammo, fuel -1: as before

// ---- The country behind an army: Germany's war economy, src/nation ---------------------------------------------
// Once a day the campaign tells it what the fronts used and lost and which regions are held; it answers with shells, fuel,
// men, weapons and new divisions. Without `files` there is none: transport alone limits supply, and men come as Nation::replace says.
int64_t shellLoad(const Type& t);                              // kilograms its columns carry when full
int64_t fuelLoad(const Type& t);
constexpr int kParts[nation::kShells] = {180, 330, 300, 50, 50, 90};     // how an army's shells divide; the same as in data/nation/events_history.tsv
struct Country {
    std::shared_ptr<const nation::Files> files;                 // these three never change, but by a design: Campaign::learn()
    std::shared_ptr<const nation::Files> plain;                 // then: as they were read
    std::vector<std::vector<int32_t>> regions;                  // [region]: squares that decide who holds it
    std::vector<std::vector<int16_t>> kinds;                    // [Type]: divisions of the economy it stands for
    uint8_t nation = 0;
    std::string id = "DE";                                      // as in data/states/powers.tsv and data/countries
    bool raises = true;                                         // new divisions come out of it. Not yet for the others (docs/accounts.md, step A): they come as the calendar or their causes have them, and it mans and arms them
    std::vector<uint8_t> front;                                 // [cell]: of its fronts, the one this square belongs to
    float share[nation::kFronts][2] = {};                       // this hour: how much of what is wanted its depots can give, shells and fuel
    nation::Economy economy;
    int8_t planHours = 0;                                       // of its staffs when they have officers enough; from the files
    uint8_t following = 1;                                      // history's decisions, until the player signs his own
    std::vector<uint8_t> taken;                                 // [event of the economy's file]: done
    struct Depot {                                              // at the railheads of a front, kilograms and men
        int64_t shells[nation::kShells] = {}, fuel = 0, avgas = 0, men = 0;
        int64_t usedShells = 0, usedFuel = 0, usedAvgas = 0;    // today
        int64_t dayShells = 0, dayFuel = 0, dayAvgas = 0;       // a usual day
    } depot[nation::kFronts];
    int64_t tanks = 0, guns = 0, planes[4] = {};                // arrived and not yet handed out, thousandths; planes by Role
    int32_t countedTanks = 0, countedTaken = 0;                 // written off so far; prisoners, interned and scattered so far
    int32_t countedGuns = 0, countedPlanes[4] = {};             // with the troops and by Role with the squadrons, yesterday
    int64_t onLeave = 0;                                        // men of divisions on furlough
    std::vector<int32_t> since;                                 // [region]: day it was taken, -1 before
    std::vector<int32_t> waiting;                               // formations that are ready and have no place to stand
    int32_t metres = 0;                                         // of track the railway troops can relay in a day
    nation::Demand asked;                                       // on a usual day lately; for forecasts
    // Of one whose books are made by the rule (lands.cpp): its tables, from which day they tell, and what each Type counts as in them. In a file they stand whole, so that a saved war needs no table for them.
    std::shared_ptr<const nation::Shelf> rule;
    int32_t ruled = 0;
    std::vector<int32_t> typed;
    explicit operator bool() const { return files != nullptr; }
    nation::Front frontOf(int cell) const { return nation::Front(front.empty() ? 0 : front[size_t(cell)]); }
};

// A treaty that moves a border. Areas are those of map::World::areas.
struct Terms {
    std::vector<uint8_t> areas;                                 // handed over in this order
    uint8_t from = 0, to = 0;
    int days = 0;                                               // the last of them so many days from now; 0: all at once
    enum Army : uint8_t { Keeps, Disbanded, Joins } army = Keeps;       // the troops standing there, and all of them when the country is no more: go home, are sent home, or serve the other
};
// Mobilisation: a country's army comes in waves, each so many days after the order (data/oob/mobilise.tsv). No date brings anybody.
struct Tally {                                                  // tally.cpp
    int divisions = 0, smaller = 0;                             // what is there: those that their army calls divisions; brigades, regiments, garrisons and frontier guards
    int coming = 0, asleep = 0, raising = 0;                    // of the first: called up and not ready yet; not called up. Beside them: being raised by its works and depots, not there yet
    int64_t men = 0, full = 0;                                  // in all of them, and by their establishment
    bool columns = false;                                       // a country at war with itself, whose troops go in columns: they are what it has instead of divisions
    int bodies() const { return divisions + smaller; }
    int percent() const { return full ? int(men * 100 / full) : 100; }
    std::string words() const;                                  // "73 divisions and 32 brigades and garrisons"
};
// What a country buys abroad and has brought by ship, a month, kilograms: tally.cpp.
struct Cargo {
    int64_t plan = 0, comes = 0, waits = 0, stopped = 0, sunk = 0;      // what is bought; what arrives; what lies in port, for a convoy or for fear; what the enemy's fleet stops; what goes down
    std::array<std::pair<int64_t, int64_t>, nation::kMats> goods{};     // [Mat]: what is bought, and what arrives
    bool spoken = false;                                        // before the first night nobody has reckoned yet what the seas are like
    int percent() const { return plan ? int(comes * 100 / plan) : 100; }
    std::string why() const;                                    // "the rest waits for convoys"; empty when nearly all of it comes
};
struct Wave { uint8_t nation = 0; int16_t first = 0, last = 0, divisions = 0; std::string name; };       // half days until its first and its last division can march
// Armies on their way to another border, by rail, for an attack that is planned or because their old enemy has fallen.
struct Deployment { int32_t hour = -1; uint8_t nation = 0; Nations against; std::vector<int32_t> hqs, place; };            // hour of the attack, -1: none; each army, and the square at the border it goes to
// An attack that a government led by the computer has resolved: resolve.cpp. What it is, which way and where stay what they were on that day, whatever the odds say later, until it
// has begun and is over, or is dropped. Its armies stand in a Deployment of their own with the same hour and the same `against`; those that only guard stand in one without an hour.
struct Resolve {
    uint8_t nation = 0, foe = 0;                                // foe: whom it is made to get at; 0: only those it goes against
    bool around = false;                                        // through neutral countries, not straight at him
    Nations against;                                            // on whom it is on that day
    bool rests = false;                                         // begun, and stopped by its staff: they are too strong. It goes on when they are not
    int32_t row = -1, hour = -1, place = -1, begun = -1;        // of data/states/acts.tsv, -1: of offensive.cpp, over a border or a front they share; the hour of the attack; the thinnest place of his border on that way; the hour it began
    // Of offensive.cpp alone.
    int32_t goal = -1;                                          // the first great place beyond
    Nations with;                                               // who goes on the same day
    bool onlyWith = false, waited = false;                      // it goes only if the player's army does; it stands ready and has said so
    int16_t weak = 0, idle = 0, asked = 0;                      // days on which it was too weak; weeks in which there was no reason for it; what the player's word weighs in it
};
// What the player has asked of an ally: to attack by a day. And two short memories of offensive.cpp: whom somebody has just stopped attacking, and who has just proposed an attack to the player.
struct Appeal { uint8_t ally = 0; int32_t by = -1, due = -1, heard = -1, again = -1; std::string said; };       // due: answered in that hour, -1: it is
struct Rested { int32_t until = -1; uint8_t nation = 0, foe = 0; };
// Troops of a country in the land of an ally over the sea: allies.cpp.
struct Overseas {
    enum Why : uint8_t { Sends, Peace, ByLand, Enough, Harbours, Keeps, Untrained, Ships, Dangerous, Lost, Depots, Busy, kWhys };       // why nobody else goes just now
    uint8_t nation = 0, host = 0;
    int32_t hq = -1;                                            // its staff there; -1: nobody has landed yet
    static constexpr int32_t kNot = -1000000;
    int32_t since = kNot, saidAt = -100000;                     // hour it was resolved, kNot: nothing yet but words; when it last said why no more come
    bool begun() const { return since > kNot; }
    Why why = Sends, told = Sends;
    Nations against;                                            // the stretch they hold, as Directive has it
    int32_t from = -1, to = -1, place = -1, quay = -1, chosen = -1000000;      // place: where they are wanted; the harbour they come by, and the hour it was chosen
    int16_t many = 0;                                           // divisions it was measured for
    bool asked = false;                                         // the ally has pointed at it
    bool leaves = false, over = false;                          // on the way home, since `left`; nothing left to do
    int32_t left = -1, strikes = -1, goal = -1;                 // the hour a blow of its staff's own began; the square an army of the ally attacks beside them, when they go with it
    // What the ally has asked of it, and what it has said. One request at a time; the same one again within kAgain days has the same answer, unless his front has broken since.
    enum Plea : uint8_t { Nothing, More, Place, kPleas };
    uint8_t plea = Nothing;                                     // lies there, and is answered in the hour `due`
    int32_t due = -1, first = -1, last = -1;                    // Place: the two ends he has pointed at
    int32_t heard[kPleas] = {-100000, -100000, -100000};        // the hour it last answered that
    int32_t again[kPleas] = {-100000, -100000, -100000};        // and from when on it may be asked anew
    bool broken[kPleas] = {};                                   // and whether his front was broken then
    std::string said;                                           // in what words
    int16_t promised = 0, extra = 0;                            // divisions it has promised and not sent yet; tenths it keeps fewer at home for them
    int32_t by = -1;                                            // the hour by which they are to sail
    // Of the player's own country: nothing goes without his word. What the ally asks for, until when, when he last asked; and what the player has agreed to.
    int16_t wants = 0, agreed = 0;
    int32_t until = -1, wantedAt = -100000, agreedAt = -1;      // agreedAt: when he said so, or the last of them sailed
    bool wantedBroken = false;
    uint64_t corps = 0;                                         // whose arrival has been told, by bit
    std::vector<int32_t> bound, lands;                          // divisions told off for it that have not landed; the hour each was reckoned to be ashore
    std::vector<uint8_t> given;                                 // and whether it goes for a promise or for the player's yes: turned back, it is owed again
};
const char* words(Overseas::Why w);

// A landing on an enemy's shore, or men who are taken off one: landing.cpp; the rules are in shores.hpp. docs/landings.md
struct Landing {
    enum Phase : uint8_t { Gathers, Sails, Storms, Ashore, Over, kPhases } phase = Gathers;
    enum End : uint8_t { Under, Joined, Thrown, CalledOff, Done, Lost, kEnds } end = Under;         // Joined: the beachhead has become a front like any other; Done: whoever could be taken off is home; Lost: nobody is left there
    struct Part {                                               // one division of it
        enum Is : uint8_t { Waits, Boards, Wades, OnLand, Back, Gone, kIs } is = Waits;       // for ships; told off to them or on the way; under fire on the beach; it has the beach; turned back, or home; it is no more
        int32_t unit = -1, beach = -1, first = -1, was = -1;    // the square where it goes ashore; the hour of its first man there; the staff it came from
        int32_t men = 0, ashore = 0;                            // when it set out; on land by now. Of those who are taken off: on board by now
        int32_t fallen = 0, drowned = 0, taken = 0;
        bool flies = false;                                     // it comes by air
    };
    int32_t id = 0, place = -1, port = -1, hq = -1;             // the square he pointed at; the harbour it is after, -1: none; its staff
    uint8_t nation = 0, foe = 0;
    bool away = false, surprise = false;                        // away: men are taken off. surprise: on the first morning of a war, straight into harbours
    int32_t ordered = -1, hour = -1, begun = -1;                // hour: of the first men ashore; begun: when that was
    std::vector<Part> parts;
    Nations known;                                              // who on the other side has noticed that something is being prepared
    int32_t portAt = -1, towed = -1;                            // the hour the harbour was ours; from when on one that was brought along works
    int32_t brings = 0, needs = 0;                              // tonnes a day that come in, and that those ashore need
    int16_t ships = 0, sunk = 0, delays = 0, guns = 0, tanks = 0;       // delays: days it has been put off by the weather; guns, tanks: left behind on a beach
    std::string name;                                           // "Narvik", "east of Wilhelmshaven"
    static std::string at(const std::string& name) { return name.find(" of ") == std::string::npos ? "at " + name : name; }
    std::string at() const { return at(name); }                 // after "the landing"
    bool live() const { return phase != Over; }
    int sum(int32_t Part::*what) const { int n = 0; for (auto& p : parts) n += p.*what; return n; }
};

// The supreme command of a country: its theatres, found on the map and not written, and the one task that each division has in one of them (supreme.cpp). The sum is src/command.
struct Theatre {
    int16_t id = 0;                                             // it keeps it as long as there is one like it; 0 is home
    command::Kind kind = command::Kind::Home;
    uint8_t foe = 0;                                            // who could come there; of Abroad: the ally whose land it is
    Nations by;                                                 // whose land lies beyond the border
    std::vector<int32_t> cells;                                 // of our side, from one end to the other, not every one
    int32_t since = -1;                                         // the hour its present task began
    command::Line line;                                         // the plan, and its reasons. Strength in tenths of Campaign::power()
    int32_t now = 0;                                            // what is there or on the way there now: line.here is as it was when the plan was made
    bool gets() const { return line.wants > line.here; }        // the plan sends somebody there
    int32_t lacks() const { return (gets() ? line.wants : std::min(line.wants, line.needs)) - now; }           // below 0: nothing
    int32_t middle() const { return cells.empty() ? -1 : cells[cells.size() / 2]; }
};
struct Book {
    uint8_t nation = 0;
    int32_t made = -1, due = -1;                                // hour of the plan; it is looked at again in that hour, or when something happens
    uint64_t mark = 0;                                          // what the world was like: another one is something that has happened
    int16_t ids = 0;                                            // the last given
    int32_t unit = 0;                                           // strength of a whole division, on the average
    int32_t keeps = 0;                                          // tenths of divisions that stay at home, trained or not
    bool open = true;                                           // somebody could come: then the untrained do not count for much
    std::vector<Theatre> theatres;                              // home first
    std::vector<states::Can> cans;                              // what it answers its government, one for each it thinks of
    const Theatre* at(int id) const { for (auto& t : theatres) if (t.id == id) return &t; return nullptr; }
    Theatre* at(int id) { for (auto& t : theatres) if (t.id == id) return &t; return nullptr; }
};
// What a division is there for: exactly one task, and until when it is left alone with it.
struct Errand { command::Task task = command::Task::Keep; int16_t theatre = 0; int32_t until = -1; };
struct Assembly { int wanted = 0, there = 0, riding = 0, byThen = 0; };         // divisions: planned for it, behind that border, on the way, there by that hour as the railways carry them
// A division that does not stand on the first day of a start in peace (growth.cpp). wave < 0: it is raised for good when `needs` hold; else it comes with that wave of the call-up.
struct Growth {
    Unit unit;
    std::string from;                                           // id of the one that gives it its cadre
    states::Facts needs;
    int16_t after = 0, takes = 0;                               // days: from the last of them until the order, in history; from the order until it stands
    int16_t wave = -1, days = 0, arms = 100;                    // days from the call-up until it can march; per cent of its weapons then
};
struct Handover { int32_t hour = 0; uint8_t area = 0, from = 0, to = 0; Terms::Army army = Terms::Keeps; };      // still to come
struct Guest { int32_t until = 0; uint8_t a = 0, b = 0; };      // each may cross the other's land for the time of a handover

// A power beyond the chart as it stood on the first day, out of data/world: beyond.cpp. What of it comes to the chart are divisions, ships and aircraft like any others.
struct Beyond {
    std::string id, capital, government, kind;                  // of data/world/countries.tsv; kind: state, dominion, warlord ...
    uint8_t nation = 0;                                         // its number, from kFar on; 0: a land of the chart, which has no say of its own yet
    int64_t people = 0;
    int32_t men = 0, tons = 0;                                  // of its divisions and brigades; of its warships
    int16_t divisions = 0, brigades = 0, planes = 0;
    int16_t ships[6] = {};                                      // battleships, aircraft carriers, cruisers, destroyers, submarines, others
    bool arms = false;                                          // it makes guns and aircraft enough to sell some
    double lon = 0, lat = 0;                                    // of the capital
    states::Bits near;                                          // whose land touches its own
};

// What a power's parliament or cabinet has laid down about arms, loans and trade: data/world/states/laws.tsv, America's neutrality before all.
struct Law {
    int8_t power = -1;
    std::string id, kind, text, effect;                         // effect: "arms:none; loans:free", as the table has it
    int32_t from = 0, until = INT32_MAX;                        // days, where no act brings it or ends it
    int16_t act = -1, ends = -1;                                // rows of states::Data::acts
    states::Facts needs;
};

// Wars beyond the chart, told by land that changes hands until a chart of their own comes: afield.cpp.
struct Piece {                                                  // one of the globe's areas, or a whole colony. Never changes
    std::string name, key, town;                                // key: by which a saved war knows it, whatever pieces there are later. town: falls before the whole does; may be empty
    std::vector<uint16_t> areas;                                // of map::Globe::areas
    std::vector<int16_t> beside;                                // pieces it borders on
    uint8_t owner = 0, first = 0;                               // whose it is by right, and who held it on the first day: country numbers
    int32_t people = 0;                                         // thousands
    int16_t question = -1;                                      // states::Data::questions: when that is settled without a war, whoever asked has it
    int16_t rough = 100;                                        // how much harder to take than a plain, per cent
    bool hub = false, coast = false, inland = false, line = false, oil = false;       // inland: its coast is no place to land. line: a railway or a river for steamers. oil: wells enough for a power
    int8_t wet[2] = {};                                         // months of the rains, first and last; 0: none
    float lon = 0, lat = 0;
};
struct Afield {
    struct Way { uint8_t nation = 0; int16_t worth = 0, hold = 0, strikes = 0; int32_t called = 0, grows = 0, most = 0, men = 0; bool bands = false; int16_t store = 0; std::string stop; };       // data/world/states/war.tsv; men: out there on the first day; store: days its oil lasts once the event `stop` has cut it off, 0: it has its own
    std::vector<Piece> pieces;
    std::vector<Way> ways;
    std::vector<uint16_t> realm;                                // [country]: which of map::Globe::realms it is; 0: none
    std::map<std::string, int16_t> quays;                       // the piece a harbour of the oceans (data/navy/oceans.tsv) lies in
};
struct FarHost { uint8_t nation = 0; int32_t men = 0, calls = 0, lost = 0, owed = 0, band = 0, raid = -10000, took = -10000; };      // an army in such a war; calls: trained men at home who are on their way to it; lost: since it began; owed: places that are to be filled again; band: its men when its partisans last struck; raid: until which day they strike; took: day of its last gain
struct FarPush { int16_t piece = 0; uint8_t by = 0; bool town = false; int32_t since = 0, done = 0; static constexpr int kOver = -10000; bool over() const { return done == kOver; } };      // an attack on a piece: whether its town has fallen; from which day; thousandths. over: beaten back on that day, and remembered for a while

// What a government has said about such a war of its own (states::What::Order, "afield:..."): of what its staffs would do and call up so many per cent until that day, no attack at all until that day, and days of oil more or fewer in its tanks, which add up.
struct FarWord { uint8_t by = 0; int16_t strikes = 100, called = 100, oil = 0; int32_t strikesTo = 0, calledTo = 0, halts = 0; };

constexpr int kFleet = 200000;                                  // tons of warships that one needs, and half as much again as the enemy, to land on a coast beyond Europe's chart, and to feed an army there. Ours
// How the armies of a further chart stood on some days, and how they fight: data/world/{armies,tempers}.tsv, orbat.cpp. Never changes.
struct Arrays {
    struct Day { int32_t day = 0; std::vector<Hq> hqs; std::vector<Unit> units; std::vector<AirHq> airHqs; std::vector<Wing> wings; };
    struct Temper { uint8_t nation = 0; int8_t skill = 0, planHours = 24; int16_t boldness = 200, replace = 0, experience = 500, lives = 0, air = 70; };      // lives: per cent of what it needs that it finds where it stands
    struct Way { std::string id, name; uint8_t to = 0; int32_t opened = 0; std::vector<int32_t> cells; };      // by which a country gets arms from abroad, square by square on that chart: data/world/china_ways.tsv
    struct Command { uint8_t power = 0, nation = 0; std::string name; };        // of one of Europe's powers there: a country of its own, bound to it. data/world/commands.tsv
    std::vector<Command> commands;
    std::vector<Day> days;
    std::vector<Temper> tempers;
    std::vector<Way> ways;
    struct River { std::string name; int16_t draught[12] = {}, tons = 0; std::vector<int32_t> cells; };       // for ships: data/world/china_rivers.tsv. draught: by month, decimetres, 0: shut; cells: squares of land along it, one after the other
    std::vector<River> rivers;
    struct Border { std::string id, name; int16_t question = 0, reach = 0, room = 1; int32_t cell = -1; };       // where two may fight without a war: data/world/borderfights.tsv
    std::vector<Border> borders;
};

// Governments that decide, src/states, and how their powers lie on this map. Without `data` there are none: then the timeline and `answers` do.
struct Cabinets {
    std::shared_ptr<const states::Data> data, plain;            // these five never change, but by a split; plain: as they were read
    std::vector<uint8_t> nation;                                // [power]: country id, 0 if it is not on this map
    int8_t power[kNations];                                     // [country id]: power, -1 if it has no say
    std::vector<std::vector<uint8_t>> gives;                    // [question]: the areas that change hands
    states::States states;
    Cabinets() { std::fill(std::begin(power), std::end(power), int8_t(-1)); }
    explicit operator bool() const { return data != nullptr; }
};

// Help for another without going to war: help.cpp.
struct Help {
    enum Goods : uint8_t { Guns, Aircraft, Volunteers, kGoods } what = Guns;
    enum Price : uint8_t { Given, Sold, Bases, kPrices } price = Given;
    uint8_t from = 0, to = 0;
    int32_t since = 0, until = 0, sent = 0, arrived = 0, lost = 0;       // days; pieces, or men
    struct Load { int32_t day = 0, n = 0; };
    std::vector<Load> way;                                      // what is under way, and the day it comes
};
// Weapons ordered abroad: lands.cpp, data/countries/lands_sellers.tsv. Saved as part 32.
struct ArmsOrder {
    uint8_t from = 0, to = 0;
    uint16_t seller = 0;                                        // the row it was signed by; new rows stand at the end
    std::string design, name;
    int32_t since = 0, next = 0;                                // days: signed; when the works have the next ones ready
    int32_t pieces = 0, month = 1, price = 0;                   // ordered in all; a month; Reichsmark each
    int32_t sent = 0, came = 0, lost = 0;
    bool over = false;
    std::vector<Help::Load> way;
};
struct Bargain { uint8_t from = 0, to = 0; int16_t good = 0; int32_t since = 0, brought = 0; bool over = false; };       // goods by treaty: a row of data/peace/goods.tsv every month; brought: thousand tonnes
struct Embargo { uint8_t by = 0, on = 0; int32_t since = 0; };
// How wars end, and what was signed: treaty.cpp, src/peace. The first three never change.
struct Affairs {
    std::shared_ptr<const peace::Data> data;
    std::vector<int16_t> land;                                  // [area]: its row of data/peace/lands.tsv, -1
    std::vector<uint8_t> was;                                   // [area]: whose it was before anybody took anything, on 1 January 1936: country id
    peace::Table table;                                         // the one at which the player sits, while it is open
    std::vector<peace::Treaty> treaties;
    int32_t signed_ = 0;                                        // a number for each
    std::vector<peace::Hold> holds;                             // lands under foreign troops, made anew every day out of those of the day before
    std::vector<peace::Exile> exiles;
    struct Freed { uint8_t land = 0, from = 0, host = 0; int32_t since = 0, day = 0; };                             // a land that is its own again, whose troops were there and from when; host: where its government had been, 0: nowhere
    std::vector<Freed> freed;
    std::vector<Help> help;
    std::vector<Bargain> deals;
    std::vector<Embargo> embargoes;
    const peace::Treaty* last() const { return treaties.empty() ? nullptr : &treaties.back(); }
    bool on = false;                                            // the front page sets it for every war it begins or opens. A war nobody plays is what it was before there was any of this
    explicit operator bool() const { return data != nullptr && on; }
};

// ---- A country at war with itself: split.cpp, levy.cpp, load_split.cpp, docs/civil-war.md -------------------------
// What data/split says of one that may come. Never changes. Side 0 is the state that was there, side 1 the one that rises.
struct Schism {
    static constexpr int kDivision = 7000;                      // men of a formation: from there on it has a train of its own, and its base moves up behind it
    static constexpr int kLorries = 45;                         // km a day: a column that does more rides, on whatever lorries and buses it has found. Ours
    std::string id, act, country, other, adjective, power, like, seat, seatState, text, leader;
    int32_t likeFrom = 0;                                       // from which day on `like` has what this one wears
    uint32_t colour = 0;
    int will[2] = {}, levy = 0, price = 0, hours[2] = {24, 24}, bold[2] = {150, 150}, skill[2] = {}, army = 0, militia = 0;
    int32_t men[2] = {}, guns[2] = {}, gold[2] = {}, arms[2] = {};       // in the depots on the first day; arms: guns a month out of its own works
    struct Town { std::string name, with; int32_t cell = -1; uint8_t side = 0; float reach = 1; int16_t doubt = 0; };        // doubt: per cent of all wars in which it goes the other way; with: and the town whose fate it shares
    struct Staff { uint8_t side = 0; std::string id, name, leader, commander; int32_t cell = -1; };
    struct Kind { uint8_t side = 0; std::string id, becomes; Design design; int16_t skill = 0, from = -1, after = 0, reach = 0; };         // reach: squares it goes from where it was raised, for it has no columns behind it; 0: as far as its staff wants        // from: a side raises such from that day of the war on, -1: never
    struct Force { uint8_t side = 0; std::string staff, kind, name, place, commander; int32_t cell = -1, men = 0, volunteers = 0; int16_t guns = 0, tanks = 0, skill = 0, holds = 0; void turns(const Schism& row, const Ground& g); };
    struct Aid { std::string act, giver, name, plane; uint8_t side = 0; Role role = Role::Fighter; bool wing = false; int32_t after = 0, stays = 0, cell = -1, men = 0; int16_t planes = 0, tanks = 0, guns = 0; };      // days: after the act; that it stays
    struct Stream { std::string act, giver; uint8_t side = 0; int32_t after = 0, months = 0, guns = 0, aircraft = 0, gold = 0; std::string unless; };        // unless: an act after which nothing more comes, and its units go home; gold: tonnes a month that it costs; without them nothing comes
    std::string home;                                          // the act by which the army goes home after the war, where a player decides
    int stays = 0, chance = 100;                                // per cent: of its divisions that follow the old state where no table says which, 0: by how firm it is; of all wars in which its act brings such a war at all
    std::vector<std::string> never;                             // whose name begins so goes with the others in any case
    bool regime = false;                                        // the other half is the government that has just been overthrown: it keeps its wars, what it does to people goes on in its land, and nobody is asked to lead it
    bool tabled() const { return !forces.empty(); }             // who goes where stands in tables; else the rule decides
    std::string leaves;                                        // the act by which the old government leaves its seat for seatState
    std::string was, lead;                                     // for the paper on which he chooses his side: what the state that was there is called, and what leading it means
    struct Sign { int32_t from = 0; std::string text; };       // what its services hear before it comes: from that day on, once, and not in every war on the same
    std::vector<Town> towns;
    std::vector<Staff> staffs;
    std::vector<Kind> kinds;
    std::vector<Force> forces;
    std::vector<Aid> aid;
    std::vector<Stream> stream;
    std::vector<Sign> signs;
    std::map<std::string, std::pair<uint8_t, int>> ships;       // side; days until she can be used, 0: at once
    std::map<std::string, std::pair<uint8_t, int>> wings;       // side; per cent of its aircraft still fit
    std::vector<std::pair<std::string, std::string>> names[2];  // kind, name
};
// One that has come. Saved as part 28.
struct Split {
    std::string id, name, adjective;                            // of data/split/splits.tsv, empty: by the rule; of the one that rose
    uint8_t half[2] = {0, 0};                                   // country ids
    int8_t power = -1;                                          // of the governments: the new one
    int32_t since = 0, over = -1;                               // days; -1: it goes on
    int8_t won = -1, asked = 0, before = 24;                               // before: planOfFiles of the state that was there; asked: its player has chosen which side he leads
    int16_t kinds = -1;                                         // where Schism::kinds begin in Campaign::designs
    struct Chest {                                              // what lies in its depots; a country with books of its own has none
        int32_t men = 0, guns = 0, gold = 0;
        int32_t men_ = 0, guns_ = 0;                            // thousandths of the next one
        int16_t raised = 0, named = 0, numbers = 0, divisions = 0, militia = 0;
    } chest[2];
    std::vector<int32_t> aided;                                 // [Schism::aid]: the day it came, -1 to come; -2 it has gone home
    std::vector<int32_t> foreign;                               // [Schism::aid]: the unit or the group
    bool runs() const { return over < 0; }
    int side(uint8_t n) const { return n == half[0] ? 0 : n == half[1] ? 1 : -1; }
};
struct Lift { int32_t unit = -1, to = -1, men = 0, since = 0; };        // by air over a sea that is not safe: men that are there already, or have been

class Campaign {
public:
    // A state splits in two. country: whose; row: of schisms, null: by the rule. Its place in `splits`, or -1 and why there is no room for another country.
    int split(uint8_t country, const Schism* row, const std::string& text, std::string* why = nullptr);
    std::shared_ptr<const std::vector<Schism>> schisms;         // never changes
    std::vector<Split> splits;
    std::vector<Lift> lifts;
    std::vector<uint8_t> parted;                                // [square]: whose by right where a state is in two; 0: as the areas have it. Empty while none is
    // What the government of a state has done for the day on which part of it rises, saved with the splits. loyal: points off the doubt of its own towns, and on that of the others'; militia: men more of a thousand in a town; the rest goes into its chest and to its staffs.
    struct Eve { int16_t loyal = 0, militia = 0, hours = 0, skill = 0; int32_t men = 0, guns = 0, gold = 0; bool operator==(const Eve&) const = default; } eve;
    std::string riseId;                                         // of data/split/splits.tsv, empty: its first row. For riseOn
    int32_t riseOn = -1;                                        // the first of them comes on this day, whatever its officers think: tests alone
    std::vector<std::string> inStore(uint8_t n) const;         // of a half without books of its own: what lies there and what comes in a month, for its government
    const Split* splitOf(uint8_t n) const { for (auto& s : splits) if (s.runs() && s.side(n) >= 0) return &s; return nullptr; }
    uint8_t otherHalf(uint8_t n) const { const Split* s = splitOf(n); return s ? s->half[1 - s->side(n)] : uint8_t(0); }
    const Schism* rowOf(const Split& s) const { if (schisms) for (auto& r : *schisms) if (r.id == s.id) return &r; return nullptr; }
    Split::Chest* chestOf(uint8_t n) { for (auto& s : splits) if (s.runs() && s.side(n) >= 0 && !books(n)) return &s.chest[s.side(n)]; return nullptr; }
    static constexpr int kChooses = 4;                          // days in which the player of such a state may choose the other side
    const Split* choice() const { for (auto& s : splits) if (s.runs() && !s.asked && s.half[0] == player && hour / 24 <= s.since + kChooses) return &s; return nullptr; }
    void choose(bool other);
    int speechDay(uint8_t n, int day) const;                    // the day whose words and signs fit the state as it is in this war: a republic that has held out has those of a republic
    void eras() const;                                          // the same for whoever draws: kin.hpp
    void unite(size_t k, bool won);                             // one is left; won: the one that rose
    void stranded(const Split& s);                              // the war is lost for a half that has nothing left on the mainland
    void goesHome(const Split& s);                              // its war is over: the war army goes, week by week, until as many are left as a poor country feeds
    void turns(const Split& s, int side);                       // which of its armies attack in these weeks
    void feeds(const Split& s, int side);                       // which town each of its columns lives on
    int highest(uint8_t n, int cell) const;                     // the staff whoever is new at `cell` belongs to
    std::string formation(uint8_t n) const;                    // what most of its troops in the field are: "division", or "column" in the first months of such a war
    int64_t peopleOf(uint8_t n) const;                          // heads, on the land it holds: towns count half, squares half
    int64_t aloft(uint8_t n) const;                             // men its transport aircraft carry in a day
    struct Loads { int food, ammo, fuel; };
    Loads loads(const Unit& u, float points) const;             // how `points` that arrive by road are shared by what is lacking: thousandths
    float road(const Unit& u) const;                            // what arrives at a division in six hours
    int shellsIn(const Unit& u, int ammo, int hours) const;     // thousandths of its shells that its columns would bring in so many hours if it had `ammo` left
    std::shared_ptr<const Ground> ground;
    // A further chart sleeps until troops are to stand on it, and while it sleeps the war does not know its squares: `ground` is Europe's alone, and no list is longer and no hour slower for it. Awake, `ground` is
    // `atlas`, the squares of both in one rectangle (Ground::sheets); it does not go back to sleep. Whose the land there is as long as it sleeps: farHolds, afield.cpp.
    std::shared_ptr<const Ground> atlas, europe;                // null: there is no further chart. Neither changes
    bool awake() const { return atlas && ground == atlas; }
    void wake();                                                // between two hours
    std::shared_ptr<const Arrays> arrays;                       // who takes the field there then; null: nobody. Never changes
    uint8_t commandOf(uint8_t power) const { if (arrays) for (auto& k : arrays->commands) if (k.power == power) return k.nation; return power; }       // who stands for it on the further chart: itself, or its command
    bool isCommand(uint8_t n) const { if (arrays) for (auto& k : arrays->commands) if (k.nation == n) return true; return false; }
    std::vector<Type> types;                                    // never changes either
    std::vector<Passage> passages;                              // nor these two: what is still to come
    std::vector<Change> changes;                                // what became of formations, in order of date
    std::vector<uint8_t> changed, joined;                       // [changes], [later]: 0 to come, 1 done, 2 not any more
    std::map<std::string, int32_t> left;                        // strength of units at the end of their life, thousandths, for those raised from them
    std::vector<Growth> growth;                                 // nor this
    std::vector<int16_t> hurried;                               // [nation]: per cent that answers of the player added to its pace yesterday
    std::vector<int32_t> grown;                                 // [growth]: -1 to come, then the day it stands; -2 it is there
    std::vector<Unit> later;                                    // divisions raised after the start; they join `units` when ready
    std::vector<TroopType> troopTypes;                          // nor these
    std::vector<Troop> troops;                                  // of corps and armies, lent to divisions
    std::vector<Nation> nations;                                // by country id
    std::vector<Hq> hqs;
    std::vector<Unit> units;
    std::vector<Wing> wings;
    std::vector<AirHq> airHqs;
    std::vector<Rebuilt> rebuilt;                               // never changes
    std::vector<AirMove> airMoves;
    // An air command: from the next morning on all it has does this. Fighters protect whatever the others are told to do.
    Answer fly(int airHq, const AirOrder& o);
    void releaseAir(int airHq);
    bool chargeAir(int airHq, const AirOrder& o);               // the same by a staff of the computer, for its own; Rest with no place: its groups choose by themselves again
    int raiseAir(uint8_t nation, const std::string& name);      // a new command under the country's highest; -1: it has no air force
    void handWing(int wing, int airHq);                         // to another command of its country
    // What raids on the works there would be like for an air command, on the largest town: of a hundred aircraft that fly so many are lost, of a hundred bombs so many fall on the town. cell -1: no town of the enemy there.
    struct RaidOdds { int cell = -1; double lost = 0, town = 0; };
    RaidOdds raidOdds(int airHq, const AirOrder& o) const;
    std::vector<Strike> bombings;                                // of all sides, in order
    double load(const Wing& w) const;                           // tonnes of bombs each of its aircraft carries
    bool aired() const;                                         // there is something of all this to be saved
    std::pair<int, int> reach(int airHq, const AirOrder& o) const;              // how many of its aircraft that are fit to fly could go there from their fields, and how many are fit
    std::vector<int> aims(const AirOrder& o) const;             // the zones it speaks of
    const AirHq* airOrder(const Wing& w) const;                 // the order it is under, null: its staffs choose
    std::vector<Turn> timeline;
    std::vector<Answers> answers;                               // never changes: who comes to whose help, where there are no governments
    Cabinets cabinets;                                          // states.cpp
    int32_t pactHour = -1;                                      // when the Soviet Union marched up to the agreed line
    int32_t sectors = 0;                                        // opened so far
    std::vector<Event> events;
    std::vector<Toll> tolls;                                    // by day and nation at war, in order
    std::vector<uint8_t> owner;                                 // country that holds each square
    std::vector<uint8_t> track;                                 // state of the railway, 0..100; trains run at 100
    std::vector<int16_t> trains;                                // booked over each square and not yet through
    std::vector<int16_t> stock;                                 // stores in cities, in division-days
    std::vector<uint8_t> flow;                                  // supply that reaches a square, 0..100
    std::vector<int16_t> haul;                                  // kilometres from the nearest working railhead by road; -1: cut off
    std::vector<std::vector<Report>> known;                     // [nation][unit], empty for nations without a government
    // Intelligence: belief.cpp, service.cpp. docs/intelligence.md. Saved as part 22.
    std::shared_ptr<const Intelligence> services;               // never changes: data/intelligence
    std::vector<std::vector<Estimate>> estimates;               // [by][of]
    std::vector<std::vector<Haunt>> haunts;                     // [of]
    std::vector<Letter> letters;
    std::vector<Agent> agents;
    std::vector<Key> keys;
    std::vector<Ruse> ruses;
    std::vector<Massing> massings;
    std::vector<Flight> flights;
    std::vector<Envoy> envoys;
    std::vector<Truth> truths;                                  // the player's
    const Bureau& bureau(uint8_t nation) const;
    // What one can do about it, the player as everybody: service.cpp. why: the reason it cannot be done, a whole sentence.
    int photograph(uint8_t by, int cell, int reach);            // what comes of a flight over a place by day: for whoever has flown one. The divisions found
    int unseen(uint8_t by, uint8_t of = 0) const;               // the square to photograph next: where most must stand that nobody has seen; -1. of 0: of all its enemies
    int flier(uint8_t by, int cell) const;                      // a group that could: an index into wings, -1
    bool mayPhotograph(uint8_t by, int cell, std::string* why = nullptr) const, orderPhotograph(uint8_t by, int cell, std::string* why = nullptr, bool ordered = true);
    int agentsOf(uint8_t by) const;                             // those that are out, as far as it knows
    bool mayPlant(uint8_t by, uint8_t of, std::string* why = nullptr) const, plant(uint8_t by, uint8_t of, int cell = -1, std::string* why = nullptr), recall(int agent);
    const std::string& cover(int name) const;                   // what an agent is called
    bool maySendEnvoy(uint8_t by, uint8_t of, std::string* why = nullptr) const, sendEnvoy(uint8_t by, uint8_t of, std::string* why = nullptr);
    bool mayDeceive(uint8_t by, uint8_t on, int cell, std::string* why = nullptr) const, deceive(uint8_t by, uint8_t on, int cell, Ruse::Way way, int many, int hides = -1, std::string* why = nullptr), endRuse(int ruse);
    float overhears(uint8_t by, uint8_t of) const;              // 0 to 1: how much of the other's wireless is read
    int readsOf(uint8_t by, uint8_t of) const;                  // thousandths
    bool engaged(uint8_t nation) const;                         // its government has called men up for a crisis of its own
    Holders rim_of(int cell) const { return rim_.empty() ? Holders{} : rim_[size_t(cell)]; }        // whose own land is within 16 km
    void replan(uint8_t nation) { plan(nation, true); }         // its supreme command makes its plan anew: tests
    bool pictures(uint8_t nation) const;                        // has it a staff that keeps cards of the others?
    Country home;                                               // Germany's, always
    std::vector<Country> lands;                                 // the others that have one: data/countries/economies.tsv, and whoever has got one by the rule
    // Books for everybody, by one rule: lands.cpp.
    std::string countries;                                      // data/countries; empty: nobody gets any
    bool plainBooks = false;                                    // only the player's: WW2_NO_LANDS, to see what the others' do to a war
    std::vector<ArmsOrder> orders;
    bool mayKeep(uint8_t nation) const;
    bool keepBooks(uint8_t nation, std::string* why = nullptr);                 // made and laid on the map; muster() begins them
    std::vector<states::Cause> wouldArm(uint8_t from, uint8_t to) const;
    uint8_t sellerOf(int seller) const;                         // a row of nation::sellers(): whose works these are, 0
    bool mayOrder(int seller, uint8_t to, int pieces, std::string* why = nullptr) const, order(int seller, uint8_t to, int pieces);
    // lab.cpp: laboratories and doctrine (src/research, docs/research.md). Without its tables nothing is developed, and everything is as in history.
    research::Research lab;
    std::array<int8_t, kNations> science{};                     // [nation]: its place in research::Data::countries, and 1 more; 0: it develops nothing
    std::array<int8_t, kNations> planOfFiles{};                // of the files, before radio and doctrine: lab.cpp
    float craft(uint8_t nation, research::Measure m) const { return science[nation] ? float(lab.edge(science[nation] - 1, m)) / 1000 : 1.0f; }      // against history: 1 while nothing is otherwise
    int crafts(uint8_t nation, research::Measure m) const { return science[nation] ? lab.edge(science[nation] - 1, m) : 1000; }
    int skilled(const Unit& u, sim::Branch b, int experience) const;            // the skill with which a company of it goes into a battle of companies
    void develop(const std::function<void(research::Research&)>& what) { if (lab) what(lab), outfit(); }        // what he decides about it
    void study(), outfit();                                     // once a day; and what follows from it in the economies, which is in no file
    Country* books(uint8_t nation) { if (home && home.nation == nation) return &home; for (auto& k : lands) if (k.nation == nation) return &k; return nullptr; }
    const Country* books(uint8_t nation) const { return const_cast<Campaign*>(this)->books(nation); }
    // Fleets: src/navy/fleets.cpp. orderFleet() is the player's, chargeFleet() what a staff of the computer does with one of its own, as often as it likes: a fleet whose task stays the same notices nothing.
    navy::Navy::Estimate considerFleet(int fleet, const navy::Standing& o) const, orderFleet(int fleet, const navy::Standing& o);
    bool chargeFleet(int fleet, const navy::Standing& o);
    navy::Waters aboutLanding(const Landing& l, int reach) const;               // the sea off that shore and the last part of the way there; kilometres to either side
    std::vector<navy::Navy::Advice> adviceAtSea(uint8_t nation) const;          // what is worth doing with fleets that have no order
    int tradeAt(const navy::Waters& w, uint8_t nation, bool his) const;        // merchant ships a month that pass there
    bool decideSea(int squadron, int second, bool away);        // in a fight that goes on: Navy::decide()
    navy::Navy sea;                                             // every warship: sea.cpp joins it to the rest. Empty when there is no data/navy
    // Squares fought over by companies: who stands there alone, and for how many hours. The square is his after kClaim of them, and for as
    // many hours after that (counted below zero) nobody takes it by standing beside it.
    struct Claim { int32_t cell = -1; uint8_t nation = 0; int16_t hours = 0; };
    static constexpr int kClaim = 3;
    std::vector<Claim> claims;
    // What shells and bombs have done to the ground, square by square: how many fell in each cell of 64 m, 125 a side, and when houses there caught
    // fire. A battle that goes on keeps its own (sim::Battle::torn) and adds it here when it is over: whoever draws adds the two. It decides nothing.
    struct Shelled {
        static constexpr int kSide = 125;
        struct Spot { uint16_t at = 0, count[4] = {}; int32_t lit = -1; };      // at: row from the south * 125 + column; count by sim::Torn::Kind; lit: minute
        int32_t cell = -1;
        std::shared_ptr<const std::vector<Spot>> spots;         // by `at`. Shared by copies of the war, never changed, only replaced
    };
    std::vector<Shelled> shelled;                               // by cell
    // Bridges that are not as they always were, by id: src/campaign/bridges.cpp. Whoever draws the map or cuts a battle's ground asks here, and nobody asks map::World,
    // for several wars share one.
    struct Bridge {
        enum State : uint8_t { Prepared, Blown, Spent, kStates };       // Spent: whole, and its charges gone
        uint64_t id = 0;                                        // map::Bridge::id
        int32_t cell = -1;
        State state = Prepared;
        uint8_t nation = 0, mender = 0;                         // who prepared or blew it; who works on it
        bool rail = false, dud = false, battle = false;         // battle: it lies on the ground of a battle by companies, which decides about it
        int16_t length = 0, delay = 60, sure = 900, work = 0;   // metres; minutes from the first sign of the enemy; of a thousand; hours of work on it
        int32_t since = -1, fuse = -1;                          // minutes of the calendar: when it came to that; when it is to go
        bool told = false;                                      // the player's country knows that it is blown, though not by its own hand
    };
    std::vector<Bridge> bridges;
    static constexpr int32_t kHeld = INT32_MAX;                 // as a fuse: the player has ordered it to stand, in a battle, and has not taken that back
    bool knows(const Bridge& b, uint8_t nation) const { return friends(nation, b.nation) || (nation == player && b.told); }        // what has been done to it
    struct Charge { Bridge bridge; int32_t from; std::string name; };             // never changes: data/oob/bridges.tsv
    std::vector<Charge> charges;
    void lend(std::vector<sim::Bridge>& to, const std::vector<uint8_t>& camp) const;         // what is known of the bridges on a battle's ground; camp: battlefield::camps()
    void hearOf(Bridge& b);                                     // its loss, when his troops are there to see it
    void giveBack(const std::vector<sim::Bridge>& from, double x, double y, uint8_t first, uint8_t second, bool over);         // hourly, and at its end; whose bridges its two sides blow
    // Works that are not as they were built, by id: src/campaign/works.cpp.
    struct Worn {
        enum State : uint8_t { Used, Broken, Blown, kStates };
        uint64_t id = 0;                                        // sim::placeId() of where it was built
        int32_t x = 0, y = 0;                                   // map metres
        int32_t since = -1;                                     // minutes of the calendar
        int16_t stands = 0, wire = 0, mines = 0;                // as sim::Bunker has them
        uint8_t state = Used;
        bool gone() const { return state != Used; }
    };
    std::vector<Worn> worn;
    const Worn* wornAt(uint64_t id) const;                      // null: it is as it was
    void wear(const std::vector<sim::Bunker>& from);            // a battle's, when it is over
    const std::vector<Shelled::Spot>* shelledAt(int cell) const;                // null: nothing fell there
    void shell(const std::vector<sim::Torn>& from, double x, double y);         // a battle's, its ground's south-west corner in map metres
    int32_t hour = 0;                                           // on the one calendar, src/calendar.hpp: since midnight, 1 January 1936
    int32_t start = 0;                                          // the hour this war's files begin at. Chance and rhythms count from midnight of that day
    int32_t version = 0;                                        // counts changes of ownership, for drawing
    uint64_t seed = 1;
    uint8_t player = 0;                                         // his country: it keeps files on everybody, also in peace

    void begin();                                               // once, when everything above is filled in
    void step();
    int midnight() const { return start / 24 * 24; }            // of the first day
    int since() const { return hour - midnight(); }             // hours since then
    // Hours since midnight of the day somebody first went to war; 0 in peace. What armies do in their first days hangs on that, not on the start.
    int warAge() const { int first = -1; for (auto& n : nations) if (n.foes) { const int h = std::max(n.warSince, start); if (first < 0 || h < first) first = h; } return first < 0 ? 0 : hour - first / 24 * 24; }
    uint64_t hash() const;                                      // of everything that is saved
    // What a staff thinks of an offensive over a front that has gone quiet, against whom its government would like to beat: resolve.cpp. foe 0: there is none.
    struct Prospect {
        uint8_t foe = 0;
        bool on = false;                                        // it has begun: an army of its own attacks him already
        Nations neutrals;                                       // through whom it could go round
        int16_t through = -900, around = -900;                  // 100 times the logarithm to the base of two of what it would bring against what it would meet: straight at him, or through them
        int16_t ready = 0, time = 0;                            // thousandths of what its divisions would be when whole; how much better the odds are in five months, as those two
        int gate = -1, gap = -1;                                // the squares of his border where he is weakest, on either way
        int32_t own = 0, theirs = 0, atGate = 0, atGap = 0, between = 0;       // strength points, for us
    };
    Prospect prospect(uint8_t nation) const;
    // An attack on somebody it is at war with, over a border or a front they share: offensive.cpp. One stretch of it, as its staff sees it.
    struct Stretch {
        uint8_t foe = 0;
        int32_t place = -1, from = -1, goal = -1;               // where the least stands; our square before it; the first great place beyond
        bool wet = false, settled = true, sand = false;         // only over a great river; he has dug in there, or is still on the move; in the desert
        int works = 0, divisions = 0;                           // the works there; ours within 320 km
        int16_t odds = -900, window = 0, time = 0;              // as Prospect::through and time; by how much better than when those of his would be back who are bound elsewhere
        int16_t ready = 0, fed = 0, stormed = 0, lasts = 0, needs = 0;         // states::Push has them
        int32_t own = 0, meets = 0;                             // strength points it would bring, and would meet
        int16_t doubt = 0;                                      // thousandths of what stands there that nobody has seen these days
    };
    struct Push {                                               // the best of them, as its government weighs it
        uint8_t nation = 0, help = 0;                           // help: the friend it would relieve
        Nations with;
        Stretch s;
        states::Push p;
        states::Urge u;
        std::string strips;                                     // what p.bare is about: "the border with Belgium"
        explicit operator bool() const { return s.place >= 0; }
    };
    bool big(const Unit& u) const;                              // a division, and no brigade
    std::vector<Stretch> stretches(uint8_t nation, Nations with = {}, uint8_t only = 0) const;
    Push offensive(uint8_t nation, uint8_t only = 0, Nations with = {}, int asked = 0) const;
    std::string because(const Push& p, bool attacks) const;     // why it does, or does not: one sentence without its full stop, "it would bring half of what it would meet there and ..."
    std::string mine(std::string because) const;                // the same of our own country
    std::string beside(int cell) const;                         // "near Sedan", "north of Sedan"
    std::string nextArmy(int cell) const;                       // the name of the player's next army, raised there
    const City* landmark(int cell, uint8_t land = 0) const;        // the town people know that lies nearest, no suburb; land: only one of that country
    bool attacking(uint8_t nation, uint8_t foe) const;
    bool mayAsk(uint8_t ally, std::string* why = nullptr) const;
    bool askAttack(uint8_t ally, int32_t by, std::string* why = nullptr);
    std::vector<Appeal> appeals;
    std::vector<Rested> rested, spoken;
    std::vector<uint8_t> save() const;
    bool load(const std::vector<uint8_t>& bytes);               // onto the same ground, types and start
    std::string unfit;                                          // after a load() that failed: why, in words for the player; empty: a damaged or an unknown file. Not saved

    // ---- The player's hand (player.cpp). consider() answers without doing anything.
    // A division: it is his until released. Nothing happens before Reply::arrives hours have passed.
    Reply consider(int unit, Mission m, int cell) const;
    Reply order(int unit, Mission m, int cell);
    Reply release(int unit);                                    // no: it goes nowhere now, and why
    // By rail. lines: of lines(its nation), for whoever asks for many at once; a search that finds no way goes over the whole network.
    Reply byRail(int unit, int cell);                           // by the player's order: it stays there, whatever its staff holds
    Reply entrain(int unit, int cell, const std::vector<int32_t>* lines = nullptr);
    Answer train(const Unit& u, int cell, const std::vector<int32_t>* lines, int& from, int& to, std::vector<int32_t>& way) const;       // from which station to which
    std::vector<int32_t> lines(uint8_t nation) const;           // [square]: which of the networks that nation can run trains on, 0: none. As things stand now
    // Armies are brought to the border of these countries (bits by id) for an attack at that hour: the general staff takes those it can spare.
    // Nation 0 is the player. Nations at war do that by themselves for what the timeline has them plan.
    void shotDown(const std::vector<int>& zones, int side, int planes);         // over a battle of companies: taken from the groups that support the front there
    // How many attack: until they are so many times as strong as the one attacked; and what stays at the border of whoever would come in for him, as a share of
    // his strength. Both ours. Set by out/outbreak alone, to see what hangs on them.
    // What hangs on 2.5: with the armies of 1936 the Soviet Union beats Finland within sixty days in 2 of 8 wars, with 4 in 8 of 8; Germany and Italy are never that
    // much stronger, so theirs do not change between 1.5 and 4. It is not there to make Finland fall or stand. The third changed nothing between a tenth and two thirds.
    static inline float enough = 2.5f, guard = 0.33f;
    static inline bool attacksAll = true;                        // offensive.cpp: false: nobody goes over to the attack in a war that is on, and nobody stops. Set by out/test_offensive alone, to see what hangs on it
    const char* dry(const Unit& u) const;                       // player.cpp: what it has run out of
    // front.cpp
    Border border(uint8_t nation, Nations against) const;
    std::vector<std::vector<int32_t>> stretch(uint8_t nation, const Directive& d) const;
    FrontView front(int hq) const;                              // of all armies that hold the same one; empty if this one holds none
    Nations whom(uint8_t nation, const Directive& d) const;     // before whom that front stands today: between two places of a border whoever is there, the enemy too
    Answer idle(int hq, const Directive& d) const;              // player.cpp: in peace, an order that leads nowhere or would take a front away for nothing
    bool ownFront(const Unit& u, int hq) const;                 // some staff between it and that one holds a front of its own: its post is that staff's to give and to take
    bool ownStrike(const Unit& u, int hq) const;                // the same of an attack: a corps between them has one of its own
    bool ordered(const Hq& q) const;                            // it holds a front or a line, or the order to is on its way
    bool turning(const Unit& u) const;                          // economy.cpp: being made into another kind, or made up again
    bool painted(const Hq& q) const;                            // in peace a line he has drawn is manned too
    // strike.cpp: an attack out of such a front, or of a whole army that waits for his word.
    bool striking(const Hq& q) const;                           // it has one, in whatever phase
    bool toldOff(const Hq& q) const;                            // and it is settled who goes
    std::vector<int> goers(int hq) const;                       // those: not one in his own hand, on a train, or of a corps with another word
    struct Sending { std::vector<int> go, stay; float km = 0, before = 0, after = 0; };         // divisions; of the front: how long it is, kilometres a battalion before they have gone and after
    std::map<int, Sending> sending(const std::vector<int>& hqs, const std::vector<Directive>& orders = {}) const;                // who would go with each if all of these attacked: the reserve, and who can be missed: the more, the higher the price. None given: by what they have
    std::vector<int> everybody(int hq) const;                   // who would go if it holds no front
    // What its staff thinks: days to the goal, men lost on the way (0: it knows of nobody there), divisions known there; per cent of all of them against the strongest place on the way (0: none), and what that price asks for there
    struct Reckoning { int days = 0, men = 0, foe = 0, limit = 0, odds = 0, needs = 0; float km = 0; };                           // limit: men after which that price breaks it off, 0: never
    Reckoning reckon(int hq, const Directive& d, const std::vector<int>& go) const;
    static float share(Directive::Price p) { return p == Directive::Careful ? 0.05f : p == Directive::Steady ? 0.1f : 0.0f; }       // of those who go: lost, it stops. 0: never
    int limit(int hq, Directive::Price price, bool anew) const;            // of one that is told off: when `total` is there it stops. 0: never. anew: if it is let go on after it has stopped
    int limit(int hq) const { return limit(hq, hqs[size_t(hq)].running.price, false); }
    int64_t paid(int hq) const;                                 // men lost for the present price by those who are with it
    int togo(int hq) const;                                     // squares from the foremost of them to the goal, -1: nobody
    bool pause(int hq);                                         // Stop: they halt where they are, and the plan is kept. False: he goes on, this once, and has said why (people.cpp, obedience)
    void resume(int hq);                                        // Start again
    enum class After : uint8_t { Hold, GoOn, Rest, Reserve, Harder, Through, Cover, Leave };        // his answer when it has stopped: this is the line now; at any price; two days, then on; with more of those who hold the front; at the next price. On the way: the fast ones do not wait; one of them turns aside and holds the flank; as before
    void answer(int hq, After what);
    std::vector<std::pair<int32_t, int>> beyondGoal(int hq) const;                              // two towns it could go on to from where it is, with the kilometres
    struct Open { int unit = -1, slow = 0, far = 0; double km = 0; };       // the foremost on wheels with a free way before it; those on foot; squares it is free; how far those are behind
    Open open(int hq) const;
    int32_t bare(int hq) const;                                 // where a flank of the attack is open to somebody stronger, -1
    int coverer(int hq) const;                                  // who would turn aside and hold the flank it asks about, -1: nobody
    std::vector<int> more(int hq) const;                        // whom the front could send after them
    bool mans(int hq, const Unit& u) const;                     // a division of that staff's front: not one of a corps he leads himself, nor one that is away from it
    // player.cpp: a new army of the player's, empty. Its index, or -1. What follows from the list of staffs is made anew at once.
    int raise(uint8_t nation, const std::string& name, int cell);
    Answer assign(int unit, int hq);                            // a division under another staff of its country
    // groups.cpp: armies of his own, as he makes them. considerGroup() changes nothing. Divisions of which a whole corps is made bring its staff and its guns.
    struct Group {
        Answer answer = Answer::Yes;
        std::vector<int> divisions, corps, whole, stay;         // those that go by themselves; staffs that go with all they have, and the divisions of those; fortress and frontier troops, which do not go
        struct Left { int hq, gives, has, guns; };              // a staff they leave: how many go, how many it keeps, battalions of its own that stay with it
        std::vector<Left> left;
        int brings = 0, apart = 0, far = 0, lined = 0, goes = 0;          // battalions of the corps that go; km between the two furthest of them, and to the army they join; how many stand in a front of his, and how many are off with an attack
        explicit operator bool() const { return answer == Answer::Yes; }
    };
    static constexpr int kSettles = 5 * 24;                     // hours for which the orders of a new staff take twice as long. Ours
    bool movable(const Unit& u) const;                          // his, and no works or frontier troops
    bool empty(int hq) const;                                   // nobody under it
    Group considerGroup(const std::vector<int>& units, int to = -1) const;       // -1: a new army
    int found(const std::vector<int>& units, const std::string& name);           // the new army, or -1
    int join(const std::vector<int>& units, int hq);            // how many
    int homeOf(const Unit& u) const;                            // the staff it would go back to, -1: it is where it belongs
    Group considerBack(const std::vector<int>& units) const;    // divisions, corps and whole: those that can go back
    int sendBack(const std::vector<int>& units);                // how many
    int dissolve(int hq);                                       // an army of his own: everybody back
    std::string unusedName(const std::string& wish) const;
    int settling(const Hq& q, int hours) const { return hour < q.settled ? std::max(1, hours) * 2 : hours; }       // how long an order takes with it
    void fieldArmies();                                         // at the start: staffs for countries that have none between the general staff and the divisions
    bool assemble(Nations against, int32_t hour, uint8_t nation = 0);           // false: it has nothing to send
    Assembly assembly(Nations against, int32_t hour, uint8_t nation = 0) const;             // how far it is, or would be; changes nothing
    void halt(Nations against, uint8_t nation = 0);
    // Out of the line for three to six weeks, to be made up again: men, guns, tanks and the establishment of the day. It must stand
    // by a railway of ours, well behind the front. march: hours until it is back, if the depots have what it lacks.
    Reply considerRest(int unit) const;
    Reply rest(int unit);
    bool barracks(int unit) const;                              // in peace, at home in its garrison: there it can be turned into another kind and need not go anywhere
    bool resting(int unit) const;                               // at that, or being turned into another kind
    // His programmes (nation::Work): the economy knows what they need, the map where they stand. A new division gets a number nobody has or will have.
    int build(uint8_t nation, nation::Work w);                  // its id, -1: it cannot be begun
    std::vector<int> depots(uint8_t nation) const;              // squares of the towns where a division can be raised, the best first
    int number(uint8_t nation, const nation::Work& w) const;    // the next free one
    // Kinds of division he has drawn up himself, design.cpp: types of the war, patterns of the economy and companies in a battle like any other.
    std::vector<Design> designs;
    int draw(Design d);                                         // its place in `designs`; -1: it cannot be, or there is one of that name
    int patternOf(int design) const;                            // in the patterns of its country's economy: nation::Work::amount is one more than that
    // Weapons of its own: arsenal.cpp. They are programmes of its laboratories, models of its economy and vehicles of the battle, each behind those of the files.
    std::shared_ptr<const arsenal::Data> drafting;              // data/arsenal; never changes
    std::vector<Drawing> arms;
    int sign(Drawing a);                                            // its place in `arms`; -1: it cannot be. Any country's
    int modelOf(int arm) const;                                 // in the designs of its country's economy; -1
    int programmeOf(int arm) const;                             // in its laboratories; -1
    int known_of(uint8_t nation, arsenal::Foe& f, int* whose = nullptr) const;           // the best tank that others are known to have, as far as the laboratories have heard; its programme, -1: of nobody
    // The yards of whoever leads them, yards.cpp. Nobody: ships are ready on the days history has for them.
    std::vector<Docks> docks;
    std::string landId(uint8_t nation) const;                   // "DE", for data/arsenal; "": it builds no warships
    const Docks* docksOf(uint8_t nation) const;                 // nullptr: nobody has them in hand
    Docks asItWas(uint8_t nation) const;                        // what lies there by history, for the page
    struct Forecast { int laid = -1, launched = -1, done = -1; };            // days, -1: not within ten years
    std::vector<Forecast> yardsAhead(const Docks& d, std::vector<std::pair<int, int>>* rows = nullptr) const;      // rows: the days of the first and the last of each row that are still to come
    int64_t yardWork(uint8_t nation, int day) const;            // what its yards do in a day, thousands of Reichsmark
    int64_t yardPot(const Docks& d, int day) const;             // the same with its economy's floor and the bombs
    std::vector<ShipPlan> shipPlans(uint8_t nation) const;
    std::string shipName(uint8_t nation, int kind) const;       // the next one free
    bool takeYards(uint8_t nation);                             // from now on they do as they are told; false: it has none
    int layDown(uint8_t nation, const ShipPlan& p, const std::string& name, int yard = -1);        // the ship, -1: there is no slip of that size
    bool stopShip(uint8_t nation, int ship, bool stop), hastenShip(uint8_t nation, int ship, bool first), scrapShip(uint8_t nation, int ship), repairsFirst(uint8_t nation, bool yes), toCarrier(uint8_t nation, int ship);
    bool canCarry(const Keel& k) const;
    bool yardHeld(uint8_t nation, int yard) const;
    // Landing craft and transports: so many more are to be built, with that share of the work; 0: no more.
    bool setRow(uint8_t nation, int kind, int left, int share, bool stopped = false);
    int rowTrials(uint8_t nation, int kind) const;              // days until the pattern stands, if he begins today
    const Row* rowOf(uint8_t nation, int kind) const;
    void craftLost(uint8_t nation, int men);                    // on a beach: of those he has built, no more than there are
    std::array<int32_t, kNations> craftBuilt{};                 // men that landing craft hold which a country has built beside history. Set by the yards (moored()), in no file
    void moored();                                              // what its yards have built counts: craftBuilt, Navy::launched
    int shareOf(uint8_t nation, uint8_t other) const;
    std::string named(uint8_t nation, const std::string& wish) const;                  // that name, or one like it that nobody has
    int carries(uint8_t nation, int type, const std::string& unit, int company) const;   // of a company of tanks: that type, or the same with a tank of its own, as many as it has been given
    std::pair<int, int> failing(uint8_t nation, int type) const;     // of a company with a tank of its own: which of its kinds of vehicle that is, and thousandths that have broken down before the battle; -1: none
    void proved(uint8_t nation, const sim::Battle& b, int side, int cell, const std::string& where);           // a battle is over: how a tank of its own did in its first one, for the diary
    int armOf(uint8_t nation, int type) const;                  // whose place in `arms` that company's tank has; -1
    std::vector<nation::Work> turnable(uint8_t nation, int design = -1) const;   // his divisions that could become another kind today, each with the type; design: into that one of his own
    std::string townAt(int cell) const;                         // the name of the town on that square, "" without one
    Progress progress(int unit) const;
    // Treaties (terms.cpp). settle() ends a war between the two if there is one, and hands the areas over; it asks nobody.
    // This country fights no more: its men go home (`home`) or into captivity, and what each side holds it keeps.
    // truce: its enemies are at peace with it from now on. Without it the enemy goes on taking the country, which nobody defends.
    void stops(uint8_t nation, bool home, bool truce, const std::string& text);
    void settle(const Terms& t);
    void peace(uint8_t a, uint8_t b);                           // no more; both go home behind the borders as they are by right
    void shut(uint8_t a, uint8_t b);                             // neither lets the other's troops through any more; whoever stands there goes home
    void peaceAlone(uint8_t a, uint8_t b);                      // peace between these two while others fight on: whoever still fights the one is on no side with the other any more
    void strays();
    // The peace table (treaty.cpp). Somebody has asked somebody for terms: they sit down. Nobody of the player's: it is over within the hour. Else it lies open for some days, and silence leaves it to his staff.
    Affairs affairs;
    static constexpr int kTable = 5, kAskHold = 3;              // days: that a table stands open; after which the player is asked who governs a land that his troops hold
    bool openTable(uint8_t loser, uint8_t victor);
    bool layDraft(const peace::Draft& d);                       // by the player: one exchange. True: everybody who has to would sign it
    bool passTable();                                           // the player says nothing, and the others go on: one exchange
    bool signTable();                                           // what lies there, if everybody who has to signs
    void leaveTable();                                          // the player gets up: the war goes on
    // Neither sign nor fight on at home: his government and his fleet go to an ally who fights on, the army at home lays down its arms. whoever would shelter it; 0: nobody.
    uint8_t shelter(uint8_t nation) const;
    uint8_t unionOf(uint8_t nation) const;                      // with whom it has declared itself one state, 0: nobody. data/peace/unions.tsv
    bool goOverseas();
    // Would the two come to a table today? They come if there is a treaty that everybody who has to would sign, as far as each knows himself. open: and there they sit, the player at it.
    bool talks(uint8_t a, uint8_t b, std::string* why = nullptr, bool open = false);
    bool wouldTalk(uint8_t a, uint8_t b, std::string* why = nullptr) const { return const_cast<Campaign*>(this)->talks(a, b, why, false); }
    bool breakTruce(uint8_t land, uint8_t by);                  // the victor marches into what the armistice had left free
    peace::Table atTable() const { peace::Table t = affairs.table; t.data = affairs.data.get(), t.words = &cabinets.states; return t; }
    peace::View tableView(uint8_t loser, uint8_t victor) const; // who would sit there, and how each of them stands
    int powerOf(uint8_t nation) const;                          // a colony is spoken of by whoever holds it; -1: nobody speaks for it
    uint8_t areaOf(int landRow) const { for (size_t a = 1; a < affairs.land.size(); ++a) if (affairs.land[a] == landRow) return uint8_t(a); return 0; }
    // Help without war: help.cpp.
    struct Lane { int days = 0, safe = 0; bool sea = false; };       // days 0: there is no way; safe: thousandths that come through
    Lane laneTo(uint8_t from, uint8_t to) const;
    std::vector<states::Cause> wouldGive(uint8_t from, uint8_t to, Help::Goods what, Help::Price price) const;       // tenths of points: from 0 on it gives
    bool mayHelp(uint8_t from, uint8_t to, Help::Goods what, std::string* why = nullptr) const;
    bool help(uint8_t from, uint8_t to, Help::Goods what, Help::Price price);            // it is agreed: asks nobody
    std::vector<states::Cause> wouldSell(int good, uint8_t to) const;
    bool buy(int good, uint8_t to);
    bool embargoed(uint8_t by, uint8_t on) const;
    void embargo(uint8_t by, uint8_t on, bool yes);
    // Land under foreign troops, and governments abroad: occupied.cpp.
    const peace::Hold* holdOf(uint8_t land, uint8_t by = 0) const;               // by 0: whoever has most of it
    const peace::Exile* exileOf(uint8_t nation) const;
    bool administer(uint8_t land, peace::Hold::Rule r);         // the player says who governs there
    int garrison(uint8_t land, int divisions, uint8_t by);      // so many of those that stand at no front go there: how many did
    int raise(uint8_t nation, const std::string& name, const std::string& mark, int men, int cell);
    void goAbroad(uint8_t nation, bool lawful);
    const peace::Treaty* truce(uint8_t nation) const;           // the armistice it lives under, null
    bool calmDivision(const Unit& u) const { return truce(u.nation) && u.district >= 0; }                 // one of those an armistice leaves it
    std::vector<uint8_t> zoneOf(uint8_t land, int part, uint8_t rival) const;                             // [square]: what is held by foreign troops when an armistice says `part`, as in peace::Article::Stay
    void allow(uint8_t land, uint8_t guest, bool yes);          // marching through, and standing there. If the land then resists, declare() it: everybody is where he is
    // inward.cpp: somebody next door is attacked by our enemy, and the player says how far his armies go to meet him. data/campaign/inward.tsv; saved as part 33, only once it has been asked.
    struct Course { uint8_t nation = 0, host = 0, with = 0; int share = 0, answer = 0; std::string word, river, text, question; std::vector<std::pair<double, double>> line; };        // word "-": the paper itself; line: on the map
    struct Inward {
        uint8_t host = 0; int8_t said = -1; int32_t since = 0, until = 0; int16_t divisions = 0;           // said: which course, -1 not yet
        struct Way { int16_t course = 0, divisions = 0, first = 0, last = 0, foe = 0; std::vector<int32_t> hqs; };     // course: row of the table; first, last: days until they are there; foe: km from there to the enemy we know of, 0: we know of none
        std::vector<Way> ways;
    } inward;
    std::shared_ptr<const std::vector<Course>> courses;
    bool goesIn(int which);                                     // the player's answer
    int silently() const;                                       // which of its ways the staff takes without one
    bool passes(uint8_t guest, uint8_t land) const { return friends(guest, land) || nations[land].opens.has(guest); }
    // ---- The weather: sky.cpp. What is asked here changes nothing.
    std::shared_ptr<const Season> season;                       // null: summer for ever, as before there was a weather
    std::shared_ptr<const map::Weather> farSky;                 // the same of the further chart, once it is awake; null: there it is always a fine day
    std::shared_ptr<const map::Weather> sky;                    // of this war, for the map, the battles and the sea as well; null: there is no table of days, and the seasons are as usual
    int32_t skyReal = 14;                                       // days from the start that are as they were; from then on the seed draws them. Saved
    static inline int32_t skyShift = 0;                            // days: for pictures and scripts alone, the sky of another day over the war of today
    int heaven() const { return hour / 24 + skyShift; }            // the day whose sky it is
    void weather();                                             // that of today, unless it is there already; begin(), step() and load() call it
    const Soil& soil(int cell) const { static const Soil fair; return skies_ ? skies_->at(cell) : fair; }       // today
    int pace(const Unit& u, int cell) const { return skies_ ? pace(u, skies_->at(cell)) : 100; }        // per cent of its dry march
    int pace(const Unit& u, const Soil& s) const;
    int afield(int cell, bool tracks, int skis) const;          // across country, where they fight: of tanks, or of men with so many thousandths on skis
    std::vector<int32_t> worksOf(int hq) const;                 // command.cpp: the works of its own country that an army which holds has to man, from one end to the other. Empty: there are none, or somebody mans them
    float room(const Unit& u, int cell) const;                  // the share of a division that comes to fight there: along the roads all of it, through a wood without any only who gets through the snow or the mud under the trees
    bool bears(int cell, int tons, bool flows) const;           // the ice there carries so heavy a thing; flows: on a great river
    const Season::Kit& kit(uint8_t nation) const;               // how it is dressed for the winter today
    int hardened(uint8_t nation, int cell, int days) const;     // sky.cpp: states::Push::frost
    int bog(int cell) const;                                    // sky.cpp: per cent that the ground takes from the pace of men and carts there, today or on the third day
    states::Months marchDays(int cell) const;                   // sky.cpp: between which days of the year an army usually gets on there
    states::Months marchDays(int from, int to) const;           // and all along that way
    void turns();                                               // sky.cpp: once a day: his armies say when mud or frost has changed what they can do, once
    int skis(const Unit& u) const;                              // thousandths of its men that have them
    Going going(const Soil& s) const;
    Soil usual(int cell, int day) const;                        // what is usual there on that day of the calendar
    // The ground there so many days from now, as the weather men and then the calendar have it: right four times in five for tomorrow. Never what will be. known: whether anybody can say, or it is what is usual
    Soil ahead(int cell, int days, bool* known = nullptr) const;
    struct Outlook { enum Sky : uint8_t { Clear, Cloud, Rain, Snow } sky = Clear; Soil soil; bool known = false, grounded = false; };         // grounded: for half of the day or more cloud or rain keep aircraft from their targets
    Outlook outlook(int cell, int days) const;                  // the forecast for one day: today is as it is
    int spoilt(int cell, const Unit& like, int below, int within) const;                // days until somebody like that gets on there at less than so many per cent and it stays so for some days, -1: not within so many. By the calendar
    int ready(int cell, const Unit& like, int least, int within = 200) const;           // days until somebody like that gets on there at `least` per cent and that lasts, -1: not within so many. 0: now
    int fair(int cell, bool high) const;                        // per cent of today's daylight in which aircraft fly there; high: those that bomb from above
    int lit(int cell) const;                                    // quarters of an hour of daylight there today
    bool dark(int cell) const;                                  // now
    static float across(bool great, bool builders, float dug);  // combat.cpp: what is left of an attack over water
    float stepHours(const Unit& u, int from, int d) const { return cost(u, from, d); }        // to the next square that way; negative: no way
    bool frozenOver(const Unit& u, int cell, bool great) const { return skies_ && skies_->at(cell).ice >= 10 && bears(cell, types[size_t(u.type)].armoured ? season->tank : types[size_t(u.type)].motorised ? season->lorry : season->column, great); }        // the river beside that square carries it
    int64_t wants(const Unit& u) const;                         // supply.cpp: tonnes a day that go to it
    std::vector<uint8_t> carried(std::vector<int32_t>* load = nullptr) const;       // [unit]: per cent of what its supply is that the roads behind it bring, with all others who want the same; load: [square] tonnes a day asked of it
    int64_t roadTons(int cell) const;                           // what the roads of a square carry in a day, tonnes, as the ground is today
    std::vector<int32_t> frozen;                                // [nation]: men lost to the cold, of those in `dead`. Saved
    struct Told { int32_t hq = -1; Going what = Going::Firm; int32_t hour = -1; };
    std::vector<Told> grounds;                                  // what each staff of the player has last said about the ground, and when. Saved
    int fort(int cell) const { return forts_.empty() ? ground->fort[size_t(cell)] : forts_[size_t(cell)]; }        // works that stand today, 0..100
    // Lands whose peace goes with another's: Libya with Italy's, Egypt's, Palestine's with Britain's, whose troops stand there. [country]: bits. Only where the map has the south.
    // How many can live at a place in the desert: what road, port and wells allow. supply.cpp. For land not yet taken: as if the way there were ours.
    struct Living {
        int stock = 0, can = 0;                                 // tons in our depots round about: depots.cpp; and a day with their help, for as long as a blow lasts: never more than the road has room for
        int tons = 0, want = 0, here = 0, divisions = 0;        // a day: what can be brought there; what one of his divisions uses in a fight, with the water that must be carried; how many of his stand about there, in halves; how many can live there
        int km = 0, from = -1, port = -1;                       // the way by road from the railhead or harbour; that square; Ground::harbours, if it is one
        int dry = 0;                                            // Ground::dry of the place
        enum Why : uint8_t { Plenty, Road, Port, Far, Nothing } why = Plenty;     // what sets the limit
        explicit operator bool() const { return want > 0; }
    };
    Living living(uint8_t n, int cell) const;
    int comesBy(int cell) const;
    bool nobodys(int c) const { return ground->nobodys(c) || (ground->south() && ground->desert[size_t(c)] && war(owner[size_t(c)]) && !flow.empty() && flow[size_t(c)] < 15); }       // no army can stand there, his own or another's
    int convoys(uint8_t n) const;                               // thousandths of what it sends to such a land over the sea that arrive: allies.cpp
    // Field depots in the desert, and how an army minds its bread: depots.cpp.
    struct Dump { int32_t cell = -1; uint8_t nation = 0; int32_t tons = 0, since = 0; };
    std::vector<Dump> dumps;
    struct Bread { static constexpr int kEver = 9999; int hours = kEver, way = 0, back = -1; };      // hours it lasts where the division stands; hours of the way back; the place where there is enough for it, -1: here
    Bread bread(int unit) const;
    bool feedsOn(int unit, int cell) const;                     // is there enough for one more on a square ahead
    int laid(uint8_t n, int cell) const;                        // tons in its depots and its friends' round a place
    std::vector<std::pair<int32_t, int32_t>> warned;            // unit, hour: who has said that he must go back soon
    float tonsOf(const Unit& u) const;                          // a day in a fight, in the desert, with its water
    std::string tells(const Living& l) const;                   // "Two divisions can live there: the track from Bardia, 110 km, takes 400 tons a day, and the wells are poor."
    std::vector<Nations> bound;
    std::array<uint8_t, kNations> keeper_{};                    // the same the other way round: asked for each square
    void bind(uint8_t power, uint8_t land) { if (power >= kNations || land >= kNations) return; bound[power].add(land); if (!keeper_[land] || power < keeper_[land]) keeper_[land] = power; }
    uint8_t keeper(uint8_t land) const { return keeper_[land]; }        // whose wars it shares; 0: its own
    uint8_t master(uint8_t land) const { const uint8_t k = keeper(land); return k ? k : land; }
    Nations wards(uint8_t n) const { return bound.empty() ? Nations{n} : Nations{n} | bound[n]; } // it, and the lands that share its wars
    Nations kept() const { Nations all; for (auto& b : bound) all |= b; return all; }                 // every land that has declared no war itself
    void stocked(uint8_t land);                                 // what lies in its harbours when the war comes to it
    void bind();                                                // whoever is bound takes the wars of its power, if both sides hold land in the south
    std::vector<uint8_t> law;                                   // [square]: whose land by right; `owner` is who holds it
    std::vector<uint8_t> holders;                               // [area]: who it was given to, or kAsBegun. Empty as long as nothing has changed
    static constexpr uint8_t kAsBegun = 255;
    std::vector<Handover> handovers;
    std::vector<Guest> guests;
    std::vector<Resolve> resolves;                              // of nations the computer leads, in the order in which they came
    std::vector<Deployment> deployments;
    // His general staff (general.cpp), where his armies wait for him: it moves nobody it has not been left. It says what it sees and names whom it would send; his yes is for those, once.
    struct Counsel {
        struct Named { int32_t hq = -1, to = -1; std::vector<int32_t> units; };         // a corps, or a division without one, and the place
        int32_t said = -1, cell = -1;                           // the hour it last spoke, and about which place
        int32_t looked = -1;                                    // the hour it last worked out what it would say
        int32_t agreed = -1;                                    // the hour of his yes; -1: he has not said it
        bool relief = false;                                    // the front is broken, and nobody stands before him
        std::vector<Named> moves;                               // whom it has named, and who has not gone yet
    } counsel;
    bool asksLeave() const { return waits && counsel.said >= 0 && counsel.agreed < 0 && !counsel.moves.empty() && hour < counsel.said + kSpeaks; }       // what it has said can still be answered
    bool sends() const { return waits && counsel.agreed >= 0 && !counsel.moves.empty(); }       // he has said yes, and not all have gone
    void heed();                                                // send them
    // Which stretches of a country's border are thin, as its general staff reckons them: the thinnest first. Friends who stand there count. Whoever wants to help asks here.
    struct Thin { int32_t cell = -1; double holds = 0; int divisions = 0; };       // the middle of 90 km; strength against how likely the enemy is to come there; field divisions there, friends' too
    std::vector<Thin> thin(uint8_t nation) const;
    static constexpr int kSpeaks = 6 * 24;                      // hours
    // ---- The supreme command (supreme.cpp): how much of everything goes where. Everybody who moves a division for its staff asks here.
    std::shared_ptr<const std::vector<command::Doctrine>> doctrines;                // never changes: data/command/doctrine.tsv
    std::vector<Book> ledger;                                   // by country, of those who have an army
    const Book* bookOf(uint8_t nation) const { for (auto& b : ledger) if (b.nation == nation) return &b; return nullptr; }
    Errand errand(int unit) const;
    int theatreAt(const Book& b, int cell) const;               // the id of the one that place belongs to, 0: none
    int theatreOf(const Unit& u) const;                         // whose book it is in, by its id; 0 home
    struct Fronts { std::string head, text; int tone = 0; };    // for his page: one theatre each, the most important first; tone: -1 there are too few, 1 enough
    std::vector<Fronts> fronts(uint8_t nation) const;
    // What it believes of foreign divisions: belief.cpp. Reports by the trust one can have in them, and what it reckons to exist beside that, spread over where it could be. Every sum of a staff
    // or a government that needs to know where somebody else stands, or how strong he is, reads this or reckoned(); never `units` (docs/intelligence.md).
    struct Seen { int32_t cell = -1; uint8_t nation = 0; int32_t strength = 0, whole = 0; int16_t men = 0, size = 0; bool fast = false, works = false; int32_t unit = -1, age = 0; };          // tenths of power(); whole: with all its men; hundreds of men; size: tenths of divisions; works: the garrison of fortifications; unit: -1 for what is only reckoned, and only of one seen within a day may anything be read from it
    std::vector<Seen> believed(uint8_t nation, bool works = false) const;         // works: the garrisons of fortifications too
    const Estimate& reckoned(uint8_t by, uint8_t of) const;
    float fence(uint8_t nation, int cell, int dug) const;       // shield() of somebody there who has dug in so far
    double bulwark(uint8_t nation, int cell, int dug) const { return double(fence(nation, cell, dug)); }          // what ground, works and trenches would give somebody there: shield()
    static int trenches(const Seen& s) { return s.unit >= 0 && s.fast ? 300 : 700; }        // how far he has dug in: whoever is on wheels has not come to stay. From habit, nobody has measured it
    std::vector<Estimate> counted() const;                      // the truth, for reckon() and tests alone
    Estimate force_(uint8_t by, uint8_t of) const;              // reckoned(), and the truth where nobody reckons: friends, tests
    bool reports = true;                                        // false: everybody sees everything, as before 24 December 2026. Set by tests alone, to see what hangs on it
    bool commanded = true;                                      // false: nobody has a book, as before 24 December 2026. Set by tests alone, to see what hangs on it
    // allies.cpp. What a government weighs, in tenths of divisions: its word to him in points, how strong the enemy is against him (per cent), what it would have there, has there and on the way, has trained at
    // home and must keep, has untrained, has only called up; what harbours and depots there can feed. more: divisions that could go; fit: the best first.
    std::vector<Overseas> overseas;
    struct Weighed { int word = 0, need = 0; int16_t want = 0, there = 0, coming = 0, home = 0, keep = 0, raw = 0, forming = 0, harbours = 0, base = 0, more = 0; bool pressed = false, lost = false, coast = false; Overseas::Why why = Overseas::Peace; std::vector<int> fit, soon; };       // soon: trained, called up, and ready within a month
    bool overSea = true;                                         // set by out/allies alone, to see what hangs on it: nobody sends anybody
    Weighed weighAlly(uint8_t nation, uint8_t host) const;
    static constexpr int kAgain = 60;                           // days
    // The player asks an ally for troops, or to stand along that border. Answered in some days, Event::Word. False: not now, and why.
    bool beg(uint8_t ally, Overseas::Plea what, int first = -1, int last = -1, std::string* why = nullptr);
    bool mayBeg(uint8_t ally, Overseas::Plea what, std::string* why = nullptr) const;       // would it take the request today? Changes nothing
    std::vector<int32_t> around(uint8_t ally, int cell) const;  // the stretch it would be if he points there: its two ends, or nothing
    const Overseas* force(uint8_t nation, uint8_t host) const { for (auto& f : overseas) if (f.nation == nation && f.host == host) return &f; return nullptr; }
    bool agree(uint8_t host, bool yes);                         // the player's own: to what the ally asks of him
    int maySend(uint8_t ally, Overseas* there = nullptr) const; // and without having been asked: how many divisions of his could go to that ally today, six at most; there: where they would stand and land
    bool sendTo(uint8_t ally, int many), keepHome(uint8_t ally);
    int depotDay(const Overseas& f, const Weighed& w, int k) const;
    std::string city(uint8_t nation) const;                     // the name of its capital
    const std::string& adjective(uint8_t nation) const { return adjectiveOf(nations[nation].name); }
    int seat(uint8_t nation) const;                             // the square of its capital, -1
    int guest(const Unit& u) const;                             // in whose land over the sea it stands: which of `overseas`, -1
    int expedition(int hq) const;                               // which of `overseas` this staff belongs to, -1
    uint8_t country(const City& q) const { return law[size_t(q.cell)]; }
    // The order to mobilise, up to and with this wave of its country (0: the first); whoever is called already stays so. The days run from now.
    void callUp(uint8_t nation, int upTo);
    void standDown(uint8_t nation);                             // everybody home again in two weeks, with the men he has in peace
    void grow();                                                // once a day: what the others raise
    bool join(Growth& g, bool called);
    void muster(uint8_t nation, int upTo);
    void disperse(Unit& u);
    int lists(uint8_t nation) const;
    // An army as it is counted, by whoever speaks of it: tally.cpp.
    // On the map in peace, beside manoeuvres: ships on a visit, field works near a border. errands.cpp
    struct Visit { int squadron = -1, port = -1, days = 0; uint8_t host = 0; std::string place, ship, no; };
    Visit visitTo(double x, double y) const;                    // the harbour nearest to that place of the map, and which ship would go; no: why nobody can
    bool mayVisit() const, sendVisit(double x, double y, std::string* why = nullptr);
    struct Digging { uint8_t neighbour = 0; std::string place, no; };
    Digging digsAt(int cell) const;
    bool mayFortify() const, fortify(int cell, std::string* why = nullptr);
    void visited(int squadron, int port);
    Tally tally(uint8_t nation) const;
    Tally tally(const std::vector<int>& units) const;           // of these alone
    int fields(uint8_t nation, int days) const;                  // the strength of so many full divisions, in tenths, that could stand in the field so many days after an order: View::day30
    int reckons(uint8_t by, uint8_t of, int days = 30) const;   // the same as the staff of `by` believes it, in whole divisions and rounded as staffs do; of itself and its friends it knows
    Cargo cargo(uint8_t nation) const;
    int64_t listed(uint8_t nation, int days) const;             // men of divisions that are only lists of names, and could stand so soon after an order
    int called(uint8_t nation) const;                           // the highest wave under orders or under arms, -1: none
    std::vector<Wave> waves;                                    // of all countries, each one's in order; never changes
    void assignWaves(uint8_t nation, bool mobilised);           // for whoever makes a start: the best trained divisions are in the first waves
    static constexpr int32_t kNever = 1 << 30;
    Heavies heavies(int hq) const;                              // for an attack of this army: who stands with armies that neither attack nor are pressed
    void bring(int hq, const Heavies& h);
    bool lendTo(int troop, int unit);                           // corps troops to a division; -1: back to the staff
    const Aid& aid(int unit) const { static const Aid none; return size_t(unit) < aid_.size() ? aid_[size_t(unit)] : none; }
    // A corps, an army or an army group. An army group passes its directive on to its armies.
    Reply consider(int hq, const Directive& d) const;
    Reply direct(int hq, const Directive& d);
    void ask(int hq, bool yes);                                 // yes: it waits for approve() before it changes its plan
    Reply approve(int hq, const Hq::Option& o);                 // one of Hq::options, as it is or with other squares in it
    void releaseHq(int hq);                                     // back to its staff and what that had in mind
    std::vector<Hq::Option> weigh(int hq) const;                // the options as they are now
    // ---- His army in peace (station.cpp). Nothing of it is there, nor in the save, before he has moved somebody.
    // Another garrison for a division: as it is, by rail if it is far, and from then on its reservists come to it there. considerStation() says how long.
    bool cadre(const Unit& u) const { return u.peace > 0 && ((u.home && u.state == State::Mobilising) || u.afoot); }        // has only the men of peace
    Reply considerStation(int unit, int cell) const;
    Reply station(int unit, int cell, int wait = 0);            // wait: hours before it sets out
    std::vector<uint8_t> forbidden(uint8_t nation) const;       // areas of its own where it may have no soldiers by treaty: the Rhineland until somebody has marched in
    std::vector<int32_t> lodgings(const std::vector<int>& units, int cell) const;            // a square for each of them about that place, garrison towns first; -1: none
    bool barracksAt(int cell) const;                            // some division of peace has or had its garrison there
    bool displaced(const Unit& u) const { return u.district >= 0 || u.bound >= 0; }
    int trainsFor(const Unit& u) const;                         // as ride() loads it
    int wagons(const Unit& u) const { return 600 * std::max(1, u.men) / std::max(1, u.start); }        // a day under way, as the economy counts them
    int behind(const Unit& u, int cell) const;                  // hours its reservists would need to a place, later than at home
    std::vector<uint8_t> landOf(uint8_t nation, const std::vector<int32_t>& from) const;     // [square]: whoever stands there could walk to those: East Prussia is an island
    float battalions(const std::vector<int>& staffs, int upTo, const std::vector<int32_t>& line = {}, bool now = false) const;       // now: without those who have garrisons of their own; fit to fight, when all up to that wave have been called up; -1: as they are. line: only who can come there
    // Who would see so many divisions at his border: those that come from elsewhere, tenths of divisions there now and with these (unit, square) too.
    // Manoeuvres in peace, exercise.cpp: some divisions come to a place, train together for three weeks and go home. Only the player holds any.
    struct Exercise { int32_t cell = -1, since = 0, until = 0; std::vector<int32_t> units; std::vector<int16_t> skill; };        // until: 0 while they are still coming; skill: Unit::experience of each when it set out
    struct Drilled { int32_t unit = -1, hour = 0; };
    std::vector<Exercise> exercises;
    std::vector<Drilled> drilled;                               // who has been to one, and when it set out
    int32_t exercised = -1;                                     // the hour the last were over
    bool mayExercise(std::string* why = nullptr) const, exercise(int cell, std::string* why = nullptr), exercising(int unit) const;
    std::vector<int> exercisers(int cell) const;                // who would come there
    struct Witness { uint8_t nation = 0; int now = 0, then = 0; bool covers = false; };        // covers: enough for him to call up his covering troops
    std::vector<Witness> witnesses(const std::vector<std::pair<int, int32_t>>& more) const;
    struct Cover { uint8_t nation = 0; bool on = false, called = false; int32_t size = 0, since = -1, gone = -1, seen = -1, last = -1; };          // what a neighbour sees of it: tenths of divisions; since when that is enough, and since when no more; he has answered it; called: and called men up for it; seen: the hour from which he has known of it; last: the hour in which there was anything to be seen
    std::vector<Cover> covers;
    // The player's armies wait for him (waits.cpp): without a word of his an army of his country holds what it has, and asks once when it has something to ask. Only a
    // game with a player sets it; wars without one are what they were, and so are everybody else's armies. Orders of his (direct, approve) count as ever.
    bool waits = false;                                         // set by setWaits() alone
    void setWaits(bool on);                                     // off: everybody goes back to his staff at once
    bool asks(int hq) const { return !(regrouped_ && hqs[size_t(hq)].nation == player && empty(hq)) && (hqs[size_t(hq)].wants != Hq::Nothing || (idles(hq) && ends(hq) == hq && hqs[size_t(hq)].orderIn < 0 && hqs[size_t(hq)].asked < 0 && !war(player) && size_t(player) < eve_.size() && eve_[player] && faces(hq))); }        // it has something to ask him; before the first shot it has not said so yet
    bool nears(int hq) const { return faces(hq); }              // somebody stands before it
    static constexpr size_t kFull = 18;                         // divisions of an army of the player's: the general staff gives it no more
    static constexpr int kPool = 5 * 24;                        // hours a new division waits for him before the staffs take it. Ours
    bool idles(int hq) const;                                   // an army, or a corps under none, that has no word of his
    bool ordered(int hq) const;                                 // one that attacks by a course he has signed: its divisions ask for no better odds than those he has seen
    int ends(int hq) const;                                     // the army this staff belongs to, itself, or -1
    int leads(int hq) const;                                    // whose word its divisions go by: the corps, where that has one of its own, else the army
    bool rests(int hq) const;                                   // the same, asked for any staff: whether its divisions stand by for him
    void trust(int hq);                                         // go by your staff's plan, until that is carried out
    void stay(int hq);                                          // wait here
    void goOn(int hq);                                          // what it is about, his own order or a course, stays as it is: heard, and carry on
    bool apart(int hq) const;                                   // a corps he leads himself, or one that has done what he told it and waits for the next: its army leaves it alone
    std::vector<int> pool() const;                              // new divisions that wait to be given to somebody
    int give(const std::vector<int>& units, int hq);            // to an army; to an army group, which shares them out; -1: where the staffs want them. How many went
    std::map<int, std::vector<Hq::Option>> propose(const std::vector<int>& hqs) const;     // two or three courses for each, best first; what a staff would do itself is the first
    // ---- Commanders (people.cpp, docs/commanders.md). Only a game with a player sets it; then everybody lives by it. They decide, and touch no fight.
    bool persons = false;                                       // set by setPersons() alone
    void setPersons(bool on);
    std::shared_ptr<const People> roll;                         // never changes: data/oob/commanders.tsv, characters.tsv, ranks.tsv
    std::vector<Officer> officers;                              // [People::men]
    std::vector<Chair> chairs;                                  // [hqs]
    enum How : uint8_t { Moved, Relieved, Overrun, Dissolved, Arrested };    // how a post ended
    int leader(int hq) const { return size_t(hq) < seats_.size() ? seats_[size_t(hq)] : -1; }          // of People::men; -1: nobody, or nobody knows him
    int leaderOf(int unit) const { return size_t(unit) < unitSeats_.size() ? unitSeats_[size_t(unit)] : -1; }
    bool vacant(int hq) const { return persons && size_t(hq) < chairs.size() && chairs[size_t(hq)].had && leader(hq) < 0; }        // his chief of staff leads
    std::string rankOf(int man) const;                          // as his army says it, "" if it is not known for this day
    std::string titled(int man) const;                          // "Generaloberst Gerd von Rundstedt"
    std::string postOf(int man) const;                          // "commands the 10th Army", "without a command"
    int ageOf(int man) const;                                   // -1: not known
    int dial(int hq, Dial d) const;                             // of whoever leads there: 0 is average; a chief of staff in his place asks rather than dares
    int dialFor(const Unit& u, Dial d) const;                   // of the nearest above a division for whom anything is documented
    int paced(const Hq& q, int hours) const;                    // from his decision to the order
    float venture(int hq) const;                                // times the usual odds he asks for
    float leaning(int hq, Hq::Plan p, bool fast) const;         // points of a staff's score that he adds to the kind of plan he is known for
    struct Posting {                                            // what it would cost to give him that post
        std::string why;                                        // not empty: it cannot be done
        int days = 0;                                           // until he has the staff in hand
        int hole = -1, holeUnit = -1;                           // the staff or division he leaves
        int lacks = 0;                                          // grades
        bool knows = false;                                     // that army already: he comes from below in it
        int out = -1;                                           // who has to go
        explicit operator bool() const { return why.empty(); }
    };
    Posting considerPosting(int hq, int man) const;
    std::vector<int> candidates(int hq, size_t most = 12) const;               // whom one could take, the most sensible first
    bool appoint(int hq, int man), relieve(int hq, How how = Relieved), promote(int man);
    bool mayPromote(int man, std::string* why = nullptr) const;
    // For whoever makes staffs and divisions in the middle of a war: a man, by his id in data/oob/commanders*.tsv, at the head of one of them at once, without news and without days to settle in;
    // and somebody without troops who takes a side. False: nobody knows him, or he is dead or a prisoner.
    bool installs(const std::string& man, int hq, int unit = -1), sides(const std::string& man, uint8_t nation);
    void seat(), careers();                                     // who sits where, after `officers` has been changed; hourly, what they have done: for step() and tests
    std::string surname(int man) const;                         // "Rundstedt", "de Gaulle"
    std::string voice(int hq) const;                            // who speaks for it: "Guderian, XIX Corps"
    int believedLeader(int hq) const;                           // of a foreign staff: whom the player's country believes there, -1: nobody it knows of
    void fought(const std::vector<int>& won, const std::vector<int>& lost);     // divisions of a battle that is over
    // ---- A front on which nothing moves (quiet.cpp). Only a game with a player sets it; then all countries at war live by it, the others by their staffs' judgement.
    bool calms = false;
    void setCalm(bool on);
    void tell(int hq, Duty d);                                  // the player's word to an army, or to all under an army group; Usual: as its staff thinks right
    struct Earth { int32_t cell = -1; uint8_t nation = 0; int16_t made = 0; };      // field works: wire, mines, posts of logs and concrete, thousandths of what men can build there in some months. They stay with the place, and are nothing to whoever takes it
    std::vector<Earth> earth;                                   // by cell
    struct Landmark { int32_t x = 0, y = 0, day = 0; std::string sign, name; };         // what his government has built that is no work of war: masts, a works, a yard. It is seen, and does nothing by itself (src/states, Effect::Landmark)
    std::vector<Landmark> landmarks;
    void dig(int cell, uint8_t nation, int made);               // works that stand there from now on, at least so good
    void nod(int hq) { if (hq >= 0 && size_t(hq) < hqs.size()) hqs[size_t(hq)].wish = Hq::Content; }       // heard, and it goes on as it is
    int made(int cell, uint8_t nation) const;                   // for whoever defends that square; 0 where they are not his or his friend's
    struct Calm { int divisions = 0, faced = 0, away = 0, made = 0, skill = 0, heart = 0, weary = 0, nose = 0, foes = 0, named = 0; bool quiet = false; };        // means of its divisions, thousandths; foes: divisions known within 24 km of them; named: of these known by name
    Calm calm(int hq) const;
    bool still(const Unit& u) const;                            // it lies where it is, and nobody attacks
    int knows(const Unit& u, int cell) const { return u.nose > 0 && u.nosed >= 0 && ground->apart(u.nosed, cell) <= 2 ? u.nose : 0; }
    float opened(int cell, uint8_t defender) const;             // how much of what the defenders of a square have dug and built is of no use to them against those who attack it now, 0 to 0.5
    struct Pace { float works = 0, better = 0; };               // of an army in a week, if it does this: thousandths of works, per cent better in a fight
    Pace pace(int hq, Duty d) const;
    float building(const Unit& u, int cell, Duty d) const, learning(const Unit& u, Duty d) const;        // a day
    void lapse(int hq, bool front = false);                     // what was said for quiet weeks is over: he has let the army go, or it attacks. front: and what is before it is another
    bool news(int hq, int cell, int percent);                   // whether an army that has something to do, or was told to wait, may ask him for that attack: only if something has changed
    bool faced(const Unit& u) const;                            // in the line: land of his within two squares of it
    Duty dutyOf(const Unit& u) const;
    // A raid by night at an enemy square beside one of ours: a company, or a battalion with guns (big). The result comes the next morning.
    struct Foray { int32_t unit = -1, cell = -1, hour = 0; bool big = false; };
    std::vector<Foray> forays;                                  // ordered, not yet gone
    struct Signs { int days = -1, whom = 0; explicit operator bool() const { return days >= 0; } };         // of an attack, as it really is: days until it begins, on whom
    Signs looming(int cell, uint8_t nation) const;              // the truth: never for an interface
    struct Venture { Answer answer = Answer::NoForces; int32_t unit = -1, cell = -1, hour = 0; int odds = 0, men = 0, lose = 0; bool nobody = false; explicit operator bool() const { return answer == Answer::Yes; } };      // odds per cent; men who go; whom it may cost; nobody: none is known there
    Venture considerForay(int cell, bool big, uint8_t nation = 0) const;
    Venture foray(int cell, bool big);
    bool stopForay(int cell);
    // ---- Landings, and coming away by sea: landing.cpp. What the staff lays out; asking changes nothing.
    struct Sketch {
        bool ok = false, away = false, calm = false;            // calm: its craft need a smooth sea
        std::string no;
        uint8_t nation = 0, foe = 0;
        int32_t place = -1, port = -1, hour = -1, sooner = -1, later = -1;          // the harbour it is after; the day and hour of the first men, and the days before and after it that would do
        std::vector<int> units, beaches, from, follow, fly;     // of the first echelon each with its beach and its harbour of loading; who follows when the ships are back; who comes by air
        int portSize = 0, days = 0, ships = 0, atSea = 0, craft = 0, wave = 0;      // days until all is ready; hours; men its craft hold, and men in the first hour on all beaches
        int ashoreDay = 0;                                      // men on land after a day if nobody stood there
        double moon = 0, tide = 0;                              // lit, 0 to 1; metres between high and low water
        int kind = 0;                                           // shores::Kind
        int divisions = 0, coming = 0, works = 0, men = 0;      // known to stand there, and within three days' march; per cent; men known on those beaches
        double seaOurs = 0, seaTheirs = 0;
        int skyOurs = 0, skyTheirs = 0;                         // fighters that reach the place
        int needs = 0, beachBrings = 0, portBrings = 0, feeds = 0;          // tonnes a day; divisions the beaches alone can feed
        int risk = 0, lost = 0;                                 // thousandths of the ships and of the men on the way
        int chance = 0, stays = 0;                              // of a hundred: that they get ashore; that they are still there after a month
        int perDay = 0, guns = 0, tanks = 0, leaves = 0;        // coming away: men a day; what stays on the beach; men who will not be got away before the line gives way
        std::vector<navy::Point> way;                           // of those who are longest at sea
        command::Coast coast;
        command::Landing sum;
    };
    Sketch considerLanding(uint8_t nation, const std::vector<int>& units, int cell, int hour = -1, bool surprise = false) const;           // hour: of a day; -1: the staff chooses
    Sketch considerAway(uint8_t nation, const std::vector<int>& units, int cell) const;
    int wayOut(uint8_t nation, const std::vector<int>& units, int cell) const;             // the harbour of ours, or the beach, where these could be taken off; -1: they cannot get to the sea
    int orderLanding(const Sketch& s);                          // its id, or -1
    bool putOff(int id, int hour), callOff(int id);             // another day, before the ships have sailed; given up: whoever is at sea turns back
    const Landing* landing(int id) const { for (auto& l : landings) if (l.id == id) return &l; return nullptr; }
    const Landing* landingOf(int unit) const { for (auto& l : landings) if (l.live()) for (auto& p : l.parts) if (p.unit == unit && p.is != Landing::Part::Back && p.is != Landing::Part::Gone) return &l; return nullptr; }
    std::string shoreName(int cell) const;                      // as sailors would say it: the harbour near by, or else as on land
    int craft(uint8_t nation, bool* calm = nullptr) const;      // men its landing craft hold in one go: data/navy/craft.tsv, and what it has built
    std::vector<Landing> landings;                              // the last of them stay for his papers
    // purposes.cpp: the shore that was worth most when a supreme command last looked, and the sum: its aircraft go by it.
    struct Wish { uint8_t nation = 0; int32_t place = -1, hour = -1; int16_t sum = 0, clear = 0; };          // clear: what it would be if the sky over that shore were ours
    std::vector<Wish> wishes;
    std::vector<int> freeDivisions(uint8_t nation, int most, bool willed = false) const;             // that it could send over the sea, the best first. willed: its government has resolved it, whatever the book would keep where they are
    Sketch shoreFor(uint8_t nation) const;                      // of an enemy's, the one worth most, laid out in full
    int overWater(uint8_t nation, uint8_t on) const;            // states::Can::odds for a country that only ships reach
    // A squadron at sea: asked without doing anything, ordered, given back to its staff. sea.cpp
    navy::Navy::Reply considerSea(int squadron, const navy::Task& t) const;
    navy::Navy::Reply orderSea(int squadron, const navy::Task& t);
    void releaseSea(int squadron);
    // A division over the sea, to a harbour of one's own or of a friend, or to an enemy's shore where nobody stands: navy::Voyage. It goes to its harbour by rail or on
    // foot, is OnShip from the quay on, and has a square again when it is landed; `cell` stays its target. ships, sails, lands, most as in navy::Navy::Passage_, with the
    // hours to the harbour in sails and lands.
    navy::Navy::Passage_ considerVoyage(int unit, int cell, bool careful = false) const;         // careful: from a harbour where no bombers are near, though it be farther
    navy::Navy::Passage_ orderVoyage(int unit, int cell, bool careful = false);
    // Many at once, as they are drawn over the sea: who can go goes, who finds no ships waits for those that come back. Asking changes nothing.
    struct Convoyage { int go = 0, wait = 0, refused = 0, ships = 0, first = 0, last = 0, risk = 0, men = 0; int from = -1, to = -1; std::string no; };      // first, last: hours until the first is ashore and, about, the last; risk, men: thousandths, of all that go; no: why the refused stay
    Convoyage considerVoyages(const std::vector<int>& units, int cell) const;
    Convoyage orderVoyages(const std::vector<int>& units, int cell);
    int waitsFor(int unit) const { for (auto& [u, c] : waits_) if (u == unit) return c; return -1; }      // the square it waits for ships to; -1: it does not
    navy::Navy::Halt stopVoyage(int unit);                      // given up at once, or the ships turn back, or it is too late for that
    // What it knows of others, and the war as a whole.
    std::vector<Sighting> sightings(uint8_t by) const;
    bool hears(uint8_t nation, const Event& e) const { return !e.secret || friends(nation, e.nation); }
    std::vector<Decision> decisions() const;                    // steps of the player's country still to come
    bool decide(int turn, bool yes);                            // take or refuse one; before its day
    Answer declare(uint8_t by, uint8_t against);                // war, from the next hour
    std::vector<uint8_t> wouldFight(uint8_t by, uint8_t against) const;         // who would go to war with `by` for it, as the diplomats reckon today
    void propose(uint8_t by, uint8_t against, int32_t day, std::string text);   // an attack for the player to decide on: decisions(), decide()
    states::View view() const;                                  // what governments are shown
    std::vector<states::Act> acts;                              // what governments did in the last week, the newest last
    std::vector<states::States::Paper> asks() const { return cabinets ? cabinets.states.asks() : std::vector<states::States::Paper>(); }        // what the player's own state wants of him
    void answer(int row, states::Reply r, int days = 0) { if (cabinets && playerDecides) cabinets.states.answer(row, r, days); }
    // Who decides on war and peace is open (docs/prewar.md, section 2, question 1; the proposal is the player). False: his government does as it means to and
    // he is told; his orders in its crises are not heard, and an attack it decides on is not laid before him.
    static inline bool playerDecides = true;
    void setDay(int question, int32_t day) { if (cabinets && playerDecides) cabinets.states.set(question, day); }       // his moves in a crisis of his state; what comes of them is seen in the morning
    void drop(int question) { if (cabinets && playerDecides) cabinets.states.drop(question); }
    void force(int question) { if (cabinets && playerDecides) cabinets.states.force(question); }
    std::string place(int cell) const;                          // "Radom", "north of Radom"

    // Open a sector as a company battle: its units stand still here until the result comes back.
    Sector open(const std::vector<int>& units);                 // these divisions only
    Sector open(int cell, int reach);                           // all within so many squares
    void close(const Outcome& o);
    // How it stands in the middle: losses, spirit and places are booked, and the divisions stay in their battle.
    void book(const Outcome& o, bool back = false);
    void moveIn(int unit, int cell);                            // whoever has won the square on the field takes it, if nobody of the other is left on it
    void giveWay(int unit);                                     // beaten, and out of its battle: back to the best square behind it, or it lays down its arms
    bool behindWalls(const Unit& u) const;
    int heart(const Unit& u) const;                             // the most cohesion it can have: less in a country being overrun, and shut in
    Event& tell(Event::What what, uint8_t nation, int cell, int weight, std::string text, bool secret) { return say(what, nation, cell, weight, std::move(text), secret); }        // news from its battles
    // Every fight is a battle of companies (battlefield::Fights): fight() leaves the assaults to it, and staffs go on giving
    // orders to divisions that are in one.
    bool companies = false;

    bool enemies(uint8_t a, uint8_t b) const { return nations[a].foes.has(b); }
    int here() const { return here_; }                          // country numbers of whoever has land, troops or aircraft on the chart are below this. Loops over countries go so far: no hour looks at Brazil
    // ---- The powers beyond the chart, beyond.cpp
    std::shared_ptr<const std::vector<Beyond>> afar;            // in the order of data/world/states/powers.tsv; null: there are none. Never changes
    const Beyond* beyondOf(uint8_t n) const { return afar && n >= kFar && size_t(n - kFar) < afar->size() && (*afar)[size_t(n - kFar)].nation == n ? &(*afar)[size_t(n - kFar)] : nullptr; }
    std::shared_ptr<const Afield> farLand;                      // null: no wars there. Never changes
    std::vector<uint8_t> farHolds;                              // [piece]: who holds it. This and the next two are saved
    std::vector<FarHost> farHosts;
    std::vector<FarPush> farPushes;
    struct Affray { std::string question; uint8_t by = 0, of = 0; int32_t since = 0, lost[2] = {}; };      // a fight on a border without a war: affray.cpp
    std::vector<Affray> affray;                                 // saved with these
    std::vector<FarWord> farWords;                              // saved with them; only of whoever has said something
    void farTold(uint8_t by, const std::string& what, int much, int until);       // "strikes", "called", "halt", "oil"; the later word counts
    int strikes(uint8_t by) const { const FarWord& w = farWord(by); return hour / 24 < w.halts ? 0 : hour / 24 < w.strikesTo ? w.strikes : 100; }       // per cent of the attacks its staffs would make
    const FarWord& farWord(uint8_t by) const { static const FarWord none; for (auto& w : farWords) if (w.by == by) return w; return none; }
    void farWar();                                              // a week of them
    void farAhead(int weeks);                                   // tests and pictures
    void farSettled();                                          // land that was given away at a table, or bases on it
    std::vector<int> farWithin(uint8_t by, uint8_t of) const;   // pieces held by the one that an army of the other could march or sail to
    void governed() { hour = hour / 24 * 24 + 30, history(); }  // tests: a day of the governments alone, while the armies stand
    std::vector<std::pair<uint16_t, uint16_t>> farTaken() const;       // for the globe: areas that have changed hands since the first day, in order, and which of its realms holds them now
    const Afield::Way* wayOf(uint8_t n) const;
    const FarHost* farHost(uint8_t n) const;
    int64_t farPeople(uint8_t of, uint8_t by = 0) const;        // thousands on its land that are held by that one; 0: by itself and its friends
    std::shared_ptr<const std::vector<Law>> laws;
    bool holds(const Law& l) const;                             // today
    enum class Trade : uint8_t { Free, Cash, Credit, Never };   // of arms: nothing is laid down about it; for cash, fetched in the buyer's ships; given or lent; forbidden
    Trade armsLaw(uint8_t from, uint8_t to, std::string* why = nullptr) const;
    uint8_t raisedBy(const Unit& u) const;                      // of a division that sails under Britain's number: the dominion that raised it, 0: its own
    uint8_t leader(uint8_t n) const;                            // of a dominion or a puppet: whose wars it enters and leaves; 0: nobody's
    int voyage(uint8_t a, uint8_t b) const;                     // days a freighter needs between the two, 0: nobody knows
    void dawn();                                                // the wars that are fought already on the first day: once the governments have begun
    void stand();                                               // who stands by whom today
    bool asleep = false;                                        // none of them does anything, as if they were not there: to prove that the war of Europe is the same. Not saved
    bool friends(uint8_t a, uint8_t b) const { return a == b || nations[a].friends.has(b); }
    float power(const Unit& u, bool attacking) const;           // before ground; a full German infantry division is about 28
    int stores(const Unit& u) const { const int s = std::min(u.supply, u.ammo); return types[size_t(u.type)].motorised ? std::min<int>(s, u.fuel) : s; }      // the shortest of what it needs
    float shield(const Unit& u) const;                          // what the ground and digging multiply a defender by
    const std::vector<int>& at(int cell) const { static const std::vector<int> none; return slot_[size_t(cell)] < 0 ? none : piles_[size_t(slot_[size_t(cell)])]; }     // units holding ground there
    bool treeless(int cell) const;                                  // combat.cpp: no cover at all
    float naked(float tanks, float guns) const;
    int hostileNear(int cell, uint8_t nation) const { return threat_[nation].empty() ? 0 : threat_[nation][size_t(cell)]; }
    float reported(uint8_t nation, int cell, int reach) const { return expected(nation, cell, reach); }        // strength its staffs know of within that reach, from reports alone
    bool against(uint8_t a, uint8_t b) const { return enemies(a, b) || (a < eve_.size() && eve_[a].has(b)); }      // at war, or about to be
    bool war(uint8_t n) const { return bool(nations[n].foes); }
    int zoneOf(int cell) const { return ground->y(cell) / kZone * zonesWide_ + ground->x(cell) / kZone; }
    const std::vector<Zone>& zones() const { return zones_; }
    float foesNear(uint8_t nation, int cell, int reach) const { return expected(nation, cell, reach); }        // strength it believes stands within so many squares
    int side(uint8_t n) const { return side_.empty() ? -1 : side_[n]; }
    int harried(int cell, uint8_t nation) const;                // per cent slower for the enemy's aircraft, by day
    bool night() const { int h = hour % 24; return h < 5 || h >= 20; }

private:
    // split.cpp, levy.cpp
    void rifts(), levies(), militias(), raiseNew(Split& s, int side), ripen(Split& s, int side), crossings(Split& s, int side), flights_(), helped(Split& s), divideShips(const Split& s, const Schism* row), divideAir(Split& s, const Schism* row);
    void renamed(const Split& s);                               // what follows from a split and is in no file
    int formOf(const Split& s, int side, const std::string& id) const;                 // a type, -1
    int placeFor(const Split& s, int side) const;
    int theatreMass(const Split& s) const;
    int leash(const Unit& u) const;                             // squares; 0: none
    int asFar(const Unit& u, int cell) const;
    void sways(uint8_t n, const std::string& what, int size);   // paths.cpp: an answer of its government
    int32_t safeField(uint8_t n, int from, bool front) const;
    // supreme.cpp
    struct Picture { std::vector<Theatre> theatres; std::vector<command::Place> places; std::vector<int16_t> line; int32_t share = 0, unit = 0, keeps = 0; bool open = true; };       // line: [unit] of ours: its theatre
    Picture picture(uint8_t nation, const Resolve* also = nullptr) const;
    void supreme();                                             // daily: whose plan is due, or overtaken
    void plan(uint8_t nation, bool event, const Resolve* also = nullptr);           // also: an attack that is being resolved, and is not in `resolves` yet
    uint64_t worldOf(uint8_t nation, const std::vector<int>& lost) const;
    std::vector<states::Can> answers_(uint8_t nation, const Picture& p) const;
    Nations claimed(uint8_t nation) const;
    int likely(uint8_t nation, uint8_t of) const;               // thousandths: that this neutral attacks it one day
    const command::Doctrine& doctrine(uint8_t nation) const;
    const std::vector<std::pair<int32_t, int32_t>>& borders() const;                // squares of land whose neighbour another country holds, as things are today
    mutable std::vector<std::pair<int32_t, int32_t>> borders_;
    mutable int32_t bordersAt_ = -1, bordersOf_ = -1;
    void told(const std::vector<int>& divisions, int cell, uint8_t host = 0);        // they go to that place, or over the sea to that ally: the book has them there from now on
    int32_t spares(const Book& b, int theatre) const;           // strength it can give, below 0: none
    bool lets(uint8_t nation, int hq, Nations against, std::map<int, int32_t>& gone) const;           // may this army go against those? gone: by theatre, who has left with those asked for before
    std::pair<int, std::string> cost(uint8_t nation, int cell, double takes) const;                  // tenths of points: what it would lay bare elsewhere to bring so much together there
    // allies.cpp
    void allies(), resolveAllies(), reinforce(), depots_();
    float fetch(const Unit& u, float want);
    float fedShare(const Unit& u) const, roomShare(const Unit& u) const;
    bool mindsBread(int unit);
    const std::vector<float>& roads() const;
    mutable std::vector<float> roads_;                          // of this hour, never saved: made of haul and of who stands where
    mutable int32_t roadsAt_ = -1;
    void sendMore(Overseas& f, const Weighed& w), answerAlly(Overseas& f), askPlayer(Overseas& f, const Weighed& w), ashoreThere(Overseas& f), leadThere(Overseas& f), goHomeOver(Overseas& f, const std::vector<int>& mine);
    bool choosePlace(Overseas& f, int many) const;
    void manStretch(Overseas& f), leaveStretch(Overseas& f);
    int forceStaff(Overseas& f), corpsFor(const Overseas& f);
    int quayOf(navy::Point p) const;
    bool chooseQuay(Overseas& f, int unit) const;
    int homeQuay(uint8_t nation, int unit) const;
    void keepWord(Overseas& f), tidyPlayers(Overseas& f);
    int depots(int days, bool pressed) const;
    void sides(const Overseas& f, Nations& foes, Nations& open) const;
    float landed(const Overseas& f) const;
    int beside(const Overseas& f) const;
    int32_t nextReady(uint8_t nation) const;
    void exercisesDay();                                        // exercise.cpp
    // station.cpp
    void stationed();                                           // hourly, if anybody is out
    // The one place that says what a division of his is in peace, and where it belongs: nobody else sets afoot, lodged, tents, district, bound, leaves or parts.
    enum class Life : uint8_t { SetsOut, ToFront, Joins, ToGarrison, Filled, StoodDown, Parted, Settles, AtWar, Turned };
    void live(int unit, Life how, int cell = -1, int at = 0);
    void travel(int unit, int cell);
    void noticed();                                             // daily: what the neighbours see
    void answerMass(Cover& k);
    void begins();                                              // attacks prepared in peace
    void hand(const std::vector<int>& divisions, const std::vector<int>& corps, int to);
    bool entire(int hq, const std::vector<uint8_t>& in) const;
    void restore(const std::vector<int>& corps, const std::vector<int>& divisions);
    void emptied(int hq);
    void loosen(Unit& u);
    int leads(const Unit& u) const;
    void astray();
    bool longWay(const Unit& u, int cell) const;
    bool regrouped_ = false;                                    // he has put somebody under another staff: worked out by rebuild()
    // strike.cpp
    void turn(int hq, Hq::Phase to, Hq::End why);
    void quit(int hq);                                          // it has another word now
    bool assault(const Hq& q, const Directive& d) const;
    bool with(int hq, const Unit& u) const;
    int whose(const Unit& u) const;
    std::string stopped(int hq, Hq::End why) const;
    std::string thirst(int hq) const;
    void stand(int hq, bool all);
    bool same(const Hq& q) const;
    void amend(int hq);
    void dueBy(Hq& q);
    void tellOff(int hq, const std::vector<int>& go);
    void strikes();
    void peaceful(int hq);
    void gatherAt(int hq);
    void joins(Unit& u);
    void anew(int hq);
    void follow(int hq);                                        // the staff goes where its divisions are
    std::vector<int> closed(int hq) const;                      // of those who go, whoever is not far behind the foremost
    void question(int hq);                                      // something has changed on its way, and only he can say what follows
    void advance(int hq);
    void spend();
    void endStrike(int hq, Hq::End why);
    void reach(int hq);                                         // the front they hold goes as far as the goal
    float dares(const Unit& u) const;                           // the share of its country's odds it wants before it attacks; 0: none
    std::vector<int> spared(int hq, std::vector<FrontView::Part>& parts, int32_t goal, float most, int least, int top) const;
    void holds(Hq& q);
    bool stirred_ = false;                                      // anybody displaced or out: worked out by rebuild()
    // campaign.cpp
    int nearestRoom(int cell, uint8_t nation, const std::vector<int>& crowd) const;       // the square next to that one on its own or a friend's land where fewer than three divisions stand, -1
    void musters();                                             // orbat.cpp, once a week: men called up fill the depots, and divisions that a later table has come out of them
    void commands(bool there);                                   // they are countries of this war, or are none any more
    int prize(uint8_t nation, int cell) const;                  // orbat.cpp: what it is worth to it to hold that place beside the place itself, tenths of points. Only on the further chart
    bool open(const Arrays::Way& w) const;                      // nobody who fights that country stands on it
    void affrays();                                             // affray.cpp
    void takeField(), spread(int piece = -1, uint8_t from = 0), gather(), given();                       // orbat.cpp: the armies of `arrays` on their squares; the account's land on the squares, and back
    void fitTo(const std::shared_ptr<const Ground>& on);        // every list by the square, the town and the zone as long as that ground has them; between two hours, and rebuild() after it
    void rebuild();
    void history();
    void govern();                                              // states.cpp: once a day at six
    // paths.cpp: what a government orders beside that, and what stays of it.
    struct Sends { uint8_t nation = 0, host = 0; int16_t many = 0; };           // divisions more than it would send that ally by itself
    void ordered(const states::Act& a);
    bool pathed() const;                                        // there is anything of it to be saved
    std::vector<Sends> sends_;
    int16_t staffs_[kNations] = {};                             // per cent of the time its orders took on the first day; begin() sets 100
    void rights();
    void helpers(), shutRoutes(Country& b);                     // help.cpp
    void holds(), guardLands(), abroad();                         // occupied.cpp
    void keep(), weariness(), reckoning(), tables(), enact(const peace::Table& t), limit(uint8_t nation, int divisions);         // treaty.cpp
    void handOver();
    void barracks();
    void goHome(Unit& u);
    void disband(Unit& u);
    void cold();                                                // sky.cpp: once a day, what the night has cost
    int slips(int nearest, int days) const;                     // sky.cpp: by how many days the forecast for so many days ahead is wrong in that square of 256 km
    float digs(int cell) const;                                 // sky.cpp: what a day's digging gets done in that soil, beside summer's
    std::shared_ptr<const Skies> skies_;
    bool monthsSet_ = false;                                    // what its governments know of the seasons
    void raiseWorks();                                          // terms.cpp: what of them stands today
    void relay();                                               // supply.cpp: railways of countries at peace, once a day
    int laying(uint8_t nation) const;                           // per cent of a square of line its railway troops put back in six hours
    uint64_t books() const;                                     // save.cpp: which data files these are
    // assemble.cpp
    std::vector<int> borderWith(uint8_t n, Nations whom, std::vector<int16_t>& behind) const;
    std::vector<int32_t> spare(uint8_t n, Nations whom, const std::vector<int>& border) const;
    void assemblies();
    void outbreak(uint8_t by, uint8_t against, bool attacks);   // a war begins between them: who holds, who attacks
    void deploy(Deployment& d, int& today);
    void happen(size_t turn);
    void rest();
    bool firm(const Unit& u) const { return u.cut == 0 && u.state != State::Withdrawing && u.state != State::Routed; }
    void garrisons();
    void arrivals();
    void enlist(Unit u);
    bool caused(const std::string& needs) const;                // "lost ID...", "fallen NATION", "peace NATION", "invaded NATION"
    void hold();
    Event& say(Event::What what, uint8_t nation, int cell, int weight, std::string text, bool secret = false);
    float unit(int who, int purpose, int k = 0) const;          // random 0..1, a function of its arguments and the hour
    int draw(float expected, int who, int purpose, int k = 0) const;
    void leave(Unit& u, State end, int percentCaptured);
    int rally(const Unit& beaten, int men);
    void rearGoes(uint8_t nation, int men, bool interned);
    void take(int cell, uint8_t nation);
    void record();                                              // Unit::been
    void put(int unit, int cell);                               // moves it in the index as well
    void believe();                                             // fear_ and seen_ from known
    void reckon();                                              // belief.cpp: once a day, the estimates that are due, and where the unseen could be
    void haunt();
    std::vector<int64_t> soon(int days) const;
    void enters(Tally& r, const Unit& u) const;
    void service(), listens(), ciphers(), agency(), flies(), attaches(), deceives(), gatherings(), compare(), openBooks();        // service.cpp
    void hears_(const Agent& a, const std::string& name), hides(uint8_t nation, uint8_t foe, int cell), lent(uint8_t nation);
    bool card(uint8_t by, int unit, Report r);
    Event& whispers(uint8_t nation, int cell, int weight, std::string text, uint8_t other = 0);
    bool skilled_(uint8_t nation, const char* programme) const;
    std::vector<Holders> wide_;                                 // [cell]: whose land is within 96 km
    int wideAt_ = -1;                                           // -1: land has changed hands since
    void wides();
    void unmasked(uint8_t by, int unit, bool seen);             // service.cpp: a lie has been found out; seen: by somebody who was there
    double trust(const Report& r) const;                        // 0 to 1
    void rims();
    void watchBorders();                                        // in peace, by everybody, of everybody
    std::vector<Holders> rim_;                                  // [cell]: whose own land is within 16 km. Follows from `owner`
    std::vector<uint8_t> rimOf_;                                // `owner` as it was when that was last looked at
    bool meets(const Turn& t) const;
    int room(int cell, uint8_t nation) const;                   // the nearest square there with fewer than three divisions
    int landing(int cell, uint8_t nation) const;                // nearest square of land it may stand on
    // move.cpp
    void move();
    void ride(Unit& u);
    float cost(const Unit& u, int from, int d) const;           // hours for one step; negative: no way
    bool route(Unit& u, int to, bool avoid, int slack = 0) const;
    bool lineTo(int from, int to, uint8_t nation, std::vector<int32_t>& path) const;
    void arrive(Unit& u, int index);
    bool crowded(int cell, const Unit& u, int most = 3) const;  // three divisions of its side fill a square; brigades count half
    bool provided(int hq, int cell) const;                      // other armies of ours are after it already, and strong enough
    // combat.cpp
    void fight();
    void patrols();                                             // patrols.cpp: what a front costs where nobody attacks
    // people.cpp
    std::vector<int32_t> seats_, unitSeats_;                    // [hqs], [units]: who leads there. Follows from `officers`
    void takesOver(int man, int hq, int unit), leaves(int man, How how), lose(int hq, bool interned), newcomers(), postings(uint8_t nation), hearsOfThem();
    void credit(int cell, uint8_t from, uint8_t to);
    double fitness(int hq, int man) const;
    bool failing(int hq, double* how = nullptr) const;
    std::vector<int> chain(const Unit& u) const;                // the men above it, its own first
    // quiet.cpp
    void calmly();                                              // hourly
    void school(int unit);
    void judge(int hq), sally(int hq);
    void week(int hq);
    void finds(int hq);
    void raid(const Foray& f);
    float chances(const Unit& u, int cell, const Unit* foe, bool big) const;
    bool dim(int by, const Unit& u, int look, Report& r, const std::vector<int16_t>& nose, int unit);        // what is seen of a division that lies still; false: the usual rules hold
    void retreat(int index, int from);
    // bridges.cpp
    void demolitions();
    void mend(Bridge& b, int hours);
    int mending(const Bridge& b) const;
    std::string nameOf(const Bridge& b) const;
    bool beset(const Bridge& b) const;
    void fell(Bridge& b, int minute, uint8_t by);
    Bridge* bridgeAt(uint64_t id);
    Bridge& keep(const Bridge& b);
    // shelled.cpp
    void shell(int cell, std::vector<Shelled::Spot> more);
    void bombard(int unit, int from, int target);               // an hour's shells by the theatre's rules, from one square at the next
    // supply.cpp
    void supplies();
    void feed(Unit& u, float points);
    void rations(Country& home) const;
    // economy.cpp
    void muster(Country& home);                                              // ties the divisions of the first morning to the economy's
    bool fights(uint8_t nation, const std::string& land) const;               // at war with the country of that name, and it still stands
    void account(Country& home);                                             // once a day
    bool shelve(Country& k, uint8_t nation, std::shared_ptr<const nation::Shelf> shelf, int day, const std::vector<int32_t>& kinds, std::string& why) const;
    void moreBooks(), reach(Country& k), minister(Country& k), deliver();       // lands.cpp
    bool recruit(Country& home, int formation, int quality);                   // false: no place for it today
    void equip(const Country& home, Unit& u, const nation::Formation& f) const;      // men, weapons and training as the economy gave them
    bool ends(Unit& u, const Change& c);                        // before a division of home.nation is given up; false: not yet
    void inherit();                                             // those that go on under another name
    std::vector<std::pair<int, int>> heirs_;                    // [later], formation; within one call of arrivals()
    bool besieged(const Unit& u) const;                         // enemy troops on six of the eight sides
    bool stronghold(int cell) const { const int k = ground->city[size_t(cell)]; return k >= 0 && ground->cities[size_t(k)].strong; }
    std::shared_ptr<const research::Data> studied_;             // as the tables have it, once there is something of its own in lab.data
    struct Fielded { uint8_t nation = 0; int16_t arm = 0; int32_t share = 0; };
    std::vector<Fielded> fielded_;                              // thousandths of its tanks that are of that kind: worked out again every night, and after a file is read
    int classes_ = 0;                                           // of ships, that the files have; 0: nobody has drawn up any
    int newShip(uint8_t nation, const std::string& name, int kind, int type, int tons, int yard);
    int classOf(int arm) const;                                 // Book::classes
    Docks* docksOf(uint8_t nation, int ship, Keel** k);
    void yardDay(Docks& d, int day, int64_t pot, const std::function<int(int, int)>& slips, const std::function<void(Keel&, Keel::Told)>& told) const;
    void layClasses(), shipyards(), mendFast(), breaks(uint8_t nation, const std::string& treaty, const std::string& text, const std::string& ship);
    void draft(uint8_t nation, nation::Data& d) const;         // its models, behind those of its economy
    void invent();                                              // its programmes, and its vehicles for the battle
    void rearm();                                               // squadrons that get an aircraft of its own
    void field();                                               // fielded_
    void armoury();                                             // every night: what waits is begun, what is ready is built
    void learn();                                               // types, patterns and what stands for what, out of `designs`
    bool designsFit() const;
    bool raised(const Unit& u) const { const Country* k = books(u.nation); return k && k->raises && !k->kinds[size_t(u.type)].empty(); }      // by the economy, not by the calendar
    // command.cpp
    void look();
    void command();
    void attack(int hq);
    struct Task { int unit; Mission mission; int target; };
    void await(int hq);                                         // waits.cpp
    void come(int hq, Hq::Wants why, std::string said);         // it comes to him
    void begun(Hq& q, int days);
    std::string aim(const Hq& q, int cell) const;               // the place as its plan has it: "Radomsko", and not "north-east of Czestochowa"
    void passed(int hq);                                        // places of its staff's plan that are ours already are no news
    void tally();                                               // men lost, hourly
    bool newly(Unit& u);                                        // it can fight from this hour on: into the pool, if it is the player's to give
    double potential(const Unit& u) const;
    bool tied(int hq, uint8_t foe) const;                       // it has a front of its own against somebody else
    void resolved();                                            // daily: what governments have resolved, its armies, its day, and its end: resolve.cpp
    void offensives(), partners(uint8_t nation, uint8_t foe), adopt(uint8_t nation), suggest(const Push& p), answerAttacks();         // offensive.cpp
    bool set(const Push& p, int32_t when, Nations with, bool onlyWith = false);
    bool gatherHere(Resolve& r, bool settled), stopsNow(Resolve& r, bool today, std::string& why), goesNow(Resolve& r), waitedLong(const Resolve& r) const;
    void calledOff(const Resolve& r, const std::string& why);
    bool gather(const Resolve& r);                              // its armies are told off and sent to the border
    void release(const Resolve& r);                             // they attack
    bool driesOut(const Unit& u) const { return types[size_t(u.type)].motorised && u.fuel < kDry && !(u.target >= 0 && friends(u.nation, owner[size_t(u.target)])); }        // on wheels, without petrol, and not on its way home
    bool meant(const Hq& q, int cell) const { return !q.only || q.only.has(law[size_t(cell)]) || q.only.has(owner[size_t(cell)]); }       // whether it goes for that place
    double means(const Resolve& r) const;                       // of an attack on nobody but those it goes against: what its armies are worth against all that stands there
    void setsOut(int hq, const Resolve& r, int first);          // one of them, and what it sets out to do; first: the place where it breaks through
    double opposite(int hq, uint8_t foe, const std::vector<Seen>& seen) const;                 // resolve.cpp
    bool invaded(uint8_t nation, uint8_t but) const;            // an enemy, other than that one and its friends, holds more of its own land than a corner: general.cpp
    void generals();                                            // daily: general.cpp, what a general staff does with those it can miss
    struct Piece { int hq = -1; std::vector<int> units; int cell = -1; float strength = 0; };       // a corps, or one division that has none
    std::vector<Piece> loosePieces(uint8_t nation, bool all) const;         // all: of the player's too, whom he has told nothing
    struct Survey {
        struct Place { int32_t cell = -1; double add = 0; double wet = 0; double near = 1; };         // add: for a neutral he has to come through first; wet: 0 to 1, behind a great river, and those beside it; near: how much of him is known within reach of it, against the place where most is
        std::vector<Place> line;
        std::vector<float> stand;                               // [square]
    };
    Survey survey(uint8_t nation) const;
    double holds(const Survey& v, const Survey::Place& p, int from = -1, double less = 0) const;
    struct Move { Piece who; int32_t to = -1; bool urgent = false; };                // to -1: none
    Move cover(uint8_t nation, bool all, const std::vector<int32_t>& shut, const std::vector<int32_t>& net) const, relief(uint8_t nation, bool all) const;
    int carry(uint8_t nation, bool broken, bool all, std::vector<Counsel::Named>* named = nullptr);       // divisions that went; named: who, and where to
    void dispatch();                                            // of those he has said yes to, as many as the trains take today
    void counsels(bool broken);
    void inwards();                                             // inward.cpp, once an hour
    std::vector<Directive> shares(const Course&, const std::vector<int32_t>& hqs) const;
    // Whether the general staff may take it from where it is: not whoever goes by the player's word, given to itself, its corps or its army. asked: he is asked about it, or has said yes at that
    // hour (since): then those too to whom he has said nothing, or told to wait before that.
    bool mayTake(const Unit& u, bool asked, int32_t since) const;
    void underWay(Unit& u) { if (u.sent >= 0 && u.detached == u.sent + kUnderWay) u.detached = hour; }        // it is there, or has another word now: its staff has it
    void underWay(int hq) { if (hq >= 0 && size_t(hq) < under_.size()) for (int i : under_[size_t(hq)]) if (units[size_t(i)].train == Rail::None) underWay(units[size_t(i)]); }
    // A word for the whole army is for those too who had been told off for a blow, a neck or a pocket: they come back to it.
    void backToArmy(int hq) { underWay(hq); if (hq >= 0 && size_t(hq) < under_.size()) for (int i : under_[size_t(hq)]) if (Unit& u = units[size_t(i)]; u.train == Rail::None && u.detached > hour) u.detached = hour; }
    static constexpr int kUnderWay = 6 * 24;                    // hours for which no staff gives it anything else to do
    // answer.cpp: what a staff does when a front breaks, on either side of the break. A sack is land of one side that hangs on the rest of it by a neck: its squares, those of the neck from the sack outwards, who is in it, their strength, and the first square outside.
    // far, nearer: how many steps each of its squares, and each of the neck, is from there; deep: the farthest division.
    struct Sack { std::vector<int32_t> cells, neck, units; std::vector<int16_t> far, nearer; float inside = 0; int32_t out = -1; int deep = 0; };
    std::vector<Sack> sacks(int side, const std::vector<int32_t>& borders) const;
    bool goesOn(const Unit& u, int cell, float shut) const;     // it leads an attack on wheels, and does not turn round for that
    bool ahead(const Hq& corps, int at, int to) const;          // or back by no more than a third of the way it has come
    int onwards(const Hq& corps, int at, float strength, int theirs) const;     // where a group on wheels goes when the places of its plan are used up; -1: it stands
    void respond();                                             // four times a day
    Leg lineBehind(int hq, const std::vector<int>& mine) const; // the next line behind an army that will not hold where it is
    int shift(const Piece& p, int to, uint8_t nation);          // by rail to that place, and under the army there; how many went
    void posts(Deployment& d, Nations foes, int thrust, std::vector<uint8_t>& faces) const;        // where each of its armies goes, and whom it has before it there: assemble.cpp
    void remember();                                            // hourly: restraint.cpp
    int64_t menOf(int hq) const;
    float wary(int hq) const;                                   // times the usual odds it asks for before it strikes back
    bool shown(int hq) const;                                   // its demonstration has cost enough
    void pooled();                                              // daily: whoever has waited long enough goes where the staffs want him
    bool faces(int hq) const;                                   // the enemy, or whoever will be one today, within some days' march
    void onward(int hq);                                        // a task of his: done, out of time, stuck, or a better chance beside the way
    struct Force { std::vector<int> units; int cell = -1; float strength = 0, fast = 0, supply = 0, cohesion = 0; };      // the troops of an army and what they are worth
    Force gather(int hq) const;
    std::vector<Hq::Option> options(int hq, const Force& f) const;
    std::vector<Task> share(int hq, const Force& f, Hq::Option& o, bool arrowsGiven, bool drawn = false) const;      // fills in the arrows; drawn: they are only looked at
    void corps(const std::vector<int>& divisions, int objective, int lane, const Directive& d, std::vector<Task>& out) const;
    void spread(std::vector<Task>& tasks, uint8_t nation) const;
    bool within(const Directive& d, int cell) const;            // its boundaries
    bool beyond(uint8_t nation, int cell) const;                // land promised to the Soviet Union
    void arriveOrder(int hq);
    void lend();
    void support(int troop, int unit);
    void allot();
    void shareLoss(int unit, float part, bool captured);
    void demonstrate(int hq, const std::vector<int>& mine);
    void deploy(int hq, const std::vector<int32_t>& line, Mission m, int delay);
    void peacetime(uint8_t by, uint8_t of);
    void pact();
    void fronts();
    bool comes(const Unit& u) const;
    void leaveFront(const std::vector<int>& staffs);            // it is gone
    void man(const std::vector<int>& staffs);
    FrontView shared(const std::vector<int>& staffs) const;
    void drill(int unit);
    bool companions(int unit) const;
    void reserves();
    void guards();
    void defend(int hq), digBehind(int hq, const std::vector<int>& mine, const Leg& l);      // digBehind: whoever is free of it goes to its next line first
    int breakout(const Unit& u) const;
    int refuge(const Unit& u) const;
    void send(Unit& u, Mission m, int cell, int delay, bool his = false);       // his: the player's own
    float expected(uint8_t nation, int cell, int reach) const;  // strength it believes stands within reach
    float worth(uint8_t nation, int cell) const;                // of what it believes stands on a square, with the ground's help
    // air.cpp
    void air();
    float wingCraft(const Wing& w) const;                       // lab.cpp: how good its aircraft and its way to fly them are, against history
    // purposes.cpp
    int shoreWorth(uint8_t nation, int cell) const, harboursOf(uint8_t nation, uint8_t on, int32_t when, bool order), bleeds(uint8_t nation) const;
    Sketch weighed(uint8_t nation, Sketch s, int aim) const;
    int32_t comesOver(uint8_t nation, int* about = nullptr) const;
    int refuge(uint8_t nation, int16_t* share) const;           // states.cpp
    void succour(), comesAway();
    void shoresOf(), coasts(), atSea(), inTheAir();
    // landing.cpp
    void overTheSea(), storm(Landing& l), prepares(Landing& l), beachhead(Landing& l), takeOff(Landing& l), concludes(Landing& l, Landing::End how), noticed(Landing& l), drops(Landing& l);
    bool board(Landing& l, Landing::Part& p, bool storm), disembarked(const navy::Landed& d), rearGuard(Unit& u, int percent);
    void foothold(Landing& l, Landing::Part& p, int cell), thrown(Landing& l, Landing::Part& p);
    std::vector<int> strand(int cell, uint8_t nation, int many) const;       // squares of an enemy's shore about that place, the best first
    int harbourNear(int cell, uint8_t nation, int far) const;   // the one a landing there is after: a square
    int landingHour(int cell, int earliest, int most, bool unseen, double* fits = nullptr) const;
    int sizeOf(int cell) const;                                 // of the harbour on or beside that square, 0: none
    std::vector<Seen> suspected(uint8_t nation) const;          // what it knows, or believes, of the enemy's divisions
    double gale(int cell) const;                                // metres a second
    void tonnage();
    int32_t brought(Landing& l) const;
    int heed(const Landing& l, int weight) const { return !player || l.nation == player || l.foe == player || friends(player, l.nation) || enemies(player, l.nation) ? weight : std::min(weight, 1); }       // of news of it, to the player
    float overBeach(int unit) const;                            // the part of a division that is on land while the rest unloads
    int32_t landings_ = 0;                                      // the last id
    // sea.cpp
    template <class F> void ashore(F f);
    void afarAtSea(navy::Shore& v), oceans();                    // sea.cpp: what the navies beyond the chart must know; what came of their hour
    navy::Shore::Afar afar_;                                    // worked out once a day, or when it is empty; not saved
    int afarDay_ = -1;
    void withShore(const std::function<void(navy::Shore&)>& f) const;           // the same for other files
    void sail(bool first = false);
    void broadside();
    int offQuay(int quay, uint8_t nation) const;
    navy::Navy::Passage_ askVoyage(int unit, int cell, navy::Shore& v, const navy::Navy::Passage_* like, bool careful = false) const;
    void lostAtSea(int unit, int dead, int taken);
    void shipping();                                            // troops that come to the quay, and those that are landed
    bool lift(int unit, int cell, navy::Lift& l, std::string& no) const;
    Aid fromSea(int cell, uint8_t nation) const;
    struct Broadside { int cell; uint8_t nation; int32_t kilograms; int16_t calibre; };
    std::vector<Broadside> fromSea_;                            // of the hour just gone
    std::vector<int32_t> crossed_;                              // whom somebody has sent over the sea: history's passages leave them alone
    std::vector<std::pair<int32_t, int32_t>> waits_;            // unit, square: who waits for ships, in the order in which they were told
    std::vector<std::pair<int32_t, int32_t>> voyageTo_;         // unit, square: where those at sea are to go when they are landed
    std::vector<int32_t> coast_;                                // [cell]: the nearest land within 40 km
    std::vector<uint8_t> beach_;                                // [cell]: ships' guns reach it
    double flight(const Wing& w, int zone) const;
    void strike(int wing, int planes, bool night, double through);              // a raid on works in its zone; through: the share of its bombs that gets there
    bool beams(uint8_t nation) const;
    double defenders(uint8_t by, int cell) const;
    void photographs();                                         // what reconnaissance finds of the raids of the last days
    bool spares(uint8_t a, uint8_t b) const;
    void bases();

    // All of this is worked out again from the state above, so it is not saved.
    std::vector<int16_t> slot_;                                 // [cell]: index into piles_, or -1
    std::vector<std::vector<int>> piles_;
    std::vector<int> used_;                                     // cells with a pile
    std::vector<Paged<uint8_t>> threat_;                  // [nation][cell]: enemy divisions there or next to it
    struct Span { int32_t lo = 1 << 30, hi = 0; void add(int32_t c, int32_t round) { lo = std::min(lo, c - round), hi = std::max(hi, c + round + 1); } };
    // What all staffs ask about the whole land, kept while owners stay the same and mended row by row when they change: seams.cpp. Follows from `owner` and `law`.
    struct Seams {
        const Ground* of = nullptr;
        std::vector<uint8_t> owner, law;                        // for which it holds
        std::vector<std::vector<int32_t>> row;                  // [row]: squares of land with somebody else's land beside them
        std::vector<int32_t> cells, shores;                     // all of these, in order (also where that is water, which has the owner of its coast); squares of land with water beside them, which never change
        std::vector<int32_t> count, steep;                      // [law * kHolders + owner]: squares of land; [owner]: those in the mountains
    };
    mutable Seams seams_;
    const Seams& seams() const;
    std::vector<Paged<int16_t>> fear_;                    // [nation][cell]: strength it believes stands there
    std::vector<Paged<uint8_t>> dread_;                   // [nation][cell]: next to a square it fears
    std::vector<std::vector<std::pair<int, int>>> seen_;        // [nation]: cell and strength of each fresh report
    std::vector<std::pair<int, int>> edge_;                     // squares along the borders of the start, and the square beyond
    std::vector<int> at_war_;                                   // countries at war
    std::vector<uint8_t> forts_;                                // [square], of today; follows from the date
    std::vector<std::vector<int>> under_;                       // units below each headquarters, at any depth
    std::vector<Zone> zones_;
    int zonesWide_ = 0, zonesHigh_ = 0;
    uint8_t soviet_ = 0;
    std::vector<int8_t> side_;                                  // [nation]
    std::vector<Aid> aid_;                                      // [unit]
    std::vector<uint8_t> quiet_;                                // [nation]: at war, but every enemy has fallen
    std::shared_ptr<const std::vector<Nation>> first_;           // [nation - kFar]: as they stood on the first day, for a war saved before there were any
    int here_ = kFar;                                           // rebuild()
    std::vector<Nations> eve_;                                  // [nation]: whom it attacks today by the timeline, so orders across that border can be given before the war
    std::vector<int16_t> spirit_;                               // [nation]: the most cohesion its troops can hold, falling with the country
    Nations against_[kSides] = {};                              // countries each side fights
    template <class A> void visit(A& a);
    bool sound() const;                                         // every index in range
};

inline std::string dateOf(int day) { return calendar::words(day); }      // "1 September 1939", from a day of the calendar

// ---- Preparing a start (ground.cpp, load.cpp) -----------------------------------------------------------------
bool readSeason(const std::string& folder, Season& s, std::string& why);         // data/campaign
bool readRoads(const std::string& path, Ground& g);             // data/map/roads_1939.sq, sky.cpp
bool sumRoads(const std::string& path, const std::vector<Nation>& nations, Ground& g);           // data/campaign/roads.tsv: as many as each country had
bool writeRoads(const std::string& path, const Ground& g, const std::vector<uint8_t>& hard, const std::vector<uint8_t>& earth);
// The squares of another chart laid behind Europe's. If it is wider, the columns with the least land at its rims are left out; `lost`: squares of land in them.
// Whose the land of a further chart is: by the globe's table, on that day, once the countries have their numbers. How many squares belong to nobody who has one.
int settle(const map::Globe& globe, int day, Ground& g, const Campaign& c);
// Asia's squares, and the armies of its tables (folder: data/world; empty: none), for a war that has begun (readStart()), to lie ready until somebody needs them: Campaign::wake(). `lost` as in beside(). How many squares of its land are nobody's.
int lay(Campaign& c, const Ground& other, const map::Globe& globe, int day, const std::string& folder, std::vector<std::string>& notes, int* lost = nullptr);
void readArrays(const std::string& folder, Campaign& c, std::vector<std::string>& notes);
void readAffrays(const std::string& folder, Campaign& c, Arrays& out);
void seat(Ground& g, const Campaign& c);                        // orbat.cpp: the squares of the further chart by the numbers of the commands there
std::shared_ptr<Ground> beside(const Ground& europe, const Ground& other, int* lost = nullptr);
std::shared_ptr<Ground> readGround(map::World& world, std::string& error, bool afresh = false, bool north = false);       // afresh: not from europe.squares; north: without the land south of 34 N, as it was before south.map: for saves of that time
bool writeSquares(const map::World& world, const Ground& g);     // that file, beside the map
struct Files { std::string oob, own; };                         // folders: data/oob and data/campaign
struct Start {                                                  // one line of data/starts.tsv
    std::string id, title;                                      // "1939-09-01"
    int day = 0, hour = 0;                                      // of the calendar; the first hour of that day
    std::map<std::string, std::string> files;                   // the file that plays a part here, where it is another than usual
    // "" where this start has none
    std::string file(const std::string& part, const std::string& usual) const { auto i = files.find(part); return i == files.end() ? usual : i->second == "-" ? "" : i->second; }
};
std::vector<Start> readStarts(const Files& f, bool all = false);          // the first is the usual one; there is always one. all: those for tools as well
// start: Start::id, or "" for the usual one.
bool readStart(const Files& f, map::World& world, std::shared_ptr<Ground> g, Campaign& c, std::string& error, std::vector<std::string>& notes, const std::string& start = "", const std::string& country = "");       // country: whose player it is, as the map calls it; empty: Germany
void readAfield(const std::string& folder, const map::World& world, int day, const states::Data& d, Campaign& c, std::vector<std::string>& notes);       // afield.cpp, after the governments have their numbers
void readBeyond(const std::string& folder, const map::World& world, int day, states::Data& d, Campaign& c, std::vector<std::string>& notes);       // beyond.cpp: data/world into Campaign::beyond
Files findFiles(const std::string& program);                    // looks beside the program and up from the current folder

}  // namespace campaign
