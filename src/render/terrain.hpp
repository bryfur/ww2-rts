// Draws the land: picks tiles by distance, streams them in, draws ground, trees and houses.
#pragma once
#include "bridges.hpp"
#include "globe.hpp"
#include "gpu.hpp"
#include "models.hpp"
#include "shapes.hpp"
#include "trodden.hpp"
#include "view.hpp"
#include "map/weather.hpp"
#include "physics/earth.hpp"
#include "map/world.hpp"
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <unordered_map>

struct FrameData {                      // matches `frame` in shaders/common.glsl
    Mat4 viewProj, invViewProj;
    Vec3 sun; float time;
    float screen[2]; float pixel, dist;
    float camZ, exag, fog, tint;
    float reach13, shade, shadeTexel, margin;
    Mat4 sunView;
    Vec3 sunlit; float snow;
    Vec3 skylit; float wet;
    Vec3 zenith; float cloud;
    Vec3 horizon; float rain;
    float eye[2], drift[2];
    float season;                       // the month and how far it has gone: 8.5 is the middle of August
    float mist, mistZ, mistDeep;
    float earth[physics::Earth::kLevels][4];
    float wind[2], night[2];
    float globe[4];
    float sheet[4];                     // degrees: how far south Europe's chart goes, and its western edge there; the number of the chart that is drawn
};

class Terrain {
public:
    void init(Gpu& gpu, map::World& world, Format colour, Format depth, int samples);
    // Houses and trees from the file of models, where it has them. Before the first prepare().
    void plant(render::Models* m, const render::Planting* p) { models_ = m, planting_[chart_] = p, bridges_.made = [m](const std::string& name) { return m->find(name) >= 0; }; }
    void plant(int chart, std::shared_ptr<const render::Planting> p);              // a further chart's own: its regions have other numbers
    const render::Planting* planting() const { return planting_[0]; }
    // What the war has done to houses and trees: `worn` changes the things of a tile of level map::kThings in place, never
    // how many there are or their order. Before the first prepare(); then reworn() for a tile (y << 32 | x) in which something changed.
    std::function<void(uint32_t x, uint32_t y, std::vector<map::Thing>&)> worn;
    void reworn(uint64_t tile);
    // What is dug and blown out of the ground: whoever knows of craters and trenches puts them in, and may ask after them. The rest is done here.
    physics::Earth earth;
    Bridges& bridges() { return bridges_; }         // for one that falls while somebody looks
    render::Globe globe;                            // the earth round the chart, if there is a file of it: globe.start(FILE) before init()
    bool patient = false;                           // the sheets are finished before the picture is
    void shutdown();
    ~Terrain() { shutdown(); }
    // Chooses tiles and copies newly loaded ones to the GPU. Call before rendering starts.
    void prepare(const Camera& cam, float width, float height, float share, double time, double dt);
    // Its own pass, before the main one, and the land itself inside the main pass. `more` adds to the same pass.
    void shadows(const std::function<void()>& more = {});
    void draw(const std::function<void()>& more = {});
    // New owners for a rectangle of the kilometre grid, rows from the south. Call between frames' passes, as in Layer::update.
    void own(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint8_t* cells, int chart = 0);
    // A further chart of the world, once its files are open: it is drawn whenever the camera is on it. Its sheets are put on the card when that happens first.
    void join(std::shared_ptr<map::World> world);
    void turn(double x);                            // to the chart with this place: prepare() does it; for whoever sets the weather first
    int chart() const { return chart_; }            // the one that is drawn: that of the camera, as of the last prepare()
    Textures land() const { return sheets_[chart_].set; }         // the set of shaders/land.glsl: the shadow map is in it
    Textures sunless() const { return sunless_; }   // for the sun's own pass, where the shadow map may not be bound: the heights, and what is dug, at binding 1
    float landAt(double x, double y) const;         // the same without what is dug: for whoever adds dugBy() of shaders/land.glsl on the graphics card
    const Bridges& bridges() const { return bridges_; }
    bool standing(double x, double y) const;        // the things of the tile there are in this picture
    float groundAt(double x, double y) const;       // metres; the very surface that is drawn, of the finest tile loaded there, and what is dug in it
    // Where the finest tile loaded at a place lies in the land's textures: its layer, south-west corner on the map and side, metres.
    struct Under { uint32_t layer = 0; double x = 0, y = 0; float size = 0; };
    bool under(double x, double y, Under& u) const;
    bool settled() const { return pending_ == 0 && fading_ == 0 && (globe.settled() || !globe.there()) && bridges_.settled() && (frame.dist > 9000 || earth.done()); }     // everything wanted is in

