// The mixer without a sound device: renders known things and a known minute of Mokra into memory and measures them.
//   test_sound [--data DIR] [--bank DIR] [--wav FILE:HOUR:MINUTE:SECONDS:TIMES:DISTANCE[:YAW]]... [--share] [--whole | --small]
// --bank writes every sound as a WAV file, --wav a stretch of the battle; TIMES is speed against real time;
// --ladder listens from two hundred heights, one after the other;
// --whole keeps every sound at 48 kHz, --small as for a browser; --share also says how loud each kind of sound is in it by itself.
#include "calendar.hpp"
#include "director.hpp"
#include "ground.hpp"
#include "scenario/mokra.hpp"
#include "synth.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <new>
#include <string>
#include <thread>
using namespace sound;

// Counts what the rendering side asks of the heap, which must be nothing.
static thread_local bool watching = false;
static std::atomic<int> taken{0};
#ifndef __SANITIZE_THREAD__                                     // the thread check brings its own, and does not let anybody else have one
[[gnu::noinline]] void* operator new(size_t n) { if (watching) ++taken; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
[[gnu::noinline]] void* operator new(size_t n, const std::nothrow_t&) noexcept { if (watching) ++taken; return std::malloc(n ? n : 1); }
[[gnu::noinline]] void operator delete(void* p) noexcept { std::free(p); }
[[gnu::noinline]] void operator delete(void* p, size_t) noexcept { std::free(p); }
#endif

namespace {
int failures = 0;
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__)
constexpr double kPatience = 30;                                // a watched program is that much slower: tools/dev/asan
#else
constexpr double kPatience = 1;
#endif
void check(bool ok, const char* what, double got, const char* unit = "") {
    printf("%s  %-66s %10.3f %s\n", ok ? "ok  " : "FAIL", what, got, unit);
    failures += !ok;
}
double db(double v) { return 20 * std::log10(std::max(v, 1e-9)); }
double worked() {                                               // milliseconds this thread has had a processor
#ifdef CLOCK_THREAD_CPUTIME_ID
    timespec t{};
    if (!clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t)) return double(t.tv_sec) * 1e3 + double(t.tv_nsec) / 1e6;
#endif
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
// Of this thread alone: on a machine that others fill, the clock on the wall measures them.
double worked() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return double(t.tv_sec) + double(t.tv_nsec) * 1e-9; }
double seconds(std::chrono::steady_clock::time_point t) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count(); }

using Pcm = std::vector<float>;                                 // stereo
struct Measure { double peak = 0, rms[2] = {}, all = 0; bool sane = true; };
Measure measure(const Pcm& b, double from = 0, double until = 1e9) {
    Measure m;
    size_t a = std::min(b.size() / 2, size_t(from * kRate)), z = std::min(b.size() / 2, size_t(std::min(until, 1e6) * kRate));
    for (size_t i = a; i < z; ++i) for (size_t c = 0; c < 2; ++c) {
        double v = double(b[i * 2 + c]);
        m.sane &= std::isfinite(v), m.peak = std::max(m.peak, std::fabs(v)), m.rms[c] += v * v;
    }
    for (double& r : m.rms) m.all += r / 2, r = std::sqrt(r / double(std::max<size_t>(1, z - a)));
    m.all = std::sqrt(m.all / double(std::max<size_t>(1, z - a)));
    return m;
}
// Power near a frequency (Goertzel over windows), as an amplitude.
double at(const Pcm& b, double f) {
    const size_t n = 4096;
    double sum = 0, k = 2 * std::cos(2 * M_PI * f / kRate);
    size_t w = 0;
    for (size_t s = 0; s + n <= b.size() / 2; s += n, ++w) {
        double p = 0, q = 0;
        for (size_t i = 0; i < n; ++i) { double x = double(b[(s + i) * 2] + b[(s + i) * 2 + 1]) * (0.5 - 0.5 * std::cos(2 * M_PI * double(i) / n)), t = x + k * p - q; q = p, p = t; }
        sum += (p * p + q * q - k * p * q) / (double(n) * n);
    }
    return std::sqrt(sum / double(std::max<size_t>(1, w)));
}
double corner(const Pcm& b) {                                   // sharpest corner in the wave: a click shows here
    double c = 0;
    for (size_t i = 4; i < b.size(); ++i) c = std::max(c, std::fabs(double(b[i]) - 2 * double(b[i - 2]) + double(b[i - 4])));
    return c;
}
void wav(const std::string& file, const float* s, size_t frames, int channels, float gain = 1, int hz = kRate) {
    FILE* f = fopen(file.c_str(), "wb");
    if (!f) { perror(file.c_str()); exit(1); }
    uint32_t bytes = uint32_t(frames * size_t(channels) * 2), rate = uint32_t(hz), per = uint32_t(hz * channels * 2), sixteen = 16, riff = bytes + 36;
    uint16_t one = 1, ch = uint16_t(channels), align = uint16_t(channels * 2), bits = 16;
    fwrite("RIFF", 1, 4, f), fwrite(&riff, 4, 1, f), fwrite("WAVEfmt ", 1, 8, f), fwrite(&sixteen, 4, 1, f), fwrite(&one, 2, 1, f), fwrite(&ch, 2, 1, f);
    fwrite(&rate, 4, 1, f), fwrite(&per, 4, 1, f), fwrite(&align, 2, 1, f), fwrite(&bits, 2, 1, f), fwrite("data", 1, 4, f), fwrite(&bytes, 4, 1, f);
    for (size_t i = 0; i < frames * size_t(channels); ++i) { int16_t v = int16_t(std::lround(std::clamp(s[i] * gain, -1.0f, 1.0f) * 32767)); fwrite(&v, 2, 1, f); }
    fclose(f);
}

struct Stage {                                                  // the battle, run and watched the way the game does it
    const Bank& bank;
    sim::Battle now, before;
    scenario::Scene scene;
    double fraction = 1;
    int most = 0;
    double cost = 0, think = 0;                                 // processor seconds, of the mixer and of the director

    template <class F> Pcm run(double secs, double times, bool paused, double x, double y, double dist, double yaw, Land land, F each, double shift = 0) {
        auto mix = std::make_unique<Mixer>(bank);
        Director d(bank);
        sim::Battle a = before, b = now;
        double f = fraction;
        const int frames = kRate / 60;
        Pcm out(size_t(secs * 60) * size_t(frames) * 2);
        cost = think = 0;
        for (int i = 0; i < int(secs * 60); ++i) {
            if (!paused) for (f += times / 3600; f >= 1; f -= 1) a = b, b.step();
            Moment m;
            Ground w;
            w.key = 1, w.before = &a, w.now = &b, w.between = float(f), w.x = scene.x, w.y = scene.y;
            m.grounds = {w}, m.speed = times / 60, m.paused = paused;
            m.minutes = a.tick + f * (b.tick - a.tick) + shift, m.land = land;
            m.camera.x = x, m.camera.y = y, m.camera.dist = dist, m.camera.yaw = yaw, m.camera.ground = 240;
            each(i, m, *mix);
            double t = worked();
            d.update(m, *mix);
            think += worked() - t, t = worked();
            mix->render(&out[size_t(i) * size_t(frames) * 2], size_t(frames));
            cost += worked() - t;
        }
        most = mix->stats().most;
        return out;
    }
    void until(int tick) { while (now.tick < tick) before = now, now.step(); fraction = 0; }
};
auto nothing = [](int, Moment&, Mixer&) {};

