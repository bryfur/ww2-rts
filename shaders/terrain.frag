#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
#include "tiles.glsl"
#include "fields.glsl"
#define GLOBE 3
#include "globe.glsl"
layout(location = 0) in vec2 vP;
layout(location = 1) in vec3 vPos;
layout(location = 2) in float vMorph;
layout(location = 3) flat in uint vTile;
layout(location = 4) in vec2 vFar;                                  // the place in the globe's pictures; near the ground only roughly
layout(location = 0) out vec4 outColour;

// Shares of water, wood, crop, town / grass, bare, snow, marsh for each cover class.
const vec4 SHARE_A[16] = vec4[16](vec4(1,0,0,0), vec4(0,1,0,0), vec4(0,.35,0,0), vec4(0), vec4(0,0,1,0), vec4(0,0,0,1),
    vec4(0), vec4(0), vec4(0), vec4(0), vec4(0,0,0,1), vec4(0), vec4(0), vec4(0), vec4(0), vec4(0));      // 10, City, counts as town; `city` has its share too
const vec4 SHARE_B[16] = vec4[16](vec4(0), vec4(0), vec4(.65,0,0,0), vec4(1,0,0,0), vec4(0), vec4(0),
    vec4(0,1,0,0), vec4(0,0,1,0), vec4(0,0,0,1), vec4(0,.5,0,.5), vec4(0), vec4(1,0,0,0), vec4(0), vec4(0), vec4(0), vec4(0));

float city = 0.0;              // how much of the ground is a city's paved inside: class 10 of map::Cover
float turf = 0.0;              // and how much is mown: class 11, counted as grass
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
        city += s * mix(float(c0 == 10u), float(c1 == 10u), second);
        turf += s * mix(float(c0 == 11u), float(c1 == 11u), second);
    }
}
// Smooth noise 0..1 with knots `cell` metres apart, anywhere on the map: whole metres plus a fraction.
// Fades to its mean by itself when a pixel (`foot` metres) covers several knots.
float noise(ivec2 w, vec2 f, int cell, uint s, float foot) {
    int period = cell * 256;
    ivec2 q = w + int(s) * ivec2(7919, 4241);
    float one = 1.0 / float(period);                                // whole periods go, about: the texture repeats, and whole numbers are slow to divide
    vec2 uv = (vec2(q - ivec2(floor(vec2(q) * one)) * period) + f) * one;
    return textureLod(sampler2D(noises, REPEAT), uv, log2(max(foot * 4.0 / float(cell), 1.0))).r;
}
vec2 slope(uint layer, vec2 p, float size) {                        // metres of rise per metre east and north
    vec2 uv = (p * 256.0 + 1.5) / 259.0;
    const float e = 1.0 / 259.0;
    float r = texture(sampler2DArray(heights, SMOOTH), vec3(uv + vec2(e, 0), layer)).r - texture(sampler2DArray(heights, SMOOTH), vec3(uv - vec2(e, 0), layer)).r;
    float u = texture(sampler2DArray(heights, SMOOTH), vec3(uv + vec2(0, e), layer)).r - texture(sampler2DArray(heights, SMOOTH), vec3(uv - vec2(0, e), layer)).r;
    return vec2(r, u) * 6553.5 / (2.0 * size / 256.0);
}

#include "meadow.glsl"
#include "city.glsl"
#include "margin.glsl"

const int STRIPS = 0, OPEN = 1, SMALL = 2, HUGE = 3;
const int SOUTH = 3, NORTH = 4, ALPINE = 6, RUSSIAN = 7;

vec3 sheaves(vec3 col, Field field, float foot) {                    // sheaves standing in rows on the stubble: from 700 m of them only the dark spot, and their heads
    float gone = smoothstep(0.38, 0.47, foot);                                // that far off on 1080 lines, as in src/render/models.cpp
    if (gone == 0.0) return col;
    vec2 g = field.at / vec2(9.0, 13.0), c = (fract(g) - 0.5) * vec2(9.0, 13.0);
    float r = length(c), sheaf = 1.0 - smoothstep(0.75, 0.75 + max(foot, 0.1), r), dark = 1.0 - smoothstep(0.9, 1.1 + foot, length(c - vec2(0.9, 0.5)));
    float on = gone * step(0.25, unit(hash(ivec2(floor(g)), field.id))) * (1.0 - smoothstep(0.8, 2.0, foot));
    return mix(mix(col, col * 0.55, dark * on), vec3(0.80, 0.69, 0.42), sheaf * on);
}
// What the fields look like through the year. Four kinds of field by lot: winter corn, summer corn, roots, clover or fallow. When each is sown and
// cut is for central Europe, and ours; the south is some weeks ahead and the north behind.
vec3 tilled(Field field, ivec2 w, vec2 f, float foot, int style, float n3, float month, out float furrow) {
    float u = unit(field.id), v = unit(field.id * 7919u), fine = 1.0 - smoothstep(0.10, 0.45, foot);
    float m = month + (style == SOUTH ? 0.8 : style == NORTH ? -0.6 : 0.0) + 0.5 * (v - 0.5);
    if (m >= 13.0) m -= 12.0;
    float rows = 1.0 - smoothstep(0.10, 0.30, foot);
    furrow = 0.0;
    vec3 earth = style == RUSSIAN ? mix(vec3(0.27, 0.22, 0.18), vec3(0.34, 0.28, 0.22), v) : style == SOUTH ? mix(vec3(0.52, 0.38, 0.26), vec3(0.58, 0.45, 0.32), v) : mix(vec3(0.40, 0.32, 0.24), vec3(0.48, 0.39, 0.29), v);
    vec3 stubble = mix(vec3(0.70, 0.61, 0.39), vec3(0.61, 0.54, 0.35), v) * (1.0 + 0.10 * fine * sin(field.at.x * 6.2832 / 2.4));
    vec3 corn = mix(vec3(0.76, 0.63, 0.33), vec3(0.70, 0.60, 0.36), v), young = mix(vec3(0.30, 0.42, 0.16), vec3(0.36, 0.46, 0.20), v), col;
    float plough = sin(field.at.x * 6.2832 / 0.9) * (1.0 - smoothstep(0.12, 0.35, foot));
    earth *= 0.92 + 0.16 * n3;
    bool winter = u < 0.44;
    if (u < 0.64) {
        float cut = winter ? 7.9 : 8.3, turn_ = winter ? 9.3 + 0.7 * unit(field.id * 71u) : 8.7;        // harvest; plough: rye is sown from the middle of September on. As in src/map/land.hpp, tilth()
        float up = winter ? 0.0 : smoothstep(4.6, 5.6, m);                              // summer corn comes up in May
        if (m >= turn_ || (!winter && m < 4.6)) {
            float sown = winter ? smoothstep(10.7, 11.6, m) : 0.0;
            col = mix(earth, mix(young, earth, 0.45), sown), furrow = plough * (1.0 - sown);
        } else if (m >= cut) {
            col = stubble, furrow = 0.35 * sin(field.at.x * 6.2832 / 0.35) * (1.0 - smoothstep(0.05, 0.13, foot));
            if (m < cut + 0.5 + 0.9 * unit(field.id * 53u) && foot < 2.0) col = sheaves(col, field, foot);
        } else {
            vec3 green = winter && m < 4.0 ? mix(young, earth, 0.45) : winter ? mix(mix(young, earth, 0.45), young, smoothstep(4.0, 4.8, m)) : mix(earth, young, up);
            col = mix(green, corn, smoothstep(6.4, 7.4, m));
            col *= 1.0 + 0.10 * (n3 - 0.5) + 0.05 * rows * sin(field.at.x * 6.2832 / 0.4);
        }
    } else if (u < 0.86) {                                          // potatoes and beet, in rows
        float grown = smoothstep(5.8, 6.9, m) * (1.0 - smoothstep(9.9, 10.5, m));
        vec3 leaf = mix(vec3(0.31, 0.38, 0.18), vec3(0.37, 0.42, 0.20), v);
        float row = sin(field.at.x * 6.2832 / 0.75) * rows;
        furrow = 0.8 * row;
        col = mix(earth, mix(leaf, vec3(0.42, 0.34, 0.24), 0.45 * (0.5 - 0.5 * row) * rows), grown);
        if (style == SOUTH) col = mix(col, vec3(0.50, 0.46, 0.28), 0.6 * grown);
    } else col = mix(mix(vec3(0.44, 0.47, 0.25), vec3(0.51, 0.51, 0.29), v), vec3(0.45, 0.42, 0.28), 1.0 - smoothstep(3.5, 5.0, m) + smoothstep(10.8, 12.0, m));
    return srgb(col);
}

