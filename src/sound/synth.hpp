// The toolkit the sounds are made with: noise, filters, blasts, chirps. Used by bank.cpp only.
#pragma once
#include "bank.hpp"
#include <algorithm>
#include <cmath>

namespace sound {
using Buf = std::vector<float>;
constexpr float kTau = 6.2831853f;
inline size_t samples(float s) { return size_t(s * kRate); }

struct Rng {
    uint64_t s;
    explicit Rng(uint64_t seed) : s(seed * 0x9e3779b97f4a7c15ull + 1) {}
    float u() {                                                 // 0..1
        s += 0x9e3779b97f4a7c15ull;
        uint64_t v = s;
        v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull, v ^= v >> 31;
        return float(v >> 40) / 16777216.0f;
    }
    float in(float a, float b) { return a + (b - a) * u(); }
    float w() { return u() * 2 - 1; }                           // white
    float wait(float mean) { return -mean * std::log(std::max(1e-6f, u())); }      // until the next of random events
};

enum Pass { Low, High, Band };
// Second-order filter over the whole buffer. A loop is run up on its own end first, so that it closes without a seam.
inline void filter(Buf& b, Pass p, float f, float q = 0.707f, bool loop = false) {
    float w = kTau * std::min(f, kRate * 0.45f) / kRate, c = std::cos(w), a = std::sin(w) / (2 * q), g = 1 / (1 + a), b0, b1;
    if (p == Low) b0 = (1 - c) / 2, b1 = 1 - c;
    else if (p == High) b0 = (1 + c) / 2, b1 = -(1 + c);
    else b0 = a, b1 = 0;
    float b2 = p == Band ? -a : b0, a1 = -2 * c * g, a2 = (1 - a) * g, s1 = 0, s2 = 0;
    b0 *= g, b1 *= g, b2 *= g;
    auto run = [&](size_t i, bool keep) {
        float x = b[i], y = b0 * x + s1;
        s1 = b1 * x - a1 * y + s2, s2 = b2 * x - a2 * y;
        if (keep) b[i] = y;
    };
    if (loop) for (size_t n = b.size(), i = n - std::min<size_t>(n, kRate); i < n; ++i) run(i, false);
    for (size_t i = 0; i < b.size(); ++i) run(i, true);
}
inline Buf noise(Rng& r, size_t n) { Buf b(n); for (float& v : b) v = r.w(); return b; }
inline Buf hiss(Rng& r, size_t n, float lo, float hi, bool loop = false) {
    Buf b = noise(r, n);
    filter(b, High, lo, 0.707f, loop), filter(b, Low, hi, 0.707f, loop);
    return b;
}
// The same at fewer samples a second: a windowed sinc, flat to 0.45 of the new rate and shut at 0.55. `step` becomes the
// exact ratio, so that a loop still closes to the sample.
struct Thinner {
    static constexpr int kPhases = 512;
    int half, taps;
    Buf table;
    explicit Thinner(int rate) {
        const double by = double(rate) / kRate;
        half = int(std::ceil(18 / by)), taps = 2 * half;        // 18 zeros of the sinc to each side
        table.resize(size_t(kPhases + 1) * size_t(taps));
        auto bessel = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) t *= x / (2 * k) * x / (2 * k), s += t; return s; };
        for (int p = 0; p <= kPhases; ++p) {
            double sum = 0;
            float* h = &table[size_t(p) * size_t(taps)];
            for (int k = 0; k < taps; ++k) {
                const double t = double(k - half + 1) - double(p) / kPhases, x = t * by * M_PI, w = t / half;
                const double v = std::fabs(w) >= 1 ? 0 : (std::fabs(x) < 1e-9 ? 1 : std::sin(x) / x) * bessel(6.5 * std::sqrt(1 - w * w));
                h[k] = float(v), sum += v;
            }
            for (int k = 0; k < taps; ++k) h[k] = float(h[k] / sum);
        }
    }
    static const Thinner& of(int rate) {
        static const Thinner z(8000), a(12000), b(16000), c(24000), d(32000);
        return rate == 8000 ? z : rate == 12000 ? a : rate == 16000 ? b : rate == 24000 ? c : d;
    }
};
inline Buf fewer(const Buf& b, int rate, bool loop, double& step) {
    const size_t n = std::max<size_t>(1, size_t(std::lround(double(b.size()) * rate / kRate)));
    step = double(n) / double(b.size());
    const Thinner& w = Thinner::of(rate);
    const int half = w.half, taps = w.taps;
    // The buffer with its own ends before and after it, or with silence.
    Buf wide(b.size() + size_t(taps) * 2, 0);
    std::copy(b.begin(), b.end(), wide.begin() + taps);
    if (loop) for (size_t k = 0; k < size_t(taps); ++k) wide[k] = b[(b.size() * size_t(taps) + k - size_t(taps)) % b.size()], wide[size_t(taps) + b.size() + k] = b[k % b.size()];
    Buf out(n);
    for (size_t i = 0; i < n; ++i) {
        const double at = double(i) / step;
        size_t j = size_t(at);
        const float* h = &w.table[size_t(std::lround((at - double(j)) * Thinner::kPhases)) * size_t(taps)];
        const float* s = &wide[size_t(taps) + j - size_t(half) + 1];
        float four[4] = {};
        for (int k = 0; k < taps - 3; k += 4) for (int c = 0; c < 4; ++c) four[c] += s[k + c] * h[k + c];
        float v = four[0] + four[1] + four[2] + four[3];
        for (int k = taps & ~3; k < taps; ++k) v += s[k] * h[k];
        out[i] = v;
    }
    return out;
}
// Adds, wrapping round the end in a loop.
inline void add(Buf& to, size_t at, const Buf& b, float g, bool loop = false) {
    for (size_t i = 0; i < b.size(); ++i) {
        size_t k = at + i;
        if (k >= to.size()) { if (!loop) return; k %= to.size(); }
        to[k] += b[i] * g;
    }
}
inline float peak(const Buf& b) { float p = 1e-9f; for (float v : b) p = std::max(p, std::fabs(v)); return p; }
inline float level(const Buf& b) { double s = 0; for (float v : b) s += double(v) * v; return float(std::sqrt(s / double(std::max<size_t>(1, b.size())))) + 1e-9f; }
inline void scale(Buf& b, float g) { for (float& v : b) v *= g; }
inline void toPeak(Buf& b, float p) { scale(b, p / peak(b)); }
inline void toLevel(Buf& b, float r) { scale(b, r / level(b)); }
inline void drive(Buf& b, float g) { for (float& v : b) v = std::tanh(v * g); }                // rounds the tops, as every recording does
inline void fade(Buf& b, float in, float out) {
    size_t a = std::min(samples(in), b.size()), z = std::min(samples(out), b.size());
    for (size_t i = 0; i < a; ++i) b[i] *= float(i) / float(a);
    for (size_t i = 0; i < z; ++i) { float k = float(i) / float(z); b[b.size() - 1 - i] *= k * k; }
}
// A slow wander around 1 that closes on itself: `cycles` ups and downs in the loop, and some of its fractions.
inline Buf sway(Rng& r, size_t n, int cycles, float depth) {
    Buf b(n, 0);
    for (int k = 1; k <= cycles; ++k) {
        float a = r.in(0.4f, 1.0f) / std::sqrt(float(cycles)), p = r.u() * kTau;
        double s = std::sin(double(p)), c = std::cos(double(p)), w = 6.283185307179586 * k / double(n), sw = std::sin(w), cw = std::cos(w);
        for (size_t i = 0; i < n; ++i) { b[i] += a * float(s); double t = s * cw + c * sw; c = c * cw - s * sw, s = t; }
    }
    for (float& v : b) v = std::exp(depth * v);
    return b;
}
inline void times(Buf& b, const Buf& e) { for (size_t i = 0; i < b.size(); ++i) b[i] *= e[i]; }

