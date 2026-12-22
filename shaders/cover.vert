#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
// Grass, stubble, clods and stones close up: eight triangles for each, bent into shape here. Which sprigs there are: src/render/cover.cpp.
struct Sprig { uint xy; float z; uint look, crop, grass; };         // look: kind on tilled land, on grass (4 bits each), their sizes (cm, 7 bits each), turn (10); crop: colour and lot
layout(set = 1, binding = 0, std430) readonly buffer Sprigs { Sprig s[]; } sprigs;
CONSTANTS { vec2 at, corner; float tile; uint layer, first; float share; ivec2 world; vec2 part; };        // the square's corner from the eye, in its tile, and on the map: metres and the rest
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec4 vColour;                              // and how much of the sun it takes
const float SQUARE = 12.5, SPRIGS = 625.0;
const uint TUFT = 1u, STUBBLE = 2u, CORN = 3u, LEAVES = 4u, LUMP = 5u;

// Shares of wood, crop, town and grass on the ground here: as cover() in terrain.frag, for what matters.
vec4 kindOf(uint q) { return q == 1u ? vec4(1, 0, 0, 0) : q == 2u ? vec4(.35, 0, 0, .65) : q == 3u ? vec4(0, 0, 0, 1) : q == 4u ? vec4(0, 1, 0, 0) : q == 5u ? vec4(0, 0, 1, 0) : vec4(0); }
vec4 ground(vec2 p) {
    vec2 c = p * 256.0 + 0.5;
    ivec2 i = ivec2(floor(c));
    vec2 f = c - vec2(i);
    vec4 sum = vec4(0);
    for (int k = 0; k < 4; ++k) {
        ivec2 o = ivec2(k & 1, k >> 1);
        uvec2 v = texelFetch(covers, ivec3(clamp(i + o, ivec2(0), ivec2(257)), layer), 0).rg;
        sum += (o.x == 1 ? f.x : 1.0 - f.x) * (o.y == 1 ? f.y : 1.0 - f.y) * mix(kindOf(v.x & 15u), kindOf(v.x >> 4), float(v.y) / 510.0);
    }
    return sum;
}
float noise(ivec2 w, vec2 f, int cell, uint s) {                     // as in terrain.frag, close up
    int period = cell * 256;
    ivec2 q = w + int(s) * ivec2(7919, 4241);
    return textureLod(sampler2D(noises, REPEAT), (vec2(q - ivec2(floor(vec2(q) / float(period))) * period) + f) / float(period), 0.0).r;
}
vec2 way(float a) { return vec2(cos(a), sin(a)); }

