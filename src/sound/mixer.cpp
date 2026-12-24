#include "mixer.hpp"
#include "levels.hpp"
#include "music.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif

namespace sound {
namespace {
// While it lives, numbers too small to hear are zero on this thread, and quick.
struct Quick {
#if defined(__SSE2__)
    const unsigned was = _mm_getcsr();
    Quick() { _mm_setcsr(was | 0x8040); }
    ~Quick() { _mm_setcsr(was); }
#elif defined(__aarch64__)
    uint64_t was = 0;
    Quick() { asm volatile("mrs %0, fpcr" : "=r"(was)); set(was | 1u << 24); }
    ~Quick() { set(was); }
    static void set(uint64_t v) { asm volatile("msr fpcr, %0" : : "r"(v)); }
#endif
};
constexpr float kDt = float(Mixer::kBlock) / kRate;
constexpr size_t kBattle = size_t(Bus::Battle);
// Troops and men share the battle's way: they stand still with it, echo with it, and the ear gets used to all of them at once.
constexpr size_t wayOf(Bus b) { return b == Bus::Troops || b == Bus::Voices ? kBattle : size_t(b); }
float toward(float a, float b, float seconds) { return b + (a - b) * std::exp(-kDt / seconds); }
// Reading between the samples of a sound kept at fewer than 48,000 a second: twelve neighbours, by a windowed sinc. With two,
// what lies above its own half rate would come back mirrored.
constexpr int kTaps = 12, kPhases = 256;
struct Between {
    alignas(16) float h[kPhases + 1][kTaps];
    Between() {
        for (int p = 0; p <= kPhases; ++p) {
            double sum = 0, v[kTaps];
            for (int k = 0; k < kTaps; ++k) {
                const double t = double(k - kTaps / 2 + 1) - double(p) / kPhases, x = t * 3.14159265358979, w = t / (kTaps / 2);
                double s = 1, u = 1;
                const double b = 5.0 * std::sqrt(std::max(0.0, 1 - w * w));
                for (int n = 1; n < 25; ++n) u *= b / (2 * n) * b / (2 * n), s += u;
                v[k] = (std::fabs(x) < 1e-9 ? 1 : std::sin(x) / x) * s, sum += v[k];
            }
            for (int k = 0; k < kTaps; ++k) h[p][k] = float(v[k] / sum);
        }
    }
};
const Between between;
}  // namespace

Mixer::Mixer(const Bank& bank) : bank_(bank) {
    // Sound coming back from woods, houses and slopes: eight paths, none a multiple of another, 80 to 640 ms.
    const int ms[kLines] = {83, 127, 179, 241, 317, 409, 521, 641};
    for (int k = 0; k < kLines; ++k) line_[size_t(k)].assign(size_t(ms[k] * kRate / 1000) | 1, 0.0f);
    for (auto& v : volume_) v = 1;
    volume_[size_t(Bus::Interface)] = 0.25f;                    // as loudness: half
    std::fill(std::begin(smooth_), std::end(smooth_), 1.0f), std::fill(std::begin(want_), std::end(want_), 1.0f);
    smoothSum_ = double(kAhead);
}

// ---- The asking side ------------------------------------------------------------------------------------------
bool Mixer::push(const Command& c) {
    size_t h = head_.load(std::memory_order_relaxed);
    if (h - tail_.load(std::memory_order_acquire) >= kRing) { lost_.fetch_add(1, std::memory_order_relaxed); return false; }
    ring_[h % kRing] = c;
    head_.store(h + 1, std::memory_order_release);
    return true;
}
bool Mixer::play(const Play& p) { return push({Command::Start, false, 0, p, {}}); }
bool Mixer::loop(uint64_t id, const Play& p) { return push({Command::Loop, false, id, p, {}}); }
bool Mixer::listen(const Listener& l) { return push({Command::Listen, false, 0, {}, l}); }
bool Mixer::hold(bool still) { return push({Command::Hold, still, 0, {}, {}}); }

// ---- The rendering side ---------------------------------------------------------------------------------------
void Mixer::take() {
    size_t t = tail_.load(std::memory_order_relaxed), h = head_.load(std::memory_order_acquire);
    for (; t != h; ++t) {
        const Command& c = ring_[t % kRing];
        if (c.op == Command::Listen && std::hypot(c.ear.x - ear_.x, c.ear.y - ear_.y, c.ear.z - ear_.z) > 1500)       // a leap: what was faint over there is not suddenly loud here
            for (Voice& v : voice_) if (v.sound && v.running && !v.id && v.p.placed) v.dying = true;
        if (c.op == Command::Listen) ear_ = c.ear, sinYaw_ = std::sin(ear_.yaw), cosYaw_ = std::cos(ear_.yaw);
        else if (c.op == Command::Hold) still_ = c.still;
        else begin(c);
    }
    tail_.store(t, std::memory_order_release);
}

void Mixer::begin(const Command& c) {
    if (c.op == Command::Loop) for (Voice& v : voice_) if (v.sound && v.id == c.id && !v.dying) {
        bool same = v.p.kind == c.play.kind;
        if (same) { v.p = c.play; return; }
        v.dying = true;                                         // another sound under the same name: let the old one go
    }
    if (c.play.gain <= 0 || !bank_.ready()) return;
    const auto& list = bank_.of(c.play.kind);
    if (list.empty()) return;
    Voice n;
    n.sound = &list[c.play.variant % list.size()], n.p = c.play, n.id = c.op == Command::Loop ? c.id : 0;
    n.start = clock_[wayOf(c.play.bus)] + double(std::max(0.0f, c.play.after));
    n.rate = c.play.rate, n.gain = n.id ? 0 : c.play.gain;
    if (n.id) n.at = double((uint32_t(c.id) ^ uint32_t(c.id >> 32) * 7919u) * 2654435761u >> 8) / 16777216.0 * double(n.sound->pcm.size());        // two of a kind never in step
    float loud = 0;
    { Voice t = n; t.gain = c.play.gain; Heard e = hear(t); loud = std::max(e.gl, e.gr); }
    if (loud < 1e-4f && !n.id) return;                          // 80 dB down: nobody would hear it
    Voice *free = nullptr, *least = nullptr;
    float low = 1e9f;
    int used = 0;
    for (Voice& v : voice_) {
        if (!v.sound) { if (!free) free = &v; continue; }
        if (v.dying) continue;
        ++used;
        // What has rung for a while is nearly over.
        float g = v.running ? std::max(v.gl, v.gr) * (v.sound->loop ? 1.0f : 1.05f - float(v.at / double(v.sound->pcm.size()))) : v.p.placed ? v.p.gain * 0.02f : v.p.gain;
        if (g < low) low = g, least = &v;
    }
    if (used >= kVoices) {
        if (!least || low > loud) { dropped_.fetch_add(1, std::memory_order_relaxed); return; }
        least->dying = true;
    }
    if (!free) { dropped_.fetch_add(1, std::memory_order_relaxed); return; }
    *free = n;
}

// How a voice reaches the two ears now.
Mixer::Heard Mixer::hear(const Voice& v) const {
    Heard h{};
    float pan = v.p.x, g = v.gain * own_[size_t(v.p.bus)];
    h.cut = 1;
    if (v.p.placed) {
        float dx = v.p.x - ear_.x, dy = v.p.y - ear_.y, dz = v.p.z - ear_.z, d = std::sqrt(dx * dx + dy * dy + dz * dz);
        float s = std::max(d, v.p.near), right = dx * cosYaw_ - dy * sinYaw_, ahead = dx * sinYaw_ + dy * cosYaw_;
        g *= v.p.fall == 1 ? 100 / s : std::pow(100 / s, v.p.fall);
        pan = right / std::max(s, 1.0f) * 0.9f;
        // Air swallows the high notes: some 5 dB a kilometre at 1 kHz, over 25 at 4 kHz, near 100 at 8 kHz. Two gentle
        // poles at a falling frequency come close to that. What is behind the listener is a little duller too.
        float fc = std::max(160.0f, 19000 / (1 + d / 150));    // below that the air lets everything pass
        if (ahead < 0) fc *= 1 + 0.3f * ahead / s;
        h.cut = 1 - std::exp(-6.2831853f * fc / kRate);
        h.send = g * std::min(1.1f, 0.10f + d / 1400);          // the farther, the more of it comes by way of the woods
        h.far = d;
    }
    pan = std::clamp(pan, -1.0f, 1.0f);
    float a = (pan + 1) * 0.78539816f;                          // equal power
    h.gl = g * std::cos(a), h.gr = g * std::sin(a);
    h.dl = std::max(0.0f, pan) * 26, h.dr = std::max(0.0f, -pan) * 26;      // samples: the far ear hears it half a millisecond later
    return h;
}

void Mixer::mix(Voice& v, float* bus, float* wet, double clock) {
    const std::vector<int16_t>& pcm = v.sound->pcm;
    const double size = double(pcm.size());
    size_t from = 0;
    if (v.id) v.gain = toward(v.gain, v.dying ? 0 : v.p.gain, v.dying ? 0.05f : 0.25f), v.rate = toward(v.rate, v.p.rate, 0.4f);
    Heard h = hear(v);
    bool fresh = !v.running;
    if (fresh) {
        double due = v.start + (v.p.placed && v.p.late && !v.id ? double(std::min(h.far / kSpeed, 20.0f) / v.p.hurry) : 0.0);
        double wait = (due - clock) * kRate;
        if (v.dying) { v.sound = nullptr; return; }
        if (wait >= double(kBlock)) return;
        // The listener has come nearer by a leap, and the sound has long gone past that place. Without this a zoom from high up
        // brings all at once what was fired in the last twenty seconds.
        if (!v.id && v.p.placed && v.p.late && wait < -0.3 * kRate) { v.sound = nullptr; return; }
        from = size_t(std::max(0.0, wait)), v.running = true;
        v.gl = h.gl, v.gr = h.gr, v.dl = h.dl, v.dr = h.dr, v.send = h.send;
        if (v.id) v.gl = v.gr = v.send = 0;
    }
    if (v.dying && !v.id) h.gl = h.gr = h.send = 0;
    else if (!fresh) {                                          // the picture jumps from frame to frame; the ear should not
        h.gl = toward(v.gl, h.gl, 0.02f), h.gr = toward(v.gr, h.gr, 0.02f), h.send = toward(v.send, h.send, 0.02f);
        h.dl = toward(v.dl, h.dl, 0.08f), h.dr = toward(v.dr, h.dr, 0.08f), h.cut = toward(v.cut, h.cut, 0.03f);
    }
    v.cut = h.cut;
    if (h.gl + h.gr + v.gl + v.gr < 2e-5f && !fresh) {          // inaudible: only keep time
        if ((v.dying || v.p.gain <= 0) && v.id && v.gain < 1e-3f) { v.sound = nullptr; return; }
        v.gl = h.gl, v.gr = h.gr, v.send = h.send, v.dl = h.dl, v.dr = h.dr, v.at += double(kBlock) * double(v.rate) * v.sound->step;
        if (v.at >= size) { if (v.sound->loop) v.at = std::fmod(v.at, size); else v.sound = nullptr; }
        return;
    }
    const float step = 1.0f / float(kBlock - from), cut = h.cut, unit = 1 / 32768.0f;
    const float sl = (h.gl - v.gl) * step, sr = (h.gr - v.gr) * step, sd = (h.dl - v.dl) * step, se = (h.dr - v.dr) * step, ss = (h.send - v.send) * step;
    const int n = int(pcm.size());
    const int16_t* s = pcm.data();
    const bool loop = v.sound->loop;
    auto read = [&](double p) {
        int i = int(std::floor(p));
        float f = float(p - i);
        int j = i + 1;
        if (loop) { if (i < 0) i += n; if (j < 0) j += n; if (i >= n) i -= n; if (j >= n) j -= n; }
        float a = i >= 0 && i < n ? float(s[i]) : 0, b = j >= 0 && j < n ? float(s[j]) : 0;
        return (a + (b - a) * f) * unit;
    };
    auto fine = [&](double p) {
        int i = int(std::floor(p));
        const float* h = between.h[int((p - i) * kPhases + 0.5)];
        i -= kTaps / 2 - 1;
        int16_t edge[kTaps];
        const int16_t* q = s + i;
        if (i < 0 || i + kTaps > n) {
            for (int k = 0; k < kTaps; ++k) { int j = i + k; if (loop) j = (j % n + n) % n; edge[k] = j >= 0 && j < n ? s[j] : int16_t(0); }
            q = edge;
        }
#if defined(__SSE2__)
        __m128 sum = _mm_setzero_ps();
        for (int k = 0; k < kTaps; k += 4) {
            const __m128i w = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(q + k));
            sum = _mm_add_ps(sum, _mm_mul_ps(_mm_cvtepi32_ps(_mm_srai_epi32(_mm_unpacklo_epi16(w, w), 16)), _mm_load_ps(h + k)));
        }
        alignas(16) float four[4];
        _mm_store_ps(four, sum);
#else
        float four[4] = {};
        for (int k = 0; k < kTaps; k += 4) for (int c = 0; c < 4; ++c) four[c] += float(q[k + c]) * h[k + c];
#endif
        return (four[0] + four[1] + four[2] + four[3]) * unit;
    };
    const double ear = v.sound->step, end = size + 30 * ear + (ear < 1 ? kTaps / 2 : 0);
    float l1 = v.l1, l2 = v.l2, r1 = v.r1, r2 = v.r2;
    double at = v.at;
    for (size_t i = from; i < kBlock; ++i) {
        v.gl += sl, v.gr += sr, v.dl += sd, v.dr += se, v.send += ss;
        float l, r;
        if (ear < 1) l = fine(at - double(v.dl) * ear), r = v.dl == v.dr ? l : fine(at - double(v.dr) * ear);
        else l = read(at - double(v.dl)), r = v.dl == v.dr ? l : read(at - double(v.dr));
        l1 += (l - l1) * cut, l2 += (l1 - l2) * cut, r1 += (r - r1) * cut, r2 += (r1 - r2) * cut;
        bus[i * 2] += l2 * v.gl, bus[i * 2 + 1] += r2 * v.gr;
        wet[i] += (l2 + r2) * v.send;
        at += double(v.rate) * ear;
        if (loop && at >= size) at -= size;
    }
    v.l1 = l1, v.l2 = l2, v.r1 = r1, v.r2 = r2, v.at = at;
    if ((v.dying && !v.id) || (!loop && at >= end) || (v.id && v.gain < 1e-4f && (v.dying || v.p.gain <= 0))) v.sound = nullptr;
}

