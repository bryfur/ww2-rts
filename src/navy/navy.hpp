// The war at sea: every warship by name, squadrons with orders, what they find and what they do to each other and to the shore.
// Rules, sources and what the numbers mean: docs/navy.md.
//
// An hour is laid out before it is shown: plan() decides who sails where, who meets whom and what comes of it, minute by minute;
// settle(), when the hour is over, books it. In between everything may be asked for any second of the hour: at(), clashes, salvoes.
// water.cpp, navy.cpp, staff.cpp, fight.cpp and save.cpp are the simulation: no graphics, files or clocks, stored state is whole numbers,
// chance is a function of the seed, the hour and who asks. load.cpp prepares a start; layer/ draws.
#pragma once
#include "bits.hpp"
#include "net.hpp"
#include "water.hpp"
#include <tuple>
#include <map>
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <unordered_map>
#include <string>
#include <vector>

namespace map { class World; class Weather; }

namespace navy {

// ---- What things are ------------------------------------------------------------------------------------------
enum class Kind : uint8_t { Battleship, Carrier, Cruiser, Destroyer, TorpedoBoat, Submarine, FastBoat, Escort, Minesweeper, Minelayer, Gunboat, CoastShip, Auxiliary, Merchant, kKinds };
const char* words(Kind k);                                      // "destroyer"
struct Guns { int16_t number = 0, calibre = 0; int32_t range = 0; };        // millimetres; metres
struct Class {                                                  // a row of data/navy/classes.tsv
    std::string nation, name;
    int length = 100, beam = 10, draught = 40, knots = 20, cruise = 12, range = 3000;      // metres, draught in decimetres; sea miles at the speed of cruising
    int belt = 0, deck = 0;
    Guns guns, second;
    int flak = 0, tubes = 0, torpedoes = 0, mines = 0, asw = 0, men = 100;
    int planes = 0, fighters = 0;                               // of a carrier: data/navy/carriers.tsv; fighters: per cent of them
    bool boat = false;                                          // a submarine: its row has tubes and, after a slash, torpedoes
};
struct Model { std::string name; float length = 100, draught = 4; };             // data/units/ship_looks.tsv: what it is drawn as

enum class Cause : uint8_t { Guns, Torpedo, Mine, Bombs, Charges, Scuttled, Interned, Taken };
enum class State : uint8_t { Ready, Refit, Reserve, Building, School, Sunk, Interned, Taken, Scuttled };      // from Sunk on it takes no more part
struct Ship {
    std::string id, name;
    int16_t type = 0, look = -1;                                // Book::classes, Book::models
    uint8_t nation = 0;
    Kind kind = Kind::Destroyer;
    State state = State::Ready;
    int32_t tons = 1000;
    int32_t due = -1;                                           // hour a refit ends or a new ship joins; -1: not known
    int32_t squadron = -1;                                      // -1: in a yard, laid up or not built yet
    int16_t home = -1, berth = -1;                              // port it lies in or belongs to; Port::berths, -1 at sea
    int16_t hull = 1000, engine = 1000, guns = 1000;            // thousandths of what is whole
    int32_t burns = -1;                                         // minute, from the calendar's day 0, at which the last fire is out
    int16_t flood = 0;                                          // water in it, thousandths of what sinks it; falls with pumping, rises with fresh holes
    int32_t miles = 0;                                          // fuel, sea miles at cruising speed
    int16_t shells = 1000, small = 1000;                        // for the main guns and the second ones, thousandths of a full magazine
    int16_t torpedoes = 0, mines = 0, charges = 1000;
    int16_t skill = 500, dead = 0;
    int32_t endHour = -1; int16_t endSecond = 0;                // when it went down or was given up
    Point end;                                                  // and where
    bool shallow = false;                                       // it lies on the bottom of a harbour, and can be seen
    std::string fate;                                           // "bombed, off Hel"
    Cause cause = Cause::Guns;                                  // of its end
    bool gone() const { return state >= State::Sunk; }
    bool fit() const { return state == State::Ready; }
};

// Stay: in port. Patrol: up and down about a place. Hunt: the same, after submarines. Block: before a harbour. Support: guns for the land war
// and against works on the shore. Strike: against ships in a harbour. Lay, Sweep: mines. Escort: keep to another squadron. Move: to a port of
// ours, to belong there. Escape: out of a sea that cannot be held, to a friend's port or a neutral's. Raid: far from home against trade.
enum class Order : uint8_t { Stay, Train, Patrol, Hunt, Block, Support, Strike, Lay, Sweep, Escort, Move, Escape, Raid, kOrders };
const char* words(Order o);
struct Task {
    Order order = Order::Stay;
    Point at;                                                   // where; the middle of the patrol, the target, the end of the minefield
    int32_t reach = 0;                                          // metres about it
    int32_t port = -1, squadron = -1;                           // Move, Strike: the port; Escort, Strike: whom
    int32_t from = 0, until = 0;                                // hours; it sails so as to be there at `from`. until 0: until something else is said
    bool operator==(const Task&) const = default;
};
constexpr int32_t kVisit = 1 << 29;                             // Task::until of a Move to a harbour abroad in peace: she lies there for five days and goes home again (src/campaign/errands.cpp)
struct Knot { int32_t second, way; };                           // of the hour; metres along the path
struct Squadron {
    std::string name;
    uint8_t nation = 0;
    Kind kind = Kind::Destroyer;                                // of its greatest
    std::vector<int32_t> ships;                                 // the leader first
    int32_t home = -1;                                          // port it belongs to
    int32_t port = -1;                                          // where it lies; -1: at sea
    int32_t station = -1;                                       // beyond the map: one of Book::ports; -1 on it
    int32_t back = -1;                                          // hour it reaches the station it is bound for, or the edge of the map
    Task task, next;                                            // next: an order on its way
    int16_t nextIn = -1;                                        // hours until it has it; -1: none
    bool held = false;                                          // the player commands it: the staff leaves it alone
    int16_t why = 0;                                            // Why: what its staff had in mind
    std::vector<Point> path;                                    // behind it as far as its line is long, and ahead
    std::vector<uint8_t> limit;                                 // [path]: knots allowed on the way to that point, 0: as fast as it likes
    int32_t gone = 0;                                           // metres made on it at the full hour
    std::vector<Knot> run;                                      // the hour laid out: seconds and metres, both rising
    int32_t sailed = -1;                                        // hour it left port; -1: in port
    int32_t rest = 0;                                           // hour until which it stays in port, to coal and mend
    int16_t knots = 0;                                          // in the hour laid out
    int32_t war = -1;                                           // hour its country went to war, as it was told
    int32_t seen = -1;                                          // hour an enemy last saw it, and it knows that he did
    int16_t fleet = -1;                                         // Navy::fleets; -1: with nobody but its own staff. Saved with the fleets, not here
    bool sea() const { return port < 0 && station < 0; }
};
enum class Why : int16_t { None, Peace, Plan, Land, Enemy, Mines, Trade, Home, Fuel, Harm, BaseLost, TooStrong, Player, kWhys };
const char* words(Why w);

// ---- Fleets: src/navy/fleets.cpp, docs/sea-and-air.md ---------------------------------------------------------------
// A stretch of sea: all that lies within `reach` of a line; of a single point it is a circle. Nothing here knows a sea by its name: names come from data/navy/areas.tsv.
struct Waters {
    std::vector<Point> line;
    int32_t reach = 0;                                          // metres; 0: none
    std::string name;                                           // "the German Bight", or empty for one that was painted
    double off(Point p) const;                                  // metres from the line
    bool has(Point p, double more = 0) const { return reach > 0 && off(p) <= reach + more; }
    Point middle() const;
    explicit operator bool() const { return reach > 0 && !line.empty(); }
    bool operator==(const Waters&) const = default;
};
// What a fleet is charged with. None: its staff does as it sees fit, by all the rules of staff.cpp.
enum class Charge : uint8_t { None, Battle, Convoys, Hunters, Blockade, Raid, Lay, Sweep, Landing, Threat, kCharges };
const char* words(Charge c);                                    // "Guard convoys"
enum class Risk : uint8_t { Careful, Usual, Any, kRisks };      // what odds it asks for, what harm it bears, how many rest in port
struct Standing { Charge what = Charge::None; Risk risk = Risk::Usual; Waters where; bool operator==(const Standing&) const = default; };
struct Fleet {
    std::string name, admiral;
    uint8_t nation = 0;
    int32_t base = -1;                                          // a port
    Standing order;
    bool held = false;                                          // the player's: no staff changes its order
    bool own = false;                                           // raised by him
    int32_t since = -1;                                         // the hour of that order
    int16_t theatre = -1;                                       // of a country led by the computer: which theatre of its book it serves, by Theatre::id
    // What came of it since then. missed: merchant ships of ours lost out of convoys it was to guard; stopped: ships turned back or taken by a blockade.
    struct Count { int32_t merchants = 0, tons = 0, warships = 0, lost = 0, dead = 0, convoys = 0, missed = 0, mines = 0, swept = 0, stopped = 0; bool operator==(const Count&) const = default; } count;
};

struct Berth { Point at; float heading = 0; int length = 0; int8_t side = 0; std::string keeps; };         // the ship's middle; radians from east. side: 0 anchor or buoy, 1 the quay is on her left, -1 on her right. keeps: for that ship
struct Port {
    std::string name, nation;                                   // nation: in 1939, by name
    Point at;
    int size = 1;
    std::vector<Point> lane;                                    // from the sea in
    std::vector<Berth> berths;                                  // quays first, then anchorages
    bool station = false;                                       // beyond the map: at is the gate
    int miles = 0;                                              // from there
    int16_t point = -1;                                         // of Book::net, for a station: where on the earth it really lies
    uint8_t power = 0;                                          // whose it is while the war on land has nothing to say of it: the country that uses it
};
struct Battery {                                                // guns on the shore that can hit ships
    std::string name, unit;                                     // unit: the troops it belongs to, as the orders of battle call them
    uint8_t nation = 0;
    Point at;
    Guns guns;
    int16_t left = 1000, shells = 1000, dug = 500;              // guns that still fire, thousandths
    bool given = false;                                         // lost with its garrison
    std::vector<Point> pits;                                    // where each gun stands, if that is known; from the start, not out of a save
    float facing = -1;                                          // compass degrees; -1: not known
};
struct Mines { uint8_t nation = 0; Point a, b; bool magnetic = false; int16_t number = 0, left = 0; int32_t hour = 0; Nations known; bool drawn = false; int16_t sunk = 0; int32_t found = -1; };       // a line of so many; known: by nation; found: the hour in which one of the other side first knew

// ---- An hour of it --------------------------------------------------------------------------------------------
struct Salvo {                                                  // one round of all guns of a size that bear, or one stick of bombs, or a spread of torpedoes
    enum What : uint8_t { Gun, Torpedo, Bomb, Charge } what = Gun;
    int16_t second = 0;                                         // of the hour, when it is fired
    int32_t by = -1;                                            // a ship; -2 - battery; -1 aircraft
    int32_t at = -1;                                            // the ship aimed at; -2 - battery; -1: the land at `x`
    Point x;                                                    // where it comes down, map metres
    int16_t calibre = 0;
    uint8_t shots = 0, hits = 0;
    int16_t flight = 0;                                         // tenths of a second until it is there
};
struct Blow {                                                   // what is to be seen of harm
    enum What : uint8_t { Hit, Fire, Mine, Torpedoed, Bombed, Sunk, Silenced } what = Hit;
    int16_t second = 0;
    int32_t ship = -1;                                          // -2 - battery
    Point at;
};
struct Clash {                                                  // a fight, for whoever wants to read or watch it
    int16_t from = 0, until = 0;                                // seconds of the hour
    Point at;
    std::vector<int32_t> squadrons, batteries;
    std::string name;
};
struct Fall { uint8_t nation = 0; Point at; int16_t calibre = 0; int32_t shells = 0; int32_t squadron = -1; int16_t from = 0, until = 0; };     // what falls on the land in the hour: for the war there
struct News {
    int32_t hour = 0; int16_t second = 0;
    Point at;
    uint8_t nation = 0, other = 0;                              // whose news it is, and against whom
    int8_t weight = 1;                                          // as campaign::Event: 0 detail, 1 worth a line, 2 worth slowing down for, 3 worth stopping for
    bool secret = false;                                        // only its own side knows
    int32_t squadron = -1, ship = -1;
    std::string text;
};
struct Sight {                                                  // what a nation knows of a foreign squadron
    int32_t hour = -1;                                          // when; -1: nothing
    Point at;
    int16_t heading = -1;                                       // degrees from east, if it was moving
    uint8_t ships = 0, kind = 0;                                // how many, and what the greatest looked like
    uint8_t flags = 0;
    enum : uint8_t { Named = 1, Peace = 2, Port = 4 };          // known by name; from peacetime files; lying in a port
};
struct Loss { int32_t hour; uint8_t nation, by; Kind kind; int32_t tons; int32_t ship; uint8_t cause; };      // cause: Cause
const char* words(Cause c);

// ---- What the war on land says ----------------------------------------------------------------------------------
struct Need { uint8_t nation; Point at; int32_t worth; };       // the land war would like shells there: enemies it knows, by its own front
struct Planes { int32_t group; uint8_t nation; Point at; int32_t reach; int16_t planes, quality; bool dive, torpedo; Point about{}; int32_t within = 0; bool night = false; };       // about, within: ordered against harbours and ships there, metres; 0: wherever it finds some. aircraft that may fly against ships in this hour; reach: kilometres
class Shore {
public:
    virtual ~Shore() = default;
    int hour = 0;
    uint64_t seed = 1;
    uint8_t player = 0;
    int start = 0;                                              // minute the war began, from its hour 0: the first shots of ships fall then
    int first() const { return start / 60; }
    int firstMinute() const { return start % 60; }
    std::array<Nations, kNations> foes{}, friends{};            // by country id; foes: at war, or about to attack
    std::array<Nations, kNations> threats{};                    // who stands ready to attack it, war or not
    std::array<bool, kNations> fallen{};                        // no army left in the field
    virtual uint8_t owner(Point p) const = 0;                   // who holds the land there, or the land nearest to it; 0 nobody
    std::array<Nations, kNations> pledged{};                    // whose ships it lets in though it is not at war yet: allies and those it has given its word
    virtual bool stands(const std::string& unit, uint8_t nation, Point p) const = 0;       // whether the troops a battery belongs to still hold it
    virtual void bombers(std::vector<Planes>&) const {}         // every group that could be sent against ships on some day, with what it could spare; planes: those that are in this hour
    // An open shore, for that country's troops: free; held by an enemy on it or beside it, as far as they know or, `there`, as they find it; or closed to them, because it is a neutral's.
    enum Coast : uint8_t { Free, Held, Closed };
    virtual Coast coast(uint8_t, Point, bool) const { return Free; }
    virtual double cover(uint8_t, Point) const { return 0; }     // of bombers that go for ships of that country there, the share its fighters keep off
    virtual bool joined(uint8_t, Point, Point) const { return true; }      // whether that country's troops can walk from the land near the one to the land near the other
    std::vector<Need> needs;
    std::vector<Planes> planes;
    // Once a day, `weighed`: whose harbours and towns it does not bomb, for fear of the answer.
    bool weighed = false;
    std::array<Nations, kNations> shy{};
    // Beyond the chart, once somebody asks: null, and nobody stirs there.
    struct Afar {
        std::vector<uint8_t> holds;                             // [Book::ports]: who has a harbour out there now; 0: as on the first day
        struct Due { uint8_t by, on; int32_t hour; };
        std::vector<Due> dues;                                  // wars a government has resolved on, and the hour
        struct Lands { uint8_t by, on; int16_t point; };
        std::vector<Lands> lifts;                               // where whose army is landing or wants to: the point of the net off that coast
        std::function<int(uint8_t, uint8_t)> alarm;             // how much the one fears the other: States::alarm
    };
    const Afar* afar = nullptr;
    bool enemies(uint8_t a, uint8_t b) const { return foes[a].has(b) || foes[b].has(a); }
    bool allied(uint8_t a, uint8_t b) const { return a == b || friends[a].has(b); }
    bool lets(uint8_t a, uint8_t b) const { return allied(a, b) || pledged[a].has(b) || pledged[b].has(a); }
    bool war(uint8_t n) const { return bool(foes[n]); }
};

// ---- Trade: src/navy/trade.cpp -----------------------------------------------------------------------------------
struct Route {                                                  // data/oob/sea_routes.tsv; its way from lanes.tsv
    std::string id, cargo, names[2];                            // names: of its ends
    int64_t year = 0;                                           // tonnes of cargo a year, as its file has it
    enum Kind : uint8_t { Bulk, Trade, Ocean, Convoy, Coast, Ferry, Supply } kind = Trade;
    std::vector<Point> way;
    std::vector<double> along;                                  // metres at each point
    double length = 0;
    Point lo, hi;                                               // the box round it, with the room
    // Ships do not follow each other on a string: at each point, how far they spread to the left and right of the way, in metres, and which way is left.
    struct Room { double left = 0, right = 0, x = 0, y = 0; };
    std::vector<Room> room;
    std::pair<double, double> beside(size_t i, double u) const { const Room& r = room[i]; const double o = u > 0 ? u * r.left : u * r.right; return {way[i].x + r.x * o, way[i].y + r.y * o}; }       // u: -1 right, 1 left
    int ships = 0;                                              // a month, each way
    uint16_t months = 0xfff;                                    // bit 0: January; ice lets ships through
    std::vector<uint8_t> flags;                                 // under which they sail
    int32_t tons = 4500, knots = 9;                             // gross register tons, about; speed
    int16_t ends[2] = {-1, -1};                                 // ports; -1: beyond the map
    uint8_t nations[2] = {0, 0};                                // whose trade it is, at either end
    int16_t looks[3] = {-1, -1, -1};                            // Book::models: what sails there
    // data/navy/convoys.tsv: from which day of a war they sail together (-1: never), how often, in how many columns; where the escorts lie and how far they go
    int16_t convoys = -1, gap = 48, columns = 2;
    bool home = false;                                          // at the end of the way, not its beginning
    double escorted = 0;                                        // metres from there
    double leaves = 0;                                          // outward bound, from home, they part after so many metres and go on alone; 0: they do not
    int many() const { return std::clamp(ships * gap / 730, 8, 40); }      // ships in a convoy
};
constexpr double kColumns = 900, kAstern = 350;                 // metres between columns, and between ships in one
struct Traffic { int16_t open = 1000; uint8_t why = 0; int32_t sunk = 0, passed = 0, convoys = -1; };       // thousandths of a route's ships that sail these days; Stop; so far
enum class Stop : uint8_t { None, Ice, War, Blockade, Lost, Danger, kStops };
const char* words(Stop s);
struct Merchant { int route = -1, number = 0; double x = 0, y = 0; float heading = 0, speed = 0; int32_t tons = 0; uint8_t flag = 0; int16_t look = -1; bool back = false; int32_t convoy = -1; };     // one of the many: nobody keeps her, she follows from the route and the hour. convoy: its number on the route; -1: she sails alone
struct Gone { int32_t route, number, hour; bool back; };        // sunk: not to be seen any more

// ---- Troops at sea: src/navy/troops.cpp --------------------------------------------------------------------------
// One division in a group of steamers. It loads at a quay, sails like a convoy, with escorts if there are any, and lands at a quay or on a shore. Whose unit it is and
// what becomes of it ashore is the land war's affair: it hears of it by Navy::landed.
constexpr Point kNowhere{-1000000000, -1000000000};             // of news that has no place on the map
constexpr double kDeep = 250000;                                // ours: no bomber flies by day over more of an enemy's or a neutral's land than this to look for ships
constexpr int kTroops = 127;                                    // as a route: a ship of a voyage
// storm: a landing (src/campaign/landing.cpp): it goes though somebody stands there, and though the war with him has not begun; what happens on the shore the land war says, hour by hour. light: men without their guns and
// vehicles, as they come off a beach. leave: it does not sail before that hour, so that it is there at the right one. swift: the first of them ride in destroyers and cruisers, which have guns of their own. These four are saved with the landings.
struct Lift { uint8_t nation = 0; int32_t cargo = -1; std::string name; Point from, to; int32_t men = 0, tanks = 0; bool shore = false, careful = false, storm = false, light = false, swift = false; int32_t leave = 0; };      // what is to go. careful: rather by a farther harbour than under bombers; shore: `to` is on an enemy's coast where nobody stands
struct Voyage {
    enum Leg : uint8_t { Gathering, Loading, Sailing, Landing, kLegs } leg = Gathering;      // Gathering: ships are together, the troops still on their way to the quay
    int32_t id = 0;
    Lift what;
    int16_t from = -1, to = -1;                                 // ports; to -1: a shore
    int32_t sails = 0, until = 0;                               // the hour in which it leaves; the end of this leg
    int16_t load = 24, unload = 24;                             // hours
    int16_t ships = 0, knots = 12;
    uint64_t sunk = 0;                                          // by ship
    Nations seen;                                               // who has seen it in the last hours
    int32_t seenHour = -1000, lostMen = 0, lostTanks = 0, taken = 0;     // lostMen: drowned or killed; taken: in the enemy's hands
    bool home = false;                                          // called back
    std::vector<Point> way;
    Route line;                                                 // worked out of `way`, not saved
    bool open() const { return leg == Sailing || (leg == Landing && what.shore); }          // under way, or at anchor off a shore: no harbour protects it
};
struct Landed { int32_t cargo = -1; Point at; int32_t lostMen = 0, lostTanks = 0, taken = 0; bool shore = false, home = false, all = false; };      // all: no ship is left; whoever is not lost or taken was picked up

struct Plan {                                                   // data/navy/plans.tsv: what a command means to do with a squadron when a war begins or threatens
    uint8_t nation = 0;
    std::string squadron;                                       // its name, or the beginning of it
    enum When : uint8_t { War, Threat } when = War;             // at war with `against`; or `against` is about to attack
    uint8_t against = 0;
    int from = 0, until = 0;                                    // hours after that
    int weight = 50;                                            // against other ideas of its staff
    Task task;                                                  // from, until not used
    Point to;                                                   // Lay: the other end
    std::string port;
};

enum class Conduct : uint8_t { Unseen, ShipMines, AirMines, AirTrade, Magnetic, Unwarned, kConduct };        // data/navy/conduct.tsv: ways to make war on trade, each from a day of the war on
struct Flight {                                                 // aircraft that belong to a navy and lay mines: data/oob/air_units*.tsv
    std::string name;
    uint8_t nation = 0;
    Point at;
    int16_t planes = 0, reach = 0, load = 0;                    // kilometres out and back; mines in each
};

struct Basin { std::string name; int closed = 0; std::vector<Point> outline; };
struct Book {                                                   // never changes during a war
    std::vector<Basin> basins;                                  // data/navy/basins.tsv
    int basin(Point p) const;                                   // -1: none
    Water water;
    std::vector<Class> classes;
    std::vector<Model> models;
    std::vector<Port> ports;
    std::vector<Plan> plans;
    struct Narrow { Point at; int radius = 0; std::vector<uint8_t> owners; };        // water under the eyes and guns of its owners: their enemies go round if they can
    std::vector<Narrow> narrows;
    std::vector<Route> routes;
    std::vector<std::string> nations;                           // by country id
    std::shared_ptr<const map::Weather> weather;                // null: fair everywhere
    std::array<int32_t, kNations> lift{};                       // tons of shipping each has for troops at a time: a fiftieth of its merchant fleet [ours]
    int16_t steamers[2] = {-1, -1};                             // Book::models: what carries men, and what carries vehicles
    std::array<uint8_t, kNations> power{};                      // [country]: whose fleet uses its harbours: Britain's at Gibraltar, Malta and Alexandria
    std::vector<std::array<int16_t, size_t(Conduct::kConduct)>> conduct;        // [nation]: days; -1: never; of Magnetic a share in per cent
    int port(const std::string& name) const;
    std::vector<Waters> seas;                                   // data/navy/areas.tsv, as far as this map has them
    struct Muster { uint8_t nation = 0; std::string name, admiral; int32_t base = -1; std::vector<std::pair<std::string, std::string>> takes; };       // data/navy/fleets.tsv, for the day of the start: "port", "Scapa Flow"
    std::vector<Muster> musters;
    struct Yard { uint8_t nation; int year, tons; };            // data/navy/building.tsv: merchant ships launched in a year, gross register tons
    std::vector<Yard> yards;
    struct Tide { Point at; double range = 0, high = 0; };       // data/navy/tides.tsv
    std::vector<Tide> tides;
    Net net;                                                    // the seas beyond this chart: data/navy/oceans.tsv
    struct Gate { int16_t point; Point at; };                   // where they meet: a point of the net, and the same place on the chart
    std::vector<Gate> gates;
    // The powers beyond the chart: enroll.cpp.
    struct { std::vector<Ship> ships; std::vector<Squadron> squadrons; } afar;           // as they stood on the first day of the start; Navy::enlist() puts them behind all others
    std::array<int32_t, kNations> shoreAir{};                   // aircraft each has on the shore out there
    struct Admiralty { uint8_t nation = 0; int from = 0; int16_t daring = 100, oilers = 100, airmen = 100, night = 100, boats = 100, guards = 100; };       // data/navy/admirals.tsv, per cent of the usual
    std::vector<Admiralty> admiralties;
    const Admiralty& admiralty(uint8_t nation, int day) const;
    struct Lane { std::string id, name, cargo; uint8_t nation = 0; int ships = 0; std::vector<uint8_t> flags; Net::Way way; };       // data/navy/ocean_trade.tsv
    std::vector<Lane> sealanes;
    int gate(Point p) const;                                    // the one that lies there, within nine kilometres; -1
    const Tide* tide(Point p) const;                            // of the nearest coast that has one, within 600 km
    struct Craft { uint8_t nation; int day, men; bool calm; int towed; };       // data/navy/craft.tsv: nation 0: whoever has no row
    std::vector<Craft> craft;
    int landing(uint8_t nation, int day, bool* calm = nullptr, bool* towed = nullptr) const;        // men its landing craft hold in one go on that day; calm: they need a smooth sea; towed: it can bring a harbour along
    int64_t built(uint8_t nation, int day) const;               // tons on that day, thousandths
    int sea(Point p) const;                                     // the named stretch a place belongs to, or -1
};

// ---- Beyond the chart: src/navy/ocean.cpp, docs/oceans.md ---------------------------------------------------------------
struct Crossing {                                               // a squadron under way there: a way over the net and a clock. When it is there says Squadron::back
    int32_t squadron = -1, sailed = 0, made = 0;                // the hour it set out on this way; the miles of it that lay behind it then, for whoever turned in the middle of the sea
    std::vector<int16_t> by;
};
// Squadrons out there that sail together with one order: admirals.cpp. Charge as for a fleet: Battle goes for the enemy, in his harbour if there is a mark; Landing covers one; Raid lies on a way of trade; Blockade before a harbour; Convoys guards.
struct Force {
    enum Phase : uint8_t { Out, There, Back, kPhases } phase = Out;
    Charge what = Charge::None;
    uint8_t nation = 0;
    int32_t id = 0, since = 0, until = 0, stays = 0;            // hours: when this leg began and when it ends; how long it stays there
    int16_t base = -1, place = -1, mark = -1, lands = -1;       // ports: where it came from and goes back to, the harbour whose ships it goes for; points of the net: where it is to be, the landing it covers
    int32_t fought = -1, merchants = 0;                         // the hour of its last battle; steamers it has sunk
    Nations seen;                                               // who has met it
    std::vector<int16_t> by;                                    // its way
    std::vector<int32_t> squadrons;
};
struct LaneState { int16_t open = 1000; int32_t sunk = 0; int64_t tons = 0; };          // of Book::sealanes: thousandths that sail; ships lost on it so far
struct Ocean {                                                  // what of the seas beyond the chart is saved: part 34 of a war, only if there is anything
    std::vector<Crossing> crossings;
    std::vector<Force> forces;
    struct Deck { int32_t ship = -1; int16_t planes = 0; };
    std::vector<Deck> decks;                                    // carriers that have fewer aircraft than they could
    std::vector<LaneState> lanes;
    struct Quarrel { uint8_t a = 0, b = 0; int32_t hour = 0; };
    std::vector<Quarrel> wars;                                  // since when who is at war with whom out there
    std::array<int32_t, kNations> burnt{};                      // tons of oil since the campaign last took them out of the tanks
    struct Failed { uint8_t by = 0; int16_t point = -1; };
    std::vector<Failed> failed;                                 // landings whose cover was beaten, until the campaign has heard of it. Not saved: it hears of it within the hour
    int32_t ids = 0;
    bool open = false;                                          // the first look at who is at war has been taken
    explicit operator bool() const { return !crossings.empty() || !forces.empty() || ids > 0 || !decks.empty(); }
};

struct Pose { double x = 0, y = 0; float heading = 0, speed = 0; bool moored = false; };        // map metres; radians from east; metres a second

class Navy {
public:
    std::shared_ptr<const Book> book;
    std::shared_ptr<const map::Weather> sky;                    // of the war it belongs to: Campaign::weather() sets it. Without one the book's
    const map::Weather* weather() const { return sky ? sky.get() : book->weather.get(); }
    std::vector<Ship> ships;
    std::vector<Squadron> squadrons;
    std::vector<Battery> batteries;
    std::vector<Mines> mines;
    std::vector<Flight> flights;
    std::vector<Nations> shy;                                   // [nation]: Shore::shy, as last weighed
    std::vector<std::vector<Sight>> known;                      // [nation][squadron]; empty for those who keep none
    std::vector<Loss> losses;                                   // merchant ships too: ship -1, or -2 if a raider beyond the map took her
    std::vector<uint8_t> atFirst;                               // [Book::ports]: whose square it was in on the first morning
    std::vector<Traffic> traffic;                               // [Book::routes]
    std::vector<Voyage> voyages;
    struct Guest { int32_t squadron, port; };
    std::vector<Guest> guests;                                  // who has come on a visit in the hour that is over, until somebody has heard of it: not saved, for it is heard at once
    std::vector<Landed> landed;                                 // of the hour that is over, until somebody takes them
    // ---- Beyond the chart: ocean.cpp.
    Ocean ocean;
    // From harbour to harbour, one of the two at least a station: which way over the net, by which gate, and how far on the chart. For ships that may not use everything that is narrow, and those without guns keep out of a sea that
    // the enemy rules, if there is another way. shore null: in peace.
    struct Course { Net::Way way; Point gate{}; int chart = 0, made = 0; int left() const { return way.miles - made + chart; } int takes(int knots) const { return left() / std::max(1, knots) + way.hours; } explicit operator bool() const { return bool(way); } };
    Course course(int from, int to, const Shore* s = nullptr, uint8_t nation = 0, int draught = 0, bool unarmed = false) const;
    struct Abroad { map::ball::Dir at, ahead; int from = -1, to = -1, left = 0, arrives = -1; const std::vector<int16_t>* by = nullptr; const Force* force = nullptr; };       // from, to: points of the net; left: miles; arrives: the hour; by: its way, null while it lies in harbour or on its post; force: with which it sails
    bool abroad(int squadron, Abroad& out, double second = 0) const;           // where a squadron beyond the chart is
    std::string placeAbroad(map::ball::Dir at) const;           // "300 miles south-east of Colombo"
    template <class A> void visitOcean(A& a, int version);
    void enlist();                                              // the navies beyond the chart, if they are not there yet: enroll.cpp
    const Force* force(int squadron) const;
    map::ball::Dir whereabouts(const Force& f, double second, map::ball::Dir* ahead = nullptr) const;
    int planes(int ship) const;                                 // that she has on board and can fly
    double tonsNear(uint8_t nation, map::ball::Dir at, double metres) const;      // warships of his that can be there soon: all of them within so far, a third of the others
    bool soundCrossing(const Crossing& c) const;
    void clocks();                                              // for a war that was saved before there were ways over the oceans: those under way get one that fits
    int32_t voyage_ = 0;                                        // the last id
    std::vector<Gone> gone;                                     // of the last weeks
    int hour = 0;                                               // the one that is laid out
    // What laboratories and drill make of it, against history: 1 everywhere where nobody says anything (campaign/lab.cpp). Not in a file.
    struct Craft { float strikes = 1, finds = 1, guards = 1, hunts = 1; };        // a submarine's torpedoes; escorts that find and sink her; what a convoy's escorts keep off; the same of groups that hunt
    std::array<Craft, kNations> craft{};
    std::array<int32_t, kNations> launched{};                  // tons of troop transports a country has built beside history: the campaign says so (yards.cpp), it is not in a file
    int32_t shipping(uint8_t nation) const { return book->lift[nation] + launched[nation] + gathered[nation]; }
    std::array<uint8_t, kNations> hasty{};                      // whose dockyards mend damaged ships before they build new ones: half as fast again. The campaign says so, it is not in a file
    int32_t unread = 0;                                         // so many classes more than the book has may be named by a file, until they are read from it too
    // Ships that somebody builds beside history's, and what becomes of one in a yard: src/campaign/yards.cpp. Each counts for the hour laid out as well.
    int add(Ship s);                                            // her place in `ships`
    void promise(int ship, int due);                            // the hour in which she joins; -1: not known
    void drop(int ship, State end, const std::string& fate);    // taken, or broken up
    void recast(int ship, int type, Kind kind);
    void reread(std::shared_ptr<const Book> b);                 // the same book with other classes at its end
    // Of this hour, made by plan():
    std::vector<Salvo> salvoes;                                 // in order of time
    std::vector<Blow> blows;
    struct { std::vector<Salvo> salvoes; std::vector<Blow> blows; } before;      // those of the hour before, for what is still in the air when the clock strikes
    std::vector<Clash> clashes;
    std::vector<Fall> falls;
    std::vector<News> coming;                                   // told by settle(), when it has been seen
    std::vector<News> news;                                     // told, until somebody takes them
    std::vector<std::pair<int32_t, int16_t>> shot;              // aircraft lost over ships in this hour: Planes::group, how many

