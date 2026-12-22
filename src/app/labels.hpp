// Names on the map: which ones, where, without overlaps, fading in and out.
#pragma once
#include "render/terrain.hpp"
#include "render/text.hpp"
#include <string>
#include <vector>

namespace campaign { class Campaign; }

class Labels {
public:
    void init(const map::World& w) { world_ = &w, place_.assign(w.places.size(), 0), version_ = -1, war_ = nullptr, peace(); }
    // Names of countries where the war has put them: over the land each still holds, and over what others hold of it. Null: as in 1939.
    void follow(const campaign::Campaign* war);
    void draw(Text& text, const Terrain& terrain, const Camera& cam, float w, float h, float dt);
    struct Rect { float x0, y0, x1, y1; bool great = false; };
    const std::vector<Rect>& taken() const { return taken_; }  // by the names of this picture
private:
    bool take(Rect r);
    void peace();
    const map::World* world_ = nullptr;
    struct Land { std::string name, under; double x, y; float reach; float shown = 0, shift = 0; };      // `under`: a second, smaller line
    std::vector<float> place_;                              // how visible each one is now
    std::vector<Land> lands_, fading_;
    const campaign::Campaign* war_ = nullptr;
    int version_ = -1, day_ = -1;
    std::vector<uint32_t> live_;
    std::vector<Rect> taken_;
};
