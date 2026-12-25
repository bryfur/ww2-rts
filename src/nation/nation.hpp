// Germany's war economy, from the day its files describe (Data::begins). One step is one day; decisions take effect the next morning.
// No graphics, files or clocks here: Economy::day() is a function of its state, the policy and what the fronts ask
// for. Stored state is integers. What the numbers mean and where they come from: docs/economy.md, data/nation/*.tsv.
//
// Units: materials and ammunition in kilograms, equipment in thousandths of a piece, money in thousands of 1941
// Reichsmark, men in heads, shares in thousandths.
//
// The campaign calls day() once a day with what the fronts need and lost, and gets back what reaches them, which new
// divisions are ready, and how far the railway troops got. load.cpp fills Data from the files.
#pragma once
#include "calendar.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace nation {

// ---- Calendar -------------------------------------------------------------------------------------------------
using calendar::Date, calendar::dayOf, calendar::dateOf, calendar::monthOf, calendar::dateOfMonth, calendar::daysIn;      // day 0 is 1 January 1936, month 0 that January
bool readDate(std::string_view text, int& day); // YYYY-MM-DD or YYYY-MM; nothing else

// ---- Lists ----------------------------------------------------------------------------------------------------
enum Mat : uint8_t { Coal, Ore, Steel, Copper, Aluminium, Rubber, Explosive, Avgas, Petrol, Diesel, FuelOil, Grain, kMats };     // ore: iron content
constexpr int kFuels = 4;                       // Avgas to FuelOil
// Plants that make materials, then shops: the factory floor of the metal industries.
enum Plant : uint8_t { Mines, OreMines, Steelworks, Synthetic, Refinery, Buna, Smelters, Powder, kPlants };
enum Shop : uint8_t { AmmoShop, GunShop, TankShop, TruckShop, PlaneShop, Shipyard, RailShop, CivilShop, kShops };
enum Use : uint8_t { ForAmmo, ForGuns, ForTanks, ForTrucks, ForPlanes, ForShips, ForRail, ForCivil, ForBuilding, ForExport, kUses };      // steel; the first eight are the shops
enum Shell : uint8_t { Small, LightGun, HeavyGun, Armour, Flak, Bombs, kShells };           // small arms and mortars; field guns; 15 cm and up; tank and anti-tank
enum Pool : uint8_t { Farm, Base, Arms, Build, Transport, Civil, kPools };      // Base: mines, steel, chemicals, power. Arms: metal industries
enum Service : uint8_t { Army, Air, Navy, kServices };
enum Front : uint8_t { East, West, North, South, Home, kFronts };               // South: Balkans, Mediterranean, Africa
enum Claim : uint8_t { ClaimArmy, ClaimAir, ClaimNavy, ClaimCivil, kClaims };   // who gets fuel
enum Load : uint8_t { LoadArmy, LoadCoal, LoadIndustry, LoadFood, kLoads };     // what the railway carries
enum Programme : uint8_t { UrgentShells, UrgentTanks, UrgentPlanes, UrgentBoats, UrgentRail, kProgrammes };
enum Mission : uint8_t { Superiority, Support, Interdiction, Strategic, kMissions };
enum Kind : uint8_t { Rifle, MachineGun, Mortar, InfantryGun, AntiTank, FieldGun, HeavyHowitzer, SiegeGun, FlakLight, FlakHeavy,
    LightTank, MediumTank, SupportTank, HeavyTank, AssaultGun, TankHunter, Carrier, Tractor, Truck,
    Fighter, Heavyfighter, Bomber, DiveBomber, TransportPlane, OtherPlane, Submarine, Warship, Locomotive, Wagon, CivilGoods, kKinds };
extern const char* const kMatName[kMats];
extern const char* const kPlantName[kPlants];
extern const char* const kShopName[kShops];
extern const char* const kUseName[kUses];
extern const char* const kShellName[kShells];
extern const char* const kPoolName[kPools];
extern const char* const kFrontName[kFronts];
extern const char* const kKindName[kKinds];
extern const char* const kLoadName[kLoads];
extern const char* const kMissionName[kMissions];
enum Abroad : uint8_t { FromFood, FromFibres, FromOre, FromOil, FromMetals, FromRubber, FromRest, FromArms, kAbroad };        // what is bought abroad: by Germany in peace, by others in war too
enum Reserve : uint8_t { Served, Half, Old, kReserves };                                       // who can be called back: classes gone home, men of short courses, soldiers of the war of 1914
enum Purse : uint8_t { Free, Clearing, kPurses };                                           // currency that buys anywhere; goods against goods, land by land
extern const char* const kAbroadName[kAbroad];