// White horses: on the crests, which lie across the wind and run before it; none below 4 m/s, a hundredth of the sea at 10, more in a gale.
float whitecaps(float foot) {
    float U = length(frame.wind);
    if (U < 4.0) return 0.0;
    vec2 e = frame.wind / U, p = frame.eye + vPos.xy;
    float L = 5.0 + 1.3 * U;                                        // from crest to crest, metres
    vec2 q = vec2(dot(p, e) - frame.time * 0.55 * sqrt(L), dot(p, vec2(-e.y, e.x)));      // along the wind and across it
    #define SEA(x, y, o) textureLod(sampler2D(noises, REPEAT), q / (256.0 * vec2(x, y)) + o, log2(max(foot * 3.0 / min(x, y), 1.0))).r
    float h = SEA(L * 0.5, L * 1.7, vec2(0.0)) * 0.6 + SEA(L * 0.23, L * 0.9, vec2(0.37, 0.61)) * 0.4;
    float gusts = SEA(150.0, 90.0, vec2(0.13, 0.29));
    float least = mix(0.90, 0.66, smoothstep(4.0, 17.0, U)) - 0.10 * (gusts - 0.5);
    float white = smoothstep(least, least + 0.07, h);
    // Close up a crest breaks into lace, with a tail of thinner foam behind it.
    float lace = SEA(0.7, 1.1, vec2(0.71, 0.17)) * 0.6 + SEA(0.28, 0.4, vec2(0.43, 0.83)) * 0.4;
    white *= mix(smoothstep(0.38, 0.62, lace + 0.22 * white), 0.75, smoothstep(0.35, 1.2, foot));
    return white * 0.75;
}
vec4 edges(uint layer, vec2 p, float size) {                        // metres to the edge of border, river, rail, road; below 0 inside
    return (texture(sampler2DArray(lines, SMOOTH), vec3((p * 256.0 + 1.0) / 258.0, layer)) * 12.0 - 4.0) * size / 256.0;
}
const int HIGHWAY = 0, MAIN = 1, SECONDARY = 2, MINOR = 3, STREET = 4, TRACK = 5;
const int CONCRETE = 0, ASPHALT = 1, SETTS = 2, MACADAM = 3, DIRT = 4;

float astray(float foot) { return 15.0 * (1.0 - smoothstep(1.2, 2.0, foot)); }

// Lamps in the windows and streets of a town at night: points of warm light, fewer and larger ones from higher up, that thin out where the houses do. lit: the share that is not covered.
vec3 lampsAt(ivec2 w, vec2 f, float foot, int side, float settled, float lit) {
    ivec2 c = ivec2(floorDiv(w.x, side), floorDiv(w.y, side));
    vec2 at = vec2(w - c * side) + f;
    uint h = hash(c, 91u);
    float r = unit(h), many = side > 40 ? 0.42 : 0.24;
    if (r > many * lit * min(1.0, settled * 1.6)) return vec3(0);
    vec2 q = (vec2(0.1) + 0.8 * vec2(unit(h * 69069u), unit(h * 31u + 7u))) * float(side);
    float wide = max(2.6, foot * 0.72), k = unit(h * 1013u + 3u);
    return mix(vec3(1.0, 0.36, 0.08), vec3(1.0, 0.56, 0.22), k) * (0.22 + 1.5 * k * k * k) * exp(-dot(at - q, at - q) / (wide * wide));
}
vec3 lamps(ivec2 w, vec2 f, float foot, float settled, float lit) {
    if (settled < 0.02 || foot > 260.0) return vec3(0);
    float level = max(0.0, log2(foot * 5.0 / 19.0));
    int side = 19 << int(level);
    vec3 c = mix(lampsAt(w, f, foot, side, settled, lit), lampsAt(w, f, foot, side * 2, settled, lit), smoothstep(0.55, 1.0, fract(level)));
    c += vec3(1.0, 0.44, 0.14) * 0.040 * lit * settled * smoothstep(3.0, 40.0, foot);         // what the streets throw up into the haze
    return c * frame.night.y * (1.0 - smoothstep(120.0, 260.0, foot));
}