    FrameData frame{};
    render::Trodden trodden;                        // what has been driven or dug over close to the eye
    struct Stats { int tiles = 0, resident = 0, pending = 0, things = 0, uploads = 0; } stats;
    float tint = 0;                                 // 1: the colours of the countries lie on the land
    bool going = false;                             // instead of them the ground as an army finds it: firm, soft, mud, frozen, snow
    // Other colours for the countries, by id as 0xAABBGGRR, and laid on thicker: a picture of something else than whose land it is. Empty: their own.
    void lands(const std::vector<uint32_t>& colours);
    void repaint();                                             // the list of countries has changed
    // Which countries keep their lamps covered at night, by id: every one that is at war did.
    void blackout(const std::vector<uint8_t>& dark);
    // The hour and the weather where the camera looks; set before prepare(). As it stands: a fair afternoon.
    map::Sky sky;
    bool fair = true;                               // ignore it and draw that afternoon
    // Snow, mud, frost and rain for the whole map, from a weather and an hour. Call outside a pass; does work once an hour of war.
    void skies(const map::Weather& w, double hours);
    // Morning mist, set by whoever knows of any: see `frame` in shaders/common.glsl. floor: metres above the sea.
    struct { float much = 0, floor = 0, deep = 22; } mist;
    bool margin = true;                             // the map ends in a frame and bare paper; false: something else draws what lies beyond it
    float hazy = 1;                                 // how far one sees, of the usual
    struct { Vec3 sun{1, 1, 1}, sky{1, 1, 1}, far_{1, 1, 1}, above{1, 1, 1}; } cast;        // the light of a picture that is composed (the title), times the hour's
    float season = 8.98f;                           // see FrameData; with `fair`, the end of August

private:
    static constexpr int kSide = 65;    // vertices along a tile, as shaders/terrain.vert has them
    static constexpr int kCoarse = 4;   // meshes of a tile: all its corners, every second, fourth, eighth
    static constexpr float kAstray[3] = {0.6f, 1.5f, 4.0f};     // pixels: how far a coarser mesh may be from the land at its worst place: near by, where men stand on it; where houses do; and beyond
    struct Slot {
        uint64_t key = ~0ull;
        uint64_t used = 0;
        double born = 0;
        float lo = 0, hi = 0;
        bool sea = false, town = false;        // town: of a tile one coarser than those with houses, a twelfth of it is built on
        uint32_t count[map::kThingKinds] = {};
        uint32_t made = 0;              // World::changes() when it was made
        int things = -1;                // slot in the thing buffer
        bool bare = false;              // it has houses and trees, and there was no slot for them
        std::vector<map::Thing> kept, shown;        // as the map has them, and as the buffer does, if anything may wear them
        render::Planted planted;        // those of them drawn as models from Blender
        float ground[kSide * kSide];    // the heights of its mesh, for the CPU
        float steep = 0;                // metres a metre, where its mesh is steepest
        float off[kCoarse - 1] = {};    // metres, at most, between the land and its mesh of every second, fourth, eighth corner
    };
    struct Gone { uint32_t made; uint64_t key; std::unique_ptr<map::Tile> tile; render::Planted planted; };
    struct Drawn {                      // matches Tile in shaders/common.glsl
        float origin[2]; float size, reach;
        int32_t world[2];
        uint32_t layer, parent;
        float parentOffset[2]; float fade; uint32_t level;
        uint32_t roofs[4];              // of a city with houses of its own: tile and slate, sRGB, the share of tile in the first's highest byte; its walls; 1 if there is one, from the second bit on which cut of the shader is enough for it; from the fifth how coarse its mesh is; the ninth: it throws shadows
    };
    struct ThingDraw { int slot; float x, y, size, fade, dist, z0, z1, reach; };
    void visit(int level, uint32_t x, uint32_t y, int parent);
    void want(int level, uint32_t x, uint32_t y, float dist);
    void upload(double time);
    void fill(int slot, Gone& g);                   // a tile, whole, into its slot
    void light(const Camera& cam, double dt);
    void work();
    void drawThings(const Pipeline& p, Textures land, float farthest);
    void drawGround(bool sun, Textures land, int finerThan, int part = 0);        // part 1: those wholly on the chart, 2: those at its rim
    void dig(const Camera& cam);
    static bool beyond(const Camera& cam, double aspect);
    bool outside(float x0, float y0, float x1, float y1, float z0, float z1) const;
    float distance(float x0, float y0, float x1, float y1, float z0, float z1) const;