Pcm renderOnly(Mixer& m, double secs) { Pcm b(size_t(secs * kRate) * 2); m.render(b.data(), b.size() / 2); return b; }
uint64_t hash(const Pcm& b) { uint64_t h = 1469598103934665603ull; for (float v : b) { uint32_t u; std::memcpy(&u, &v, 4), h = (h ^ u) * 1099511628211ull; } return h; }

void mixerAlone(const Bank& bank) {
    puts("-- the mixer");
    // One gun, heard from different places.
    auto shot = [&](float x, float y, float yaw, Kind k, float gain = 0.05f) {
        Mixer m(bank);
        m.listen({0, 0, 0, yaw});
        renderOnly(m, 2);                                       // volumes settle
        Play p;
        p.kind = k, p.x = x, p.y = y, p.gain = gain;
        m.play(p);
        return renderOnly(m, 14);
    };
    Pcm w = shot(-300, 0, 0, kGun37), e = shot(300, 0, 0, kGun37), turned = shot(-300, 0, float(M_PI), kGun37), n = shot(0, 300, 0, kGun37);
    auto side = [&](const Pcm& b) { Measure m = measure(b, 0.8, 1.3); return db(m.rms[1]) - db(m.rms[0]); };
    check(side(w) < -6, "a gun to the west, looking north: right against left", side(w), "dB");
    check(side(e) > 6, "to the east", side(e), "dB");
    check(side(turned) > 6, "to the west, looking south", side(turned), "dB");
    check(std::fabs(side(n)) < 1.5, "straight ahead", side(n), "dB");
    double last = 1e9, bright = 1e9;
    for (float d : {100.0f, 300.0f, 1000.0f, 3000.0f}) {
        Pcm b = shot(0, d, 0, kGun75, 0.2f);
        Measure m = measure(b);
        size_t first = 0;
        while (first < b.size() && std::fabs(b[first]) < m.peak * 0.05) ++first;
        double late = double(first / 2) / kRate - double(d) / 343 - 255.0 / kRate;
        double tone = db(at(b, 3000)) - db(at(b, 150));
        char t[96];
        snprintf(t, sizeof t, "75 mm gun at %.0f m: peak", double(d)), check(db(m.peak) < last - 4 && m.peak > 1e-4, t, db(m.peak), "dBFS");
        snprintf(t, sizeof t, "   arrives after the time sound needs, apart from"), check(late > -0.002 && late < 0.02, t, late * 1000, "ms");
        snprintf(t, sizeof t, "   3 kHz against 150 Hz"), check(tone < bright, t, tone, "dB");
        last = db(m.peak), bright = tone;
    }

    // From high up straight down to the ground: nothing that was fired before is heard there.
    {
        Mixer m(bank);
        m.listen({200000, 0, 100000, 0}), renderOnly(m, 1);
        for (int i = 0; i < 30; ++i) { Play p; p.kind = kDive, p.x = float(i), p.gain = 1, p.fall = 0.9f, p.after = float(i) * 0.7f; m.play(p); }
        renderOnly(m, 21), m.listen({0, 0, 100, 0});
        Pcm b = renderOnly(m, 15);
        check(measure(b, 0.1, 1.5).peak < 1e-3, "a leap from high up brings nothing old along: peak", db(measure(b, 0.1, 1.5).peak), "dBFS");
    }

    // Clicks: with a pure tone for a sound, any jump in the gain shows as a corner that the tone does not have.
    Bank sine;
    Sound s;
    s.loop = true, s.rms = 0.6f, s.pcm.resize(kRate);
    for (size_t i = 0; i < s.pcm.size(); ++i) s.pcm[i] = int16_t(29000 * std::sin(2 * M_PI * 200 * double(i) / kRate));
    Sound single = s;
    single.loop = false;
    for (size_t i = 0; i < 480; ++i) single.pcm[i] = int16_t(single.pcm[i] * float(i) / 480), single.pcm[kRate - 1 - i] = int16_t(single.pcm[kRate - 1 - i] * float(i) / 480);
    sine.set(kTracks, {s}), sine.set(kGun75, {single});
    const double bend = 4 * std::pow(std::sin(M_PI * 200 / kRate), 2);           // of a full-scale 200 Hz tone
    auto corners = [&](const char* what, auto act) {
        Mixer m(sine);
        Pcm all;
        for (int i = 0; i < 600; ++i) { act(m, i); Pcm b = renderOnly(m, 1.0 / 60); all.insert(all.end(), b.begin(), b.end()); }
        Measure q = measure(all);
        double c = corner(all) / (bend * std::max(1e-3, q.peak));
        check(c < 5 && q.peak > 0.01, what, c, "x the tone's own");        // a step of a hundredth of the tone would be 15
    };
    Play loop;
    loop.kind = kTracks, loop.x = 60, loop.y = 100, loop.gain = 0.3f;
    corners("no click: a loop starts, moves and stops", [&](Mixer& m, int i) { Play p = loop; p.x = 60 - float(i), p.gain = i < 400 ? 0.3f : 0; m.loop(7, p); });
    corners("no click: the camera jumps about", [&](Mixer& m, int i) { m.listen({float(i / 60 % 2) * 200, 0, 50, float(i / 90)}); m.loop(7, loop); });
    corners("no click: the battle is held and goes on", [&](Mixer& m, int i) { m.hold(i / 70 % 2); m.loop(7, loop); });
    corners("no click: volume moved", [&](Mixer& m, int i) { m.volume(Bus::Battle, i / 60 % 2 ? 0.2f : 1); m.master(i / 100 % 2 ? 0.5f : 1); m.loop(7, loop); });
    corners("no click: more sounds than voices", [&](Mixer& m, int) { Play p = loop; p.kind = kGun75, p.late = false, p.gain = 0.002f; for (int k = 0; k < 9; ++k) p.gain *= 1.03f, m.play(p); });

    // Far too much at once.
    Mixer m(bank);
    for (int i = 0; i < 400; ++i) { Play p; p.kind = kBurst105, p.variant = uint8_t(i), p.x = float(i % 20) * 4, p.gain = 3, p.late = false, p.after = float(i) * 0.004f; m.play(p); }
    Pcm loud = renderOnly(m, 8);
    Measure q = measure(loud);
    check(q.sane && q.peak <= 0.9701, "400 heavy shells at once: peak", q.peak);
    check(m.stats().most <= Mixer::kVoices + Mixer::kSpare, "voices at most", m.stats().most);
    // The most it can be asked for: every voice sounding.
    Mixer full(bank);
    for (int i = 0; i < Mixer::kVoices; ++i) { Play p; p.kind = i % 2 ? kTracks : kEngineHeavy, p.variant = uint8_t(i), p.x = float(i % 16) * 20 - 150, p.y = float(i / 16) * 20; full.loop(uint32_t(i + 1), p); }
    renderOnly(full, 1);
    const double t = worked();
    renderOnly(full, 5);
    double load = (worked() - t) / 5 * 100;
    check(full.stats().voices == Mixer::kVoices && load < 60 * kPatience, "all 256 voices at once take, of one processor", load, "%");
    // Two threads, as in the game, and an eye on the heap.
    {
        Mixer two(bank);
        std::atomic<bool> stop{false};
        std::thread hearer([&] { std::vector<float> b(1024); watching = true; while (!stop) two.render(b.data(), 512); watching = false; });
        for (int i = 0; i < 3000; ++i) {
            Play p;
            p.kind = Kind(i % kSounds), p.x = float(i % 700), p.bus = Bus(i % 3), p.after = float(i % 7) * 0.1f;
            two.play(p), two.listen({float(i), 0, 20, float(i)}), two.loop(uint32_t(i % 9 + 1), p), two.hold(i / 300 % 2), two.volume(Bus(i % 3), 0.5f);
            if (i % 20 == 0) std::this_thread::sleep_for(std::chrono::microseconds(300));
        }
        stop = true, hearer.join();
        check(taken == 0, "asked of the heap while rendering, on a thread of its own", taken);
    }
    int refused = 0;
    for (int i = 0; i < 6000; ++i) refused += !m.play(Play{kRifle});
    check(refused > 0 && refused < 6000, "a full ring refuses instead of blocking", refused);
    // The staff room.
    for (Kind k : {kPaper, kPencil, kStamp, kTelephone, kTypewriter, kTelegram, kSlide}) {
        Mixer u(bank);
        Play p;
        p.kind = k, p.bus = Bus::Interface, p.placed = false, p.x = 0, p.gain = 0.1f;
        u.play(p);
        Measure r = measure(renderOnly(u, 3));
        std::string t = std::string("interface: ") + name(k);
        check(r.peak > 0.005 && r.peak < 0.12, t.c_str(), db(r.peak), "dBFS peak");
    }
}

