#include "music.hpp"
#include "bank.hpp"
#include "levels.hpp"
#include "map/source.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#define STB_VORBIS_HEADER_ONLY
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#include "stb_vorbis.c"

namespace sound {
const char* name(Piece p) {
    static const char* const n[] = {"title", "peace", "nearing", "war", "night", "winter", "battle", "alarm", "lament", "dead", "end"};
    static_assert(std::size(n) == kPieces);
    return n[size_t(p)];
}

// ---- Playing ---------------------------------------------------------------------------------------------------------------
void Music::open(std::string folder, bool own) {
    folder_ = std::move(folder);
    if (own) own_ = std::thread([this] {
        map::later = true;                                      // over a line to a server: the land first
        std::unique_lock l(mutex_);
        while (!stop_) {
            l.unlock();
            work();
            l.lock();
            if (stop_) break;
            if (playing()) wake_.wait_for(l, std::chrono::milliseconds(200)); else wake_.wait(l);
        }
    });
}
void Music::close() {
    if (own_.joinable()) { { std::lock_guard l(mutex_); stop_ = true; } wake_.notify_one(), own_.join(); }
    for (Deck& d : deck_) clear(d), d.state = Free;
}
void Music::start(Piece p, float fade) {
    size_t k = deck_[newest_].state.load(std::memory_order_acquire) == Free ? newest_ : 1 - newest_;
    Deck& d = deck_[k];
    if (d.state.load(std::memory_order_acquire) != Free) { d.want = 0, d.seconds = 0.05f; return; }      // two still go out: whoever decides asks again
    d.piece = p, d.want = 1, d.seconds = fade, newest_ = k;
    { std::lock_guard l(mutex_); d.state.store(Wanted, std::memory_order_release); }
    wake_.notify_one();
}
void Music::stop(float seconds) { for (Deck& d : deck_) if (d.state != Free) d.seconds = seconds, d.want = 0; }
void Music::level(float gain, float seconds) { if (Deck& d = deck_[newest_]; d.want > 0) d.seconds = seconds, d.want = std::max(gain, 0.01f); }
bool Music::playing() const { return std::any_of(deck_.begin(), deck_.end(), [](const Deck& d) { return d.state.load(std::memory_order_acquire) != Free; }); }

void Music::clear(Deck& d) {
    if (d.v) stb_vorbis_close(d.v), d.v = nullptr;
    d.file = {}, d.ring = {}, d.written = d.read = 0, d.all = false, d.now = 0;
}
bool Music::begin(Deck& d) {
    const auto source = map::openSource(folder_ + "/" + name(d.piece) + ".ogg");
    if (!source || source->size() > (32u << 20)) return false;
    std::vector<uint8_t> room;
    const uint8_t* at = source->read(0, size_t(source->size()), room);
    if (!at) return false;
    d.file.assign(at, at + source->size());
    int error = 0;
    d.v = stb_vorbis_open_memory(d.file.data(), int(d.file.size()), &error, nullptr);
    if (!d.v) return false;
    const stb_vorbis_info i = stb_vorbis_get_info(d.v);
    if (i.sample_rate != unsigned(kRate) || i.channels != 2) return false;
    d.ring.assign(kRing * 2, 0.0f);
    return true;
}
void Music::unpack(Deck& d) {
    for (;;) {
        const uint64_t w = d.written.load(std::memory_order_relaxed), room = kRing - (w - d.read.load(std::memory_order_acquire));
        if (d.all || room < 4096) return;
        const size_t at = size_t(w % kRing), n = std::min<size_t>(4096, kRing - at);
        const int got = stb_vorbis_get_samples_float_interleaved(d.v, 2, d.ring.data() + at * 2, int(n * 2));
        if (got <= 0) { d.all.store(true, std::memory_order_release); return; }
        d.written.store(w + uint64_t(got), std::memory_order_release);
    }
}
void Music::work() {
    for (Deck& d : deck_) {
        const uint8_t s = d.state.load(std::memory_order_acquire);
        if (s == Wanted) {
            if (d.want == 0 || !begin(d)) {                     // no longer wanted, or not to be had
                if (d.want > 0) missing_[size_t(d.piece)] = true;
                clear(d), d.state.store(Free, std::memory_order_release);
                continue;
            }
            d.now = d.seconds > 0 ? 0 : 1;
            unpack(d), d.state.store(Plays, std::memory_order_release);
        } else if (s == Plays) unpack(d);
        else if (s == Over) clear(d), d.state.store(Free, std::memory_order_release);
    }
}
bool Music::render(float* out, size_t frames) {
    bool any = false;
    for (Deck& d : deck_) {
        if (d.state.load(std::memory_order_acquire) != Plays) continue;
        const uint64_t r = d.read.load(std::memory_order_relaxed), there = d.written.load(std::memory_order_acquire) - r;
        const size_t n = size_t(std::min<uint64_t>(frames, there));
        const float want = d.want.load(std::memory_order_relaxed), s = d.seconds.load(std::memory_order_relaxed), step = s > 0 ? 1 / (s * kRate) : 1;
        if (!any) std::fill(out, out + frames * 2, 0.0f), any = true;
        for (size_t i = 0; i < n; ++i) {
            d.now = d.now < want ? std::min(want, d.now + step) : std::max(want, d.now - step);
            const float g = d.now * d.now * (3 - 2 * d.now);
            const size_t at = size_t((r + i) % kRing) * 2;
            out[i * 2] += d.ring[at] * g, out[i * 2 + 1] += d.ring[at + 1] * g;
        }
        d.read.store(r + n, std::memory_order_release);
        // Its end, or faded out. If the unpacking is late there is a gap, and it goes on where it was.
        if ((want == 0 && d.now <= 0) || (n < frames && d.all.load(std::memory_order_acquire) && d.written.load(std::memory_order_acquire) == r + n)) d.state.store(Over, std::memory_order_release);
    }
    return any;
}

// ---- What is played, and when ------------------------------------------------------------------------------------------------
// Seconds of real time throughout. Silence is most of it: some three minutes of music, then two to four without.
namespace {
constexpr double kAgain = 15 * 60;                              // no piece comes back sooner, unless it is the title's
constexpr float kDeep = 0.55f;                                  // so near a fight counts as in it
Piece pieceOf(Event e) {
    switch (e) {
    case Event::War: return Piece::Alarm;
    case Event::CapitalLost: case Event::CapitalTaken: return Piece::Lament;
    case Event::Armistice: return Piece::Dead;
    case Event::Lost: return Piece::Lament;                     // and then the end
    default: return Piece::End;
    }
}
}  // namespace

double Programme::roll(double a, double b) { seed_ = mixed(seed_ + uint64_t(now_ * 1000)); return a + (b - a) * double(seed_ % 1000) / 1000; }
void Programme::begin(Piece p, double now, float fade) { music_.start(p, fade), playing_ = int(p), began_ = last_[size_t(p)] = now, level_ = 1; }
void Programme::leave(double now, float fade, double silence) { music_.stop(fade), playing_ = -1, silent_ = std::max(silent_, now + double(fade) + silence); }

void Programme::on(bool yes) {
    if (yes == on_) return;
    on_ = yes, event_ = -1;
    if (!yes) music_.stop(0.6f), playing_ = -1;
    else silent_ = now_ + 1, last_.fill(-1e9);                  // whoever switches it on wants to hear it
}
void Programme::event(Event e) {
    if (int(e) == lastEvent_ && now_ - lastEventAt_ < 60) return;
    lastEvent_ = int(e), lastEventAt_ = now_;
    if (!on_) return;
    music_.stop(2), playing_ = -1;
    if (e == Event::Silence) { silent_ = std::max(silent_, now_ + 45); return; }
    event_ = int(e), eventAt_ = now_ + (e == Event::War ? 2.5 : 3.5), picture_ = true;
}
void Programme::eventOver() { picture_ = false; }

bool Programme::choose(const Situation& s, double now) {
    struct Way { Piece p; double weight; };
    std::vector<Way> ways;
    if (s.title) ways = {{Piece::Title, 1}};
    else if (s.near > kDeep) ways = {{Piece::Battle, 1}};
    else if (!s.war && !s.tense) ways = {{Piece::Peace, 1}, {Piece::Title, 0.3}, {s.winter ? Piece::Winter : Piece::Nearing, 0.3}};
    else if (!s.war) ways = {{Piece::Nearing, 1}, {Piece::Peace, 0.5}, {s.winter ? Piece::Winter : Piece::Night, 0.4}};
    else if (s.winter && s.quiet) ways = {{Piece::Winter, 1}, {Piece::Night, 0.5}, {Piece::War, 0.4}, {Piece::Nearing, 0.2}};
    else if (s.night) ways = {{Piece::Night, 1}, {Piece::War, 0.4}, {Piece::Winter, s.winter ? 0.6 : 0.1}, {Piece::Nearing, 0.2}};
    else ways = {{Piece::War, 1}, {Piece::Night, 0.35}, {Piece::Nearing, 0.35}, {Piece::Winter, s.winter ? 0.6 : 0.15}, {Piece::Title, 0.1}};
    // What has not been heard for longest among what fits best.
    int best = -1;
    double much = 0;
    for (const Way& w : ways) {
        const double ago = now - last_[size_t(w.p)];
        if (!music_.have(w.p) || ago < (s.title ? 60 : kAgain)) continue;
        const double m = w.weight * std::min(3.0, ago / kAgain);
        if (m > much) much = m, best = int(w.p);
    }
    if (best >= 0) begin(Piece(best), now);
    return best >= 0;
}

void Programme::update(const Situation& s, double now) {
    const double dt = std::clamp(now - now_, 0.0, 1.0);
    now_ = now;
    if (!before_) before_ = true, was_ = s, game_ = s.game, silent_ = now + (s.title ? 1.2 : 12);
    nearFor_ = s.near > kDeep ? nearFor_ + dt : 0, farFor_ = s.near < kDeep / 2 ? farFor_ + dt : 0;
    const Situation was = was_;
    was_ = s;
    if (!on_) return;

    if (event_ >= 0) {                                          // the last chord is gone, then a silence, then its piece
        if (now < eventAt_) return;
        const Event e = Event(event_);
        event_ = -1;
        if (music_.have(pieceOf(e))) begin(pieceOf(e), now);
        silent_ = now + 20;
        return;
    }
    if (playing_ >= 0 && !music_.playing()) {                   // it is over
        const Piece p = Piece(playing_);
        playing_ = -1;
        if (!music_.have(p)) silent_ = now + 1;                 // it never sounded: there is no such file
        else if (p == Piece::Lament && lastEvent_ == int(Event::Lost) && now - lastEventAt_ < 600 && music_.have(Piece::End)) { silent_ = now + 4, event_ = int(Event::Won), eventAt_ = now + 4; return; }
        else silent_ = now + (s.title ? roll(35, 60) : p == Piece::Battle ? roll(120, 220) : !s.war ? roll(70, 150) : roll(120, 270));
        return;
    }
    const bool ofEvent = playing_ >= int(Piece::Alarm) || (picture_ && playing_ >= 0);
    if (s.game != game_ && !s.title) game_ = s.game, leave(now, 3, 10);
    else if (playing_ >= 0 && !ofEvent) {
        const Piece p = Piece(playing_);
        if (p == Piece::Title && was.title && !s.title) leave(now, 5, 14);
        else if (p != Piece::Title && s.title) leave(now, 2.5f, 1);
        else if (p == Piece::Peace && s.war) leave(now, 5, 25);
        else if (p != Piece::Battle && nearFor_ > 6) leave(now, 7, 12);                          // down to the men: first only what one hears there
        else if (p == Piece::Battle && farFor_ > 8) leave(now, 9, 35);
    }
    if (const float want = playing_ < 0 || s.title || picture_ || playing_ == int(Piece::Battle) ? 1.0f : playing_ >= int(Piece::Alarm) ? 0.75f : s.low ? 0.65f : 1.0f; playing_ >= 0 && want != level_) level_ = want, music_.level(want, 4);
    if (playing_ < 0 && s.title && !was.title) silent_ = std::min(silent_, now + 3);
    if (playing_ < 0 && now >= silent_ && !music_.playing() && !choose(s, now)) silent_ = now + 20;      // all of them were heard not long ago
}
}  // namespace sound
