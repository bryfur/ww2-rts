#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; Tiles tiles; };
layout(set = 0, binding = 1) uniform sampler2DArray heights;
layout(set = 0, binding = 2) uniform usampler2DArray covers;
layout(set = 0, binding = 3) uniform sampler2DArray lines;
layout(set = 0, binding = 4) uniform usampler2D owners;
layout(set = 0, binding = 5) uniform sampler2D noises;              // 256 knots a side, repeating, with mips
layout(set = 0, binding = 6) uniform sampler2DShadow shadows;
layout(set = 0, binding = 7) uniform usampler2DArray marks;         // the nearest road: class | surface << 3 | bridge << 6; half width in 1/8 m
layout(location = 0) in vec2 vP;
layout(location = 1) in vec3 vPos;
layout(location = 2) in float vMorph;
layout(location = 3) flat in uint vTile;
layout(location = 0) out vec4 outColour;

// Shares of water, wood, crop, town / grass, bare, snow, marsh for each cover class.
const vec4 SHARE_A[16] = vec4[16](vec4(1,0,0,0), vec4(0,1,0,0), vec4(0,.35,0,0), vec4(0), vec4(0,0,1,0), vec4(0,0,0,1),
    vec4(0), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0));
const vec4 SHARE_B[16] = vec4[16](vec4(0), vec4(0), vec4(.65,0,0,0), vec4(1,0,0,0), vec4(0), vec4(0),
    vec4(0,1,0,0), vec4(0,0,1,0), vec4(0,0,0,1), vec4(0,.5,0,.5), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0));

void cover(uint layer, vec2 p, inout vec4 a, inout vec4 b, float w) {
    vec2 c = p * 256.0 + 0.5;
    ivec2 i = ivec2(floor(c));
    vec2 f = c - vec2(i);
    for (int k = 0; k < 4; ++k) {
        ivec2 o = ivec2(k & 1, k >> 1);
        uvec2 v = texelFetch(covers, ivec3(clamp(i + o, ivec2(0), ivec2(257)), layer), 0).rg;
        float s = w * (o.x == 1 ? f.x : 1.0 - f.x) * (o.y == 1 ? f.y : 1.0 - f.y);
        float second = float(v.y) / 510.0;
        uint c0 = v.x & 15u, c1 = v.x >> 4;
        a += s * mix(SHARE_A[c0], SHARE_A[c1], second);
        b += s * mix(SHARE_B[c0], SHARE_B[c1], second);
    }
}
// Smooth noise 0..1 with knots `cell` metres apart, anywhere on the map: whole metres plus a fraction.
// Fades to its mean by itself when a pixel (`foot` metres) covers several knots.
float noise(ivec2 w, vec2 f, int cell, uint s, float foot) {
    int period = cell * 256;
    ivec2 q = w + int(s) * ivec2(7919, 4241);
    vec2 uv = (vec2(q - ivec2(floorDiv(q.x, period), floorDiv(q.y, period)) * period) + f) / float(period);
    return textureLod(noises, uv, log2(max(foot * 4.0 / float(cell), 1.0))).r;
}
vec2 slope(uint layer, vec2 p, float size) {                        // metres of rise per metre east and north
    vec2 uv = (p * 256.0 + 1.5) / 259.0;
    const float e = 1.0 / 259.0;
    float r = texture(heights, vec3(uv + vec2(e, 0), layer)).r - texture(heights, vec3(uv - vec2(e, 0), layer)).r;
    float u = texture(heights, vec3(uv + vec2(0, e), layer)).r - texture(heights, vec3(uv - vec2(0, e), layer)).r;
    return vec2(r, u) * 6553.5 / (2.0 * size / 256.0);
}