    static constexpr uint32_t kShadow = 4096;
    static constexpr int kSlots = 640,     // for tiles, or as many as the card has layers
         kThingSlots = 112, kThingMax = int(map::kThingMost);
    Gpu* gpu_ = nullptr;
    map::World* world_ = nullptr;                   // the one of the chart that is drawn
    std::shared_ptr<map::World> worlds_[map::kCharts];         // under mutex_ for whoever reads tiles
    int chart_ = 0;
    bool away_ = false;                             // the camera is on a chart whose files are not open: the globe alone is there
    struct Sheet { Image owners, lands; Buffer countries; Textures set; uint32_t seen = 0; };       // seen: World::ownerChanges() it stands at
    Sheet sheets_[map::kCharts];
    void sheet(map::World& world);
    Bridges bridges_;
    render::Models* models_ = nullptr;
    const render::Planting* planting_[map::kCharts] = {};      // under mutex_ for whoever reads tiles
    std::shared_ptr<const render::Planting> further_;
    std::vector<render::Models::ThingTile> plots_;
    Image digs_, soils_;
    // Tiles of the finest level with holes near the camera: their squares with holes are left out of the mesh and drawn in many pieces.
    static constexpr int kCuts = 24, kPieces[4] = {32, 16, 8, 4};
    struct Cut { uint64_t key = ~0ull; uint32_t count = 0, changes = 0; uint64_t used = 0; uint8_t pieces[64] = {}; std::vector<uint16_t> squares; };       // pieces: by 8 x 8 squares; squares: row * 64 + column
    Cut cuts_[kCuts];
    std::vector<int> cut_;                          // the first of drawn_ are cut: by which
    std::vector<uint32_t> squares_[4];              // as in shaders/terrain_dug.vert, by pieces
    Buffer cutIndex_, pieceIndex_;
    uint32_t pieceCount_[4] = {}, pieceFirst_[4] = {};
    Pipeline dugShadow_;
    Image heights_, covers_, lines_, marks_, skies_, noise_, shadow_;
    Buffer things_, meshes_, index_;
    std::vector<uint32_t> palette_;                 // as last given
    void tables();                                  // colours and lamps of the countries, onto the card
    std::vector<uint8_t> dark_;
    ShapeRange mesh_[map::kThingKinds][2];
    uint32_t indexCount_ = 0;
    struct { uint32_t first = 0, count = 0; } wholes_[kCoarse];      // in the index: a whole tile, by coarseness
    Textures sunless_;
    // The ground's shader for one chart, cut to what can show at a distance. ground, over: everything; pixels wider than 2.8 metres; wider than 20.
    struct Ground { Pipeline near, nearDug, dug, ground[3], over[3]; } grounds_[2];       // Europe, Asia
    void grounds(int chart);
    Format colour_{}, depth_{};
    int samples_ = 1;
    Pipeline thing_, sky_, rain_, groundShadow_, thingShadow_;

    std::vector<Slot> slots_;
    std::unordered_map<uint64_t, int> resident_;
    int thingOwner_[kThingSlots];
    double camX_ = 0, camY_ = 0, camZ_ = 0, now_ = 0;
    float reach_[map::kFinest + 2];
    static constexpr float kHouses = 5000;          // metres: so far off the houses of a town are drawn at least, however few pixels the picture has; elsewhere, and trees, as far as reach13
    float houses_ = 0;
    float planes_[5][4];
    uint64_t tick_ = 0;
    int pending_ = 0, fading_ = 0;
    int64_t skyHour_ = INT64_MIN;
    const void* skyOf_ = nullptr;
    double drift_[2] = {};
    float hollow_ = -500;                           // metres above the sea: where a morning's mist lies
    std::vector<Drawn> drawn_;
    uint32_t rim_ = 0;                              // how many of them, the last ones, reach beyond the chart or fade
    static constexpr int kBlocks = 8;               // a side: the squares of a tile's mesh lie in the index by blocks
    uint32_t block_[kBlocks * kBlocks + 1] = {};    // where each begins
    struct Run { uint32_t tile, first, count; };    // of a tile at the rim, counted from the first of them
    std::vector<Run> inner_, outer_;                // blocks wholly on the chart; blocks that fade. Those beyond it are not drawn
    std::vector<ThingDraw> thingDraws_;
    std::vector<std::pair<float, uint64_t>> wanted_;

    std::vector<std::thread> workers_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::vector<std::pair<float, uint64_t>> queue_;                 // nearest last
    std::vector<uint64_t> busy_;
    std::deque<Gone> done_;
    std::vector<std::unique_ptr<map::Tile>> spare_;
    bool stop_ = false;
};
