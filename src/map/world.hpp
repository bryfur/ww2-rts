// The map as the rest of the game sees it: terrain tiles at any level, lines, places, countries.
#pragma once
#include "codec.hpp"
#include "land.hpp"
#include "net.hpp"
#include "source.hpp"
#include <atomic>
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
enum ThingKind : uint8_t { Spruce, Pine, Broadleaf, Birch, Poplar, Olive, Bush, Wall,
                           Cottage, Barn, TownHouse, Tenement, Church, EastChurch, Factory, Windmill, Castle, Bunker, kThingKinds };
constexpr size_t kThingMost = 26000;    // per tile

struct Reader;
struct Thing {                          // 16 bytes, read as is by the shaders
    uint16_t x, y;                      // position in the tile, 0..65535
    float z;                            // ground height, metres
    uint8_t scale, turn, tint, kind;    // scale in 1/128; 256 turns to the circle; ThingKind
    uint8_t region = 0;                 // index into World::regions: which models are built there
    uint8_t variant = 0;                // any number: which of the models of that kind and region, modulo how many there are
    uint8_t state = 0;                  // bit 0: a ruin (nobody sets it yet)
    uint8_t style = 0;                  // Style, for the colours of the shapes in src/render/shapes.cpp
};
static_assert(sizeof(Thing) == 16);

inline ThingKind kindOf(const Thing& t) { return ThingKind(t.kind); }
struct Footprint { float x, y; };       // whole length and width on the ground at scale 1, metres, along the shape's own axes
// What a shape in src/render/shapes.cpp covers; {0, 0} for trees and hedges, which only have a trunk.
constexpr Footprint footprint(ThingKind k) {
    constexpr Footprint f[kThingKinds] = {{}, {}, {}, {}, {}, {}, {}, {5.2f, 0.7f}, {11.5f, 7}, {17, 9}, {12.3f, 10}, {15.8f, 13}, {38, 17}, {27, 14}, {50, 28}, {8, 8}, {38, 32}, {11.2f, 8.8f}};
    return f[k];
}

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

struct Country { uint8_t id, r, g, b; float x, y, reach; std::string name; };
struct Place { float x, y; uint32_t people; uint8_t rank, capital, owner; std::string name; };

// Fortifications of 1939 (data/map/forts.tsv, read from forts.tsv next to europe.vec).
struct Fort {
    enum Kind : uint8_t { Line, Area, Work } kind = Line;
    enum State : uint8_t { Ready, Partly, Disarmed, Old } state = Ready;
    std::string name, nation;
    float width = 1;                    // depth of a line, or radius of an area, km
    float strength = 0;                 // concrete works to the kilometre of line, or in the area
    float doubt = 1;                    // how far the position may be out, km
    std::vector<double> xy;             // map metres
};

// How people build, by region (data/map/regions.tsv). `stems` are the names under which its models go, best first: a
// cottage of this region is Cottage_<stem>_1, _2, ...; the next stem is taken where the first has none.
struct Region {
    std::string name;
    std::vector<std::string> stems;
    std::vector<uint8_t> countries;     // of 1 September 1939; empty: any
    double west = -180, south = -90, east = 180, north = 90;
    float above = -1000;                // the country around is at least this high, metres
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
    float tonnes = 0;                   // the heaviest vehicle it carries when whole
    float carries() const { return state <= BridgeState::Prepared ? tonnes : state == BridgeState::Damaged ? 2.0f : state == BridgeState::Military ? 16.0f : 0.0f; }
};

// Real works and coalfields of 1939 (data/nation/works.tsv; its columns are explained there).
struct Work {
    enum Kind : uint8_t { Mines, OreMines, Steelworks, Synthetic, Refinery, Buna, Smelters, Powder, Floor, kKinds } kind = Floor;     // the columns of data/nation/regions.tsv
    std::string id, name, makes, region, nation;
    double x = 0, y = 0;                // map metres
    int share = 0;                      // thousandths of what its region (or, without one, its nation) has of this kind
    uint8_t output = 100, damage = 0;   // per cent; set by whoever runs the economy, drawn as smoke and ruins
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
    bool open(const std::string& terrain, const std::string& vectors, std::string& error);
    void load(int level, uint32_t x, uint32_t y, Tile& out);     // any thread
    void bare(int level, uint32_t x, uint32_t y, Tile& out);     // ground and cover only, rivers cut in: no lines, trees or raised woods
    std::vector<double> rail(double x0, double y0, double x1, double y1) const;     // segments near a box: x y x y, metres
    int leaf() const { return leaf_; }
    uint64_t sum() const { return sum_; }                       // of the tables of all files that shape the land: another map, another number
    std::string folder;                                         // where its files lie, with the slash

