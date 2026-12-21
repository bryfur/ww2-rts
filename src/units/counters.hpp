// Map counters: one for each company, or for each battalion when those would crowd, or for several battalions from far away.
#pragma once
#include "figures.hpp"
#include <unordered_map>

namespace units {
class Counters {
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    void draw(app::View& v, app::Game& g, Field& field, const Moment& m);       // inside the last pass
private:
    struct Chit { float x, y, fx, fy, size, alpha; uint32_t fill, look; float strength, heading, alarm, pad; };
    struct Node {                               // a counter that wants a place
        int key;                                // company, or battalion + kBattalions, or cluster + kClusters
        float fx, fy, w, h, alpha, x = 0, y = 0;
        Chit chit;
        std::vector<int> companies;
    };
    struct Memory { float ox = 0, oy = 0, alpha = 0; uint64_t used = 0; bool fresh = true; };
    static constexpr int kBattalions = 1 << 24, kClusters = 2 << 24;
    std::unordered_map<int, Memory> memory_;
    std::vector<uint8_t> merged_;               // by battalion
    std::vector<Node> nodes_;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
};
}  // namespace units
