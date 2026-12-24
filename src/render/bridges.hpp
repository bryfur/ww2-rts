// Draws the bridges and the great works near the camera. Each is built for its own size and state, in the background.
#pragma once
#include "gpu.hpp"
#include "shapes.hpp"
#include <future>
#include <memory>
#include <vector>

class Bridges {
public:
    void init(Gpu& gpu, std::shared_ptr<map::World> world) { gpu_ = &gpu, world_ = std::move(world); }
    void on(std::shared_ptr<map::World> world) { world_ = std::move(world); }         // the camera is on another chart now
    void shutdown();
    void prepare(double x, double y, double dist);          // what the camera looks at, map metres, and from how far
    // Inside a pass, with a pipeline for things. `eye` is the camera on the map.
    void draw(const Pipeline& p, Textures land, double eyeX, double eyeY, float farthest) const;
    // Bridges on their way down: in place of the standing ones, built for each picture. Set anew every frame; when one is down, until settled().
    struct Fall { uint64_t id; float down; };
    std::vector<Fall> falling;
    float fields = 0;                                       // airfields nearer than this, metres, are drawn by somebody else, with models
    bool shows(uint32_t changes) const { return !busy_.valid() && now_.changes == changes; }        // it has been built since World::bridgeChanges() was that
    bool settled() const { return !busy_.valid(); }

private:
    struct Item { double x, y; float size; uint32_t first, count; uint64_t id = 0; bool field = false; };
    struct Built { double x = 0, y = 0, reach = 0; uint32_t changes = 0, plots = 0; std::vector<Item> items; std::vector<map::Thing> things; std::vector<ShapeVertex> vertices; };
    Gpu* gpu_ = nullptr;
    std::shared_ptr<map::World> world_;
    std::future<Built> busy_;
    Built now_;                                             // its vectors of vertices and things are on the GPU only
    Buffer things_, vertices_;
};
