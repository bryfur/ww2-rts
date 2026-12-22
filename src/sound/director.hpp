// Decides what is to be heard: turns the fighting and the troops near the camera, the land below it and the hour into
// requests to the mixer. Nothing here may give away what the player does not know: whoever is unseen is heard only as
// fire from his direction, and not at all while he is quiet.
#pragma once
#include "break.hpp"
#include "fire.hpp"
#include "map/weather.hpp"
#include "mixer.hpp"
#include "raid.hpp"
#include "render/view.hpp"
#include "troop.hpp"
#include <vector>

namespace sound {

struct Land { float wood = 0, field = 1, village = 0, water = 0, sea = 0, town = 0; };    // shares of the ground around the point looked at; and 0 to 1, how great a town it is in

struct Ground {                                                 // one ground with troops on it: a battle, or a division in none
    int key = -1;
    const sim::Battle *before = nullptr, *now = nullptr;        // a beat or a minute apart
    float between = 1;
    double x = 0, y = 0;                                        // its corner on the map
    bool fought = true;
    const std::vector<Shot>* shots = nullptr;                   // the fire between the two, with muzzles where they are drawn; null: worked out here
    int from = 0, until = -1;                                   // that fire's time, seconds
    const std::vector<Raid>* raids = nullptr;                   // likewise
    const std::vector<Troop>* troops = nullptr;                 // likewise: one for each company
    const std::vector<Break>* breaks = nullptr;                 // what gives way, if anybody tells
    const std::vector<Fire>* fires = nullptr;                   // vehicles burning, if anybody tells
};
struct Front { double x, y; float weight; };                    // fighting beyond the troops near the camera: map metres; 1 is a division's attack
struct Train { int64_t id; double x, y; float pace; };          // of the railways, near the camera and known to the player

struct Ship {                                                   // near the camera, and known to the player
    int64_t id;
    double x, y;                                                // map metres, her middle
    float length, speed;                                        // metres; metres a second
    float fire = 0, sunk = 0;                                   // how much of her burns; 0 afloat, 1 on the bottom
    bool moored = false;
};
struct Salvo {                                                  // of ships, or at them
    enum What : uint8_t { Gun, Torpedo, Bomb, Charge } what = Gun;
    uint64_t id;
    double at;                                                  // seconds of the calendar: fired, or let go
    double x, y, tx, ty;                                        // map metres
    float flight;                                               // seconds
    int calibre, shots, hits;                                   // millimetres
    bool seen, land;                                            // seen: whoever fires is known to the player; land: it falls ashore
};
struct Machine { uint64_t id; double x, y; float z; int engines; };     // an aircraft that stands, rolls or flies near the camera: map metres, metres above the ground
bool warming(uint64_t machine, double minutes);                 // does this parked aircraft run its engine now, to warm it? For whoever draws the airscrew

struct Moment {                                                 // what is shown in one frame
    std::vector<Ground> grounds;                                // the battle on the table first
    std::vector<Front> fronts;
    std::vector<Train> trains;
    std::vector<Ship> ships;
    std::vector<Salvo> salvos;                                  // of the hour, or as many as one likes: they are played in their seconds
    std::vector<Machine> machines;
    std::vector<Fire> fires;                                    // houses, by src/physics
    float town = 0;                                             // 0 no town, 1 a great city around the place looked at
    bool siege = false;                                         // with the front at its edge: nothing drives, nobody works
    sim::Side player = sim::Side::Germany;
    double speed = 1.0 / 60;                                    // game minutes a real second
    bool paused = true;
    const app::Reel* reel = nullptr;                            // the clock of the screen; the director keeps its own without one
    double minutes = 300;                                       // on the calendar
    double begins = 0;                                          // midnight of the war's first day
    Camera camera;
    Land land;
    const map::Sky* sky = nullptr;                              // the weather where one looks; null: a fair day, as light as the battle says
    float dt = 1 / 60.0f;                                       // real seconds
};

class Director {
public:
    explicit Director(const Bank& bank) : bank_(bank) {}
    void update(const Moment& m, Mixer& mix);
    struct Stats { int grounds = 0, rumbles = 0, loops = 0, singing = 0, work = 0; } stats;       // work: for beats begun in this picture, in companies

private:
    struct Impact { double due; Shot shot; bool whistled; float speed; };       // speed: when it strikes, metres a second
    struct Pass { double due; float x, y, z, rate; };           // a shell going over: map metres
    struct Flown { int tick; float px; int plane; bool dive, bombs; };
    struct Square { int x, y; double ax, ay; float weight; };   // of the map, 3 km wide: the fire from it in this beat, rounds a minute
    struct Place {                                              // what is remembered of a ground, by its key
        int key = -1;
        double x = 0, y = 0;
        int from = 0, until = -1;                               // the shots planned are those between these two, seconds
        bool planned = false, seen = true;                      // planned: `plan` is made; not for one too far away
        double time = 0;                                        // seconds shown up to
        float waited = 0;                                       // real seconds a new beat has waited for its turn
        std::vector<Shot> plan;                                 // in order of time
        size_t next = 0;
        std::vector<Impact> flying;
        std::vector<Pass> passing;
        std::vector<Raid> raids;                                // when nobody draws them
        std::vector<Flown> planes;
        std::vector<Square> squares;
        std::vector<Shot> own;                                  // fire and troops, when nobody draws them
        std::vector<Troop> troops;
    };
    struct Rumble { uint64_t id; double ax, ay; float weight, shown, x, y; };
    struct Wanted { uint64_t id; Play play; float level; };
    // One ground in this frame.
    struct Scene { const Moment& m; const Ground& g; Place& p; const std::vector<Troop>& troops; double t0, t1; };
    void listen(const Moment& m, const Ground& g, Mixer& mix);
    void beat(const Scene& s, Mixer& mix);
    void battle(const Scene& s, Mixer& mix);
    void raiding(const Scene& s, Mixer& mix);
    void moving(const Scene& s, Mixer& mix);
    void over(const Scene& c, const Shot& s, double when);
    void breaking(const Scene& s, Mixer& mix);
    void fires(const Scene& s);
    void shoot(const Scene& c, const Shot& s, float after, Mixer& mix);
    void land(const Scene& c, const Shot& s, float after, Mixer& mix, float louder = 0, float rate = 1);
    void rumble(const Moment& m);
    void ambience(const Moment& m, Mixer& mix);
    void front(const Moment& m, Mixer& mix);
    void trains(const Moment& m);
    void rear(const Scene& s, const Troop& t, float heard, float near, Mixer& mix);        // those who do not fight
    void burning(const std::vector<Fire>& fires, bool houses);
    void sea(const Moment& m, Mixer& mix);                      // sea.cpp
    void machines(const Moment& m);
    void pass(std::vector<Pass>& list, double t0, double t1, Mixer& mix);
    void aircraft(const Moment& m);
    void want(uint64_t id, const Play& p);
    Play at(const Ground& g, Kind k, float x, float y, float db, float fall = 1);
    float distance(const Play& p) const;
    float level(const Play& p) const;                           // about how loud it will be, against full scale
    void ambient(uint32_t id, Kind k, float db, float share);
    void call(Kind k, float db, float rate, Mixer& mix);        // one animal, somewhere around
    float due(double t, double t0) const { return float(std::max(0.0, t - t0) / double(times_)); }
    bool chance(float perSecond) { return u() < perSecond * dt_; }
    float u();
    void strike(Play p, Mixer& mix);                               // plays it, but not the same recording again

