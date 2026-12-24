// Flashes, tracers, shell bursts, dust and smoke. Their ages are seconds on screen (app::Reel), so they last as long at any
// pace, and a paused battle stands still. At higher paces there are fewer of them.
#pragma once
#include "figures.hpp"
#include <functional>

namespace units {
class Fire {
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    void begin(app::View& v);                   // then add() every stage, then end()
    void add(app::View& v, const app::Game& g, Stage& s);
    // The smoke of an engine: `at` says where on the ground its chimney was so many metres ago, `gone` how far it has come.
    void chimney(const Moment& m, float up, float size, bool moves, uint32_t hash, const std::function<void(double, float&, float&)>& at, double gone);
    void embers(const app::Game& g, const Moment& m);           // after begin()
    void end(app::View& v, const std::vector<Figures::Mark>& marks);
    void draw(app::View& v);
    int count = 0;
    float reach = 14000;                        // metres from the eye: how far away smoke is still drawn
    // The pieces everything is made of, for whoever has fire and smoke of his own (src/navy/layer): between begin() and end(). Places are metres from the eye.
    enum Kind : uint32_t { Puff, Flash, Streak, Blaze, Spray, Ground, Tongue };
    void add(Kind k, Vec3 at, float size, uint32_t colour, float glow, uint32_t hash, Vec3 axis = {0, 0, 0});
    void puff(Vec3 at, float size, float r, float g, float b, float a, uint32_t hash, float glow = 0);
    void blast(Vec3 at, float age, float size, float last, uint32_t hash);
    void plume(Vec3 at, float size, float age, float left, bool black, uint32_t hash, double clock);
    void flames(Vec3 at, float size, float wide, int many, uint32_t hash, double clock);
    float dark() const { return dark_; }
private:
    struct Sprite { Vec3 at; float size; Vec3 axis; float glow; uint32_t colour, kind; float seed, spin; };
    static bool visible(float share, uint32_t company, size_t item, const Item& it);
    void dust(const app::Game& g, Stage& s, int i);
    void cold(const app::Game& g, Stage& s, int i);     // breath
    void lights(const app::Game& g, Stage& s, int i);   // of vehicles on the road at night, and camp fires
    void flares(const app::Game& g, Stage& s, int i);
    void shots(const app::Game& g, Stage& s);
    void muzzle(const Round& r, const Track& t, const Moment& m, float age, uint32_t hash, bool seen);
    void path(const Round& r, const Track& t, const Moment& m, double fired, uint32_t hash, bool seen);        // what flies: tracers, shells, and what glances off
    void strike(const sound::Shot& s, const Moment& m, float since, uint32_t hash);
    void raids(Field& field, const Moment& m);
    void air(const app::Game& g, Stage& s);
    void wrecks(const app::Game& g, Stage& s);
    float ground(const Moment& m, float x, float y) const { return (land_->groundAt(m.ox + x, m.oy + y) + (m.land ? m.land->heap(x, y) : 0)) * exag_ - float(m.ez); }
    Vec3 from(const Moment& m, float x, float y, float up) const { return {float(m.ox + x - m.ex), float(m.oy + y - m.ey), ground(m, x, y) + up}; }
    const Terrain* land_ = nullptr;
    float exag_ = 1;
    bool small_ = false;                                // a graphics card to be spared: fewer puffs
    // What the sky does to all this: how dry the ground is, how much snow there is to throw up, how dark it is; 0 to 1.
    float dry_ = 1, powder_ = 0, dark_ = 0, chill_ = 0;
    Vec3 wind_{0.9f, 0.3f, 0};
    std::vector<Sprite> list_;
    std::vector<std::pair<float, uint32_t>> order_;
    Slice<Sprite> sprites_{};                           // of this frame
    Pipeline pipeline_;
};
}  // namespace units
