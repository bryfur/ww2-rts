// Draws the models made in Blender: a whole tank, turret, wheels and all, is one instance, and its parts move in the vertex
// shader. Everything of one model at one level of detail goes to the graphics card as one draw. Without a file of models, find()
// says -1 to everything and nothing here draws.
#pragma once
#include "gpu.hpp"
#include "pack.hpp"
#include "planting.hpp"
#include "shelf.hpp"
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
    bool here();                                        // the shapes are on the graphics card; else it is noted that they are wanted
    bool awaited() const { return wanted_ && !shaped_; }      // the picture had models in it, and their shapes have not come yet: from a server
    bool settled() const { return missing_ == 0; }     // nothing in the last picture lacked its textures, or its shape
    int find(std::string_view name) const { return pack_.find(name); }
    // A movement (a place in pack().clips) at a moment: phase 0..1 of a round. Blends between the steps.
    uint32_t step(int clip, float phase) const;
    // Of a thing on wheels or tracks: its front wheels turned so far to the left, its body on the springs nose up, left side up (radians) and up (metres).
    static uint32_t rides(float steer, float up, float roll, float rise);

    // Each frame: begin, add whatever stands about, end; then the shadows inside the shadow pass and draw inside the main one.
    void begin(float pixel);                            // radians per pixel
    void add(const Instance& i, float dist, bool broken = false);      // broken: of a house, with holes in it, as many as the low four bits of `use` say
    void mark(const Instance& i, float dist);           // a landmark beyond the houses, at the level that things() would give it
    static float great(const Pack::Model& m);           // a landmark changes its level of detail so many times farther off than a house does
    void end();
    void draw(Textures land, bool sun = false);         // land: Terrain::land(); not bound in the sun's pass
    // The houses and trees of the map: tiles of Things on the graphics card, as Planting::sort left them.
    struct ThingTile { uint32_t first; const Planted* plan; float x, y, size, fade, z0, z1, reach; };      // its first Thing in the buffer; corner and heights from the eye; how far off its houses are drawn
    struct ThingView { const Buffer& things; Textures land; const float (*planes)[4]; float farthest, plants; bool sun; const float (*light)[4]; float shadow; bool leaves; };        // leaves: the trees have them; light: the four sides of the shadow map; shadow: how long that of a tree is
    void things(const ThingView& v, std::span<const ThingTile> tiles);
    // Levels of detail change at these distances for something life-sized on a screen 1080 lines high, times `fine`.
    static constexpr float kReach[3] = {150, 500, 2000}, kHouse[3] = {110, 350, 1200};
    static constexpr float kClose = 45;                 // nearer than this men have a level more: Pack::Model::fine()
    float fine = 1;
    struct Stats { int things = 0, triangles = 0, draws = 0, mapTriangles = 0, mapDraws = 0, pieces = 0, pages = 0, starved = 0; } stats;

private:
    struct Batch { uint32_t model, level, first, count; bool broken; float pixels; };
    Pack pack_;
    Gpu* gpu_ = nullptr;
    // Pages of textures on their way: loaders take the one most wanted.
    struct Page { uint32_t page; bool good; std::vector<uint8_t> base, surface; uint32_t mip = 0, row = 0; uint64_t at = 0; bool begun = false; };        // how far it has gone up
    void fetch(bool first);                             // a loader; from a server only the first one takes pages that nobody has asked for
    void arrive();                                      // pages go to the graphics card, a piece a frame
    bool place(Page& p);
    struct Near { size_t chunk; std::vector<uint8_t> v, i; };
    std::vector<Near> near_;                            // pieces of the shapes on their way
    // Room for vertices: 100 MB on a small card, 400 on others.
    static constexpr uint64_t kVertices = 5000000;
    Shelf pieces_, textures_;                           // which pieces of the shapes and which pages are on the card. Loaders take from `next` under the lock
    uint64_t farV_ = 0, farI_ = 0, slotV_ = 1, slotI_ = 2;              // vertices and indices of the far levels, which stand first; and in the place of a piece
    std::vector<uint16_t> chunkOf_;                     // of each level
    uint32_t level(const Pack::Model& m, uint32_t l, float pixels, int32_t& vertex, uint32_t& index);
    float covers(const Pack::Model& m, float scale, float dist) const;
    std::vector<float> pixels_;                         // by key_: how many they cover
    float pixel_ = 1e-3f;                               // radians
    void shape();                                       // the shapes go there
    bool readShapes(std::vector<std::vector<uint8_t>>& raw) const;
    std::vector<std::vector<uint8_t>> raw_;             // from load() to init(), or from a loader to arrive(): vertices, indices, poses
    bool shaped_ = false, wanted_ = false;              // the shapes are on the graphics card; were missed in this frame
    int frames_ = 0;
    static constexpr int kFirst = 30;                   // frames before anything is fetched that is not in the picture
    std::vector<Pack::Level> shown_;                    // levels as the graphics card has them: page kNoPage until it is there
    static constexpr uint32_t kNoPage = ~0u, kSmall = 0x80000000;       // the page is not here: no picture; or its small one, by its number in the file
    uint32_t none(uint32_t page) const { return small_ ? kSmall | page : kNoPage; }
    bool small_ = false;
    static constexpr uint32_t kFifth = 4;               // the level at which the small pictures begin
    // The graphics card keeps so many pages and no more, 11 MB each: 246 MB; half of it on a small card, which takes its memory from the machine's: there pages come at half their size, four for one.
    static constexpr uint32_t kRoom = 22;
    uint32_t room_ = 0;
    std::vector<bool> hay_;                             // of each model: a stook or hay, which ends at 700 m
    std::vector<uint8_t> mills_;                    // of each model: 1 if a part of it moves
    double last_ = 0;                                   // when the last picture was
    std::vector<Page> come_;
    std::vector<std::thread> loaders_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stop_ = false;
    int skip_ = 0, missing_ = 0;
    Buffer vertices_, indices_, shapes_, levels_, parts_, poses_;
    Image base_, surface_, smallBase_, smallSurface_;
    Textures set_;                                      // the two above
    Pipeline broken_, solid_, cut_, solidShadow_, cutShadow_, contact_;
    Buffer hexagon_;
    Pipeline crown_;                                    // the shadow of a tree far off
    Pipeline thing_[2][2];                              // [sun][with holes]
    struct Run { uint32_t tile, model, level, first, count; float fit, pixels; };
    std::vector<Run> runs_;
    std::vector<Instance> list_;
    std::vector<uint32_t> key_, count_;                 // model * 16 + broken * 8 + level of each; how many of each key
    std::vector<Batch> batches_;
    Buffer instances_;                                  // of this frame
    void use(const Pipeline& p, const Buffer& instances, Textures land) const;
    float far_ = 1;                                     // metres at 1080 lines for a metre here
};
static_assert(sizeof(Models::Instance) == 60);
}  // namespace render