void main() {
    Tile t = tiles.t[vTile];
    float here = frame.globe.y > 1.5 ? frame.globe.x * chartShare(vFar) : 1.0;         // the chart ends in the globe
    if (here <= 0.0) { outColour = vec4(0.0); return; }
    float d = length(vPos);
    float foot = d * frame.pixel;                                   // metres across a pixel, seen square on
    float m = clamp(vMorph, 0.0, 1.0);
    vec2 local = vP * t.size;
    ivec2 w = t.world + ivec2(floor(local));
    vec2 f = fract(local);
    float n1 = noise(w, f, 211, 1u, foot), n2 = noise(w, f, 37, 2u, foot), n3 = noise(w, f, 5, 3u, foot);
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
    if (foot < 2.0 && m < 0.99) {                                   // no edge of a wood or a field runs along the squares of the land cover: look a few metres aside. Water stays where it is. As in cover.vert
        vec4 c = vec4(0), d_ = vec4(0);
        float paved = city, mown = turf;
        city = turf = 0.0;
        cover(t.layer, vP + (vec2(n3, noise(w, f, 5, 53u, foot)) - 0.5) * astray(foot) / t.size, c, d_, 1.0);
        if (c.x < 0.01) { float dry = 1.0 - a.x; a = vec4(a.x, c.yzw * dry), b = d_ * dry, city *= dry, turf *= dry; } else city = paved, turf = mown;
    }
    float open_ = a.x;                                               // water by the cover alone: fades within a cell of the bank
    if (foot < 60.0) {                                              // rivers and brooks, with an even edge
        float wet = 1.0 - smoothstep(-0.5, 0.5, near.y / max(foot, 0.3) - 0.3);
        a *= 1.0 - wet; b *= 1.0 - wet; a.x += wet;
    }

    // Whose land. One value per kilometre; the drawn border hides the steps.
    ivec2 cell = ivec2(vec2(w - MAP_ORIGIN) * 0.001);
    uint own = texelFetch(owners, clamp(cell, ivec2(0), ivec2(8191)), 0).r;

    uvec2 land = texelFetch(lands, clamp(cell / 2, ivec2(0), ivec2(4095)), 0).rg;
    int fieldKind = int(land.r >> 3 & 3u), divide = int(land.r >> 5 & 3u);        // src/map/things.cpp plants its hedges by the same square
    // The tint of the ground and the kinds of trees are read up to a mile to one side, in waves: where one ends no square of two kilometres shows.
    vec2 q2 = vec2(w - MAP_ORIGIN) * 0.0005;
    vec2 aside = vec2(sin(q2.y * 3.7 + 2.1 * sin(q2.x * 1.3)), sin(q2.x * 4.1 + 2.3 * sin(q2.y * 1.1))) * 0.55 + vec2(sin(q2.y * 11.0 + 1.7 * sin(q2.x * 5.3)), sin(q2.x * 12.7 + 1.9 * sin(q2.y * 4.9))) * 0.22;
    land = texelFetch(lands, clamp(ivec2(q2 + aside), ivec2(0), ivec2(4095)), 0).rg;
    int style = int(land.r & 7u);
    float needles = float(land.g) / 255.0;
    float high_ = (vPos.z + frame.camZ) / max(frame.exag, 0.01);    // metres above the sea

    // Colours of the ground.
    float n0 = noise(w, f, 5200, 4u, foot);
    float vary = 0.82 + 0.36 * mix(n0, mix(n1, mix(n2, n3, 0.3), 0.5), 0.6);
    float close = 1.0 - smoothstep(5.0, 20.0, foot), steep = length(g);
    Field field = Field(0u, 99.0, vec2(0), 0u);
    if (close > 0.0 && a.z + b.x > 0.01) field = fieldAt(w, f, fieldKind);
    // What has no share in a pixel is not worked out: most have one or two kinds of ground.
    vec3 rock = vec3(0), grass = vec3(0), wood = vec3(0), crop = vec3(0), town = vec3(0), bare = vec3(0), marsh = vec3(0);
    if (b.x + b.y > 0.0) rock = srgb(mix(vec3(0.44, 0.42, 0.39), vec3(0.56, 0.54, 0.50), n2)) * (0.8 + 0.4 * n3);
    float lawn = b.x > 0.0 ? min(1.0, turf / b.x) : 0.0;
    if (b.x > 0.0) {
        vec3 green = style == SOUTH ? mix(vec3(0.52, 0.48, 0.29), vec3(0.60, 0.53, 0.35), n1) : style == RUSSIAN ? mix(vec3(0.43, 0.44, 0.24), vec3(0.53, 0.50, 0.30), n1) : mix(vec3(0.38, 0.43, 0.21), vec3(0.47, 0.47, 0.26), n1);
        float dead = 1.0 - smoothstep(3.6, 5.0, frame.season) + smoothstep(10.5, 12.0, frame.season);         // winter grass
        green = mix(green, style == SOUTH ? vec3(0.42, 0.45, 0.24) : vec3(0.45, 0.42, 0.28), clamp(dead, 0.0, 1.0) * 0.75);
        if (style != SOUTH) green = mix(green, vec3(0.36, 0.47, 0.17), smoothstep(4.3, 5.2, frame.season) * (1.0 - smoothstep(6.0, 7.3, frame.season)) * 0.6);
        if (fieldKind == SMALL && close > 0.0) green *= mix(1.0, 0.88 + 0.26 * unit(field.id * 31u), close * (1.0 - lawn));         // each meadow grazed or mown in its own time
        if (foot < 20.0) green = mix(green, meadow(green, damp(w, f, foot), frame.season), 1.0 - smoothstep(6.0, 20.0, foot));
        green = mix(green, green * vec3(1.0, 1.05, 0.93), lawn * (1.0 - clamp(dead, 0.0, 1.0)));          // short grass is young grass
        float blades = 0.5, tuft = 0.0;
        if (foot < 0.5) {
            blades = noise(w, f, 1, 33u, foot) * 0.35 + grain(w, f, foot) * 0.65;
            tuft = smoothstep(0.05, 0.6, tussock(w, f) + 0.7 * (blades - 0.5)) * (1.0 - smoothstep(0.2, 0.5, foot)) * (1.0 - lawn);
            blades = mix(blades, 0.5, 0.45 * lawn);
        }
        grass = srgb(green) * vary * (0.70 + 0.60 * blades) * (1.0 - 0.22 * tuft);
        if (foot < 1.5) {                                           // a path trodden through it, and bare patches about the yards
            float way = mix(path(field), 99.0, lawn), bare_ = (1.0 - smoothstep(0.05, 0.50 + foot, way + 0.6 * (blades - 0.5))) * (0.45 + 0.55 * smoothstep(0.35, 0.6, n3));
            bare_ = max(bare_, smoothstep(0.02, 0.30, a.w) * smoothstep(0.50, 0.66, n3 * 0.6 + n2 * 0.4));
            grass = mix(grass, srgb(vec3(0.50, 0.43, 0.30)) * (0.85 + 0.3 * n3), bare_ * 0.75 * (1.0 - smoothstep(0.5, 1.5, foot)));
        }
        // Above the trees: thin turf, then rock and scree on what is steep.
        float alp = smoothstep(style == NORTH ? 700.0 : 1700.0, style == NORTH ? 1200.0 : 2500.0, high_ + 300.0 * (n1 - 0.5));
        grass = mix(grass, srgb(vec3(0.46, 0.44, 0.31)) * vary, alp * 0.7);
        grass = mix(grass, rock, smoothstep(0.65, 1.1, steep + 0.35 * (n2 - 0.5) + 0.25 * alp) * 0.9);
    }
    // Woods. From afar the crowns; close up the floor under them.
    if (a.y > 0.0) {
        float stand = noise(w, f, 700, 9u, foot);
        vec3 leafy = mix(vec3(0.22, 0.29, 0.13), vec3(0.28, 0.33, 0.15), n1), needle = mix(vec3(0.15, 0.22, 0.13), vec3(0.20, 0.27, 0.15), n1);
        leafy = mix(leafy, mix(vec3(0.42, 0.33, 0.12), vec3(0.36, 0.22, 0.11), n2), turned(frame.season) * 0.75);
        leafy = mix(vec3(0.24, 0.215, 0.185), leafy, leaves(frame.season));
        wood = srgb(mix(leafy, needle, smoothstep(0.95, 0.05, stand * 0.8 + 0.6 - needles)));
        float crowns = noise(w, f, 10, 6u, foot) * 0.5 + noise(w, f, 6, 8u, foot) * 0.5;
        wood *= 0.80 + 0.35 * n2;
        wood *= mix(1.0, 0.30 + 1.45 * smoothstep(0.28, 0.72, crowns), smoothstep(0.8, 1.5, foot));
        vec3 floor_ = srgb(mix(vec3(0.26, 0.24, 0.15), vec3(0.24, 0.28, 0.14), n2)) * (0.7 + 0.6 * n3);
        wood = mix(floor_, wood, smoothstep(0.6, 1.5, foot));
    }
    if (a.z > 0.0) {
        float gold = smoothstep(6.4, 7.4, frame.season) * (1.0 - smoothstep(10.0, 11.0, frame.season)), sprout = smoothstep(3.8, 5.0, frame.season) * (1.0 - gold);
        crop = srgb(mix(mix(vec3(0.44, 0.38, 0.27), vec3(0.42, 0.45, 0.22), max(sprout, 0.25)), style == SOUTH ? mix(vec3(0.58, 0.50, 0.33), vec3(0.62, 0.53, 0.36), n0) : mix(vec3(0.52, 0.49, 0.30), vec3(0.57, 0.50, 0.32), n0), gold)) * (0.9 + 0.2 * n1);
    }
    float furrow = 0.0;
    if (close > 0.0 && a.z + b.x > 0.01) {
        float baulk = (1.0 - smoothstep(0.6, 0.6 + max(foot, 0.5), field.edge)) * clamp(2.5 / max(foot, 0.01), 0.0, 1.0);
        vec3 strip = divide == 2 ? srgb(vec3(0.47, 0.45, 0.38)) : srgb(vec3(0.36, 0.39, 0.20));
        if (a.z > 0.01) crop = mix(crop, mix(tilled(field, w, f, foot, style, n3, frame.season, furrow) * (0.9 + 0.2 * mix(n2, n3, 0.5)), strip, baulk * 0.7), close);
        // Hedges and walls beyond the reach of the drawn ones.
        if (divide > 0) {
            float line_ = (1.0 - smoothstep(1.2, 1.8 + foot * 0.7, field.edge)) * smoothstep(0.6, 1.4, foot) * (1.0 - smoothstep(8.0, 20.0, foot)) * smoothstep(0.20, 0.30, noise(w, f, 170, 34u, foot));
            vec3 h = divide == 1 ? srgb(vec3(0.20, 0.27, 0.12)) : srgb(vec3(0.50, 0.48, 0.43));
            crop = mix(crop, h, line_ * 0.85); grass = mix(grass, h, line_ * 0.85 * (1.0 - lawn));
        }
    }
    if (a.w > 0.0) {
        float fine = foot < 0.5 ? grain(w, f, foot) - 0.5 : 0.0, yard = foot < 8.0 ? smoothstep(0.38, 0.56, n2 * 0.7 + n3 * 0.3 + 0.35 * fine) : 0.45;
        town = mix(srgb(vec3(0.50, 0.46, 0.39)) * (0.85 + 0.3 * n3 + 0.25 * fine), srgb(vec3(0.38, 0.41, 0.22)) * (0.9 + 0.2 * n3 + 0.45 * fine), yard);
        if (foot > 1.2 && city < a.w) town = mix(town, suburb(w, f, foot, n1, n2, n3, style, town), smoothstep(1.2, 2.6, foot));
        if (city > 0.0) {                                           // paving and yards; from afar roofs: shaders/city.glsl
            vec3 c = foot < 5.0 ? pavement(w, f, near.w, n2, n3, foot) : vec3(0);
            if (foot > 2.0) c = mix(c, roofs(w, f, foot, n1, n2, n0, style), smoothstep(2.0, 5.0, foot));
            town = mix(town, c, min(1.0, city / a.w));
        }
    }
    if (b.y > 0.0) {
        bare = high_ > 60.0 || steep > 0.12 ? rock : srgb(mix(vec3(0.66, 0.60, 0.48), vec3(0.72, 0.66, 0.53), n1)) * (0.9 + 0.2 * n3);     // rock, or sand by the sea
        if (style == SOUTH && high_ > 60.0) bare = mix(bare, srgb(vec3(0.60, 0.51, 0.38)) * vary, 0.6);
    }
    if (b.w > 0.0) {
        marsh = srgb(mix(vec3(0.33, 0.37, 0.21), vec3(0.45, 0.43, 0.27), n2 * 0.6 + n1 * 0.4)) * vary;
        float pool = smoothstep(0.66, 0.72, n2 * 0.55 + n1 * 0.45) * (1.0 - smoothstep(20.0, 60.0, foot));             // open water between the reeds
        a.x += b.w * pool; b.w *= 1.0 - pool;
        marsh = mix(marsh, srgb(vec3(0.52, 0.49, 0.30)), smoothstep(0.55, 0.66, n2 * 0.55 + n1 * 0.45) * 0.6);          // reeds round the pools
    }
    float broad = frame.globe.y > 0.0 ? smoothstep(500.0, 1500.0, foot) : 0.0, lod = 0.0;
    vec4 wide = vec4(0);
    if (b.y > 0.0 && frame.sheet.x < 30.0 && vFar.y < 0.7028) {     // the desert south of 36.5 N: no beach below sixty metres, sand and gravel all over, bare rock where it is steep
        float dry = smoothstep(0.35, 0.85, NEAR(farGround, vFar, log2(max(foot, 60.0) * 2.5e-8), frame.globe.z).b) * smoothstep(0.7028, 0.6920, vFar.y);
        vec3 sand = srgb(mix(vec3(0.655, 0.570, 0.430), vec3(0.735, 0.645, 0.490), n0 * 0.6 + n1 * 0.4)) * (0.90 + 0.2 * mix(n2, n3, 0.4));
        bare = mix(bare, mix(sand, rock * vec3(1.10, 1.0, 0.86), smoothstep(0.30, 0.75, steep + 0.25 * (n2 - 0.5))), dry);
    }
    if (broad > 0.0) {                                              // from high up the kinds of land run into one another as on the globe, by how dry it is, and not along the lines of the chart's regions
        lod = log2(foot * 2.5e-8 / sqrt(max(cos((vFar.y - 0.5) * 3.14159265), 0.05)));
        wide = NEAR(farGround, vFar, lod, frame.globe.z);
        if (b.y > 0.0) bare = mix(bare, srgb(mix(vec3(0.485, 0.465, 0.430), mix(vec3(0.660, 0.575, 0.440), vec3(0.725, 0.630, 0.470), n0), wide.b)) * (0.92 + 0.16 * n1), broad);
        if (b.x > 0.0) grass = mix(grass, grass * srgb(mix(vec3(0.425, 0.450, 0.235), vec3(0.560, 0.505, 0.320), wide.b)) / srgb(style == SOUTH ? vec3(0.560, 0.505, 0.320) : style == RUSSIAN ? vec3(0.480, 0.470, 0.270) : vec3(0.425, 0.450, 0.235)), broad);
        if (here < 1.0 && vFar.x > 0.65 && a.x < 0.5 && NEAR(farCoast, vFar, lod, frame.globe.z).r * 255.0 < 127.0) here = 0.0;         // the Aral Sea lies half beyond the rim, and the chart's half has dried up since
    }
    vec3 snow = vec3(0.86, 0.89, 0.93) * (0.93 + 0.1 * n1);
    vec3 ground = a.y * wood + a.z * crop + a.w * town + b.x * grass + b.y * bare + b.z * snow + b.w * marsh;
    float landShare = 1.0 - a.x;
    if (landShare > 0.001) ground /= landShare;
    if (foot < 6.0) {                                               // a beach where land meets the sea, mud and reeds by rivers
        if (high_ < 5.0 && landShare > 0.02) {
            float sea = 0.0;
            for (int i = 0; i < 4; ++i) {
                vec2 q = vP + vec2(i == 0 ? 1.0 : i == 1 ? -1.0 : 0.0, i == 2 ? 1.0 : i == 3 ? -1.0 : 0.0) * (22.0 + 18.0 * n2) / t.size;
                sea += (texelFetch(covers, ivec3(clamp(ivec2(q * 256.0 + 1.0), ivec2(0), ivec2(257)), t.layer), 0).r & 15u) == 0u ? 0.25 : 0.0;
            }
            if (near.y > 60.0 * t.size / 1024.0) ground = mix(ground, srgb(vec3(0.70, 0.63, 0.49)) * (0.9 + 0.2 * n3), min(1.0, sea * 1.6) * (steep < 0.5 ? 0.9 : 0.3) * (1.0 - a.w));
        }
        float bank = 1.0 - smoothstep(0.3, 3.0 + 3.0 * n2, near.y);
        ground = mix(ground, srgb(mix(vec3(0.34, 0.32, 0.20), vec3(0.29, 0.37, 0.15), smoothstep(0.3, 0.5, n2 * 0.5 + n3 * 0.5))) * (0.85 + 0.3 * n3), bank * 0.9 * (1.0 - min(1.0, city)) * (1.0 - smoothstep(1.5, 5.0, foot)));        // rank grass, and mud where cattle drink
    }

    // What was dug or blown out of it: earth from below, blacker where it burned.
    float bare_ = 0.0, deep_ = 0.0;
    vec2 crumbs = vec2(0);
    if (foot < 9.0) {
        for (int l = foot < 0.35 ? 0 : foot < 1.6 ? 1 : 2; l < 3; ++l) {
            vec2 q = abs(vPos.xy - frame.earth[l].xy);
            float in_ = frame.earth[l].z, share = 1.0 - smoothstep(0.88 * in_, in_, max(q.x, q.y));
            if (share <= 0.0) continue;
            vec2 uv = digAt(vPos.xy, l);
            vec2 soil = textureLod(sampler2DArray(soils, REPEAT), vec3(uv, l), 0.0).rg * share * (1.0 - smoothstep(4.0, 9.0, foot));
            if (soil.r + soil.g < 0.004) break;
            if (l < 2) {
                float e = 1.0 / float(textureSize(digs, 0).x);
                #define H(o) textureLod(sampler2DArray(digs, REPEAT), vec3(uv + (o) * e, l), 0.0).r
                vec4 h = vec4(H(vec2(1, 0)), H(vec2(-1, 0)), H(vec2(0, 1)), H(vec2(0, -1)));
                g += (h.xz - h.yw) * 15.99976 / (2.0 * e * frame.earth[l].w) * share;
                deep_ = (dot(h, vec4(0.25)) * 15.99976 - 8.0) * share;
            }
            bare_ = soil.r;
            vec3 below = style == RUSSIAN ? mix(vec3(0.23, 0.18, 0.14), vec3(0.31, 0.25, 0.19), n3) : style == SOUTH ? mix(vec3(0.50, 0.36, 0.24), vec3(0.58, 0.45, 0.32), n3) : mix(vec3(0.33, 0.26, 0.18), vec3(0.45, 0.36, 0.26), n3);
            float clods = 0.5;
            if (foot < 0.4) {                                       // four knots of the noise in one reading, and their slope with it
                vec2 at = vec2(w & 255) + f;
                vec4 k = textureGather(sampler2D(noises, REPEAT), at / 256.0 + vec2(0.37, 0.11), 0);
                float fine = 1.0 - smoothstep(0.1, 0.4, foot);
                clods = mix(0.5, dot(k, vec4(0.25)), fine);
                crumbs = vec2(k.x + k.w - k.y - k.z, k.z + k.w - k.x - k.y) * 1.1 * min(1.0, bare_ * 2.0) * fine;
            }
            below *= 0.80 + 0.4 * clods;
            ground = mix(ground, srgb(below), smoothstep(0.10, 0.60, bare_ + (0.8 * (clods - 0.5) + 0.3 * (n3 - 0.5)) * step(0.02, bare_)) * (1.0 - 0.6 * step(0.5, a.x)));
            ground *= 1.0 - 0.75 * soil.g;
            furrow *= 1.0 - bare_;
            break;
        }
    }

    // What the weather has done. Snow lies thinner on the plough's ridges, under trees and on steep slopes, and thicker up the hills.
    float drift1 = noise(w, f, 31000, 42u, foot);
    vec2 stray = vec2(noise(w, f, 90000, 41u, foot) + 0.5 * drift1, noise(w, f, 90000, 43u, foot) + 0.5 * noise(w, f, 31000, 44u, foot)) - 0.75;      // the squares it is known by should not show
    vec4 sky = texture(sampler2D(skies, SMOOTH), (vec2(w - MAP_ORIGIN) + f) / 8192000.0 + stray * 0.03);
    float hill = clamp((high_ - 400.0) / 900.0, 0.0, 2.5);
    // Patches of some kilometres are seen from a town's height; from a country's they would be squares of a few pixels, and thin snow is a paler land there that runs out over a hundred kilometres.
    float whole_ = smoothstep(180.0, 700.0, foot);
    float depth_ = sky.r * 60.0 * (1.0 + hill) - 6.0 * steep - (2.0 * (n2 - 0.4) + 1.5 * (n3 - 0.5)) * (1.0 - whole_) + 6.0 * (n0 - 0.5) * smoothstep(20.0, 200.0, foot) * (1.0 - whole_) + 5.0 * (drift1 - 0.5) * whole_ * smoothstep(0.0, 6.0, sky.r * 60.0);
    float white = smoothstep(0.0, mix(6.0, 17.0, whole_), depth_) * step(0.004, sky.r);
    white *= 1.0 - 0.55 * a.y * smoothstep(0.7, 2.0, foot);                          // from above, dark crowns show through
    white *= 1.0 - 0.9 * smoothstep(0.2, 0.7, bare_);
    float mud = sky.g;                                               // frost in the ground is reckoned with already; sky.b is the ice on lakes, which lies long into the thaw
    ground *= 1.0 - (0.30 * mud + 0.12 * min(1.0, sky.a * 4.0)) * (1.0 - a.y);
    float puddle = 0.0;
    if (mud > 0.15 && foot < 1.5) puddle = smoothstep(0.78 - 0.22 * mud, 0.84 - 0.22 * mud, n3 * 0.55 + n2 * 0.45) * (1.0 - smoothstep(0.02, 0.10, steep)) * (1.0 - foot / 1.5) * (a.z * smoothstep(0.0, 0.3, abs(furrow)) + 0.6 * a.w);
    if (mud > 0.3 && deep_ < 0.0) puddle = max(puddle, smoothstep(0.03, -0.03, deep_ + mix(1.6, 0.30, smoothstep(0.3, 0.8, mud))));         // water stands in the holes
    ground = mix(ground, vec3(0.80, 0.83, 0.88) * (0.94 + 0.10 * n1), white * 0.96);

    // Light. From high up relief is drawn stronger, lit from the north-west as maps are.
    float relief = mix(1.0, 9.0, smoothstep(3.0, 11.0, log(max(foot, 1.0)) * 1.4));
    vec3 nrm = normalize(vec3(-g * relief, 1.0));
    if (close > 0.0) nrm = normalize(nrm + vec3(0.12 * furrow * a.z, 0, 0));
    nrm = normalize(nrm + vec3(crumbs, 0));
    if (foot < 1.0) nrm = normalize(nrm + vec3(noise(w, f, 2, 35u, foot) - 0.5, noise(w, f, 2, 36u, foot) - 0.5, 0) * 0.16 * (1.0 - foot));
    float high = smoothstep(1.0, 5.5, log(max(foot, 0.1)));
    vec3 sun = normalize(mix(frame.sun, normalize(vec3(-0.55, 0.55, 0.62)), high));
    float lit = max(dot(nrm, sun), 0.0) / max(sun.z, 0.2);
    lit *= sunlight(vPos, vec3(0, 0, 1), frame.shadeTexel, frame.shade) * cloudShade(vPos);
    vec3 light = frame.sunlit * vec3(0.62, 0.64, 0.69) * lit + frame.skylit * (0.55 + 0.45 * nrm.z) / (1.0 + 0.7 * max(-deep_, 0.0));
    // Further off the mesh has no walls that could shade a trench: little light gets into it all the same.
    if (deep_ < -0.15) light *= 1.0 - 0.55 * smoothstep(0.15, 0.8, -deep_) * smoothstep(90.0, 190.0, d);
    vec3 col = ground * light;

    if (puddle > 0.0) { vec3 r = reflect(normalize(vPos), vec3(0, 0, 1)); col = mix(col, mix(srgb(vec3(0.27, 0.23, 0.18)) * light, skyColour(r), 0.45), puddle * (1.0 - white)); }

    // Water.
    if (a.x > 0.001) {
        vec3 view = normalize(vPos);
        vec3 wn = vec3(0, 0, 1);
        bool sea = abs(high_) < 0.3 && near.y > min(20.0, t.size * 7.9 / 256.0);         // distances to rivers end at 8 cells, 16 m close up
        float foam = 0.0;
        if (foot < 6.0) {
            float s = frame.time;
            ivec2 drift = ivec2(int(s * 1.0), int(s * 0.6));
            vec2 e = vec2(noise(w + drift, f + fract(vec2(s, s * 0.6)), 7, 20u, foot) - 0.5, noise(w - drift, f + 1.0 - fract(vec2(s, s * 0.6)), 9, 21u, foot) - 0.5);
            vec2 big = vec2(noise(w + drift * 2, f + fract(vec2(s, s * 0.6) * 2.0), 34, 22u, foot) - 0.5, noise(w - drift * 2, f + 1.0 - fract(vec2(s, s * 0.6) * 2.0), 27, 23u, foot) - 0.5);
            float k = 1.0 - foot / 6.0;
            wn = normalize(vec3((e * (sea ? 0.14 : 0.06) + big * (sea ? 0.16 : 0.03)) * k, 1.0));
            if (sea) {
                foam = whitecaps(foot) * k;
                foam = max(foam, (1.0 - smoothstep(0.75, 0.98, a.x)) * smoothstep(0.35, 0.6, n3 * 0.5 + 0.5 * fract(s * 0.12 + n1)) * 0.8 * k);         // surf
            }
        }
        vec3 r = reflect(view, wn);
        float fres = 0.02 + 0.98 * pow(max(1.0 - max(dot(-view, wn), 0.0), 0.0), 5.0);
        // Rivers carry silt; where one meets the sea it thins out over some hundred metres.
        float silt = max(smoothstep(0.1, 0.45, abs(high_)), 0.6 * (1.0 - smoothstep(-3.0, 1.0, near.y)));       // a river's line ends where the sea begins
        vec3 deep = mix(srgb(mix(vec3(0.17, 0.29, 0.36), vec3(0.20, 0.34, 0.40), n0)), srgb(mix(vec3(0.20, 0.27, 0.28), vec3(0.24, 0.30, 0.27), n1)), min(silt, 1.0));
        deep = mix(deep, srgb(mix(vec3(0.21, 0.33, 0.41), vec3(0.24, 0.37, 0.44), n0)), smoothstep(12.0, 60.0, foot));
        if (frame.globe.y > 0.0 && foot > 500.0) {                      // from high up its depths, as on the globe
            float lit_ = NEAR(farShade, vFar, lod, frame.globe.z).r * 255.0 / 128.0;
            deep = mix(deep, seaOf(wide.r, lit_) * (0.96 + 0.08 * n0), smoothstep(500.0, 1700.0, foot));
        }
        vec3 sky_ = skyColour(normalize(vec3(r.xy, abs(r.z) + 0.02)));
        vec3 water = mix(deep * (0.45 + 0.55 * light), min(sky_, vec3(1.6)), fres * (1.0 - high));
        if (foot < 5.0 && open_ < 1.0) {                            // by the banks, and all across a brook, one sees the bed
            float shoal = (1.0 - smoothstep(0.35, 0.95, open_ + 0.3 * (n2 - 0.5))) * (1.0 - foot / 5.0);
            vec3 bed = srgb(mix(vec3(0.36, 0.32, 0.23), vec3(0.50, 0.45, 0.33), smoothstep(0.35, 0.65, n3))) * (0.8 + 0.4 * (foot < 0.35 ? noise(w, f, 1, 52u, foot) : 0.5));
            water = mix(water, bed * light * (1.0 - 0.3 * silt), shoal * 0.62 * (1.0 - fres));
        }
        water = mix(water, vec3(0.80, 0.84, 0.86) * light, foam);
        float frozen = smoothstep(0.35, 0.8, sky.b) * float(!sea);          // rivers and lakes under ice, with snow on it
        water = mix(water, mix(srgb(vec3(0.58, 0.65, 0.68)), vec3(0.76, 0.79, 0.84), white * smoothstep(0.3, 0.6, n1)) * light, frozen * 0.92);
        col = mix(col, water, smoothstep(0.25, 0.75, a.x));
    }

    float px = max(foot, 0.02);
    // Politics: a wash of the owner's colour from high up, and the border itself.
    vec3 nation = srgb(countries.colour[own].rgb);
    bool owned = own != 0u && own != 255u;
    float far = smoothstep(180.0, 900.0, foot);
    float lum = dot(col, vec3(0.3, 0.6, 0.1));
    if (frame.tint > 2.5) {                                              // the ground as an army finds it, in the five words of Campaign::going(): F5
        float seen = smoothstep(25.0, 220.0, foot) * smoothstep(0.7, 0.2, a.x), snow_ = sky.r * 60.0, ice_ = sky.b * 40.0;
        vec3 kind = srgb(vec3(0.60, 0.66, 0.40));
        kind = mix(kind, srgb(vec3(0.84, 0.67, 0.36)), smoothstep(0.12, 0.18, mud));
        kind = mix(kind, srgb(vec3(0.44, 0.27, 0.15)), smoothstep(0.36, 0.44, mud));
        kind = mix(kind, srgb(vec3(0.47, 0.62, 0.76)), smoothstep(7.0, 10.0, ice_) * (1.0 - smoothstep(0.36, 0.44, mud)));
        kind = mix(kind, srgb(vec3(0.93, 0.95, 0.98)), smoothstep(17.0, 23.0, snow_ * (1.0 + hill)));
        float lines_ = smoothstep(0.45, 0.62, abs(fract((gl_FragCoord.x + gl_FragCoord.y) / 9.0) - 0.5) * 2.0);          // mud is hatched as well: not everybody tells brown from green
        kind *= 1.0 - 0.38 * lines_ * smoothstep(0.36, 0.44, mud) * (1.0 - smoothstep(17.0, 23.0, snow_));
        col = mix(col, kind * (0.70 + 0.42 * min(lum, 0.7)), 0.88 * seen);
        owned = false;
        float band = (1.0 - smoothstep(1.0, 5.0, near.x / px)) * smoothstep(3.0, 30.0, foot);
        if (own != 0u && own != 255u) col = mix(col, vec3(0.12, 0.10, 0.09), band * 0.45);
    }
    if (owned) {
        vec3 wash = nation * (frame.tint > 1.0 ? 0.62 + 0.5 * min(lum, 0.6) : 0.35 + 2.3 * lum);       // over 1: a picture of who stands how to whom, and snow is no part of it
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
            // From higher up they are lines on a map: thin, pale and see-through, so that land, towns and troops come first.
            const float CALM[6] = float[6](0.86, 0.76, 0.50, 0.38, 0.32, 0.30);
            float chart_ = smoothstep(1.5, 9.0, foot);
            float grow = max(0.0, LEAST[kind] * (1.0 - 0.15 * chart_) * px - wide), e = near.w - grow;
            float on = 1.0 - smoothstep(-0.5, 0.5, e / px);
            float seen = (1.0 - smoothstep(GONE[kind] * 0.4, GONE[kind], foot)) * mix(1.0, CALM[kind], chart_);
            const vec3 SURFACE[5] = vec3[5](vec3(0.66, 0.64, 0.59), vec3(0.36, 0.36, 0.36), vec3(0.47, 0.44, 0.41), vec3(0.62, 0.57, 0.47), vec3(0.58, 0.49, 0.35));
            vec3 c = srgb(SURFACE[surface]) * (0.85 + 0.3 * n3);
            if (surface == DIRT || surface == MACADAM) c *= 1.0 - 0.38 * mud * (surface == DIRT ? 1.0 : 0.5);
            float out_ = near.w + wide;                             // metres from the middle
            if (foot < 0.6) {
                float fine = 1.0 - smoothstep(0.2, 0.6, foot);
                if (surface == DIRT || surface == MACADAM) {        // wheel tracks, and grass between them
                    float rut = exp(-square((out_ - 0.75) / 0.28));
                    c *= 1.0 - (0.28 + 0.3 * mud) * rut * fine;
                    if (surface == DIRT && mud > 0.2) c = mix(c, skyColour(reflect(normalize(vPos), vec3(0, 0, 1))) * 0.5, rut * fine * smoothstep(0.62 - 0.3 * mud, 0.70 - 0.3 * mud, n3) * 0.7);        // water stands in the ruts
                    if (kind == TRACK) c = mix(c, ground, fine * (1.0 - smoothstep(0.2, 0.45, out_)) * 0.75);
                }
                if (surface == SETTS) c *= 1.0 + 0.45 * fine * (grain(w, f, foot) - 0.5);
                if (kind == HIGHWAY) c = mix(c, ground, fine * (1.0 - smoothstep(1.9, 2.3, out_)));      // the green strip
            }
            c = mix(c, vec3(0.74, 0.76, 0.80), white * (0.75 - 0.35 * exp(-square((out_ - 0.75) / 0.35))));      // trodden snow, with tracks
            vec3 chart = srgb(kind <= MAIN ? vec3(0.84, 0.77, 0.58) : kind == SECONDARY ? vec3(0.76, 0.70, 0.54) : vec3(0.66, 0.61, 0.47));
            c = mix(c * light, chart * (0.10 + 0.90 * light), chart_);
            // A worn verge, and from higher up a dark edge that lifts the road off light fields.
            float dry = 1.0 - smoothstep(0.3, 0.7, a.x) * (1.0 - smoothstep(4.0, 9.0, foot));       // over water a bridge carries it, and is drawn as one
            float verge = dry - dry * smoothstep(0.0, kind == TRACK ? 0.7 : 1.6, near.w + 0.8 * (n3 - 0.5));
            if (foot < 2.0) col = mix(col, srgb(vec3(0.50, 0.46, 0.31)) * light, verge * 0.6 * (1.0 - min(1.0, city)) * (1.0 - smoothstep(0.8, 2.0, foot)));
            float casing = dry * (1.0 - smoothstep(0.4, 1.5, e / px)) * smoothstep(2.0, 6.0, foot) * (kind <= SECONDARY ? 0.30 : 0.10);
            col = mix(col, srgb(vec3(0.20, 0.17, 0.13)), casing * seen);
            on *= dry * (1.0 - smoothstep(0.15, 0.6, bare_));
            col = mix(col, c, on * seen * (kind == TRACK ? 0.85 : 0.96));
        }
        float river = 1.0 - smoothstep(0.55, 1.5, near.y / px);
        col = mix(col, srgb(vec3(0.24, 0.38, 0.49)), river * 0.85 * smoothstep(40.0, 60.0, foot));
        float half_ = max(2.6, px * 0.55);
        float rail = (1.0 - smoothstep(half_, half_ + px * 0.9, near.z)) * (1.0 - smoothstep(0.3, 0.7, a.x) * (1.0 - smoothstep(4.0, 9.0, foot)));
        float chartRail = smoothstep(0.5, 2.5, foot);               // close up the ballast, from higher up a dark line; sleepers and rails: src/render/bridges.cpp
        vec3 railCol = mix(srgb(vec3(0.38, 0.35, 0.32)) * light, srgb(vec3(0.17, 0.15, 0.14)), chartRail);
        col = mix(col, railCol, rail * mix(0.95, 0.45, smoothstep(60.0, 260.0, foot)) * (1.0 - smoothstep(420.0, 900.0, foot)));
    }

    float line = 1.0 - smoothstep(0.8, 1.7, near.x / px);
    col = mix(col, srgb(vec3(0.33, 0.07, 0.06)), line * 0.9 * smoothstep(0.3, 3.0, foot));

    if (frame.night.y > 0.0) col += lamps(w, f, foot, max(city, a.w) * (1.0 - smoothstep(0.25, 0.6, b.x + a.y)), owned ? countries.colour[own].a : 1.0) * (1.0 - 0.75 * a.y);

    if (own == 255u && frame.globe.y > 1.5) here = 0.0;
    // The end of the map without a globe: margin.glsl.
    float along = 0.0, in_ = 1e9;
    if (frame.margin > 0.5) in_ = inside(lonLat(vec2(w) + f), along);
    if (in_ < 420000.0) {
        float pale = square(1.0 - smoothstep(0.0, 420000.0, in_)) * smoothstep(60.0, 700.0, foot);
        col = mix(col, mix(srgb(vec3(0.70, 0.67, 0.56)), srgb(vec3(0.60, 0.66, 0.63)), a.x) * paperLight(), pale * mix(0.35, 0.72, a.x));
    }
    if (in_ < px) {
        vec3 margin = framed(-in_ / px, along, px, n0);
        float k = clamp((px - in_) / (1.2 * px), 0.0, 1.0);
        col = k < 1.0 ? mix(col, margin, k) : margin;               // chosen, not mixed: what lies out there may be no number
    }
    outColour = vec4(haze(col, vPos) * here, here);
}
