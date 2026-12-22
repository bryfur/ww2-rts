// Draws the bridges and the great works near the camera. Each is built for its own size and state, in the background.
#pragma once
#include "gpu.hpp"
#include "shapes.hpp"
#include <future>
#include <vector>

class Bridges {
public:
    void init(Gpu& gpu, map::World& world) { gpu_ = &gpu, world_ = &world; }
    void shutdown();
    void prepare(double x, double y, double dist);          // what the camera looks at, map metres, and from how far
    // Inside a pass, with a pipeline for things bound. `eye` is the camera on the map.
    void draw(VkPipelineLayout layout, VkDeviceAddress frame, double eyeX, double eyeY, float farthest) const;
    bool settled() const { return !busy_.valid(); }

private:
    struct Item { double x, y; float size; uint32_t first, count; };
    struct Built { double x = 0, y = 0, reach = 0; uint32_t changes = 0; std::vector<Item> items; std::vector<map::Thing> things; std::vector<ShapeVertex> vertices; };
    Gpu* gpu_ = nullptr;
    map::World* world_ = nullptr;
    std::future<Built> busy_;
    Built now_;                                             // its vectors of vertices and things are on the GPU only
    Buffer buffer_;
    VkDeviceSize vertexAt_ = 0;
    std::vector<std::pair<uint64_t, Buffer>> old_;          // let go once no frame can still be using them
};