// Fields: the land is divided into blocks of a few hundred metres, each cut into strips lying its own way.
vec3 fields(ivec2 w, vec2 f, float foot, out float furrow) {
    const int C = 620;
    ivec2 c = ivec2(floorDiv(w.x, C), floorDiv(w.y, C));
    vec2 p = vec2(w - c * C) + f;
    float best = 1e9, next = 1e9; uint id = 0u; vec2 rel = vec2(0);
    for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
        uint h = hash(c + ivec2(i, j), 7u);
        vec2 q = (vec2(i, j) + vec2(unit(h), unit(h * 1664525u + 1013904223u)) * 0.8 + 0.1) * float(C);
        vec2 r = p - q;
        float d = max(abs(r.x), abs(r.y)) * 0.6 + length(r) * 0.4;
        if (d < best) { next = best; best = d; id = h; rel = r; } else next = min(next, d);
    }
    float a = unit(id * 69069u) * 3.1416;
    rel = mat2(cos(a), -sin(a), sin(a), cos(a)) * rel;
    float wide = mix(16.0, 75.0, pow(unit(id * 40503u), 1.7)), len = mix(170.0, 420.0, unit(id * 30011u));
    float x = rel.x / wide, sx = floor(x);
    float y = rel.y / len + unit(hash(ivec2(int(sx), int(id & 0xffffu)), 9u)) * 0.6, sy = floor(y);
    uint k = hash(ivec2(int(sx) + int(id & 0xfffu) * 64, int(sy)), id);
    float u = unit(k), v = unit(k * 7919u);
    // The first days of September: grain is in, so stubble and fresh plough, with potatoes and beet still green.
    vec3 col = u < 0.44 ? mix(vec3(0.70, 0.61, 0.38), vec3(0.62, 0.55, 0.34), v)
             : u < 0.64 ? mix(vec3(0.42, 0.33, 0.24), vec3(0.50, 0.40, 0.29), v)
             : u < 0.86 ? mix(vec3(0.30, 0.38, 0.17), vec3(0.38, 0.44, 0.20), v)
                        : mix(vec3(0.44, 0.48, 0.24), vec3(0.52, 0.52, 0.28), v);
    float ex = min(fract(x), 1.0 - fract(x)) * wide, ey = min(fract(y), 1.0 - fract(y)) * len;
    float edge = min(min(ex, ey), (next - best) * 0.5);
    float baulk = 1.0 - smoothstep(0.6, 0.6 + max(foot, 0.5), edge);
    col = mix(col, vec3(0.36, 0.40, 0.20), baulk * 0.7 * clamp(2.5 / max(foot, 0.01), 0.0, 1.0));
    furrow = sin(rel.x * 6.2832 / 0.9) * (1.0 - smoothstep(0.12, 0.35, foot)) * (u < 0.86 ? 1.0 : 0.0);
    return srgb(col);
}

vec4 edges(uint layer, vec2 p, float size) {                        // metres to the edge of border, river, rail, road; below 0 inside
    return (texture(lines, vec3((p * 256.0 + 1.0) / 258.0, layer)) * 12.0 - 4.0) * size / 256.0;
}
const int HIGHWAY = 0, MAIN = 1, SECONDARY = 2, MINOR = 3, STREET = 4, TRACK = 5;
const int CONCRETE = 0, ASPHALT = 1, SETTS = 2, MACADAM = 3, DIRT = 4;