void main() {
    Sprig s = sprigs.s[gl_InstanceIndex];
    vPos = vec3(0), vColour = vec4(0);
    gl_Position = vec4(2.0, 2.0, 2.0, 1.0);                         // nothing, unless it goes on to the end
    vec2 local = vec2(s.xy & 0xffffu, s.xy >> 16) / 65535.0 * (SQUARE + 2.0) - 1.0, p = corner + local / tile;
    vec3 foot = vec3(at + local, s.z * frame.exag - frame.camZ);
    float d = length(foot);
    // The same few metres aside as in terrain.frag; no plant stands in water.
    vec2 spot = part + local;
    ivec2 whole = world + ivec2(floor(spot));
    if (dot(ground(p), vec4(1)) < 0.5) return;
    vec4 shares = ground(p + (vec2(noise(whole, fract(spot), 5, 3u), noise(whole, fract(spot), 5, 53u)) - 0.5) * 15.0 / tile);
    vec4 near = (textureLod(sampler2DArray(lines, SMOOTH), vec3((p * 256.0 + 1.0) / 258.0, layer), 0.0) * 12.0 - 4.0) * tile / 256.0;       // metres to the edge of border, river, rail, road
    if (min(near.y, min(near.z, near.w)) < 0.35) return;
    if (near.y < 2.6) shares = vec4(shares.x, 0.0, shares.z, shares.y + shares.w);        // grass along a brook, not corn
    float lot = float(s.crop >> 24) / 255.0;
    bool tilled = shares.y > 0.5;
    if (shares.z > 0.1) {                                            // between houses, where the yards are green
        vec2 there = part + local;
        ivec2 w = world + ivec2(floor(there));
        shares.w += shares.z * smoothstep(0.44, 0.58, noise(w, fract(there), 37, 2u) * 0.7 + noise(w, fract(there), 5, 3u) * 0.3);
    }
    if (!tilled && shares.w + 0.35 * shares.x < 0.35 + 0.3 * lot) return;
    uint kind = tilled ? s.look & 15u : s.look >> 4 & 15u, h = hash(ivec2(s.xy & 0xffffu, s.xy >> 16), 71u);
    if (kind == 0u) return;
    float size = float(tilled ? s.look >> 8 & 127u : s.look >> 15 & 127u) / 100.0, turn = float(s.look >> 22) * (6.28318 / 1023.0);
    size *= clamp((share * SPRIGS - float(uint(gl_InstanceIndex) - first)) / (0.12 * SPRIGS) + 0.05, 0.0, 1.0);          // the last ones of a square are still coming up
    foot.z -= frame.snow * 0.01;                                     // snow covers what is low
    vec3 c = srgb(unpackUnorm4x8(tilled ? s.crop : s.grass).rgb);
    if (shares.x > 0.5) c *= 0.7;                                    // under trees
    int k = gl_VertexIndex / 3, n = gl_VertexIndex % 3;
    float a = unit((h + uint(k) * 0x9e3779b1u) * 0x85ebca6bu), b = unit((h ^ uint(k) * 0x85ebca6bu) * 0xc2b2ae35u), thin = d * frame.pixel;       // metres a pixel
    vec3 q;
    float light = 1.0;
    if (kind <= STUBBLE && k >= (kind == TUFT ? 7 : 5)) {           // the shade at its foot, and between the rows; or a flat stalk
        vec2 to = -frame.sun.xy / max(frame.sun.z, 0.35), dir = way(turn), side = vec2(-dir.y, dir.x);
        if (kind == TUFT) q = vec3(n == 2 ? to * size * 1.1 : normalize(vec2(-to.y, to.x)) * (0.03 + 0.14 * size) * (n == 0 ? -1.0 : 1.0) + to * size * 0.1, 0.03);
        else q = vec3(side * 0.15 + dir * (float(k - 6) * 0.2 + 0.1 * a) + (n == 2 ? dir * 0.30 : side * max(0.05, thin) * (n == 0 ? -1.0 : 1.0) - dir * 0.15), 0.03);
        light = kind == TUFT ? 0.72 : 0.45;
    } else if (kind <= CORN) {                                      // blades: a foot, and a tip that leans
        vec2 out_ = way(float(k) * 2.4 + float(h & 255u) * 0.0246), side = vec2(-out_.y, out_.x);
        vec2 from = kind == TUFT ? out_ * (0.03 + 0.17 * a) : way(turn) * ((float(k) + a) / 8.0 - 0.5) * 0.56 + vec2(-sin(turn), cos(turn)) * 0.05 * (b - 0.5);
        float high = size * (0.65 + 0.45 * b), lean = kind == TUFT ? 0.95 : 0.17;
        float wide = max(kind == CORN ? 0.030 : kind == TUFT ? 0.045 : 0.022, 1.0 * thin);
        vec2 wind = vec2(sin(frame.time * 1.7 + foot.x * 0.35 + foot.y * 0.2), cos(frame.time * 1.3 + foot.y * 0.3)) * (kind == STUBBLE ? 0.0 : 0.05);
        q = n == 2 ? vec3(from + (out_ * lean * (0.5 + a) + wind) * high, high) : vec3(from + side * wide * (n == 0 ? -0.5 : 0.5), -0.02);
        light = n == 2 ? (kind == STUBBLE ? 1.45 : 1.30) + 0.55 * b : kind == STUBBLE ? 0.8 : kind == TUFT ? 0.80 : 0.45;
    } else {                                                        // a ragged cap: leaves hanging from the middle, or a lump of earth or stone
        bool leaf = kind == LEAVES;
        vec3 P[3];
        for (int i = 0; i < 2; ++i) {
            int e = (k + i) & 7;
            float r = unit((h ^ uint(e) * 0x85ebca6bu) * 0xc2b2ae35u);
            P[i] = leaf ? vec3(way(turn + (float(k) + (i == 0 ? 0.05 : 0.95)) * 0.7854) * size * (0.75 + 0.55 * a), size * (0.25 + 0.35 * b)) : vec3(way(turn + float(e) * 0.7854) * size * (0.7 + 0.6 * r), -0.02);
        }
        P[2] = vec3(leaf ? 0.0 : 0.12 * size, 0.0, size * (leaf ? 0.95 : 0.62));
        q = P[n];
        vec3 up = normalize(cross(P[1] - P[2], P[0] - P[2]) + vec3(0, 0, 1e-6));
        if (up.z < 0.0) up = -up;
        light = 0.25 + 0.75 * max(dot(up, frame.sun), 0.0) / max(frame.sun.z, 0.2);
        if (leaf) light = mix(light, 1.0, 0.5) * (n == 2 ? 0.8 : 1.1);
    }
    vPos = foot + q;
    vColour = vec4(mix(c * (0.9 + 0.2 * b), vec3(0.80, 0.83, 0.88), smoothstep(0.5, 4.0, frame.snow) * 0.5), light);
    gl_Position = frame.viewProj * vec4(vPos, 1.0);
}