    explicit operator bool() const { return book != nullptr && !ships.empty(); }
    void begin(const Shore& s);                                 // once, before the first plan()
    void plan(const Shore& s);                                  // lays out s.hour
    void settle(const Shore& s);                                // it is over
    uint64_t hash() const;
    std::vector<uint8_t> save() const;
    bool load(const std::vector<uint8_t>& bytes);               // onto the same book

    // For whoever looks, at a second of the hour laid out.
    Pose lead(int squadron, double second) const;               // where the first of it is
    Pose at(int ship, double second) const { return astern(ship, second, 0); }
    Pose astern(int ship, double second, double metres) const;  // where it was so many metres ago, or will be for less than none: for wakes and smoke. In port it stands still
    bool there(int ship) const;                                 // on the map, afloat or on the bottom of a harbour
    std::vector<Point> ahead(int squadron) const;               // the way it still has to go
    // Merchant ships within so many metres of a place, at a second of the hour laid out.
    void merchants(Point at, double reach, double second, std::vector<Merchant>& out) const;
    // What comes through on a route of data/oob/sea_routes.tsv, thousandths of peace: ships that sail, less those sunk. Not less for ice, which whoever asks
    // knows by the month. -1: there is no such route.
    int flow(const std::string& route) const;
    // What becomes of the rest, thousandths of its ships: they lie in port, for a convoy or because it is too dangerous; an enemy's fleet does not let them pass, or the harbour is lost; they are sunk.
    struct Missing { int waits = 0, stopped = 0, sunk = 0; };
    Missing missing(const std::string& route) const;
    // The player's orders. It arrives after some hours: by radio at sea at once, in port when steam is up.
    struct Reply { bool ok = false; std::string no; int arrives = 0, hours = 0; std::vector<Point> way; };
    Reply consider(int squadron, const Task& t, const Shore& s) const;
    Reply order(int squadron, const Task& t, const Shore& s);
    void release(int squadron);
    // ---- Fleets: fleets.cpp. What an order would mean, in numbers; nothing is done.
    std::vector<Fleet> fleets;
    struct Estimate {
        bool ok = false;
        std::string no;                                         // why not
        int fit = 0, all = 0, squadrons = 0, other = 0;         // its ships that can do that, all of its ships; other: squadrons that are no use for it and stay with their staff
        int hours = 0, trips = 0;                               // until the first of them are there; hours they can stay before they need their harbour
        int ships = 0, any = 0;                                 // merchant ships a month that pass there: ours for those who guard them, else the enemy's; and those of all countries
        int boats = 0, fields = 0, magnetic = 0;                // enemy submarines reported there within five days; minefields of his that are known; those of them that nobody can sweep yet
        double ours = 0, theirs = 0;                            // strength of those that go; of his ships known to be at home in that basin or seen there
        std::vector<Point> way;                                 // from its base
    };
    Estimate consider(int fleet, const Standing& o, const Shore& s) const;
    bool suits(const Squadron& q, Charge c) const;
    bool reaches(const Squadron& q, const Waters& w, Point here) const;         // and comes back
    void assign(int fleet, const Standing& o, bool his);        // his: the player's; without it the order of a staff of the computer, which it may change every day
    void leave(int fleet);                                      // its staff leads it again
    void layUp(int ship, int due);                              // into the dockyard until that hour, out of her squadron
    void secede(const std::vector<uint8_t>& go, uint8_t to);    // those ships, by place in `ships`, serve another country from this hour on, in squadrons of their own
    int raise(uint8_t nation, const std::string& name, int base);               // a new, empty fleet
    void hand(int squadron, int fleet, bool home);              // to another fleet; home: and to its base
    int detach(const std::vector<int>& ships);                  // single ships in harbour become a squadron of their own; -1: they do not lie together
    bool commanded() const;                                     // somebody has a fleet in hand, or has made one: then fleets are part of what is saved
    void muster();                                              // who belongs to whom, by the table; those in `fleets` already stay
    template <class A> void visitFleets(A& a);
    bool soundFleets() const;
    struct Men { int aboard = 0, dead = 0; };
    Men men(int ship) const;                                    // of one that is lost: how many were on board, and how many went down with her. Follows from how she was lost
    int ending(int ship) const { for (auto& [i, a] : after_) if (i == ship) return a.endSecond; return ships[size_t(ship)].endSecond; }        // the second of its hour in which it is lost
    int crew(const Loss& l) const;                              // dead of a merchant ship
    bool unswept(const Mines& m) const { return m.magnetic && !sweepable(); }    // nobody has a way yet to clear these
    struct Advice { int fleet = -1; Standing order; int ships = 0, boats = 0, guards = 0, fields = 0; bool own = false; };          // own: the ships are those of our own harbours, in a sea that a friend guards
    std::vector<Advice> counsel(uint8_t nation, const Shore& s) const;          // what is worth doing, the most pressing first
    int trade(const Waters& w, uint8_t nation, bool his, const Shore& s, int* heavy = nullptr, int* any = nullptr, bool own = false) const;      // heavy: counted by what they carry, a tramp of 4,500 tons as one; merchant ships a month that pass there: of that country and its friends, or of its enemies
    // A fight that goes on in the hour laid out: from this second on that squadron goes on, or breaks off, whatever its captain thinks. The rest of the hour is laid out anew; what has been seen stays.
    // Holds for three hours.
    bool decide(int squadron, int second, bool away, const Shore& s);
    struct Verdict { int32_t squadron, hour, second; bool away; };
    std::vector<Verdict> verdicts;