// ---- What never changes: data/nation/*.tsv --------------------------------------------------------------------
struct Curve {                                  // a value for each month, straight lines between the given ones
    std::vector<std::pair<int, int64_t>> at;    // month of the calendar, value
    int64_t operator()(int month) const;
};
constexpr int kDesigns = 64, kRoutes = 40;
struct Design {                                 // a model that can be put in production
    std::string id, name;
    Kind kind = Rifle;
    Shop shop = CivilShop;
    int from = 0;                               // day it is ready for production
    int64_t price = 0;                          // thousandths of a thousand RM: Reichsmark
    int64_t steel = 0, aluminium = 0, rubber = 0;       // kilograms, waste included
    int build = 0;                              // months from laying down to delivery
    bool abroad = false;                        // bought, not made here
    int learn = 0;                              // pieces after which the extra work of a new model has halved; 0: none
    int64_t stock = 0, fielded = 0;             // pieces at the start, in depots and with the troops
    bool own = false;                           // drawn up by whoever leads the country (campaign::Arm): behind all others, for this war alone, and none can be built before the laboratories say so
};
struct Region { std::string id, name; int share[kPlants + 1] = {}; int held = 0; int work = 0; std::string taken; int ownOre = 0; int moves = 0; };      // taken: from whom, empty for Germany's own; ownOre: thousandths of its steel made from ore that no book has
// share: thousandths of the Reich's plants of 1939, the last its metal industries; held and working at the start: thousandths of the region; moves: thousandths of its metal industries that are taken down and
// sent on when it is lost, and make weapons again elsewhere after `move_months`: nobody's but that country's which has made ready for it
struct Route {                                  // one good from one country, by one way
    std::string id, name;
    Mat mat = Ore;
    int design = -1;                            // weapons made abroad: then `month` is in pieces, `price` each, and no Mat
    int from = -(1 << 20), until = 1 << 20;
    int64_t month[12] = {};                     // kilograms a month, January first. Below nothing: it is sold, or given (price 0), out of the stores, as far as these hold two months of it
    Curve scale;                                // thousandths of that, by month
    int64_t price = 0;                          // Reichsmark a tonne abroad; only a start in peace needs it
    int free = 0;                               // thousandths of it that must be paid in free currency
    int pay = 0;                                // thousandths that fail when exports of steel and coal fall short
    bool open = true;
    std::string sea;                            // its ships' route in data/oob/sea_routes.tsv
    bool dial = false, late = false;            // how much of it is wanted he can say: Policy::route, by the name route.ID. late (2 in the table): its dial stands behind those that saved wars know by their place
    bool blockade = false;                      // nothing but the blockade shuts it
    std::vector<std::string> who;               // of a book made by the rule (lands.hpp): from whom it comes or to whom it goes, by the names of the map, the greatest first
    bool ship = false;                          // and that it goes by sea, by no route of its own
};
struct Type {                                   // establishment of a division
    std::string id, name;
    int men = 0, horses = 0, weeks = 0;         // weeks of training before it is fit to fight
    bool division = true;                       // false for bodies that are not counted as divisions
    bool air = false;                           // manned by the air force
    int need[kKinds] = {};
    int wave = 0;                               // in peace it is only weapons in a store and a list of names; 1: the younger reserve fills it, 2: the older
    int becomes = -1;                           // what it can be turned into, with its men and weapons
    std::vector<int> turns;                     // what a player can have it turned into (build.cpp)
    enum Offer : uint8_t { No, Armoured, Infantry } offer = No;                 // that he can raise it, and among which sort it is offered
    int since = -(1 << 20);                     // both from this day on
};
// What a division of a kind consists of, from a day on. The real ones are taken apart to the last company in data/oob/structure.tsv, so
// that what the works must deliver is what stands in the field; the others are ours, in types.tsv.
struct Pattern {
    int type = 0, from = -(1 << 20);            // the day from which new divisions are built after it
    std::string name;                           // of data/oob/division_types.tsv; empty: ours
    std::string title;                          // of one that a player has drawn up (campaign::Design): what he calls it. `from` is never then, so nothing is built after it but by his word
    int men = 0, horses = 0, need[kKinds] = {};
    std::vector<std::pair<std::string, int>> companies;         // what fights in it, by kind of company
};
struct Fact { int month; std::string text, source, confidence; double lon = 0, lat = 0; bool placed = false; std::string by{}; bool own = true; };    // the record: what was done; by: whose forces did it, where that was not the country of these books alone; own: it had its part in it. The rules never read it
struct Pipeline { int plant; int month; int64_t amount; };                    // capacity already being built when the war starts
struct Cohort { int born; int64_t men; };       // men of military age and fitness born in that year, not yet called up
// Food taken from others, by whose it was: grain's worth a month, by harvest year (August to July) from 1939 on. No decision touches it.
constexpr int kLands = 4, kHarvest = 1939, kHarvests = 6;       // the first harvest year that has a column, and how many there are
constexpr int kBase = monthOf(dayOf(1939, 9, 1));               // the month that prices and the steel in a shell are given for; the record tells of a war from then on
struct Land { std::string name; int region = -1; int64_t month[kHarvests] = {}; int workers = 0, since = 0; };       // region: taken as far as this one is held
// workers: thousandths of the foreign workers and prisoners who came from there, in history from the month `since` on. Where Germany never came nobody was taken;
// that is all the course of the war changes, and nothing raises their number above history's.
// The plan by which the army grows, division by division (data/oob/raising.tsv, with steps.tsv beside a start). A division is begun when its causes
// are there, and as long after the last of them as the plan had it: nothing comes because its date has come. history: the day of each cause then.
struct Cause { std::string word; int history = 0; };            // "held:austria", as in data/states; "augustprogramme" is Policy::programme, "level:DE-3" mobilisation
struct Planned {
    std::string id, name, garrison, step;
    double lon = 0, lat = 0;
    int type = 0;
    bool there = false;                                         // it stands on the first day
    bool turns = false;                                         // it is there already and becomes this type
    std::vector<int> causes;
    int after = 0;                                              // days
    int called = 0;                                             // days from general mobilisation until it stands, for one that is only a list of names in peace
    int history = 0;                                            // the day on which it stood then: a measure, no rule reads it
    std::vector<int> parents;                                   // rows of the plan that give it its cadre
    std::vector<std::string> made;                              // ids of brigades and regiments that become it and are no more
};
// How a country's books are written: names.tsv of its folder. Without one they are Germany's.
struct Names {
    std::string land = "Germany", people = "Germans", books = "the Reich", money = "Reichsmark", bank = "The Reichsbank", boats = "U-boats", builders = "German builders";
    // Who puts the questions of the quiet months (winter.cpp): rows office.* of names.tsv.
    std::string army = "War Office", arms = "Ministry of Supply", air = "Air Ministry", hands = "Ministry of Labour", fuel = "Petroleum Department", rail = "The railways";
    std::string forced, holder, labour;         // who is made to work by force in these books, by whom, and at what: the row `foreign` of curves.tsv, for the report. Empty: nobody
    std::string weak;                           // what the reader of the report has to know about its figures, as long as it is so
    double rate = 1;                            // of its money for a Reichsmark, in which the engine reckons
    bool german = true;                         // what only Germany's report has to say
};
// What the state's plan asked for in a year: targets.tsv, only for a country with such a plan. The report sets it beside what was made; no rule reads it.
struct Target { int year = 0; std::string series, words, unit, source; double value = 0; double scale = 1; };
struct Data {
    Names names;
    std::vector<Target> targets;
    std::string folder;                         // where its files lie
    std::string record;                         // of books made by the rule: the country's folder with its record and its sources; empty: they lie beside `folder`
    int64_t hoard[kMats] = {};                  // months of use it lays by before it orders less: 6, or the rows hoard_* of start.tsv
    bool buys = false;                          // it goes on buying abroad when there is war: whoever rules the sea, and whoever stays out
    std::shared_ptr<const Data> war;            // of a start in peace: the same with the figures that hold once war has come
    int begins = 0;                             // the day the files describe
    bool peace = false;                         // they have what peace.cpp needs
    std::vector<Land> lands;
    std::vector<Design> designs;
    std::vector<Region> regions;
    std::vector<Route> routes;
    std::vector<Type> types;
    std::vector<Pattern> patterns;              // every type has one at least
    int pattern(int type, int day) const;       // the newest of that day
    int coming(int type, int day) const { return pattern(type, day + 30); }          // for a division begun today: its weapons come in the months after
    std::vector<Cause> causes;
    std::vector<Planned> plan;
    std::vector<Fact> facts;
    std::vector<std::string> robbed;            // whose goods are seized: Economy::seize() names one by its place here
    std::vector<Pipeline> pipeline;
    std::vector<Cohort> cohorts;
    Curve market;                               // before a war: what the home market orders of the steelworks, thousandths of what they could make; none: all
    Curve power;                                // thousandths of the coal for power and industry on the first day; none: always the same
    Curve money;                                // history's Policy::money, which exports and invisibles were earned with
    Curve exports, invisibles, invisiblesFree, income;      // before the war, thousands of Reichsmark a month: what exports earn, what debts and services take (in clearing, in free currency), what the state has for its forces
    Curve productivity, copperShell, copperArms, steelShell, foreign, harvest, railWeather, camps, labour;    // camps: prisoners held, for the report alone; labour: young men in the labour service
    int64_t stock[kMats] = {}, shells[kShells] = {}, capacity[kPlants] = {}, floor[kShops] = {};
    int64_t norm[kPlants] = {};                 // the plants of 1939, by which hands and fertiliser are measured; the same as capacity unless a start says otherwise
    int64_t men[kPools] = {}, women[kPools] = {}, foreignShare[kPools] = {};
    int64_t service[kServices] = {};            // under arms at the start
    std::vector<std::pair<int, int>> army;      // pattern, number of divisions at the start
    std::vector<std::pair<std::string, int64_t>> tune;                          // the rest of start.tsv, by name
    int64_t get(std::string_view name) const;
    int64_t get(std::string_view name, int64_t otherwise) const { for (auto& t : tune) if (t.first == name) return t.second; return otherwise; }     // of a row that not every country has
      // of tune; 0 and an entry in `missing` when absent
    mutable std::vector<std::string> missing;
    int design(std::string_view id) const;      // -1 if there is none
    int type(std::string_view id) const;
    int region(std::string_view id) const;
    int route(std::string_view id) const;
};

