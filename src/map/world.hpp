// The map as the rest of the game sees it: terrain tiles at any level, lines, places, countries.
#pragma once
#include "ball.hpp"
#include "codec.hpp"
#include "globe.hpp"
#include "land.hpp"
#include "net.hpp"
#include "source.hpp"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace map {

constexpr int kFinest = 14;             // 2 m heights. Levels past the stored ones are generated.
constexpr int kThings = 13;             // trees and houses come with tiles of this level (1 km)
constexpr int kCoverN = kCells + 2;     // cover and line cells along a tile, border included
constexpr int kLineReach = 8;           // distances to lines are kept from this many cells outside a line's edge ...
constexpr int kLineInside = 4;          // ... to this many inside it

enum LineKind : uint8_t { Border, River, Rail, Road, Coast, kLineKinds, Erased = kLineKinds };    // Erased: a road built later, whose trace is wiped off the land
// New kinds go before kThingKinds; shaders/things.vert knows some of them by number. What each is: kindInfo() below.
enum ThingKind : uint8_t { Spruce, Pine, Broadleaf, Birch, Poplar, Olive, Bush, Wall,
                           Cottage, Barn, TownHouse, Tenement, Church, EastChurch, Factory, Windmill, Castle, Bunker,
                           Stable, Shed, Yard, Well, Rick, Fence, Synagogue, Mosque, Watermill, PostMill, School, Inn, FireStation, TownHall, Manor, Cross,
                           Station, GoodsShed, WaterTower, SignalBox, Monument,         // Monument: one of World::landmarks: markOf()
                           Willow, Alder, Lime, Hedge, Thicket, Fern, Reed,
                           Stook, Haycock, Hayrack,       // stand for some weeks after the harvest: see Thing::region and Thing::style
                           Fixture,        // of a harbour: the model World::fixtureModels[region], always the size it was made
                           Lot, Lotshort, Corner, Villa,       // of closed blocks: the street is towards -y, of a corner towards -x too
                           kThingKinds };
constexpr size_t kThingMost = 26000;    // per tile

struct Reader;
struct Thing {                          // 16 bytes, read as is by the shaders
    uint16_t x, y;                      // position in the tile, 0..65535
    float z;                            // ground height, metres
    uint8_t scale, turn, tint, kind;    // scale in 1/128; 256 turns to the circle; ThingKind
    uint8_t region = 0;                 // index into World::regions: which models are built there. Of stooks and hay: when they are set up, as FrameData::season * 16
    uint8_t variant = 0;                // any number: which of the models of that kind and region, modulo how many there are
    uint8_t state = 0;                  // bit 0: a ruin: World::setRuins()
    uint8_t style = 0;                  // Style, for the colours of the shapes in src/render/shapes.cpp. Of stooks and hay: when they are carted off, likewise
};
static_assert(sizeof(Thing) == 16);

inline ThingKind kindOf(const Thing& t) { return ThingKind(t.kind); }
inline size_t markOf(const Thing& t) { return size_t(t.region) << 8 | t.variant; }             // of a Monument: which of World::landmarks. Its `tint` is the turn between two of the 256 steps
struct Footprint { float x, y; };       // whole length and width on the ground at scale 1, metres, along the shape's own axes
struct KindInfo {
    const char* name;                   // the first half of a model's name: Cottage_Polish_1
    Footprint foot;                     // {0, 0} for plants, which only have a trunk
    bool plant;
    float tall;                         // of plants: metres at scale 1. 0: the model's own size is right
    ThingKind like;                     // the older shape of src/render/shapes.cpp that stands in for it; kThingKinds: none, it is only seen as a model
};
constexpr ThingKind kNoShape = kThingKinds;
inline constexpr KindInfo kKindInfos[kThingKinds] = {
        {"Spruce", {}, true, 17, Spruce}, {"Pine", {}, true, 15.5f, Pine}, {"Broadleaf", {}, true, 13, Broadleaf}, {"Birch", {}, true, 13, Birch}, {"Poplar", {}, true, 21, Poplar}, {"Olive", {}, true, 5.5f, Olive}, {"Bush", {}, true, 2.2f, Bush},
        {"Wall", {5.2f, 0.7f}, false, 0, Wall}, {"Cottage", {11.5f, 7}, false, 0, Cottage}, {"Barn", {17, 9}, false, 0, Barn}, {"TownHouse", {12.3f, 10}, false, 0, TownHouse}, {"Tenement", {15.8f, 13}, false, 0, Tenement},
        {"Church", {38, 17}, false, 0, Church}, {"EastChurch", {27, 14}, false, 0, EastChurch}, {"Factory", {50, 28}, false, 0, Factory}, {"Windmill", {8, 8}, false, 0, Windmill}, {"Castle", {38, 32}, false, 0, Castle}, {"Bunker", {11.2f, 8.8f}, false, 0, Bunker},
        {"Stable", {13, 7}, false, 0, Barn}, {"Shed", {5, 3.5f}, false, 0, kNoShape}, {"Yard", {7, 6}, false, 0, kNoShape}, {"Well", {2, 2}, false, 0, kNoShape}, {"Rick", {5, 5}, false, 0, kNoShape}, {"Fence", {5, 0.3f}, false, 0, kNoShape},
        {"Synagogue", {20, 15}, false, 0, Tenement}, {"Mosque", {16, 12}, false, 0, EastChurch}, {"Watermill", {14, 10}, false, 0, Barn}, {"PostMill", {7, 7}, false, 0, Windmill}, {"School", {22, 10}, false, 0, TownHouse}, {"Inn", {18, 9}, false, 0, Cottage},
        {"Firestation", {10, 7}, false, 0, Barn}, {"Townhall", {22, 16}, false, 0, Tenement}, {"Manor", {28, 13}, false, 0, TownHouse}, {"Cross", {1, 1}, false, 0, kNoShape},
        {"Station", {24, 10}, false, 0, TownHouse}, {"Goodsshed", {20, 9}, false, 0, Barn}, {"Watertower", {8, 8}, false, 0, kNoShape}, {"Signalbox", {6, 4}, false, 0, kNoShape}, {"Monument", {}, false, 0, kNoShape},
        {"Willow", {}, true, 0, Broadleaf}, {"Alder", {}, true, 0, Broadleaf}, {"Lime", {}, true, 13, Broadleaf}, {"Hedge", {}, true, 0, Bush}, {"Thicket", {}, true, 0, Bush}, {"Fern", {}, true, 0, kNoShape}, {"Reed", {}, true, 0, kNoShape},
        {"Stook", {}, false, 0, kNoShape}, {"Haycock", {}, false, 0, kNoShape}, {"Hayrack", {}, false, 0, kNoShape}, {"Fixture", {}, false, 0, kNoShape},
        {"Lot", {15.8f, 40}, false, 0, Tenement}, {"Lotshort", {15.8f, 26}, false, 0, Tenement}, {"Corner", {15.8f, 15.8f}, false, 0, Tenement}, {"Villa", {14, 12}, false, 0, TownHouse}};