    // Troops by sea. ships and tons it takes; sails, lands: hours from now, when the troops stand at the quay already; most: so many like it can go at one time.
    struct Passage_ { bool ok = false; std::string no; int ships = 0, tons = 0, sails = 0, lands = 0, most = 0, risk = 0, men = 0; int from = -1, to = -1; std::vector<Point> way; };
    // risk: thousandths of its ships, men: of its men, that his admirals expect to lose, by where the enemy's fleet is at home and his aircraft are based; not by what is at sea.
    Passage_ considerVoyage(const Lift& l, const Shore& s, const Passage_* like = nullptr) const;       // like: one asked just before; the same harbours, the same way and risk
    void risk(const Lift& l, Passage_& r, const Shore& s) const;
    double ruled(uint8_t nation, Point p, const Shore& s) const;
    std::pair<double, double> masters(uint8_t nation, Point p, const Shore& s) const;       // the same as two numbers: ours, at least 10, and his
    Passage_ orderVoyage(const Lift& l, const Shore& s);
    void aboard(int32_t cargo);                                 // the troops stand at the quay: loading begins
    enum class Halt : uint8_t { None, Ended, Turned, Late };   // there was no voyage; given up at once; the ships turn back, and `landed` tells of it; they are landing or on the way back already
    Halt stopVoyage(int32_t cargo);
    // For landings. Tons taken out of trade for one that is being prepared come on top of Book::lift; not saved, whoever prepares it says so every day.
    std::array<int32_t, kNations> gathered{};
    std::pair<double, double> rules(uint8_t nation, const std::vector<Point>& way, const Shore& s) const;        // masters() where it is worst for us on that way
    bool putBack(int32_t cargo, int32_t men, const Shore& s);   // from the beach: so many are on board again, and the ships make for a harbour of ours
    bool takeOff(const Lift& l, Point from, const Shore& s);    // so many men stand in ships off that place: home with them; false: there is no harbour, or no way
    Voyage* find(int32_t cargo) { for (auto& v : voyages) if (v.what.cargo == cargo) return &v; return nullptr; }
    int clearly(Point p) const { return sight(p, hour); }       // metres one sees there in this hour
    const Voyage* voyage(int32_t cargo) const { for (auto& v : voyages) if (v.what.cargo == cargo) return &v; return nullptr; }
    // What this nation may be told of a squadron: its own and its friends' as they are, a foreign one as last reported.
    bool sees(uint8_t nation, int squadron, const Shore& s, Sight& out) const;

