// Draws every man, horse, gun and vehicle near the camera.
#pragma once
#include "app/game.hpp"
#include "field.hpp"
#include <cstdlib>
#include <cstring>
#include <memory>

namespace units {

// What both the figures and the fire of a company need to know in a frame.
struct Moment {
    double ex, ey, ez;                          // the eye, map metres
    double ox, oy;                              // the battle's corner on the map
    float f;                                    // share of the beat
    double t;                                   // game time in seconds
    const app::Reel* reel;                      // seconds on screen: everything with an age or a beat runs by this
    float hurry;                                // game seconds in one on screen, over how much larger than life things are drawn here
    float secs = 60;                            // how long the beat is, game seconds
    const Land* land = nullptr;                 // what lies on this ground: a heap of rubble lifts whoever stands on it
    float people = 1;                           // 0 when the clock runs so fast that counters stand for men and vehicles, 1 when they are drawn
    // Seconds on screen since a minute of the game's clock.
    float since(double minute) const { return float(reel->since(minute * 60)); }
    float planes[5][4];
    bool sees(float x, float y, float z, float r) const {       // from the eye
        for (auto& p : planes) if (p[0] * x + p[1] * y + p[2] * z + p[3] < -r * std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2])) return false;
        return true;
    }
};
Moment momentOf(const app::View& v, const app::Game& g);

// Troops on a piece of ground: a battle, or a division somewhere else. Each has a field of its own, and all are drawn alike.
struct Stage {
    virtual ~Stage() = default;
    int key = -1;                               // whatever the game calls it
    bool open = false;                          // the battle on the table: the one the player leads and hears
    std::shared_ptr<const sim::Battle> before, now;     // a beat or a minute apart
    float f = 1;                                // how much of it has been shown
    double ox = 0, oy = 0;                      // the ground's corner on the map
    bool fought = true;                         // by the battle's rules
    Field field;
    std::vector<app::Game::Spot> drawn;         // where each company is seen, map metres
    std::shared_ptr<const sim::Battle> watched; // `now` when eyes[1] was made
    std::vector<int16_t> eyes[2];               // what our side knows of each at both ends, as Company::seen; of a stand that is not fought
    Moment m;                                   // this frame, for this ground
    double minutes() const { return (before->seconds() + double(f) * (now->seconds() - before->seconds())) / 60; }
};
// What the player's side knows of a company, as Company::seen. EVERYTHING that shows or names one asks here.
float knows(const Stage& s, sim::Side player, int company);
// How much of it he sees: 0 none, 1 all of it.
float known(const Stage& s, sim::Side player, int company);
// Every company as it is drawn, for src/sound: hearing.cpp.
void troops(const Stage& s, sim::Side player, std::vector<sound::Troop>& out);
void wrecks(const Stage& s, sim::Side player, std::vector<sound::Break>& breaks, std::vector<sound::Fire>& fires);

constexpr float kSkyReach = 14000;

