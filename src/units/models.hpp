// Low-poly models of men, horses, guns and vehicles, built in code. x is forward, y left, z up; metres.
// Men and horses have moving parts; their poses are worked out once and read by the vertex shader.
#pragma once
#include "render/view.hpp"
#include <cstdint>
#include <vector>

namespace units {

enum Model : uint8_t {
    GermanRifle, GermanLmg, GermanBare, PolishRifle, PolishLmg, PolishBare, Horse,
    Pz1, Pz1Turret, Pz2, Pz2Turret, Pz4, Pz4Turret, PzCommand, Car222, Car222Turret, Tks, Wz34, Wz34Turret,
    GermanTruck, PolishCart, Motorcycle, Limber,
    Pak36, Pak36Tow, Bofors37, Bofors37Tow, Field75, Field75Tow, Howitzer105, Howitzer105Tow, GermanHmg, PolishHmg, Mortar,
    TrainGuns, TrainTurret, TrainAssault, TrainEngine, TrainFlat,
    Foxhole, GunPit, Crater, Crates, ArmsStack, Ju87, Bomb, kModels
};
constexpr int kParts = 12, kFrames = 16;        // parts of a body; steps in one round of a movement

enum Clip : uint8_t {
    Still,                                      // things without moving parts
    Stand, March, Advance, Run, Kneel, Prone, Hug, SitDown, Ride, Drive, Serve, Load, Observe, FallBack_, FallFront, FallSide, HandsUp, Captive,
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
inline bool man(Model m) { return m <= PolishBare; }
// Where a turret sits on its hull, and where the muzzle is from the model's own origin.
struct Mount { Model turret; Vec3 at; };
bool turretOf(Model hull, int k, Mount& out);
Vec3 muzzleOf(Model m);

}  // namespace units
