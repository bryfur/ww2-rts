#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
#include "fields.glsl"
// Grass, stubble, clods and stones close up: eight triangles for each (three times as many for the grass at one's feet), bent into shape here. Which sprigs there are: src/render/cover.cpp.
struct Sprig { uint xy; float z; uint look, crop, grass, aside; };         // look: kind on tilled land, on grass (4 bits each), their sizes (cm, 7 bits each), turn (10); crop: colour and lot; aside: the way to the middle line of its strip, 64 metres to 1
layout(set = 1, binding = 0, std430) readonly buffer Sprigs { Sprig s[]; } sprigs;
CONSTANTS { vec2 at, corner; float tile; uint layer, first; float share; ivec2 world; vec2 part; };        // the square's corner from the eye, in its tile, and on the map: metres and the rest
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec4 vColour;                              // and how much of the sun it takes
const float SQUARE = 12.5, SPRIGS = 625.0;
const uint TUFT = 1u, STUBBLE = 2u, CORN = 3u, LEAVES = 4u, LUMP = 5u, SEEDS = 6u, THISTLE = 7u, DOCK = 8u, PAT = 9u, BEET = 10u;

// Shares of wood, crop, town and grass on the ground here: as cover() in terrain.frag, for what matters.
vec4 kindOf(uint q) { return q == 1u ? vec4(1, 0, 0, 0) : q == 2u ? vec4(.35, 0, 0, .65) : q == 3u || q == 11u ? vec4(0, 0, 0, 1) : q == 4u ? vec4(0, 1, 0, 0) : q == 5u ? vec4(0, 0, 1, 0) : vec4(0); }
float turf = 0.0;                                                   // how much of it is mown
vec4 ground(vec2 p) {
    turf = 0.0;
    vec2 c = p * 256.0 + 0.5;
    ivec2 i = ivec2(floor(c));
    vec2 f = c - vec2(i);
    vec4 sum = vec4(0);
    for (int k = 0; k < 4; ++k) {
        ivec2 o = ivec2(k & 1, k >> 1);
        uvec2 v = texelFetch(covers, ivec3(clamp(i + o, ivec2(0), ivec2(257)), layer), 0).rg;
        float s = (o.x == 1 ? f.x : 1.0 - f.x) * (o.y == 1 ? f.y : 1.0 - f.y);
        sum += s * mix(kindOf(v.x & 15u), kindOf(v.x >> 4), float(v.y) / 510.0);
        if ((v.x & 15u) == 11u) turf += s;
    }
    return sum;
}
float noise(ivec2 w, vec2 f, int cell, uint s, float foot) {          // as in terrain.frag, close up
    int period = cell * 256;
    ivec2 q = w + int(s) * ivec2(7919, 4241);
    return textureLod(sampler2D(noises, REPEAT), (vec2(q - ivec2(floor(vec2(q) / float(period))) * period) + f) / float(period), 0.0).r;
}
#include "meadow.glsl"
vec2 way(float a) { return vec2(cos(a), sin(a)); }