// ---- What the player decides ----------------------------------------------------------------------------------
struct Policy {
    int steel[kUses] = {};                      // shares of the steel made
    int floor[kShops] = {};                     // shares of the metal industries' floor to work towards; moving takes months
    int mix[kDesigns] = {};                     // weights of the models inside their shop
    int invest[kPlants + 1] = {};               // shares of the steel for building; the last is new factory floor
    int shells[kShells] = {};                   // shares of ammunition output, by weight
    int avgas = 350;                            // of synthetic oil made as aviation spirit
    int petrol = 450;                           // of what is left, the part made as petrol; the other is diesel
    int fuel[kFuels][kClaims] = {};             // shares of each day's issue
    int release = 30;                           // days a fuel stock must last: lower issues it faster
    int front[kFronts] = {};                    // shares of what the army gets when there is not enough
    int64_t callup[kServices] = {};             // men a month
    int oldest = 1900;                          // birth years called up, oldest and youngest
    int youngest = 1920;
    int protect = 700;                          // of skilled men in arms works, mines and railways, exempt from call-up
    int64_t comb = 0;                           // workers a month moved from civilian trades to arms works
    int rail[kLoads] = {};                      // weights when the railway cannot carry everything
    int railTroops = 0;                         // of construction labour, to the railways in the east
    int air[kFronts][kMissions] = {};           // shares of the sorties
    bool programme = false;                     // the army of attack is decided on: what the plan has beyond what was law before 1936
    int most = 99;                              // divisions of the plan that may be begun in a year; the rest wait for the next
    int ahead = 0;                              // months by which the plan is brought forward
    int64_t raise[16] = {};                     // divisions to begin this month, by type; back to 0 when done
    int64_t disband[16] = {};
    int64_t convert[16] = {};                   // divisions of this type to turn into Type::becomes
    int urgent = 0;                             // programmes that go before all others: bits by Programme
    int abroad[kAbroad] = {34, 25, 14, 6, 13, 3, 5, 0};         // before the war: shares of what is to be spent abroad, the same in both purses
    int dollars = 90;                           // thousandths of the exports that are sold for free currency, whatever they fetch
    int term = 12;                              // months a recruit serves, before the war
    int64_t courses = 0;                        // men a month who never served and are taught for ten weeks
    int cadets = 1600;                          // a year, to be officers two years later
    int week = 48;                              // hours a worker is at the works
    int money = 1000;                           // what the country's money is worth in gold, thousandths of the first day's
    std::array<int, kRoutes> route = [] { std::array<int, kRoutes> a; a.fill(1000); return a; }();      // thousandths of what a route would bring, or take away; only for routes with Route::dial
    int spares = 100;                           // thousandths of the aircraft works that make engines and parts for machines that fly already
    int olds = 0;                               // thousandths of what the field army lacks that is kept back from new divisions
    bool cadre = false;                         // a new division gets a tenth of its men from old ones: it learns faster, they lose their best
    bool half = false;                          // send divisions to the front before training is finished
    int first[kUses] = {};                      // thousandths more for his programmes (Work), by the use of their steel: Economy::arrange() says it every morning, list() does not know it
};
bool set(Policy& p, const Data& d, std::string_view key, int64_t value);        // by name, as in choices_history.tsv; brought into bounds
std::vector<std::pair<std::string, int64_t>> list(const Policy& p, const Data& d);      // every key set() knows and its value

// ---- Between the economy and the campaign ---------------------------------------------------------------------
struct Demand {                                 // for one day
    struct {
        int64_t shells[kShells] = {};           // kilograms to be replaced
        int64_t fuel[3] = {};                   // aviation spirit, petrol, diesel, kilograms
        int64_t men = 0;                        // replacements wanted
        int64_t want[kKinds] = {};              // pieces wanted, in thousandths
        int64_t dead = 0, hurt = 0;             // killed, missing and captured; wounded
        int64_t lost[kDesigns] = {};            // pieces destroyed, in thousandths
        int64_t broken[kDesigns] = {};          // pieces sent home for repair
        int32_t trains = 0;                     // wagon loads for moving troops
    } front[kFronts];
};
struct Supply {                                 // what reached the fronts today
    struct {
        int64_t shells[kShells] = {}, fuel[3] = {}, men = 0;
        int64_t pieces[kDesigns] = {};
        int32_t sorties[kMissions] = {};        // that aircraft, crews and fuel allow
    } front[kFronts];
    struct Arrival { int formation; int type; int quality; };   // quality: training and equipment together, thousandths
    std::vector<Arrival> ready;                 // divisions that finished forming or refitting
    int64_t cadre = 0;                          // men taken out of the divisions in the field for new ones
    struct Given { int formation; int32_t men; };
    std::vector<Given> given;                   // of these, what single divisions gave as parents
    int32_t railMetres = 0;                     // track in the east relaid to the German gauge or repaired
};

