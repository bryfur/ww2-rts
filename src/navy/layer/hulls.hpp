// Ships as one sees them from near: hulls, wakes, smoke, the fire of their guns and what falls into the sea. Draws Game::vessels and the
// salvoes of the hour (navy::Navy::salvoes, blows); decides nothing.
//
// Everything is worked out anew in each frame from the state of the war and the time: a wake from the way she came, turrets from the salvoes
// to come and those fired, smoke from where she was when it left the funnel. Nothing is added up, so whoever looks twice at the same second
// sees the same. What moves with the ship runs by the game's clock; flashes and splashes last their seconds on the screen (app::Reel).
#pragma once
#include "app/game.hpp"
#include "navy/navy.hpp"
#include "units/fire.hpp"
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace navy {
class Hulls {
public:
    void init(app::View& v);
    void update(app::View& v, app::Game& g);                    // once a frame, before any pass: adds to v.models
    void draw(app::View& v, app::Game& g);                      // inside the main pass
    void shutdown(Gpu& gpu);
    static constexpr double kReach = 60000;                     // metres of camera distance; beyond, only counters
private:
    static constexpr int kSteps = 40;                           // STEPS in shaders/navy_sea.glsl
    struct Hull { Vec3 at; float heading, length, half, speed, seed, side, house, foam, sunk, line[12]; };       // Hull there
    struct Way { float x, y, back, wide; };
    struct Splash { Vec3 at; float high, wide, age, seed; uint32_t kind; Vec3 axis; float alpha; };              // Splash in shaders/navy_spray.vert
    enum : uint32_t { Column, Foam, Track, Beam, Lamp };        // Lamp: its colour stands in axis
    // What a model has that we need: worked out once.
    struct Muzzle { std::string name; Vec3 at; float rest, least, most, length; int turret; bool main; };        // rest: where it looks, radians from ahead
    struct Look { float length = 100, half = 8, side = 5, high = 25, line[12]; std::vector<Muzzle> muzzles; std::vector<Vec3> funnels, lights; int sunk = -1, capsized = -1, broken = -1, falls = 1; };      // her wrecks; falls: on her side with the decks to port (1) or starboard
    // A ship in this frame.
    struct Seen {
        const app::Vessel* o; const Look* k; const Ship* ship;
        Vec3 at; float c, s, far;                               // from the eye; her heading's cosine and sine; metres to her
        float speed, size, sink, trim, list, roll;                     // radians: bow up, to port
        double lag[kSteps][2]; float back[kSteps];              // the way she came, metres from the eye
        float aim = 0, pitch = 0, ready = 0, kick = 0;          // her guns: bearing from the bow, height, 1 when they are laid
        uint32_t hash;
        bool wreck = false;                                     // drawn as one
        Vec3 of(Vec3 p) const;                                  // from a place on her to one from the eye
        void was(double metres, float& x, float& y) const;      // her middle so many metres ago
    };
    const Look& lookOf(app::View& v, int model, const std::string& name);
    struct Laid { float aim = 0, pitch = 0, ready = 0, kick = 0; };
    Laid lay(const Navy& n, const std::vector<int>& salvoes, int calibre, int range, double x0, double y0, float heading, double t) const;
    Pose pit(const Navy& n, const Battery& b, int gun) const;   // where a gun of a battery on the shore stands
    void batteries(app::View& v, const Navy& n);
    void fell(app::View& v, const Navy& n);
    void mist(app::View& v, const Navy& n);
    void water(const Seen& q);
    void smoke(const Seen& q, Vec3 from, float radius, float dark, float thick, float life, uint32_t hash);
    void funnels(const Seen& q);
    void fires(const Seen& q);
    void salvo(app::View& v, app::Game& g, const Salvo& s, int number, bool past);      // past: of the hour before
    void lights(const Navy& n);                                 // who is lit up in the dark, and by whom
    void stars();
    uint32_t thrown(const Seen& q) const;
    void night(app::Game& g, const Seen& q);                    // searchlights; ships that hide nothing carry lights
    void signals(app::Game& g, const Seen& q);
    static Pose then(const Navy& n, int ship, double second);   // also before the hour that is laid out
    const Salvo& fired(const Navy& n, int i) const { return i >= 0 ? n.salvoes[size_t(i)] : n.before.salvoes[size_t(~i)]; }      // as by_ counts them
    int wreckOf(const Look& k, Cause c, uint32_t hash) const;
    void broadside(app::Game& g, const Salvo& s, double second, int number, float age);
    void falls(app::View& v, app::Game& g, const Salvo& s, double second, int number, float since);
    void lamp(Vec3 at, float size, Vec3 colour, float strength);
    void splash(Vec3 at, float high, float wide, float age, uint32_t hash);
    const Seen* find(int ship) const { for (auto& q : seen_) if (q.o->key == ship) return &q; return nullptr; }

    std::unordered_map<int, Look> looks_;
    std::vector<Seen> seen_;
    struct Torn { Vec3 at; float age; uint32_t hash; float length, c, s; };
    struct Beam_ { int by, at; Vec3 from, to; };                // from: from her towards the searchlight; to: where she is, from the eye
    struct Star { Vec3 at; float on; uint32_t hash; };
    std::vector<Beam_> beams_;
    std::vector<Star> stars_;
    std::vector<Torn> torn_;                                    // ships that broke in two a moment ago
    std::vector<Hull> hulls_;
    std::vector<Way> ways_;
    std::vector<Splash> splashes_;
    std::vector<std::vector<int>> by_;                          // [ship, then battery]: the salvoes, in order; those of the hour before as ~number
    std::unordered_map<uint64_t, std::vector<Pose>> felled_;    // [tile of houses and trees]: the guns that no tree may stand before
    size_t shore_ = 0; bool fells_ = false;                     // how many batteries that was worked out for; the land asks us
    int hour_ = -1; size_t many_ = 0, past_ = 0;
    units::Fire fire_;
    units::Moment m_;
    double second_ = 0, now_ = 0;                               // of the hour; of the calendar
    const render::Pack* pack_ = nullptr;
    const Terrain* land_ = nullptr;
    float wind_[2] = {3, 1}, blow_ = 3;                         // metres a second
    Pipeline sea_, spray_;
    Slice<Hull> hullsAt_{};
    Slice<Way> waysAt_{};
    Slice<Splash> splashesAt_{};
};
}  // namespace navy
