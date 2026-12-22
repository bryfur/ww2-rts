// The game's sound layer: opens the device, feeds the mixer from the battle on screen. Without a window (screenshots,
// the benchmark) or without a sound device it does nothing at all.
#include "app/game.hpp"
#include "campaign/campaign.hpp"
#include "ground.hpp"
#include <SDL3/SDL.h>
#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <mutex>
#include <thread>

namespace {
sound::Mixer* playing = nullptr;                                // set while there is a device; main thread only
float volumes[size_t(sound::Bus::Count)] = {1, 1, 0.5f}, overall = 1;
uint8_t turn = 0;
uint64_t last[4] = {};                                          // when each cue was heard, milliseconds
}  // namespace

namespace sound {
void play(Cue c, float gain) {
    if (!playing) return;
    // One pencil stroke for a dozen companies; and the telephone does not ring for every report of a bad morning.
    const uint64_t now = SDL_GetTicks(), apart = c == Cue::Telephone ? 40000 : 120;
    if (last[size_t(c)] && now - last[size_t(c)] < apart) return;
    last[size_t(c)] = now;
    const Kind kinds[] = {kPaper, kPencil, kStamp, kTelephone};
    const float db[] = {-24, -28, -20, -27};
    Play p;
    p.kind = kinds[size_t(c)], p.variant = ++turn, p.bus = Bus::Interface, p.placed = false, p.x = c == Cue::Telephone ? 0.35f : 0;
    p.gain = gain * 2 * std::pow(10.0f, db[size_t(c)] / 20), p.rate = c == Cue::Telephone ? 1.0f : 0.95f + 0.02f * float(turn % 6);
    playing->play(p);
}
void volume(Bus b, float v) { volumes[size_t(b)] = v; if (playing) playing->volume(b, v); }
float volume(Bus b) { return volumes[size_t(b)]; }
void master(float v) { overall = v; if (playing) playing->master(v); }
float master() { return overall; }
}  // namespace sound

namespace app {
namespace {
class Sound : public Layer {
public:
    ~Sound() override { close(); }
    void init(View& v, Game&) override {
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
        helper_ = std::thread([this] { help(); });
        SDL_ResumeAudioStreamDevice(stream_);
    }
    void update(View& v, Game& g) override {
        if (!stream_) return;
        const double x = v.camera.x, y = v.camera.y, r = std::clamp(v.camera.dist * 0.5, 250.0, 3000.0);
        if (v.camera.dist < 60000 && (std::hypot(x - askedX_, y - askedY_) > r * 0.2 || std::fabs(r / askedR_ - 1) > 0.3)) {
            std::unique_lock l(mutex_, std::try_to_lock);
            if (l && !asked_) askedX_ = x, askedY_ = y, askedR_ = r, asked_ = true, wake_.notify_one();
        }
        if (std::unique_lock l(mutex_, std::try_to_lock); l) land_ = found_;
        sound::Moment m;
        m.speed = g.speed, m.paused = g.paused, m.reel = &g.reel, m.player = g.player, m.minutes = g.minutes(), m.camera = v.camera, m.dt = v.dt;
        // Who is near and what he fires, as src/units draws it. Whoever it does not draw is not heard.
        for (Game::Heard& h : g.heard) for (const Stand& s : g.stands) if (s.key == h.key && s.scene.x == h.x && s.scene.y == h.y && s.now && s.before) {
            for (size_t i = 0; i < h.troops.size() && i < s.ids.size(); ++i) if (s.ids[i] >= 0) h.troops[i].id = s.ids[i] | int64_t(1) << 40;        // the same in any battle
            sound::Ground a;
            a.key = h.key, a.before = s.before.get(), a.now = s.now.get(), a.between = g.now() == a.now ? g.between() : s.between, a.x = h.x, a.y = h.y, a.fought = s.fought;
            a.shots = &h.shots, a.from = h.from, a.until = h.until, a.raids = &h.raids, a.troops = &h.troops;
            m.grounds.push_back(a);
            break;
        }
        fronts(v, g), m.fronts = fronts_;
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
        for (float sound::Land::*f : {&sound::Land::wood, &sound::Land::field, &sound::Land::village, &sound::Land::water, &sound::Land::sea}) here_.*f += (land_.*f - here_.*f) * k;
        m.land = here_;
        if (bank_.ready()) director_.update(m, mixer_);
    }
    void shutdown(Gpu&) override { close(); }
    bool event(const SDL_Event& e, View&, Game&) override {     // Ctrl+M: sound off and on
        if (!playing || e.type != SDL_EVENT_KEY_DOWN || e.key.repeat || e.key.key != SDLK_M || !(e.key.mod & SDL_KMOD_CTRL)) return false;
        mute_ = !mute_, mixer_.master(mute_ ? 0 : overall);
        return true;
    }

private:
    // Where the war is being fought beyond what is drawn: divisions that attack or lost men in the last hour. Heard is only that
    // guns are at work over there, not whose.
    void fronts(View& v, Game& g) {
        if (!g.war || (g.war->hour == hour_ && std::hypot(v.camera.x - frontX_, v.camera.y - frontY_) < 8000)) return;
        hour_ = g.war->hour, frontX_ = v.camera.x, frontY_ = v.camera.y, fronts_.clear();
        for (const campaign::Unit& u : g.war->units) {
            if (u.gone_() || u.cell < 0 || (u.assault < 0 && u.lost <= 0)) continue;
            const double x = g.war->ground->mapX(u.cell), y = g.war->ground->mapY(u.cell);
            if (std::hypot(x - v.camera.x, y - v.camera.y) < 130e3) fronts_.push_back({x, y, (u.assault >= 0 ? 0.6f : 0.0f) + std::min(0.6f, float(u.lost) / 150)});
        }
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
    void help() {                                               // makes the sounds, then looks at the land when asked
        bank_.make();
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
    void close() {
        playing = nullptr;
        if (stream_) SDL_DestroyAudioStream(stream_), stream_ = nullptr;
        if (helper_.joinable()) { { std::lock_guard l(mutex_); stop_ = true; } bank_.stop(), wake_.notify_one(), helper_.join(); }
        if (on_) SDL_QuitSubSystem(SDL_INIT_AUDIO), on_ = false;
    }

    sound::Bank bank_;
    sound::Mixer mixer_{bank_};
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
    double frontX_ = 1e30, frontY_ = 0;
};
}  // namespace
std::unique_ptr<Layer> makeSound() { return std::make_unique<Sound>(); }
}  // namespace app