    // What the battle and the campaign may ask about the ground. Any thread. All in map metres; whole lines come cut at
    // 8 km squares, each piece with the `id` of its line. Empty when europe.net is missing.
    std::vector<Line> roads(double x0, double y0, double x1, double y1, RoadClass least = RoadClass::Track) const;      // pieces that touch the box
    std::vector<Line> rivers(double x0, double y0, double x1, double y1, float narrowest = 0) const;
    std::vector<Line> railBeds(double x0, double y0, double x1, double y1) const;    // with z: above height() the line runs on a bank, below it in a cutting
    std::vector<Crossing> crossings(double x0, double y0, double x1, double y1) const;      // bridges, fords, level crossings in the box
    // Bridges, their state included. The battle and the campaign set states here for the map to show; whoever keeps the
    // war saves bridgeStates() and gives it back. Slabs over brooks (under 6 m) are bridges too: ask for `shortest` to skip them.
    std::vector<Bridge> bridges(double x0, double y0, double x1, double y1, float shortest = 0) const;
    bool bridge(uint64_t id, Bridge& out) const;
    void setBridge(uint64_t id, BridgeState s);
    std::vector<std::pair<uint64_t, BridgeState>> bridgeStates() const;                    // all that are not whole, by id
    void setBridgeStates(const std::vector<std::pair<uint64_t, BridgeState>>& all);         // replaces every state
    uint32_t bridgeChanges() const { return bridgeChanges_; }                               // goes up with every change
    void setWork(size_t index, int output, int damage);                                     // of works[index]; bridgeChanges() goes up too
    std::vector<Site> sites(double x0, double y0, double x1, double y1) const;              // churches, mills, villages, ...
    float height(double x, double y) const;                                    // metres, from the stored heights
    Cover cover(double x, double y) const;                                     // the main class there, from the stored cover
    std::vector<Line> rails() const;                                        // every railway, whole
    bool hasNet() const { return net_.count > 0; }

    Look look(double x, double y) const;                                    // building style, field layout, trees; from europe.land

    uint8_t region(double x, double y) const;                               // index into regions; 0 where nothing fits

    std::vector<Region> regions;                                            // in the file's order; the first that fits a place is its region
    std::vector<Country> countries;
    std::vector<Place> places;                  // most important first
    std::vector<uint8_t> owner;                 // country id per kilometre
    uint32_t ownerSide = 0;
    std::vector<Fort> forts;
    std::vector<Base> bases;
    std::vector<Work> works;                    // change them only through setWork()
    std::vector<uint8_t> land;                  // two layers, Look::bits then Look::conifer
    uint32_t landSide = 0;

private:
    struct Leaf {
        uint16_t height[kHeightN * kHeightN];
        std::vector<uint8_t> pair, frac;
        int n = 0;                              // cover cells along the side, without the border
    };
    struct Segment { int32_t x0, y0, x1, y1; uint8_t kind, rank; };
    const Entry* find(int level, int64_t x, int64_t y) const;
    void decode(const Entry* e, Leaf& out) const;
    std::shared_ptr<const Leaf> leafAt(int64_t x, int64_t y) const;
    void stored(const Entry* e, int level, uint32_t x, uint32_t y, Tile& out);
    void generated(int level, uint32_t x, uint32_t y, Tile& out);
    void drawLines(int level, uint32_t x, uint32_t y, Tile& out) const;
    void shapeLand(int level, uint32_t x, uint32_t y, Tile& out) const;
    // Calls f(line, width of its square's overlap) for every line of europe.net that may come within `reach` of the box.
    template <class F> void netLines(int level, double x0, double y0, double x1, double y1, double reach, F f) const;
    void raiseWoods(int level, uint32_t x, uint32_t y, Tile& out) const;
    void placeThings(int level, uint32_t x, uint32_t y, Tile& out) const;
    void readLines(Reader& r);
    bool readVectors(const std::string& path, std::string& error);
    void openNet(const std::string& path);
    void openLand(const std::string& path);
    void openForts(const std::string& path);
    void openWorks(const std::string& path);
    void openBases(const std::string& path);
    void openRegions(const std::string& path);
    std::shared_ptr<const Chunk> chunk(int level, int64_t x, int64_t y) const;     // never null
    template <class F> void chunks(double x0, double y0, double x1, double y1, F f) const;

    std::unique_ptr<Source> file_;
    std::vector<uint8_t> index_;                // holds the entries if the file is not in memory
    const Entry* entries_ = nullptr;
    uint32_t count_ = 0;
    int leaf_ = kLeaf;
    uint64_t sum_ = 0;
    void add(const void* data, size_t bytes);       // to sum_

    struct Net { std::unique_ptr<Source> file; std::vector<uint8_t> index; const NetEntry* entries = nullptr; uint32_t count = 0; } net_;
    mutable std::mutex netMutex_;
    mutable std::list<uint64_t> netOrder_;
    mutable std::unordered_map<uint64_t, std::pair<std::shared_ptr<const Chunk>, std::list<uint64_t>::iterator>> netCache_;
    std::vector<Line> rails_;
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

// Longitude and latitude (degrees) to map metres and back.
void project(double lon, double lat, double& x, double& y);
void unproject(double x, double y, double& lon, double& lat);

}  // namespace map
