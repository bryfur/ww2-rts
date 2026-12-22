// How each sound is made. Rates of fire and engine data carry their sources in data/sound/README.md; the shapes of
// the sounds (levels of octave bands, decays) are ours, set to look like recordings of the real thing (tools/sound).
#include "synth.hpp"
#include <functional>
#include <thread>

namespace sound {
namespace {
const char* names[] = {
    "rifle", "rifle_far", "mg34", "mg34_far", "mg13", "mg13_far", "wz30", "wz30_far", "wz28", "wz28_far", "hotchkiss", "hotchkiss_far",
    "gun20", "gun20_far", "gun37", "gun37_far", "gun75", "gun75_far", "gun105", "gun105_far", "mortar",
    "burst_small", "burst75", "burst105", "burst_far", "whistle", "dive", "snap", "ricochet", "clang", "wreck",
    "crackle", "thunder", "barrage",
    "engine_light", "engine_heavy", "engine_car", "motorcycle", "idle", "tracks", "hooves", "march", "wagon", "camp", "lorries", "steam", "steam_idle", "bomber", "fire",
    "neigh", "steam_whistle",
    "wind_field", "wind_trees", "wind_high", "grasshoppers", "crickets", "sea", "water",
    "robin", "tit", "lark", "crow", "pigeon", "owl", "dog", "hen", "rooster", "bell",
    "paper", "pencil", "stamp", "telephone", "typewriter",
    "rain_grass", "rain_leaves", "rain_roof", "rain_canvas", "mud", "snow",
    "rush", "roof", "wall", "tree", "fence", "splinters", "tiles", "blaze", "rubble",
    "feet", "people", "cow", "kitchen", "crates", "shunt", "aero",
    "ship_gun", "ship_gun_far", "column", "ship", "hull", "harbour", "foghorn", "groan", "gull",
    "city", "tram", "turret", "telegram", "slide",
    "murmur", "cheer", "song"};
static_assert(sizeof names / sizeof *names == kSounds);

// Muzzle blasts. A full-power rifle peaks near 0.5-1 kHz and is over in a third of a second; bigger guns go lower and longer.
constexpr Blast kRifleShot{0.32f, 0.9f, 1.0f, {0.02f, 0.06f, 0.16f, 0.30f, 0.36f, 0.32f, 0.24f, 0.14f}, {0.11f, 0.10f, 0.085f, 0.070f, 0.055f, 0.042f, 0.030f, 0.020f}, 0.10f};
constexpr Blast kMgShot{0.33f, 0.40f, 1.0f, {0.02f, 0.07f, 0.18f, 0.32f, 0.38f, 0.32f, 0.22f, 0.12f}, {0.05f, 0.05f, 0.045f, 0.038f, 0.030f, 0.024f, 0.018f, 0.012f}, 0.10f};
constexpr Blast k20mm{0.75f, 0.9f, 1.0f, {0.05f, 0.18f, 0.34f, 0.42f, 0.38f, 0.28f, 0.18f, 0.10f}, {0.12f, 0.11f, 0.095f, 0.075f, 0.055f, 0.04f, 0.03f, 0.02f}, 0.10f};
constexpr Blast k37mm{1.2f, 1.4f, 1.0f, {0.10f, 0.28f, 0.42f, 0.42f, 0.36f, 0.27f, 0.18f, 0.10f}, {0.18f, 0.17f, 0.14f, 0.10f, 0.075f, 0.05f, 0.035f, 0.024f}, 0.13f};
constexpr Blast k75mm{2.6f, 2.4f, 1.0f, {0.30f, 0.46f, 0.46f, 0.36f, 0.27f, 0.19f, 0.12f, 0.06f}, {0.32f, 0.28f, 0.22f, 0.16f, 0.11f, 0.07f, 0.045f, 0.03f}, 0.15f};
constexpr Blast k105mm{3.8f, 3.0f, 1.0f, {0.46f, 0.52f, 0.42f, 0.30f, 0.21f, 0.14f, 0.09f, 0.045f}, {0.42f, 0.36f, 0.28f, 0.19f, 0.13f, 0.085f, 0.05f, 0.03f}, 0.17f};
constexpr Blast kTube{2.2f, 0.9f, 0.7f, {0.16f, 0.36f, 0.40f, 0.22f, 0.10f, 0.05f, 0.025f, 0.01f}, {0.12f, 0.11f, 0.09f, 0.06f, 0.05f, 0.04f, 0.03f, 0.02f}, 0.08f};
constexpr Blast kHeSmall{1.6f, 1.2f, 1.0f, {0.10f, 0.25f, 0.40f, 0.45f, 0.42f, 0.36f, 0.28f, 0.18f}, {0.14f, 0.14f, 0.12f, 0.10f, 0.08f, 0.06f, 0.045f, 0.03f}, 0.12f};
constexpr Blast kHe75{4.0f, 3.0f, 1.0f, {0.42f, 0.52f, 0.50f, 0.42f, 0.36f, 0.30f, 0.22f, 0.13f}, {0.40f, 0.34f, 0.26f, 0.19f, 0.14f, 0.10f, 0.07f, 0.05f}, 0.16f};
constexpr Blast kHe105{5.5f, 3.8f, 1.0f, {0.60f, 0.62f, 0.52f, 0.40f, 0.33f, 0.26f, 0.19f, 0.11f}, {0.52f, 0.44f, 0.34f, 0.24f, 0.17f, 0.12f, 0.08f, 0.055f}, 0.18f};

Buf shot(const Blast& p, float push, Rng& r) { Buf b = blast(p, r); toPeak(b, 1), drive(b, push), fade(b, 0, p.seconds * 0.15f); return b; }

// Clods and splinters coming down after a burst.
void debris(Buf& b, float from, float until, int n, float gain, Rng& r) {
    for (int i = 0; i < n; ++i) {
        float x = r.u(), t = from + (until - from) * x * x;
        puff(b, t, r.in(0.02f, 0.06f), r.in(300, 2600), 1.2f, gain * r.in(0.2f, 1) * (1 - 0.7f * x), r);
    }
}
Buf burst(const Blast& p, float push, int clods, Rng& r) {
    Buf b = shot(p, push, r);
    debris(b, 0.35f, p.seconds * 0.85f, clods, 0.045f, r);
    return b;
}
Buf machineGun(float rpm, int rounds, bool far, float low, Rng& r) {
    Buf one[4];
    for (Buf& o : one) {
        if (far) o = distant(0.7f, 1300 * low, 0.30f, 0.9f, 0.10f, r), toPeak(o, 1);
        else { Blast p = kMgShot; p.ms /= low; o = shot(p, 1.5f, r); }
    }
    float gap = 60 / rpm;
    Buf b(samples(gap * float(rounds) + (far ? 1.1f : 0.8f)), 0);
    float t = 0.002f;
    for (int i = 0; i < rounds; ++i, t += gap * r.in(0.975f, 1.025f)) {
        add(b, samples(t), one[size_t(r.u() * 3.99f)], r.in(0.82f, 1.0f));
        if (!far) puff(b, t + gap * 0.45f, 0.018f, r.in(2300, 3300), 2.5f, 0.05f, r);      // the bolt
    }
    if (!far) {                                                 // the land answers the burst as a whole
        Blast p = kRifleShot;
        p.direct = 0, p.tail = 0.3f;
        Buf e = blast(p, r);
        add(b, samples(t - gap + 0.03f), e, 0.25f);
    }
    toPeak(b, 1), drive(b, 1.2f);
    return b;
}
Buf autocannon(int rounds, bool far, Rng& r) {                  // 2 cm KwK 30: 260 rounds a minute
    float gap = 60.0f / 260;
    Buf b(samples(gap * float(rounds) + (far ? 2.0f : 1.2f)), 0);
    for (int i = 0; i < rounds; ++i) add(b, samples(gap * float(i) * r.in(0.99f, 1.01f)), far ? distant(1.2f, 800, 0.7f, 1.9f, 0.12f, r) : shot(k20mm, 1.5f, r), r.in(0.88f, 1.0f));
    return b;
}

// ---- Engines --------------------------------------------------------------------------------------------------
struct Engine { float seconds; int cylinders; float rpm, pipe, bark, clatter, fan, fanLevel, hunt; };
Buf engine(const Engine& e, Rng& r) {
    size_t n = samples(e.seconds);
    Buf b(n, 0), mech(n, 0);
    int fires = std::max(1, int(std::round(e.rpm / 60 * e.seconds * float(e.cylinders) / 2)) / e.cylinders * e.cylinders);
    std::vector<float> own(static_cast<size_t>(e.cylinders));
    for (float& v : own) v = r.in(0.5f, 1.15f);                 // no two cylinders pull alike: that is what makes it throb
    float p1 = r.u() * kTau, p2 = r.u() * kTau;
    Buf pulse(samples(0.012f));
    for (size_t i = 0; i < pulse.size(); ++i) { float x = float(i) / kRate; pulse[i] = std::sin(kTau * x * e.pipe) * std::exp(-x * 260) + 0.4f * std::exp(-x * 900); }
    for (int k = 0; k < fires; ++k) {
        float x = float(k) / float(fires);
        x += e.hunt * (std::sin(kTau * x + p1) + 0.6f * std::sin(kTau * 3 * x + p2)) / 280 + r.w() * 0.0004f / e.seconds;       // the governor hunts a little
        size_t at = size_t((x - std::floor(x)) * float(n)) % n;
        float g = own[size_t(k % e.cylinders)] * r.in(0.88f, 1.05f);
        add(b, at, pulse, g, true);
        Buf c = noise(r, samples(0.006f));
        for (size_t i = 0; i < c.size(); ++i) c[i] *= g * (1 - float(i) / float(c.size()));
        add(mech, at, c, 1, true);
    }
    // The exhaust pipe favours some notes; the rest is each pulse tearing out as rough noise, and valves and gears.
    Buf sum(n, 0), rough = mech;
    const float note[] = {1, 2.3f, 4.6f, 9.0f}, share[] = {0.45f, 0.75f, e.bark * 1.4f, e.bark * 0.9f};
    for (int k = 0; k < 4; ++k) { Buf q = b; filter(q, Band, e.pipe * note[k], 0.8f, true), toLevel(q, share[k]), add(sum, 0, q, 1); }
    filter(rough, Band, e.pipe * 5, 0.5f, true), toLevel(rough, e.bark * 0.9f), filter(mech, Band, 2300, 0.6f, true), toLevel(mech, e.clatter * 1.6f);
    toLevel(b, 0.2f);
    for (size_t i = 0; i < n; ++i) b[i] += sum[i] + rough[i] + mech[i];
    if (e.fanLevel > 0) {
        Buf f = noise(r, n);
        filter(f, Band, e.fan, 6, true), toLevel(f, e.fanLevel);
        Buf air = hiss(r, n, 200, 1800, true);
        toLevel(air, e.fanLevel * 0.8f);
        for (size_t i = 0; i < n; ++i) b[i] += f[i] + air[i];
    }
    toLevel(b, 0.3f), drive(b, 1.3f);
    filter(b, Low, 6500, 0.7f, true);
    return b;
}
// A column of lorries on a country road: half a dozen engines, none at the speed of the next, and tyres on gravel.
Buf lorries(Rng& r) {
    const float s = 9;
    Buf b = hiss(r, samples(s), 110, 1100, true), grit = hiss(r, b.size(), 1500, 6500, true);
    toLevel(b, 0.16f), times(b, sway(r, b.size(), 14, 0.35f)), toLevel(grit, 0.035f), times(grit, sway(r, grit.size(), 30, 0.6f)), add(b, 0, grit, 1);
    for (int k = 0; k < 6; ++k) {
        Buf e = engine({s, r.u() < 0.3f ? 4 : 6, r.in(1150, 1850), r.in(80, 135), 0.9f, 0.30f, 650, 0.16f, 0.9f}, r);
        times(e, sway(r, e.size(), 3, 0.5f)), add(b, 0, e, r.in(0.25f, 0.75f));        // now one is nearer, now another
    }
    for (int k = 0; k < 16; ++k) { const float t = r.in(0, s); ring(b, t, r.in(170, 420), 0.02f, 0.4f, r, true), puff(b, t, 0.04f, r.in(700, 1800), 0.7f, 0.25f, r, true); }       // tailboards and jerricans
    return b;
}
// Steel links falling on rollers and road: 9-10 cm links at 12 km/h strike about 35 times a second.
Buf tracks(Rng& r) {
    const float s = 5;
    Buf b(samples(s), 0);
    int links = int(35 * s);
    Buf hit[24];                                                // links are loose and all ring differently
    for (Buf& h : hit) {
        h.assign(samples(0.06f), 0);
        for (int k = 0; k < 6; ++k) { float q = 420 * std::pow(13.0f, r.u()); ring(h, 0, q, r.in(0.002f, 0.007f), r.in(0.3f, 1.0f) * std::sqrt(900 / q), r); }
        Buf c = noise(r, samples(0.004f));
        add(h, 0, c, 0.5f);
    }
    for (int side = 0; side < 2; ++side) for (int k = 0; k < links; ++k) {
        float x = (float(k) + r.in(-0.16f, 0.16f)) / float(links) + 0.013f * float(side), g = r.u();
        add(b, size_t((x - std::floor(x)) * float(b.size())) % b.size(), hit[size_t(r.u() * 23.99f)], 0.25f + g * g * 0.9f, true);
    }
    for (int k = 0; k < 7; ++k) tone(b, {r.in(0, s), r.in(0.12f, 0.45f), r.in(900, 1700), r.in(1000, 2300), r.in(0.06f, 0.18f), 5, 0.6f, r.in(28, 40), 0.03f, 0.04f}, r, true);     // dry pins squeal
    Buf g = hiss(r, b.size(), 35, 260, true);
    toLevel(b, 0.2f), toLevel(g, 0.13f), times(g, sway(r, g.size(), 12, 0.4f));
    for (size_t i = 0; i < b.size(); ++i) b[i] += g[i];
    drive(b, 1.6f);
    return b;
}
// A squadron at the trot: every horse puts down diagonal pairs of feet, some 80 times a minute each, on dry sandy ground.
Buf hooves(Rng& r) {
    const float s = 6;
    Buf b(samples(s), 0);
    for (int h = 0; h < 16; ++h) {
        int beats = int(r.in(2.45f, 2.85f) * s);
        float off = r.u(), g = r.in(0.35f, 1.0f), body = r.in(90, 230);
        for (int k = 0; k < beats; ++k) {
            float t = std::fmod((float(k) + off + r.in(-0.05f, 0.05f) + 1) / float(beats), 1.0f) * s;
            for (int foot = 0; foot < 2; ++foot) {
                float u = t + float(foot) * r.in(0.012f, 0.035f), a = g * r.in(0.7f, 1.0f);
                ring(b, u, body * r.in(0.85f, 1.2f), 0.012f, 0.40f * a, r, true);
                puff(b, u, 0.045f, r.in(350, 1100), 0.6f, 0.26f * a, r, true), puff(b, u, 0.03f, r.in(1500, 3200), 0.7f, 0.16f * a, r, true);
                if (r.u() < 0.3f) puff(b, u, 0.015f, r.in(3000, 5500), 1.5f, 0.20f * a, r, true);        // a shoe on a stone
            }
        }
    }
    for (int k = 0; k < 40; ++k) ring(b, r.in(0, s), r.in(2600, 5200), r.in(0.01f, 0.05f), 0.03f, r, true);        // bits, buckles, stirrups
    for (int k = 0; k < 3; ++k) puff(b, r.in(0, s), 0.35f, 700, 0.8f, 0.05f, r, true, 0.3f);                       // breath
    return b;
}
Buf march(Rng& r) {                                             // a platoon walking out of step: boots, kit
    const float s = 6;
    Buf b(samples(s), 0);
    for (int m = 0; m < 26; ++m) {
        int steps = int(r.in(1.75f, 1.95f) * s);
        float off = r.u(), g = r.in(0.3f, 1.0f);
        for (int k = 0; k < steps; ++k) {
            float t = std::fmod((float(k) + off + r.in(-0.04f, 0.04f) + 1) / float(steps), 1.0f) * s;
            ring(b, t, r.in(70, 110), 0.012f, 0.20f * g, r, true), puff(b, t, 0.07f, r.in(700, 1600), 0.7f, 0.12f * g, r, true, 0.2f);
        }
    }
    for (int k = 0; k < 50; ++k) ring(b, r.in(0, s), r.in(1800, 4200), r.in(0.006f, 0.03f), 0.04f, r, true);
    return b;
}
// Two or three horse-drawn carts on a country road: iron tyres on sand and stones, loose boards, trace chains, eight horses at a walk.
Buf wagon(Rng& r) {
    const float s = 8;
    Buf b = hiss(r, samples(s), 60, 700, true), grit = hiss(r, b.size(), 900, 5200, true);
    toLevel(b, 0.10f), times(b, sway(r, b.size(), 26, 0.45f)), toLevel(grit, 0.030f), times(grit, sway(r, grit.size(), 44, 0.7f)), add(b, 0, grit, 1);
    for (int k = 0; k < 46; ++k) {                              // a stone under the wheel: the boards answer
        const float t = r.in(0, s), g = r.u();
        ring(b, t, r.in(140, 330), 0.018f, 0.10f + 0.35f * g * g, r, true), puff(b, t, 0.035f, r.in(700, 1900), 0.8f, 0.05f + 0.16f * g * g, r, true);
    }
    for (int k = 0; k < 60; ++k) ring(b, r.in(0, s), r.in(2300, 5200), r.in(0.01f, 0.04f), 0.035f, r, true);       // chains
    for (int h = 0; h < 8; ++h) {                               // four beats to a walking horse's stride, a little under a stride a second
        const int beats = int(r.in(3.3f, 3.9f) * s);
        const float off = r.u(), g = r.in(0.4f, 1.0f);
        for (int k = 0; k < beats; ++k) {
            const float t = std::fmod((float(k) + off + r.in(-0.05f, 0.05f) + 1) / float(beats), 1.0f) * s;
            ring(b, t, r.in(85, 190), 0.012f, 0.20f * g, r, true), puff(b, t, 0.045f, r.in(400, 1300), 0.6f, 0.13f * g, r, true);
        }
    }
    return b;
}
// Soldiers at rest, from a little way off: mess tins, an axe, a pump handle, somebody walking about. No voices: we have none.
Buf camp(Rng& r) {
    const float s = 17;
    Buf b(samples(s), 0);
    for (int k = 0; k < 26; ++k) { const float t = r.in(0, s); for (int j = 0, n = int(r.in(1, 4)); j < n; ++j) ring(b, t + 0.09f * float(j), r.in(1500, 4200), r.in(0.02f, 0.07f), r.in(0.04f, 0.16f), r, true); }
    for (float t = r.in(1, 3), end = t + 5.2f; t < end; t += r.in(0.95f, 1.2f)) ring(b, t, r.in(300, 380), 0.02f, 0.45f, r, true), puff(b, t, 0.03f, r.in(900, 1500), 0.8f, 0.35f, r, true, 0.02f);      // the axe
    for (int m = 0; m < 5; ++m) for (float t = r.in(0, s), end = t + r.in(2, 5); t < end; t += r.in(0.5f, 0.6f)) puff(b, t, 0.07f, r.in(500, 1300), 0.7f, 0.07f, r, true, 0.2f);
    for (int k = 0; k < 3; ++k) puff(b, r.in(0, s), 0.5f, 600, 0.7f, 0.07f, r, true, 0.3f);
    return b;
}
// A goods engine working: four beats of exhaust to a turn of the wheels, the first a little harder, wagons behind.
Buf steam(Rng& r, bool moving) {
    const float s = 6;
    Buf b(samples(s), 0);
    Buf leak = hiss(r, b.size(), 1200, 7000, true);
    toLevel(leak, moving ? 0.03f : 0.05f), times(leak, sway(r, leak.size(), 5, 0.3f));
    add(b, 0, leak, 1);
    if (moving) {
        const int beats = 24;
        for (int k = 0; k < beats; ++k) {
            float t = (float(k) + r.in(-0.02f, 0.02f) + 0.1f) / beats * s, g = k % 4 == 0 ? 1.0f : r.in(0.72f, 0.86f);
            puff(b, t, 0.21f, 330, 0.7f, 0.42f * g, r, true, 0.10f), puff(b, t, 0.17f, 1100, 0.6f, 0.20f * g, r, true, 0.10f);
            ring(b, t, 72, 0.05f, 0.35f * g, r, true);
        }
        for (float t = 0.2f; t < s - 0.2f; t += s / 9) for (float d : {0.0f, 0.11f}) {                        // rail joints
            ring(b, t + d, r.in(160, 210), 0.02f, 0.25f, r, true), puff(b, t + d, 0.03f, r.in(1500, 2500), 1.5f, 0.10f, r, true);
        }
        Buf roll = hiss(r, b.size(), 40, 300, true);
        toLevel(roll, 0.08f), add(b, 0, roll, 1);
    } else for (int k = 0; k < 7; ++k)                          // the air pump, thumping by itself
        for (float d : {0.0f, 0.38f}) puff(b, (float(k) + 0.15f) / 7 * s + d, 0.16f, d > 0 ? 420 : 560, 1.4f, 0.12f, r, true, 0.15f);
    return b;
}
Buf bomber(Rng& r) {                                            // two-engined, high up: two notes nearly alike, beating
    Buf a = engine({8, 12, 2300, 95, 0.4f, 0.03f, 0, 0, 0.05f}, r), b = engine({8, 12, 2316, 96, 0.4f, 0.03f, 0, 0, 0.05f}, r);
    for (size_t i = 0; i < a.size(); ++i) a[i] += b[i];
    // Air in motion between here and there makes it swell and fade.
    times(a, sway(r, a.size(), 5, 0.5f)), filter(a, Low, 500, 0.7f, true);
    return a;
}

// A dive bomber coming down: the engine and the air rise in pitch with its speed for six seconds, then it pulls out and
// away. The howl above them is the wind siren; how many Ju 87s carried one in September 1939 is not settled, so it is modest.
Buf dive(Rng& r) {
    const float s = 9.5f, out = 6.2f;
    Buf b(samples(s), 0), air = hiss(r, b.size(), 200, 3200);
    toLevel(air, 0.5f);
    float eng = 0, howl = 0, slow = 0;
    const float base = r.in(0.96f, 1.04f);
    for (size_t i = 0; i < b.size(); ++i) {
        float t = float(i) / kRate, fast = t < out ? 0.45f + 0.55f * std::pow(t / out, 0.8f) : 1 - 0.45f * std::min(1.0f, (t - out) / 2.2f);
        slow += (r.w() - slow) * 0.0006f;
        eng += (118 + 70 * fast) * base * (1 + slow) / kRate, howl += (250 + 480 * fast) * base * (1 + slow) / kRate;
        float e = 0, h = 0;
        for (int k = 1; k <= 9; ++k) e += std::sin(kTau * eng * float(k) * 0.5f + float(k * k)) / (k % 2 ? 2.2f + float(k) : float(k) * 0.8f);
        for (int k = 1; k <= 4; ++k) h += std::sin(kTau * howl * float(k)) / float(k * k);
        float near = t < out ? 0.12f + 0.88f * std::pow(t / out, 2.2f) : std::exp(-(t - out) / 1.0f);
        b[i] = (0.45f * e + 0.40f * h * std::max(0.0f, fast - 0.45f) * 1.8f + air[i] * fast * fast) * near;
    }
    fade(b, 0.4f, 1.5f), toPeak(b, 1), drive(b, 1.3f);
    return b;
}
Buf fire(Rng& r) {                                              // petrol, rubber and paint burning in a wreck
    const float s = 9;
    Buf b = hiss(r, samples(s), 45, 420, true), a = hiss(r, b.size(), 500, 3500, true);
    toLevel(b, 0.2f), times(b, sway(r, b.size(), 38, 0.55f)), toLevel(a, 0.035f), times(a, sway(r, a.size(), 30, 0.7f)), add(b, 0, a, 1);
    for (int k = 0; k < 130; ++k) { float g = r.u(); puff(b, r.in(0, s), r.in(0.003f, 0.014f), r.in(900, 4500), 0.9f, 0.05f + 0.5f * g * g * g, r, true, 0.02f); }
    return b;
}

// ---- Far and many ---------------------------------------------------------------------------------------------
Buf crackle(Rng& r) {
    Buf b(samples(4), 0);
    for (int k = 0; k < 26; ++k) {
        Buf o = distant(0.6f, r.in(900, 1700), 0.3f, 0.8f, 0.12f, r);
        add(b, samples(r.in(0, 3.1f)), o, r.in(0.12f, 0.6f));
    }
    for (int k = 0; k < 3; ++k) add(b, samples(r.in(0, 2.2f)), machineGun(r.u() < 0.5f ? 850 : 600, int(r.in(4, 9)), true, r.in(0.6f, 0.9f), r), r.in(0.25f, 0.6f));
    fade(b, 0.05f, 0.4f);
    return b;
}
Buf thunder(Rng& r) {                                           // batteries over the horizon
    Buf b(samples(9), 0);
    float t = 0;
    for (int k = 0, n = int(r.in(2, 7)); k < n; ++k, t += r.in(0.15f, 0.9f)) add(b, samples(t), distant(r.in(7, 13), r.in(130, 300), r.in(1.6f, 3.2f), 5, 0.22f, r), r.in(0.4f, 1));
    fade(b, 0.15f, 2);
    return b;
}
Buf barrage(Rng& r) {
    Buf b(samples(20), 0);
    Buf one[24];
    for (Buf& o : one) o = distant(r.in(4, 11), r.in(160, 480), r.in(1.0f, 2.4f), 4, 0.2f, r);
    for (int k = 0; k < 90; ++k) { float g = r.u(); add(b, samples(r.in(0, 20)), one[k % 24], 0.2f + 0.8f * g * g, true); }
    return b;
}

// ---- What flies -----------------------------------------------------------------------------------------------
// A shell coming in: a tearing rush whose pitch sinks as it passes over the top of its curve and down, loudest at the end.
Buf whistle(Rng& r) {
    const float s = 1.9f;
    Buf b = noise(r, samples(s)), t(b.size(), 0);
    // A band whose centre glides: state-variable filter with a moving frequency.
    float lo = 0, bd = 0, f0 = r.in(1500, 2100), f1 = r.in(520, 700);
    for (size_t i = 0; i < b.size(); ++i) {
        float x = float(i) / float(b.size()), f = 2 * std::sin(3.14159f * (f0 * std::pow(f1 / f0, x * x)) / kRate), q = 0.30f;
        lo += f * bd;
        float hi = b[i] - lo - q * bd;
        bd += f * hi;
        t[i] = bd;
    }
    toLevel(t, 0.3f);
    Buf rush = hiss(r, b.size(), 250, 2600);
    toLevel(rush, 0.22f);
    for (size_t i = 0; i < t.size(); ++i) { float x = float(i) / float(t.size()); t[i] = (t[i] + rush[i] * (0.4f + 0.6f * x)) * std::pow(x, 1.7f) * (1 + 0.25f * std::sin(kTau * 23 * x * s)); }
    fade(t, 0.05f, 0.012f);
    return t;
}
Buf snap(Rng& r) {                                              // the shock wave of a bullet: an N, 0.3 ms long, and its echo in the grass
    Buf b(samples(0.35f), 0);
    size_t n = 15;
    for (size_t i = 0; i < n; ++i) b[i + 4] = 1 - 2 * float(i) / float(n - 1);
    Buf h = noise(r, b.size());
    filter(h, High, 1800), toLevel(h, 0.16f);
    for (size_t i = 0; i < b.size(); ++i) b[i] += h[i] * std::exp(-float(i) / (kRate * 0.022f));
    fade(b, 0, 0.1f);
    return b;
}
Buf ricochet(Rng& r) {
    Buf b(samples(1.1f), 0);
    puff(b, 0, 0.03f, 2200, 0.8f, 0.5f, r);
    tone(b, {0.01f, 0.95f, r.in(2600, 3600), r.in(700, 1100), 0.35f, 3, 0.3f, r.in(35, 60), 0.05f, 0.05f}, r);
    for (size_t i = 0; i < b.size(); ++i) b[i] *= std::exp(-float(i) / (kRate * 0.32f));
    return b;
}
Buf clang(Rng& r) {                                             // a shot against armour plate
    Buf b(samples(1.0f), 0);
    puff(b, 0, 0.03f, 2500, 0.6f, 1.0f, r, false, 0.01f);
    for (int k = 0; k < 12; ++k) { float f = 380 * std::pow(11.0f, r.u()); ring(b, 0, f, 0.075f * std::sqrt(500 / f) * r.in(0.6f, 1.6f), 0.45f * r.in(0.3f, 1), r); }
    toPeak(b, 1), drive(b, 1.6f);
    return b;
}
Buf wreck(Rng& r) {                                             // petrol and shells going up
    Buf b = shot(kHe75, 2.0f, r);
    b.resize(samples(5), 0);
    Buf roar = hiss(r, b.size(), 60, 900);
    toLevel(roar, 0.22f);
    for (size_t i = 0; i < roar.size(); ++i) { float t = float(i) / kRate; roar[i] *= std::min(1.0f, t / 0.3f) * std::exp(-t / 1.3f); }
    add(b, 0, roar, 1);
    for (int k = 0; k < 6; ++k) add(b, samples(r.in(0.6f, 3.6f)), shot(kMgShot, 1.5f, r), r.in(0.08f, 0.3f));        // rounds cooking off
    debris(b, 0.5f, 3.5f, 50, 0.05f, r);
    return b;
}

// ---- Voices of animals ----------------------------------------------------------------------------------------
Buf neigh(Rng& r) {                                             // starts high, trembles down, ends in a snort
    Buf b(samples(2.3f), 0);
    const float len = r.in(1.3f, 1.8f), top = r.in(880, 1150), end = r.in(380, 520);
    float ph = 0, trem = 0, drift = 0, loud = 0;
    for (size_t i = 0; i < samples(len); ++i) {
        float x = float(i) / kRate / len;
        drift += (r.w() - drift) * 0.0008f, loud += (r.w() - loud) * 0.002f;
        trem += (12.5f - 5.5f * x) * (1 + 6 * drift) / kRate;
        float shake = std::sin(kTau * trem) + 0.35f * std::sin(kTau * 2 * trem + 1);
        float f = end * std::pow(top / end, (1 - x) * std::min(1.0f, 0.55f + x * 6)) * (1 + (0.02f + 0.10f * x) * shake + 2.5f * drift);
        ph += f / kRate, ph -= std::floor(ph);
        float v = 0, g = 1, e = std::min(1.0f, x / 0.06f) * std::min(1.0f, (1 - x) / 0.25f);
        for (int h = 1; h <= 14 && f * float(h) < 9000; ++h, g *= 0.80f) v += g * std::sin(kTau * ph * float(h));
        b[i + 400] = (v + 1.3f * r.w() * (0.4f + 0.6f * x)) * e * (1 + 0.38f * shake) * (1 + 8 * loud);
    }
    Buf c = b;                                                  // the long head: strongest about 1 and 2.4 kHz
    filter(b, Band, 1000, 0.8f), filter(c, Band, 2400, 1.0f);
    for (size_t i = 0; i < b.size(); ++i) b[i] = 0.35f * (b[i] + 0.8f * c[i]);
    for (int k = 0; k < 11; ++k) puff(b, len + 0.02f + 0.033f * float(k), 0.034f, r.in(450, 900), 0.7f, 0.16f * (1 - float(k) / 12), r);
    return b;
}
Buf robin(Rng& r) {                                             // a thin silvery phrase, no two alike
    Buf b(samples(2.6f), 0);
    for (float t = 0.05f; t < 2.2f;) {
        float d = r.in(0.04f, 0.16f), f = r.in(2600, 6400);
        if (r.u() < 0.35f) for (int k = 0; k < 6 && t < 2.2f; ++k, t += 0.042f) tone(b, {t, 0.034f, f, f * 0.8f, 0.4f}, r);
        else tone(b, {t, d, f, f * r.in(0.65f, 1.4f), r.in(0.3f, 0.7f), 2, 0.12f, r.in(20, 45), 0.05f, 0, r.in(-0.2f, 0.2f)}, r);
        t += d + r.in(0.02f, 0.12f);
    }
    return b;
}
Buf tit(Rng& r) {                                               // "tea-cher, tea-cher"
    Buf b(samples(2.2f), 0);
    float hi = r.in(5200, 6200), lo = hi * r.in(0.66f, 0.76f), gap = r.in(0.36f, 0.44f);
    for (int k = 0; k < 5; ++k) tone(b, {0.03f + gap * float(k), 0.11f, hi, hi * 0.98f, 0.5f, 2, 0.1f}, r), tone(b, {0.03f + gap * float(k) + 0.17f, 0.14f, lo, lo * 0.97f, 0.6f, 2, 0.1f}, r);
    return b;
}
Buf lark(Rng& r) {
    Buf b(samples(7), 0);
    for (float t = 0.05f; t < 6.6f;) {
        float f = r.in(2200, 5200), g = f * r.in(0.7f, 1.35f), d = r.in(0.025f, 0.07f), gap = d + r.in(0.01f, 0.03f);
        for (int k = 0, n = int(r.in(3, 12)); k < n && t < 6.6f; ++k, t += gap) tone(b, {t, d, f, g, r.in(0.35f, 0.6f), 2, 0.12f, 0, 0, 0, 0.1f}, r);
    }
    fade(b, 0.8f, 1.2f);
    return b;
}
Buf crow(Rng& r) {
    Buf b(samples(2.4f), 0);
    float f = r.in(420, 520);
    for (int k = 0, n = int(r.in(2, 4.5f)); k < n; ++k) tone(b, {0.02f + 0.62f * float(k), r.in(0.27f, 0.36f), f * 1.05f, f * 0.86f, 0.4f, 14, 0.86f, 70, 0.05f, 0.35f, 0.06f, 1.2f}, r);
    filter(b, Band, 1500, 0.6f);
    return b;
}
Buf pigeon(Rng& r) {                                            // wood pigeon: coo COO coo, coo-coo
    Buf b(samples(4.6f), 0);
    float at[] = {0, 0.42f, 1.15f, 1.75f, 2.1f}, len[] = {0.26f, 0.58f, 0.42f, 0.24f, 0.30f}, g[] = {0.4f, 0.8f, 0.6f, 0.4f, 0.4f}, f = r.in(440, 490);
    for (int two = 0; two < 2; ++two) for (int k = 0; k < 5; ++k) if (two * 2.55f + at[k] + len[k] < 4.5f)
        tone(b, {0.02f + 2.55f * float(two) + at[k], len[k], f * (k == 1 ? 1.1f : 1), f * 0.96f, g[k], 3, 0.16f, 18, 0.012f, 0.03f, 0.03f}, r);
    return b;
}
Buf owl(Rng& r) {                                               // tawny: a long note, a pause, a short one, a long wavering one
    Buf b(samples(4.8f), 0);
    float f = r.in(760, 880);
    tone(b, {0.05f, 0.75f, f, f * 0.93f, 0.6f, 3, 0.15f, 0, 0, 0.01f, 0.05f}, r), tone(b, {2.5f, 0.12f, f * 0.95f, f * 0.95f, 0.3f, 2, 0.15f}, r);
    tone(b, {2.8f, 1.5f, f * 0.98f, f * 0.88f, 0.65f, 3, 0.15f, 13, 0.02f, 0.01f, 0.05f}, r);
    return b;
}
Buf dog(Rng& r) {
    Buf b(samples(2.6f), 0);
    float f = r.in(330, 520), t = 0.02f;
    for (int k = 0, n = int(r.in(2, 6)); k < n && t < 2.2f; ++k, t += r.in(0.32f, 0.6f)) tone(b, {t, 0.17f, f, f * 0.75f, 0.6f, 10, 0.8f, 0, 0, 0.25f, 0.35f, 0.8f}, r), puff(b, t, 0.12f, 1500, 0.7f, 0.10f, r);
    Buf c = b;
    filter(b, Band, 700, 0.8f), filter(c, Band, 1600, 1.2f);
    for (size_t i = 0; i < b.size(); ++i) b[i] += 0.7f * c[i];
    return b;
}
Buf hen(Rng& r) {
    Buf b(samples(3), 0);
    for (float t = 0.03f; t < 2.5f; t += r.in(0.16f, 0.45f)) tone(b, {t, r.in(0.05f, 0.09f), r.in(480, 620), r.in(380, 460), 0.4f, 8, 0.8f, 0, 0, 0.15f, 0.2f}, r);
    tone(b, {2.55f, 0.35f, 640, 880, 0.5f, 8, 0.8f, 0, 0, 0.1f, 0.1f}, r);
    filter(b, Band, 1300, 0.6f);
    return b;
}
Buf rooster(Rng& r) {
    Buf b(samples(2.8f), 0);
    float f = r.in(520, 600);
    tone(b, {0.02f, 0.20f, f, f * 1.25f, 0.4f, 12, 0.85f, 0, 0, 0.06f}, r), tone(b, {0.27f, 0.17f, f * 1.45f, f * 1.5f, 0.45f, 12, 0.85f, 0, 0, 0.06f}, r);
    tone(b, {0.48f, 0.32f, f * 1.4f, f * 1.6f, 0.55f, 12, 0.85f, 0, 0, 0.05f, 0.08f}, r), tone(b, {0.84f, 1.55f, f * 1.65f, f * 0.95f, 0.6f, 12, 0.84f, 26, 0.012f, 0.06f, 0.08f}, r);
    filter(b, High, 500);
    Buf c = b;
    filter(c, Band, 2300, 1.0f);
    for (size_t i = 0; i < b.size(); ++i) b[i] = 0.4f * b[i] + c[i];
    return b;
}
Buf bell(Rng& r) {                                              // a village church, its bell swinging
    Buf b(samples(14), 0);
    const float ratio[] = {0.5f, 1, 1.19f, 1.5f, 2, 2.51f, 3.01f, 4.1f}, g[] = {0.35f, 0.4f, 0.45f, 0.2f, 0.6f, 0.25f, 0.25f, 0.12f}, d[] = {4, 2.6f, 2.0f, 1.2f, 1.1f, 0.6f, 0.45f, 0.25f};
    float f = r.in(420, 470);
    for (int k = 0; k < 7; ++k) for (int p = 0; p < 8; ++p) ring(b, 0.02f + 1.45f * float(k) + r.in(0, 0.05f), f * ratio[p], d[p], g[p] * r.in(0.75f, 1), r);
    fade(b, 0, 2.5f);
    return b;
}
// Field crickets: chirps of three or four pulses at 4.6 kHz; behind them the dry reeling of bush-crickets above 8 kHz.
Buf insects(Rng& r, bool night) {
    const float s = 12;
    Buf b(samples(s), 0);
    if (night) for (int c = 0; c < 9; ++c) {
        float f = r.in(4300, 4950), g = std::pow(r.u(), 2.0f) * 0.35f + 0.03f, off = r.u();
        int chirps = int(r.in(2.0f, 3.4f) * s), pulses = r.u() < 0.6f ? 3 : 4;
        for (int k = 0; k < chirps; ++k) for (int p = 0; p < pulses; ++p) {
            float t = std::fmod((float(k) + off) / float(chirps) + r.in(0, 0.002f), 1.0f) * s + 0.036f * float(p);
            tone(b, {t, 0.019f, f, f * 0.985f, g * (0.6f + 0.13f * float(p)), 2, 0.06f}, r, true);
        }
    }
    for (int c = 0; c < (night ? 2 : 7); ++c) {
        Buf z = hiss(r, b.size(), night ? 8500 : 6500, night ? 15000 : 13000, true);
        toLevel(z, night ? 0.012f : 0.05f * r.in(0.3f, 1));
        int buzz = int(r.in(night ? 9 : 14, night ? 12 : 22) * s), song = int(r.in(3, 6));
        float o = r.u();
        for (size_t i = 0; i < z.size(); ++i) {
            float x = float(i) / float(z.size()), p = x * float(buzz), q = std::fmod(x * float(song) + o, 1.0f);
            float e = std::pow(0.5f + 0.5f * std::sin(kTau * p), 3.0f);                                             // each stroke of the leg
            if (!night) e *= q < 0.45f ? std::min({1.0f, q / 0.25f, (0.45f - q) / 0.03f}) : 0;                    // a rising phrase, then quiet
            z[i] *= e;
        }
        add(b, 0, z, 1);
    }
    return b;
}

// ---- Air and water --------------------------------------------------------------------------------------------
Buf wind(Rng& r, int kind) {                                    // 0 over grass, 1 in the trees, 2 high up
    const float s = 24;
    size_t n = samples(s);
    Buf b(n, 0);
    struct Layer { float f, q, g; int gusts; float depth; };
    const Layer sets[3][4] = {{{140, 0.5f, 1.0f, 5, 0.5f}, {420, 0.7f, 0.42f, 9, 0.7f}, {1300, 0.6f, 0.15f, 14, 0.7f}, {4200, 0.7f, 0.025f, 18, 0.8f}},
                              {{180, 0.5f, 0.5f, 5, 0.4f}, {900, 0.5f, 0.55f, 9, 0.6f}, {2600, 0.5f, 0.55f, 13, 0.7f}, {6200, 0.6f, 0.28f, 17, 0.8f}},
                              {{90, 0.5f, 1.0f, 4, 0.35f}, {260, 1.2f, 0.45f, 6, 0.6f}, {610, 2.2f, 0.16f, 7, 0.8f}, {1500, 0.8f, 0.03f, 9, 0.6f}}};
    for (const Layer& l : sets[kind]) {
        Buf w = noise(r, n);
        filter(w, Band, l.f, l.q, true), toLevel(w, l.g), times(w, sway(r, n, l.gusts, l.depth));
        add(b, 0, w, 1);
    }
    return b;
}
Buf sea(Rng& r) {
    const float s = 30;
    size_t n = samples(s);
    Buf lo = hiss(r, n, 50, 420, true), mid = hiss(r, n, 350, 2200, true), hi = hiss(r, n, 2200, 9000, true), el(n, 0.25f), em(n, 0.12f), eh(n, 0.08f);
    for (int w = 0; w < 5; ++w) {                               // a wave breaks every six seconds or so, then runs up and hisses back
        float at = (float(w) + r.in(-0.16f, 0.16f) + 0.5f) / 5 * s, g = r.in(0.55f, 1);
        for (size_t i = 0, len = samples(8); i < len; ++i) {
            float t = float(i) / kRate - 2;
            size_t k = (size_t((at + s) * kRate) + i) % n;
            auto hump = [](float x, float up, float down) { return x < 0 ? std::exp(-x * x / (up * up)) : std::exp(-x / down); };
            el[k] += g * hump(t, 0.9f, 1.0f), em[k] += g * hump(t - 0.35f, 0.7f, 1.1f), eh[k] += g * hump(t - 0.9f, 0.7f, 1.7f);
        }
    }
    toLevel(lo, 0.5f), toLevel(mid, 0.32f), toLevel(hi, 0.16f);
    for (size_t i = 0; i < n; ++i) lo[i] = lo[i] * el[i] + mid[i] * em[i] + hi[i] * eh[i];
    return lo;
}
Buf water(Rng& r) {                                             // small waves against a bank; bubbles ring where they close
    const float s = 14;
    Buf b = hiss(r, samples(s), 300, 2200, true);
    toLevel(b, 0.05f), times(b, sway(r, b.size(), 14, 0.9f));
    for (int k = 0; k < 150; ++k) { float f = r.in(420, 1500); tone(b, {r.in(0, s), r.in(0.03f, 0.08f), f, f * r.in(1.05f, 1.4f), r.in(0.02f, 0.12f)}, r, true); }
    return b;
}

// ---- The staff room -------------------------------------------------------------------------------------------
Buf paper(Rng& r) {
    Buf b(samples(0.75f), 0);
    for (int k = 0; k < 130; ++k) { float x = r.u(), e = std::sin(3.14159f * x); puff(b, 0.03f + 0.6f * x, r.in(0.004f, 0.022f), r.in(1800, 7500), 1.1f, r.in(0.1f, 0.8f) * e * e, r); }
    Buf s = hiss(r, b.size(), 1500, 6500);
    toLevel(s, 0.12f);
    for (size_t i = 0; i < s.size(); ++i) { float x = float(i) / float(s.size()); b[i] += s[i] * std::pow(std::sin(3.14159f * std::sqrt(x)), 2.0f); }
    return b;
}
Buf pencil(Rng& r) {
    Buf b(samples(0.8f), 0);
    float t = 0.02f;
    for (int k = 0, n = int(r.in(2, 4.9f)); k < n && t < 0.6f; ++k) {
        float d = r.in(0.07f, 0.20f);
        Buf s = hiss(r, samples(d), 1400, r.in(4200, 6500));
        toLevel(s, r.in(0.25f, 0.5f));
        float grain = r.in(140, 260);
        for (size_t i = 0; i < s.size(); ++i) { float x = float(i) / float(s.size()); s[i] *= std::pow(std::sin(3.14159f * x), 0.7f) * (0.65f + 0.35f * std::sin(kTau * grain * float(i) / kRate)); }
        add(b, samples(t), s, 1), ring(b, t, 420, 0.006f, 0.12f, r);
        t += d + r.in(0.04f, 0.09f);
    }
    return b;
}
Buf stamp(Rng& r) {                                             // on the pad, then on the paper
    Buf b(samples(0.8f), 0);
    for (int k = 0; k < 2; ++k) {
        float t = 0.01f + 0.33f * float(k), g = k ? 1.0f : 0.35f;
        ring(b, t, 118, 0.035f, 0.9f * g, r), ring(b, t, 205, 0.025f, 0.6f * g, r), ring(b, t, 480, 0.012f, 0.3f * g, r);
        puff(b, t, 0.04f, 1500, 0.6f, 0.30f * g, r, false, 0.02f);
        if (k) for (float f : {830.0f, 1370.0f}) ring(b, t + 0.03f, f, 0.02f, 0.05f, r);                          // the desk drawer answers
    }
    return b;
}
Buf telephone(Rng& r) {                                         // two gongs, the hammer driven by 25 Hz ringing current
    Buf b(samples(2.6f), 0);
    const float ratio[] = {1, 2.42f, 2.71f, 4.3f}, gain[] = {1, 0.45f, 0.35f, 0.15f}, gong[] = {1240, 1510};
    for (int k = 0; k < 50; ++k) {
        float t = 0.01f + 0.02f * float(k) + r.in(0, 0.0012f);
        for (int p = 0; p < 4; ++p) ring(b, t, gong[k & 1] * ratio[p], (k > 47 ? 0.30f : 0.10f) / std::sqrt(ratio[p]), 0.2f * gain[p] * r.in(0.8f, 1), r);
        puff(b, t, 0.004f, 3500, 1, 0.12f, r);
    }
    fade(b, 0, 0.6f);
    return b;
}
Buf typewriter(Rng& r) {                                        // a few words: type bars on paper and platen, the carriage a tooth further each time
    Buf b(samples(2.3f), 0);
    float t = 0.02f;
    for (int k = 0, n = int(r.in(7, 13)); k < n && t < 1.9f; ++k) {
        const float g = r.in(0.6f, 1);
        puff(b, t, 0.010f, r.in(2400, 3600), 0.8f, 0.55f * g, r, false, 0.02f), ring(b, t, r.in(420, 560), 0.007f, 0.40f * g, r), ring(b, t, r.in(1500, 2100), 0.006f, 0.25f * g, r);
        puff(b, t + 0.045f, 0.006f, r.in(3000, 4500), 1.2f, 0.16f * g, r, false, 0.02f);                    // it falls back
        t += r.u() < 0.16f ? r.in(0.24f, 0.34f) : r.in(0.10f, 0.17f);
    }
    return b;
}

// ---- Weather --------------------------------------------------------------------------------------------------
// Rain is drops: a hiss where they are many and small, single taps where one hears what they strike.
void drops(Buf& b, int each, float lo, float hi, float body, float loud, Rng& r) {      // each: so many a second; body: how much of a ring there is to one
    const float s = float(b.size()) / kRate;
    for (int k = 0, n = int(float(each) * s); k < n; ++k) {
        const float t = r.in(0, s), g = r.u(), f = lo * std::pow(hi / lo, r.u());
        if (body > 0) ring(b, t, f, body * r.in(0.6f, 1.5f), loud * (0.15f + g * g * g), r, true);
        else puff(b, t, r.in(0.003f, 0.009f), f, 1.0f, loud * (0.15f + g * g * g), r, true, 0.05f);
    }
}
Buf rain(Rng& r, int on) {                                      // 0 grass and fields, 1 leaves, 2 roofs and yards, 3 canvas and helmets
    const float s = 13, lo[] = {2200, 1100, 500, 260}, hi[] = {9500, 7500, 5200, 2600}, bed[] = {0.10f, 0.12f, 0.10f, 0.05f};
    Buf b = hiss(r, samples(s), lo[on], hi[on], true);
    toLevel(b, bed[on]), times(b, sway(r, b.size(), 9, 0.16f));
    if (on == 0) drops(b, 260, 1800, 7000, 0, 0.16f, r);
    if (on == 1) drops(b, 330, 900, 4200, 0, 0.26f, r), drops(b, 14, 500, 900, 0.008f, 0.30f, r);           // and what gathers on a leaf falls as a heavy drop
    if (on == 2) {
        drops(b, 300, 700, 2600, 0, 0.24f, r), drops(b, 12, 700, 1500, 0.02f, 0.28f, r);                     // the gutter drips into a tub
        Buf w = water(r);
        w.resize(b.size(), 0), add(b, 0, w, 0.35f);
    }
    if (on == 3) drops(b, 210, 190, 620, 0.012f, 0.34f, r), drops(b, 120, 900, 2400, 0, 0.14f, r), drops(b, 9, 1900, 3600, 0.022f, 0.16f, r);
    return b;
}
Buf mud(Rng& r) {                                               // boots and hooves pulled out of it
    const float s = 7;
    Buf b(samples(s), 0);
    for (int k = 0; k < 170; ++k) {
        const float t = r.in(0, s), g = r.in(0.3f, 1), d = r.in(0.07f, 0.16f);
        puff(b, t, d, r.in(260, 700), 0.9f, 0.20f * g, r, true, 0.5f);
        const float f = r.in(300, 620);                         // a wet pop at the end: a bubble closing upwards
        tone(b, {std::fmod(t + d * 0.8f, s), 0.035f, f, f * r.in(1.6f, 2.4f), 0.22f * g, 2, 0.2f}, r, true), puff(b, std::fmod(t + d * 0.8f, s), 0.02f, r.in(1400, 2600), 0.8f, 0.10f * g, r, true);
    }
    return b;
}
Buf snow(Rng& r) {                                              // creaking under boots: grains breaking, very many and very short
    const float s = 7;
    Buf b(samples(s), 0);
    for (int k = 0; k < 95; ++k) {
        const float t = r.in(0, s), d = r.in(0.10f, 0.18f), g = r.in(0.3f, 1);
        for (int j = 0; j < 26; ++j) { const float x = r.u(); puff(b, std::fmod(t + d * x, s), 0.004f, r.in(900, 3800), 1.5f, 0.20f * g * std::sin(3.14159f * x), r, true); }
    }
    return b;
}

// ---- What gives way -------------------------------------------------------------------------------------------
// A shell going over, high up and unhurried: a tearing rush that swells, sinks in pitch as it passes and is gone.
Buf rush(Rng& r) {
    const float s = 3.4f, mid = 1.5f;
    Buf in = noise(r, samples(s)), b(in.size(), 0);
    float lo = 0, bd = 0, lo2 = 0, bd2 = 0;
    const float f0 = r.in(820, 1050), flap = r.in(17, 19);
    for (size_t i = 0; i < in.size(); ++i) {
        const float t = float(i) / kRate, pass = std::tanh((mid - t) / 0.55f), f = f0 * (1 + 0.42f * pass);
        auto band = [&](float x, float hz, float q, float& l, float& d) { const float k = 2 * std::sin(3.14159f * hz / kRate); l += k * d; const float h = x - l - q * d; d += k * h; return d; };
        const float near = 1 / (1 + (t - mid) * (t - mid) * 5.5f);
        b[i] = (band(in[i], f, 0.45f, lo, bd) + 0.6f * band(in[i], f * 2.3f, 0.8f, lo2, bd2)) * near * (1 + 0.35f * std::sin(kTau * flap * t));
    }
    fade(b, 0.3f, 0.9f);
    return b;
}
void crack(Buf& b, float at, float gain, float low, Rng& r) {   // of wood: fibres letting go one after another, fast
    puff(b, at, 0.012f, r.in(1400, 2600), 0.7f, gain, r, false, 0.02f), ring(b, at, low * r.in(0.9f, 1.1f), 0.018f, gain * 0.8f, r), ring(b, at, low * r.in(2.1f, 2.9f), 0.009f, gain * 0.5f, r);
    for (int k = 0, n = int(r.in(3, 9)); k < n; ++k) puff(b, at + r.wait(0.03f), 0.006f, r.in(1800, 5200), 0.9f, gain * r.in(0.15f, 0.6f), r, false, 0.02f);
}
// Many pieces coming down between two times, the most of them early: thuds of `lo` to `hi`.
void tumble(Buf& b, float from, float until, int n, float lo, float hi, float gain, Rng& r) {
    for (int k = 0; k < n; ++k) {
        const float x = r.u(), t = from + (until - from) * x * std::sqrt(x), g = gain * r.in(0.15f, 1) * (1 - 0.75f * x), f = lo * std::pow(hi / lo, r.u());
        ring(b, t, f, 0.010f + 1.6f / f, 0.8f * g, r), puff(b, t, r.in(0.015f, 0.05f), f * r.in(2.5f, 5), 0.7f, 0.6f * g, r, false, 0.04f);
    }
}
Buf roof(Rng& r) {                                              // rafters break, then the tiles slide and shatter in the yard
    Buf b(samples(4.6f), 0);
    for (int k = 0; k < 5; ++k) crack(b, 0.02f + r.in(0, 0.55f), r.in(0.4f, 1), r.in(150, 260), r);
    Buf slide = hiss(r, b.size(), 500, 4200);
    toLevel(slide, 0.10f);
    for (size_t i = 0; i < b.size(); ++i) { const float t = float(i) / kRate - 0.35f; b[i] += t > 0 ? slide[i] * std::min(1.0f, t / 0.4f) * std::exp(-t / 0.8f) : 0; }
    tumble(b, 0.45f, 3.4f, 95, 550, 2400, 0.36f, r), tumble(b, 0.6f, 2.6f, 22, 90, 260, 0.6f, r);
    return b;
}
Buf wall(Rng& r) {                                              // bricks: a low rumble with a clatter on top, and dust settling
    Buf b(samples(5), 0);
    Buf low = hiss(r, b.size(), 32, 210), dust = hiss(r, b.size(), 1200, 6000);
    toLevel(low, 0.36f), toLevel(dust, 0.05f);
    for (size_t i = 0; i < b.size(); ++i) { const float t = float(i) / kRate; b[i] = low[i] * std::min(1.0f, t / 0.25f) * std::exp(-t / 0.75f) + dust[i] * std::min(1.0f, t / 0.8f) * std::exp(-t / 1.4f); }
    tumble(b, 0.05f, 3.2f, 130, 130, 900, 0.5f, r);
    return b;
}
Buf tree(Rng& r) {                                              // the trunk goes, the crown comes down through the others, and the ground shakes
    Buf b(samples(4.8f), 0);
    const float down = r.in(1.7f, 2.2f);
    for (int k = 0; k < 9; ++k) { const float x = r.u(); crack(b, 0.02f + 1.1f * x * x, r.in(0.3f, 1) * (1 - 0.5f * x), r.in(170, 330), r); }
    Buf leaves = hiss(r, b.size(), 1300, 8000);
    toLevel(leaves, 0.17f);
    for (size_t i = 0; i < b.size(); ++i) { const float t = float(i) / kRate, u = t - down; b[i] += leaves[i] * (u < 0 ? std::pow(std::max(0.0f, t / down), 3.0f) : std::exp(-u / 0.4f)); }
    ring(b, down, 58, 0.09f, 1.0f, r), ring(b, down, 96, 0.06f, 0.7f, r), puff(b, down, 0.25f, 260, 0.6f, 0.5f, r, false, 0.03f);
    for (int k = 0; k < 14; ++k) crack(b, down + r.wait(0.25f), r.in(0.08f, 0.35f), r.in(400, 900), r);
    return b;
}
Buf fence(Rng& r) {
    Buf b(samples(1.6f), 0);
    for (int k = 0; k < 7; ++k) crack(b, 0.01f + r.in(0, 0.75f), r.in(0.35f, 1), r.in(330, 700), r);
    tumble(b, 0.25f, 1.2f, 12, 250, 700, 0.35f, r);
    return b;
}
Buf splinters(Rng& r) {                                         // twigs and branches after a burst among trees
    Buf b(samples(2.6f), 0);
    for (int k = 0; k < 8; ++k) crack(b, 0.03f + r.wait(0.35f), r.in(0.2f, 0.8f), r.in(350, 900), r);
    Buf leaves = hiss(r, b.size(), 1800, 8500);
    toLevel(leaves, 0.09f);
    for (size_t i = 0; i < b.size(); ++i) { const float t = float(i) / kRate; b[i] += leaves[i] * std::min(1.0f, t / 0.15f) * std::exp(-t / 0.7f); }
    return b;
}
Buf tiles(Rng& r) {                                             // and in a village: tiles, plaster, window panes
    Buf b(samples(2.4f), 0);
    tumble(b, 0.06f, 1.9f, 34, 600, 2600, 0.5f, r);
    for (int k = 0; k < 26; ++k) { const float x = r.u(); ring(b, 0.03f + 0.9f * x * x, r.in(3200, 8200), r.in(0.006f, 0.03f), r.in(0.05f, 0.22f) * (1 - 0.6f * x), r); }
    return b;
}
Buf blaze(Rng& r) {                                             // a house burning: the draught roars, beams crack, sparks
    const float s = 14;
    Buf b = hiss(r, samples(s), 28, 260, true), a = hiss(r, b.size(), 260, 1500, true);
    toLevel(b, 0.30f), times(b, sway(r, b.size(), 40, 0.38f)), toLevel(a, 0.075f), times(a, sway(r, a.size(), 55, 0.5f)), add(b, 0, a, 1);
    for (int k = 0; k < 240; ++k) { const float g = r.u(); puff(b, r.in(0, s), r.in(0.003f, 0.012f), r.in(1100, 5200), 0.9f, 0.04f + 0.4f * g * g * g, r, true, 0.02f); }
    for (int k = 0; k < 9; ++k) { const float t = r.in(0, s); ring(b, t, r.in(180, 380), 0.03f, 0.35f, r, true), puff(b, t, 0.03f, r.in(900, 2200), 0.7f, 0.35f, r, true, 0.02f); }
    return b;
}
Buf rubble(Rng& r) {                                            // bricks ground small under tracks
    const float s = 6;
    Buf b = hiss(r, samples(s), 90, 900, true);
    toLevel(b, 0.09f), times(b, sway(r, b.size(), 30, 0.4f));
    for (int k = 0; k < 420; ++k) { const float t = r.in(0, s), g = r.u(), f = r.in(350, 1900); ring(b, t, f, 0.006f, 0.35f * g * g, r, true), puff(b, t, r.in(0.01f, 0.04f), f * 2.5f, 0.7f, 0.22f * g * g, r, true, 0.05f); }
    return b;
}

// ---- Men ------------------------------------------------------------------------------------------------------
// A throat and a mouth: pulses of breath through the vocal cords, then four resonances that make the vowel (frequencies of
// American men by Peterson and Barney, 1952). No words: vowels, a breath before them, a rolled r.
struct Vowel { float f[4]; };
const Vowel kVowels[] = {{{730, 1090, 2440, 3400}}, {{570, 840, 2410, 3300}}, {{300, 870, 2240, 3200}}, {{530, 1840, 2480, 3500}}, {{270, 2290, 3010, 3600}}};       // a o u e i
struct Say { float seconds, from, to; int vowel, then; float loud = 1, roll = 0, breath = 0; };        // Hz; glides from one vowel to the other
struct Throat { float tune = 1, size = 1, rough = 1, effort = 0.5f; };            // size: of the mouth; effort: 0 humming, 1 shouting
void voice(Buf& out, float at, const std::vector<Say>& line, const Throat& t, float gain, Rng& r, bool loop = false) {
    size_t i = samples(at);
    // Above the four that make the vowel there are more, always about the same: without them a voice is muffled.
    static const float above[] = {4400, 5400, 6700};
    double z[7][2] = {};
    float ph = r.u(), drift = 0, shake = 0, air = 0, prev = 0, last = 0;
    const float trem = r.in(4.6f, 6.2f), lot = r.u();
    for (const Say& s : line) {
        const size_t n = samples(s.seconds);
        double a[7] = {}, b1[7] = {}, b2[7] = {};
        for (size_t k = 0; k < n; ++k, ++i) {
            const float x = float(k) / float(n), sec = float(i) / kRate;
            if (k % 64 == 0) for (int q = 0; q < 7; ++q) {
                const float u = std::clamp((x - 0.25f) / 0.5f, 0.0f, 1.0f), base = q > 3 ? above[q - 4] : kVowels[s.vowel].f[q] + (kVowels[s.then].f[q] - kVowels[s.vowel].f[q]) * u * u * (3 - 2 * u);
                const float f = base * t.size * (q == 0 ? 1 + 0.22f * t.effort : 1), w = (60 + 25 * float(q)) * (1 + 0.7f * t.effort), e = std::exp(-3.14159f * w / kRate);     // a wide open mouth raises the first
                b1[q] = 2 * double(e) * std::cos(6.283185307 * double(f) / kRate), b2[q] = -double(e) * double(e), a[q] = 1 - b1[q] - b2[q];
            }
            drift += (r.w() - drift) * 0.0006f, shake += (r.w() - shake) * 0.02f, air += (r.w() - air) * 0.5f;
            const float f0 = s.from * std::pow(s.to / s.from, x) * t.tune * (1 + 1.6f * drift + 0.03f * t.rough * shake + 0.008f * std::sin(kTau * (trem * sec + lot)));
            ph += f0 / kRate, ph -= std::floor(ph);
            // Rosenberg's pulse, open for `open` of the round; harder effort closes the cords faster.
            const float open = 0.62f - 0.20f * t.effort, rise = open * 0.68f, fall = open - rise;
            const float flow = ph < rise ? 0.5f * (1 - std::cos(3.14159f * ph / rise)) : ph < open ? std::cos(1.5708f * (ph - rise) / fall) : 0;
            float v = (flow - prev) * 14 * std::pow(140 / f0, 0.5f);
            prev = flow;
            const float edgy = v - last;                        // effort is heard as brightness more than as loudness
            last = v, v += t.effort * 7 * edgy;
            v = v * (1 - s.breath) + air * (0.02f + 0.05f * t.rough * flow + 0.35f * s.breath);
            const float edge = std::min({1.0f, float(k) / (0.028f * kRate), float(n - k) / (0.05f * kRate)});
            v *= s.loud * edge * (1 + 5 * drift) * (s.roll > 0 ? 0.55f + 0.45f * std::sin(kTau * s.roll * sec) : 1);
            double y = double(v);
            for (int q = 0; q < 7; ++q) { y = a[q] * y + b1[q] * z[q][0] + b2[q] * z[q][1], z[q][1] = z[q][0], z[q][0] = y; }
            size_t at_ = i;
            if (at_ >= out.size()) { if (!loop) return; at_ %= out.size(); }
            out[at_] += float(y) * gain;
        }
    }
}
Throat somebody(Rng& r, float effort) { return {r.in(0.985f, 1.015f), r.in(0.92f, 1.07f), r.in(0.6f, 2.2f), effort * r.in(0.85f, 1.1f)}; }
Buf cheer(Rng& r) {                                             // some fifty of them, storming: u-rrr-a, twice, nobody together
    Buf b(samples(7.5f), 0);
    for (int m = 0; m < 48; ++m) {
        const Throat t = somebody(r, 0.95f);
        const float f = r.in(165, 285), g = std::pow(r.u(), 1.5f) * 0.9f + 0.15f;
        for (float at = r.in(0.05f, 1.3f); at < 5.4f; at += r.in(2.6f, 3.4f)) voice(b, at, {{0.06f, f, f, 2, 2, 0.4f, 0, 1}, {r.in(0.15f, 0.3f), f * 0.85f, f, 2, 2, 0.6f}, {0.14f, f, f * 1.05f, 2, 0, 0.6f, 26}, {r.in(0.9f, 1.9f), f * 1.08f, f * r.in(0.75f, 0.95f), 0, 0, 1}}, t, g, r);
    }
    filter(b, High, 140), fade(b, 0.05f, 1);
    return b;
}
// A company singing on the march, in step at 114 to the minute. The tunes are ours: nobody's song.
Buf song(Rng& r, int which) {
    struct Note { int degree; float beats; };                   // of the major scale, 0 the tonic; 99: breath
    static const std::vector<Note> tunes[2] = {
        {{0, 1}, {0, 1}, {2, 1}, {4, 1}, {4, 1.5f}, {3, 0.5f}, {2, 1}, {99, 1}, {1, 1}, {1, 1}, {3, 1}, {5, 1}, {4, 3}, {99, 1}, {7, 1}, {7, 1}, {6, 1}, {5, 1}, {4, 1.5f}, {3, 0.5f}, {2, 1}, {99, 1}, {3, 1}, {2, 1}, {1, 1}, {4, 1}, {0, 3}, {99, 1}},
        {{4, 1}, {2, 0.5f}, {2, 0.5f}, {0, 1}, {2, 1}, {4, 1}, {4, 1}, {5, 1}, {99, 1}, {5, 1}, {3, 0.5f}, {3, 0.5f}, {1, 1}, {3, 1}, {4, 3}, {99, 1}, {4, 1}, {5, 1}, {6, 1}, {4, 1}, {7, 2}, {5, 1}, {99, 1}, {4, 1}, {3, 1}, {2, 1}, {1, 1}, {0, 3}, {99, 1}}};
    static const int scale[] = {0, 2, 4, 5, 7, 9, 11};
    const float beat = 60.0f / 114, tonic = which ? 131 : 147;      // C, D below middle C
    const auto& tune = tunes[which];
    float beats = 0;
    for (auto& n : tune) beats += n.beats;
    Buf b(samples(beats * beat), 0);
    std::vector<int> vowels;
    for (size_t k = 0; k <= tune.size(); ++k) vowels.push_back(int(r.u() * 4.99f));      // the same words from every mouth
    for (int m = 0; m < 26; ++m) {
        Throat t = somebody(r, r.in(0.35f, 0.7f));
        t.tune *= r.u() < 0.12f ? r.in(0.965f, 1.03f) : 1;      // there is always one
        const bool second = m % 4 == 3;                         // a third below
        std::vector<Say> line;
        for (size_t k = 0; k < tune.size(); ++k) {
            const float len = tune[k].beats * beat;
            if (tune[k].degree == 99) { line.push_back({len, 100, 100, 0, 0, 0}); continue; }
            const int d = tune[k].degree - (second ? 2 : 0) + 7, semis = scale[d % 7] + 12 * (d / 7) - 12;
            const float f = tonic * std::pow(2.0f, float(semis) / 12), hard = r.in(0.05f, 0.08f);
            line.push_back({hard, f * 0.985f, f, vowels[k], vowels[k], 0.35f, 0, 0.5f}), line.push_back({len - hard, f, f * 0.995f, vowels[k], r.u() < 0.3f ? vowels[k + 1] : vowels[k], tune[k].beats >= 2 ? 1.0f : 0.85f});
        }
        voice(b, r.in(0, 0.075f), line, t, std::pow(r.u(), 1.3f) * 0.8f + 0.2f, r, true);
    }
    filter(b, High, 110, 0.707f, true);
    return b;
}
// Some twenty people talking low, each to his neighbour: tired, now and then a word, never a cry.
Buf murmur(Rng& r) {
    Buf b(samples(16), 0);
    for (int m = 0; m < 18; ++m) {
        const bool woman = m % 3 == 0;
        Throat t = somebody(r, 0.10f);
        if (woman) t.size *= 1.15f;
        const float f = woman ? r.in(165, 225) : r.in(90, 140), g = 0.2f + 0.8f * std::pow(r.u(), 2.0f);
        for (float at = r.in(0, 6); at < 15;) {
            std::vector<Say> line;
            float end = at, h = f * r.in(1.0f, 1.15f);
            for (int k = 0, n = int(r.in(3, 11)); k < n; ++k, h *= r.in(0.94f, 1.02f)) {
                const float len = r.in(0.09f, 0.24f);
                line.push_back({len, h, h * r.in(0.93f, 1.05f), int(r.u() * 4.99f), int(r.u() * 4.99f), r.in(0.4f, 1), 0, 0.22f}), end += len;
            }
            voice(b, at, line, t, g, r, true), at = end + r.in(1.5f, 7);
        }
    }
    filter(b, High, 90, 0.707f, true), filter(b, Low, 2600, 0.707f, true);
    return b;
}

// ---- Behind the front -----------------------------------------------------------------------------------------
Buf feet(Rng& r) {                                              // a hundred men who no longer lift them
    const float s = 9;
    Buf b(samples(s), 0);
    for (int m = 0; m < 46; ++m) {
        const int steps = int(r.in(1.35f, 1.6f) * s);
        const float off = r.u(), g = r.in(0.3f, 1.0f);
        for (int k = 0; k < steps; ++k) {
            const float t = std::fmod((float(k) + off + r.in(-0.07f, 0.07f) + 1) / float(steps), 1.0f) * s;
            puff(b, t, r.in(0.10f, 0.22f), r.in(600, 2100), 0.6f, 0.10f * g, r, true, 0.4f);
            if (r.u() < 0.6f) ring(b, t, r.in(80, 120), 0.010f, 0.09f * g, r, true);
        }
    }
    return b;
}
Buf people(Rng& r) {                                            // shoes, a handcart, a pram whose wheel wants oil, a bucket on a hook
    const float s = 11;
    Buf b(samples(s), 0);
    for (int m = 0; m < 20; ++m) {
        const int steps = int(r.in(1.5f, 1.95f) * s);
        const float off = r.u(), g = r.in(0.3f, 1.0f);
        for (int k = 0; k < steps; ++k) puff(b, std::fmod((float(k) + off + r.in(-0.05f, 0.05f) + 1) / float(steps), 1.0f) * s, r.in(0.05f, 0.11f), r.in(900, 2600), 0.7f, 0.11f * g, r, true, 0.25f);
    }
    for (int w = 0; w < 2; ++w) {
        const int turns = 9 + 4 * w;
        const float f = r.in(1500, 2300), off = r.u();
        for (int k = 0; k < turns; ++k) tone(b, {(float(k) + off) / float(turns) * s, 0.16f, f, f * r.in(1.05f, 1.12f), 0.035f, 3, 0.35f, 24, 0.01f, 0.05f, 0.1f}, r, true);
    }
    Buf roll = hiss(r, b.size(), 160, 1300, true);
    toLevel(roll, 0.03f), times(roll, sway(r, roll.size(), 40, 0.5f)), add(b, 0, roll, 1);
    for (int k = 0; k < 22; ++k) ring(b, r.in(0, s), r.in(700, 2600), r.in(0.01f, 0.05f), 0.05f, r, true);
    return b;
}
Buf cow(Rng& r) {
    Buf b(samples(2.6f), 0);
    const float f = r.in(105, 135), len = r.in(1.3f, 1.9f);
    tone(b, {0.02f, 0.35f, f * 0.8f, f, 0.35f, 18, 0.88f, 0, 0, 0.10f, 0, 0.5f}, r), tone(b, {0.30f, len, f, f * 0.86f, 0.6f, 18, 0.90f, 5, 0.006f, 0.12f, 0.22f, 0.6f}, r);
    Buf c = b;
    filter(b, Band, 330, 0.8f), filter(c, Band, 950, 1.1f);
    for (size_t i = 0; i < b.size(); ++i) b[i] += 0.6f * c[i];
    return b;
}
Buf kitchen(Rng& r) {                                           // the stove draws, soup boils, a lid, a ladle, mess tins in a queue
    const float s = 13;
    Buf b = hiss(r, samples(s), 70, 500, true);
    toLevel(b, 0.05f), times(b, sway(r, b.size(), 30, 0.4f));
    for (int k = 0; k < 90; ++k) { const float g = r.u(); puff(b, r.in(0, s), 0.006f, r.in(1400, 4600), 0.9f, 0.03f + 0.2f * g * g * g, r, true, 0.02f); }
    for (int k = 0; k < 140; ++k) { const float f = r.in(180, 460); tone(b, {r.in(0, s), 0.05f, f, f * 1.4f, r.in(0.01f, 0.06f)}, r, true); }
    for (int k = 0; k < 6; ++k) { const float t = r.in(0, s); for (float f : {620.0f, 1010.0f, 1730.0f, 2600.0f}) ring(b, t, f * r.in(0.95f, 1.05f), 0.09f, 0.10f, r, true); }
    for (int k = 0; k < 24; ++k) ring(b, r.in(0, s), r.in(1500, 3800), r.in(0.015f, 0.05f), 0.09f, r, true);
    return b;
}
Buf crates(Rng& r) {                                            // passed from hand to hand and stacked
    const float s = 15;
    Buf b(samples(s), 0);
    for (float t = r.in(0.2f, 1); t < s - 0.6f; t += r.in(0.9f, 2.4f)) {
        const float g = r.in(0.4f, 1), low = r.in(95, 150);
        ring(b, t, low, 0.030f, 0.6f * g, r, true), ring(b, t, low * 2.6f, 0.018f, 0.35f * g, r, true), puff(b, t, 0.05f, r.in(500, 1100), 0.7f, 0.30f * g, r, true, 0.03f);
        if (r.u() < 0.5f) puff(b, std::max(0.0f, t - 0.15f), 0.25f, r.in(700, 1500), 0.7f, 0.07f, r, true, 0.4f);       // pushed into place
        if (r.u() < 0.3f) ring(b, t + 0.1f, r.in(1200, 2400), 0.03f, 0.15f, r, true);
    }
    for (int k = 0; k < 40; ++k) puff(b, r.in(0, s), 0.08f, r.in(600, 1400), 0.7f, 0.05f, r, true, 0.3f);
    return b;
}
// The engine pushes, and wagon after wagon takes it up: buffers striking away down the train.
Buf shunt(Rng& r) {
    Buf b(samples(4.6f), 0);
    float t = 0.02f, gap = r.in(0.15f, 0.22f), g = 1;
    for (int k = 0, n = int(r.in(9, 16)); k < n && t < 3.6f; ++k, t += gap * r.in(0.85f, 1.15f), g *= 0.88f, gap *= 0.99f) {
        ring(b, t, r.in(72, 100), 0.05f, 0.6f * g, r), puff(b, t, 0.05f, r.in(900, 1700), 0.6f, 0.45f * g, r, false, 0.02f);
        for (int q = 0; q < 4; ++q) ring(b, t, r.in(380, 2300), r.in(0.02f, 0.08f), 0.22f * g, r);
    }
    tone(b, {t, 0.7f, r.in(420, 560), r.in(330, 420), 0.05f, 6, 0.7f, 17, 0.03f, 0.15f}, r);                  // brakes
    return b;
}
Buf aero(Rng& r) {                                              // one engine, twelve cylinders, close by; and its airscrew, which is the louder of the two
    Buf b = engine({13, 12, r.in(1850, 2050), 120, 0.9f, 0.16f, 0, 0, 0.12f}, r), p = engine({13, 3, r.in(2400, 2560), 85, 1.0f, 0.10f, 0, 0, 0.12f}, r), w = hiss(r, b.size(), 180, 2200, true);
    toLevel(w, 0.10f), times(w, sway(r, w.size(), 43, 0.25f));
    for (size_t i = 0; i < b.size(); ++i) b[i] = 0.6f * b[i] + p[i] + w[i];
    return b;
}

// ---- The sea --------------------------------------------------------------------------------------------------
// Two or three barrels of 28 cm, a few hundredths of a second apart so that the shells do not disturb each other. No trees
// and no walls: what comes back is little, but the long low part carries.
constexpr Blast k280mm{8.0f, 5.5f, 1.0f, {0.75f, 0.70f, 0.52f, 0.38f, 0.28f, 0.19f, 0.11f, 0.055f}, {0.70f, 0.58f, 0.42f, 0.28f, 0.18f, 0.11f, 0.07f, 0.04f}, 0.12f};
Buf shipGun(Rng& r) {
    Buf b(samples(5.7f), 0);
    float t = 0;
    for (int k = 0, n = r.u() < 0.5f ? 2 : 3; k < n; ++k, t += r.in(0.02f, 0.07f)) add(b, samples(t), blast(k280mm, r), r.in(0.8f, 1));
    toPeak(b, 1), drive(b, 2.2f), fade(b, 0, 1.2f);
    return b;
}
Buf shipGunFar(Rng& r) {
    Buf b(samples(9), 0);
    float t = 0;
    for (int k = 0, n = r.u() < 0.5f ? 2 : 3; k < n; ++k, t += r.in(0.03f, 0.09f)) add(b, samples(t), distant(r.in(9, 12), r.in(260, 380), 3.4f, 8.5f, 0.16f, r), r.in(0.7f, 1));
    fade(b, 0, 2);
    return b;
}
// A shell bursts under water: a thud through the sea, the column goes up with a roar, stands, and comes down as heavy rain.
Buf column(Rng& r) {
    const float s = 6.5f, up = r.in(0.5f, 0.75f), down = up + r.in(1.0f, 1.6f);
    Buf b(samples(s), 0), a = hiss(r, b.size(), 130, 2400), c = hiss(r, b.size(), 420, 7500), low = hiss(r, b.size(), 28, 170);
    toLevel(a, 0.30f), toLevel(c, 0.24f), toLevel(low, 0.5f);
    for (size_t i = 0; i < b.size(); ++i) {
        const float t = float(i) / kRate, x = (t - down) / 0.7f;
        b[i] = low[i] * std::min(1.0f, t / 0.01f) * std::exp(-t / 0.22f) + a[i] * std::min(1.0f, t / 0.12f) * std::exp(-std::max(0.0f, t - up * 0.4f) / 0.45f) + c[i] * (x < 0 ? std::exp(-x * x) : std::exp(-(t - down) / 1.3f));
    }
    ring(b, 0.005f, 41, 0.11f, 1.0f, r), ring(b, 0.005f, 67, 0.07f, 0.6f, r);
    for (int k = 0; k < 160; ++k) { const float t = down - 0.3f + r.wait(1.2f); if (t < s - 0.1f) puff(b, t, r.in(0.01f, 0.04f), r.in(500, 3200), 0.8f, 0.22f * std::exp(-(t - down) / 1.5f), r); }
    fade(b, 0, 0.8f);
    return b;
}
Buf ship(Rng& r) {                                              // turbines and fans behind steel, the screws beating slowly
    const float s = 12;
    Buf b = hiss(r, samples(s), 45, 620, true), hum(b.size(), 0);
    toLevel(b, 0.22f);
    auto steady = [&](float hz, float g) { const float cycles = std::round(hz * s), ph = r.u() * kTau; for (size_t i = 0; i < hum.size(); ++i) hum[i] += g * std::sin(float(6.283185307 * std::fmod(double(cycles) * double(i) / double(hum.size()), 1.0)) + ph); };
    for (int k = 1; k <= 7; ++k) steady(118 * float(k), 1 / float(k + 1));
    steady(1460, 0.06f);                                        // the gears
    toLevel(hum, 0.10f), add(b, 0, hum, 1);
    for (size_t i = 0; i < b.size(); ++i) b[i] *= 1 + 0.28f * std::sin(kTau * std::round(3.9f * s) * float(i) / float(b.size()));
    return b;
}
Buf hull(Rng& r) {                                              // the sea along her side: a rush at the bow, slaps under the flare
    const float s = 16;
    Buf b = hiss(r, samples(s), 260, 4200, true), low = hiss(r, b.size(), 60, 420, true);
    toLevel(b, 0.16f), times(b, sway(r, b.size(), 6, 0.45f)), toLevel(low, 0.16f), times(low, sway(r, low.size(), 5, 0.6f)), add(b, 0, low, 1);
    for (int k = 0; k < 7; ++k) {
        const float t = (float(k) + r.in(0.1f, 0.9f)) / 7 * s, g = r.in(0.4f, 1);
        ring(b, t, r.in(48, 85), 0.06f, 0.7f * g, r, true), puff(b, t, 0.45f, r.in(260, 520), 0.6f, 0.5f * g, r, true, 0.08f), puff(b, t + 0.15f, 1.3f, r.in(1500, 3000), 0.5f, 0.28f * g, r, true, 0.2f);
    }
    return b;
}
Buf harbour(Rng& r) {                                           // riveting far off, a winch, a chain, a hammer on a hull; water between quay and side
    const float s = 27;
    Buf b(samples(s), 0);
    for (int run = 0; run < 3; ++run) { float t = r.in(0, s); for (int k = 0, n = int(r.in(14, 30)); k < n; ++k, t += r.in(0.052f, 0.060f)) puff(b, t, 0.02f, r.in(1700, 2300), 1.4f, 0.13f, r, true, 0.02f), ring(b, t, 1240, 0.02f, 0.07f, r, true); }
    { float t = r.in(0, s); for (int k = 0; k < 70; ++k, t += 0.071f * r.in(0.95f, 1.05f)) ring(b, t, r.in(260, 330), 0.012f, 0.16f, r, true), puff(b, t, 0.02f, r.in(700, 1200), 0.8f, 0.10f, r, true, 0.05f); }
    { const float t = r.in(0, s); for (int k = 0; k < 60; ++k) ring(b, t + r.in(0, 2.6f), r.in(900, 3400), r.in(0.01f, 0.03f), r.in(0.03f, 0.13f), r, true); }
    for (int k = 0; k < 7; ++k) { const float t = r.in(0, s), g = r.in(0.4f, 1); for (float f : {410.0f, 690.0f, 1130.0f, 1890.0f}) ring(b, t, f * r.in(0.96f, 1.04f), 0.16f, 0.16f * g, r, true); }
    Buf w = hiss(r, b.size(), 200, 1500, true);
    toLevel(w, 0.035f), times(w, sway(r, w.size(), 14, 0.8f)), add(b, 0, w, 1);
    return b;
}
Buf foghorn(Rng& r) {
    Buf b(samples(6), 0);
    const float f = r.in(112, 150);
    tone(b, {0.05f, 4.6f, f, f * 0.99f, 0.5f, 14, 0.80f, 0, 0, 0.02f, 0.01f, 0.25f}, r), tone(b, {0.05f, 4.6f, f * 1.26f, f * 1.25f, 0.3f, 10, 0.75f, 0, 0, 0.02f, 0.01f, 0.2f}, r);
    fade(b, 0.15f, 0.8f);
    return b;
}
Buf groan(Rng& r) {                                             // plates and frames giving way, and air driven out of her
    Buf b(samples(6), 0);
    for (int k = 0; k < 3; ++k) { const float f = r.in(62, 130); tone(b, {r.in(0, 2.6f), r.in(1.2f, 2.8f), f, f * r.in(0.55f, 0.85f), 0.4f, 16, 0.86f, r.in(9, 16), 0.05f, 0.35f, 0.1f, 0.5f}, r); }
    filter(b, Band, 260, 0.5f), toLevel(b, 0.3f);
    Buf a = hiss(r, b.size(), 300, 3000);
    toLevel(a, 0.12f), fade(a, 1.5f, 2.5f), add(b, 0, a, 1);
    for (int k = 0; k < 6; ++k) ring(b, r.in(0.2f, 4), r.in(90, 240), 0.12f, r.in(0.3f, 0.8f), r);
    fade(b, 0.3f, 1.2f);
    return b;
}
Buf gull(Rng& r) {
    Buf b(samples(3.4f), 0);
    const float f = r.in(1050, 1350);
    float t = 0.02f;
    for (int k = 0, n = int(r.in(2, 8)); k < n && t < 2.9f; ++k) { const float d = k ? r.in(0.16f, 0.24f) : r.in(0.3f, 0.5f); tone(b, {t, d, f * 1.15f, f * 0.82f, 0.5f, 7, 0.72f, 0, 0, 0.08f, 0.25f, 0.5f}, r), t += d + r.in(0.05f, 0.12f); }
    filter(b, High, 700);
    return b;
}

// ---- A town, and the rest -------------------------------------------------------------------------------------
Buf city(Rng& r) {                                              // from over the roofs: wheels on stone everywhere, trams, somebody beating a carpet
    const float s = 29;
    Buf b = hiss(r, samples(s), 50, 520, true), a = hiss(r, b.size(), 500, 2600, true);
    toLevel(b, 0.20f), times(b, sway(r, b.size(), 12, 0.25f)), toLevel(a, 0.035f), times(a, sway(r, a.size(), 20, 0.35f)), add(b, 0, a, 1);
    for (int k = 0; k < 4; ++k) { const float f = r.in(95, 150); tone(b, {r.in(0, s), r.in(4, 7), f, f * r.in(1.2f, 1.6f), 0.05f, 6, 0.6f, 0, 0, 0.02f, 0.1f}, r, true); }       // trams drawing away
    for (int w = 0; w < 5; ++w) { float t = r.in(0, s); const float g = r.in(0.02f, 0.07f); for (int k = 0; k < 60; ++k, t += r.in(0.05f, 0.11f)) puff(b, t, 0.03f, r.in(500, 1500), 0.8f, g, r, true, 0.1f); }   // carts on cobbles
    for (int k = 0; k < 9; ++k) ring(b, 11.0f + 0.62f * float(k), r.in(210, 260), 0.025f, 0.10f, r, true);
    return b;
}
Buf tram(Rng& r) {                                              // two strokes of the bell, wheels in the groove, a squeal in the bend
    Buf b = hiss(r, samples(6.5f), 70, 700);
    toLevel(b, 0.22f);
    for (size_t i = 0; i < b.size(); ++i) { const float x = (float(i) / float(b.size()) - 0.5f) * 4; b[i] *= std::exp(-x * x); }
    for (float t : {1.0f, 1.32f}) for (float f : {2050.0f, 2880.0f, 4310.0f}) ring(b, t, f, 0.22f, 0.12f, r);
    tone(b, {2.6f, 1.6f, r.in(1700, 2100), r.in(2100, 2500), 0.05f, 4, 0.5f, 31, 0.02f, 0.06f, 0.1f}, r);
    fade(b, 0.4f, 1);
    return b;
}
Buf turret(Rng& r) {                                            // several tonnes of steel come down on the field
    Buf b(samples(2.6f), 0);
    ring(b, 0.005f, 52, 0.09f, 1.0f, r), ring(b, 0.005f, 88, 0.06f, 0.7f, r), puff(b, 0, 0.12f, 420, 0.6f, 0.6f, r, false, 0.02f);
    for (float t : {0.005f, r.in(0.35f, 0.55f)}) for (int k = 0; k < 9; ++k) ring(b, t, 190 * std::pow(12.0f, r.u()), r.in(0.04f, 0.22f), (t < 0.01f ? 0.4f : 0.16f) * r.in(0.3f, 1), r);
    toPeak(b, 1), drive(b, 1.5f);
    return b;
}
Buf telegram(Rng& r) {                                          // the machine on the shelf starts by itself, and stops; the strip is torn off
    Buf b(samples(2.4f), 0);
    for (float t = 0.02f; t < 1.5f; t += 0.150f) for (int k = 0; k < 7; ++k) if (r.u() < 0.62f) { const float u = t + 0.020f * float(k) * r.in(0.97f, 1.03f); puff(b, u, 0.006f, r.in(2600, 3800), 1, 0.4f, r, false, 0.02f), ring(b, u, r.in(700, 860), 0.006f, 0.3f, r); }
    Buf motor = hiss(r, b.size(), 120, 900);
    toLevel(motor, 0.035f);
    for (size_t i = 0; i < b.size(); ++i) { const float t = float(i) / kRate; b[i] += motor[i] * (t < 1.6f ? 1 : std::exp(-(t - 1.6f) / 0.1f)); }
    for (int k = 0; k < 50; ++k) puff(b, 1.85f + 0.22f * r.u(), 0.006f, r.in(2500, 8000), 1.2f, 0.25f, r);
    return b;
}
Buf slide(Rng& r) {                                             // a sheet pushed across the table
    Buf b = hiss(r, samples(0.55f), 1100, 6000);
    for (size_t i = 0; i < b.size(); ++i) { const float x = float(i) / float(b.size()); b[i] *= std::pow(std::sin(3.14159f * std::pow(x, 0.7f)), 1.5f) * (1 + 0.3f * std::sin(kTau * 41 * x)); }
    return b;
}
}  // namespace

const char* name(Kind k) { return names[k]; }

// At how many samples a second a sound is kept: the fewest with which, 50 m away, less than a six-hundredth of what the ear
// weighs is lost (28 dB down, A-weighted), and 32,000 where that would ask for more. test_sound measures it again.
int kept(Kind k) {
    switch (k) {
    case kGun105Far: case kThunder: case kBarrage: case kBomber: case kPigeon: case kOwl: case kBell: case kCow: case kShipGunFar: case kMurmur: case kCheer: return 8000;
    case kMg34Far: case kMg13Far: case kWz30Far: case kWz28Far: case kHotchkissFar: case kGun20Far: case kGun37Far: case kGun75Far: case kBurstFar: case kCrackle:
    case kDog: case kShip: case kFoghorn: case kSong: return 12000;
    case kRifleFar: case kSteamWhistle: case kWater: case kCrow: case kHen: case kTelephone: case kGroan: case kCity: case kTram: return 16000;
    case kGun20: case kGun37: case kGun75: case kGun105: case kMortar: case kBurst75: case kBurst105: case kWhistle: case kDive: case kRicochet: case kWreck:
    case kEngineLight: case kEngineHeavy: case kEngineCar: case kMotorcycle: case kIdle: case kWagon: case kCamp: case kLorries: case kSteam: case kFire: case kNeigh:
    case kWindField: case kWindHigh: case kCrickets: case kSea: case kRobin: case kTit: case kLark: case kRooster: case kRainRoof: case kRainCanvas: case kMud:
    case kBlaze: case kKitchen: case kCrates: case kShunt: case kAero: case kShipGun: case kHull: case kHarbour: case kGull: case kTurret: return 24000;
    case kSnap: case kGrasshoppers: case kPaper: case kTypewriter: case kTelegram: return 48000;
    default: return 32000;
    }
}
size_t Bank::bytes() const { size_t n = 0; for (auto& k : sounds_) for (auto& s : k) n += s.pcm.size() * 2; return n; }

void Bank::make(int threads, bool voices, Size size) {
    // A list of sounds to make, each with its own seed, so that it does not matter which thread makes which.
    struct Job { Kind kind; size_t slot; bool loop; uint64_t seed; std::function<Buf(Rng&)> make; };
    std::vector<Job> jobs;
    uint64_t seed = 1939;
    auto many = [&](Kind k, int n, std::function<Buf(Rng&)> make, bool loop = false, int kept = 99) {
        const size_t most = size_t(size == Small ? std::min(kept, (n + 1) / 2) : std::min(kept, n));
        for (int i = 0; i < n; ++i, ++seed) if (size_t(i) < most) jobs.push_back({k, sounds_[k].size(), loop, seed, make}), sounds_[k].emplace_back();
    };
    auto finish = [size](Kind k, Sound& s, Buf b, bool loop) {
        if (loop) { float m = 0; for (float v : b) m += v; m /= float(b.size()); for (float& v : b) v -= m; }
        else filter(b, High, 18), fade(b, 0, std::min(0.25f, float(b.size()) / kRate * 0.15f));
        toPeak(b, 0.9f);
        s.loop = loop, s.rms = level(b);
        if (size != Whole) {
            if (!loop) {                                        // what comes 60 dB after the rest is not heard
                double all = 0, left = 0;
                for (float v : b) all += double(v) * v;
                size_t n = b.size();
                while (n > 1 && left < all * 1e-6) --n, left += double(b[n]) * b[n];
                if (n + samples(0.03f) < b.size()) b.resize(n + samples(0.03f)), fade(b, 0, 0.03f);
            }
            const int rate = size == Small ? std::min(kept(k), 24000) : kept(k);
            if (rate < kRate) b = fewer(b, rate, loop, s.step);
            for (float& v : b) v = std::clamp(v, -1.0f, 1.0f);
        }
        s.pcm.resize(b.size());
        for (size_t i = 0; i < b.size(); ++i) s.pcm[i] = int16_t(std::lround(b[i] * 32767));
    };

    many(kRifle, 6, [](Rng& r) { return shot(kRifleShot, 1.5f, r); });
    many(kRifleFar, 6, [](Rng& r) { return distant(0.6f, r.in(1100, 1700), 0.45f, 1.3f, 0.12f, r); });
    struct Gun { Kind near; float rpm, low; int rounds[4]; };
    // Rounds in a burst: ours, from the "7 to 10" of a German manual for the MG 34 and shorter ones for magazine-fed guns.
    const Gun guns[] = {{kMg34, 850, 1.0f, {5, 7, 9, 13}}, {kMg13, 600, 1.0f, {3, 4, 6, 8}}, {kWz30, 600, 0.9f, {6, 9, 12, 18}}, {kWz28, 600, 0.95f, {2, 3, 4, 6}}, {kHotchkiss, 450, 0.88f, {4, 6, 8, 10}}};
    for (const Gun& g : guns) for (int n : g.rounds) for (bool far : {false, true})
        many(Kind(g.near + far), 1, [=](Rng& r) { return machineGun(g.rpm, n, far, g.low, r); });
    for (int n : {1, 2, 3, 4}) for (bool far : {false, true}) many(far ? kGun20Far : kGun20, 1, [=](Rng& r) { return autocannon(n, far, r); });
    many(kGun37, 3, [](Rng& r) { return shot(k37mm, 1.6f, r); }), many(kGun37Far, 3, [](Rng& r) { return distant(1.8f, 950, 1.0f, 2.6f, 0.14f, r); });
    many(kGun75, 4, [](Rng& r) { return shot(k75mm, 1.7f, r); }), many(kGun75Far, 5, [](Rng& r) { return distant(3.8f, 560, 1.9f, 4.5f, 0.18f, r); });
    many(kGun105, 4, [](Rng& r) { return shot(k105mm, 1.8f, r); }), many(kGun105Far, 5, [](Rng& r) { return distant(5.5f, 430, 2.4f, 5.5f, 0.2f, r); });
    many(kMortar, 3, [](Rng& r) { return shot(kTube, 1.6f, r); });
    many(kBurstSmall, 4, [](Rng& r) { return burst(kHeSmall, 1.8f, 14, r); });
    many(kBurst75, 5, [](Rng& r) { return burst(kHe75, 2.0f, 45, r); }), many(kBurst105, 5, [](Rng& r) { return burst(kHe105, 2.2f, 70, r); });
    many(kBurstFar, 6, [](Rng& r) { return distant(r.in(4.5f, 7), r.in(380, 620), 2.1f, 5, 0.2f, r); });
    many(kWhistle, 4, whistle), many(kSnap, 5, snap), many(kRicochet, 4, ricochet), many(kClang, 4, clang), many(kWreck, 2, wreck);
    many(kCrackle, 4, crackle), many(kThunder, 5, thunder), many(kBarrage, 1, barrage, true);

    // Pz I: four cylinders; Pz II and IV: six and twelve, Maybach. Revolutions of a cross-country crawl, not the maximum.
    many(kEngineLight, 2, [](Rng& r) { return engine({5, 4, r.in(1950, 2150), 105, 0.55f, 0.16f, 700, 0.12f, 0.5f}, r); }, true);
    many(kEngineHeavy, 2, [](Rng& r) { return engine({5, 6, r.in(1900, 2100), 88, 0.60f, 0.15f, 520, 0.16f, 0.5f}, r); }, true);
    many(kEngineCar, 2, [](Rng& r) { return engine({5, 8, r.in(1900, 2200), 120, 0.45f, 0.08f, 900, 0.10f, 0.4f}, r); }, true);
    many(kMotorcycle, 2, [](Rng& r) { return engine({5, 2, r.in(2500, 2900), 150, 0.75f, 0.20f, 0, 0, 0.6f}, r); }, true);
    many(kIdle, 2, [](Rng& r) { return engine({13, 6, r.in(560, 660), 80, 0.35f, 0.14f, 400, 0.08f, 0.3f}, r); }, true);
    many(kTracks, 3, tracks, true), many(kHooves, 2, hooves, true), many(kMarch, 1, march, true);
    many(kSteam, 1, [](Rng& r) { return steam(r, true); }, true), many(kSteamIdle, 1, [](Rng& r) { return steam(r, false); }, true);
    many(kBomber, 1, bomber, true), many(kDive, 3, dive), many(kFire, 2, fire, true);
    many(kNeigh, 3, neigh);
    many(kSteamWhistle, 1, [](Rng& r) {
        Buf b(samples(2.4f), 0);
        for (float f : {523.0f, 659.0f, 790.0f}) tone(b, {0, 2.2f, f, f * 0.985f, 0.3f, 5, 0.4f, 6, 0.004f, 0.01f, 0.02f}, r);
        Buf a = hiss(r, b.size(), 900, 5000);
        toLevel(a, 0.08f), fade(a, 0.05f, 0.5f), add(b, 0, a, 1);
        return b;
    });
    many(kWindField, 1, [](Rng& r) { return wind(r, 0); }, true), many(kWindTrees, 1, [](Rng& r) { return wind(r, 1); }, true), many(kWindHigh, 1, [](Rng& r) { return wind(r, 2); }, true);
    many(kGrasshoppers, 1, [](Rng& r) { return insects(r, false); }, true), many(kCrickets, 1, [](Rng& r) { return insects(r, true); }, true);
    many(kSea, 1, sea, true), many(kWater, 1, water, true);
    many(kRobin, 6, robin), many(kTit, 3, tit), many(kLark, 2, lark), many(kCrow, 4, crow), many(kPigeon, 2, pigeon), many(kOwl, 2, owl);
    many(kDog, 4, dog), many(kHen, 3, hen), many(kRooster, 3, rooster), many(kBell, 1, bell);
    many(kPaper, 4, paper), many(kPencil, 5, pencil), many(kStamp, 2, stamp), many(kTelephone, 1, telephone);

    // Later additions go here, at the end, so that the others keep their seeds and stay as they were.
    many(kWagon, 2, wagon, true), many(kCamp, 2, camp, true, 1);         // of these one is enough: each voice begins somewhere else in it
    many(kTypewriter, 4, typewriter);
    for (int k = 0; k < 4; ++k) many(Kind(kRainGrass + k), 1, [k](Rng& r) { return rain(r, k); }, true);
    many(kMud, 1, mud, true), many(kSnow, 1, snow, true), many(kRush, 3, rush), many(kRoof, 3, roof), many(kWall, 3, wall), many(kTree, 4, tree), many(kFence, 3, fence);
    many(kSplinters, 4, splinters), many(kTiles, 4, tiles), many(kBlaze, 2, blaze, true), many(kRubble, 1, rubble, true);
    many(kLorries, 3, lorries, true, 2);
    if (voices) {
        many(kCheer, 3, cheer);
        for (int k = 0; k < 2; ++k) many(kSong, 1, [k](Rng& r) { return song(r, k); }, true);
    }
    // From here on with seeds of their own, whether there are voices or not.
    seed = 5000;
    many(kFeet, 2, feet, true), many(kPeople, 2, people, true), many(kCow, 3, cow), many(kKitchen, 1, kitchen, true), many(kCrates, 2, crates, true, 1), many(kShunt, 4, shunt), many(kAero, 2, aero, true);
    many(kShipGun, 4, shipGun), many(kShipGunFar, 4, shipGunFar), many(kColumn, 5, column), many(kShip, 1, ship, true), many(kHull, 1, hull, true), many(kHarbour, 1, harbour, true);
    many(kFoghorn, 2, foghorn), many(kGroan, 3, groan), many(kGull, 4, gull), many(kCity, 1, city, true), many(kTram, 3, tram), many(kTurret, 3, turret), many(kTelegram, 3, telegram), many(kSlide, 3, slide);
    if (voices) seed = 7000, many(kMurmur, 2, murmur, true);
    // More takes of what is heard dozens of times a minute from afar, or one knows a shot again. The guns' in the order of their lengths.
    if (size != Small) {
        seed = 9000;
        many(kRifleFar, 10, [](Rng& r) { return distant(0.6f, r.in(1100, 1700), 0.45f, 1.3f, 0.12f, r); });
        for (const Gun& g : guns) for (int t = 0; t < 2; ++t) for (int n : g.rounds)
            many(Kind(g.near + 1), 1, [=](Rng& r) { return machineGun(g.rpm, n, true, g.low, r); });
        for (int t = 0; t < 2; ++t) for (int n : {1, 2, 3, 4}) many(kGun20Far, 1, [=](Rng& r) { return autocannon(n, true, r); });
        many(kCrackle, 6, crackle), many(kBurstSmall, 4, [](Rng& r) { return burst(kHeSmall, 1.8f, 14, r); }), many(kMortar, 3, [](Rng& r) { return shot(kTube, 1.6f, r); });
        many(kGun37Far, 2, [](Rng& r) { return distant(1.8f, 950, 1.0f, 2.6f, 0.14f, r); });
    }

    std::atomic<size_t> next{0};
    auto work = [&] {
        for (size_t i; !stop_ && (i = next++) < jobs.size();) {
            Rng r(jobs[i].seed);
            finish(jobs[i].kind, sounds_[jobs[i].kind][jobs[i].slot], jobs[i].make(r), jobs[i].loop);
        }
    };
    std::vector<std::thread> others;
    for (int t = 1; t < threads; ++t) others.emplace_back(work);
    work();
    for (auto& t : others) t.join();
    if (!stop_) ready_.store(true, std::memory_order_release);
}
}  // namespace sound
