// Map counters: one for each company, or for each battalion when those would crowd, or for several battalions from far away.
#pragma once
#include "figures.hpp"
#include <unordered_map>

namespace units {
class Counters {
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    void draw(app::View& v, app::Game& g, const std::vector<std::unique_ptr<Stage>>& stages);       // inside the last pass
private:
    struct Chit { float x, y, fx, fy, size, alpha; uint32_t fill, look; float strength, heading, alarm, pad; };
    struct Node {                               // a counter that wants a place
        int64_t key;                            // company, or battalion + kBattalions, or cluster + kClusters; above that the stage
        float fx, fy, w, h, alpha, x = 0, y = 0;
        Chit chit;
        std::vector<int> companies;
        const Stage* stage = nullptr;
        int speaks = 0;                         // the company that names it
    };
    void gather(app::View& v, const app::Game& g, const Stage& stage);
    struct Memory { float ox = 0, oy = 0, alpha = 0; uint64_t used = 0; bool fresh = true; };
    static constexpr int64_t kBattalions = 1 << 24, kClusters = 2 << 24;
    std::unordered_map<int64_t, Memory> memory_;
    // One rule for one height: all battalions of the picture as one sign each, or all as companies. Whichever most need in the last picture.
    bool whole_ = false;
    int close_ = 0, all_ = 0;                                   // companies that have no room of their own, and all, so far in this picture
    std::vector<Node> nodes_;
    Pipeline pipeline_;
};
}  // namespace units