// ---- State ----------------------------------------------------------------------------------------------------
enum Limit : uint8_t { ByFloor, BySteel, ByCopper, ByAluminium, ByRubber, ByPowder, ByCoal, ByLabour, ByOre, ByRail, ByOrders, kLimits };
extern const char* const kLimitName[kLimits];
struct Month {                                  // the books of one month, the source of the report and the interface
    int month = 0, days = 0;
    int64_t made[kMats] = {}, imported[kMats] = {}, used[kMats] = {}, stock[kMats] = {};    // stock at the end
    int64_t steelTo[kUses] = {}, steelCould[kShops] = {};      // could: what the hands and the floor would have worked, had there been steel
    int64_t shells[kShells] = {}, fired[kShells] = {}, shellStock[kShells] = {};
    int64_t begun[kDesigns] = {};               // ships laid down
    int64_t built[kDesigns] = {}, lost[kDesigns] = {}, held[kDesigns] = {};     // held: depots and troops at the end
    int64_t shipped[kDesigns] = {};             // weapons bought abroad that have come
    int64_t fuel[kFuels][kClaims] = {}, fuelAsked[kFuels][kClaims] = {};
    int64_t shellsAsked[kShells] = {}, menAsked = 0;
    int64_t lacking = 0;                        // men the field army is short of its establishment
    int64_t floor[kShops] = {}, capacity[kPlants] = {};
    int64_t men[kPools] = {}, women[kPools] = {}, foreign[kPools] = {};
    int64_t service[kServices] = {}, called = 0, dead = 0, hurt = 0, replaced = 0;
    int32_t limit[kShops][kLimits] = {}, limitPlant[kPlants][kLimits] = {};     // days each limit was the tightest
    int32_t railWant = 0, railDone = 0, ration = 0, comfort = 0;                // thousands of wagon loads; thousandths of normal
    int32_t divisions = 0, forming = 0, waiting = 0;            // waiting: trained, but without the weapons to go
    // The field army, in thousandths: men against establishment, weapons and vehicles against establishment by value,
    // shells and fuel against what the fronts asked for, days of training; and all of it as so many full divisions.
    int32_t manned = 0, armed = 0, supplied = 0, drilled = 0, power = 0;
    int32_t planes = 0;                         // fighters and bombers with the squadrons, by the fuel they get
    int32_t machines = 0, stores = 0;           // what industry and the forces need from the civilian shops, thousandths met
    int32_t spare = 0;                          // no gaps between fields: a saved month is the same bytes every time
    int64_t hands[2] = {};                      // workers the metal industries need; mines, steel and chemicals
    int64_t weak = 0;                           // called up too young or too old for the front
    int64_t seized[kMats] = {}, wagons = 0, locomotives = 0;    // taken from others this month; railway stock in pieces
    int64_t arms[kKinds] = {}, gold = 0;        // the same: weapons in pieces; gold and foreign currency, thousands of Reichsmark
    int64_t robbed = 0;                         // from whom: bits by Data::robbed
    int64_t money = 1000;                       // Policy::money of that month: what turns Reichsmark into the money of the day
    int64_t week = 48;                          // hours
    int64_t lootedWagons = 0, lootedLocomotives = 0;            // since the war began
    int64_t occupied[kPlants] = {};             // thousandths of the capacity that stands in works taken from others
    int64_t food[kLands] = {}, mouths = 0;     // taken from others this month, by Data::lands; what Germany, its forces and its workers would eat
    int64_t earned = 0, spent[kAbroad] = {}, wanted[kAbroad] = {}, exchange = 0;            // before the war: trade, thousands of Reichsmark; exchange: gold and free currency
    int64_t freeEarned = 0, freeSpent[kAbroad] = {}, freeWanted[kAbroad] = {}, clearing = 0;            // of that in free currency; what is owed to us in clearing
    int64_t fit = 0;                            // of a thousand combat aircraft, those that can fly
    int64_t officers = 0, led = 0, courses = 0, labour = 0, reserves[kReserves] = {};       // officers with the army and thousandths of those it needs; men in short courses and in the labour service
    int64_t quota[kUses] = {}, arrears[kUses] = {};         // steel promised for a month, and what is still owed of it
    int64_t rationed = 0, ordered = 0;          // steel goes by the plan alone; what was on order while it did not
    int64_t idle = 0, reserve = 0, outlay = 0, debt = 0, prices = 0;        // men without work; trained men at home; what the forces cost and what is owed for them, thousands of RM
    int64_t seizedWorks = 0;                    // those regions at work, by bits
    Limit tightest(Shop s) const;
    Limit tightestPlant(Plant p) const;
};
static_assert(std::has_unique_object_representations_v<Month>);
struct Formation {
    int16_t type = 0, number = 0, pattern = 0;  // what it is built after, or being rebuilt after
    enum Stage : uint8_t { Forming, Field, Refit, Gone } stage = Forming;
    int32_t since = 0;                          // day the stage began
    int32_t trained = 0;                        // days; goes on slowly in the field
    int32_t men = 0;
    int64_t have[kKinds] = {};                  // pieces while it is at home, in thousandths
    int32_t quality = 0;
    int32_t plan = -1;                          // the division of Data::plan that it is
};

// A programme of the player's: something he has begun and wants to see finished (build.hpp). They stand in the order in which they are served. Nobody else
// has any, and an economy without them is what it was before there were any.
constexpr int kPlaces = 5;                      // so many at a time: ours. More would only mean that none goes before the others
struct Work {
    enum Kind : int32_t { Raise, Turn, Pieces, Store, Floor, kWorks };       // a new division; one that becomes another kind; weapons of a model; shells laid by; more floor for a shop
    int32_t id = 0, kind = Raise;
    int32_t what = 0;                           // the type of division; of the last two nothing and the shop; else the model
    int32_t place = -1, number = 0;             // of a division: the square of its town, and its number in the army. The campaign's
    int32_t formation = -1;
    int32_t begun = 0, done = -1;               // days
    int32_t promised = -1, part = 0;            // the day the staff reckoned with when he began it, kStruck: he has struck it off, and what has its steel is built all the same; thousandths of what is moved for all of them together: arrange()
    int64_t amount = 0, made = 0;               // thousandths of a piece; kilograms; thousands of RM of work a month. made: of that. Of a division: 1 + the pattern it is built after, if that is one he has drawn up; 0: the newest of its kind
    int64_t from = 0;                           // what lay in store when it began
    static constexpr int32_t kStruck = -2;
};