constexpr const KindInfo& kindInfo(ThingKind k) { return kKindInfos[k]; }
constexpr Footprint footprint(ThingKind k) { return kindInfo(k).foot; }

struct Tile {
    uint16_t height[kHeightN * kHeightN];
    uint8_t cover[kCoverN * kCoverN * 2];       // class pair, fraction of the second
    uint8_t lines[kCoverN * kCoverN * 4];       // distance to the edge of a border, river, railway, road (see kLineReach)
    uint8_t marks[kCoverN * kCoverN * 2];       // the nearest road: class | surface << 3 | bridge << 6, half its width in 1/8 m
    std::vector<Thing> things;                  // sorted by kind
    uint32_t count[kThingKinds] = {};
    float lo = 0, hi = 0;
    bool sea = false;                           // nothing but sea here and below
};

// Ground kept level and mown, for the picture: World::plan().
struct Plot {
    enum Kind : uint8_t { Field, Yard } kind = Field;       // an airfield; a barracks, worn by boots
    double x = 0, y = 0;                                    // the middle
    float turn = 0, along = 0, across = 0;                  // radians from east; half its length and width, metres
    bool operator==(const Plot&) const = default;
};

struct Country { uint8_t id, r, g, b; float x, y, reach; std::string name; };
struct Place { float x, y; uint32_t people; uint8_t rank, capital, owner; std::string name; uint32_t row = 0; std::string now; };      // row: its number in europe.vec; owner: on 1 September 1939; now: its name of today where that is another, on further charts

// Fortifications of 1939 (data/map/forts.tsv, read from forts.tsv next to europe.vec).
struct Fort {
    enum Kind : uint8_t { Line, Area, Work } kind = Line;
    int from = -100000, to = -100000;   // days of src/calendar.hpp: when the first of it stood, and when it was as strong as `strength` says
    enum State : uint8_t { Ready, Partly, Disarmed, Old } state = Ready;
    std::string name, nation;
    float width = 1;                    // depth of a line, or radius of an area, km
    float strength = 0;                 // concrete works to the kilometre of line, or in the area
    float doubt = 1;                    // how far the position may be out, km
    std::vector<double> xy;             // map metres
};

// The works of such a line one by one: as many as there were, but each one's place is made up, always the same.
struct Pillbox { double x, y; float turn, scale; uint8_t seed; };
std::vector<Pillbox> pillboxes(const Fort& f);

// How people build, by region (data/map/regions.tsv). `stems` are the names under which its models go, best first: a
// cottage of this region is Cottage_<stem>_1, _2, ...; the next stem is taken where the first has none.
constexpr size_t kMostRegions = 96;            // of them all: those of regions.tsv, and one for each kind of city with houses of its own
struct Region {
    std::string name;
    std::vector<std::string> stems;
    std::vector<uint8_t> countries;     // of 1 September 1939; empty: any
    double west = -180, south = -90, east = 180, north = 90;
    float above = -1000;                // the country around is at least this high, metres
};

// Land that changed hands before the war, and all other land: an area always has one owner (data/map/areas.tsv, europe.areas).
struct Area {
    std::string name;
    std::vector<uint8_t> owners;        // a country's id from each of World::areaDays on, as history had it
};