// Every sound as it is kept against the same at 48 kHz: as loud, and nothing left out that an ear would miss.
void keptWell(const Bank& bank) {
    Bank whole;
    whole.make(3, true, Bank::Whole);
    double off = 0, out = -200;
    const char *which = "", *whose = "";
    size_t bytes = 0;
    for (int k = 0; k < kSounds; ++k) for (size_t v = 0; v < bank.of(Kind(k)).size(); ++v) {
        const Sound &a = whole.of(Kind(k))[v], &b = bank.of(Kind(k))[v];
        auto energy = [](const auto& pcm) { double e = 0; for (auto x : pcm) e += double(x) * double(x); return e; };
        double d = 10 * std::log10(energy(b.pcm) / b.step / energy(a.pcm));
        if (std::fabs(d) > std::fabs(off)) off = d, which = name(Kind(k));
        bytes += b.pcm.size() * 2;
        if (b.step > 0.99) continue;
        // What lies above, after 50 m of air, against what the ear weighs of the whole; it hears little under some 300 Hz.
        Buf all(a.pcm.begin(), a.pcm.end());
        filter(all, Low, 14000, 0.5f), filter(all, High, 300, 0.5f);
        Buf top = all;
        const float f = float(b.step) * kRate * 0.45f;
        for (float q : {0.54f, 1.31f}) filter(top, High, f, q);
        const double o = 10 * std::log10(energy(top) / energy(all));
        if (o > out) out = o, whose = name(Kind(k));
    }
    check(std::fabs(off) < 0.5, (std::string("kept at fewer samples, as loud as before; most off: ") + which).c_str(), off, "dB");
    check(out < -20, (std::string("what is left out against the whole; most: ") + whose).c_str(), out, "dB");
    check(bytes < 70e6, "kept in all, with the voices", double(bytes) / 1e6, "MB");
}

void bankAlone(const Bank& bank) {
    puts("-- the sounds");
    double worst = 0, seam = 0, start = 0;
    const char *which = "", *whose = "", *who = "";
    for (int k = 0; k < kSounds; ++k) {
        if (bank.of(Kind(k)).empty()) check(false, name(Kind(k)), 0);
        for (const Sound& s : bank.of(Kind(k))) {
            double mean = 0, p = 0, jump = 0;
            for (int16_t v : s.pcm) mean += v, p = std::max(p, std::fabs(double(v)));
            mean /= double(s.pcm.size()) * 32768;
            if (std::fabs(mean) > worst) worst = std::fabs(mean), which = name(Kind(k));
            if (p < 18000) check(false, name(Kind(k)), p / 32768);
            if (s.loop) {                                       // the step across the seam against the usual steps
                double usual = 0;
                for (size_t i = 1; i < s.pcm.size(); ++i) usual = std::max(usual, std::fabs(double(s.pcm[i]) - s.pcm[i - 1]));
                jump = std::fabs(double(s.pcm.front()) - s.pcm.back()) / usual;
                if (jump > seam) seam = jump, whose = name(Kind(k));
            } else if (std::fabs(double(s.pcm.back())) / 32768 > start) start = std::fabs(double(s.pcm.back())) / 32768, who = name(Kind(k));
        }
    }
    // Rates of fire, from the recordings themselves: how far the envelope must be moved to fit itself.
    struct Rate { Kind k; size_t v; double rpm; };
    for (Rate q : {Rate{kMg34, 3, 850}, Rate{kMg13, 3, 600}, Rate{kWz30, 3, 600}, Rate{kWz28, 3, 600}, Rate{kHotchkiss, 3, 450}, Rate{kGun20, 3, 260}}) {
        const Sound& s = bank.of(q.k)[q.v];
        const size_t ms = size_t(std::lround(48 * s.step));
        std::vector<double> e(s.pcm.size() / ms, 0);            // a value a millisecond: how sharply it rises
        double low = 0;
        for (size_t i = 0; i < e.size(); ++i) { double p = 0; for (size_t j = 0; j < ms; ++j) p += std::fabs(double(s.pcm[i * ms + j])); e[i] = std::max(0.0, p - 1.3 * low), low += (p - low) * 0.4; }
        double fit[300] = {}, best = 0;
        for (size_t l = 50; l < 300 && l < e.size(); ++l) { double c = 0; for (size_t i = 0; i + l < e.size(); ++i) c += e[i] * (e[i + l] + 0.5 * (e[i + l - 1] + (i + l + 1 < e.size() ? e[i + l + 1] : 0))); fit[l] = c, best = std::max(best, c); }
        size_t lag = 50;                                        // two and three rounds fit as well as one: the first good fit, at its top
        while (lag < 299 && fit[lag] < 0.7 * best) ++lag;
        while (lag < 299 && fit[lag + 1] > fit[lag]) ++lag;
        double rpm = 60000.0 / double(std::max<size_t>(1, lag));
        check(std::fabs(rpm / q.rpm - 1) < 0.05, (std::string("rounds a minute: ") + name(q.k)).c_str(), rpm);
    }
    check(worst < 0.01, (std::string("no constant part; most: ") + which).c_str(), worst);
    check(seam <= 1, (std::string("loops close: step at the seam against the largest inside; most: ") + whose).c_str(), seam);
    check(start < 0.002, (std::string("single sounds end in silence; loudest end: ") + who).c_str(), start);
}
// A raid that has picked its mark is flown at it from the start: nobody slides sideways when the bombs fall.
template <class S> void raidHoldsCourse(const sim::Battle& any, S s) {
    if constexpr (requires { s.picked; }) {
        sim::Battle a = any;
        a.strikes.clear(), a.bombed.clear();
        s = S{sim::Side::Germany, a.tick + 12, 5000, 5000, 6}, a.strikes = {s};
        std::vector<Raid> raids;
        app::Reel reel;
        float most = 0;
        Point was{};
        for (int minute = 0; minute < 14; ++minute) {
            sim::Battle b = a;
            ++b.tick, b.bombed.clear();
            if (b.tick == s.tick - 10) s.picked = true, s.sentX = s.x, s.sentY = s.y, s.x += 900, b.strikes = {s};
            if (b.tick == s.tick + 1) b.strikes.clear(), b.bombed = {s};
            follow(raids, a, b);
            for (int k = 0; k < 3600; ++k) {
                reel.run((a.tick + k / 3600.0) * 60, 1);
                if (raids.size() != 1) continue;
                const Point p = raids[0].over(0, reel);
                if (raids[0].since(0, reel) > -30 && (was.x != 0 || was.y != 0)) most = std::max(most, std::hypot(p.x - was.x, p.y - was.y));
                was = p;
            }
            a = b;
        }
        check(raids.size() == 1 && raids[0].state == Raid::Hits, "a raid that picks its mark is one raid", double(raids.size()));
        check(most < 0.5f && std::hypot(was.x - 5900, was.y - 5000) < 400, "   and comes straight at it: sideways in one picture at most", double(most), "m");
    }
}
template <class B> void roundsTold(B b) {
    if constexpr (requires { b.rounds(0, 0); }) {
        double told[2] = {}, fired[2] = {};                     // on foot, in vehicles; batteries keep their salvos and are counted apart
        double shells = 0, heard = 0;
        std::vector<Shot> list;
        for (int n = 0; n < 60; ++n) {
            const B was = b;
            b.pulse();
            for (size_t i = 0; i < b.companies.size(); ++i) {
                const auto& ty = sim::types[b.companies[i].type];
                auto salvos = [&](Arm a) { return a == Arm::Mortar || a == Arm::Gun105 || (a == Arm::Gun75 && ty.branch == sim::Branch::Artillery); };
                list.clear(), fire(was, b, int(i), list);
                for (int k = 0; k < sim::kGroups + 2 * sim::kKinds; ++k) {
                    const bool foot = k < sim::kGroups;
                    const int v = foot ? -1 : ty.vehicles[(k - sim::kGroups) / 2].vehicle, w = foot ? ty.group[k].weapon : v < 0 ? -1 : (k - sim::kGroups) % 2 ? sim::vehicles[v].gun : sim::vehicles[v].weapon;
                    if (w < 0 || (b.companies[i].aimed && b.companies[i].aimSmoke)) continue;
                    (salvos(armOf(sim::weapons[w], b.companies[i].side, foot ? nullptr : sim::vehicles[v].name)) ? shells : told[!foot]) += b.rounds(int(i), k);
                }
                for (const Shot& s : list) if (!s.smoke) (salvos(s.arm) ? heard : fired[s.vehicle]) += s.rounds;
            }
        }
        check(told[0] > 1000 && std::fabs(fired[0] / told[0] - 1) < 0.05, "rounds of the men in ten minutes against what the battle says", fired[0] / told[0]);
        check(told[1] > 200 && std::fabs(fired[1] / told[1] - 1) < 0.08, "   of the vehicles", fired[1] / told[1]);
        check(shells > 20 && std::fabs(heard / shells - 1) < 0.25, "   of mortars and batteries", heard / shells);
    }
}
}  // namespace