// What came of an answer: one line of the books, as it was reckoned with it and without it when he signed, and as it is on that day.
struct Echo { int32_t code = 0, answer = 0, line = 0, day = 0, signedOn = 0, spare = 0; int64_t with = 0, without = 0, came = -1; };      // code: the question's; line: of kEchoed; values in thousandths; came: -1 before the day

class Economy {
public:
    std::shared_ptr<const Data> data;
    Policy policy;

    const std::vector<Work>& works() const { return works_; }    // those that are finished too
    const std::vector<Echo>& echoes() const { return echoes_; }
    void expect(Echo k) { k.signedOn = day_, echoes_.push_back(k); }
    int running() const { int n = 0; for (auto& w : works_) n += w.done < 0; return n; }
    int start(Work w);                          // at the end of the row; its id, -1: no room, or it cannot be
    void stop(int id);                          // a division hands back its men and weapons; what was made is there
    void promise(int id, int day) { for (auto& w : works_) if (w.id == id) w.promised = day; }
    void rank(int id, int by);                  // so many places up (negative) or down among those that run
    const Work* workOf(int formation) const { const Work* k = nullptr; for (auto& w : works_) if (w.formation == formation && (!k || w.id > k->id)) k = &w; return k; }          // the last one: a division he raised may have been turned since

    void begin(std::shared_ptr<const Data> d);
    void exchange(int fresh, int64_t most);     // the troops hand in as many of the oldest models of that kind as there are new ones in the depots, no more than so many a day, thousandths: else a new model would wait there until somebody loses an old one
    bool armed(const std::vector<int32_t>& mix);                // after a file is read: what its own models weigh in their shops, in their order; false: its programmes name a model that is not there
    Supply day(const Demand& demand);
    int today() const { return day_; }

    // What the war does to the economy. The campaign calls these; the stand-alone run takes them from events_history.tsv.
    void route(int id, bool open) { route_[size_t(id)] = open; }
    // How much of what is to come by this route the ships bring, thousandths, as the navies have it: once they have spoken, a blockade is theirs and no event's.
    void flow(int id, int thousandths) { flow_[size_t(id)] = std::clamp(thousandths, 0, 1000); }
    bool sailed(int id) const { return flow_[size_t(id)] >= 0; }
    void hold(int region, int thousandths) { held_[size_t(region)] = thousandths; }
    int held(int region) const { return held_[size_t(region)]; }
    void bomb(Plant p, int thousandths);        // of its plants out of action; they are repaired over the next months
    void bomb(Shop s, int thousandths);
    void seize(Mat m, int64_t kilograms, int from = -1);        // from: whose, in Data::robbed
    void seize(int design, int64_t pieces, int from = -1);
    // A division comes home to be rebuilt; its men and weapons come with it. One that is destroyed is only struck off the
    // list: its dead and lost weapons must be in Demand. To break one up at home and keep its men, use Policy::disband.
    void refit(int formation, int men, int guns = -1, int tanks = -1);     // thousandths it still has; guns: and all other weapons
    void recast(int formation) { const Pattern& p = data->patterns[size_t(formations_[size_t(formation)].pattern)]; refit(formation, int(int64_t(full(p)) * 1000 / std::max(1, p.men)), 1000, 1000); }        // a whole one is taken in hand at home, to become another kind: with the men it has in peace
    int daysLeft(int formation) const;          // of drill before it can be ready, if men and weapons come in time; 0: it is in the field
    void lose(int formation) { formations_[size_t(formation)].stage = Formation::Gone; }
    int enrol(int type);                        // a division that others have formed joins: men and weapons out of the depots, as far as they go; its number in formations()
    void disband(int formation);                // its men and weapons go back to the depots
    void recall(int64_t men);                   // a call-up in part, in peace: so many of the reserve are with the colours from today, and away from their work; 0: all home again
    void draft(int64_t men);                    // of those just called up, so many are with divisions that this economy did not raise
    int currency() const;                       // months until gold and free currency are gone, at what is wanted abroad and what is earned; 99: they grow, or it is war
    int64_t recalled() const { int64_t n = 0; for (int64_t x : peace_.back) n += x; return n; }
    int64_t mobilise();                         // the reserve is called up and peace is over; returns the men. The row `called_most`: so many at once, the others when the call-up of the month asks for them
    int warSince() const { return int(peace_.over); }           // the day it was mobilised; 0: it is at peace, or was at war from the first day
    bool peace() const { return peace_.on != 0; }
    bool trades() const { return peace_.on != 0 || data->buys; }
    int64_t idle() const { return peace_.idle; }
    int64_t reserve() const { return peace_.reserve[Served] + peace_.reserve[Half] + peace_.reserve[Old]; }
    int64_t reserve(Reserve r) const { return peace_.reserve[r]; }
    int64_t officers() const { return peace_.officers; }    // of the army, with those recalled; in a war with those of the reserve
    int fit() const { return int(peace_.fit); }             // thousandths of the combat aircraft that can fly; 0: not reckoned
    int64_t led() const;                        // thousandths of the officers it needs
    bool rationed() const { return rationed_ != 0; }
    int64_t arrears(int use) const { return arrears_[use]; }
    void learn(int cause);                      // something of Data::causes has come about; whoever runs the war says when
    int known(int cause) const { return size_t(cause) < known_.size() ? known_[size_t(cause)] : -1; }      // the day, -1
    int begun(int planned) const { return size_t(planned) < begun_.size() ? begun_[size_t(planned)] : -1; }      // the day, -1
    int due(int planned, bool byPlan) const;    // the day a division of the plan is to be begun, -1: its causes are not there. byPlan: without Policy::ahead
    // Questions he has answered (papers.hpp), and the decisions that are his until a day: history's leave them alone.
    bool answered(int code) const { return std::find(settled_.begin(), settled_.end(), code) != settled_.end(); }
    void settle(int code) { settled_.push_back(code); }
    // A dial has a value that would hold by itself, history's or that of his own plan, and what his answers from the desk make of it until a day: a value
    // of its own, or so many per cent, two answers one on top of the other. `policy` is what comes of both, today.
    struct Answer { int32_t dial, until, percent, step = 0; int64_t value, without; };        // percent 0: `value` holds. without: what would hold by itself; the same in all answers to one dial; step: of lean(), 0 for an answer from the desk
    void rule(const std::string& key, int64_t value);           // what would hold by itself is this from now on
    void sign(const Policy& p);                 // the plan he signs. What he changes in it is his from now on, and the answers to these dials are at an end
    void resume(const Policy& p);               // another plan altogether; the answers go on, on top of it
    void answer(const std::string& key, int percent, int64_t value, int until);
    // His standing word on a page of the economy (src/ui/economy*.cpp): so many per cent of what would hold, or a value of its own (percent 0), until he takes it back
    // (step 0). One for each dial; what the desk was answered goes on beside it. step: how he said it, for the page alone.
    void lean(const std::string& key, int step, int percent, int64_t value = 0);
    int leaning(const std::string& key) const;                  // that step; 0: he has said nothing
    void expire();                              // the answers whose day has come are at an end
    std::pair<int64_t, int64_t> dial(const std::string& key) const;                     // what holds today, and what would hold without his answers
    void stockpile(int64_t kg, const int (&parts)[kShells]) { for (int c = 0; c < kShells; ++c) shells_[c] += kg * parts[c] / 1000; }        // shells that were bought, by thousandths
    void gain(int64_t exchange, int from = -1);                 // gold and foreign exchange, thousands of RM; from: whose, in Data::robbed
    void join(int64_t workers, int64_t idle, int64_t trained);              // the people who come with it: at work, without work, soldiers
    void officers(int64_t men);                 // so many more, or, below nothing, thrown out, locked up or dead
    void furlough(int64_t men);                 // soldiers of the field army sent home to work; negative: called back