    const Bank& bank_;
    Listener ear_;
    std::vector<Place> places_;
    std::vector<Rumble> rumbles_;
    struct Fallen { double due; Salvo s; };
    std::vector<Fallen> falling_;
    std::vector<Pass> over_;                                    // of ships' shells
    double sea_ = -1;                                           // seconds shown up to
    struct Flight { uint64_t id; double x, y; float z, v; bool seen; };
    std::vector<Flight> flights_;
    app::Reel reel_;
    const app::Reel* screen_ = nullptr;
    std::vector<Wanted> wanted_;
    std::vector<uint64_t> on_;                                  // loops asked for in the last frame
    double real_ = 0, minutes_ = -1;                            // real seconds since the start
    size_t work_ = 0;                                           // done for new beats in this picture, in companies
    float times_ = 1, dt_ = 0, day_ = 1, fear_ = 0;             // speed against real time; what the birds make of the noise
    float rate_ = 0, guns_ = 0, rattle_ = 0;                    // small arms, guns and rattles asked for lately, about twice the number a second
    sim::Weather weather_;
    map::Sky sky_;
    bool sure_ = false;                                         // sky_ is the real one
    double wing_ = 45;                                          // when the next aircraft pass, or passed
    float wingX_ = 0, wingY_ = 0, wingDx_ = 0, wingDy_ = 0;
    bool wingUp_ = false;
    uint64_t dice_ = 1;
    uint8_t turn_ = 0;
    uint8_t takes_[kSounds][3] = {};                            // the last ones played, plus one
};
}  // namespace sound
