// The game's sound layer: opens the device, feeds the mixer from the battle on screen. Without a window (screenshots,
// the benchmark) or without a sound device it does nothing at all.
#include "app/game.hpp"
#include "campaign/campaign.hpp"
#include "ground.hpp"
#include "music.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <mutex>
#include <thread>

namespace {
sound::Mixer* playing = nullptr;                                // set while there is a device; main thread only
sound::Programme* programme = nullptr;                          // likewise
float volumes[size_t(sound::Bus::Count)] = {1, 1, 0.7f, 1, 0, 0.7f}, overall = 1;
bool scored = true;                                             // the music is on
uint8_t turn = 0;
#ifdef __EMSCRIPTEN__
constexpr sound::Bank::Size kSize = sound::Bank::Small;
constexpr float kCurtain = 15;                                  // seconds at most
#else
constexpr sound::Bank::Size kSize = sound::Bank::Usual;
constexpr float kCurtain = 0.3f;
#endif
float tired[size_t(sound::Cue::Count)] = {};                    // how often each was heard of late
uint64_t last[size_t(sound::Cue::Count)] = {};                                          // when each cue was heard, milliseconds
}  // namespace

namespace sound {
void play(Cue c, float gain) {
    if (!playing) return;
    // One pencil stroke for a dozen companies; and the telephone does not ring for every report of a bad morning.
    const uint64_t now = SDL_GetTicks(), apart = c == Cue::Telephone ? 40000 : c == Cue::Typewriter ? 8000 : c == Cue::Telegram ? 15000 : 120;
    if (last[size_t(c)] && now - last[size_t(c)] < apart) return;
    // Whoever leafs through twenty papers hears the first best: each one more within a quarter of a minute is softer.
    float& often = tired[size_t(c)];
    often = last[size_t(c)] ? often * std::exp(-float(now - last[size_t(c)]) / 15000) : 0;
    gain /= 1 + 0.25f * often, gain *= 0.88f + 0.05f * float(turn % 5), often += 1;
    last[size_t(c)] = now;
    const Kind kinds[] = {kPaper, kPencil, kStamp, kTelephone, kTypewriter, kTelegram, kSlide};
    const float db[] = {-24, -28, -20, -27, -31, -29, -30};
    Play p;
    p.kind = kinds[size_t(c)], p.variant = ++turn, p.bus = Bus::Interface, p.placed = false, p.x = c == Cue::Telephone ? 0.35f : c == Cue::Telegram ? -0.4f : 0;
    p.gain = gain * 2 * std::pow(10.0f, db[size_t(c)] / 20), p.rate = c == Cue::Telephone || c == Cue::Telegram ? 1.0f : 0.95f + 0.02f * float(turn % 6);
    playing->play(p);
}
void volume(Bus b, float v) { volumes[size_t(b)] = v; if (playing) playing->volume(b, v); }
float volume(Bus b) { return volumes[size_t(b)]; }
void master(float v) { overall = v; if (playing) playing->master(v); }
float master() { return overall; }
void event(Event e) { if (programme) programme->event(e); }
void eventOver() { if (programme) programme->eventOver(); }
void music(bool on) { scored = on; if (programme) programme->on(on); }
bool music() { return scored; }
}  // namespace sound