void main() {
    Sprig s = sprigs.s[gl_InstanceIndex];
    vPos = vec3(0), vColour = vec4(0);
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);                         // nothing, unless it goes on to the end
    vec2 local = vec2(s.xy & 0xffffu, s.xy >> 16) / 65535.0 * (SQUARE + 2.0) - 1.0, p = corner + local / tile;
    vec3 foot = vec3(at + local, s.z * frame.exag - frame.camZ);
    foot.z += dugBy(foot.xy) * frame.exag;
    float d = length(foot);
    // The same few metres aside as in terrain.frag; no plant stands in water.
    vec2 spot = part + local;
    ivec2 whole = world + ivec2(floor(spot));
    if (dot(ground(p), vec4(1)) < 0.5) return;
    vec4 shares = ground(p + (vec2(noise(whole, fract(spot), 5, 3u, 0.0), noise(whole, fract(spot), 5, 53u, 0.0)) - 0.5) * 15.0 / tile);
    if (shares.y + shares.w > 0.01) {                               // meadow or field: as the middle line of its strip is
        uint q = texelFetch(covers, ivec3(clamp(ivec2((p + unpackSnorm2x16(s.aside) * 64.0 / tile) * 256.0 + 1.0), ivec2(0), ivec2(257)), layer), 0).r & 15u;
        float both = shares.y + shares.w;
        if (q == 4u) shares.y = both, shares.w = 0.0; else if (q == 3u || q == 11u) shares.w = both, shares.y = 0.0;
    }
    vec4 near = (textureLod(sampler2DArray(lines, SMOOTH), vec3((p * 256.0 + 1.0) / 258.0, layer), 0.0) * 12.0 - 4.0) * tile / 256.0;       // metres to the edge of border, river, rail, road
    if (min(near.y, min(near.z, near.w)) < 0.35) return;
    if (near.y < 2.6) shares = vec4(shares.x, 0.0, shares.z, shares.y + shares.w);        // grass along a brook, not corn
    float lot = float(s.crop >> 24) / 255.0;
    bool tilled = shares.y > 0.5;
    if (bareBy(foot.xy) > 0.15 + 0.5 * lot) return;                 // fresh earth round a crater, in a trench
    vec2 there = part + local;
    ivec2 w = world + ivec2(floor(there));
    if (shares.z > 0.1) {                                            // between houses, where the yards are green
        shares.w += shares.z * smoothstep(0.44, 0.58, noise(w, fract(there), 37, 2u, 0.0) * 0.7 + noise(w, fract(there), 5, 3u, 0.0) * 0.3);
    }
    if (!tilled && shares.w + 0.35 * shares.x < 0.35 + 0.3 * lot) return;
    uint kind = tilled ? s.look & 15u : s.look >> 4 & 15u, h = hash(ivec2(s.xy & 0xffffu, s.xy >> 16), 71u);
    if (kind == 0u) return;
    bool mown = !tilled && turf > 0.5;
    if (mown && kind != TUFT) kind = kind == LUMP ? LUMP : TUFT;
    float size = float(tilled ? s.look >> 8 & 127u : s.look >> 15 & 127u) / 100.0, turn = float(s.look >> 22) * (6.28318 / 1023.0);
    if (mown) size = kind == TUFT ? 0.05 + 0.2 * size : 0.3 * size;
    size *= clamp((share * SPRIGS - float(uint(gl_InstanceIndex) - first)) / (0.12 * SPRIGS) + 0.05, 0.0, 1.0);          // the last ones of a square are still coming up
    foot.z -= frame.snow * 0.01;                                     // snow covers what is low
    vec3 c = srgb(unpackUnorm4x8(tilled ? s.crop : s.grass).rgb);
    if (shares.x > 0.5) c *= 0.7;                                    // under trees
    int k = gl_VertexIndex / 3 % 8, n = gl_VertexIndex % 3, child = gl_VertexIndex / 24;
    vec2 wet = vec2(0);
    if (!tilled) {                                                   // lush and dark where it is wet, short and yellow where it is dry
        wet = damp(w, fract(there), 0.0);
        c = srgb(meadow(unpackUnorm4x8(s.grass).rgb, wet, frame.season)) * (shares.x > 0.5 ? 0.7 : 1.0);
        c = mix(c, srgb(vec3(0.41, 0.44, 0.23)), 0.65 * min(1.0, shares.z));            // yards are painted greener
        if (kind == TUFT || kind == SEEDS) size *= 1.0 + 0.45 * wet.x - 0.35 * wet.y;
        if (kind == SEEDS && wet.x > 0.8) kind = TUFT;
    }
    if (child > 0) {                                                 // close up two more tufts beside it, or more of the same plant
        if (kind != TUFT && kind != SEEDS && kind != CORN && kind != LEAVES && kind != BEET) return;
        float stays = 1.0 - (child == 1 ? smoothstep(60.0, 80.0, d) : smoothstep(30.0, 45.0, d));
        if (stays < 0.02) return;
        h = h * 0x9e3779b1u + uint(child);
        if (kind == LEAVES || kind == BEET) size *= mix(0.5, 1.0, stays), turn += 0.4 * float(child);
        else {
            size *= stays;
            if (kind != CORN) kind = TUFT, size *= 0.6 + 0.5 * unit(h * 0x85ebca6bu);
            foot += vec3(way(tilled ? turn : 6.28318 * unit(h)) * (0.16 + 0.16 * unit(h ^ 0x5bd1e995u)) * (kind == CORN ? 1.6 * (child == 1 ? -1.0 : 1.0) : 1.0), -0.02);
        }
    }
    float a = unit((h + uint(k) * 0x9e3779b1u) * 0x85ebca6bu), b = unit((h ^ uint(k) * 0x85ebca6bu) * 0xc2b2ae35u), thin = d * frame.pixel;       // metres a pixel
    vec3 q;
    float light = 1.0;
    vec3 head = c;
    if (kind == SEEDS || kind == DOCK) {                             // stalks with their heads: grasses in seed, flowers, dock gone rusty
        uint which = s.grass >> 24;
        head = srgb(kind == DOCK ? vec3(0.37, 0.25, 0.17) : which == 0u ? vec3(0.66, 0.58, 0.38) : which == 1u ? vec3(0.86, 0.74, 0.16) : which == 2u ? vec3(0.88, 0.87, 0.80) : vec3(0.60, 0.36, 0.52));
    }
    if (kind == SEEDS || (kind == DOCK && k < 4)) {
        int stalk = k & 3;
        float r = unit((h + uint(stalk) * 0x9e3779b1u) * 0x85ebca6bu), high = size * (0.75 + 0.5 * r), wide = kind == DOCK ? 0.05 : 0.022;
        if (kind == DOCK) stalk = k & 1;
        vec2 out_ = way(float(stalk) * 2.1 + float(h & 255u) * 0.0246), side = vec2(-out_.y, out_.x), wind = vec2(sin(frame.time * 1.7 + foot.x * 0.35 + foot.y * 0.2), cos(frame.time * 1.3 + foot.y * 0.3)) * 0.05;
        bool top = kind == DOCK ? k >= 2 : k >= 4;
        vec2 lean = out_ * (kind == DOCK ? 0.15 : 0.45) + wind;
        vec3 tip = vec3(out_ * 0.05 + lean * high, high);
        if (!top) q = n == 2 ? tip : vec3(out_ * 0.05 + side * max(wide * 0.6, 0.7 * thin) * (n == 0 ? -0.5 : 0.5), -0.02), light = n == 2 ? 1.2 : 0.7;
        else {                                                       // the head: a leaf-shaped piece turned to the sky
            float long_ = kind == DOCK ? 0.55 * high : (s.grass >> 24 == 0u ? 0.13 : 0.05);
            q = tip + (n == 2 ? vec3(lean, 1.0) * long_ * 0.5 : vec3(side * max(wide, 1.1 * thin) * (n == 0 ? -1.0 : 1.0) - lean * long_ * 0.4, -long_ * 0.5));
            c = head, light = 1.15;
        }
    } else if (kind == THISTLE) {                                   // prickly leaves up a stalk, a tuft of down or purple on top
        float f_ = float(k) / 7.0;
        vec2 out_ = way(float(k) * 2.4 + turn), side = vec2(-out_.y, out_.x);
        if (k < 6) {
            float at = size * (0.05 + 0.75 * f_), long_ = size * (0.55 - 0.35 * f_);
            q = n == 2 ? vec3(out_ * long_, at + 0.25 * long_) : vec3(side * (n == 0 ? -0.05 : 0.05), at), light = n == 2 ? 1.25 : 0.6;
        } else q = vec3(way(turn + float(k) * 1.5708) * 0.04, size * 0.95) + (n == 2 ? vec3(0, 0, 0.10) : vec3(side * (n == 0 ? -0.045 : 0.045), 0.0)), c = srgb(frame.season < 8.2 ? vec3(0.52, 0.30, 0.50) : vec3(0.68, 0.62, 0.52)), light = 1.2;
    } else if (kind == DOCK) {                                      // its broad leaves
        vec2 out_ = way(float(k) * 1.5708 + turn), side = vec2(-out_.y, out_.x);
        float long_ = 0.20 + 0.14 * a;
        q = n == 0 ? vec3(out_ * 0.02 - side * 0.015, 0.03) : n == 1 ? vec3(out_ * long_ * 0.6 + side * 0.09, 0.10) : vec3(out_ * long_, 0.05), light = n == 0 ? 0.7 : 1.1;
        c = srgb(vec3(0.33, 0.42, 0.18));
    } else if (kind == PAT) {                                       // a cow pat: flat, eight sides
        float r = size * (0.85 + 0.3 * unit(h * uint(k + 3))), r1 = size * (0.85 + 0.3 * unit(h * uint((k + 1 & 7) + 3)));
        q = n == 2 ? vec3(0, 0, 0.05) : vec3(way(turn + float(k + n) * 0.7854) * (n == 0 ? r : r1), 0.01);
        c = srgb(unpackUnorm4x8(tilled ? s.crop : s.grass).rgb), light = n == 2 ? 1.0 : 0.85;
    } else if (kind <= STUBBLE && k >= (kind == TUFT ? 7 : 5)) {           // the shade at its foot, and between the rows; or a flat stalk
        vec2 to = -frame.sun.xy / max(frame.sun.z, 0.55), dir = way(turn), side = vec2(-dir.y, dir.x);
        if (kind == TUFT) q = vec3(n == 2 ? to * size * 1.1 : normalize(vec2(-to.y, to.x)) * (tilled ? 0.03 + 0.14 * size : 0.04 + 0.17 * size) * (n == 0 ? -1.0 : 1.0) + to * size * 0.1, 0.03);
        else q = vec3(side * 0.15 + dir * (float(k - 6) * 0.2 + 0.1 * a) + (n == 2 ? dir * 0.30 : side * max(0.05, thin) * (n == 0 ? -1.0 : 1.0) - dir * 0.15), 0.03);
        light = kind == TUFT ? (tilled ? 0.72 : 0.64) : 0.45;
    } else if (kind <= CORN) {                                      // blades: a foot, and a tip that leans
        vec2 out_ = way(float(k) * 2.4 + float(h & 255u) * 0.0246), side = vec2(-out_.y, out_.x);
        vec2 from = kind == TUFT ? out_ * (0.03 + 0.17 * a) : way(turn) * ((float(k) + a) / 8.0 - 0.5) * 0.56 + vec2(-sin(turn), cos(turn)) * 0.05 * (b - 0.5);
        float high = size * (0.65 + 0.45 * b), lean = kind == TUFT ? 0.95 : 0.17;
        float wide = max(kind == CORN ? 0.030 : kind == TUFT ? (tilled ? 0.045 : 0.060) : 0.022, 1.0 * thin);
        vec2 wind = vec2(sin(frame.time * 1.7 + foot.x * 0.35 + foot.y * 0.2), cos(frame.time * 1.3 + foot.y * 0.3)) * (kind == STUBBLE ? 0.0 : 0.05);
        q = n == 2 ? vec3(from + (out_ * lean * (0.5 + a) + wind) * high, high) : vec3(from + side * wide * (n == 0 ? -0.5 : 0.5), -0.02);
        light = n == 2 ? (kind == STUBBLE ? 1.45 : tilled ? 1.30 : 1.35) + 0.55 * b : kind == STUBBLE ? 0.8 : kind == TUFT ? (tilled ? 0.80 : 0.55) : 0.45;
    } else if (kind == LEAVES) {                                    // haulm of potatoes: a low dome of small leaves, dark inside
        float round_ = 6.28318 * a, up = 0.10 + 0.90 * b;
        vec2 out_ = way(round_), side = vec2(-out_.y, out_.x);
        vec3 on = vec3(out_ * size * sqrt(max(0.0, 1.0 - up * up)) * 1.15, size * 1.05 * up);
        float wide = size * (child == 0 ? 0.95 : 0.80), tilt = 6.28318 * unit(h * uint(k + 11));       // each leaf lies its own way
        side = way(tilt) * 0.55, out_ = mix(out_, way(tilt + 1.5708), 0.45);
        q = on + (n == 2 ? vec3(out_ * 0.75, 0.30 - 0.75 * (1.0 - up)) * wide : vec3(side * (n == 0 ? -1.0 : 1.0) - out_ * 0.30, n == 0 ? 0.16 : -0.10) * wide);
        q.z = max(q.z, 0.02);
        light = (0.38 + 0.66 * up) * (0.78 + 0.46 * unit(h * uint(k + 29))) * (n == 2 ? 1.16 : 0.92) * (0.8 + 0.35 * max(dot(out_, frame.sun.xy), 0.0) / max(frame.sun.z, 0.35));
    } else if (kind == BEET) {                                      // a rosette of long leaves that arch over
        float round_ = turn + (float(k) + 0.33 * float(child)) * 0.7854 + 0.5 * a, up = 0.35 + 0.65 * b;
        vec2 out_ = way(round_), side = vec2(-out_.y, out_.x);
        float long_ = size * (1.25 + 0.40 * a);
        q = n == 0 ? vec3(out_ * 0.10 * long_ - side * 0.05 * long_, 0.05) : n == 1 ? vec3(out_ * 0.66 * long_ + side * 0.30 * long_, 0.95 * long_ * up) : vec3(out_ * long_ * 1.05 - side * 0.12 * long_, 0.62 * long_ * up);
        light = (n == 0 ? 0.45 : n == 1 ? 1.18 : 0.98) * (0.85 + 0.3 * max(dot(out_, frame.sun.xy), 0.0) / max(frame.sun.z, 0.35));
    } else {                                                        // a lump of earth or stone
        vec3 P[3];
        for (int i = 0; i < 2; ++i) {
            int e = (k + i) & 7;
            float r = unit((h ^ uint(e) * 0x85ebca6bu) * 0xc2b2ae35u);
            P[i] = vec3(way(turn + float(e) * 0.7854) * size * (0.7 + 0.6 * r), -0.02);
        }
        P[2] = vec3(0.12 * size, 0.0, size * 0.62);
        q = P[n];
        vec3 up = normalize(cross(P[1] - P[2], P[0] - P[2]) + vec3(0, 0, 1e-6));
        if (up.z < 0.0) up = -up;
        light = 0.25 + 0.75 * max(dot(up, frame.sun), 0.0) / max(frame.sun.z, 0.2);
    }
    vPos = foot + q;
    vColour = vec4(mix(c * (0.9 + 0.2 * b), vec3(0.80, 0.83, 0.88), smoothstep(0.5, 4.0, frame.snow) * 0.5), light);
    gl_Position = frame.viewProj * vec4(vPos, 1.0);
}