    // From the laboratories (src/research), shown every day and in no file: the day from which each model can be built, where that is another than its table says; what of a shop's and a plant's work is
    // more or less than history had, and how many of the wounded come back, thousandths. Nothing of it: as the tables have it.
    struct Laboratory { std::vector<int32_t> from; int32_t shop[kShops] = {}, plant[kPlants] = {}, heal = 0; int64_t petrol = 0, shells = 0; };        // the last two: what exercises burn and fire in a day, kilograms
    void laboratory(Laboratory l) { lab_ = std::move(l); }
    int from(size_t design) const { return lab_.from.empty() ? data->designs[design].from : lab_.from[design]; }

    // To read.
    const std::vector<Month>& months() const { return months_; }                // finished ones; the first is that of Data::begins
    const Month* month(int m) const { const int i = m - monthOf(data->begins); return i >= 0 && size_t(i) < months_.size() ? &months_[size_t(i)] : nullptr; }
    Month now() const { Month m = now_; fill(m); return m; }    // the running one, with what there is today
    const std::vector<Formation>& formations() const { return formations_; }
    int64_t stock(Mat m) const { return stock_[m]; }
    int64_t shells(Shell s) const { return shells_[s]; }
    int64_t depot(int design) const { return depot_[design]; }                  // thousandths of a piece
    int64_t fielded(int design) const { return fielded_[design]; }
    int64_t trained() const { return ready_; }  // soldiers waiting to be sent out as replacements
    int divisions(int type) const;              // with the field army
    int64_t strength(Service s) const { return service_[s]; }
    int64_t gold() const { return peace_.exchange; }            // and foreign money, thousands of Reichsmark
    int64_t field() const { return field_; }    // men with the divisions of the field army
    int full(const Pattern& w) const;            // men of a division: in peace two thirds of its war establishment
    int64_t establishment(int64_t* kinds = nullptr) const;      // their full number, and their weapons in thousandths of a piece
    // Shells, fuel, men and weapons that have left the depots and not yet arrived, as if asked for.
    Demand onTheWay() const;
    int raised(int type) const { return raised_[type]; }
    int64_t capacity(Plant p) const;            // a month, as it can work today
    int64_t appetite(Shop s) const;             // finished steel a month the shop could work, with the floor it has and what is coming, kilograms
    bool running(int route) const { auto& r = data->routes[size_t(route)]; return (route_[size_t(route)] || (r.blockade && flow_[size_t(route)] > 0)) && day_ >= r.from && day_ < r.until; }
    int64_t asked(size_t route, int month) const;               // what it is to bring in that month by the calendar and by what he wants of it, kilograms or thousandths of a piece; below nothing if it is sold
    int64_t builders() const { return workers(Build); }
    int64_t shopFloor(Shop s) const { return floor_[s]; }                       // thousands of RM a month at 1939 productivity
    int bombed(Shop s) const { return bombedShop_[s]; }         // thousandths of it out of action
    int bombed(Plant p) const { return bombed_[p]; }
    int64_t inTraining() const { int64_t n = 0; for (int64_t x : training_) n += x; return n; }          // called up in a war and not yet through their months; in peace recruits are with their divisions
    int64_t inHospital() const { int64_t n = 0; for (int64_t x : hospital_) n += x; return n; }          // those who will come back
    int64_t moving() const;                     // floor being converted: earning nothing
    int64_t due(int design) const;              // pieces under construction, in thousandths
    int64_t civilians(int born) const;          // men of that year who could still be called up
    uint64_t hash() const;
    std::vector<std::string> report(const Month& m) const;      // the monthly report in plain words
    std::vector<uint8_t> save() const;          // everything but Data
    bool load(const std::vector<uint8_t>& bytes, std::shared_ptr<const Data> d);

private:
    Laboratory lab_;
    std::vector<Work> works_;
    std::vector<Echo> echoes_;
    void handBack(Formation& f, int kind, int64_t n);          // weapons of a division at home, to the depots
    void arrange();                             // what the programmes weigh, out of their order
    void built(int design, int64_t n);          // and what is counted for them
    void echo();                                // winter.cpp
    void worked();                              // the evening: what is finished
    int64_t weight(size_t design) const;        // of a model in its shop, with what a programme adds
    void monthBegins();
    void monthEnds();
    void materials(int dim);
    void railway(const Demand& d, int dim);
    void shops(int dim);
    void people(int dim);
    void troops(const Demand& d, Supply& s, int dim);
    void fronts(const Demand& d, Supply& s, int dim);
    int64_t workers(Pool p) const { return men_[p] + women_[p] + foreign_[p]; }
    int64_t issue(Kind k, int64_t want, int64_t* byDesign);     // newest models first, from the depots; returns how much
    int region(int plant) const;                // thousandths of the 1939 plants in regions held and working
    int64_t hours() const;                      // what the working week gets done, thousandths
    int64_t dear() const;                       // the money against what history made of it that month, thousandths: over a thousand it is dearer
    int64_t needFloor() const;                  // workers the shops need
    int64_t needBase() const;                   // and the mines, steelworks and chemical works
    int64_t slack() const;                      // thousandths of work lost because life has become too hard
    int64_t haul() const;                       // thousandths of what lorries and buses at home can still move
    void fill(Month& m) const;
    template <class A> void visit(A& a);