// Eight delay lines feeding each other through a Hadamard matrix, duller at every turn.
void Mixer::echo(const float* in, float* out) {
    for (size_t i = 0; i < kBlock; ++i) {
        float x[kLines];
        for (int k = 0; k < kLines; ++k) x[k] = line_[size_t(k)][lineAt_[k]];
        out[i * 2] += (x[0] - x[3] + x[4] - x[7]) * 0.5f, out[i * 2 + 1] += (x[1] - x[2] + x[5] - x[6]) * 0.5f;
        for (int h = 1; h < kLines; h *= 2) for (int a = 0; a < kLines; a += 2 * h) for (int b = a; b < a + h; ++b) { float p = x[b], q = x[b + h]; x[b] = p + q, x[b + h] = p - q; }
        for (int k = 0; k < kLines; ++k) {
            lineLow_[k] += (x[k] * 0.3536f * 0.62f + in[i] * 0.45f - lineLow_[k]) * 0.24f;
            line_[size_t(k)][lineAt_[k]] = lineLow_[k];
            if (++lineAt_[k] == line_[size_t(k)].size()) lineAt_[k] = 0;
        }
    }
}

// The limiter: looks 5 ms ahead, turns down before the peak arrives and lets go slowly. Nothing leaves above 0.97.
void Mixer::finish(float* out) {
    constexpr float kTop = 0.97f;
    float least = 1;
    const float up = 1 - std::exp(-1.0f / (0.35f * kRate));
    for (size_t i = 0; i < kBlock; ++i) {
        float p = std::max(std::fabs(out[i * 2]), std::fabs(out[i * 2 + 1]));
        float g = p > kTop ? kTop / p : 1;
        release_ = std::min(g, release_ + (1 - release_) * up);
        // The smallest gain wanted among the last kAhead samples, then their running mean: it is down in time, without a corner.
        size_t slot = size_t(count_ % kAhead);
        want_[slot] = release_;
        while (minCount_ && mins_[minHead_] + kAhead <= count_) minHead_ = (minHead_ + 1) % (kAhead + 1), --minCount_;
        while (minCount_ && want_[mins_[(minHead_ + minCount_ - 1) % (kAhead + 1)] % kAhead] >= release_) --minCount_;
        mins_[(minHead_ + minCount_++) % (kAhead + 1)] = size_t(count_);
        float low = want_[mins_[minHead_] % kAhead];
        smoothSum_ += double(low) - double(smooth_[slot]), smooth_[slot] = low;
        ++count_;
        float gain = std::min(1.0f, float(smoothSum_ / double(kAhead)));
        least = std::min(least, gain);
        float l = out[i * 2], r = out[i * 2 + 1];
        out[i * 2] = std::clamp(ahead_[aheadAt_ * 2] * gain, -kTop, kTop), out[i * 2 + 1] = std::clamp(ahead_[aheadAt_ * 2 + 1] * gain, -kTop, kTop);
        ahead_[aheadAt_ * 2] = l, ahead_[aheadAt_ * 2 + 1] = r;
        if (++aheadAt_ == kAhead - 1) aheadAt_ = 0;             // the mean reaches the smallest value just as the peak comes out
    }
    reduction_.store(1 - least, std::memory_order_relaxed);
}