// ---- Explosions -----------------------------------------------------------------------------------------------
// The pressure wave of an explosion (Friedlander): a jump, a fall through zero after `ms`, a long shallow trough. A
// bigger charge has a longer wave, and so a deeper voice: about 0.3 ms for a rifle, several for a howitzer.
inline Buf wave(float ms, float rise = 0) {
    float t = ms * 0.001f * kRate;
    Buf b(size_t(t * 7) + 8);
    for (size_t i = 0; i < b.size(); ++i) { float x = float(i) / t; b[i] = (1 - x) * std::exp(-x); }
    if (rise > 0) { filter(b, Low, rise); }
    return b;
}
// The wave, its bounce off the ground, and what comes back from grass, trees and houses: noise in octave bands, the
// high ones dying first.
struct Blast {
    float ms;                                                   // of the wave
    float seconds;
    float direct;                                               // the wave against the noise
    float band[8];                                              // 45, 90, 180, 360, 720, 1440, 2880, 5760 Hz
    float decay[8];                                             // seconds to fall to a third
    float tail = 0.12f;                                         // how much rolls on, six times as long
    float body = 0.27f;                                         // all the noise against the wave: recordings show 15 to 20 dB between them
};
inline Buf blast(const Blast& p, Rng& r) {
    Buf out(samples(p.seconds), 0);
    Buf w = wave(p.ms * r.in(0.9f, 1.1f));
    add(out, 0, w, p.direct);
    add(out, samples(r.in(0.0015f, 0.006f)), wave(p.ms * 1.3f, 6000), 0.55f * p.direct);
    // A wood edge, a house, a slope: some answers come back together, and the tail swells a little for each.
    Buf back(out.size(), 1);
    for (int k = 0; k < 5; ++k) {
        float t = r.in(0.09f, 0.9f) * std::min(1.0f, p.seconds * 0.45f), wide = r.in(0.015f, 0.05f), a = r.in(0.6f, 2.8f);
        for (size_t i = samples(t); i < out.size(); ++i) { float x = (float(i) / kRate - t) / wide; if (x > 9) break; back[i] += a * x * std::exp(1 - x); }
    }
    for (int k = 0; k < 8; ++k) {
        if (p.band[k] <= 0) continue;
        float f = 45.0f * float(1 << k);
        Buf n = noise(r, out.size());
        filter(n, Band, f * r.in(0.92f, 1.08f), 0.9f);
        toLevel(n, 1);
        float a = p.body * p.band[k] * r.in(0.85f, 1.15f), d = p.decay[k] * kRate * r.in(0.9f, 1.1f), rise = kRate * 0.25f / f, dull = k < 4 ? 1.0f : 4.0f / float(1 << (k - 2));       // answers have lost their edge
        // Stepped decays: multiply instead of calling exp for every sample.
        float e1 = 1, e2 = p.tail, k1 = std::exp(-1 / d), k2 = std::exp(-1 / (6 * d));
        for (size_t i = 0; i < out.size(); ++i, e1 *= k1, e2 *= k2) out[i] += n[i] * a * (e1 + e2 * (1 + (back[i] - 1) * dull)) * std::min(1.0f, float(i) / rise);
    }
    return out;
}
// The same from far away: the air has taken the top, and the sound comes by many roads, over `roll` seconds.
inline Buf distant(float ms, float cut, float roll, float seconds, float body, Rng& r) {
    Buf out(samples(seconds), 0), w[4];
    for (int k = 0; k < 4; ++k) w[k] = wave(ms * (1 + 0.6f * float(k)), cut / (1 + 0.55f * float(k))), toPeak(w[k], 1);
    float start = 0.01f;
    add(out, samples(start), w[0], 1);
    float hills[3];
    for (float& h : hills) h = r.in(0.12f, 1.1f) * roll;
    for (int k = 0, n = int(28 + 26 * roll); k < n; ++k) {
        float t = r.u() < 0.4f ? hills[size_t(r.u() * 2.99f)] + r.in(0, 0.09f) * roll : r.wait(roll * 0.45f), a = 0.62f * std::exp(-t / (roll * 0.55f)) * r.in(0.25f, 1.0f);
        add(out, samples(start + 0.006f + t), w[std::min(3, int(t / roll * 2.2f + r.u()))], r.u() < 0.35f ? -a : a);
    }
    Buf n = noise(r, out.size());
    filter(n, Low, cut * 0.8f), filter(n, High, 28);
    toLevel(n, body);
    for (size_t i = 0; i < n.size(); ++i) {
        float t = float(i) / kRate, a = std::min(1.0f, t / 0.05f) * std::exp(-t / (roll * 0.5f));
        out[i] += n[i] * a;
    }
    filter(out, High, 22), fade(out, 0, seconds * 0.2f);
    return out;
}

