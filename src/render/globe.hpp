// Draws the earth under and beyond Europe's chart: the sheet it lies on, which bends to a ball as the camera rises. Terrain has it.
#pragma once
#include "gpu.hpp"
#include "view.hpp"
#include "map/globe.hpp"
#include "map/world.hpp"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace render {

class Globe {
public:
    // `owners`, `noise`, `countries`: the chart's own, of Terrain. Without the file there is no globe, and near() has empty pictures.
    void init(Gpu& gpu, const map::World& world, Format colour, Format depth, int samples, const Image& owners, const Image& noise);
    void start(const std::string& file, map::World& world);     // before init() and before anybody asks for colours: opens the file; the chart's countries take their colours from it
    void shutdown();
    ~Globe() { shutdown(); }
    bool there() const { return there_; }
    Textures near() const { return near_; }     // ground, coast, shade: for the chart's own sea
    float least(int k) const { return k < int(least_.size()) ? float(least_[size_t(k)]) : 0.0f; }     // the finest level there is of picture k of shaders/globe.glsl
    bool settled() const { return !there_ || done_ >= wanted_; }        // every picture is in
    bool begun() const { return ready_; }       // enough to be drawn
    // Once a frame, outside passes: takes in what has been read.
    void prepare(const Camera& cam, float w, float h, float month, float wash, bool special);
    void draw(const Buffer& countries);         // in the main pass, after what hides it and before what fades into it
    // Whose land it is on that of the two days (0: 1936, 1: 1939), by map::Globe's areas.
    void setEra(int era);
    int era() const { return era_; }
    // One colour for each of map::Globe::realms in place of its own, 0xAABBGGRR, without stripes; empty: their own. With it the chart is not drawn: Terrain::prepare.
    void scheme(const std::vector<uint32_t>& byRealm, bool alone = true);
    // Areas that have changed hands since that day, in order, and the realm that holds them now.
    void taken(const std::vector<std::pair<uint16_t, uint16_t>>& now);
    uint16_t holder(uint16_t area) const { return area < holds_.size() && holds_[area] ? holds_[area] : shared_->areas[area].holder[era_]; }
    bool changed(uint16_t area) const { return area < holds_.size() && holds_[area]; }
    bool schemed() const { return ready_ && alone_ && !scheme_.empty(); }
    map::Globe& map() { return *shared_; }
    const map::Globe& map() const { return *shared_; }

private:
    struct Ball { float c[4], e[4], n[4], turn[4], eye[4], least[4], ink[20][4], look[4]; };        // matches shaders/ball.glsl
    struct Piece { float a[3], b[3]; uint32_t kind; };                                 // and shaders/globe_line.vert
    static constexpr int kRound = 160, kRings = 90;
    void work();
    void colours();
    std::vector<uint32_t> scheme_;
    std::vector<std::pair<uint16_t, uint16_t>> taken_;
    std::vector<uint16_t> holds_;                               // [area]: who holds it now, where that is somebody else; empty: nowhere
    bool alone_ = true;                                         // the chart is not drawn then
    void inks(float month);
    void lines();
    Gpu* gpu_ = nullptr;
    const map::World* world_ = nullptr;
    std::shared_ptr<map::Globe> shared_ = std::make_shared<map::Globe>();       // World::globe
    bool there_ = false, ready_ = false;
    int era_ = 1, skip_[8] = {};                // skip_: finest levels left out on a small card
    uint32_t seen_ = ~0u;                       // World::ownerChanges() the lines stand at
    Image pictures_[6];                         // as shaders/globe.frag binds them: ground, coast, shade, cover, area, snow
    std::vector<int> least_ = std::vector<int>(6, 0);
    std::vector<std::vector<uint32_t>> rows_;   // of each picture and level, that have come
    Textures set_, near_;
    Buffer areas_, pieces_, index_;
    uint32_t indexCount_ = 0;
    double reach_ = 0;                          // how far one sees from the point looked at, radians
    // The pieces lie by how fine they are, then by squares of 20 degrees, then by kind: in each square the first of each kind, and the end.
    static constexpr int kKinds = 10, kWide = 18, kHigh = 9;
    struct Square { map::ball::Dir mid; uint32_t from[kKinds + 1] = {}; };
    std::vector<Square> squares_[2];            // whole, and from so far that eight kilometres do not show
    Pipeline ball_, plane_, line_;
    Ball now_{};
    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable wake_;
    struct Come { uint32_t chunk; std::vector<uint8_t> bytes; };
    std::deque<Come> come_;
    size_t done_ = 0, wanted_ = 0;
    std::atomic<bool> stop_ = false, lost_ = false;
};

}  // namespace render