namespace app {
namespace {
class Sound : public Layer {
public:
    ~Sound() override { close(); }
    void init(View& v, Game& g) override {
        // WW2_HEAR=FILE.wav: what would be heard goes into a file, picture by picture, whatever the machine takes to draw them.
        // For --play and its films, which have no window.
        if (const char* f = std::getenv("WW2_HEAR")) {
            if (std::getenv("WW2_VOICES")) volumes[size_t(sound::Bus::Voices)] = 1;
            file_ = f, bank_.make(3, volumes[size_t(sound::Bus::Voices)] > 0, kSize), mixer_.master(overall);
            for (size_t b = 0; b < size_t(sound::Bus::Count); ++b) mixer_.volume(sound::Bus(b), volumes[b]);
            survey_ = std::make_unique<sound::Survey>(v.world), playing = &mixer_;
            score(g, false);
            return;
        }
        // Only the real game has a window, and only then is the video part of SDL running.
        if (!SDL_WasInit(SDL_INIT_VIDEO)) return;
#ifdef __linux__
        // The sound libraries complain at length on a machine with neither a sound card nor a sound server. Do not ask them.
        const char *run = std::getenv("XDG_RUNTIME_DIR"), *server = std::getenv("PULSE_SERVER");
        auto there = [](const std::string& f) { std::error_code e; return std::filesystem::exists(f, e); };
        if (!SDL_GetHint(SDL_HINT_AUDIO_DRIVER) && !server && !there("/dev/snd") && !(run && (there(std::string(run) + "/pipewire-0") || there(std::string(run) + "/pulse/native")))) return;
#endif
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
        on_ = true;
        SDL_AudioSpec spec{SDL_AUDIO_F32, 2, sound::kRate};
        stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed, this);
        if (!stream_) { SDL_QuitSubSystem(SDL_INIT_AUDIO), on_ = false; return; }
        for (size_t b = 0; b < size_t(sound::Bus::Count); ++b) mixer_.volume(sound::Bus(b), volumes[b]);
        mixer_.master(overall), playing = &mixer_;
        survey_ = std::make_unique<sound::Survey>(v.world);
        helper_ = std::thread([this, men = volumes[size_t(sound::Bus::Voices)] > 0] { help(men); });
        score(g, true);
        SDL_ResumeAudioStreamDevice(stream_);
    }
    void update(View& v, Game& g) override {
        if (!stream_ && file_.empty()) return;
        const double x = v.camera.x, y = v.camera.y, r = std::clamp(v.camera.dist * 0.5, 250.0, 3000.0);
        if (v.camera.dist < 60000 && (std::hypot(x - askedX_, y - askedY_) > r * 0.2 || std::fabs(r / askedR_ - 1) > 0.3)) {
            std::unique_lock l(mutex_, std::try_to_lock);
            if (l && !asked_) survey_->on(g.worldAt(x)), askedX_ = x, askedY_ = y, askedR_ = r, asked_ = true, wake_.notify_one();
            if (l && !file_.empty()) found_ = survey_->around(x, y, r), asked_ = false;
        }
        if (std::unique_lock l(mutex_, std::try_to_lock); l) land_ = found_;
        const double begun = worked();
        sound::Moment m;
        m.speed = g.speed, m.paused = g.paused, m.reel = &g.reel, m.player = g.player, m.minutes = g.minutes(), m.begins = g.begins, m.camera = v.camera, m.dt = v.dt, m.sky = v.terrain.fair ? nullptr : &v.terrain.sky;
        // Who is near and what he fires, as src/units draws it. Whoever it does not draw is not heard.
        for (Game::Heard& h : g.heard) for (const Stand& s : g.stands) if (s.key == h.key && s.scene.x == h.x && s.scene.y == h.y && s.now && s.before) {
            for (size_t i = 0; i < h.troops.size() && i < s.outfits.size(); ++i) if (const int o = s.outfits[i]; o >= 0 && size_t(o) < g.outfits.size()) h.troops[i].role = sound::roleOf(g.outfits[size_t(o)].service.c_str());
            for (size_t i = 0; i < h.troops.size() && i < s.ids.size(); ++i) if (s.ids[i] >= 0) h.troops[i].id = s.ids[i] | int64_t(1) << 40;        // the same in any battle
            sound::Ground a;
            a.key = h.key, a.before = s.before.get(), a.now = s.now.get(), a.between = g.now() == a.now ? g.between() : s.between, a.x = h.x, a.y = h.y, a.fought = s.fought;
            a.shots = &h.shots, a.from = h.from, a.until = h.until, a.raids = &h.raids, a.troops = &h.troops, a.breaks = &h.breaks, a.fires = &h.fires;
            m.grounds.push_back(a);
            break;
        }
        fronts(v, g), m.fronts = fronts_;
        for (const Game::Ember& e : g.embers) if (e.kind == Game::Ember::House) m.fires.push_back({e.id, e.x, e.y, e.size, e.strong});
        for (const sound::Front& f : fronts_) m.siege |= std::hypot(f.x - v.camera.x, f.y - v.camera.y) < 14000;
        ships(g, m), machines(g, m);
        for (const Transport& t : g.transports) if (t.line && t.line->size() > 1) {
            const double along = t.before + (t.now - t.before) * double(t.between);
            double left = along;
            size_t i = 0;
            for (; i + 2 < t.line->size(); ++i) { const double l = std::hypot((*t.line)[i + 1].first - (*t.line)[i].first, (*t.line)[i + 1].second - (*t.line)[i].second); if (l >= left) break; left -= l; }
            const auto [x0, y0] = (*t.line)[i];
            const auto [x1, y1] = (*t.line)[i + 1];
            const double l = std::max(1.0, std::hypot(x1 - x0, y1 - y0)), f = std::clamp(left / l, 0.0, 1.0);
            m.trains.push_back({t.key, x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, float(std::fabs(t.now - t.before))});
        }
        float k = 1 - std::exp(-v.dt / 0.8f);                   // land changes gently as the camera moves
        for (float sound::Land::*f : {&sound::Land::wood, &sound::Land::field, &sound::Land::village, &sound::Land::water, &sound::Land::sea, &sound::Land::town}) here_.*f += (land_.*f - here_.*f) * k;
        m.land = here_, m.town = here_.town;
        if (bank_.ready()) director_.update(m, mixer_);
        listen(v, g, m);
        if (file_.empty()) return;
        music_.work();                                          // no thread of its own here
        const double took = worked() - begun;
        spent_ += took, worst_ = std::max(worst_, took), grounds_ = std::max(grounds_, director_.stats.grounds), fought_ = std::max(fought_, int(std::count_if(m.grounds.begin(), m.grounds.end(), [](const sound::Ground& a) { return a.fought; }))), singing_ += director_.stats.singing > 0, loops_ = std::max(loops_, director_.stats.loops), fires_ = std::max(fires_, int(m.fires.size())), ships_ = std::max(ships_, int(m.ships.size())), salvos_ = std::max(salvos_, int(m.salvos.size())), machines_ = std::max(machines_, int(m.machines.size())), ++pictures_;
        due_ += double(v.dt) * sound::kRate;
        std::vector<float> now(size_t(due_) * 2);
        if (std::getenv("WW2_TALLY")) {                         // every ten seconds: which kinds of sound carry how much, dB
            mixer_.tally(tally_);
            if (told10_ += double(v.dt); told10_ > 10) {
                std::vector<std::pair<double, int>> most;
                for (int k = 0; k < sound::kSounds; ++k) if (tally_[k] > 0) most.push_back({10 * std::log10(tally_[k] / (told10_ * 2 * sound::kRate)), k});
                std::sort(most.rbegin(), most.rend());
                printf("%7.1f s of the file, %.0f m away:", double(tape_.size()) / 2 / sound::kRate, v.camera.dist);
                for (size_t i = 0; i < most.size() && i < 9; ++i) printf("  %s %.0f", sound::name(sound::Kind(most[i].second)), most[i].first);
                puts(""), told10_ = 0, std::fill(std::begin(tally_), std::end(tally_), 0.0);
            }
        }
        due_ -= double(now.size() / 2), mixer_.render(now.data(), now.size() / 2);
        for (float s : now) tape_.push_back(int16_t(std::lround(std::clamp(s, -1.0f, 1.0f) * 32767)));
    }
    void shutdown(Gpu&) override { close(); }
    bool event(const SDL_Event& e, View&, Game& g) override {   // V: music off and on; Ctrl+M: all sound
        if (!playing || e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) return false;
        if (e.key.key == app::Keys::of(app::Keys::Music).usual && !(e.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_ALT)) && !g.typing) {
            sound::music(!scored);
            g.word = scored ? "The music is on." : "The music is off.";
            return true;
        }
        if (e.key.key != SDLK_M || !(e.key.mod & SDL_KMOD_CTRL)) return false;
        mute_ = !mute_, mixer_.master(mute_ ? 0 : overall);
        return true;
    }

private:
    void score(const Game& g, bool own) { music_.open(g.music, own), mixer_.score(&music_), programme = &programme_, programme_.on(scored); }
    template <class G> static bool hushed(const G& g) { if constexpr (requires { g.hushed; }) return g.hushed; else return false; }      // until the title's branch is in
    // What goes on, for the music. What it says is known to everybody: that there is war, not who wins it.
    void listen(View& v, Game& g, const sound::Moment& m) {
        sound::Situation s;
        if (!g.veiled) seen_ = g.wars;
        s.title = !g.war || (g.veiled && !(hushed(g) && seen_ == g.wars)), s.game = g.wars;      // the menu over a war that is going on is no front page
        s.night = !v.terrain.fair && !v.terrain.sky.day(), s.winter = v.terrain.season >= 12 || v.terrain.season < 3 || (!v.terrain.fair && v.terrain.sky.snow > 2);
        if (g.war) {
            const auto& w = *g.war;
            if (w.hour != weighed_) {                           // once an hour of the war
                weighed_ = w.hour, warm_ = false;
                int attacks = 0, faces = 0;
                for (const campaign::Unit& u : w.units) if (!u.gone_() && u.cell >= 0 && w.war(u.nation)) attacks += u.assault >= 0, faces += u.inField();
                still_ = attacks * 12 < faces;
                for (size_t n = 0; n < w.nations.size(); ++n) warm_ |= w.war(uint8_t(n));
                if (!warm_ && w.cabinets) for (size_t i = 0; i < w.cabinets.data->questions.size(); ++i) if (const auto& k = w.cabinets.states.crisis(int(i)); k.stage >= states::States::Talks && k.stage < states::States::Settled) warm_ = true;
            }
            s.war = w.war(g.nation), s.tense = warm_, s.quiet = still_;
        }
        if (v.camera.dist < 9000) for (const sound::Ground& a : m.grounds) if (a.fought) {
            const double off = std::hypot(v.camera.x - a.x - 11000, v.camera.y - a.y - 11000);
            s.near = std::max(s.near, float(std::clamp((9000 - v.camera.dist) / 7000, 0.0, 1.0) * std::clamp((17000 - off) / 5000, 0.0, 1.0)));
        }
        s.low = v.camera.dist < 3500;
        // In a browser nothing is fetched before the page takes its curtain away: main.cpp, `shown_`.
        if (!stands_ && !v.terrain.settled() && (first_ += v.dt) < kCurtain) return;
        stands_ = true;
        programme_.update(s, v.time);
        if (programme_.now() != told_ && !file_.empty()) told_ = programme_.now(), printf("%7.1f s of the file: %s\n", double(tape_.size()) / 2 / sound::kRate, told_ < 0 ? "no music" : sound::name(sound::Piece(told_)));
    }
    // Where the war is being fought beyond what is drawn: divisions that attack or lost men in the last hour, and now and then a
    // round from those that only face the enemy. Heard is only that
    // guns are at work over there, not whose.
    void fronts(View& v, Game& g) {
        if (!g.war || (g.war->hour == hour_ && std::hypot(v.camera.x - frontX_, v.camera.y - frontY_) < 8000)) return;
        hour_ = g.war->hour, frontX_ = v.camera.x, frontY_ = v.camera.y, fronts_.clear();
        for (const campaign::Unit& u : g.war->units) {
            if (u.gone_() || u.cell < 0) continue;
            const bool fights = u.assault >= 0 || u.lost > 0;
            if (!fights && (!u.inField() || !g.war->war(u.nation) || g.war->hostileNear(u.cell, u.nation) <= 0)) continue;
            const double x = g.war->ground->mapX(u.cell), y = g.war->ground->mapY(u.cell);
            if (std::hypot(x - v.camera.x, y - v.camera.y) < 130e3) fronts_.push_back({x, y, fights ? (u.assault >= 0 ? 0.6f : 0.0f) + std::min(0.6f, float(u.lost) / 150) : 0.10f});
        }
    }
    // Ships and aircraft on the ground come from areas that may not be there yet: these compile either way.
    template <class G> static void ships(const G& g, sound::Moment& m) {
        if constexpr (requires { g.vessels; g.war->sea.salvoes; }) {
            for (const auto& o : g.vessels) m.ships.push_back({o.key, o.x, o.y, o.length, o.speed, o.fire, o.sunk, o.moored});
            if (!g.war || !g.war->sea) return;
            const auto& n = g.war->sea;
            const double now = g.minutes() * 60, hour = n.hour * 3600.0;
            for (size_t i = 0; i < n.salvoes.size(); ++i) {
                const auto& s = n.salvoes[i];
                const double at = hour + s.second;
                if (at < now - 120 || at > now + 60) continue;
                sound::Salvo o{sound::Salvo::What(int(s.what)), uint64_t(n.hour) << 20 | i, at, double(s.x.x), double(s.x.y), double(s.x.x), double(s.x.y), float(s.flight) / 10, s.calibre, s.shots, s.hits, true, s.at == -1 && s.what != 1};
                if (s.by >= 0) { const auto p = n.at(s.by, s.second); o.x = p.x, o.y = p.y, o.seen = std::any_of(m.ships.begin(), m.ships.end(), [&](const sound::Ship& q) { return q.id == s.by; }); }
                else if (s.by <= -2 && size_t(-2 - s.by) < n.batteries.size()) o.x = double(n.batteries[size_t(-2 - s.by)].at.x), o.y = double(n.batteries[size_t(-2 - s.by)].at.y);
                m.salvos.push_back(o);
            }
        }
    }
    static int engines(const std::string& name) {               // 0: it is no aircraft
        static const std::pair<const char*, int> kinds[] = {{"Ju 52", 3}, {"He 111", 2}, {"Do 17", 2}, {"Ju 88", 2}, {"Ju 86", 2}, {"Bf 110", 2}, {"PZL.37", 2}, {"P.37", 2}, {"Hampden", 2}, {"Wellington", 2}, {"Blenheim", 2}, {"Anson", 2}, {"Potez 6", 2}, {"Potez 540", 2}, {"Bloch 13", 2},
            {"Bloch 21", 2}, {"LeO", 2}, {"Amiot", 2}, {"DB-3", 2}, {"SB", 2}, {"TB-3", 4}, {"Bf 1", 1}, {"Ju 87", 1}, {"Hs 1", 1}, {"He 4", 1}, {"He 5", 1}, {"He 6", 1}, {"Ar ", 1}, {"Fi 156", 1}, {"PZL", 1}, {"P.", 1}, {"Lublin", 1}, {"RWD", 1}, {"M.S.", 1}, {"MS", 1}, {"Curtiss", 1}, {"H-75", 1},
            {"Dewoitine", 1}, {"D.5", 1}, {"Mureaux", 1}, {"Breguet", 1}, {"Hurricane", 1}, {"Spitfire", 1}, {"Battle", 1}, {"Lysander", 1}, {"Hind", 1}, {"I-1", 1}, {"Potez", 1}};
        for (auto& [n, k] : kinds) if (name.compare(0, std::strlen(n), n) == 0) return k;
        return 0;
    }
    template <class G> static void machines(const G& g, sound::Moment& m) {
        if constexpr (requires { g.things; }) for (const auto& t : g.things) if (const int k = engines(t.name)) m.machines.push_back({t.id, t.x, t.y, t.z, k});
    }
    static void SDLCALL feed(void* self, SDL_AudioStream* s, int more, int) {
        float out[1024];                                        // no lock and no allocation of ours on this thread
        for (constexpr int frame = 2 * sizeof(float); more > 0;) {
            int n = std::min(more / frame + (more % frame != 0), 512);
            static_cast<Sound*>(self)->mixer_.render(out, size_t(n));
            if (!SDL_PutAudioStreamData(s, out, n * frame)) return;
            more -= n * frame;
        }
    }
    static double worked() {                                    // milliseconds this thread has had a processor: on a busy machine the clock on the wall says nothing
#if defined(CLOCK_THREAD_CPUTIME_ID) && !defined(_WIN32)     // there it goes by steps of 16 ms
        timespec t{};
        if (!clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t)) return double(t.tv_sec) * 1e3 + double(t.tv_nsec) / 1e6;
#endif
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
    }
    void help(bool men) {                                               // makes the sounds, then looks at the land when asked
        bank_.make(3, men, kSize);
        std::unique_lock l(mutex_);
        while (true) {
            wake_.wait(l, [&] { return asked_ || stop_; });
            if (stop_) return;
            double x = askedX_, y = askedY_, r = askedR_;
            l.unlock();
            sound::Land f = survey_->around(x, y, r);
            l.lock();
            found_ = f, asked_ = false;
        }
    }
    void write() {
        if (FILE* f = file_.empty() ? nullptr : fopen(file_.c_str(), "wb")) {
            const uint32_t bytes = uint32_t(tape_.size() * 2), head[] = {0x46464952, bytes + 36, 0x45564157, 0x20746d66, 16, 0x00020001, sound::kRate, sound::kRate * 4, 0x00100004, 0x61746164, bytes};
            fwrite(head, 1, sizeof head, f), fwrite(tape_.data(), 2, tape_.size(), f), fclose(f);
            printf("%s: %.1f s; at most %d grounds, %d of them fought over, singing in %d pictures, %d loops, %d voices; %d houses on fire, %d ships, %d of their salvoes, %d aircraft on the ground; %.3f ms of processor a picture, at worst %.2f\n", file_.c_str(), double(tape_.size()) / 2 / sound::kRate, grounds_, fought_, singing_, loops_, mixer_.stats().most, fires_, ships_, salvos_, machines_, spent_ / std::max(1, pictures_), worst_);
        }
        file_.clear(), tape_.clear();
    }
    void close() {
        playing = nullptr, programme = nullptr, write();
        if (stream_) SDL_DestroyAudioStream(stream_), stream_ = nullptr;
        music_.close();
        if (helper_.joinable()) { { std::lock_guard l(mutex_); stop_ = true; } bank_.stop(), wake_.notify_one(), helper_.join(); }
        if (on_) SDL_QuitSubSystem(SDL_INIT_AUDIO), on_ = false;
    }

    sound::Bank bank_;
    sound::Mixer mixer_{bank_};
    sound::Music music_;
    sound::Programme programme_{music_};
    double tally_[sound::kSounds] = {}, told10_ = 0;
    bool stands_ = false;
    float first_ = 0;                                           // seconds waited for it
    int seen_ = -1;                                             // the war last looked at without a page over it
    int weighed_ = -1, told_ = -1;                              // the hour looked at; the piece last named
    bool warm_ = false, still_ = false;                         // somebody is at war or near it; hardly anybody attacks
    sound::Director director_{bank_};
    std::unique_ptr<sound::Survey> survey_;
    SDL_AudioStream* stream_ = nullptr;
    bool on_ = false, mute_ = false;
    std::thread helper_;
    std::mutex mutex_;
    std::condition_variable wake_;
    bool asked_ = false, stop_ = false;
    double askedX_ = 1e30, askedY_ = 0, askedR_ = 1;
    sound::Land found_, land_, here_;
    std::vector<sound::Front> fronts_;
    int hour_ = -1;
    std::string file_;                                          // instead of a device
    std::vector<int16_t> tape_;
    double due_ = 0, spent_ = 0, worst_ = 0;
    int pictures_ = 0, grounds_ = 0, fought_ = 0, singing_ = 0, loops_ = 0, fires_ = 0, ships_ = 0, salvos_ = 0, machines_ = 0;
    double frontX_ = 1e30, frontY_ = 0;
};
}  // namespace
std::unique_ptr<Layer> makeSound() { return std::make_unique<Sound>(); }
}  // namespace app