    static int64_t instructor(int nth) { return 2000 / (nth + 2); }       // thousandths of a day's drill for the nth of his divisions at it: 1, 2/3, 1/2, 2/5, 1/3. Ours
    static constexpr int kAhead = 24;           // months a building project can be under way
    int32_t day_ = 0;
    int64_t stock_[kMats] = {}, use_[kUses] = {};               // use_: steel already allotted
    int64_t shells_[kShells] = {};
    int64_t capacity_[kPlants] = {}, coming_[kAhead][kPlants] = {};
    int64_t floor_[kShops] = {}, floorComing_[kAhead][kShops] = {};
    int32_t tooled_[kDesigns] = {};             // share of its shop laid out for the model
    int32_t tooling_[kDesigns][6] = {};         // on the way
    int64_t made_[kDesigns] = {}, depot_[kDesigns] = {}, fielded_[kDesigns] = {};
    int64_t building_[kDesigns][14] = {};
    int32_t bombed_[kPlants] = {}, bombedShop_[kShops] = {};
    std::vector<int32_t> held_, work_;
    std::vector<uint8_t> route_;
    std::vector<int32_t> flow_;                 // [route]: -1 while nobody has said anything
    int64_t men_[kPools] = {}, women_[kPools] = {}, foreign_[kPools] = {};
    int64_t green_ = 0;                         // workers new to arms works, worth half
    std::vector<int64_t> cohort_;
    int64_t service_[kServices] = {}, training_[6] = {}, ready_ = 0, hospital_[4] = {};
    int32_t railShare_[kLoads] = {1000, 1000, 1000, 1000}, power_ = 1000, comfort_ = 950, ration_ = 1000, paid_ = 1000;
    int64_t wagons_ = 0, locomotives_ = 0;
    std::vector<Formation> formations_;
    int64_t transit_[kFronts][16][kShells + 4] = {};            // on the way to the fronts, by day: shells, fuel, men
    struct Shipment { int32_t day; int16_t front, design; int64_t amount; };
    std::vector<Shipment> shipments_;           // weapons and vehicles on the way
    int64_t repair_[kDesigns][3] = {};          // in the workshops at home, by month
    int64_t homeCoal_ = 1000, civilGoods_ = 1000, civilPetrol_ = 400, civilDiesel_ = 600, machines_ = 1000, stores_ = 1000;
    int64_t field_ = 0;
    int32_t raised_[16] = {};
    std::vector<int32_t> settled_;
    std::vector<Answer> his_;
    void weigh(int dial);                       // policy anew out of his_
    std::vector<int32_t> known_, begun_;        // by Data::causes and Data::plan: the day, -1
    void plan(int year);
    int formationOf(int planned) const;
    std::vector<Supply::Arrival> called_;       // by mobilise(), for the same day
    std::vector<Supply::Given> parents_;         // as cadre_
    int64_t cadre_ = 0;                         // on their way out of the old divisions; none is left when a day is over
    struct Peace {                              // peace.cpp; all of it nothing in a war
        int64_t on = 0, over = 0, idle = 0, exchange = 0, earned = 0, prices = 1000, outlay = 0, debt = 0, people = 1000;      // people: thousandths of those the start had; more when a country is annexed
        int64_t clearing = 0, freeEarned = 0;
        int64_t reserve[kReserves] = {}, course[3] = {}, labour = 0;          // course: by the months still to go
        int64_t officers = 0, reserveOfficers = 0, cadets[24] = {};
        int64_t fit = 0;                        // stays in a war, as the officers do
        int64_t got[kAbroad][kPurses] = {}, want[kAbroad][kPurses] = {}, spent[kAbroad][kPurses] = {};          // got: thousandths of what was wanted
        int64_t term[48] = {};                  // recruits by the months they have served
        int64_t back[kReserves] = {}, from[kPools + 1] = {};       // recalled men by the sort they were, and where they are missing: the pools, and those without work
    } peace_;
    void peaceBegins();
    void peaceMonth(int64_t called);
    void wishes(int64_t (&want)[kAbroad][kPurses]) const;      // trade.cpp
    void tradeMonth(int month);
    int64_t left() const;                       // thousandths of the country that are still its own, for whoever has the row by_region: with a region go its people, their hearths and what they send by rail
    int64_t bought(const Route& r) const;
    int64_t sold(size_t route) const;           // of one that sells: what goes in this month, kilograms or thousandths of a piece
    void evacuate(int region, int thousandths); // of its metal industries
    int64_t fromReserve(int64_t men);           // in a war, of those a general call-up left at home
    int64_t ordered(Mat m) const;               // thousandths of a route's goods that are ordered at all: less when the stores are full
    int64_t met(Abroad k) const;                // thousandths of what was wanted, over both purses
    int64_t reached_[kLands] = {};              // the most that was ever held of each land, thousandths
    int64_t taken(int month) const;             // foreign workers and prisoners in Germany
    int64_t looted_[2] = {}, onLeave_ = 0;
    // Steel: what was promised for the month, given in it, owed from before; what the works order; and the plan the promise belongs to.
    int64_t quota_[kUses] = {}, given_[kUses] = {}, arrears_[kUses] = {}, order_[kUses] = {}, plan_[kUses] = {}, rationed_ = 1, over_ = 0;
    void promise();
    Month now_;
    std::vector<Month> months_;
};

// What a policy would do: a copy of the economy run on for some days under it, with the fronts asking for what they
// asked for over the last month. The real one is not touched.
Economy project(const Economy& e, const Policy& p, int days, const Demand& daily);
Demand usual(const Economy& e, Demand daily);  // the same demand on a later day: in peace the divisions ask for the recruits they lack then

// ---- The quarter's allotment ----------------------------------------------------------------------------------
// Who asks for steel at the conference on the first of each quarter. Together they always ask for more than there is.
enum Office : uint8_t { OfArmy, OfAir, OfNavy, OfRailway, OfTrade, OfBuilding, OfPeople, kOffices };
extern const char* const kOfficeName[kOffices];
extern const char* const kProgrammeName[kProgrammes];
struct Conference {
    int64_t steel = 0;                          // finished steel expected in a month, kilograms
    struct { int64_t asks = 0, gets = 0, owed = 0; std::string without; } office[kOffices];      // without: what it cannot do for want of the difference
    int64_t gets[kUses] = {};                   // by use
};
int64_t urgency(const Policy& p, const Data& d, int use);       // thousandths more for an urgent programme
Conference conference(const Economy& e, const Policy& p);       // what a plan gives each office of what it asks
std::string kilotonnes(int64_t kg);                             // 1,234 for 1,234,567,000
Policy allot(const Economy& e, Policy p, const int64_t (&steel)[kOffices]);        // the plan with these allotments: steel, and the floor to work it
inline bool quarterBegins(int day) { const Date d = dateOf(day); return d.day == 1 && d.month % 3 == 1; }