class Figures {
    friend class Trains;
    friend class Things;
    friend class Digger;
public:
    void init(app::View& v);
    void shutdown(Gpu& gpu);
    void begin(app::View& v, const Moment& m);  // then add() every stage, then end()
    void add(app::View& v, const app::Game& g, Stage& s);
    void end(app::View& v);
    void shadow(app::View& v) { draw(v, true); }
    void draw(app::View& v, bool sun = false);
    void parade(app::View& v, const Moment& m); // all models in rows, to look at them; WW2_PARADE=1
    int count = 0;
    struct Mark { float x, y, z, size, light; Nation nation; };
    std::vector<Mark> marks;                    // lighter ground under whoever stands on it; light below 0: darker
    // Three ways to make a company clearer from 150 to 900 m, for the owner to choose from; none is on. WW2_MEN with any of these letters:
    // l men and horses a quarter larger; s a soft dark place under each; t cloth darker on pale ground; o the section one points at has an outline and a line of words.
    static bool trial(char letter) { static const char* on = std::getenv("WW2_MEN"); return on && std::strchr(on, letter); }
    struct Member { double x, y; float z, size; const Track* of; int16_t squad; };
    bool stubble_ = false;                      // the corn is in and not yet ploughed under
    std::vector<Member> members;                // riflemen near the camera, only for the outline
    void outline(app::View& v, const std::vector<std::unique_ptr<Stage>>& stages) const;
private:
    struct Figure { float x, y, z, yaw; uint32_t up, pose; float scale; uint32_t tint; float travel = 0; };
    // What a thing on the ground is doing, beyond where it stands. Everything that is drawn goes through show(): whoever has
    // other models for it takes over there.
    static constexpr float kNoShot = 1e9f;
    struct Pose {
        uint8_t clip = Still;
        float phase = 0;                        // of the movement, 0..1 and round again
        float aim = 0;                          // where turrets point, from east to the left; if `aims`. Else straight ahead
        bool aims = false;
        float stow = 0;                         // of an aircraft: 1 standing on its wheels, 0 in the air
        float lift = 0;                         // how far a gun's barrel is raised, radians
        float recoil = 0;                       // 1 at the shot, 0 at rest
        float shot = kNoShot;                   // seconds on screen since his own shot that is nearest in time; below 0: it is still to come
        int8_t outside = -1;                    // the commander looks out: 0 through his glasses, 1 with his hands on the hatch; -1 not
        Nation nation = German;                 // his, and that of whoever serves it
        bool burnt = false, thrown = false;     // a wreck; its turret knocked off its ring ...
        float flung = 1e9f;                     // ... so many seconds ago on the screen
        uint16_t act = 0;                       // packed.hpp: a movement of the pack, in place of clip where it is there
        uint16_t look = 0;                      // looks.hpp: a model of the pack that enum Model has no name for
        int number = 0;                         // painted on a tank: company, platoon, vehicle; 0: none
        uint32_t rides = 0;                     // how a vehicle's body and front wheels stand: Models::rides()
        uint8_t holds = 0;                      // what he carries, if the movement does not say: 1 a machine gun's mount, 2 the gun itself, 3 a round
        bool timed = false;                     // phase is meant as it is, also for what goes round and round
        Memory* memory = nullptr;               // of this man; without it movements change at a stroke
        uint32_t who = 0;                       // a number of his own, the same for ever: which face, load or number he has
    };
    void show(Model m, float dist, Figure f, const Pose& p);
    void usePack(app::View& v);                 // packed.cpp: what the file of models from Blender has
    bool packed(Model m, float dist, const Figure& f, const Pose& p);        // drawn from there; false if it is not in it
    render::Models* pack_ = nullptr;
    double clock_ = 0;                          // seconds on screen
    void add(Model m, float dist, const Figure& f);
    void tread(Model m, const Figure& f, const Pose& p) const;      // the grass and corn under it: render/trodden.hpp
    render::Trodden* trodden_ = nullptr;
    double ex_ = 0, ey_ = 0;                    // the eye, map metres
    void draw(app::View& v, Field& field, const Moment& m, Track& t, uint32_t seed, float share);
    void aircraft(app::View& v, Field& field, const Moment& m);
    float ground(const app::View& v, const Moment& m, float x, float y) const { return v.terrain.groundAt(m.ox + x, m.oy + y) + (m.land ? m.land->heap(x, y) : 0); }
    void slope(const app::View& v, const Moment& m, float x, float y, float r, float& nx, float& ny) const;
    static uint32_t frameOf(uint8_t clip, float phase) { return uint32_t(clip) * kFrames + uint32_t(phase * kFrames) % kFrames; }
    Models models_;
    Buffer mesh_, bones_;
    Pipeline pipeline_, shadow_;
    std::vector<Figure> list_[kModels][2];
    struct Batch { uint32_t vertex, vertices, first, count; };
    std::vector<Batch> batches_;
    Buffer figures_;                            // of this frame
    float pixel_ = 0.001f;
    int frame_ = 0;
    bool review_ = false;
    // How a vehicle, gun or cart stands on the ground at this moment, and those who sit on it with it. `kick`: seconds since it fired.
    void ride(const app::View& v, const Track& t, size_t item, const Moment& m, float size, float kick, float aim, bool fine, Body& o, Figure& f) const;
    physics::Pose poseOf(const Track& t, size_t item, float f, float size) const;
    std::vector<sound::Arm> arm_;               // of kick_
    std::vector<float> lift_;                   // the same for its barrel; below 0: none
    std::vector<float> at_;                     // where that shot goes, from east to the left
    std::vector<float> shot_, kick_;            // of the company being drawn, by item: Pose::shot, and the same for guns alone
};
}  // namespace units
