// The life behind the front near the camera, out of src/campaign/rear.* and camp.*, as one more stand: its companies are groups on the
// road, or at work on an airfield, in a hospital, at a station. What stands there besides, and aircraft, are Game::things.
// A thread of its own works some minutes ahead of the clock, as Stage does for the divisions.
#pragma once
#include "app/game.hpp"
#include "campaign/camp.hpp"
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

namespace app {

class Behind {
public:
    ~Behind() { stop(); }
    void init(map::World& world, deploy::Chart& chart, const battlefield::Layout& layout, Game& g);        // adds its outfits to Game::outfits
    // Once a frame, after the divisions have been put among Game::stands. `known`: as for Stage.
    void update(View& v, Game& g, const campaign::Campaign& c, const std::function<int(int)>& known);
    void heard(const campaign::Campaign& c) { losses_.hear(c); }
    void clear();
    void stop();
private:
    int outfitOf(int look) const { return look / 256 < deploy::kFolk ? outfit_ + look / 256 : guns_[size_t(look / 256 - deploy::kFolk)] ? guns_[size_t(look / 256 - deploy::kFolk)] : look / 256 - deploy::kFolk; }
    std::vector<int> guns_;                                     // [Layout::kinds]: for airfields, its place in Game::outfits; 0: the kind itself
    static constexpr int kSlots = 240, kAhead = 5;              // groups at a time; minutes worked out in advance
    struct Frame { std::shared_ptr<const sim::Battle> battle; scenario::Scene scene; int made; std::vector<int32_t> ids; std::vector<int16_t> outfits; std::vector<uint8_t> nations; };
    void work();
    void minute(int tick, double x, double y, const deploy::Camps& camps);
    deploy::Chart* chart_ = nullptr;
    map::World* world_ = nullptr;
    const battlefield::Layout* layout_ = nullptr;
    int outfit_ = 0;                                            // the first of ours in Game::outfits
    deploy::Losses losses_;
    int hour_ = -1;
    double x_ = 1e18, y_ = 0;                                   // for where the war was asked last
    Stand stand_;
    // Under the lock:
    std::mutex mutex_;
    std::condition_variable wake_;
    std::shared_ptr<const deploy::Glimpse> news_;               // what the war says round the camera
    std::shared_ptr<const campaign::Ground> ground_;
    uint8_t player_ = 0;
    sim::Side ours_ = sim::Side::Germany;                       // the side of a battle his country stands on
    uint64_t friends_ = 0;
    bool fresh_ = false, anew_ = false, quit_ = false;
    bool leapt_ = false, serving_ = false;                      // the camera has gone where the minutes worked out know of nobody: they are made again from the one on the clock; that is under way
    int wanted_ = -1, heard_ = 0;                               // the minute on the clock; the last for which the war has spoken
    double atX_ = 0, atY_ = 0;
    std::deque<Frame> ready_;
    std::shared_ptr<const deploy::Camps> camps_;                // of the last news
    std::shared_ptr<const map::World::Plots> laid_, lies_;      // the ground of all camps seen in this war; as the map has it
    // The worker's own:
    std::vector<map::Plot> plots_;
    std::shared_ptr<const map::World::Plots> planned_;          // out of those
    std::unique_ptr<deploy::Rear> rear_;
    std::deque<std::pair<int, std::unique_ptr<deploy::Rear>>> past_;        // as it was in the minutes worked out in advance, to begin again from one of them
    sim::Battle battle_;
    scenario::Scene scene_;
    struct Slot { uint64_t id = 0; int look = -1, free = 0; };  // look: folk and nation; free: the minute from which another may have it
    std::vector<Slot> slots_;
    int made_ = 0;                                              // how often the slots have been dealt out anew
    std::thread thread_;
};
}  // namespace app
