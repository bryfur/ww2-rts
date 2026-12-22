// Draws the models made in Blender: a whole tank, turret, wheels and all, is one instance, and its parts move in the vertex
// shader. Everything of one model at one level of detail goes to the graphics card as one draw. Without a file of models, find()
// says -1 to everything and nothing here draws.
#pragma once
#include "gpu.hpp"
#include "pack.hpp"
#include "planting.hpp"
#include "view.hpp"
#include <condition_variable>
#include <mutex>
#include <span>
#include <thread>
#include <vector>

namespace render {

class Models {
public:
    struct Instance {                   // matches Instance in shaders/models.glsl
        Vec3 at; float yaw;             // metres from the eye; 0 looks east, to the left
        uint32_t up = 0;                // the ground's lean, two snorm16
        float scale = 1;
        uint32_t tint = 0x00808080;     // colours all of it: 0x80 a channel leaves it as it is; the highest byte takes the colour out
        uint32_t paint = 0x00808080;    // the same, only where the model may be recoloured
        uint32_t pose = 0;              // for a skeleton: step, step, share of the second (13, 13, 6 bits); see step(). For anything else how it rides: see rides()
        float roll = 0;                 // metres made, or radians for a propeller
        int16_t aim = 0, pitch = 0;     // of turrets and guns, 32767 is half a circle
        uint8_t recoil = 0, stow = 0, burnt = 0;     // 255: all the way back; on the road; burnt out
        uint8_t use = 0;                // low four bits: dirt of the road, 15 is plastered; high four: hatches, 15 is open
        uint32_t model = 0;
        uint32_t pose2 = 0;             // for a skeleton: a second pose, mixed in by recoil / 255: the fade from one movement to the next; for a ship two lights thrown on her at night: thrown()
        static uint32_t thrown(Vec3 from, float strength);      // 16 bits: from: towards the light; the searchlight in the lower half, star shell and flashes in the upper
        uint32_t lost = 0;              // parts that are not there: Pack::under()
        // A skeleton has no turret, so for it: aim is where chest and head turn to, pitch how far it leans forward, recoil the share of pose2.
    };
    // False with a reason if there are no models. `skip`: leave out so many of the finest texture levels, for small graphics cards.
    // load() reads the shapes and tables and may run on any thread, once; init() waits for nothing if it has. The pages of textures come
    // later, while one plays, whatever stands in the picture first; until its page is there a model shows in plain colours. From a server
    // the shapes come later too, once one plays, and until then nothing is drawn.
    bool load(const std::string& file, std::string& error);
    bool init(Gpu& gpu, const std::string& file, Textures land, Format colour, Format depth, int samples, int skip, std::string& error);
    void shutdown();
    ~Models() { shutdown(); }

    const Pack& pack() const { return pack_; }
    bool settled() const { return missing_ == 0; }     // nothing in the last picture lacked its textures, or its shape
    int find(std::string_view name) const { return pack_.find(name); }
    // A movement (a place in pack().clips) at a moment: phase 0..1 of a round. Blends between the steps.
    uint32_t step(int clip, float phase) const;
    // Of a thing on wheels or tracks: its front wheels turned so far to the left, its body on the springs nose up, left side up (radians) and up (metres).
    static uint32_t rides(float steer, float up, float roll, float rise);