// Where a ship may lie (data/map/harbours.tsv).
struct Berth {
    enum Side : uint8_t { QuayLeft, QuayRight, Buoy } side = Buoy;          // of the ship, looking to her bow
    std::string harbour;
    int base = -1;                      // of World::bases, the port it belongs to
    double x = 0, y = 0;                // at a quay: its edge, by the ship's middle, so she lies half her beam and half a metre off; at a buoy her middle
    float heading = 0;                  // of the bow, radians from east
    float length = 0, depth = 0;        // the longest ship; metres of water
};
constexpr float kPaving = 2.2f;         // a quay over the water, metres

// Single buildings known by name, and bridges with parts of their own (data/map/landmarks.tsv).
struct Landmark {
    std::string name, model;            // of a bridge: the stem of its spans, SpanX; its piers are PierX
    bool bridge = false;
    double x = 0, y = 0;                // map metres, the middle
    float turn = 0, clear = 0;          // radians from east; metres from the middle kept free of invented things
    float length = 0, depth = 0, height = 0;
    int spans = 0;
    int from = -1000000, to = 1000000;  // of a building: the days on which it stands there
    bool whole() const { return bridge && model.starts_with("Landmark_"); }          // one model for all of the bridge
};

// A bridge as it stands on the map. Made from a Crossing and the ground; only `state` ever changes.
enum class BridgeType : uint8_t { Slab, StoneArch, Timber, Girder, Truss, Concrete, Count };
enum class BridgeState : uint8_t { Whole, Prepared, Damaged, Blown, Military, Count };    // Prepared: charges laid. Damaged: men and carts only. Military: blown, with a bridge of boats beside it
struct Bridge {
    uint64_t id = 0;                    // from its place and kind: the same in every game made with the same europe.net
    CrossingKind kind = CrossingKind::RoadBridge;       // RoadBridge and RailBridge stand over water; RoadOverRail; RailOverRoad
    BridgeType type = BridgeType::Slab;
    BridgeState state = BridgeState::Whole;
    uint8_t cls = 0;                    // RoadClass of the road
    uint8_t spans = 1;
    double x = 0, y = 0;                // middle of the deck
    float turn = 0, length = 0, width = 0;              // along the deck, radians from east; metres between the banks
    float deck = 0, below = 0;          // height of the deck, and of the water, rail or road under it, above sea level
    uint8_t opened = 0;                 // of a motorway's: Line::opened
    float tonnes = 0;                   // the heaviest vehicle it carries when whole
    const Landmark* known = nullptr;    // the row of World::landmarks that gives its parts, if it is one of those
    float carries() const { return state <= BridgeState::Prepared ? tonnes : state == BridgeState::Damaged ? 2.0f : state == BridgeState::Military ? 16.0f : 0.0f; }
};

// Real works and coalfields of 1939 (data/nation/works.tsv; its columns are explained there).
struct Work {
    enum Kind : uint8_t { Mines, OreMines, Steelworks, Synthetic, Refinery, Buna, Smelters, Powder, Floor, kKinds } kind = Floor;     // the columns of data/nation/regions.tsv
    std::string id, name, makes, region, nation;
    double x = 0, y = 0;                // map metres
    int share = 0;                      // thousandths of what its region (or, without one, its nation) has of this kind
    int from = -100000, to = -100000;   // building begun and finished, days
    float built = 1;                    // how much of it stands: World::setDay()
    uint8_t output = 100, damage = 0;   // per cent; set by whoever runs the economy, drawn as smoke and ruins
    int yards() const { return std::clamp(1 + share / 170, 1, 4); }     // the greatest works are several such yards side by side, about 400 by 270 m each
};
// Where one of them lies: its middle from the works' point, metres east and north, how it is turned, and whether it is laid out the other way round.
struct WorkYard {
    float x = 0, y = 0;
    uint8_t eighth = 0;                 // eighths of a turn, from east
    bool mirrored = false;
    void place(float& px, float& py) const;                             // from the yard's own axes to metres from the works' point
};

// Airfields and ports of 1939 (data/map/bases.tsv).
struct Base {
    bool port = false;
    std::string name, nation, note;
    double x = 0, y = 0;                // map metres
    int size = 1;                       // 1 small to 5 greatest
    float reach() const { return port ? 0.0f : 380.0f + 110.0f * float(size); }        // the field's half width, metres
};

class World {
public:
    int chart = 0;                                              // which of `charts` it is: set it before open(). Every place it is asked about, and gives, is in metres on the table they share
    double left = kX0;                                          // its western edge there
    bool open(const std::string& terrain, const std::string& vectors, std::string& error);
    void load(int level, uint32_t x, uint32_t y, Tile& out);     // any thread
    void drawn(int level, uint32_t x, uint32_t y, Tile& out);    // load() with the plots in it, for the picture only
    void bare(int level, uint32_t x, uint32_t y, Tile& out);     // ground and cover only, rivers cut in: no lines, trees or raised woods
    std::vector<double> rail(double x0, double y0, double x1, double y1) const;     // segments near a box: x y x y, metres
    int leaf() const { return leaf_; }
    uint64_t terrain() const { return terrain_; }               // of europe.map alone: heights, sea and cover, without streets, rivers or works
    bool lent = false;                                          // europe.same has given it the sums of another map: its squares are that one's, and are never made from its tiles
    uint64_t sum() const { return sum_; }                       // of the tables of all files beside the map that shape the land: another map, another number
    std::string streetsFrom = "data/map/streets_1939.tsv";      // set it before open(), for tools that want the net as it is
    std::string folder;                                         // where its files lie, with the slash

