// Decides what is to be heard: turns the battle, the ground below the camera and the hour into requests to the mixer.
#pragma once
#include "fire.hpp"
#include "mixer.hpp"
#include "raid.hpp"
#include "render/view.hpp"
#include <array>
#include <vector>

namespace sound {

struct Land { float wood = 0, field = 1, village = 0, water = 0, sea = 0; };    // shares of the ground around the point looked at

struct Moment {                                                 // what is shown in one frame
    const sim::Battle *before = nullptr, *now = nullptr;
    float between = 1;
    double speed = 1.0 / 60;                                    // game minutes a real second
    bool paused = true;
    double sceneX = 0, sceneY = 0;                              // the battle's ground on the map
    std::vector<std::array<double, 2>> drawn;                   // where each company is on the picture, map metres; may be empty
    const std::vector<Shot>* shots = nullptr;                   // the minute's fire with muzzles and targets where they are drawn, if anybody draws them
    const std::vector<Raid>* raids = nullptr;                   // likewise
    const app::Reel* reel = nullptr;                            // the clock of the screen; the director keeps its own without one
    double minutes = 300;                                       // since midnight, 1 September 1939
    Camera camera;
    Land land;
    float dt = 1 / 60.0f;                                       // real seconds
};

class Director {
public:
    explicit Director(const Bank& bank) : bank_(bank) {}
    void update(const Moment& m, Mixer& mix);

private:
    struct Impact { double due; Shot shot; bool whistled; };
    struct Wanted { uint32_t id; Play play; float level; };
    struct Cell { int x, y; float ax, ay, weight, shown; bool seen; };
    void battle(const Moment& m, Mixer& mix);
    void moving(const Moment& m, Mixer& mix);
    void ambience(const Moment& m, Mixer& mix);
    void front(const Moment& m, Mixer& mix);
    void fires(const Moment& m);
    void aircraft(const Moment& m, Mixer& mix);
    void shoot(const Shot& s, float after, const Moment& m, Mixer& mix);
    void land(const Shot& s, float after, const Moment& m, Mixer& mix, float louder = 0, float rate = 1);
    void raiding(const Moment& m, double minute, Mixer& mix);
    void want(uint32_t id, const Play& p);
    Play at(const Moment& m, Kind k, float x, float y, float db, float fall = 1);
    float distance(const Play& p) const;
    float level(const Play& p) const;                           // about how loud it will be, against full scale
    void ambient(uint32_t id, Kind k, float db, float share);
    void call(Kind k, float db, float rate, Mixer& mix);        // one animal, somewhere around
    bool chance(float perSecond) { return u() < perSecond * dt_; }
    float u();

    const Bank& bank_;
    Listener ear_;
    std::vector<Shot> plan_;                                    // the minute being shown, in order of time
    size_t next_ = 0;
    std::vector<Impact> flying_;
    app::Reel reel_;
    std::vector<Raid> raids_;                                   // when nobody draws them
    struct Heard { int tick; float px; int plane; bool dive, bombs; float last; };
    std::vector<Heard> planes_;
    std::vector<Cell> cells_;
    std::vector<Wanted> wanted_;
    std::vector<uint32_t> on_;                                  // loops asked for in the last frame
    const sim::Battle* battle_ = nullptr;
    int until_ = -1, from_ = 0;                                 // the shots planned are those between these two, seconds
    double time_ = 0, real_ = 0, minutes_ = -1;                 // battle seconds shown up to; real seconds since the start
    float times_ = 1, dt_ = 0, day_ = 1, fear_ = 0, rate_ = 0;            // speed against real time; what the birds make of it; small arms a second
    double wing_ = 45;                                          // when the next aircraft pass, or passed
    float wingX_ = 0, wingY_ = 0, wingDx_ = 0, wingDy_ = 0;
    bool wingUp_ = false;
    uint64_t dice_ = 1;
};
}  // namespace sound