    // Each frame: begin, add whatever stands about, end; then the shadows inside the shadow pass and draw inside the main one.
    void begin(float pixel);                            // radians per pixel
    void add(const Instance& i, float dist, bool broken = false);      // broken: of a house, with holes in it, as many as the low four bits of `use` say
    void end();
    void draw(Textures land, bool sun = false);         // land: Terrain::land(); not bound in the sun's pass
    // The houses and trees of the map: tiles of Things on the graphics card, as Planting::sort left them.
    struct ThingTile { uint32_t first; const Planted* plan; float x, y, size, fade, z0, z1; };      // its first Thing in the buffer; corner and heights from the eye
    struct ThingView { const Buffer& things; Textures land; const float (*planes)[4]; float farthest; bool sun; const float (*light)[4]; float shadow; };        // light: the four sides of the shadow map; shadow: how long that of a tree is
    void things(const ThingView& v, std::span<const ThingTile> tiles);
    // Levels of detail change at these distances for something life-sized on a screen 1080 lines high, times `fine`.
    static constexpr float kReach[3] = {150, 500, 2000};
    float fine = 1;
    struct Stats { int things = 0, triangles = 0, draws = 0, mapTriangles = 0, mapDraws = 0; } stats;

private:
    struct Batch { uint32_t model, level, first, count; bool broken; };
    Pack pack_;
    Gpu* gpu_ = nullptr;
    // Pages of textures on their way: loaders take the one most wanted.
    enum class State : uint8_t { Away, Coming, Here };
    struct Page { uint32_t page; bool good; std::vector<uint8_t> base, surface; uint32_t mip = 0, row = 0; uint64_t at = 0; bool begun = false; };        // how far it has gone up
    void fetch(bool first);                             // a loader; from a server only the first one takes pages that nobody has asked for
    void arrive();                                      // pages go to the graphics card, a piece a frame
    void place(Page& p);                                // a place for it, somebody else's if need be
    struct Near { size_t chunk; std::vector<uint8_t> v, i; };
    std::vector<Near> near_;                            // pieces of the shapes on their way
    // Room for vertices, 100 MB: a card need not take more than 128 MB in one piece. The far levels always stay.
    static constexpr uint64_t kVertices = 5000000;
    uint64_t capacity_ = 0, empty_ = 0, roomy_ = 0;     // in all; not taken; that and what is out of sight
    std::vector<State> chunk_;
    std::vector<int64_t> home_;                        // where the vertices of each piece begin on the card, -1: not there
    std::vector<double> touched_;                       // when each was last drawn
    int nextChunk(bool first) const;
    bool settle(size_t chunk);
    std::vector<uint32_t> lack_, need_;                 // how much of each piece this frame missed; and the last one did
    std::vector<uint16_t> chunkOf_;                     // of each level
    uint32_t level(const Pack::Model& m, uint32_t l, uint32_t many, int32_t& vertex);
    bool bring(bool first);
    void shape();                                       // the shapes go there
    bool here();
    bool readShapes(std::vector<std::vector<uint8_t>>& raw) const;
    std::vector<std::vector<uint8_t>> raw_;             // from load() to init(), or from a loader to arrive(): vertices, indices, poses
    bool shaped_ = false, wanted_ = false;              // the shapes are on the graphics card; were missed in this frame
    int frames_ = 0;
    static constexpr int kFirst = 30;                   // frames before anything is fetched that is not in the picture
    std::vector<Pack::Level> shown_;                    // levels as the graphics card has them: page kNoPage until it is there
    static constexpr uint32_t kNoPage = ~0u;
    // The graphics card keeps so many pages and no more, 11 MB each: 246 MB. When all places are taken, a page that is wanted gets that of
    // the one nobody has seen for longest, if it has been out of sight for a while.
    static constexpr uint32_t kRoom = 22;               // half of it on a small card, which takes its memory from the machine's
    static constexpr double kLinger = 3;                // seconds
    uint32_t room_ = 0, used_ = 0, spare_ = 0;          // places; those taken or promised; those that could be given away
    std::vector<uint32_t> layer_;                       // of each page here
    std::vector<uint32_t> free_;                        // places not taken
    std::vector<bool> hay_;                             // of each model: a stook or hay, which ends at 700 m
    std::vector<double> seen_;                          // when each page was last wanted
    double now_ = 0, last_ = 0;
    std::vector<State> state_;
    std::vector<uint32_t> wish_, asked_;                // how much of each page this frame draws; and the last one did
    std::vector<Page> come_;
    std::vector<std::thread> loaders_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stop_ = false;
    int skip_ = 0, missing_ = 0;
    Buffer vertices_, indices_, shapes_, levels_, parts_, poses_;
    Image base_, surface_;
    Textures set_;                                      // the two above
    Pipeline broken_, solid_, cut_, solidShadow_, cutShadow_, contact_;
    Pipeline thing_[2][2];                              // [sun][with holes]
    struct Run { uint32_t tile, model, level, first, count; float fit; };
    std::vector<Run> runs_;
    std::vector<Instance> list_;
    std::vector<uint32_t> key_, count_;                 // model * 8 + broken * 4 + level of each; how many of each key
    std::vector<Batch> batches_;
    Buffer instances_;                                  // of this frame
    void use(const Pipeline& p, const Buffer& instances, Textures land) const;
    float far_ = 1;                                     // metres at 1080 lines for a metre here
};
static_assert(sizeof(Models::Instance) == 60);
}  // namespace render