    // What the battle and the campaign may ask about the ground. Any thread. All in map metres; whole lines come cut at
    // 8 km squares, each piece with the `id` of its line. Empty when europe.net is missing.
    // `day`: what was open on that day of the calendar. A simulation always says it; kShown is the day of setDay(), which is the picture's.
    static constexpr int kShown = -1000000;
    std::vector<Line> roads(double x0, double y0, double x1, double y1, RoadClass least = RoadClass::Track, int day = kShown) const;      // pieces that touch the box
    std::vector<Line> rivers(double x0, double y0, double x1, double y1, float narrowest = 0) const;
    std::vector<Line> railBeds(double x0, double y0, double x1, double y1) const;    // with z: above height() the line runs on a bank, below it in a cutting
    std::vector<Crossing> crossings(double x0, double y0, double x1, double y1) const;      // bridges, fords, level crossings in the box
    // Bridges, their state included. The battle and the campaign set states here for the map to show; whoever keeps the
    // war saves bridgeStates() and gives it back. Slabs over brooks (under 6 m) are bridges too: ask for `shortest` to skip them.
    std::vector<Bridge> bridges(double x0, double y0, double x1, double y1, float shortest = 0, int day = kShown) const;
    bool bridge(uint64_t id, Bridge& out) const;
    void setBridge(uint64_t id, BridgeState s);
    std::vector<std::pair<uint64_t, BridgeState>> bridgeStates() const;                    // all that are not whole, by id
    void setBridgeStates(const std::vector<std::pair<uint64_t, BridgeState>>& all);         // replaces every state
    uint32_t bridgeChanges() const { return bridgeChanges_; }                               // goes up with every change
    void setWork(size_t index, int output, int damage);                                     // of works[index]; bridgeChanges() goes up too
    std::vector<Site> sites(double x0, double y0, double x1, double y1) const;              // churches, mills, villages, ...
    bool inSouth(double x, double y) const {                                    // on the land or sea between 17 W and 60 E, 20 and 34 N, that south.map has added to Europe
        const auto i = int64_t((x - left) / 1000), j = int64_t((y - kY0) / 1000);
        return globe && ball::southern && i >= 0 && j >= 0 && i < 8192 && size_t(j * 8192 + i) < globe->south.size() && globe->south[size_t(j * 8192 + i)] != 65535;
    }
    float height(double x, double y) const;                                    // metres, from the stored heights
    float drawnHeight(double x, double y) const;                               // with the plots levelled: only for what is drawn
    Cover cover(double x, double y) const;                                     // the main class there, from the stored cover
    std::vector<Line> rails() const;                                        // every railway, whole
    bool hasNet() const { return net_.count > 0; }

    Look look(double x, double y) const;                                    // building style, field layout, trees; from europe.land


    // Who holds the land in peace. An area belongs to a state because somebody set it so, never because a date has come; `ownersOn` only says how
    // it was in history, for a start. Days are those of src/calendar.hpp: 1 January 1936 is 0.
    std::vector<uint8_t> ownersOn(int day) const;                           // country by area, [0] unused; empty without europe.areas
    void setOwners(const std::vector<uint8_t>& byArea);                     // changes `owner`, and which borders are drawn in tiles loaded from now on. Not while others read `owner`
    // A further chart goes by the globe's areas: [area, realm that holds it now], of those that have changed hands since the day of `era`; Campaign::farTaken(). In the thread that draws.
    void take(const std::vector<std::pair<uint16_t, uint16_t>>& now);
    // Squares of 8 km, counted from the chart's corner in the south-west as its `owner`, that an army holds for another than their land has: all of them each time, the last word after take().
    // holder: a row of the powers, as in take(). Land only; the tint alone, the line between two armies draws whoever fights there.
    struct Square { uint16_t x, y, holder; bool operator==(const Square&) const = default; };
    void hold(std::vector<Square> now);
    uint16_t areaKm(int x, int y) const;                                    // of a further chart, the kilometre x, y counted from its south-west corner: the row of Globe::areas; 0: none
    int era = -1;                                                           // which of the two days of the globe's table its owners are those of: set it before open(); -1: by linesOf
    std::pair<uint32_t, uint32_t> changedRows() const { return {changed_[0], changed_[1]}; }         // of `owner`, by the last of these
    // The borders in force, coarsely: calls f(x0, y0, x1, y1) for each straight piece.
    template <class F> void borders(F f) const {
        const auto [held, parts] = [&] { std::lock_guard lock(areaMutex_); return std::pair(holders_, parts_); }();
        for (auto& q : detail_[2].squares) for (auto& s : q) if (s.kind == Border && !(held && s.one && (*held)[s.one] == (*held)[s.other]) && !(parts && (*parts)[s.one] == (*parts)[s.other])) f(s.x0 * 0.1, s.y0 * 0.1, s.x1 * 0.1, s.y1 * 0.1);
    }
    bool holdsLand(uint8_t country) const;                                  // does it own any area now; without europe.areas every country does
    uint8_t areaAt(double x, double y) const;                               // 0 sea or nobody's, 255 off the map
    uint32_t ownerChanges() const { return ownerChanges_; }
    std::vector<Area> areas;            // [0] unused
    std::vector<int> areaDays;