void main() {
    Tile t = tiles.t[vTile];
    float d = length(vPos);
    float foot = d * frame.pixel;                                   // metres across a pixel, seen square on
    float m = clamp(vMorph, 0.0, 1.0);
    vec4 a = vec4(0), b = vec4(0);
    vec2 g = vec2(0);
    vec4 near = vec4(0);                                            // metres to the edge of border, river, rail, road
    uvec2 mark = uvec2(0);
    vec2 pp = t.parentOffset + vP * 0.5;
    if (m < 0.99) {
        cover(t.layer, vP, a, b, 1.0 - m);
        g += slope(t.layer, vP, t.size) * (1.0 - m);
        near += edges(t.layer, vP, t.size) * (1.0 - m);
    }
    if (m > 0.01) {
        cover(t.parentLayer, pp, a, b, m);
        g += slope(t.parentLayer, pp, t.size * 2.0) * m;
        near += edges(t.parentLayer, pp, t.size * 2.0) * m;
    }
    if (m < 0.5) mark = texelFetch(marks, ivec3(ivec2(vP * 256.0 + 1.0), t.layer), 0).rg;
    else mark = texelFetch(marks, ivec3(ivec2(pp * 256.0 + 1.0), t.parentLayer), 0).rg;
    float total = dot(a, vec4(1)) + dot(b, vec4(1));
    a /= total; b /= total;
    if (foot < 60.0) {                                              // rivers and brooks, with an even edge
        float wet = 1.0 - smoothstep(-0.5, 0.5, near.y / max(foot, 0.3) - 0.3);
        a *= 1.0 - wet; b *= 1.0 - wet; a.x += wet;
    }
    vec2 local = vP * t.size;
    ivec2 w = t.world + ivec2(floor(local));
    vec2 f = fract(local);

    // Whose land. One value per kilometre; the drawn border hides the steps.
    ivec2 cell = (w - MAP_ORIGIN) / 1000;
    uint own = texelFetch(owners, clamp(cell, ivec2(0), ivec2(8191)), 0).r;

    // Colours of the ground.
    float n1 = noise(w, f, 211, 1u, foot), n2 = noise(w, f, 37, 2u, foot), n3 = noise(w, f, 5, 3u, foot);
    float n0 = noise(w, f, 5200, 4u, foot);
    float vary = 0.82 + 0.36 * mix(n0, mix(n1, mix(n2, n3, 0.3), 0.5), 0.6);
    vec3 grass = srgb(mix(vec3(0.42, 0.45, 0.22), vec3(0.51, 0.49, 0.27), n1)) * vary;
    vec3 wood = srgb(mix(vec3(0.17, 0.24, 0.12), vec3(0.25, 0.31, 0.14), n1 * 0.6 + n2 * 0.4)) * mix(0.75, 1.2, n2);
    // Crowns, where the trees themselves are too far off to be drawn.
    float crowns = noise(w, f, 11, 6u, foot) * 0.6 + noise(w, f, 6, 8u, foot) * 0.4;
    wood *= mix(1.0, 0.25 + 1.5 * smoothstep(0.25, 0.75, crowns), smoothstep(0.5, 1.2, foot));
    vec3 crop = srgb(mix(vec3(0.53, 0.50, 0.29), vec3(0.58, 0.51, 0.32), n0)) * (0.9 + 0.2 * n1);
    float furrow = 0.0;
    float close = 1.0 - smoothstep(5.0, 20.0, foot);
    if (a.z > 0.01 && close > 0.0) crop = mix(crop, fields(w, f, foot, furrow) * (0.9 + 0.2 * mix(n2, n3, 0.5)), close);
    vec3 town = mix(srgb(vec3(0.52, 0.46, 0.38)), srgb(vec3(0.39, 0.42, 0.22)), foot < 8.0 ? smoothstep(0.38, 0.52, n2 * 0.7 + n3 * 0.3) : 0.45);
    vec3 bare = srgb(mix(vec3(0.52, 0.49, 0.43), vec3(0.60, 0.56, 0.49), n1)) * vary;
    vec3 marsh = srgb(mix(vec3(0.34, 0.37, 0.22), vec3(0.42, 0.40, 0.25), n2)) * vary;
    vec3 ground = a.y * wood + a.z * crop + a.w * town + b.x * grass + b.y * bare + b.z * vec3(0.86, 0.89, 0.93) + b.w * marsh;
    float landShare = 1.0 - a.x;
    if (landShare > 0.001) ground /= landShare;

    // Light. From high up relief is drawn stronger, lit from the north-west as maps are.
    float relief = mix(1.0, 9.0, smoothstep(3.0, 11.0, log(max(foot, 1.0)) * 1.4));
    vec3 nrm = normalize(vec3(-g * relief, 1.0));
    if (close > 0.0) nrm = normalize(nrm + vec3(0.12 * furrow * a.z, 0, 0));
    float high = smoothstep(1.0, 5.5, log(max(foot, 0.1)));
    vec3 sun = normalize(mix(frame.sun, normalize(vec3(-0.55, 0.55, 0.62)), high));
    float lit = max(dot(nrm, sun), 0.0) / max(sun.z, 0.2);
    lit *= sunlight(shadows, frame.sunView, vPos, vec3(0, 0, 1), frame.shadeTexel, frame.shade);
    vec3 light = vec3(1.05, 0.98, 0.86) * lit * 0.80 + vec3(0.32, 0.38, 0.46) * (0.55 + 0.45 * nrm.z);
    vec3 col = ground * light;

    // Water.
    if (a.x > 0.001) {
        vec3 view = normalize(vPos);
        vec3 wn = vec3(0, 0, 1);
        if (foot < 3.0) {
            float s = frame.time;
            ivec2 drift = ivec2(int(s * 1.0), int(s * 0.6));
            vec2 e = vec2(noise(w + drift, f + fract(vec2(s, s * 0.6)), 7, 20u, foot) - 0.5, noise(w - drift, f + 1.0 - fract(vec2(s, s * 0.6)), 9, 21u, foot) - 0.5);
            wn = normalize(vec3(e * 0.10 * (1.0 - foot / 3.0), 1.0));
        }
        vec3 r = reflect(view, wn);
        float fres = 0.03 + 0.97 * pow(1.0 - max(dot(-view, wn), 0.0), 5.0);
        vec3 deep = srgb(mix(vec3(0.21, 0.33, 0.41), vec3(0.24, 0.37, 0.44), n0));
        vec3 water = mix(deep, skyColour(normalize(vec3(r.xy, abs(r.z))), frame.sun), fres * (1.0 - high));
        col = mix(col, water, smoothstep(0.25, 0.75, a.x));
    }

    float px = max(foot, 0.02);
    // Politics: a wash of the owner's colour from high up, and the border itself.
    vec3 nation = srgb(frame.countries.colour[own].rgb);
    bool owned = own != 0u && own != 255u;
    float far = smoothstep(180.0, 900.0, foot);
    float lum = dot(col, vec3(0.3, 0.6, 0.1));
    if (owned) {
        vec3 wash = nation * (0.35 + 2.3 * lum);
        col = mix(col, wash, frame.tint * 0.5 * far * smoothstep(0.7, 0.2, a.x));
        float band = (1.0 - smoothstep(1.0, 9.0, near.x / px)) * smoothstep(3.0, 30.0, foot);
        col = mix(col, nation * (0.3 + 1.6 * lum), band * 0.55 * frame.tint);
    }
    // Lines, never thinner than a pixel or so.
    if (landShare > 0.02 || near.w < 0.0) {
        // Roads: their real width close up, never thinner than a pixel or so, and small ones fade out with height.
        int kind = int(mark.x & 7u), surface = int(mark.x >> 3 & 7u);
        float wide = float(mark.y) / 8.0;
        if (mark.y > 0u) {
            const float LEAST[6] = float[6](1.0, 0.95, 0.7, 0.5, 0.42, 0.38);           // half a line's least width, pixels
            const float GONE[6] = float[6](1400.0, 900.0, 170.0, 34.0, 22.0, 11.0);     // metres a pixel at which it is gone
            float grow = max(0.0, LEAST[kind] * px - wide), e = near.w - grow;
            float on = 1.0 - smoothstep(-0.5, 0.5, e / px);
            float seen = 1.0 - smoothstep(GONE[kind] * 0.4, GONE[kind], foot);
            const vec3 SURFACE[5] = vec3[5](vec3(0.66, 0.64, 0.59), vec3(0.36, 0.36, 0.36), vec3(0.47, 0.44, 0.41), vec3(0.62, 0.57, 0.47), vec3(0.58, 0.49, 0.35));
            vec3 c = srgb(SURFACE[surface]) * (0.85 + 0.3 * n3);
            float out_ = near.w + wide;                             // metres from the middle
            if (foot < 0.6) {
                float fine = 1.0 - smoothstep(0.2, 0.6, foot);
                if (surface == DIRT || surface == MACADAM) {        // wheel tracks, and grass between them
                    float rut = exp(-pow((out_ - 0.75) / 0.28, 2.0));
                    c *= 1.0 - 0.28 * rut * fine;
                    if (kind == TRACK) c = mix(c, ground, fine * (1.0 - smoothstep(0.2, 0.45, out_)) * 0.75);
                }
                if (surface == SETTS) c *= 1.0 - 0.18 * fine * step(0.5, noise(w, f, 1, 31u, foot));
                if (kind == HIGHWAY) c = mix(c, ground, fine * (1.0 - smoothstep(1.9, 2.3, out_)));      // the green strip
            }
            vec3 chart = srgb(kind <= MAIN ? vec3(0.86, 0.80, 0.64) : kind == SECONDARY ? vec3(0.78, 0.73, 0.60) : vec3(0.66, 0.61, 0.49));
            c = mix(c * light, chart * (0.55 + 0.45 * light), smoothstep(1.5, 9.0, foot));
            // A worn verge, and from higher up a dark edge that lifts the road off light fields.
            float verge = 1.0 - smoothstep(0.0, kind == TRACK ? 0.7 : 1.6, near.w + 0.8 * (n3 - 0.5));
            if (foot < 2.0) col = mix(col, srgb(vec3(0.50, 0.46, 0.31)) * light, verge * 0.6 * (1.0 - smoothstep(0.8, 2.0, foot)));
            float casing = (1.0 - smoothstep(0.4, 1.5, e / px)) * smoothstep(2.0, 6.0, foot) * (kind <= SECONDARY ? 0.45 : 0.2);
            col = mix(col, srgb(vec3(0.20, 0.17, 0.13)), casing * seen);
            col = mix(col, c, on * seen * (kind == TRACK ? 0.85 : 0.96));
        }
        float river = 1.0 - smoothstep(0.55, 1.5, near.y / px);
        col = mix(col, srgb(vec3(0.24, 0.38, 0.49)), river * 0.85 * smoothstep(40.0, 60.0, foot));
        float half_ = max(2.6, px * 0.55);
        float rail = 1.0 - smoothstep(half_, half_ + px * 0.9, near.z);
        vec3 railCol = srgb(foot < 0.8 ? vec3(0.38, 0.35, 0.32) : vec3(0.17, 0.15, 0.14));
        col = mix(col, railCol * (foot < 0.8 ? light : vec3(1)), rail * mix(0.95, 0.45, smoothstep(60.0, 260.0, foot)) * (1.0 - smoothstep(420.0, 900.0, foot)));
        if (foot < 0.35) {                                          // the two rails themselves
            float r = abs(near.z - 0.72);
            col = mix(col, vec3(0.10), (1.0 - smoothstep(0.06, 0.06 + px, r)) * 0.8);
        }
    }

    float line = 1.0 - smoothstep(0.8, 1.7, near.x / px);
    col = mix(col, srgb(vec3(0.33, 0.07, 0.06)), line * 0.9 * smoothstep(0.3, 3.0, foot));

    if (own == 255u) {                                              // off the map: bare paper
        vec3 paper = srgb(vec3(0.23, 0.22, 0.20)) * (0.94 + 0.06 * n0);
        col = mix(col, paper, 0.94);
    }
    outColour = vec4(haze(col, vPos, frame.fog, frame.sun), 1.0);
}
