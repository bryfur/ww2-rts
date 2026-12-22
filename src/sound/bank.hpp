// Every sound in the game, computed at start-up: no files, no licences. Mono, 16 bits, computed at 48 kHz and kept at no
// more than it needs.
#pragma once
#include <atomic>
#include <cstdint>
#include <vector>

namespace sound {
constexpr int kRate = 48000;

enum Kind : uint8_t {
    // Shots, each close by and as heard from a kilometre or more
    kRifle, kRifleFar, kMg34, kMg34Far, kMg13, kMg13Far, kWz30, kWz30Far, kWz28, kWz28Far, kHotchkiss, kHotchkissFar,
    kGun20, kGun20Far, kGun37, kGun37Far, kGun75, kGun75Far, kGun105, kGun105Far, kMortar,
    // What arrives
    kBurstSmall, kBurst75, kBurst105, kBurstFar, kWhistle, kDive, kSnap, kRicochet, kClang, kWreck,
    // Many at once, too far off to tell apart
    kCrackle, kThunder, kBarrage,
    // Things that move: loops
    kEngineLight, kEngineHeavy, kEngineCar, kMotorcycle, kIdle, kTracks, kHooves, kMarch, kWagon, kCamp, kLorries, kSteam, kSteamIdle, kBomber, kFire,
    kNeigh, kSteamWhistle,
    // The land: loops, then single calls
    kWindField, kWindTrees, kWindHigh, kGrasshoppers, kCrickets, kSea, kWater,
    kRobin, kTit, kLark, kCrow, kPigeon, kOwl, kDog, kHen, kRooster, kBell,
    // The staff room
    kPaper, kPencil, kStamp, kTelephone, kTypewriter,
    // Weather and what it makes of the ground: loops
    kRainGrass, kRainLeaves, kRainRoof, kRainCanvas, kMud, kSnow,
    // What a shell does besides bursting: passing over, and what gives way under it; fires; tracks on what is left
    kRush, kRoof, kWall, kTree, kFence, kSplinters, kTiles, kBlaze, kRubble,
    // Behind the front: feet that drag, people with prams and handcarts, a field kitchen, a dump, a railhead, an airfield
    kFeet, kPeople, kCow, kKitchen, kCrates, kShunt, kAero,
    // The sea: heavy guns over water, what they throw up, and ships
    kShipGun, kShipGunFar, kColumn, kShip, kHull, kHarbour, kFoghorn, kGroan, kGull,
    // A town that lives; the last of a tank; the desk
    kCity, kTram, kTurret, kTelegram, kSlide,
    // Many men together, without words: only made if asked for. A single one shouting was tried and left out: too clean, a machine's voice
    kMurmur, kCheer, kSong,
    kSounds
};
const char* name(Kind k);
int kept(Kind k);                                               // samples a second it is kept at

struct Sound {
    std::vector<int16_t> pcm;                                   // peak at 0.9 of full scale
    double step = 1;                                            // samples kept for each of the 48,000 a second
    float rms = 0;                                              // of a loop: level against full scale
    bool loop = false;
};
class Bank {
public:
    // Some seconds of work in all; may be called on any thread. Small, for a browser: nothing above 11 kHz, and half as many
    // of each kind. Whole, for tests: everything at 48 kHz.
    enum Size : uint8_t { Small, Usual, Whole };
    void make(int threads = 3, bool voices = false, Size size = Usual);
    void stop() { stop_ = true; }                               // from another thread: give up making
    bool ready() const { return ready_.load(std::memory_order_acquire); }
    const std::vector<Sound>& of(Kind k) const { return sounds_[k]; }
    void set(Kind k, std::vector<Sound> s) { sounds_[k] = std::move(s), ready_ = true; }       // before use; for tests
    size_t bytes() const;

private:
    std::vector<Sound> sounds_[kSounds];
    std::atomic<bool> ready_{false}, stop_{false};
};
}  // namespace sound