    // A great city with houses of its own (data/map/city_houses.tsv), for the picture alone. region: where its models are listed in `regions`; share: of its roofs that are tile, 0..255; colours 0xBBGGRR.
    struct CityLook { double x, y; float radius; int region; uint32_t share = 0, tile = 0, slate = 0, wall = 0; };
    std::vector<CityLook> cityLooks;
    const CityLook* cityLook(double x, double y, double more = 0) const {        // the one this place lies in, or within `more` metres of
        for (auto& c : cityLooks) if ((x - c.x) * (x - c.x) + (y - c.y) * (y - c.y) < (c.radius + more) * (c.radius + more)) return &c;
        return nullptr;
    }
    uint8_t region(double x, double y) const;                               // index into regions; 0 where nothing fits

    // Ground kept level and mown, for the picture alone: see plots.cpp. plan() works them out, in any thread, taking over what `last` has already;
    // setPlots() puts them on the map, on the thread that draws.
    struct Plots {
        struct Bed;
        std::vector<std::shared_ptr<const Bed>> beds;
        Plots();
        ~Plots();
    };
    std::shared_ptr<const Plots> plan(const std::vector<Plot>& all, const std::shared_ptr<const Plots>& last) const;
    void setPlots(std::shared_ptr<const Plots> all);                        // null: none
    uint32_t plotChanges() const { return plotChanges_; }
    // Works that are broken or blown up, by placeId(), in order: drawn as ruins, for the picture alone. On the thread that draws.
    void setRuins(std::vector<uint64_t> all);