    int knots(const Squadron& q, bool full) const;              // the slowest sets the speed
    int length(const Squadron& q) const;                        // of its line, metres
    bool does(uint8_t nation, Conduct c) const;                 // has its war come so far
    int fit(const Squadron& q) const;                           // ships that can fight
    int miles(const Squadron& q) const;                         // fuel of the shortest legged
    double worth(const Ship& s) const;
    float seen(double x, double y, double second) const;        // sight() for the eye, in metres, at a second of the hour laid out: without steps, and safe to ask at any time
    double strength(const Squadron& q) const;                   // in gunfire; a destroyer is about 10
    std::string place(Point p) const;                           // "off Hel"
    static int gap(Kind k) { return k == Kind::Battleship || k == Kind::Carrier ? 700 : k == Kind::Cruiser || k == Kind::CoastShip ? 500 : k == Kind::FastBoat ? 120 : 300; }

private:
    friend struct Tactics;
    float chance(int who, int purpose, int k = 0) const;        // 0..1, a function of its arguments, the seed and the hour
    float lot(int who, int purpose, int k = 0) const;           // the same at every hour: put the day into k where it should change with it
    float roll(uint32_t when, int who, int purpose, int k) const;
    uint64_t seed_ = 1;
    // navy.cpp
    void arrive(const Shore& s, int q);
    std::vector<int16_t> shutOut(const Shore* s, uint8_t nation) const;         // canals and straits of the net that its enemies hold
    Course onward(int squadron, int to, const Shore& s) const;  // the same for a squadron beyond the chart, wherever it is on its journey
    Course best(const std::vector<std::pair<Net::Way, int>>& starts, int to, const Shore* s, uint8_t nation, int draught, bool unarmed) const;
    void cross(int squadron, const Course& c);                  // it sets out, and its clock is set
    // admirals.cpp, ocean_fight.cpp
    void oceans(const Shore& s), admirals(const Shore& s), prowlers(const Shore& s), encounters(const Shore& s);
    void strikeAt(const Shore& s, Force& f), lurk(const Shore& s, Force& u, Force& o, map::ball::Dir at), turnHome(const Shore& s, Force& f);
    Force* send(const Shore& s, uint8_t nation, Charge what, const std::vector<int>& list, int place, int mark, int stays, int lands);
    int holds(const Shore& s, int port) const;                  // who has a harbour out there
    int shoreAir(const Shore& s, uint8_t nation, map::ball::Dir at) const, foesAir(const Shore& s, uint8_t nation, map::ball::Dir at) const;
    struct Bases { int day = -1; double sum = 0; std::vector<std::pair<int16_t, double>> list; };
    mutable std::array<Bases, kNations> bases_{};               // of shoreAir(), for a day
    bool able(const Squadron& q) const;                         // lies in harbour out there, ready for anything
    double reach(const Squadron& q) const;                      // sea miles, with the tankers its navy takes along
    void burn(uint8_t nation, const std::vector<int32_t>& list, double miles);
    int wave(const Shore& s, uint8_t by, int aircraft, int airmen, const std::vector<int>& targets, int patrol, bool harbour, bool asleep, int second, int k);
    int battle(const Shore& s, const std::vector<int>& a, const std::vector<int>& b, map::ball::Dir at, bool harbour, bool asleep, int shoreA, int shoreB, bool close);
    void torpedo(const Shore& s, uint8_t by, int ship, int hits, map::ball::Dir at);
    std::string elsewhere_;                                     // what place() says while a fight beyond the chart is worked out
    Point elsewhereAt_;
    Point gateTo(const Shore& s, const Squadron& q, int station) const;         // by which edge of the chart it goes there
    void sail(const Shore& s, int q);                           // gives it a way to where its task is, if it has none
    bool head(const Shore& s, int q, Point to, int port);       // a new path
    void lay(const Shore& s, int q);                            // its hour, from what is left of the path
    void pack(int q);                                           // drops what lies far behind it
    void moor(int ship, int port);                              // finds it a berth
    void bend(Squadron& q, Point to, uint8_t limit) const;      // goes on to a place, with room to turn
    double span(const Squadron& q) const;                       // metres of its path
    Point along(const Squadron& q, double way) const;
    Pose berth(int ship, int port) const;                       // where it lies there, or would
    int tail(const Squadron& q) const;                          // metres from the leader's end of the way until the last ship lies still
    bool within(const Squadron& q, Point p, int reach) const { return apart(along(q, q.gone), p) < reach; }
    bool friendly(const Shore& s, uint8_t nation, int port) const;
    // Who has a harbour. The squares of the war on land are coarse: the one of Danzig's counts as Polish while the Westerplatte holds. So what it
    // was when the war began is the power's that uses it, and only a change means that somebody has taken it.
    uint8_t holder(const Shore& s, const Port& p) const {
        const uint8_t o = s.owner(p.at);
        const size_t i = size_t(&p - book->ports.data());
        return !o || (i < atFirst.size() && atFirst[i] == o) ? p.power : o < kNations && book->power[o] ? book->power[o] : o;
    }
    void join(const Shore& s);                                  // ships that become ready, bases that are lost
    void give(int ship, State end, Cause c, uint8_t by, Point at, int second, const std::string& fate);
    void look(const Shore& s);                                  // who sees whom
    uint64_t shut(const Shore& s, uint8_t nation) const;        // passages that nation may not use
    std::vector<std::pair<Point, int>> shun(const Shore& s, uint8_t nation, int draught) const;
    int haven(const Shore& s, int q, bool neutral) const;       // the nearest port that takes it in
    int sight(Point p, int hour) const;                         // metres one can see from a destroyer's bridge, by squares of 150 km
    int clear(int x, int y, int hour) const;
    bool dark(Point p, double second) const;
    void tell(int second, Point at, uint8_t nation, uint8_t other, int weight, std::string text, int squadron = -1, int ship = -1, bool secret = false);
    // staff.cpp
    void staffs(const Shore& s);
    void think(const Shore& s, int q);
    void set(int q, const Task& t, Why w, int delay);
    // fleets.cpp
    bool serve(const Shore& s, int q, const Fleet& f, int hull, int engine, bool mined);        // what a squadron does for its fleet's order; false: it is no use for that, and goes by its staff
    const Fleet* charged(const Squadron& q) const { return q.fleet >= 0 && size_t(q.fleet) < fleets.size() && fleets[size_t(q.fleet)].order.what != Charge::None ? &fleets[size_t(q.fleet)] : nullptr; }
    struct Lane { Point at; int ships; };
    std::vector<Lane> lanes(const Waters& w, uint8_t nation, bool his, const Shore& s) const;
    Point post(const Waters& w, const std::vector<Lane>& on, int who, int every) const;         // a place there for that squadron, another one every so many hours
    double grip(const Route& r, uint8_t nation, const Shore& s, int* fleet) const;             // of a blockade ordered to a fleet: the share of a route's ships it stops
    void cruise(const Shore& s);                                // warships that look for merchants
    void tally();                                               // when an hour is booked: what it brought to each fleet
    std::shared_ptr<Navy> was_;                                 // as it was before this hour was laid out, if ours are at sea in a war: for decide()
    int wasFor_ = -1;
    bool anew_ = false;
    std::shared_ptr<Navy> light();
    template <class F> void both(F f) { f(*this); if (was_ && wasFor_ == hour) { was_ = std::make_shared<Navy>(*was_), f(*was_); } }        // an order given in the middle of an hour counts also for the hour laid out anew
    // fight.cpp
    void meetings(const Shore& s);
    void bombard(const Shore& s);
    // A magnetic mine takes no sweep that was known in 1939; the way was found in the fourth month after the first had been seen. Until then such a field is marked and gone round.
    bool sweepable() const { return magnetic_ >= 0 && hour - magnetic_ > 24 * 110; }
    int32_t magnetic_ = -1;                                     // the hour in which the first of them went off under a ship
    void minefields(const Shore& s);
    void raids(const Shore& s);
    void submarines(const Shore& s);                            // against merchant ships
    void prowl(const Shore& s);                                 // aircraft against merchant ships, and with mines by night
    Point hunting(const Shore& s, uint8_t nation, Point from) const;        // the nearest place on a way of the enemy's trade, within 250 km; {0, 0}: none
    Point fairway(int port, int who) const;     // a place on the ways that lead to a harbour, where mines pay; {0, 0} if there is none
    // trade.cpp
    void trade(const Shore& s);                                 // what sails today, and who is sunk in this hour
    void sink(const Merchant& m, uint8_t by, Cause c, int second, const std::string& who, int squadron = -1);
    bool prey(const Shore& s, uint8_t hunter, const Merchant& m) const;
    Merchant merchant(int route, int64_t number, bool back, double hours) const;
public:
    struct Sailing { std::string name; Pose at; int ships = 0, escorts = 0; int32_t code = 0; uint8_t nations[2] = {0, 0}; };
    std::vector<Sailing> convoys() const;                       // those at sea in this hour
    int32_t convoyNear(Point at, double reach, Nations friends, std::string* name = nullptr) const;        // the code of a convoy at sea there, for Task::squadron of an escort; 0: none
    std::string convoyed(const Squadron& q) const;             // "a convoy from Southend to Methil"; empty if it is with none
    Merchant steamer(const Voyage& v, int ship, double hours) const;
private:
    // A convoy: sails() is its hour of departure; station() where its middle column's head is, or a place beside that: metres ahead, metres to port.
    // The way it has made may be negative or longer than the route.
    struct Convoy { int route = -1; int64_t number = 0; bool back = false; };
    bool ours(const Shore& s, uint8_t nation, const Convoy& c) const;       // whether it has ships of this country or its friends
    double sails(const Convoy& c) const;
    double made(const Convoy& c, double hours) const { return (hours - sails(c)) * 3600 * pace(c); }
    double pace(const Convoy& c) const { return line(c).knots * 0.95 * 1852 / 3600; }        // metres a second
    const Route& line(const Convoy& c) const;                   // a route of trade, or the way of a voyage; an empty one if it is over
    int size(const Convoy& c) const;                            // ships in it
    // troops.cpp
    void voyaging(const Shore& s);
    bool still(Voyage& v, const Shore& s, Point here);           // asks every hour whether what was true at the order still is, and does the next best; false: the voyage is over
    bool reroute(Voyage& v, const Shore& s, Point here);         // from here to another harbour: near the goal, or else home; false: there is none
    void draw(Voyage& v) const;                                 // its line
    void hit(const Merchant& m, Cause c);
    Pose station(const Convoy& c, double way, double port) const;
    static int32_t code(const Convoy& c) { return int32_t(-(2 + (c.number * 2 + c.back) * 128 + c.route)); }     // as Task::squadron of an escort
    static Convoy convoy(int32_t code) { const int v = -code - 2; return {v % 128, v / 256, (v / 128) % 2 == 1}; }
    bool guarded(const Convoy& c, double hours) const;          // is it where escorts go along
    void escorts(const Shore& s);                               // finds some for the convoys that need them
    bool shepherd(const Shore& s, int q);                       // their hour, if they are to keep station on a convoy: false when it goes its own way there
    std::vector<std::vector<int32_t>> needs_;                   // [nation][sea]: the enemy's strength at home there, looked at twice a day
    struct Shared { std::vector<Point> theirs; std::vector<double> mine; int war = -1; };        // of a nation: harbours of its enemies that count; strength of its side by sea; the hour its war began
    std::vector<Shared> shared_;                                // [nation], worked out as staffs() begins; not saved
    mutable std::vector<std::pair<int32_t, int32_t>> clear_;    // sight() by area, for the hour clearHour_
    mutable int clearHour_ = -1;
    int here_ = kFar;                                           // country numbers of whoever has ships are below this: plan()
    std::array<Nations, kNations> friends_{};                   // as Shore has them; the same
    std::array<Nations, kNations> foes_{};                      // who is at war with whom in this hour; not saved, worked out when trade() begins
    mutable std::map<std::tuple<int, int, uint64_t>, double> far_;      // farther(): what was worked out already; it depends on the map alone
    double overland(const Shore& s, uint8_t nation, Point a, Point b) const;     // metres of the straight line over land of enemies and neutrals
    double farther(int port, Point p, uint64_t shut) const;     // metres by sea from a harbour to about there; the straight line may lie across a country
    std::unordered_map<uint64_t, std::pair<std::vector<Point>, std::vector<int>>> ways_;      // found before: a squadron on patrol goes the same ones for days
    std::vector<std::pair<int32_t, Ship>> after_;               // ships as they will be when the hour is over
    std::vector<std::pair<int32_t, Battery>> works_;            // and batteries
    Ship& will(int ship);
    Battery& stays(int battery);
    template <class A> void visit(A& a);
    bool sound() const;                                         // every index in range
};

// Files and folders of data/: load.cpp. day: the first of this war, by src/calendar.hpp; ships that come later join on theirs. Nations by the map's ids.
// The part of a saved war that is about fleets: only there if Navy::commanded(). The archive is the campaign's.
template <class A> void Navy::visitFleets(A& a) {
    auto all = [&](auto&... v) { (a.number(v), ...); };
    a.list(fleets, [&](Fleet& f) {
        a.text(f.name), a.text(f.admiral), all(f.nation, f.base, f.held, f.own, f.since, f.theatre, f.order.what, f.order.risk, f.order.where.reach), a.text(f.order.where.name);
        a.list(f.order.where.line, [&](Point& p) { all(p.x, p.y); });
        auto& n = f.count;
        all(n.merchants, n.tons, n.warships, n.lost, n.dead, n.convoys, n.missed, n.mines, n.swept, n.stopped);
    });
    for (auto& q : squadrons) {                                 // one without a ship left is with nobody: read again without this part it would be too, muster()
        int16_t f = q.ships.empty() ? int16_t(-1) : q.fleet;
        a.number(f);
        if constexpr (A::reading) q.fleet = f;
    }
    a.list(verdicts, [&](Verdict& v) { all(v.squadron, v.hour, v.second, v.away); });
}

// The part of a saved war that is about the seas beyond the chart. Points of the net by name: the table may have more rows one day.
template <class A> void Navy::visitOcean(A& a, int version) {      // 1: crossings alone
    auto all = [&](auto&... v) { (a.number(v), ...); };
    auto point = [&](int16_t& p) { std::string at = p >= 0 ? book->net.points[size_t(p)].name : ""; a.text(at); if constexpr (A::reading) p = int16_t(at.empty() ? -1 : book->net.find(at)); };
    a.list(ocean.crossings, [&](Crossing& c) { all(c.squadron, c.sailed, c.made), a.list(c.by, point); });
    if (version < 2) return;
    a.list(ocean.forces, [&](Force& f) {
        all(f.phase, f.what, f.nation, f.id, f.since, f.until, f.stays, f.base, f.mark, f.fought, f.merchants, f.seen), point(f.place), point(f.lands), a.list(f.by, point), a.list(f.squadrons, [&](int32_t& k) { a.number(k); });
    });
    a.list(ocean.decks, [&](Ocean::Deck& d) { all(d.ship, d.planes); });
    a.list(ocean.lanes, [&](LaneState& l) { all(l.open, l.sunk, l.tons); });
    a.list(ocean.wars, [&](Ocean::Quarrel& q) { all(q.a, q.b, q.hour); });
    all(ocean.ids, ocean.open);
    std::vector<std::pair<uint8_t, int32_t>> burnt;
    if constexpr (!A::reading) for (size_t n = 0; n < ocean.burnt.size(); ++n) if (ocean.burnt[n]) burnt.push_back({uint8_t(n), ocean.burnt[n]});
    a.list(burnt, [&](std::pair<uint8_t, int32_t>& b) { all(b.first, b.second); if constexpr (A::reading) if (b.first < kNations) ocean.burnt[b.first] = b.second; });
}

struct Files { std::string navy, oob, units; };
bool read(const Files& f, map::World& world, int day, Navy& out, std::string& error, std::vector<std::string>& notes);
// Afterwards, when the countries beyond the chart have their numbers: their navies, their harbours, how each fights out there. enroll.cpp
void enroll(const Files& f, int day, const std::function<uint8_t(const std::string&)>& nation, Navy& out, std::vector<std::string>& notes);
Files findFiles();
}  // namespace navy