// ---- The other powers: arrivals by calendar -------------------------------------------------------------------
struct Schedule {                               // data/nation/nations.tsv
    struct Line { std::string nation; int day; std::string what; int64_t amount; std::string note, source; };
    std::vector<Line> lines;                    // by day
    // What a nation gets on a day. Steady goods ("tanks", "aircraft", "guns", "men") are given per month and spread
    // over its days; "division:TYPE" lines arrive whole. held: thousandths of its industry and people still its own.
    struct Arrival { std::string what; int64_t amount; std::string note; };
    std::vector<Arrival> on(std::string_view nation, int day, int held) const;
};

// How strong a power looks to the governments of the others: what their alarm and their programmes turn on. In a month for steel, aircraft and tanks.
struct Might {
    int64_t steel = 0, men = 0;                 // raw steel, kilograms; with the colours, all forces
    int64_t aircraft = 0, squadrons = 0;        // made in a month; those that fight and are with the forces
    int64_t tanks = 0, armour = 0;              // the same
    int64_t reserve = 0;                        // trained men who can be called up
    int divisions = 0, forming = 0;             // at home and in the field; not yet fit
    int fit = 0;                                // of the first, in full divisions by men, weapons and training
};
// For how many days a store lasts if as much is used as in that month: the one sum for papers, conditions and pages. 999: for years, or nobody uses it.
int lasts(const Economy& e, const Month& used, Mat m);
Might might(const Economy& e);                  // Germany as it is; the campaign's other nations count their own divisions
struct Powers {                                 // data/nation/powers.tsv: how strong they were, year by year, where nobody simulates it
    struct Point { std::string nation, what; int month; double value; std::string source, note; };
    std::vector<Point> points;                  // by nation, thing and month
    double at(std::string_view nation, std::string_view what, int month) const;         // a straight line between two points; -1: not known
};

// ---- Reading the files (load.cpp) -----------------------------------------------------------------------------
struct Change { int day; std::string key; int64_t value; std::string source, needs; int from = -1; std::string war{}; };      // war: comes of the war with that country
// One line of events_history.tsv. `needs` names a region: what is taken with a country is only taken once it is held.
struct Series { std::string id; int from, to; double value; std::string unit, source, confidence, note; };       // months from..to, value a month
struct Files {
    std::shared_ptr<Data> data = std::make_shared<Data>();
    Policy start;                               // the shares on the first day
    std::vector<Change> choices, events;        // what Germany decided, and what the war did, as history went
    std::vector<Change> called;                 // of a start in peace whose own choices end with the peace: what the country decided in its war, counted from the day it began
    int from = 0;                               // the first day of these
    bool beside = false;                        // these say nothing of steel and floor: then they only come on top of history's own, which go on by the calendar
    std::vector<Series> history;
    Schedule others;
    Powers powers;
};
// start: the day it begins. What is different then is in a folder of that name, "1936-01-01"; all else is the same for every start. The files
// in the folder itself describe 1 September 1939.
using Shelf = std::map<std::string, std::string>;               // tables that lie in no folder: name and text, made by the rule in lands.hpp
bool load(const std::string& folder, Files& f, std::string& error, const std::string& start = "1939-09-01", const Shelf* shelf = nullptr);
std::string findData(const std::string& program);               // data/nation beside the program or above the current folder

// The hours of the week and the worth of the money are the government's and stand on no page of the plan: they follow history even where all else does not.
bool governs(std::string_view key);
// History's decisions of today, and one event. The campaign uses these; what the fronts do and which regions are held it knows itself.
void decide(const Files& f, Economy& e);
Policy asHistory(const Files& f, const Economy& e);              // all that history had decided by today, without his answers
void lapse(const Files& f, Economy& e);         // the same for one who follows his own plan: what he settled for a time only goes back to what it was
// An answer from the desk: a dial by the name set() knows, on any day, until that day; then decide() or lapse() takes it back.
void decree(Economy& e, const std::string& key, int64_t value, int until);
// The same by so many per cent of what would hold on each of those days without it: history's value of that day, or his own plan's.
void tilt(Economy& e, const std::string& key, int percent, int until);
inline std::pair<int64_t, int64_t> dial(const Economy& e, const std::string& key) { return e.dial(key); }
bool happen(const Change& c, Economy& e);
// A war beyond the map, or one of others that eats this country's stores: rows away.FRONT.WHAT of events_history.tsv, what they ask for a day on top of the fronts, by the calendar.
void beyond(const Files& f, const Economy& e, Demand& d);
// How many of the reserve a small war or a crisis has under arms today beside the classes: rows recall of events_history.tsv, the last whose war is fought (or that names none). fought: is it at war with that country?
int64_t recalls(const Files& f, int day, const std::function<bool(const std::string&)>& fought);
std::vector<const Fact*> record(const Data& d, int month);      // what was done in a month
// The closing reckoning, for the end of the war: what was done in all, as history has it, and what this economy took. Lines that begin
// with '#' are headings. others: what was done by others than Germany.
// Before the war it is the record of these years, to the day on which history's war began.
// "HERBERT p. 194; YAHAD" with the titles in the places of the keys, out of the sources.tsv of a country's folder and of data/nation.
std::string titles(const std::string& keys, const std::string& country, const std::string& common);
std::string told(const Data& d, const Fact& f);                 // the entry as a page has it: who, where that has to be said; what; and its source
std::string cited(const Data& d, const Fact& f);                // " [its source]", as the reader of a page gets it
std::vector<std::string> reckoning(const Economy& e, bool others);
std::vector<const Fact*> recordOf(const Data& d, int year);     // what was done in a year, by whomever
// A year of the economy in figures, beside the year before and the same one as history had it. -1: not known.
struct Figure { std::string name, unit; double now = -1, before = -1, history = -1; int digits = 0; bool cost = false; };
std::vector<Figure> yearly(const Economy& e, const Files& f, int year);
// The army asks for the weapons it is short of: a fifteenth a day, each front by its weight.
void ask(const Economy& e, Demand& d, const int64_t (&weight)[kFronts]);

// The war as it went, for running the economy alone: applies the decisions and events of a day and makes up the demand.
struct Replay {
    const Files& files;
    size_t choice = 0, event = 0;
    int64_t rate[kFronts][64] = {};             // daily needs in force
    bool choices = true;                        // false: leave the policy alone
    explicit Replay(const Files& f) : files(f) {}
    Demand day(Economy& e);                     // call before Economy::day
};

}  // namespace nation