int main(int argc, char** argv) {
    std::string data = getenv("WW2_DATA") ? getenv("WW2_DATA") : std::string(getenv("HOME") ? getenv("HOME") : ".") + "/ww2-data", bankDir;
    std::vector<std::string> wavs;
    bool share = false, ladder = false;
    Bank::Size size = Bank::Usual;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--data" && i + 1 < argc) data = argv[++i];
        else if (a == "--bank" && i + 1 < argc) bankDir = argv[++i];
        else if (a == "--wav" && i + 1 < argc) wavs.push_back(argv[++i]);
        else if (a == "--share") share = true;
        else if (a == "--ladder") ladder = true;
        else if (a == "--whole") size = Bank::Whole;
        else if (a == "--small") size = Bank::Small;
        else return fprintf(stderr, "test_sound [--data DIR] [--bank DIR] [--wav FILE:HOUR:MINUTE:SECONDS:TIMES:DISTANCE[:YAW]]... [--share] [--whole | --small] [--ladder]\n"), 2;
    }
    auto t = std::chrono::steady_clock::now();
    Bank bank;
    bank.make(3, true, size);
    double made = seconds(t);
    if (!bankDir.empty()) {
        std::filesystem::create_directories(bankDir);
        for (int k = 0; k < kSounds; ++k) for (size_t v = 0; v < bank.of(Kind(k)).size(); ++v) {
            const Sound& s = bank.of(Kind(k))[v];
            Pcm f(s.pcm.size());
            for (size_t i = 0; i < f.size(); ++i) f[i] = float(s.pcm[i]) / 32767;
            wav(bankDir + "/" + name(Kind(k)) + "_" + std::to_string(v) + (s.loop ? "_loop" : "") + ".wav", f.data(), f.size(), 1, 1, int(std::lround(kRate * s.step)));
        }
    }

    map::World world;
    std::string error, terrain = data + "/europe.map";
    if (!std::filesystem::exists(terrain)) terrain = data + "/europe8.map";
    if (!world.open(terrain, data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    Stage st{bank, {}, {}, {}};
    if (!scenario::mokra(world, st.now, st.scene, {})) return fputs("no railway at Mokra in the map data\n", stderr), 1;
    st.before = st.now;
    double mx, my;
    map::project(18.915, 50.965, mx, my);
    Survey survey(world);

    if (!wavs.empty()) {
        for (auto& w : wavs) {
            char file[256];
            int h, min;
            double secs, times, dist, yaw = 0;
            if (sscanf(w.c_str(), "%255[^:]:%d:%d:%lf:%lf:%lf:%lf", file, &h, &min, &secs, &times, &dist, &yaw) < 6) return fputs("--wav FILE:HOUR:MINUTE:SECONDS:TIMES:DISTANCE[:YAW]\n", stderr), 2;
            Stage s = st;
            s.until(h * 60 + min);
            // Night falls after the simulation ends: later hours are the last minute, listened to in the dark.
            const Land here = survey.around(mx, my, std::clamp(dist * 0.5, 250.0, 3000.0));
            Pcm b = s.run(secs, times, false, mx, my, dist, yaw * M_PI / 180, here, nothing);
            Measure m = measure(b);
            printf("%s: peak %.1f dBFS, level %.1f dBFS, %d voices\n", file, db(m.peak), db(m.all), s.most);
            wav(file, b.data(), b.size() / 2, 2);
            if (!share) continue;
            std::vector<std::pair<double, int>> each;
            for (int k = 0; k < kSounds; ++k) {
                Bank solo;
                solo.set(Kind(k), bank.of(Kind(k)));
                Stage o{solo, s.now, s.before, s.scene, s.fraction};
                each.push_back({db(measure(o.run(secs, times, false, mx, my, dist, yaw * M_PI / 180, here, [](int, Moment&, Mixer& x) { x.ride(false); }), 2).all), k});
            }
            std::sort(each.rbegin(), each.rend());
            for (auto [l, k] : each) if (l > -75) printf("    %-16s %6.1f dBFS\n", name(Kind(k)), l);
        }
        return 0;
    }

    printf("%zu kB of sounds made in %.2f s\n", bank.bytes() / 1024, made);
    bankAlone(bank);
    if (size == Bank::Usual) keptWell(bank);
    mixerAlone(bank);

    puts("-- the land");
    struct Spot { const char* what; double lon, lat; float Land::*share; double least; };
    const Spot spots[] = {{"open sea north of Danzig", 18.9, 54.8, &Land::sea, 0.99}, {"Kampinos forest", 20.55, 52.32, &Land::wood, 0.6}, {"middle of Warsaw", 21.01, 52.23, &Land::village, 0.5}, {"fields by Mokra", 18.88, 50.966, &Land::field, 0.4}};
    for (auto& s : spots) { double x, y; map::project(s.lon, s.lat, x, y); check(double(survey.around(x, y, 800).*s.share) >= s.least, s.what, double(survey.around(x, y, 800).*s.share)); }

    puts("-- who fires");
    // The minute between ten and half past eleven in which most companies fire close together: with every rule of battle the climax comes a little earlier or later.
    int climax = 10 * 60 + 55;
    {
        sim::Battle look = st.now;
        for (size_t most = 0; look.tick % 1440 < 11 * 60 + 30;) {
            look.step();
            if (look.tick % 1440 < 10 * 60) continue;
            for (auto& c : look.companies) {
                size_t n = 0;
                for (auto& o : look.companies) n += c.fired && o.fired && std::hypot(o.x - c.x, o.y - c.y) < 7000;
                if (n > most) most = n, climax = look.tick % 1440;
            }
        }
    }
    const std::string hour = std::to_string(climax / 60) + ":" + (climax % 60 < 10 ? "0" : "") + std::to_string(climax % 60);
    st.until(climax);
    int companies = 0, silent = 0, wrong = 0;
    size_t shots = 0;
    const sim::Battle a = st.now;
    sim::Battle b = a;
    b.step();
    std::vector<Shot> plan, again;
    for (size_t i = 0; i < b.companies.size(); ++i) {
        size_t n = plan.size();
        fire(a, b, int(i), plan), fire(a, b, int(i), again);
        companies += b.companies[i].fired, silent += b.companies[i].fired && plan.size() == n, wrong += !b.companies[i].fired && plan.size() != n;
    }
    shots = plan.size();
    bool same = plan.size() == again.size(), inside = true;
    for (size_t i = 0; i < plan.size() && same; ++i) same = plan[i].at == again[i].at && plan[i].x == again[i].x, inside &= plan[i].at >= 0 && plan[i].at < 60 && plan[i].flight >= 0 && plan[i].flight < 60;
    check(companies > 5 && !wrong, ("companies firing at " + hour + "; only they shoot").c_str(), companies);
    check(silent * 5 <= companies, "of them without a single shot", silent);
    check(same && inside, "shots and bursts in the minute, the same when asked twice", double(shots));

    // As many rounds as the battle says, over ten minutes.
    roundsTold(a);
    raidHoldsCourse(a, sim::Strike{});

    printf("-- a minute of Mokra, %s\n", hour.c_str());
    // Where most of it happens in that minute: the rules of battle move it about.
    for (size_t i = 0, most = 0; i < b.companies.size(); ++i) {
        size_t n = 0;
        for (auto& o : b.companies) n += b.companies[i].fired && o.fired && std::hypot(o.x - b.companies[i].x, o.y - b.companies[i].y) < 7000;
        if (n > most) most = n, mx = st.scene.x + b.companies[i].x / 10.0, my = st.scene.y + b.companies[i].y / 10.0;
    }
    const Land here = survey.around(mx, my, 600);
    auto play = [&](double secs, double times, double dist, bool paused = false) { return st.run(secs, times, paused, mx, my, dist, 0, here, nothing); };
    Pcm minute = play(60, 1, 900);
    double heavy = st.cost / 60 * 100, thinking = st.think / 3600 * 1000;
    Measure m = measure(minute, 1);
    check(m.sane && m.peak <= 0.9701, "peak", db(m.peak), "dBFS");
    check(db(m.all) > -40 && db(m.all) < -12, "level", db(m.all), "dBFS");
    check(st.most > 10, "most voices", st.most);
    check(hash(minute) == hash(play(60, 1, 900)), "the same input gives the same sound, to the last bit", 1);
    check(heavy < 25 * kPatience, "mixing takes, of one processor", heavy, "%");
    check(thinking < 2 * kPatience, "deciding takes, a frame", thinking, "ms");
    // The limiter saves the ear from a peak; if it had to work all the time one would hear it breathe.
    {
        int held = 0, hard = 0, frames = 0;
        const Pcm p = st.run(60, 1, false, mx, my, 150, 0, here, [&](int, Moment&, Mixer& x) { const float r = x.stats().reduction; ++frames, held += r > 0.11f, hard += r > 0.5f; });
        const Measure q = measure(p);
        size_t top = 0;
        for (float v : p) top += std::fabs(v) > 0.9699f;
        check(q.peak <= 0.9701, "in the middle of it, 150 m: peak", db(q.peak), "dBFS");
        check(held < frames / 20, "   pictures in which the limiter takes more than 1 dB", held * 100.0 / frames, "%");
        check(!hard, "   and more than 6 dB", hard * 100.0 / frames, "%");
        check(top < 4 * p.size() / 1000000 + 48, "   samples that stand at the limit", double(top));
    }
    double before = 0;
    for (double d : {400.0, 1500.0, 6000.0, 25000.0, 1000000.0}) {
        auto only = [](int, Moment&, Mixer& x) { x.volume(Bus::Ambience, 0), x.ride(false); };        // as it is, before the ear gets used to it
        Pcm p = st.run(25, 1, false, mx, my, d, 0, here, only);
        double l = db(measure(p, 3).all);
        char s[80];
        snprintf(s, sizeof s, "the battle alone, camera %.1f km away", d / 1000);
        check(before == 0 || l < before - 1, s, l, "dBFS"), before = l;
    }
    for (double x : {10.0, 60.0, 17280.0}) {
        Pcm p = play(x > 60 ? 3 : 20, x, 900);
        Measure q = measure(p, 1);
        char s[80];
        snprintf(s, sizeof s, "%.0f times as fast: level", x);
        check(q.sane && q.peak <= 0.9701 && db(q.all) > -40 && db(q.all) < -10, s, db(q.all), "dBFS");
    }
    // Dive bombers, put where we look: only their own sound and the bombs', over a battle that has none.
    {
        Bank few;
        for (Kind k : {kDive, kBurst105, kBurstFar}) few.set(k, bank.of(k));
        Stage raid{few, st.now, st.before, st.scene, 0};
        for (sim::Battle* b : {&raid.now, &raid.before}) { for (auto& c : b->companies) c.men = 0, c.fired = false, c.state = sim::State::Gone; b->bombed.clear(); }
        const double empty = measure(raid.run(60, 1, false, mx, my, 700, 0, here, nothing)).peak;
        raid.now.bombed.push_back({sim::Side::Germany, raid.now.tick, int32_t(mx - st.scene.x), int32_t(my - st.scene.y), 6});
        Measure r = measure(raid.run(60, 1, false, mx, my, 700, 0, here, nothing));
        check(empty < 1e-4 && r.peak > 0.1 && r.peak <= 0.9701, "six dive bombers: peak", db(r.peak), "dBFS");
    }
    // Held: the battle's bus must go quiet, the land must not.
    auto stop = [](int i, Moment& q, Mixer& x) { x.volume(Bus::Ambience, 0); if (i >= 600) q.paused = true; };
    Pcm held = st.run(22, 1, false, mx, my, 900, 0, here, stop);
    check(db(measure(held, 18).all) < -85, "paused, without ambience: level after eight seconds", db(measure(held, 18).all), "dBFS");
    auto resume = [](int i, Moment& q, Mixer& x) { x.volume(Bus::Ambience, 0); q.paused = i >= 300 && i < 900; };
    check(db(measure(st.run(20, 1, false, mx, my, 900, 0, here, resume), 16).all) > -45, "and when it goes on", db(measure(st.run(20, 1, false, mx, my, 900, 0, here, resume), 16).all), "dBFS");
    Pcm quiet = play(20, 1, 900, true);
    check(db(measure(quiet, 3).all) < -30 && db(measure(quiet, 3).all) > -65, "paused: only the land, level", db(measure(quiet, 3).all), "dBFS");
    Pcm high = play(20, 1, 2.0e6);
    check(db(measure(high, 3).all) < -34 && db(measure(high, 3).all) > -65, "from 2,000 km: wind, level", db(measure(high, 3).all), "dBFS");

    puts("-- several grounds, and what must not be told");
    {
        // An empty battlefield, on which a test puts one company, its fire and what the player knows of it.
        sim::Battle a = st.now;
        for (auto& c : a.companies) c.men = 0, c.fired = false, c.moving = false, c.state = sim::State::Gone, c.running[0] = c.running[1] = c.running[2] = 0;
        a.hulks.clear(), a.bombed.clear(), a.strikes.clear(), a.volleys.clear(), a.smokes.clear();
        sim::Battle b = a;
        b.step();
        const double cx = (std::floor(mx / 2000) + 0.5) * 2000, cy = (std::floor(my / 2000) + 0.5) * 2000;
        double worst = 0, sum = 0;
        int rumbles = 0, loops = 0, most = 0, work = 0;
        // `set` fills in the grounds before every frame.
        auto run = [&](double secs, double dist, auto set, bool land = false) {
            auto mix = std::make_unique<Mixer>(bank);
            Director d(bank);
            Pcm out(size_t(secs * 60) * 800 * 2);
            worst = sum = 0, rumbles = loops = work = 0;
            for (int i = 0; i < int(secs * 60); ++i) {
                Moment m;
                m.speed = 1.0 / 60, m.paused = false, m.minutes = a.tick + i / 3600.0, m.camera.x = cx, m.camera.y = cy, m.camera.dist = dist, m.camera.ground = 240, m.land = here;
                set(i, m);
                mix->ride(false);
                if (!land) mix->volume(Bus::Ambience, 0);
                const double t = worked();
                d.update(m, *mix);
                const double took = worked() - t;
                worst = std::max(worst, i ? took : 0), sum += took, rumbles = std::max(rumbles, d.stats.rumbles), loops = std::max(loops, d.stats.loops), work = std::max(work, d.stats.work);
                mix->render(&out[size_t(i) * 1600], 800);
            }
            most = mix->stats().most;
            return out;
        };
        auto ground = [&](int key, double x, double y) { Ground g; g.key = key, g.before = &a, g.now = &b, g.x = x, g.y = y; return g; };
        // A battery of theirs firing at somebody 4 km away, near to where we look.
        std::vector<Shot> shots;
        std::vector<Troop> troops(b.companies.size());
        const std::vector<Raid> none;
        auto battery = [&](float known, double offX, double offY) {
            shots.clear();
            for (int k = 0; k < 12; ++k) { Shot s{}; s.at = 1 + float(k) * 1.5f, s.x = float(cx + offX - st.scene.x), s.y = float(cy + offY - st.scene.y), s.tx = float(cx - 4000 - st.scene.x), s.ty = float(cy - st.scene.y), s.flight = 90, s.arm = Arm::Gun75, s.rounds = 1, s.chance = 0.01f * float(k); shots.push_back(s); }
            troops.assign(troops.size(), {});
            troops[0].id = 7, troops[0].men = 150, troops[0].known = known, troops[0].x = shots[0].x, troops[0].y = shots[0].y;
            return run(22, 500, [&](int i, Moment& m) { Ground g = ground(5, st.scene.x, st.scene.y); g.between = float(i / 3600.0), g.shots = &shots, g.from = a.seconds(), g.until = b.seconds(), g.raids = &none, g.troops = &troops; m.grounds = {g}; });
        };
        Pcm seen = battery(1, 150, 100), dim = battery(0, 150, 100), moved = battery(0, -700, 800);
        check(db(measure(seen).peak) > db(measure(dim).peak) + 12, "a battery beside us that nobody has seen, against one that is seen", db(measure(dim).peak) - db(measure(seen).peak), "dB");
        check(measure(dim).peak > 1e-3, "but it is heard: peak", db(measure(dim).peak), "dBFS");
        check(hash(dim) == hash(moved), "and sounds the same wherever it stands within 2 km", 1);
        // Troops on the move, seen and not, in no battle.
        auto troop = [&](Troop::Way way, float known, float pace, int light, int carts, bool ours = false) {
            troops.assign(troops.size(), {});
            Troop& t = troops[0];
            t.id = 7, t.way = way, t.men = 160, t.known = known, t.ours = ours, t.pace = pace, t.length = pace > 0 ? 300 : 0, t.light = uint8_t(light), t.carts = uint8_t(carts), t.running = light > 0, t.x = float(cx + 120 - st.scene.x), t.y = float(cy + 60 - st.scene.y);
            return run(8, 300, [&](int i, Moment& m) { Ground g = ground(6, st.scene.x, st.scene.y); g.fought = false, g.between = float(i / 3600.0), g.troops = &troops; m.grounds = {g}; });
        };
        const Pcm empty = run(8, 300, [&](int, Moment&) {});
        struct Case { const char* what; Troop::Way way; float pace; int light, carts; } cases[] = {{"a company on foot", Troop::Foot, 75, 0, 0}, {"with its carts", Troop::Foot, 75, 0, 8}, {"cavalry", Troop::Horse, 130, 0, 0}, {"lorries", Troop::Truck, 350, 0, 0}, {"motorcycles", Troop::Cycle, 400, 0, 0}, {"tanks", Troop::Own, 200, 15, 0}, {"at rest", Troop::Foot, 0, 0, 0}};
        for (auto& c : cases) {
            const double l = db(measure(troop(c.way, 1, c.pace, c.light, c.carts), 2).all);
            check(l > -70 && l < -28, (std::string("marching past, or lying there: ") + c.what).c_str(), l, "dBFS");
            check(hash(troop(c.way, 0, c.pace, c.light, c.carts)) == hash(empty), "   unseen: not a sound", 1);
        }
        // What gives way is heard when it is said to; a shell on its way over is heard, one that passes 3 km aside is not.
        const std::vector<Shot> quiet;
        troops.assign(troops.size(), {});
        auto broken = [&](Break::Kind k) {
            const std::vector<Break> list = {{k, a.seconds() + 3.0, float(cx - st.scene.x), float(cy + 80 - st.scene.y), 14}};
            return run(9, 300, [&](int i, Moment& m) { Ground g = ground(7, st.scene.x, st.scene.y); g.between = float(i / 3600.0), g.shots = &quiet, g.from = a.seconds(), g.until = b.seconds(), g.raids = &none, g.troops = &troops, g.breaks = &list; m.grounds = {g}; });
        };
        const char* what[] = {"a roof", "a wall", "a tree", "a fence", "a bridge", "a tank burns", "a tank stops", "its turret comes down"};
        for (int k = 0; k < Break::kKinds; ++k) {
            const Pcm p = broken(Break::Kind(k));
            check(measure(p, 0, 2.9).peak < 1e-5 && measure(p, 3, 9).peak > 0.01, (std::string("gives way in its second and not before: ") + what[k]).c_str(), db(measure(p, 3, 9).peak), "dBFS");
        }
        auto passing = [&](double aside) {
            Shot s{};
            s.at = 1, s.x = float(cx - 3000 - st.scene.x), s.y = float(cy + aside - st.scene.y), s.tx = s.x + 6000, s.ty = s.y, s.flight = 23, s.arm = Arm::Gun105, s.rounds = 1;
            const std::vector<Shot> one = {s};
            Bank only;
            only.set(kRush, bank.of(kRush));
            auto mix = std::make_unique<Mixer>(only);
            Director d(only);
            Pcm out(16 * 60 * 1600);
            for (int i = 0; i < 16 * 60; ++i) {
                Moment m;
                Ground g = ground(8, st.scene.x, st.scene.y);
                g.between = float(i / 3600.0), g.shots = &one, g.from = a.seconds(), g.until = b.seconds(), g.raids = &none, g.troops = &troops;
                m.grounds = {g}, m.speed = 1.0 / 60, m.paused = false, m.minutes = a.tick + i / 3600.0, m.camera.x = cx, m.camera.y = cy, m.camera.dist = 300, m.camera.ground = 240;
                d.update(m, *mix), mix->render(&out[size_t(i) * 1600], 800);
            }
            return measure(out).peak;
        };
        check(passing(100) > 2e-3 && passing(3000) < 1e-6, "a 105 mm shell going over: peak", db(passing(100)), "dBFS");
        // Behind the front: each softly, and prisoners and refugees never singing nor crying.
        auto behind = [&](Troop::Role role, Troop::Way way, float pace, int carts, int men, float known = 1) {
            troops.assign(troops.size(), {});
            Troop& t = troops[0];
            t.id = 11, t.role = role, t.way = way, t.men = int16_t(men), t.known = known, t.pace = pace, t.length = pace > 0 ? 150 : 0, t.carts = uint8_t(carts), t.x = float(cx + 60 - st.scene.x), t.y = float(cy + 60 - st.scene.y);
            return run(20, 200, [&](int i, Moment& m) { Ground g = ground(9, st.scene.x, st.scene.y); g.fought = false, g.between = float(i / 3600.0), g.troops = &troops; m.grounds = {g}; });
        };
        struct Life { const char* what; Troop::Role role; Troop::Way way; float pace; int carts, men; } lives[] = {{"refugees", Troop::People, Troop::Foot, 55, 7, 36}, {"prisoners", Troop::Captives, Troop::Foot, 60, 0, 100}, {"walking wounded", Troop::Wounded, Troop::Foot, 50, 0, 20},
            {"ambulances", Troop::Medical, Troop::Truck, 300, 0, 9}, {"supply wagons", Troop::Supply, Troop::Horse, 75, 13, 26}, {"a dump", Troop::Dump, Troop::Foot, 0, 0, 20}, {"a railhead", Troop::Railhead, Troop::Foot, 0, 0, 24}};
        for (auto& c : lives) { const double l = db(measure(behind(c.role, c.way, c.pace, c.carts, c.men), 2).all); check(l > -72 && l < -34, (std::string("behind the front: ") + c.what).c_str(), l, "dBFS"); }
        // Fires in houses: near one, and forty of them a kilometre and a half away as a few loops.
        auto burn = [&](int n, double off) { return run(6, 300, [&](int, Moment& m) { for (int k = 0; k < n; ++k) m.fires.push_back({uint64_t(k + 1), cx + off + k % 8 * 22, cy + k / 8 * 22, 12, 0.8f}); }); };
        const double one = db(measure(burn(1, 60), 2).all), town = db(measure(burn(40, 1500), 2).all);
        check(one > -50 && one < -24 && town < one - 2 && town > -75, "a house on fire beside us", one, "dBFS"), check(loops <= 6, "   forty of them 1.5 km away: loops", loops), check(town > -75, "   and their level", town, "dBFS");
        // Ships: 28 cm at three distances over water, 15 cm beside it, a shell overhead, columns, a hull.
        auto salvo = [&](int calibre, double away, bool overhead = false, bool only = false) {
            return run(overhead ? 40 : 30 + away / 343, 1000, [&](int, Moment& m) {
                Salvo s{};
                s.what = Salvo::Gun, s.id = 3, s.at = a.seconds() + 2, s.x = cx, s.y = cy + away, s.tx = overhead ? cx : cx + 20000, s.ty = overhead ? cy - 9000 : cy + away, s.flight = overhead ? 30 : 200, s.calibre = calibre, s.shots = 3, s.seen = true;
                if (only) s.at = a.seconds() - 27, s.flight = 30, s.tx = cx + 150, s.ty = cy + 100;
                m.salvos = {s};
            });
        };
        double was = 1e9;
        for (double km : {0.3, 5.0, 20.0}) {
            const Pcm p = salvo(280, km * 1000);
            char s[80];
            snprintf(s, sizeof s, "28 cm over water, %.1f km: peak", km), check(db(measure(p).peak) < was - 3 && measure(p).peak > 4e-3, s, db(measure(p).peak), "dBFS"), was = db(measure(p).peak);
        }
        check(db(measure(salvo(150, 5000)).peak) < db(measure(salvo(280, 5000)).peak) - 2, "15 cm at 5 km: peak", db(measure(salvo(150, 5000)).peak), "dBFS");
        {
            auto ships = [&](float speed, float sunk, bool moored) { return db(measure(run(8, 250, [&](int, Moment& m) { m.ships = {{5, cx + 80, cy, 180, speed, 0, sunk, moored}}; }), 2).all); };
            check(ships(9, 0, false) > ships(0, 0, false) + 3, "a cruiser going past, against one that lies still", ships(9, 0, false), "dBFS");
            check(ships(0, 0, true) > -70, "alongside in harbour", ships(0, 0, true), "dBFS");
        }
        {
            auto plane = [&](double speed, float z) { return db(measure(run(6, 250, [&](int i, Moment& m) { m.machines = {{77, cx + 60 + speed * i / 60.0, cy + 50, z, 1}}; }), 2).all); };
            check(plane(45, 0.5f) > plane(3, 0) + 4 && plane(0, 0) < -90, "an aircraft at the start against one that taxies; parked: silent", plane(45, 0.5f), "dBFS");
        }
        // What is drawn on the right is heard on the right, however the camera is turned.
        {
            int wrong = 0, asked = 0;
            double least = 1e9;
            for (int turn = 0; turn < 8; ++turn) for (int where = 0; where < 8; ++where) {
                Camera eye;
                const double at = where * M_PI / 4, x = 70 * std::sin(at), y = 70 * std::cos(at);
                const Pcm p = run(1.5, 250, [&](int, Moment& m) { m.camera.yaw = turn * M_PI / 4 + 0.2, eye = m.camera, m.machines = {{77, cx + x, cy + y, 30, 1}}; });
                Mat4 to, back;
                eye.matrices(16 / 9.0f, to, back);
                double ex, ey, ez;
                eye.eye(ex, ey, ez);
                const double d[3] = {cx + x - ex, cy + y - ey, eye.ground + 32 - ez};
                double sx = 0, w = 0;
                for (int i = 0; i < 3; ++i) sx += double(to.m[i * 4]) * d[i], w += double(to.m[i * 4 + 3]) * d[i];
                if (w <= 0 || std::fabs(sx / w) < 0.1) continue;
                const Measure q = measure(p, 0.5);
                const double side = (db(q.rms[1]) - db(q.rms[0])) * (sx > 0 ? 1 : -1);
                ++asked, wrong += side <= 0, least = std::min(least, side);
            }
            check(asked > 30 && !wrong, "what is drawn on the right is louder on the right: least of all", least, "dB");
        }
        // The camera goes out from 60 m to 120 km by steps of six parts in a hundred: no step makes a jump.
        if (ladder) {
            const sim::Battle la = st.now;
            sim::Battle lb = la;
            lb.step();
            for (int what = 0; what < 2; ++what) {
                double was = 0, was2 = 0, jump = 0, where = 0;
                for (double dist = 60; dist < 120e3; dist *= 1.06) {
                    // A battle, then the land and two companies on the march by themselves.
                    Pcm p = run(5, dist, [&](int i, Moment& m) {
                        if (what == 0) { Ground g; g.key = 100, g.before = &la, g.now = &lb, g.between = float(i / 3600.0 * 6 / 6), g.x = st.scene.x, g.y = st.scene.y; m.camera.x = mx, m.camera.y = my, m.grounds = {g}; }
                        else m.trains = {{5, cx + 200, cy + 100, 400}}, m.machines = {{77, cx + 60, cy + 50, 0.5f, 1}, {78, cx - 900, cy + 700, 40, 1}};
                    }, what == 1);
                    const double l = db(measure(p, 1).all);
                    printf("      %d %8.0f m %7.1f dBFS\n", what, dist, l);
                    // Against the line through the two before.
                    if (was2 != 0 && l > -75 && std::fabs(l - 2 * was + was2) > jump) jump = std::fabs(l - 2 * was + was2), where = dist;
                    was2 = was, was = l;
                }
                char s[90];
                snprintf(s, sizeof s, "%s, going out: greatest jump, at %.0f m", what ? "the land and what drives" : "a battle", where), check(jump < 4, s, jump, "dB");
            }
        }
        // Forty battles in every direction, each the busiest minute of Mokra.
        const sim::Battle fa = st.now;
        sim::Battle fb = fa;
        fb.step();
        for (double dist : {900.0, 30000.0}) {
            Pcm all = run(20, dist, [&](int i, Moment& m) {
                for (int k = 0; k < 40; ++k) { Ground g; g.key = 100 + k, g.before = &fa, g.now = &fb, g.between = float(i / 1200.0), g.x = st.scene.x + (k % 7 - 3) * 24600.0, g.y = st.scene.y + (k / 7 - 3) * 20500.0; m.grounds.push_back(g); }
            });
            Measure q = measure(all, 1);
            char s[90];
            snprintf(s, sizeof s, "forty battles, camera %.1f km away: level", dist / 1000), check(q.sane && q.peak <= 0.9701 && db(q.all) > -48 && db(q.all) < -10, s, db(q.all), "dBFS");
            check(most <= Mixer::kVoices + Mixer::kSpare, "   most voices", most);
            check(rumbles <= 60 && loops <= 44, "   loops asked for at once", loops);
            printf("      deciding takes a picture at worst %.2f ms of a processor\n", worst), check(work <= 460, "   companies looked through at once when a beat begins", work);
        }
    }

    puts("-- the hour and the land");
    const double kWar = calendar::dayOf(1939, 9, 1) * 1440;     // it is September: crickets know the month
    const Land field{0.1f, 0.9f, 0, 0, 0}, wood{1, 0, 0, 0, 0}, coast{0, 0.2f, 0, 0, 0.8f};
    auto listen = [&](Land l, double shift) { return st.run(20, 1, true, mx, my, 300, 0, l, nothing, kWar + shift); };
    Pcm noon = listen(field, 65), night = listen(field, 12 * 60 + 30), trees = listen(wood, 65), shore = listen(coast, 65);
    check(db(at(night, 4600)) > db(at(noon, 4600)) + 6, "crickets at night: 4.6 kHz against noon", db(at(night, 4600)) - db(at(noon, 4600)), "dB");
    check(db(at(trees, 2500)) > db(at(noon, 2500)) + 6, "leaves in a wood: 2.5 kHz against a field", db(at(trees, 2500)) - db(at(noon, 2500)), "dB");
    check(db(measure(shore, 3).all) > db(measure(noon, 3).all) + 3, "the sea against a field", db(measure(shore, 3).all) - db(measure(noon, 3).all), "dB");
    auto under = [&](float rain, float celsius, float snow, double minutes, float sun) {
        map::Sky k;
        k.rain = rain, k.celsius = celsius, k.snow = snow, k.sun = sun;
        return st.run(12, 1, true, mx, my, 300, 0, field, [&](int, Moment& m, Mixer&) { m.sky = &k, m.minutes = kWar + minutes; });
    };
    const double january = 131 * 1440;                          // from 1 September
    Pcm dry = under(0, 18, 0, 700, 0.6f), rain = under(4, 14, 0, 700, 0.4f), warm = under(0, 18, 0, 1380, -0.5f), cold = under(0, -8, 20, january + 1380, -0.8f);
    auto place = [&](float town, bool siege) { return st.run(14, 1, true, mx, my, 1500, 0, Land{0.1f, 0.1f, 0.8f, 0, 0}, [&](int, Moment& m, Mixer&) { m.town = town, m.siege = siege, m.minutes = kWar + 700; }); };
    const double lives_ = db(at(place(1, false), 200)), still_ = db(at(place(1, true), 200));
    check(lives_ > still_ + 4, "a city by day against the same under siege: 200 Hz", lives_ - still_, "dB");
    check(db(at(rain, 6000)) > db(at(dry, 6000)) + 6, "rain on a field: 6 kHz against a dry day", db(at(rain, 6000)) - db(at(dry, 6000)), "dB");
    check(db(at(warm, 4600)) > db(at(cold, 4600)) + 15, "no crickets on a night in January: 4.6 kHz against September", db(at(cold, 4600)) - db(at(warm, 4600)), "dB");
    printf("%s\n", failures ? "FAILED" : "all is well");
    return failures != 0;
}
