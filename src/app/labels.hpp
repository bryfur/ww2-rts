// Names on the map: which ones, where, without overlaps, fading in and out.
#pragma once
#include "render/terrain.hpp"
#include "render/text.hpp"
#include <future>
#include <memory>
#include <string>
#include <vector>

namespace campaign { class Campaign; struct Ground; }

class Labels {
public:
    void init(const map::World& w, const render::Globe& g);
    // Names of countries where the war has put them: over the land each still holds, and over what others hold of it. Null: as in peace.
    // Where they stand is worked out in the background, from a copy; they move some frames later.
    void follow(const campaign::Campaign* war, int which);      // which: Game::wars, for a new war may lie where the last one did
    bool settled() const { return !busy_.valid() && !farBusy_.valid(); }
    void draw(Text& text, const Terrain& terrain, const Camera& cam, float w, float h, float dt, bool towns = true);
    void none() { taken_.clear(); }                             // a picture without them
    struct Rect { float x0, y0, x1, y1; bool great = false; };
    const std::vector<Rect>& taken() const { return taken_; }  // by the names of this picture
private:
    bool take(Rect r);
    void peace();
    const map::World* world_ = nullptr;
    struct Land { std::string name, under; double x, y; float reach; float shown = 0, shift = 0; };      // `under`: a second, smaller line
    std::vector<float> place_;                              // how visible each one is now
    std::vector<Land> lands_, fading_;
    struct Job { std::shared_ptr<const campaign::Ground> ground; std::vector<uint8_t> owner, law; std::vector<map::Country> countries; std::vector<Land> before; int day = 0; };
    static std::vector<Land> work(const Job& j);
    void move(std::vector<Land> lands);
    std::future<std::vector<Land>> busy_;
    std::vector<uint8_t> owner_, law_;                      // what the names, or those being worked out, stand for
    const campaign::Campaign* war_ = nullptr;
    int which_ = 0, version_ = -1, day_ = -1;                // which_: Game::wars of the names, or of those being worked out
    uint32_t owners_ = 0;               // World::ownerChanges() the names stand at
    std::vector<uint32_t> live_;
    // The world beyond the chart, by the globe's tables.
    struct Far { map::Globe::Label l; map::ball::Dir at; float shown = 0, shift = 0; };
    void distant();
    const render::Globe* globe_ = nullptr;
    std::vector<Far> far_;
    std::future<std::vector<map::Globe::Label>> farBusy_;
    int farEra_ = -1;                   // the day they stand for
    std::vector<map::ball::Dir> townAt_;
    std::vector<float> town_;
    std::vector<uint8_t> great_;        // of world_->places: a great power's capital, named from anywhere
    std::vector<Rect> taken_;
};
