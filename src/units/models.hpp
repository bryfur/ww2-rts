// Low-poly models of men, horses, guns and vehicles, built in code. x is forward, y left, z up; metres.
// Men and horses have moving parts; their poses are worked out once and read by the vertex shader.
#pragma once
#include "render/view.hpp"
#include <cstdint>
#include <vector>

namespace units {

enum Nation : uint8_t { German, Polish, Soviet };
enum Model : uint8_t {
    // Men, by dress: with a rifle, a light machine gun, bare hands
    GermanRifle, GermanLmg, GermanBare, PolishRifle, PolishLmg, PolishBare, UhlanRifle, UhlanLmg, UhlanBare,
    SovietRifle, SovietLmg, SovietBare, SovietRiderRifle, SovietRiderLmg, SovietRiderBare, Horse,
    Pz1, Pz1Turret, Pz2, Pz2Turret, Pz3, Pz3Turret, Pz4, Pz4Turret, Pz35, Pz35Turret, Pz38, Pz38Turret, PzCommand, Car222, Car222Turret,
    Tks, Tk3, Wz34, Wz34Turret, Tp7, Tp7Turret, VickersTwin, VickersTwinTurret, Vickers47, Vickers47Turret,
    T26, T26Turret, Bt7, Bt7Turret, T28, T28Turret, T28Small, T37, T37Turret, Ba10, Ba10Turret,
    GermanTruck, HalfTrack, PolishTruck, SovietTruck, Motorcycle, Bicycle, PolishCart, Limber, Wagon, Kitchen,
    // Guns: each deployed, then with its trail closed for the road
    Pak36, Pak36Tow, Bofors37, Bofors37Tow, At45, At45Tow, Field75, Field75Tow, German75, German75Tow, InfGun75, InfGun75Tow, InfGun150, InfGun150Tow, Mountain75, Mountain75Tow,
    Howitzer105, Howitzer105Tow, Gun105, Gun105Tow, Howitzer150, Howitzer150Tow, Howitzer100, Howitzer100Tow, Howitzer155, Howitzer155Tow,
    Regimental76, Regimental76Tow, Field76, Field76Tow, Howitzer122, Howitzer122Tow, Howitzer152, Howitzer152Tow, Flak20, Flak20Tow, Flak40, Flak40Tow, Flak76, Flak76Tow,
    GermanHmg, PolishHmg, SovietHmg, Mortar, Mortar50,
    TrainGuns, TrainTurret, TrainAssault, TrainEngine, TrainFlat,
    Foxhole, GunPit, Crater, Crates, ArmsStack, Ju87, Bomb, HorseDraught, kModels
};
constexpr int kParts = 12, kFrames = 16;        // parts of a body; steps in one round of a movement

enum Clip : uint8_t {
    Still,                                      // things without moving parts
    Stand, March, Advance, Run, Kneel, Prone, Hug, SitDown, Ride, Drive, Pedal, Serve, Load, Observe, FallBack_, FallFront, FallSide, HandsUp, Captive,
    HorseStand, HorseWalk, HorseTrot, HorseGallop, HorseFall, kClips
};

// Parts 0 to 11 have bones. A wheel turns about an axle at (ax, az); on a track, ax is the way round it in metres.
constexpr uint32_t kWheel = 100, kTread = 101, kScrew = 102;     // a propeller turns about the line z = az
struct Vertex { Vec3 p, n, c; uint32_t part; float ax = 0, az = 0; };
struct Bone { float m[12]; };                   // three rows of four
struct Models {
    std::vector<Vertex> vertices;
    std::vector<Bone> bones;                    // kClips * kFrames * kParts
    struct Range { uint32_t first, count; } range[kModels][2];      // near and far
    Models();
};
constexpr bool man(Model m) { return m < Horse; }
constexpr bool horse(Model m) { return m == Horse || m == HorseDraught; }         // under a rider; in harness
constexpr bool lmg(Model m) { return man(m) && m % 3 == 1; }
constexpr Model bareAs(Model m) { return Model(m / 3 * 3 + 2); }        // the same man without his weapon
constexpr Model bareOf(Nation n) { return n == German ? GermanBare : n == Polish ? PolishBare : SovietBare; }
constexpr bool gun(Model m) { return m >= Pak36 && m <= Flak76Tow; }
// On tracks alone: it can turn where it stands.
constexpr bool tracked(Model m) { return (m >= Pz1 && m <= PzCommand) || m == Tks || m == Tk3 || (m >= Tp7 && m <= T37Turret); }
constexpr bool towed(Model m) { return gun(m) && (m - Pak36) % 2; }
// Where a turret sits on its hull, and where the muzzle is from the model's own origin.
struct Mount { Model turret; Vec3 at; };
bool turretOf(Model hull, int k, Mount& out);
Vec3 muzzleOf(Model m);
// Where a shot leaves a gun or vehicle, along its own axes, when it aims that far to the left of straight ahead. `turns`:
// a turret did the aiming; else the whole thing has to point there. Everything that needs a muzzle asks here.
// What somebody does that only the men from Blender can show: a movement of the file by its name, and the Clip that stands in for it.
// Where a name has several kinds (Eat, Eat.1 ...) each man has his own of them.
enum Act : uint8_t { NoAct, Eats, LiesDown, LiesAsleep, Talks, Smokes, Sleeps, Sentry, Warms, Grooms, Digs, PullsGun, Trots, Gallops, Grazes, Cleans, Mends, Writes, GetsUp, GoesProne, KneelsUp, KneelsDown, FiresHmg, FeedsHmg, LaysMortar, DropsBomb, Loads, Carries, SetsMount, SetsGun, SetsBelt, Crawls, Flinches, Ducks, Signals, kActs };
struct ActIs { const char* name; Clip like; };                  // for packed.hpp: actOf()
const ActIs& actIs(uint8_t act);

// look, who: as in Figures::Pose. weapon: of a vehicle, 0 its machine guns, 1 its gun; of a train the how manieth turret.
// lift: how far the barrel is raised.
Vec3 muzzleAt(Model hull, uint16_t look, uint32_t who, float aim, int weapon, bool& turns, float lift = 0);
extern bool (*packedMuzzle)(Model hull, uint16_t look, uint32_t who, float aim, int weapon, Vec3& out, bool& turns, float lift);     // asked first, if set: the model from Blender, if there is one

}  // namespace units
