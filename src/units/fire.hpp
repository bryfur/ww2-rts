// Flashes, tracers, shell bursts, dust and smoke. Their ages are seconds on screen (app::Reel), so they last as long at any
// pace, and a paused battle stands still. At higher paces there are fewer of them.
#pragma once
#include "figures.hpp"

namespace units {
class Fire {
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    void update(app::View& v, app::Game& g, Field& field, const Moment& m);
    void draw(app::View& v);
    int count = 0;
private:
    enum Kind : uint32_t { Puff, Flash, Streak, Blaze, Spray, Sheet };
    struct Sprite { Vec3 at; float size; Vec3 axis; float glow; uint32_t colour, kind; float seed, spin; };
    void add(Kind k, Vec3 at, float size, uint32_t colour, float glow, uint32_t hash, Vec3 axis = {0, 0, 0});
    void puff(Vec3 at, float size, float r, float g, float b, float a, uint32_t hash, float glow = 0);
    static bool visible(float share, int company, size_t item, const Item& it);
    void dust(app::Game& g, Field& field, const Moment& m, int i);
    void shots(app::Game& g, Field& field, const Moment& m);
    void muzzle(const Round& r, const Track& t, const Moment& m, float age, float flight, uint32_t hash, bool seen);
    void strike(const sound::Shot& s, const Moment& m, float since, uint32_t hash);
    void blast(Vec3 at, float age, float size, float last, uint32_t hash);
    void plume(Vec3 at, float size, float age, float left, bool black, uint32_t hash, double clock);
    void flames(Vec3 at, float size, float wide, int many, uint32_t hash, double clock);
    void raids(Field& field, const Moment& m);
    void air(app::View& v, app::Game& g, const Moment& m);
    void wrecks(app::Game& g, Field& field, const Moment& m);
    float ground(const Moment& m, float x, float y) const { return land_->groundAt(m.ox + x, m.oy + y) * exag_ - float(m.ez); }
    Vec3 from(const Moment& m, float x, float y, float up) const { return {float(m.ox + x - m.ex), float(m.oy + y - m.ey), ground(m, x, y) + up}; }
    const Terrain* land_ = nullptr;
    float exag_ = 1;
    std::vector<Sprite> list_;
    std::vector<std::pair<float, uint32_t>> order_;
    VkDeviceAddress sprites_ = 0;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
};
}  // namespace units