    // The water. Depth in metres under mean level, 0 on land. The sea's from GEBCO, about a kilometre fine; harbours as deep as their berths need; rivers
    // by a rule of ours from their width. The sea lies at 0 m, lakes and rivers at height(). Any thread.
    float depth(double x, double y) const;
    bool floats(double x, double y, float draught) const;                   // is there water enough under a ship here, with half a metre to spare
    std::vector<Berth> berths;
    struct Fixture_ { double x, y; float turn, length, across; uint8_t model, on; };       // a piece of a harbour; on: 0 the paving, 1 the land as it is, 2 the water
    std::vector<Fixture_> fixtures;
    std::vector<std::string> fixtureModels;
    std::vector<Landmark> landmarks;
    bool stands(const Landmark& l) const { return day_ >= l.from && day_ < l.to; }          // on the day the map shows
    bool famous(double x, double y, double margin = 0) const;   // on the ground of one of them
    std::vector<Landmark> grounds;                              // rows `ground` of the same table: open places in towns, `model` says of what: lawn, grove, gravel, square
    std::vector<Region> regions;                                            // in the file's order; the first that fits a place is its region
    std::shared_ptr<Globe> globe;               // the whole earth, if world.globe is there; its pictures come in later
    bool numbered() const { return !chart; }    // are `countries` numbered as the war numbers its nations
    std::vector<Country> countries;             // their colours: main() takes those of data/world/countries.tsv, if the globe is there
    std::vector<Place> places;                  // most important first
    std::vector<uint8_t> owner;                 // country id per kilometre
    uint32_t ownerSide = 0;
    std::vector<Fort> forts;
    // What was built in these years stands from its day on: motorways, fortifications, great works. Without a call everything of 1 September 1939 is there.
    // Not while others read `works`. For the picture alone: a battle or a campaign must not ask what stands on this day.
    void setDay(int day);
    // Goes up when something in this tile has changed since it was loaded: who holds the land, a road opened, bunkers built. Read it before load(). For the picture alone.
    uint32_t changes(int level, uint32_t x, uint32_t y) const {
        const int up = std::max(0, level - kRenewed), l = level - up;
        return renewed_[(((size_t(1) << 2 * l) - 1) / 3) + (size_t(y >> up) << l) + (x >> up)].load(std::memory_order_acquire) + epoch;
    }
    int linesOf = 1339;                         // a further chart shows its borders, rivers and railways as they were on this day (1339: 1 September 1939): set it before open()
    int since = INT32_MIN, until = INT32_MAX;   // and they are the same from the one day until before the other. For a day outside whoever draws opens it anew
    uint32_t epoch = 0;                         // before open(): higher than that of a World in whose place this one comes, so that its tiles are drawn anew
    int day() const { return day_; }
    float built(const Fort& f) const { return share(f.from, f.to); }        // 0 to 1: times `strength`
    bool stands(uint8_t quarter) const { return !quarter || quarter <= quarter_; }       // of Line::opened
    uint8_t quarter(int day = kShown) const;    // which of them have been opened by then
    std::vector<Base> bases;
    std::vector<Work> works;                    // change them only through setWork()
    // The yards of such works, on dry land: side by side where the table puts them, or else turned, mirrored or moved to the nearest place that will do
    // (the table is good to 2 km). Always the same for the same map. Any thread; worked out when first asked for.
    std::vector<WorkYard> yards(const Work& w) const;
    bool dry(double x, double y) const;         // land to build on: no water, no river, and not on a quay
    std::vector<uint8_t> land;                  // two layers, Look::bits then Look::conifer
    uint32_t landSide = 0;

private:
    void load(int level, uint32_t x, uint32_t y, Tile& out, const Plots* plots, const std::vector<uint64_t>* ruins);
    std::shared_ptr<const Plots> plots() const;
    void layPlots(const Plots& all, int level, uint32_t x, uint32_t y, Tile& t) const;
    bool cleared(const Plots& all, double x, double y) const;               // inside one of them
    std::atomic<uint32_t> plotChanges_ = 0;
    std::shared_ptr<const std::vector<uint64_t>> ruins_;                    // under plotMutex_
    std::shared_ptr<const Plots> plots_;                                    // under plotMutex_
    mutable std::mutex plotMutex_;
    std::atomic<int> day_ = 100000;
    std::atomic<uint8_t> quarter_ = 255;
    float share(int from, int to) const;
    struct Leaf {
        uint16_t height[kHeightN * kHeightN];
        std::vector<uint8_t> pair, frac;
        int n = 0;                              // cover cells along the side, without the border
    };
    struct Segment { int32_t x0, y0, x1, y1; uint8_t kind, rank; uint16_t one = 0, other = 0; };     // one, other: of a border, the areas it parts. A Rail with one = 1 is partly in a tunnel: what is seen of it follows as kSeen
    static constexpr uint8_t kSeen = kLineKinds + 2;
    const Entry* find(int level, int64_t x, int64_t y) const;
    const Entry* coarser(int level, int64_t x, int64_t y) const;
    void finer(const Entry* e, int level, int64_t x, int64_t y, Leaf& out) const;
    struct Course { std::vector<double> xy; double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18; };
    std::vector<Course> dryBeds_;                               // of rivers that ran elsewhere on the day of `linesOf`
    struct Flood { double x0 = 0, y0 = 0, cell = 1; int w = 0, h = 0, season = 0; std::vector<uint8_t> wet; };        // wet: from 96 on marsh, from 128 on water
    std::vector<Flood> floods_;
    void turnRivers(const Entry* e, Leaf& o) const;
    // Railways in tunnels: europe's rail-tunnels.lin, asia-tunnels.lin (tools/map/tunnels.cpp). They stay railways to the war, but nothing of them is drawn or dug. By cells of 256 m: pieces x0 y0 x1 y1, metres.
    std::unordered_map<uint64_t, std::vector<std::array<float, 4>>> tunnels_;
    void openTunnels(const std::string& path);
    bool sunk(double x, double y, double dx, double dy) const;                                          // does a railway through here in this direction run under ground
    void sink(Chunk& c) const;
    bool mixed_ = false;                                        // the terrain is finer in some blocks than in others: a further chart's
    const Entry* above(int64_t x, int64_t y) const;             // a finest tile that is stored one level coarser only: that one
    void decode(const Entry* e, Leaf& out) const;
    std::shared_ptr<const Leaf> leafAt(int64_t x, int64_t y) const;
    void stored(const Entry* e, int level, uint32_t x, uint32_t y, Tile& out);
    void generated(int level, uint32_t x, uint32_t y, Tile& out);
    uint16_t bankOf(const Line& l, size_t i) const;
    void drawLines(int level, uint32_t x, uint32_t y, Tile& out) const;
    void shapeLand(int level, uint32_t x, uint32_t y, Tile& out) const;
    // Calls f(line, width of its square's overlap) for every line of europe.net that may come within `reach` of the box.
    template <class F> void netLines(int level, double x0, double y0, double x1, double y1, double reach, F f) const;
    void raiseWoods(int level, uint32_t x, uint32_t y, Tile& out) const;
    void placeThings(int level, uint32_t x, uint32_t y, Tile& out, const Plots* plots, const std::vector<uint64_t>* ruins) const;
    void readLines(Reader& r, int32_t shift = 0);                           // shift: decimetres east, for a further chart's place on the table
    bool readVectors(const std::string& path, std::string& error);
    void openNet(const std::string& path);
    void openLand(const std::string& path);
    void openForts(const std::string& path);
    void openWorks(const std::string& path);
    void openBases(const std::string& path);
    void openRegions(const std::string& path);
    void openAreas(const std::string& path, const std::string& table);
    void openEarlier(const std::string& path);
    // How a quarter of a city was built (data/map/cores.tsv): an ellipse; the last that holds a place counts.
    struct Core { enum Kind : uint8_t { Old, Inner, Rows, Works, Villas, Square } kind = Inner; double x = 0, y = 0; float length = 0, width = 0, turn = 0, grid = NAN; int region = -1; };     // half its length and width; grid: of the streets, where the map has none; region: whose houses, -1 those of the place
    struct Front { float x, y, turn, wide, room; Core::Kind kind; bool corner; uint32_t dice; };       // middle of a house front, the house to its left (of a corner house: its own middle); metres of street, and to the street behind
    std::vector<Core> cores_;
    void openCores(const std::string& path);
    size_t ruled_ = 0;                                                          // the first of cores_ are round hearts by rule, not rows of the table
    // Streets by rule for towns that have none: src/map/laid.cpp.
    struct Laid { double x, y, ox, oy, reach, old, turn = 0; bool turned = false; uint32_t people, seed; };       // the town, its old town, how far each goes
    std::vector<Laid> laidTowns_;
    void openPlans(const std::string& path);
    std::shared_ptr<const Chunk> laid(int64_t x, int64_t y) const;
    bool later(double x, double y) const;
    mutable std::mutex laidMutex_;
    mutable std::unordered_map<uint64_t, std::shared_ptr<const Chunk>> laidCache_;
    void readCores(const std::string& all, std::vector<Core>& to);
    std::vector<Core> seenCores_;                                               // data/map/cores_seen.tsv: for the picture alone
    std::vector<const Core*> coresSeen(double x0, double y0, double x1, double y1) const;
    void openCityHouses(const std::string& path);
    std::vector<const Core*> coresIn(double x0, double y0, double x1, double y1) const;
    static const Core* coreAt(const std::vector<const Core*>& near, double x, double y);
    void pave(int level, double x0, double y0, Tile& t, Cover as) const;
    void workGround(int level, double x0, double y0, Tile& t) const;        // the trodden ground of works that are begun: for the picture, so in load() and not in bare()
    std::vector<Front> fronts(double x0, double y0, double size, const std::vector<const Core*>& near) const;
    void openHarbours(const std::string& path);
    // The quays of rivers in a paved city: src/map/banks.cpp.
    struct Banks;
    struct Bank { struct Point { double x, y; float left, right, z; }; std::vector<Point> points; };
    std::shared_ptr<const std::vector<Bank>> chunkBanks(int64_t x, int64_t y) const;
    mutable std::mutex bankMutex_;
    mutable std::unordered_map<uint64_t, std::shared_ptr<const std::vector<Bank>>> bankCache_;
    struct Piece { double x, y; float turn, z; uint32_t dice; };                // the middle of a piece of wall 12 m long and 12 deep, the water towards its -y; z: its paving
    std::unique_ptr<Banks> banks(double X, double Y, double size, double g) const;
    void shapeBanks(int level, double X, double Y, Tile& t) const;
    std::vector<Piece> embankments(double X, double Y, double size) const;
    int wall_[2] = {-1, -1};                                                    // Embankment_1 and _2 among fixtureModels
    void openStreets(const std::string& path);
    void mend(int level, double x0, double y0, Chunk& c) const;             // puts mends_ into a square of europe.net
    // Clear: `line` is a polygon. Gone: its width is to either side. Span: a road and its bridge. Rails: a railway bridge that stands already; its rails are brought up to `deck`
    struct Mend { enum What : uint8_t { Clear, Gone, New, Span, Rails } what = New; Line line; float deck = 0; double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18; };
    std::vector<Mend> mends_;
    std::vector<Landmark> spans_;                                           // the bridges among them; `clear` is the deck's height, 0 as the banks are, `depth` 1 for a railway's, `height` 1 for one of timber
    void openDepth(const std::string& path);
    void openShores(const std::string& path);
    int shoreAt(double x, double y) const;                                  // the cover that data/map/shores_1939.tsv gives there; -1: as it is
    void shapeShores(int level, double x0, double y0, Tile& t) const;
    bool patchAt(int as, double x, double y) const;                         // inside one of that kind
    enum : int { kOpenSea = 100, kRiverPort };                              // more kinds than covers
    struct Patch { int as; std::vector<double> xy; double x0, y0, x1, y1; };
    std::vector<Patch> patches_;
    bool atSea(const Line& l, size_t i) const;                              // a wide river's line that runs on where there is only sea
    void shapeHarbours(int level, double X, double Y, Tile& t) const;
    double fromQuay(double x, double y, double far) const;                  // metres inland of the nearest quay, below 0 in the water before it; `far` if there is none nearer
    bool inHarbour(double x, double y) const;                               // in the water along a quay or a mole of the table
    float seaDepth(double x, double y) const;
    static float riverDepth(float width);
    static float distance(const Line& l, double x, double y);
    struct Shore { std::vector<double> xy; bool quay; double x0, y0, x1, y1; };             // a line of quay, the land on its left; or a mole
    std::vector<Shore> shores_;
    std::vector<uint8_t> deep_;                                             // by square of the sea: see tools/map/depth.py
    uint32_t deepSide_ = 0;
    struct Earlier { uint32_t place; uint8_t area; std::string then, now; };
    std::vector<Earlier> earlier_;                                          // names of places on land that changed hands: its first owner's, and those of 1939
    void addLine(uint8_t kind, uint8_t rank, const std::vector<int32_t>& pts, uint16_t one, uint16_t other);
    std::vector<uint8_t> area_;                                             // by kilometre; empty without europe.areas
    std::shared_ptr<const std::vector<uint8_t>> holders_;                   // owner by area, for the borders; under areaMutex_
    std::shared_ptr<const std::vector<uint16_t>> parts_;                    // of a further chart: owner and holder by the globe's areas; under areaMutex_
    struct Run { uint16_t x, area; };
    std::vector<Run> runs_;                                                 // those areas, by kilometre: each row as pieces of one area
    std::vector<uint32_t> rows_;                                            // where each row begins in it, and the end
    std::vector<uint8_t> number_;                                           // of a country here, by realm
    std::vector<std::pair<uint16_t, uint16_t>> taken_;
    std::vector<Square> squares_;                                           // by row and column
    void colour(uint32_t col, uint32_t row, uint16_t holder);
    uint32_t changed_[2] = {};
    mutable std::mutex areaMutex_;
    std::atomic<uint32_t> ownerChanges_ = 0;
    static constexpr int kRenewed = 10;                                     // finer tiles have the number of theirs of this level, 8 km wide
    std::vector<std::atomic<uint32_t>> renewed_ = std::vector<std::atomic<uint32_t>>(((size_t(1) << 2 * (kRenewed + 1)) - 1) / 3);         // level by level, row by row
    void renew(double x0, double y0, double x1, double y1);                 // the tiles that show this box, of every level; to be called when the change has been made
    struct Dated { uint8_t opened; double x0, y0, x1, y1; };
    mutable std::vector<Dated> dated_;                                      // the roads with an opening day that any tile can have shown: those of the squares read. Under netMutex_
    mutable std::vector<uint64_t> datedOf_;                                 // from these squares
    void openLandmarks(const std::string& path);
    void openBorderTowns(const std::string& path);              // towns the map has put on the wrong side of a border
    mutable std::mutex yardMutex_;
    mutable std::unordered_map<std::string, std::vector<WorkYard>> yards_;  // by Work::id
    std::shared_ptr<const Chunk> chunk(int level, int64_t x, int64_t y) const;     // never null
    template <class F> void chunks(double x0, double y0, double x1, double y1, F f) const;