// ---- Tones ----------------------------------------------------------------------------------------------------
// A gliding tone with harmonics that fall off by `dark`, wobbling `depth` of its pitch at `rate`.
struct Tone { float at, seconds, from, to, gain; int harmonics = 1; float dark = 0.5f, rate = 0, depth = 0, rough = 0, bend = 0, breath = 0; };
inline void tone(Buf& b, const Tone& t, Rng& r, bool loop = false) {
    size_t n = samples(t.seconds), a = samples(t.at);
    float ph = r.u(), jit = 0, loud = 0, air = 0;
    float attack = std::min(0.25f, 0.008f / t.seconds), release = std::min(0.5f, 0.02f / t.seconds + 0.12f);
    for (size_t i = 0; i < n; ++i) {
        float x = float(i) / float(n), s = float(i) / kRate;
        jit += (r.w() * t.rough - jit) * 0.02f, loud += (r.w() - loud) * 0.0015f;       // no throat holds a note quite still
        float f = t.from * std::pow(t.to / t.from, x) * (1 + t.bend * std::sin(3.14159f * x)) * (1 + t.depth * std::sin(kTau * t.rate * s) + jit);
        ph += f / kRate, ph -= std::floor(ph);
        float e = std::min({1.0f, x / attack, (1 - x) / release}), v = 0, g = 1;
        for (int h = 1; h <= t.harmonics && f * float(h) < 20000; ++h, g *= t.dark) v += g * std::sin(kTau * ph * float(h));
        size_t k = a + i;
        if (k >= b.size()) { if (!loop) return; k %= b.size(); }
        air += (r.w() * t.breath - air) * 0.35f;
        b[k] += (v + air) * t.gain * e * e * (3 - 2 * e) * (1 + 9 * loud);
    }
}
// A struck or plucked body: a decaying sine.
inline void ring(Buf& b, float at, float f, float decay, float gain, Rng& r, bool loop = false) {
    size_t n = samples(std::min(decay * 7, float(b.size()) / kRate)), a = samples(at);
    float ph = r.u() * kTau, w = kTau * f / kRate, e = gain, k = std::exp(-1 / (decay * kRate));
    float s = std::sin(ph), c = std::cos(ph), sw = std::sin(w), cw = std::cos(w);
    for (size_t i = 0; i < n; ++i, e *= k) {
        size_t j = a + i;
        if (j >= b.size()) { if (!loop) return; j %= b.size(); }
        b[j] += s * e * std::min(1.0f, float(i) / 24);
        float t = s * cw + c * sw;
        c = c * cw - s * sw, s = t;
    }
}
// A short burst of filtered noise: a step, a rustle, a click.
inline void puff(Buf& b, float at, float seconds, float f, float q, float gain, Rng& r, bool loop = false, float attack = 0.08f) {
    Buf n = noise(r, samples(seconds));
    filter(n, Band, f, q), toLevel(n, gain);
    for (size_t i = 0; i < n.size(); ++i) { float x = float(i) / float(n.size()); n[i] *= std::min(1.0f, x / attack) * (1 - x) * (1 - x); }
    add(b, samples(at), n, 1, loop);
}
}  // namespace sound