void Mixer::block(float* out) {
    for (size_t b = 0; b < size_t(Bus::Count); ++b) {
        const float w = b == size_t(Bus::Ambience) || b == size_t(Bus::Interface) ? 1 : volume_[b].load(std::memory_order_relaxed);
        own_[b] = count_ ? toward(own_[b], w, 0.05f) : w;
    }
    take();
    float bus[size_t(Bus::Count)][kBlock * 2] = {}, wet[kBlock] = {}, nowhere[kBlock];
    const float wasHeld = held_ * held_ * (3 - 2 * held_);
    held_ = std::clamp(held_ + (still_ ? -kDt / 0.30f : kDt / 0.20f), 0.0f, 1.0f);
    const bool silent = still_ && held_ <= 0;                   // the battle's clock stops once it has faded
    int n = 0;
    for (Voice& v : voice_) {
        if (!v.sound) continue;
        size_t b = wayOf(v.p.bus);
        if (b == kBattle && silent) { ++n; continue; }
        if (tally_) {
            float one[kBlock * 2] = {};
            const Kind kind = v.p.kind;
            mix(v, one, b == kBattle ? wet : nowhere, clock_[b]);
            for (size_t i = 0; i < kBlock * 2; ++i) bus[b][i] += one[i], tally_[kind] += double(one[i]) * double(one[i]);
        } else mix(v, bus[b], b == kBattle ? wet : nowhere, clock_[b]);     // only the battle echoes
        n += v.sound != nullptr;
    }
    voices_.store(n, std::memory_order_relaxed);
    if (n > most_.load(std::memory_order_relaxed)) most_.store(n, std::memory_order_relaxed);
    for (size_t b = 0; b < size_t(Bus::Count); ++b) if (b != kBattle || !silent) clock_[b] += double(kDt);

    // The battle: fades when held, echoes, and is ridden: the ear gets used to noise within a second or two, and a quiet
    // distant battle should not vanish because a loud one is possible.
    float heldNow = held_ * held_ * (3 - 2 * held_), before = busGain_[kBattle];
    auto hold = [&](size_t i) { return wasHeld + (heldNow - wasHeld) * float(i + 1) / float(kBlock); };
    for (size_t i = 0; i < kBlock; ++i) wet[i] *= hold(i);
    double e = 0;
    for (size_t i = 0; i < kBlock * 2; ++i) e += double(bus[kBattle][i]) * double(bus[kBattle][i]);
    float p = float(e / double(kBlock * 2)) * heldNow;
    power_ = toward(power_, p, p > power_ ? 0.4f : 2.5f);
    // What the player has turned down is not brought up again: it is judged as if it were not.
    float rms = std::sqrt(power_) / std::max(0.05f, own_[kBattle]), want = rms > 0.06f ? std::pow(0.06f / rms, 0.55f) : rms > 1e-5f ? std::min(1.6f, std::pow(0.06f / rms, 0.15f)) : 1.0f;
    if (!riding_.load(std::memory_order_relaxed)) want = 1;
    ride_ = toward(ride_, want, want < ride_ ? 0.25f : 1.5f);
    busGain_[kBattle] = ride_;
    // Holding acts before the echo, so that what is in the air dies away by itself.
    float dry[kBlock * 2] = {};
    echo(wet, dry);
    for (size_t i = 0; i < kBlock; ++i) {
        float g = before + (busGain_[kBattle] - before) * float(i + 1) / float(kBlock);
        for (size_t c = 0; c < 2; ++c) out[i * 2 + c] = (bus[kBattle][i * 2 + c] * hold(i) + dry[i * 2 + c]) * g;
    }
    // The music steps back behind guns, by up to 14 dB, and for a moment behind the telephone and the wire; it comes again slowly.
    if (float m[kBlock * 2]; music_ && music_->render(m, kBlock)) {
        auto level = [](const float* x) { double q = 0; for (size_t i = 0; i < kBlock * 2; ++i) q += double(x[i]) * double(x[i]); return std::sqrt(float(q / double(kBlock * 2))); };
        const float was = (1 - 0.80f * guns_) * (1 - 0.45f * words_), guns = smooth(0.006f, 0.05f, level(out)), words = smooth(0.002f, 0.012f, level(bus[size_t(Bus::Interface)]) * busGain_[size_t(Bus::Interface)]);
        guns_ = toward(guns_, guns, guns > guns_ ? 0.5f : 4.0f), words_ = toward(words_, words, words > words_ ? 0.12f : 1.8f);
        const float now = (1 - 0.80f * guns_) * (1 - 0.45f * words_);
        for (size_t i = 0; i < kBlock; ++i) { const float g = was + (now - was) * float(i + 1) / float(kBlock); bus[size_t(Bus::Music)][i * 2] = m[i * 2] * g, bus[size_t(Bus::Music)][i * 2 + 1] = m[i * 2 + 1] * g; }
    }
    for (size_t b = 0; b < size_t(Bus::Count); ++b) {
        if (b == kBattle) continue;
        float was = busGain_[b], now = toward(was, volume_[b].load(std::memory_order_relaxed), 0.05f);
        busGain_[b] = now;
        for (size_t i = 0; i < kBlock; ++i) { float g = was + (now - was) * float(i + 1) / float(kBlock); out[i * 2] += bus[b][i * 2] * g, out[i * 2 + 1] += bus[b][i * 2 + 1] * g; }
    }
    float was = masterGain_;
    masterGain_ = toward(was, master_.load(std::memory_order_relaxed), 0.4f);
    for (size_t i = 0; i < kBlock; ++i) { float g = was + (masterGain_ - was) * float(i + 1) / float(kBlock); out[i * 2] *= g, out[i * 2 + 1] *= g; }
    finish(out);
}

void Mixer::render(float* out, size_t frames) {
    [[maybe_unused]] const Quick quick;
    while (frames) {
        if (!carried_) block(carry_), carried_ = kBlock;
        size_t n = std::min(frames, carried_);
        std::memcpy(out, carry_ + (kBlock - carried_) * 2, n * 2 * sizeof(float));
        out += n * 2, frames -= n, carried_ -= n;
    }
}
}  // namespace sound
