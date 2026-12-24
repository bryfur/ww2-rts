// The file of models made in Blender (tools/assets), as the game reads it; nothing here needs a graphics card.
// Written by tools/assets/common/pack.py: both must change together, and kVersion with them.
// Layout: "WW2MODEL", version, number of sections, length of the file, 0; then for each section its kind, index, place, packed
// and full length; then the sections, each packed by zstd with a checksum. All numbers little-endian.
#pragma once
#include "map/source.hpp"
#include <cstdlib>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace render {

struct Pack {
    static constexpr uint32_t kVersion = 3;                          // 2 is read too: its shapes are in one piece
    static constexpr uint32_t kFinest = 5;                           // most levels of a model. Men have one more than the others, for a look at them from near by, and theirs is `fine()`
    enum Class : uint8_t { Man, Horse, Gun, Vehicle, Aircraft, House, Tree, Small, Big, Ship };
    enum Moves : uint32_t { Fixed, Turret, Elevates, Barrel, Wheel, Track, Screw, Trail, Hatch };
    struct Model {
        uint32_t name; uint8_t kind, levels; uint16_t skeleton;         // name: a place in `names`; skeleton 0xffff: none
        uint32_t level, part, parts, place, places;                     // the first of each, and how many
        float lo[3], ext[3];                                            // the box vertices are counted in, all levels
        float foot[6];                                                  // what the finest level fills: least x, y, z, most x, y, z
        uint32_t weight;                                                // how often it is taken among its like; 10 is usual
        bool fine() const { return levels == kFinest; }                 // its surface map holds the way the surface faces, and the opacity of its colours says what stuff it is: shaders/models_light.glsl
    };
    struct Level { uint32_t index, indices, solid; int32_t vertex; uint32_t vertices, page; float uv[4]; };       // solid: so many indices before those with holes; uv: corner and size on the page
    struct Part {                       // read as it is by shaders/models.vert
        float pivot[3]; uint32_t moves;
        float axis[3]; int32_t parent;  // the parent's number in the same model, -1: none
        float ahead[3]; float size;     // size: radius of a wheel, length of a track's link, metres of recoil
        float stowTurn[4], stowMove[3]; // from firing to the road
        float least, most;              // how far a turret or gun turns, radians
        uint32_t name;
        float steers, side;             // not in the file, worked out when it is read: 1 for a wheel that steers; metres to the left of the middle
    };
    struct Place { uint32_t name; int32_t part; float at[3], ahead[3]; };       // part: or the bone, for men
    struct Skeleton { uint32_t name, bones, clip, clips, pose; };       // pose: its first matrix
    struct Clip { uint32_t name, first, count, loop; float metres, seconds; };  // steps of the skeleton; metres and seconds of one round, 0 if unknown
    struct Vertex { uint16_t p[3]; uint8_t bone[2]; int16_t n[2]; uint16_t uv[2]; uint8_t c[4]; };   // bone: or the part twice; c: colour, or to the next link, or how much the first bone holds
    struct Section { uint32_t kind, index; uint64_t at, packed, full; };

    std::vector<char> names;
    std::vector<Model> models;
    std::vector<Level> levels;
    std::vector<Part> parts;
    std::vector<Place> places;
    std::vector<Skeleton> skeletons;
    std::vector<Clip> clips;
    std::vector<uint32_t> tasks;                                        // for each place the name of what a man does there (Serve, LoadHigh ...), or an empty one
    struct Joint { float at[3]; uint32_t group; };                      // of each bone, all skeletons one after the other; group: 0 legs, 1 what turns with the chest, 2 the head
    std::vector<Joint> joints;
    struct Chain { uint32_t from, to; };                                // for each movement the names of those it begins and ends in, or empty ones
    std::vector<Chain> chain;
    std::vector<float> kicks;                                           // for each movement the share of it at which the shot falls, -1: none
    struct Shade { float box[4], much; };                               // where each model darkens the ground under it: least x, y, most x, y
    std::vector<Shade> shades;
    struct Chunk { uint32_t vertex, vertices, index, indices; };        // the shapes come in pieces: first the far levels of all, then the near ones of what is met together
    std::vector<Chunk> chunks;
    std::vector<float> sizes;                                           // for each model how large it is drawn, with what it holds: women and children share the men's skeleton
    std::vector<float> depths;                                          // for each model how far below the ground men and guns stand in it: field works
    uint32_t pages = 0, side = 0, mips = 0;                             // texture pages, two maps each

    Pack() = default;
    Pack(const Pack&) = delete;
    ~Pack() { close(); }
    // Reads the tables. False with a reason if there is no such file or it is not ours; then nothing is in it.
    bool open(const std::string& file, std::string& error);
    void close();
    bool far() const { return file_ && (file_->far() || std::getenv("WW2_FAR")); }       // see map::Source; WW2_FAR=1 tries it with a file
    int find(std::string_view name) const;                              // -1: not here
    const char* text(uint32_t name) const { return names.data() + name; }
    int clip(int skeleton, std::string_view name) const;                // counted from 0 in `clips`; -1: none
    // One bit for a part and each that hangs on it (bit 31: all from the 32nd on); for Models::Instance::lost.
    uint32_t under(int model, int part) const;
    int part(int model, std::string_view name) const;                   // counted in its model; -1: none
    // Large things, unpacked where they are wanted. Vertices and indices are read by `chunks` and have a size() in all, as poses have; pages are pageBytes() long. May be called from several threads.
    enum Large : uint32_t { Vertices = 8, Indices = 9, Poses = 10, Base = 12, Surface = 13, Tiny = 22 };        // Tiny: each page from its fifth level on, colour and then surface; older files have none
    uint64_t size(Large l) const;
    uint64_t pageBytes() const;
    bool read(Large l, uint32_t index, void* to) const;
    bool shapes(Vertex* v, uint16_t* i) const;                          // all the chunks
    uint32_t chunk(const Level& l) const { uint32_t k = 0; while (k + 1 < chunks.size() && uint32_t(l.vertex) >= chunks[k].vertex + chunks[k].vertices) ++k; return k; }

    // How a thing stands that has no skeleton: what shaders/models.vert does, for one place on it.
    struct Pose { float aim = 0, pitch = 0, recoil = 0, stow = 0, hatch = 0; };    // aim: from straight ahead to the left, radians; of a ship the bearing from her bow, for all her turrets
    bool place(int model, std::string_view name, const Pose& p, float at[3], float ahead[3]) const;
    // What it stands on: the foremost and rearmost wheels that touch the ground, metres ahead of its middle, and how far out they
    // are; false if it has none.
    struct Feet { float front = 0, rear = 0, half = 0; bool tracks = false, steers = false; };
    bool feet(int model, Feet& out) const;

private:
    const Section* section(uint32_t kind, uint32_t index) const;
    template <class T> bool table(uint32_t kind, std::vector<T>& out);
    void sides();                                                       // Part::steers and side
    std::unique_ptr<map::Source> file_;
    std::vector<Section> sections_;
    std::unordered_map<std::string, int> byName_;
};
static_assert(sizeof(Pack::Model) == 80 && sizeof(Pack::Level) == 40 && sizeof(Pack::Part) == 96 && sizeof(Pack::Place) == 32 && sizeof(Pack::Vertex) == 20 && sizeof(Pack::Section) == 32);
}  // namespace render