    std::unique_ptr<Source> file_;
    // The land south of Europe on the same plane, in a file of its own that a player may leave out (south.map, 64 m fine). Its tiles go before those of
    // europe.map: above the blocks of 128 km they hold both.
    std::unique_ptr<Source> southFile_;
    std::vector<uint8_t> southIndex_;
    const Entry* south_ = nullptr;
    uint32_t southCount_ = 0;
    std::vector<uint8_t> index_;                // holds the entries if the file is not in memory
    const Entry* entries_ = nullptr;
    uint32_t count_ = 0;
    int leaf_ = kLeaf;
    uint64_t sum_ = 0, terrain_ = 0;
    void add(const void* data, size_t bytes);       // to sum_

    struct Net { std::unique_ptr<Source> file; std::vector<uint8_t> index; const NetEntry* entries = nullptr; uint32_t count = 0; } net_;
    mutable std::mutex netMutex_;
    mutable std::list<uint64_t> netOrder_;
    mutable std::vector<uint64_t> netComing_;           // being read
    mutable std::condition_variable netCame_;
    mutable std::unordered_map<uint64_t, std::pair<std::shared_ptr<const Chunk>, std::list<uint64_t>::iterator>> netCache_;
    std::vector<Line> rails_;
    bool openChart(const std::string& vectors, std::string& error);         // a further chart of the world, all from its own files and data/world
    void openSouth(const std::string& dir);     // the land between 20 and 34 N: whose it is, by the globe's table; borders, railways, roads, ports and airfields by data/world
    void southTowns();                          // before the places are sorted
    std::vector<uint8_t> southern_;             // countries that hold land there
    Bridge shape(const Chunk& c, const Crossing& o) const;
    bool spanned(double x, double y, double ux, double uy) const;      // water, or the deck of a bridge in direction u with water on both sides
    std::shared_ptr<const std::vector<Bridge>> chunkBridges(int64_t x, int64_t y) const;   // in one square, all as if whole
    void approaches(double x0, double y0, double cell, const std::vector<std::shared_ptr<const Chunk>>& near, int64_t cx0, int64_t cy0, int64_t cx1, int64_t cy1, Tile& t) const;
    mutable std::mutex bridgeMutex_;
    mutable std::unordered_map<uint64_t, std::shared_ptr<const std::vector<Bridge>>> bridgeCache_;
    std::map<uint64_t, BridgeState> bridgeStates_;
    std::atomic<uint32_t> bridgeChanges_ = 0;

