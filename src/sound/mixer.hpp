// The mixer. One thread asks for sounds, another renders them; between them is a ring of plain commands, so the
// rendering side never waits for a lock and never allocates. It knows nothing of the battle or of the sound device.
#pragma once
#include "bank.hpp"
#include "cue.hpp"
#include <array>
#include <atomic>
#include <memory>

namespace sound {

constexpr float kSpeed = 343;                                   // of sound, metres a second at 20 degrees

struct Listener { float x = 0, y = 0, z = 0; float yaw = 0; };  // map metres; yaw 0 looks north, as the camera does

struct Play {
    Kind kind;
    uint8_t variant = 0;                                        // taken modulo what there is
    Bus bus = Bus::Battle;
    bool placed = true;                                         // in the world; otherwise `x` is the pan, -1 left .. 1 right
    bool late = true;                                           // placed single sounds: heard after the time sound needs
    float x = 0, y = 0, z = 0;                                  // map metres
    float gain = 1;                                             // peak at 100 m, or as heard if not placed
    float rate = 1;                                             // speed of the recording, and so its pitch
    float hurry = 1;                                            // divides the time on the way: of a clock that runs fast
    float after = 0;                                            // seconds from now, before it leaves the gun
    float near = 25;                                            // metres: no louder than from here
    float fall = 1;                                             // 1: half as loud at twice the distance; less carries farther
};

class Music;
class Mixer {
public:
    explicit Mixer(const Bank& bank);

    // ---- The asking side: one thread ----
    bool play(const Play& p);                                   // false: the ring is full, the sound is lost
    // A continuous sound with a name of its own. Say it every frame it should go on; gain 0 lets it fade and end.
    bool loop(uint64_t id, const Play& p);
    bool listen(const Listener& l);
    bool hold(bool still);                                      // the battle stands still: its sounds stop where they are
    void volume(Bus b, float v) { volume_[size_t(b)].store(v * v, std::memory_order_relaxed); }     // v is loudness; squared, power
    void master(float v) { master_.store(v * v, std::memory_order_relaxed); }

    void score(Music* m) { music_ = m; }                        // before the first render(); it is heard on Bus::Music

    void tally(double* power) { tally_ = power; }               // for measuring: kSounds sums, of what each kind of sound adds before the battle is ridden
    void ride(bool on) { riding_.store(on, std::memory_order_relaxed); }        // off: the battle at its true level, for measuring

    // ---- The rendering side: one thread ----
    void render(float* stereo, size_t frames);

    // ---- For anybody ----
    struct Stats { int voices, most; uint64_t dropped; float reduction; };      // reduction: how far the limiter holds it down, 0..1
    Stats stats() const { return {voices_.load(), most_.load(), lost_.load() + dropped_.load(), reduction_.load()}; }

    static constexpr int kVoices = 256;                         // heard at once
    static constexpr int kSpare = 48;                           // fading out to make room
    static constexpr size_t kBlock = 128;

private:
    struct Command { enum Op : uint8_t { Start, Loop, Listen, Hold } op; bool still; uint64_t id; Play play; Listener ear; };
    struct Voice {
        const Sound* sound = nullptr;                           // null: free
        Play p;
        uint64_t id = 0;                                        // of a loop, 0 for a single sound
        double at = 0;                                          // where in the recording
        double start = 0;                                       // on the clock of its bus, seconds
        bool running = false, dying = false;
        float gl = 0, gr = 0, send = 0, dl = 0, dr = 0;         // gains, echo and delays between the ears, as the last block ended
        float gain = 0, rate = 1;                               // loops glide to p.gain and p.rate
        float l1 = 0, l2 = 0, r1 = 0, r2 = 0, cut = 0;          // low-pass state and coefficient
    };
    struct Heard { float gl, gr, dl, dr, cut, send, far; };
    Heard hear(const Voice& v) const;
    bool push(const Command& c);
    void take();
    void begin(const Command& c);
    void mix(Voice& v, float* bus, float* wet, double clock);
    void echo(const float* in, float* out);
    void finish(float* out);
    void block(float* out);

    const Bank& bank_;
    Music* music_ = nullptr;
    double* tally_ = nullptr;
    static constexpr size_t kRing = 4096;
    std::array<Command, kRing> ring_;
    std::atomic<size_t> head_{0}, tail_{0};
    std::atomic<float> volume_[size_t(Bus::Count)], master_{1};
    std::atomic<bool> riding_{true};
    std::atomic<int> voices_{0}, most_{0};
    std::atomic<uint64_t> lost_{0}, dropped_{0};
    std::atomic<float> reduction_{0};

    // Everything below belongs to the rendering side.
    std::array<Voice, kVoices + kSpare> voice_;
    Listener ear_;
    float sinYaw_ = 0, cosYaw_ = 1;
    double clock_[size_t(Bus::Count)] = {};                     // seconds rendered; the battle's stands still when held
    bool still_ = false;
    float held_ = 0;                                            // 0 battle silent, 1 heard
    float busGain_[size_t(Bus::Count)] = {}, masterGain_ = 0;
    float own_[size_t(Bus::Count)] = {};                        // volumes that count for each voice: the battle's, the troops', the men's
    float ride_ = 1, power_ = 0;                                // the ear gets used to a loud battle
    float guns_ = 0, words_ = 0;                                // how far the music steps back, 0 to 1: behind the battle; behind the desk

    static constexpr int kLines = 8;
    std::array<std::vector<float>, kLines> line_;               // echo
    size_t lineAt_[kLines] = {};
    float lineLow_[kLines] = {};
    static constexpr size_t kAhead = 256;                       // the limiter sees this far ahead
    float ahead_[kAhead * 2] = {}, want_[kAhead] = {}, smooth_[kAhead] = {};
    size_t aheadAt_ = 0;
    double smoothSum_ = 0;
    float release_ = 1;
    size_t mins_[kAhead + 1] = {}, minHead_ = 0, minCount_ = 0;
    uint64_t count_ = 0;
    float carry_[kBlock * 2] = {};
    size_t carried_ = 0;
};
}  // namespace sound
