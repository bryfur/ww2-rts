// Names on the map: which ones, where, without overlaps, fading in and out.
#pragma once
#include "render/terrain.hpp"
#include "render/text.hpp"
#include <string>

class Labels {
public:
    void init(const map::World& w) { world_ = &w, place_.assign(w.places.size(), 0), land_.assign(w.countries.size(), 0), landShift_ = land_; }
    void draw(Text& text, const Terrain& terrain, const Camera& cam, float w, float h, float dt);
private:
    struct Rect { float x0, y0, x1, y1; };
    bool take(Rect r);
    const map::World* world_ = nullptr;
    std::vector<float> place_, land_, landShift_;           // how visible each one is now
    std::vector<uint32_t> live_;
    std::vector<Rect> taken_;
};