    mutable std::mutex mutex_;
    mutable std::list<uint64_t> order_;
    mutable std::unordered_map<uint64_t, std::pair<std::shared_ptr<const Leaf>, std::list<uint64_t>::iterator>> cache_;

    // Line segments by square, thinned out for the coarse levels.
    struct Detail { int level; double thin; std::vector<std::vector<Segment>> squares; };
    Detail detail_[3] = {{8, 0, {}}, {5, 150, {}}, {2, 1500, {}}};
};

// The planes the land is drawn on: each the same square of 8,192 km, Lambert's equal-area projection centred there, `east` metres added to x so that all of its land lies in the square.
struct Chart { const char* name; double lat, lon, east; };
inline constexpr int kCharts = 2;
extern const Chart charts[kCharts];                             // [0] Europe
int chart();                                                    // the one that stands alone, for tools and --chart; 0: Europe, or the charts that are open together
bool useChart(const std::string& name);                         // before anything is projected or opened; false: no such chart
// Which charts lie on the table together. Until Asia's is opened there is none but Europe's, and every place on earth is on its plane, as it always was.
void openCharts(int many);
int openCharts();
// Whose a place is: every place belongs to one chart. The line runs from the Arabian Sea along 60 E, and north of 34 N, where Europe's land goes on a little, along 62 E.
int whose(double lon, double lat);
// Longitude and latitude (degrees) to metres on the table and back: on that chart, on the one whose the place is, and by x.
void project(int chart, double lon, double lat, double& x, double& y);
void project(double lon, double lat, double& x, double& y);
void unproject(double x, double y, double& lon, double& lat);

}  // namespace map
