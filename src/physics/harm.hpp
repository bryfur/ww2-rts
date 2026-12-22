// What a fight does to houses, trees and fences: which of them a burst hits, how much each bears, how it looks afterwards and
// what flies about when it gives way. It belongs to the place on the map, not to a battle or to whoever looks, and changes no
// result. The same bursts in the same order always do the same harm.
#pragma once
#include "map/world.hpp"
#include <deque>
#include <functional>
#include <future>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <vector>

namespace physics {

// Of map::Thing::state. A ruin may be burnt, or not.
enum Worn : uint8_t { Ruin = 1, Holed = 2, Burnt = 4, Torn = 8, Flat = 16 };      // Torn: a tree without its top. Flat: it lies on the ground, towards `turn`

struct Burst { double at, x, y; float kilos; };                 // seconds since midnight, 1 September 1939; map metres; explosive
struct Press { double at, x0, y0, x1, y1; float half, tonnes; };        // a vehicle that drove from one place to the other, half so wide
struct Fire { double at, until, x, y; float reach; };           // houses within reach are burning, and burnt when it is out

// A house, tree or piece of fence that is no longer what the map says. As map::Thing, but where it is on the map.
struct Broken {
    double x, y;
    map::Thing thing;                                           // as the map has it
    uint8_t state = 0, was = 0;                                 // Worn, now and before the last blow
    float turn = 0;                                             // where a tree has fallen, or a wall was pushed, radians from east
    double at = 0;                                              // when it came to that; seconds
    double lit = 0, out = 0;                                    // burning from, until; 0 0: not
    bool sure = true;                                           // false: from a saved war, and not looked for on the map yet
    float borne = 0, fast = 0;                                  // harm so far, 1: it is down; how hard the last blow was
    uint32_t id = 0;                                            // of its own, by its place
    uint16_t many = 0;                                          // trees in its square of a sixteenth of the tile: Planting::modelOf
    bool drawn = true;                                          // somebody draws it as a thing by itself, so the map leaves it out also where it is only holed
};
float strengthOf(map::ThingKind k);                             // in shells of 105 mm
float harmOf(const Burst& b, const map::Thing& t, float x, float y);    // to one whose middle is (x, y) metres from it, of the whole it bears

class Harm {
public:
    ~Harm() { if (busy_.valid()) busy_.wait(); }
    void clear();                                               // another war
    void burst(const Burst& b);                                 // they may lie some seconds ahead
    void press(const Press& p);
    void burn(const Fire& f);
    // Once a frame: works out everything up to `now`, as far as the houses and trees there are known. `load` reads a tile's
    // things and may be called from another thread; it comes some frames later. With `wait` it is all done before it returns.
    using Load = std::function<std::vector<map::Thing>(uint32_t x, uint32_t y)>;       // a tile of level map::kThings
    void step(double now, const Load& load, bool wait = false);

    // For whoever draws the map: changes a tile's things to what is left of them. What is Ruin, Torn or Flat is hidden there
    // (scale 0) and drawn from all() instead; what is Holed keeps its place, with its state. Any thread.
    void wear(uint32_t x, uint32_t y, std::vector<map::Thing>& things) const;
    // What is broken, for a saved war. A house that the map of today no longer has at that place is forgotten when its tile is read.
    std::vector<uint8_t> save() const;
    bool load(const std::vector<uint8_t>& bytes);               // false, and nothing changed, if it is damaged or of another version
    // The tiles in which something changed since the last call.
    std::vector<uint64_t> changed() { return std::exchange(changed_, {}); }
    static uint64_t key(double x, double y);                    // y << 32 | x, tile numbers

    const std::vector<Broken>& all() const { return all_; }
    void undrawn(size_t which) { std::lock_guard l(mutex_); all_[which].drawn = false; }
    // Those that gave way last, oldest first, as places in all(); kept for a minute or so.
    struct Fall { size_t which; double at; };
    const std::deque<Fall>& falls() const { return falls_; }

private:
    struct Block { std::vector<map::Thing> things; std::vector<uint32_t> first, list; uint64_t used = 0; };    // by squares of 32 m
    Block* block(uint64_t key);
    static Block sorted(std::vector<map::Thing>&& things);
    Broken& hold(double x, double y, const map::Thing& t);
    void give(Broken& b, double at, uint8_t state, float turn, float fast);
    template <class F> bool near(double x, double y, float reach, F f);        // false: not known yet
    bool doBurst(const Burst& b);
    bool doPress(const Press& p);
    bool doFire(const Fire& f);
    struct Due { double at; int kind; size_t which; };
    std::vector<Due> due_;
    uint64_t turn_ = 1;
    bool unsure_ = false;
    std::vector<Burst> bursts_;
    std::vector<Press> presses_;
    std::vector<Fire> fires_;
    std::unordered_map<uint64_t, Block> blocks_;
    std::vector<uint64_t> wanted_;
    std::future<Block> busy_;
    uint64_t coming_ = 0;
    std::vector<Broken> all_;
    std::unordered_map<uint64_t, std::vector<uint32_t>> where_;     // by tile
    std::vector<uint64_t> changed_;
    std::deque<Fall> falls_;
    mutable std::mutex mutex_;                                  // of all_ and where_, for wear()
};
}  // namespace physics
