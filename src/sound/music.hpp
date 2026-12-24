// The score. Two things that know nothing of each other: Music reads, unpacks and plays, at most two pieces at a time, one going
// out while the next comes in; Programme decides what is played, and above all when nothing is. The pieces, how they are written and
// where their files come from: docs/sound.md.
#pragma once
#include "cue.hpp"
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

struct stb_vorbis;

namespace sound {

enum class Piece : uint8_t { Title, Peace, Nearing, War, Night, Winter, Battle, Alarm, Lament, Dead, End, Count };
constexpr size_t kPieces = size_t(Piece::Count);
const char* name(Piece p);                                      // and of its file, without the .ogg

class Music {
public:
    ~Music() { close(); }
    void open(std::string folder, bool own);                    // own: a thread of its own unpacks; else whoever calls work(). Nothing is read before a piece is wanted
    void close();

    // ---- Whoever decides: one thread ----
    void start(Piece p, float fade = 0);                        // whatever still plays should have been stopped: with two under way the older is cut short
    void stop(float seconds);                                   // all of it, softly
    void level(float gain, float seconds);                      // of the newest piece
    bool playing() const;                                       // something sounds, or is on its way
    bool have(Piece p) const { return !missing_[size_t(p)].load(std::memory_order_relaxed); }       // false once its file was not found

    void work();                                                // unpacks ahead

    // ---- The rendering side: one thread; no lock, no allocation ----
    bool render(float* stereo, size_t frames);                  // writes; false: silence, and nothing was written

private:
    static constexpr size_t kRing = size_t(1) << 18;            // frames: five seconds
    enum State : uint8_t { Free, Wanted, Plays, Over };         // whoever decides: Free to Wanted; the unpacking: Wanted to Plays, Over to Free; the rendering: Plays to Over
    struct Deck {
        std::atomic<uint8_t> state{Free};
        Piece piece = Piece::Title;
        std::atomic<float> want{0}, seconds{0};                 // where its level goes, and how long from nothing to full
        float now = 0;                                          // 0 to 1, of the rendering side
        std::vector<uint8_t> file;
        stb_vorbis* v = nullptr;
        std::vector<float> ring;
        std::atomic<uint64_t> written{0}, read{0};
        std::atomic<bool> all{false};                           // unpacked to its end
    };
    void unpack(Deck& d);
    bool begin(Deck& d);
    static void clear(Deck& d);

    std::string folder_;
    std::array<Deck, 2> deck_;
    size_t newest_ = 0;
    std::array<std::atomic<bool>, kPieces> missing_{};
    std::thread own_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool stop_ = false;
};

// What goes on, as far as the music is concerned.
struct Situation {
    bool title = false;                                         // the front page, or the choice of a country
    bool war = false;                                           // the player's country is in one
    bool tense = false;                                         // others are, or a crisis is open
    bool night = false, winter = false;                         // where one looks
    bool quiet = false;                                         // at war, and hardly anybody attacks
    bool low = false;                                           // close over the land: one wants to hear that
    float near = 0;                                             // 0 over the map, 1 down among men who fight
    int game = 0;                                               // another number: another war was begun or opened
};

class Programme {
public:
    explicit Programme(Music& m) : music_(m) {}
    void update(const Situation& s, double now);                // real seconds
    void event(Event e);
    void eventOver();
    void on(bool yes);
    bool on() const { return on_; }
    int now() const { return playing_; }                        // Piece, or -1

private:
    void begin(Piece p, double now, float fade = 0);
    void leave(double now, float fade, double silence);
    bool choose(const Situation& s, double now);
    double roll(double a, double b);                            // some number between them

    Music& music_;
    bool on_ = true, before_ = false;
    int playing_ = -1, game_ = -1;
    double began_ = 0, silent_ = 0, now_ = 0;                   // silent_: nothing begins before
    std::array<double, kPieces> last_ = [] { std::array<double, kPieces> a; a.fill(-1e9); return a; }();       // when each was played
    Situation was_;
    double nearFor_ = 0, farFor_ = 0;
    int event_ = -1, lastEvent_ = -1;                           // one that waits for its piece
    double eventAt_ = 0, lastEventAt_ = -1e9;
    float level_ = 1;                                           // of what plays
    bool picture_ = false;                                      // of an event, still on the table
    uint32_t seed_ = 1936;
};
}  // namespace sound
