// The land as one sees it, from a blade of grass to the whole chart: terrain.frag. With CLOSE only what can be seen where a pixel is less than three metres wide, terrain_close.frag:
// a third shorter, and what the graphics card saves by that pays for the fields. Whatever is left out there must be nothing at all below three metres.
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
layout(location = 5) in vec4 vWide;                                 // wideAt() in ground.glsl: good enough near by
layout(location = 6) in vec4 vSky;
layout(location = 0) out vec4 outColour;

// One shader for all distances kept 188 numbers a pixel at hand, and a small card then works on half as many pixels at once as with 128, a quarter as many as with 64. So it comes
// in several cuts, chosen tile by tile (Terrain::visit), and each leaves out only what cannot show: LEAST_FOOT is the narrowest pixel it is ever asked for, metres.
// WITHIN and BEYOND take plain numbers, so that the compiler sees what falls away.
#ifndef LEAST_FOOT
#define LEAST_FOOT 0.0
#endif
#define WITHIN(metres) ((metres) > LEAST_FOOT && foot < (metres))
#ifdef CLOSE
#define BEYOND(metres) false                                        // metres to a pixel, three at least
#else
#define BEYOND(metres) ((metres) < LEAST_FOOT || foot > (metres))
#endif
// And by what lies in a tile: a town without a field or a meadow in it, or land without a town.
#ifdef TOWN
#define ONLY a.z = 0.0, b.x = 0.0, turf = 0.0;
#elif defined(COUNTRY)
#define ONLY a.w = 0.0, city = 0.0, stone = 0.0;
#else
#define ONLY
#endif
#ifdef RICE                                                         // the farming of Asia's chart
#define IS(layout_, which) ((layout_) == (which))
#else
#define IS(layout_, which) false
#endif

// Shares of water, wood, crop, town / grass, bare, snow, marsh for each cover class.
const vec4 SHARE_A[16] = vec4[16](vec4(1,0,0,0), vec4(0,1,0,0), vec4(0,.35,0,0), vec4(0), vec4(0,0,1,0), vec4(0,0,0,1),
    vec4(0), vec4(0), vec4(0), vec4(0), vec4(0,0,0,1), vec4(0), vec4(0,0,0,1), vec4(0), vec4(0), vec4(0));      // 10, City, and 12, Setts, count as town; `city` has the share of both, `stone` that of setts
const vec4 SHARE_B[16] = vec4[16](vec4(0), vec4(0), vec4(.65,0,0,0), vec4(1,0,0,0), vec4(0), vec4(0),
    vec4(0,1,0,0), vec4(0,0,1,0), vec4(0,0,0,1), vec4(0,.5,0,.5), vec4(0), vec4(1,0,0,0), vec4(0), vec4(0), vec4(0), vec4(0));

float city = 0.0;              // how much of the ground is a city's paved inside: class 10 of map::Cover
float stone = 0.0;             // laid with setts: squares, quays; class 12
float turf = 0.0;              // and how much is mown: class 11, counted as grass
void cover(uint layer, vec2 p, inout vec4 a, inout vec4 b, float w) {
    vec2 c = p * 256.0 + 0.5;
    ivec2 i = ivec2(floor(c));
    vec2 f = c - vec2(i);
    uvec2 four[4];
    for (int k = 0; k < 4; ++k) four[k] = texelFetch(covers, ivec3(clamp(i + ivec2(k & 1, k >> 1), ivec2(0), ivec2(257)), layer), 0).rg;
    if (four[0].y + four[1].y + four[2].y + four[3].y == 0u && four[0].x == four[1].x && four[0].x == four[2].x && four[0].x == four[3].x) {      // most pixels lie in one kind of land: one look into the tables
        uint c0 = four[0].x & 15u;
        a += w * SHARE_A[c0], b += w * SHARE_B[c0];
        if (c0 == 10u || c0 == 12u) city += w;
        if (c0 == 12u) stone += w;
        if (c0 == 11u) turf += w;
        return;
    }
    for (int k = 0; k < 4; ++k) {
        ivec2 o = ivec2(k & 1, k >> 1);
        uvec2 v = four[k];
        float s = w * (o.x == 1 ? f.x : 1.0 - f.x) * (o.y == 1 ? f.y : 1.0 - f.y);
        float second = float(v.y) / 510.0;
        uint c0 = v.x & 15u, c1 = v.x >> 4;
        a += s * mix(SHARE_A[c0], SHARE_A[c1], second);
        b += s * mix(SHARE_B[c0], SHARE_B[c1], second);
        city += s * mix(float(c0 == 10u || c0 == 12u), float(c1 == 10u || c1 == 12u), second);
        stone += s * mix(float(c0 == 12u), float(c1 == 12u), second);
        turf += s * mix(float(c0 == 11u), float(c1 == 11u), second);
    }
}
// Smooth noise 0..1 with knots `cell` metres apart, anywhere on the map: whole metres plus a fraction.
// Fades to its mean by itself when a pixel (`foot` metres) covers several knots.
float wide2 = 0.0;                                                  // log2(foot), once for all
float noise(ivec2 w, vec2 f, int cell, uint s, float foot) {
    int period = cell * 256;
    ivec2 q = w + int(s) * ivec2(7919, 4241);
    float one = 1.0 / float(period);                                // whole periods go, about: the texture repeats, and whole numbers are slow to divide
    vec2 uv = (vec2(q - ivec2(floor(vec2(q) * one)) * period) + f) * one;
    return textureLod(sampler2D(noises, REPEAT), uv, max(wide2 + 2.0 - log2(float(cell)), 0.0)).r;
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

const int STRIPS = 0, OPEN = 1, SMALL = 2, HUGE = 3, PADDY = 4, NARROW = 5;
const int SOUTH = 3, NORTH = 4, ALPINE = 6, RUSSIAN = 7, LOESS = 8;     // LOESS: of the earth alone, in the fields of northern China

vec3 sheaves(vec3 col, Field field, float foot) {                    // sheaves standing in rows on the stubble: from 700 m of them only the dark spot, and their heads
    float gone = smoothstep(0.38, 0.47, foot);                                // that far off on 1080 lines, as in src/render/models.cpp
    if (gone == 0.0) return col;
    vec2 g = field.at / vec2(9.0, 13.0), c = (fract(g) - 0.5) * vec2(9.0, 13.0);
    float r = length(c), sheaf = 1.0 - smoothstep(0.75, 0.75 + max(foot, 0.1), r), dark = 1.0 - smoothstep(0.9, 1.1 + foot, length(c - vec2(0.9, 0.5)));
    float on = gone * step(0.25, unit(hash(ivec2(floor(g)), field.id))) * (1.0 - smoothstep(0.8, 2.0, foot));
    return mix(mix(col, col * 0.55, dark * on), vec3(0.80, 0.69, 0.42), sheaf * on);
}
// Noise with knots some four points of the picture apart, whatever the distance: the ground is as crisp from a kilometre as at one's feet, and nothing swims. Two grids that lie
// askew to one another, or one would see their squares.
float crisp(ivec2 w, vec2 f, float foot) {
    float l = clamp(wide2 + 5.807, 0.0, 14.0);                  // from a hand's breadth on
    int k = int(l);
    ivec2 q = ivec2(5 * w.x + 3 * w.y, 5 * w.y - 3 * w.x);
    vec2 p = vec2(5.0 * f.x + 3.0 * f.y, 5.0 * f.y - 3.0 * f.x);
    #define KNOTS(j) textureLod(sampler2D(noises, REPEAT), (vec2(w & ((16 << (j)) - 1)) + f) / float(16 << (j)) + 0.37 * float(j), 0.0).r
    #define ASKEW(j) textureLod(sampler2D(noises, REPEAT), (vec2(q & ((64 << (j)) - 1)) + p) / float(64 << (j)) + 0.23 * float(j), 0.0).r
    return 0.5 + 0.62 * (mix(KNOTS(k) + ASKEW(k), KNOTS(k + 1) + ASKEW(k + 1), l - float(k)) - 1.0);
}
// And drawn out along a field's rows: `cell` metres across and along.
float drawn(Field q, vec2 cell, float foot) { return textureLod(sampler2D(noises, REPEAT), q.at / (cell * 256.0) + vec2(q.id & 255u, q.id >> 8 & 255u) / 256.0, max(wide2 + 2.0 - log2(min(cell.x, cell.y)), 0.0)).r; }
float comb(float x, float every, float half_, float foot) {         // 1 on a line every so many metres, as much of it as a pixel shows
    float wide = max(half_, 0.6 * foot);
    return exp(-square((fract(x / every) - 0.5) * every / wide)) * half_ / wide;
}
vec3 earthOf(int style, float v) {                                  // dry on top
    if (IS(style, LOESS)) return mix(vec3(0.505, 0.435, 0.325), vec3(0.570, 0.500, 0.390), v);
    return style == RUSSIAN ? mix(vec3(0.285, 0.240, 0.200), vec3(0.355, 0.300, 0.245), v) : style == SOUTH ? mix(vec3(0.515, 0.400, 0.300), vec3(0.585, 0.475, 0.360), v) : mix(vec3(0.410, 0.355, 0.285), vec3(0.505, 0.450, 0.370), v);
}
// What the fields look like through the year; which is which: grownOn(). near_: the plants themselves stand there (cover.vert), and one sees the soil between them. slope: of the
// ground, metres a metre, across the rows.
vec3 tilled(Field q, Grown g, float foot, int style, float n2, float n3, float grit, float near_, out float slope) {
    float v = g.v, u = unit(q.id * 2203u);
    slope = 0.0;
    if (g.kind != F_CORN && g.kind != F_CLOVER && g.kind != F_FALLOW && min(q.to.z, q.to.w) < 5.0 + 2.0 * u) q.at = q.at.yx + 0.3;       // the headland, where the plough turns, is worked across
    float fine = 1.0 - smoothstep(0.10, 0.34, foot), streak = drawn(q, vec2(1.3, 48.0), foot), band = drawn(q, vec2(6.0, 210.0), foot), patch_ = 0.6 * n2 + 0.4 * n3;
    vec3 soil = earthOf(style, v), earth = soil * (0.80 + 0.28 * grit + 0.20 * (streak - 0.5)) * mix(1.0, 0.86, smoothstep(0.42, 0.66, patch_)), col;
    vec3 straw = mix(vec3(0.645, 0.576, 0.436), vec3(0.582, 0.527, 0.408), v);
    #define TURNED comb(q.at.x + 40.0 * u, 7.0 + 3.0 * floor(3.0 * u), 0.30, foot)                             // the open furrow between two lands
    vec3 young = mix(vec3(0.315, 0.385, 0.185), vec3(0.360, 0.420, 0.215), v);
    if (style == RUSSIAN) u = 0.0, band *= 0.9;                      // tractors: wide lands, and few furrows between them
    float lands = style == RUSSIAN ? 0.35 : 1.0;
    if (g.kind == F_EARTH) {
        float row = q.at.x * 6.2832 / 0.85 + 2.0 * (streak - 0.5), deep = (1.0 - smoothstep(0.08, 0.26, foot)) * (0.25 + 1.0 * grit) * (0.5 + streak);
        col = earth * (1.0 + 0.10 * sin(row) * deep) * (1.0 - 0.42 * lands * TURNED) * (0.94 + 0.16 * band), slope = 0.42 * cos(row) * deep;
    } else if (g.kind == F_YOUNG) {
        float row = 0.5 + 0.5 * sin(q.at.x * 6.2832 / 0.4);
        col = mix(earth, young * (0.85 + 0.3 * grit), (0.35 + 0.35 * smoothstep(3.6, 4.8, g.m)) * mix(1.0, 0.5 + row, 1.0 - smoothstep(0.05, 0.14, foot)) * (0.75 + 0.5 * streak));
    } else if (g.kind == F_CORN) {
        vec3 ripe = mix(vec3(0.665, 0.565, 0.365), vec3(0.600, 0.525, 0.365), v), green = mix(young * 1.04, vec3(0.41, 0.45, 0.25), v);
        float laid = smoothstep(0.62, 0.74, n2 * 0.7 + band * 0.3) * step(0.4, u);                          // beaten down by rain
        col = mix(green, ripe, smoothstep(6.4, 7.4, g.m)) * (0.70 + 0.40 * grit + 0.24 * (streak - 0.5)) * (1.0 - 0.16 * laid) * (0.95 + 0.12 * band);
        col *= mix(1.0, 0.62 + 0.2 * grit, near_), slope = 0.25 * (grit - 0.5) * fine;
    } else if (g.kind == F_STUBBLE) {
        float swath = sin(q.at.x * 6.2832 / 4.6 + 1.6 * (streak - 0.5)) * (1.0 - smoothstep(0.6, 1.6, foot));        // it was mown there and back
        float row = q.at.x * 6.2832 / 0.36, near2 = 1.0 - smoothstep(0.05, 0.13, foot);
        col = straw * (0.80 + 0.26 * grit + 0.22 * (streak - 0.5) + 0.05 * swath) * (0.95 + 0.12 * band);
        float weeds = smoothstep(0.40, 0.72, 0.45 * patch_ + 0.30 * streak + 0.25 * band + 0.25 * (grit - 0.5)) * (0.12 + 0.62 * u * u);         // clover sown under the corn, and weeds
        col = mix(col, vec3(0.415, 0.430, 0.255) * (0.8 + 0.4 * grit), weeds);
        col = mix(col, soil * 0.86, 0.22 * near2 * (0.5 - 0.5 * sin(row))), slope = 0.16 * cos(row) * near2 + 0.10 * (grit - 0.5) * fine;
    } else if (g.kind == F_FLOOD) {
        col = mix(vec3(0.330, 0.300, 0.230), vec3(0.400, 0.365, 0.285), 0.6 * v + 0.4 * patch_) * (0.93 + 0.12 * band);
    } else if (g.kind == F_RICE) {                                  // planted in bunches a span apart; then a pelt that the wind combs; yellow from the edges on
        float closed = smoothstep(0.0, 1.0, g.cut), gold = smoothstep(1.35, 2.0, g.cut + 0.5 * (patch_ - 0.5) + 0.3 * (v - 0.5));
        float row = 0.5 + 0.5 * sin(q.at.x * 6.2832 / 0.30), tufts = mix(1.0, smoothstep(0.35, 0.8, row * (0.6 + 0.8 * grit)), (1.0 - closed) * (1.0 - smoothstep(0.05, 0.14, foot)));
        vec3 leaf = mix(mix(vec3(0.395, 0.475, 0.195), vec3(0.430, 0.500, 0.230), v), mix(vec3(0.255, 0.360, 0.140), vec3(0.310, 0.405, 0.165), v), smoothstep(0.4, 1.1, g.cut));
        leaf = mix(leaf, mix(vec3(0.595, 0.510, 0.300), vec3(0.545, 0.490, 0.305), v), gold) * (0.80 + 0.26 * grit + 0.18 * (streak - 0.5)) * (0.94 + 0.14 * band);
        col = mix(vec3(0.330, 0.310, 0.235), leaf, mix(0.30, 1.0, closed) * tufts), slope = 0.16 * (grit - 0.5) * fine * closed;
    } else if (g.kind == F_PADDY) {
        float row = q.at.x * 6.2832 / 0.30, near2 = 1.0 - smoothstep(0.05, 0.12, foot);
        col = mix(vec3(0.480, 0.425, 0.300), vec3(0.545, 0.480, 0.345), v) * (0.82 + 0.26 * grit + 0.14 * (streak - 0.5)) * (0.94 + 0.12 * band);
        col = mix(col, vec3(0.400, 0.410, 0.240), 0.45 * smoothstep(0.50, 0.75, 0.6 * patch_ + 0.4 * grit)), slope = 0.12 * cos(row) * near2;
    } else if (g.kind == F_SKIMMED) {
        col = mix(earth * 0.93, straw * 0.88, clamp(0.10 + 0.75 * smoothstep(0.35, 0.75, 0.5 * streak + 0.5 * grit), 0.0, 1.0) * 0.62) * (1.0 - 0.30 * lands * TURNED);
        slope = 0.30 * cos(q.at.x * 6.2832 / 0.6 + 2.0 * streak) * fine;
    } else if (g.kind == F_POTATOES || g.kind == F_BEET) {              // in rows, earthed up
        bool beet = g.kind == F_BEET;
        float every = beet ? 0.50 : 0.70, row = sin(q.at.x * 6.2832 / every), rows = 1.0 - smoothstep(0.14 * every / 0.7, 0.34 * every / 0.7, foot), gaps = drawn(q, vec2(0.45, 0.45), foot);
        vec3 leaf = beet ? mix(vec3(0.290, 0.335, 0.205), vec3(0.335, 0.375, 0.230), v) : mix(vec3(0.325, 0.350, 0.220), vec3(0.375, 0.390, 0.245), v);
        if (!beet) leaf = mix(leaf, vec3(0.480, 0.425, 0.270), smoothstep(8.3, 9.7, g.m) * (0.25 + 0.75 * smoothstep(0.35, 0.65, patch_ * 0.6 + band * 0.4)));       // the haulm dies from the lighter places on
        float closed = mix(beet ? 0.86 : 0.74, smoothstep(-0.55, 0.15, row + 1.1 * (gaps - 0.5)), rows) * min(1.0, g.high * 2.6);
        closed *= mix(1.0, 0.12, near_);
        col = mix(earth * mix(0.70, 0.74, near_), leaf * (0.62 + 0.62 * grit + 0.16 * (streak - 0.5)), closed), slope = (0.34 * cos(q.at.x * 6.2832 / every) * rows + 0.3 * (grit - 0.5) * fine) * (beet ? 0.6 : 1.0);
        if (style == SOUTH) col = mix(col, vec3(0.50, 0.46, 0.31), 0.45);
    } else {                                                        // clover; or fallow with its weeds
        float dead = 1.0 - smoothstep(3.5, 5.0, g.m) + smoothstep(10.8, 12.0, g.m);
        vec3 green = g.kind == F_CLOVER ? mix(vec3(0.340, 0.385, 0.235), vec3(0.395, 0.425, 0.265), v) : mix(vec3(0.440, 0.435, 0.290), vec3(0.500, 0.475, 0.335), v);
        col = mix(green, vec3(0.45, 0.42, 0.30), dead) * (0.68 + 0.50 * grit + 0.22 * (patch_ - 0.5) + 0.12 * (streak - 0.5)) * (0.95 + 0.12 * band);
        if (g.kind == F_FALLOW) col = mix(col, vec3(0.395, 0.330, 0.235) * (0.7 + 0.5 * grit), 0.55 * smoothstep(0.56, 0.72, 0.5 * n3 + 0.3 * grit + 0.2 * n2));      // docks and bare spots
        else col = mix(col, col * 0.62 + vec3(0.13, 0.11, 0.09), 0.5 * smoothstep(0.55, 0.75, band * 0.6 + n3 * 0.4));                            // mown by the armful, for the cow
        slope = 0.22 * (grit - 0.5) * fine;
    }
    if ((g.kind == F_STUBBLE) && g.m < g.cut + 0.5 + 0.9 * unit(q.id * 53u) && WITHIN(2.0)) col = sheaves(col, q, foot);
    col = mix(col, vec3(0.480, 0.450, 0.335), 0.17 * smoothstep(0.35, 1.3, foot));                 // from higher up one light lies over them all
    return srgb(max(col, vec3(0.02)));
}
const float BAULK = 0.55;                                           // metres of rank grass between two fields, on either side
vec3 baulked(float grit, float n2, float n3, float v) {             // the colour of it
    float dry = smoothstep(7.0, 8.6, frame.season) * (1.0 - smoothstep(4.0, 5.0, frame.season) * (1.0 - smoothstep(6.8, 8.0, frame.season)));
    return srgb(mix(mix(vec3(0.335, 0.375, 0.200), vec3(0.420, 0.420, 0.255), n2), vec3(0.535, 0.490, 0.335), clamp(dry * (0.25 + 0.7 * smoothstep(0.35, 0.75, 0.5 * grit + 0.5 * n3)), 0.0, 1.0)) * (0.62 + 0.62 * grit));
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

float astray(float foot) { return 1.0 - smoothstep(1.2, 2.0, foot); }

// Lamps in the windows and streets of a town at night: points of warm light where the houses stand, along the streets, fewer and larger ones from higher up, that thin out where the houses do.
// lit: the share that is not covered; there: this place on its tile, for the distance of each lamp to the nearest street.
vec3 lampsAt(ivec2 w, vec2 f, float foot, int side, float settled, float lit, uint layer, vec2 there, float size) {
    ivec2 c = ivec2(floorDiv(w.x, side), floorDiv(w.y, side));
    vec2 at = vec2(w - c * side) + f;
    uint h = hash(c, 91u);
    float r = unit(h), many = side > 40 ? 0.80 : 0.55;
    if (r > many * lit * min(1.0, settled * 1.6)) return vec3(0);
    vec2 q = (vec2(0.1) + 0.8 * vec2(unit(h * 69069u), unit(h * 31u + 7u))) * float(side);
    float wide = max(2.6, foot * 0.66), k = unit(h * 1013u + 3u), glow = exp(-dot(at - q, at - q) / (wide * wide));
    if (glow < 0.004) return vec3(0);
    float from = edges(layer, there + (q - at) / size, size).w, far = size * 7.4 / 256.0;            // no nearer than that to any street: there may be none on the map
    if (from < far) glow *= 1.0 - smoothstep(13.0, 20.0 + 1.5 * foot, from);
    return mix(vec3(1.0, 0.36, 0.08), vec3(1.0, 0.56, 0.22), k) * (0.30 + 1.7 * k * k * k) * glow;
}
vec3 lamps(ivec2 w, vec2 f, float foot, float settled, float lit, float lane, uint layer, vec2 there, float size) {
    if (settled < 0.02 || foot > 260.0) return vec3(0);
    float level = max(0.0, log2(foot * 5.0 / 19.0));
    int side = 19 << int(level);
    vec3 c = mix(lampsAt(w, f, foot, side, settled, lit, layer, there, size), lampsAt(w, f, foot, side * 2, settled, lit, layer, there, size), smoothstep(0.55, 1.0, fract(level)));
    c += vec3(1.0, 0.43, 0.12) * 0.46 * lane * lit * min(1.0, settled * 1.5) * smoothstep(0.8, 3.0, foot);            // the great streets are rows of lanterns
    c += vec3(1.0, 0.44, 0.14) * 0.028 * lit * settled * smoothstep(3.0, 40.0, foot);         // what the streets throw up into the haze
    return c * frame.night.y * (1.0 - smoothstep(120.0, 260.0, foot));
}

void main() {
    Tile t = tiles.t[vTile];
#ifdef CLOSE
    float here = 1.0;
#else
    float here = frame.globe.y > 1.5 ? frame.globe.x * chartShare(vFar, vec2(t.world - EAST) + vP * t.size) : 1.0;         // the chart ends in the globe
    if (here <= 0.0) { outColour = vec4(0.0); return; }
#endif
    float d = length(vPos);
    float foot = d * frame.pixel;                                   // metres across a pixel, seen square on
    wide2 = log2(max(foot, 1e-3));
    float m = clamp(vMorph, 0.0, 1.0);
    vec2 local = vP * t.size;
    ivec2 w = t.world + ivec2(floor(local));
    vec2 f = fract(local);
    bool by_ = !BEYOND(3.0) || t.size < 2100.0;                       // what changes slowly comes from the corners of the mesh, 32 m apart at most
    float n1 = by_ ? vWide.y : noise(w, f, 211, 1u, foot), n2 = noise(w, f, 37, 2u, foot), n3 = noise(w, f, 5, 3u, foot);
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
    vec2 east_ = dFdx(local), up_ = dFdy(local);                     // the way to the nearest street, from how the distance to it changes from pixel to pixel
    float de = dFdx(near.w), du = dFdy(near.w), det = east_.x * up_.y - east_.y * up_.x;
    vec2 street = -vec2(de * up_.y - du * east_.y, du * east_.x - de * up_.x) * sign(det);
    street = dot(street, street) > 1e-12 ? normalize(street) : vec2(1.0, 0.0);
    float total = dot(a, vec4(1)) + dot(b, vec4(1));
    a /= total; b /= total;
    ONLY
    // Whose land. One value per kilometre; the drawn border hides the steps.
    ivec2 cell = ivec2(vec2(w - MAP_ORIGIN) * 0.001);
    uint own = texelFetch(owners, clamp(cell, ivec2(0), ivec2(8191)), 0).r;

    uvec2 land = texelFetch(lands, clamp(cell / 2, ivec2(0), ivec2(4095)), 0).rg;
    int fieldKind = int(land.r >> 3 & 3u), divide = int(land.r >> 5 & 3u);        // src/map/things.cpp plants its hedges by the same square
#ifdef RICE
    int water_ = -1;                                                // Asia's farming, 128 set: map::Look. When the rice stands in water; -1: Europe's
    float most_ = 0.0;
#else
    const int water_ = -1;
    const float most_ = 0.0;
#endif
    // The tint of the ground and the kinds of trees are read up to a mile to one side, in waves: where one ends no square of two kilometres shows.
    vec2 q2 = vec2(w - MAP_ORIGIN) * 0.0005;
    vec2 aside = vec2(sin(q2.y * 3.7 + 2.1 * sin(q2.x * 1.3)), sin(q2.x * 4.1 + 2.3 * sin(q2.y * 1.1))) * 0.55 + vec2(sin(q2.y * 11.0 + 1.7 * sin(q2.x * 5.3)), sin(q2.x * 12.7 + 1.9 * sin(q2.y * 4.9))) * 0.22;
    land = texelFetch(lands, clamp(ivec2(q2 + aside), ivec2(0), ivec2(4095)), 0).rg;
    int style = int(land.r & 7u), earth_ = style;
#ifdef RICE
    if (land.r > 127u) {                                            // no hedges there that would have to stand by the square: the farming changes along the same waves
        int kind_ = int(land.r >> 3 & 3u);
        water_ = int(land.r >> 5 & 3u), divide = 0, most_ = (land.r & 4u) != 0u ? 0.52 : 0.86, fieldKind = kind_ == 0 ? NARROW : kind_ == 1 ? PADDY : SMALL;
    }
    if (land.r > 127u) style = (land.r & 3u) == 1u ? SOUTH : (land.r & 3u) == 2u ? RUSSIAN : 0, earth_ = fieldKind == NARROW && style != RUSSIAN ? LOESS : style;
#endif
    float needles = float(land.g) / 255.0;
    float grit = BEYOND(60.0) ? 0.5 : crisp(w, f, foot);
    Field field;
    bool known = WITHIN(2.0);
    if (known && a.x < 0.99) field = fieldAt(w, f, fieldKind);
    if (known) {                                                    // no edge of a wood or a field runs along the squares of the land cover: look a few metres aside. Water stays where it is. As in cover.vert
        vec4 c = vec4(0), d_ = vec4(0);
        float paved = city, mown = turf, laid = stone;
        city = turf = stone = 0.0;
        cover(t.layer, vP + (vec2(n3, noise(w, f, 5, 53u, foot)) - 0.5) * 15.0 * astray(foot) / t.size, c, d_, 1.0);
        float both = c.z + d_.x;
        if (both > 0.01) {                                // but a strip is a meadow or a field as its middle line is, all across: the borders between them are the borders of strips
            uint q = texelFetch(covers, ivec3(clamp(ivec2((vP + (field.lie * clamp(0.5 * (field.to.y - field.to.x), -40.0, 40.0) + 4.0 * (vec2(n3, grit) - 0.5)) / t.size) * 256.0 + 1.0), ivec2(0), ivec2(257)), t.layer), 0).r & 15u;
            float k = mix(c.z / both, q == 4u ? 1.0 : q == 3u || q == 11u ? 0.0 : c.z / both, astray(foot));
            c.z = both * k, d_.x = both - c.z;
        }
        if (c.x < 0.01) { float dry = 1.0 - a.x; a = vec4(a.x, c.yzw * dry), b = d_ * dry, city *= dry, turf *= dry, stone *= dry; } else city = paved, turf = mown, stone = laid;
        ONLY
    }
    float open_ = a.x;                                               // water by the cover alone: fades within a cell of the bank
    if (!BEYOND(60.0)) {                                            // rivers and brooks, with an even edge
        float wet = 1.0 - smoothstep(-0.5, 0.5, near.y / max(foot, 0.3) - 0.3);
        a *= 1.0 - wet; b *= 1.0 - wet; a.x += wet;
    }

    float high_ = (vPos.z + frame.camZ) / max(frame.exag, 0.01);    // metres above the sea

    // Colours of the ground.
    float n0 = by_ ? vWide.x : noise(w, f, 5200, 4u, foot);
    float vary = 0.82 + 0.36 * mix(n0, mix(n1, mix(n2, n3, 0.3), 0.5), 0.6);
    float close = LEAST_FOOT >= 20.0 ? 0.0 : BEYOND(5.0) ? 1.0 - smoothstep(5.0, 20.0, foot) : 1.0, steep = length(g);
    float reached = 1.0, furrow = 0.0;          // reached: of the sun that no corn takes
    float lawn = b.x > 0.0 ? min(1.0, turf / b.x) : 0.0, broad = 0.0, lod = 0.0;
    vec4 wide = vec4(0);
#ifndef CLOSE
    if (frame.globe.y > 0.0 && foot > 500.0) {                      // from high up the kinds of land run into one another as on the globe, by how dry it is, and not along the lines of the chart's regions
        broad = smoothstep(500.0, 1500.0, foot);
        lod = log2(foot * 2.5e-8 / sqrt(max(cos((vFar.y - 0.5) * 3.14159265), 0.05)));
        wide = NEAR(farGround, vFar, lod, frame.globe.z);
        if (here < 1.0 && vFar.x > 0.65 && a.x < 0.5 && NEAR(farCoast, vFar, lod, frame.globe.z).r * 255.0 < 127.0) here = 0.0;         // the Aral Sea lies half beyond the rim, and the chart's half has dried up since
    }
#endif
    float lat_ = vFar.y * 180.0 - 90.0, tropic_ = IS(frame.sheet.z > 0.5, true) && frame.globe.y > 0.0 ? 1.0 - smoothstep(24.0, 31.0, lat_) : 0.0;      // green all the year; there the grass is dead in the dry months
    // Each kind that has a share in the pixel is worked out and added; most pixels have one or two.
    vec3 ground = vec3(0), rock = vec3(0), h_ = vec3(0);
    vec2 lie_ = vec2(0);
    float stick = 0.0, lot_ = 0.5;                                  // how much stands out of the snow here; the field's lot
    float wet_ = 0.0, level_ = 0.0;                                 // rice under water; a terrace, level whatever the slope
    float each = 0.5, way_ = 99.0, line_ = 0.0;                     // of the meadow here: its lot, metres to its path; a hedge or wall by the field: how much of one, and its colour h_
    if (close > 0.0 && a.z + b.x > 0.01) {
        Grown grown = Grown(F_EARTH, 0.0, frame.season, 0.0, 0.5, 0.0);
        float side_ = -1.0;                                         // one looks at the flank of a field, so high up in it, 0 to 1
        if (!known) field = fieldAt(w, f, fieldKind);
        bool steps = false;                                         // terraces
        if (a.z > 0.01) {
            if (IS(fieldKind, PADDY) && steep > 0.035 && unit(field.id_ * 88339u) < most_) steps = true, terrace(field, high_, g, 0.35 * (n3 - 0.5) + 0.8 * (n2 - 0.5));
            grown = grownAt(field, frame.season, style, fieldKind, water_, most_);
        }
        // What stands on a field has its height in the picture: from here to where the eye's way down, and the sun's, met it. Close by the plants themselves do that (cover.vert).
        float tall = smoothstep(42.0, 100.0, d) * (1.0 - smoothstep(0.9, 1.5, foot));
        if (a.z > 0.5 && WITHIN(2.2) && !IS(fieldKind, PADDY)) {
            float far_ = max(length(vPos.xy), 0.1), at_ = 0.0;
            vec2 go = -vPos.xy / far_;
            float fall = max(-vPos.z / far_ - dot(g, go), 0.10);
            bool baulk_ = field.edge < BAULK;
            if (tall > 0.0 && field.edge * fall < 1.2) {
                float out_ = wayOut(field, go);
                Field there = field; Grown n = grown; bool hid = false;
                float gone = 0.0;                                   // metres towards the eye at which `there` lies
                if (baulk_ && out_ > 1.6 * BAULK) hid = grown.high * tall > 0.6 * BAULK * fall;            // behind its own corn
                else if ((out_ + BAULK) * fall < 1.15 * tall) gone = out_ + 1.2, there = beyond(field, go * gone, fieldKind), n = grownAt(there, frame.season, style, fieldKind, water_, most_), hid = n.high * tall > (out_ + BAULK) * fall;
                if (hid) field = slid(there, go * (n.high * tall / fall - gone)), grown = n, at_ = n.high, baulk_ = false, field.edge = max(field.edge, BAULK + 0.05);
                else if (!baulk_ && grown.high > 0.15) {
                    float hit = (out_ - BAULK) * fall;
                    if (hit < grown.high * tall) side_ = max(hit, 0.0) / (grown.high * tall), at_ = side_ * grown.high;
                    else field = slid(field, go * (grown.high * tall / fall)), at_ = grown.high, field.edge = max(field.edge, BAULK + 0.05);
                }
            } else if (!baulk_) {                                   // far from its edges only the rows move, by as much as there
                at_ = (tall > 0.0 ? 1.0 : 0.7) * grown.high;
                vec2 by = go * (grown.high * tall / fall);
                field.at += vec2(dot(field.lie, by), dot(vec2(-field.lie.y, field.lie.x), by));
            }
            float flat_ = max(length(frame.sun.xy), 1e-3);
            vec2 up = frame.sun.xy / flat_;
            float climbs = max(frame.sun.z / flat_ - dot(g, up), 0.06);
            if (at_ + field.edge * climbs < 1.1) {
                float off = wayOut(field, up), low_ = at_ + (off + BAULK) * climbs;
                if (field.edge < BAULK && off > 1.6 * BAULK) reached = 1.0 - smoothstep(0.05, 0.30, grown.high - (BAULK - field.edge) * climbs);
                if (low_ < 1.1) reached = min(reached, 1.0 - smoothstep(-0.05, 0.12 + 0.05 * off, grownAt(beyond(field, up * (off + 1.2), fieldKind), frame.season, style, fieldKind, water_, most_).high - low_));
            }
            reached = mix(1.0, reached, 0.85 * (1.0 - smoothstep(1.4, 2.2, foot)));
        }
        if (a.z > 0.01) {
            float worn = n3 * 0.5 + n2 * 0.5, baulk = 1.0 - smoothstep(BAULK - 0.25, BAULK + 0.15 + 0.7 * foot, field.edge + 1.3 * (worn - 0.5) + 0.5 * (grit - 0.5));
            baulk *= clamp(1.6 * (0.55 + worn) / max(foot, 0.01), 0.0, 1.0);
            float near_ = LEAST_FOOT > 1.0 ? 0.0 : 1.0 - smoothstep(35.0, 95.0, d);
            vec3 sown = tilled(field, grown, foot, earth_, n2, n3, grit, near_, furrow);
            lot_ = unit(field.id * 401u), stick = max(0.85 * baulk, grown.kind == F_STUBBLE ? 0.42 : grown.kind == F_EARTH ? 0.34 : grown.kind == F_FALLOW ? 0.55 : grown.kind == F_CORN ? 0.8 : 0.25);
            if (side_ >= 0.0) sown *= mix(0.34, 0.86, side_) * (0.8 + 0.4 * grit), furrow = 0.0;           // stalks, darker towards the ground
            ground = mix(sown, divide == 2 ? srgb(vec3(0.47, 0.45, 0.38)) * (0.7 + 0.6 * grit) : baulked(grit, n2, n3, grown.v), baulk * 0.92), lie_ = field.lie;
            wet_ = grown.wet * (1.0 - baulk) * a.z;
            if (steps) {                                            // flat on top, and the wall of the next one above it in its own shade
                float wall = (1.0 - smoothstep(0.10, 0.10 + 0.6 * foot / max(field.to.x + field.to.y, 1.0) + 0.06, field.to.y / (field.to.x + field.to.y))) * (1.0 - smoothstep(3.0, 7.0, foot));
                ground = mix(ground, srgb(vec3(0.300, 0.315, 0.175) * (0.75 + 0.5 * grit)), 0.75 * wall), wet_ *= 1.0 - wall, level_ = (1.0 - wall) * (1.0 - smoothstep(4.0, 9.0, foot)) * a.z;
            }
        }
        // Hedges and walls beyond the reach of the drawn ones.
        if (divide > 0) {
            line_ = 0.85 * (1.0 - smoothstep(1.2, 1.8 + foot * 0.7, field.edge)) * smoothstep(0.6, 1.4, foot) * (BEYOND(8.0) ? 1.0 - smoothstep(8.0, 20.0, foot) : 1.0) * smoothstep(0.20, 0.30, noise(w, f, 170, 34u, foot));
            h_ = divide == 1 ? srgb(vec3(0.20, 0.27, 0.12)) : srgb(vec3(0.50, 0.48, 0.43));
            ground = mix(ground, h_, line_);
        }
        each = unit(field.id * 31u), way_ = path(field);
    }
    if (a.z > 0.0) {
        if (close < 1.0) {
            float gold = smoothstep(6.4, 7.4, frame.season) * (1.0 - smoothstep(10.0, 11.0, frame.season)), sprout = smoothstep(3.8, 5.0, frame.season) * (1.0 - gold);
            vec3 crop = srgb(mix(mix(vec3(0.44, 0.38, 0.27), vec3(0.42, 0.45, 0.22), max(sprout, 0.25)), style == SOUTH ? mix(vec3(0.58, 0.50, 0.33), vec3(0.62, 0.53, 0.36), n0) : mix(vec3(0.500, 0.470, 0.320), vec3(0.538, 0.482, 0.334), n0), gold)) * (0.9 + 0.2 * n1);
            if (IS(water_ >= 0, true)) {                                      // Asia: the plots run together to their mean, block by block as long as one sees blocks
                float lot = mix(n1, n0, BEYOND(60.0) ? smoothstep(60.0, 400.0, foot) : 0.0);
                lot = mix(lot, 0.5, BEYOND(600.0) ? smoothstep(600.0, 2000.0, foot) : 0.0);
                Grown far_ = fieldKind == PADDY ? riceOn(1979346392u, 3483815742u, frame.season + 0.7 * (lot - 0.5) + 0.6 * (n2 - 0.5), water_) : Grown(F_EARTH, 0.0, 0.0, 0.0, 0.5, 0.0);
                #define YEAR(a_, b_, c_, d_) (smoothstep(a_, b_, frame.season) * (1.0 - smoothstep(c_, d_, frame.season)))
                bool tropic = fieldKind == SMALL || water_ > 0;
                float green_ = tropic ? max(0.75 * YEAR(6.9, 8.2, 10.0, 11.0), 0.30 * (1.0 - smoothstep(2.6, 3.4, frame.season) + smoothstep(11.6, 12.6, frame.season))) : max(0.62 * YEAR(3.2, 4.4, 5.5, 6.1), 0.80 * YEAR(6.9, 7.8, 8.7, 9.5));
                float gold_ = tropic ? 0.5 * YEAR(10.0, 10.8, 11.2, 12.2) : max(0.6 * YEAR(5.5, 6.1, 6.5, 6.9), 0.5 * YEAR(8.7, 9.3, 9.6, 10.2));
                vec3 dry_ = mix(mix(mix(earthOf(earth_, n0), vec3(0.52, 0.46, 0.33), 0.35), vec3(0.345, 0.390, 0.195), green_), vec3(0.585, 0.500, 0.300), gold_);
                if (IS(fieldKind, PADDY)) {
                    vec3 rice_ = far_.kind == F_FLOOD ? vec3(0.385, 0.365, 0.290) : far_.kind == F_PADDY || far_.kind == F_EARTH ? vec3(0.500, 0.450, 0.315) :
                        far_.kind == F_RICE ? mix(mix(vec3(0.375, 0.390, 0.240), vec3(0.285, 0.360, 0.165), smoothstep(0.1, 1.0, far_.cut)), vec3(0.545, 0.485, 0.305), smoothstep(1.35, 2.0, far_.cut)) : vec3(0.400, 0.430, 0.215);
                    if (water_ == 0) rice_ = mix(rice_, vec3(0.360, 0.420, 0.190), 0.40 * float(far_.kind != F_RICE && far_.kind != F_FLOOD) * smoothstep(2.4, 4.2, frame.season) * (1.0 - smoothstep(5.0, 5.6, frame.season)));
                    dry_ = mix(dry_, rice_, most_ * (0.85 + 0.3 * n2)), wet_ = max(wet_, far_.wet * most_ * (0.65 + 0.7 * (n2 - 0.25)) * a.z * (1.0 - close));
                }
                crop = srgb(dry_) * (0.90 + 0.12 * n1 + 0.10 * n2);
            }
            ground = mix(mix(crop, h_, line_), ground, close);
        }
        ground *= a.z;
    } else ground = vec3(0);
    if (b.x + b.y > 0.0) rock = srgb(mix(vec3(0.44, 0.42, 0.39), vec3(0.56, 0.54, 0.50), n2)) * (0.8 + 0.4 * n3);
    if (b.x > 0.0) {
        vec3 green = style == SOUTH ? mix(vec3(0.52, 0.48, 0.29), vec3(0.60, 0.53, 0.35), n1) : style == RUSSIAN ? mix(vec3(0.43, 0.44, 0.24), vec3(0.53, 0.50, 0.30), n1) : mix(vec3(0.365, 0.405, 0.225), vec3(0.440, 0.445, 0.270), n1);
        float dead = 1.0 - smoothstep(3.6, 5.0, frame.season) + smoothstep(10.5, 12.0, frame.season);         // winter grass
        if (tropic_ > 0.0) dead = mix(dead, lat_ < -3.0 ? smoothstep(6.8, 8.6, frame.season) * (1.0 - smoothstep(10.6, 11.8, frame.season)) : (1.0 - smoothstep(4.6, 6.0, frame.season)) * 0.9 + smoothstep(11.6, 13.0, frame.season) * 0.5, tropic_);
        green = mix(green, style == SOUTH ? vec3(0.42, 0.45, 0.24) : vec3(0.45, 0.42, 0.28), clamp(dead, 0.0, 1.0) * 0.75);
        if (style != SOUTH) green = mix(green, vec3(0.36, 0.47, 0.17), smoothstep(4.3, 5.2, frame.season) * (1.0 - smoothstep(6.0, 7.3, frame.season)) * 0.6);
        if (fieldKind == SMALL && close > 0.0) green *= mix(1.0, 0.88 + 0.26 * each, close * (1.0 - lawn));         // each meadow grazed or mown in its own time
        if (WITHIN(20.0)) green = mix(green, meadow(green, damp(w, f, foot), frame.season), 1.0 - smoothstep(6.0, 20.0, foot));
        green = mix(green, green * vec3(0.99, 1.02, 0.95), lawn * (1.0 - clamp(dead, 0.0, 1.0)));          // short grass is young grass
        float blades = 0.5, tuft = 0.0;
        if (WITHIN(0.5)) {
            blades = noise(w, f, 1, 33u, foot) * 0.35 + grain(w, f, foot) * 0.65;
            tuft = smoothstep(0.05, 0.6, tussock(w, f) + 0.7 * (blades - 0.5)) * (1.0 - smoothstep(0.2, 0.5, foot)) * (1.0 - lawn);
            blades = mix(blades, 0.5, 0.45 * lawn);
        }
        // Farther off its tussocks and bare places as fine as the picture can show them, and darker where it is lush.
        float tufts = (1.0 - lawn * 0.45) * (0.5 * smoothstep(0.25, 0.75, grit) + 0.5 * grit - 0.5) * smoothstep(0.05, 0.35, foot) * (1.0 - smoothstep(12.0, 50.0, foot));
        vec3 grass = srgb(green * (1.0 + 0.42 * tufts)) * vary * (0.70 + 0.60 * blades) * (1.0 - 0.22 * tuft);
        if (WITHIN(1.5)) {                                           // a path trodden through it, and bare patches about the yards
            float way = mix(way_, 99.0, lawn), bare_ = (1.0 - smoothstep(0.05, 0.50 + foot, way + 0.6 * (blades - 0.5))) * (0.45 + 0.55 * smoothstep(0.35, 0.6, n3));
            bare_ = max(bare_, smoothstep(0.02, 0.30, a.w) * smoothstep(0.50, 0.66, n3 * 0.6 + n2 * 0.4));
            grass = mix(grass, srgb(vec3(0.50, 0.43, 0.30)) * (0.85 + 0.3 * n3), bare_ * 0.75 * (1.0 - smoothstep(0.5, 1.5, foot)));
        }
        // Above the trees: thin turf, then rock and scree on what is steep.
        float alp = smoothstep(style == NORTH ? 700.0 : 1700.0, style == NORTH ? 1200.0 : 2500.0, high_ + 300.0 * (n1 - 0.5));
        grass = mix(grass, srgb(vec3(0.46, 0.44, 0.31)) * vary, alp * 0.7);
        grass = mix(grass, rock, smoothstep(0.65, 1.1, steep + 0.35 * (n2 - 0.5) + 0.25 * alp) * 0.9);
        grass = mix(grass, h_, line_ * (1.0 - lawn));
        if (broad > 0.0) grass = mix(grass, grass * srgb(mix(vec3(0.425, 0.450, 0.235), vec3(0.560, 0.505, 0.320), wide.b)) / srgb(style == SOUTH ? vec3(0.560, 0.505, 0.320) : style == RUSSIAN ? vec3(0.480, 0.470, 0.270) : vec3(0.425, 0.450, 0.235)), broad);
        ground += b.x * grass;
    }
    // Woods. From afar the crowns; close up the floor under them.
    if (a.y > 0.0) {
        float stand = noise(w, f, 700, 9u, foot);
        vec3 leafy = mix(vec3(0.22, 0.29, 0.13), vec3(0.28, 0.33, 0.15), n1), needle = mix(vec3(0.15, 0.22, 0.13), vec3(0.20, 0.27, 0.15), n1);
        leafy = mix(leafy, mix(vec3(0.42, 0.33, 0.12), vec3(0.36, 0.22, 0.11), n2), smoothstep(9.6, 10.7, frame.season) * (1.0 - tropic_) * 0.75);
        leafy = mix(vec3(0.24, 0.215, 0.185), leafy, max(frame.season < 7.0 ? smoothstep(4.3, 5.3, frame.season) : 1.0 - smoothstep(10.6, 11.5, frame.season), tropic_));      // leaves(), pixel by pixel
        vec3 wood = srgb(mix(leafy, needle, smoothstep(0.95, 0.05, stand * 0.8 + 0.6 - needles)));
        float crowns = noise(w, f, 10, 6u, foot) * 0.5 + noise(w, f, 6, 8u, foot) * 0.5;
        wood *= 0.80 + 0.35 * n2;
        wood *= mix(1.0, 0.30 + 1.45 * smoothstep(0.28, 0.72, crowns), smoothstep(0.8, 1.5, foot));
        vec3 floor_ = srgb(mix(mix(vec3(0.275, 0.240, 0.170), vec3(0.330, 0.295, 0.215), n1), vec3(0.255, 0.290, 0.150), smoothstep(0.38, 0.66, 0.5 * n3 + 0.3 * n2 + 0.2 * grit)) * (0.58 + 0.80 * grit));      // needles and leaves, moss, bilberries
        ground += a.y * mix(floor_, wood, smoothstep(0.6, 1.5, foot));
    }
    if (a.w > 0.0) {
        // Yards: sandy earth where people, carts and hens go, worn into the grass and with grass coming back everywhere.
        float fine = WITHIN(0.5) ? grain(w, f, foot) - 0.5 : 0.0, yard = WITHIN(8.0) ? smoothstep(0.30, 0.70, n2 * 0.50 + n3 * 0.28 + 0.30 * grit - 0.04 + 0.35 * fine) : 0.45;
        yard = max(yard, 0.30);
        vec3 trod = mix(vec3(0.500, 0.445, 0.350), vec3(0.560, 0.505, 0.405), n1);
        vec3 town = mix(srgb(trod * (0.84 + 0.16 * grit + 0.12 * n3 + 0.20 * fine)), srgb(mix(vec3(0.360, 0.395, 0.215), vec3(0.430, 0.430, 0.260), n2) * (0.78 + 0.34 * grit + 0.2 * n3 + 0.40 * fine)), yard);
        float dense = min(1.0, city / a.w);
        vec3 paved = dense > 0.0 && !BEYOND(12.0) ? pavement(w, f, near.w, n2, n3, foot) : srgb(vec3(0.42, 0.40, 0.375));
#ifdef CLOSE
        town = mix(town, paved, dense);
#else
        // Where its houses are not drawn, or have not come yet, the ground shows them: by the true streets where these are known, else by streets of its own.
        float gone = t.level < 13u ? 1.0 : t.level > 13u ? 0.0 : smoothstep(0.80, 0.99, d / t.reach);
        vec3 bare_town = mix(town, paved, dense);
        if (gone > 0.0) {
            dense = max(dense, 0.75 * smoothstep(0.52, 0.72, 0.6 * n1 + 0.4 * n2));              // among the gardens of a suburb quarters as close as in a town
            float cells = t.size * (1.0 + m) / 256.0, known_ = max((1.0 - smoothstep(6.8, 7.8, near.w / cells)) * step(cells, 40.0), (t.roofs.w & 1u) != 0u ? step(cells, 40.0) : smoothstep(6.0, 10.0, foot));       // a coarse tile, while the fine ones are on their way, does not know the small streets
            vec3 c = vec3(0), garden = mix(town, srgb(vec3(0.315, 0.350, 0.215) * (0.85 + 0.3 * n2)), 0.5);               // with its trees
            if (known_ > 0.0) c = blocks(w, f, foot, near.w, street, dense, n1, n2, style, garden, paved, t.roofs) * known_;
            if (known_ < 1.0) c += (1.0 - known_) * (dense > 0.0 ? mix(suburb(w, f, foot, n1, n2, n3, style, garden), roofs(w, f, foot, n1, n2, n0, style), dense) : suburb(w, f, foot, n1, n2, n3, style, garden));
            bare_town = mix(bare_town, c, gone);
        }
        town = bare_town;
#endif
        if (stone > 0.0) town = mix(town, setts(w, f, near.w, n2, n3, foot), min(1.0, stone / a.w));
        ground += a.w * town;
    }
    if (b.y > 0.0) {
        // Bare ground: sand by the sea; inland the trodden earth of yards and lanes as long as it lies flat and low, and rock on what is steep or high.
        vec3 trodden = srgb(mix(vec3(0.470, 0.415, 0.325), vec3(0.550, 0.490, 0.390), 0.5 * n1 + 0.5 * n2) * (0.80 + 0.16 * n3 + 0.24 * grit));
        vec3 bare = high_ > 60.0 || steep > 0.12 ? mix(trodden, rock, smoothstep(0.16, 0.34, steep + 0.14 * smoothstep(700.0, 1500.0, high_) + 0.12 * (n2 - 0.5))) : srgb(mix(vec3(0.66, 0.60, 0.48), vec3(0.72, 0.66, 0.53), n1)) * (0.9 + 0.2 * n3);     // rock, or sand by the sea
        if (style == SOUTH && high_ > 60.0) bare = mix(bare, srgb(vec3(0.60, 0.51, 0.38)) * vary, 0.6);
        if (frame.sheet.z < 0.5 && frame.sheet.x < 30.0 && vFar.y < 0.7028) {     // the desert south of 36.5 N: no beach below sixty metres, sand and gravel all over, bare rock where it is steep
            float dry = smoothstep(0.35, 0.85, NEAR(farGround, vFar, log2(max(foot, 60.0) * 2.5e-8), frame.globe.z).b) * smoothstep(0.7028, 0.6920, vFar.y);
            vec3 sand = srgb(mix(vec3(0.655, 0.570, 0.430), vec3(0.735, 0.645, 0.490), n0 * 0.6 + n1 * 0.4)) * (0.90 + 0.2 * mix(n2, n3, 0.4));
            if (WITHIN(3.0)) {                                       // seen from near by: gravel in shoals, sand blown into ripples between, and low thorny scrub, each bush on its hummock
                float shoal = smoothstep(0.42, 0.62, 0.6 * n2 + 0.4 * n3), fade = 1.0 - smoothstep(1.4, 3.0, foot);
                sand *= 1.0 + fade * (0.34 * (grit - 0.5) * mix(0.7, 1.5, shoal) - 0.10 * shoal);
                for (int k = 0; k < 2; ++k) {
                    int side = k == 0 ? 7 : 11;
                    ivec2 c = ivec2(floorDiv(w.x, side), floorDiv(w.y, side));
                    uint h = hash(c, 71u + uint(k));
                    if (unit(h) > 0.10 + 0.55 * smoothstep(0.45, 0.70, n1 * 0.5 + n2 * 0.5)) continue;
                    float r = 0.30 + 0.55 * unit(h * 40503u);
                    vec2 to = vec2(w - c * side) + f - (1.5 + (float(side) - 3.0) * vec2(unit(h * 1664525u), unit(h * 69069u)));
                    float wide_ = max(r, 0.55 * foot), bush = (1.0 - smoothstep(0.55 * wide_, wide_ + 0.5 * foot, length(to) + 0.5 * r * (grit - 0.5))) * square(r / wide_);
                    float shade = (1.0 - smoothstep(0.5 * wide_, 1.1 * wide_ + 0.5 * foot, length(to + frame.sun.xy / max(frame.sun.z, 0.3) * 0.45 * r))) * square(r / wide_);
                    sand = mix(sand * (1.0 - 0.45 * shade * fade), srgb(vec3(0.385, 0.365, 0.235) * (0.65 + 0.7 * grit)), bush * fade * 0.85);
                }
            }
            bare = mix(bare, mix(sand, rock * vec3(1.10, 1.0, 0.86), smoothstep(0.30, 0.75, steep + 0.25 * (n2 - 0.5))), dry);
        }
        if (broad > 0.0) bare = mix(bare, srgb(mix(vec3(0.485, 0.465, 0.430), mix(vec3(0.660, 0.575, 0.440), vec3(0.725, 0.630, 0.470), n0), wide.b)) * (0.92 + 0.16 * n1), broad);
        ground += b.y * bare;
    }
    if (b.w > 0.0) {
        vec3 marsh = srgb(mix(vec3(0.33, 0.37, 0.21), vec3(0.45, 0.43, 0.27), n2 * 0.6 + n1 * 0.4)) * vary;
        float pool = smoothstep(0.66, 0.72, n2 * 0.55 + n1 * 0.45) * (1.0 - smoothstep(20.0, 60.0, foot));             // open water between the reeds
        a.x += b.w * pool; b.w *= 1.0 - pool;
        marsh = mix(marsh, srgb(vec3(0.52, 0.49, 0.30)), smoothstep(0.55, 0.66, n2 * 0.55 + n1 * 0.45) * 0.6);          // reeds round the pools
        ground += b.w * marsh;
    }
    ground += b.z * vec3(0.86, 0.89, 0.93) * (0.93 + 0.1 * n1);
    float landShare = 1.0 - a.x;
    if (landShare > 0.001) ground /= landShare;
    if (WITHIN(6.0)) {                                               // a beach where land meets the sea, mud and reeds by rivers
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
    if (WITHIN(9.0)) {
        for (int l = WITHIN(0.35) ? 0 : WITHIN(1.6) ? 1 : 2; l < 3; ++l) {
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
            vec3 below = style == RUSSIAN ? mix(vec3(0.235, 0.195, 0.160), vec3(0.315, 0.265, 0.215), n3) : style == SOUTH ? mix(vec3(0.505, 0.390, 0.280), vec3(0.590, 0.480, 0.360), n3) : mix(vec3(0.365, 0.310, 0.240), vec3(0.480, 0.420, 0.335), n3);
            float clods = 0.5;
            if (WITHIN(0.4)) {                                       // four knots of the noise in one reading, and their slope with it
                vec2 at = vec2(w & 255) + f;
                vec4 k = textureGather(sampler2D(noises, REPEAT), at / 256.0 + vec2(0.37, 0.11), 0);
                float fine = 1.0 - smoothstep(0.1, 0.4, foot);
                clods = mix(0.5, dot(k, vec4(0.25)), fine);
                crumbs = vec2(k.x + k.w - k.y - k.z, k.z + k.w - k.x - k.y) * 1.1 * min(1.0, bare_ * 2.0) * fine;
            }
            below *= 0.80 + 0.4 * clods;
            // Thrown out of it: fresh earth, dark and damp in the hole, paler and in crumbs round it, thinning out in streaks over what grows there.
            float heap_ = smoothstep(0.10, 0.60, bare_ + (0.8 * (clods - 0.5) + 0.3 * (n3 - 0.5) + 0.55 * (grit - 0.5)) * step(0.02, bare_));
            below *= (0.78 + 0.44 * grit) * mix(1.0, 0.50, smoothstep(0.02, -0.30, deep_)) * mix(1.12, 1.0, smoothstep(0.35, 0.9, bare_));
            ground = mix(ground, srgb(below), heap_ * mix(0.80, 1.0, smoothstep(0.4, 0.9, bare_)) * (1.0 - 0.6 * step(0.5, a.x)));
            ground *= 1.0 - 0.75 * soil.g;
            furrow *= 1.0 - bare_;
            break;
        }
    }

    // What the weather has done. Snow lies thinner on the plough's ridges, under trees and on steep slopes, and thicker up the hills.
    float drift1 = vWide.z;
    vec4 sky = vSky;
    if (!by_) {
        drift1 = noise(w, f, 31000, 42u, foot);
        vec2 stray = vec2(noise(w, f, 90000, 41u, foot) + 0.5 * drift1, noise(w, f, 90000, 43u, foot) + 0.5 * noise(w, f, 31000, 44u, foot)) - 0.75;      // the squares it is known by should not show
        sky = textureLod(sampler2D(skies, SMOOTH), (vec2(w - MAP_ORIGIN) + f) / 8192000.0 + stray * 0.03, 0.0);
    }
    float hill = clamp((high_ - 400.0) / 900.0, 0.0, 2.5);
    // Patches of some kilometres are seen from a town's height; from a country's they would be squares of a few pixels, and thin snow is a paler land there that runs out over a hundred kilometres.
    float whole_ = BEYOND(180.0) ? smoothstep(180.0, 700.0, foot) : 0.0;
    float depth_ = sky.r * 60.0 * (1.0 + hill) - 6.0 * steep - (2.0 * (n2 - 0.4) + 1.5 * (n3 - 0.5)) * (1.0 - whole_) + 6.0 * (n0 - 0.5) * smoothstep(20.0, 200.0, foot) * (1.0 - whole_) + 5.0 * (drift1 - 0.5) * whole_ * smoothstep(0.0, 6.0, sky.r * 60.0);
    float white = smoothstep(0.0, mix(6.0, 17.0, whole_), depth_) * step(0.004, sky.r);
    white *= 1.0 - 0.55 * a.y * smoothstep(0.7, 2.0, foot);                          // from above, dark crowns show through
    white *= 1.0 - 0.9 * smoothstep(0.2, 0.7, bare_);
    // Close by it is no sheet: the grass of the baulks stands out of it, stubble and clods where it lies thin, and the wind has combed it.
    float combed = 0.5;
    if (white > 0.0 && !BEYOND(3.0)) {
        if (line_ > 0.0 || b.x > 0.3) stick = max(stick, 0.30 * b.x);
        white *= 1.0 - stick * smoothstep(0.42, 0.78, 0.62 * grit + 0.38 * n3 + 0.16 * stick) * (1.0 - 0.75 * smoothstep(12.0, 55.0, depth_)) * (1.0 - 0.6 * smoothstep(1.0, 3.0, foot));
        vec2 wind_ = length(frame.wind) > 0.5 ? normalize(frame.wind) : vec2(0.8, 0.6), at = vec2(w & 4095) + f;
        combed = textureLod(sampler2D(noises, REPEAT), vec2(dot(at, wind_) / 2300.0, dot(at, vec2(-wind_.y, wind_.x)) / 420.0), max(wide2 + 2.0, 0.0)).r * 0.6 + 0.4 * n2;
    }
    float mud = sky.g;                                               // frost in the ground is reckoned with already; sky.b is the ice on lakes, which lies long into the thaw
    ground *= 1.0 - (0.30 * mud + 0.12 * min(1.0, sky.a * 4.0)) * (1.0 - a.y);
    float puddle = 0.0;
    if (mud > 0.15 && WITHIN(1.5)) puddle = smoothstep(0.78 - 0.22 * mud, 0.84 - 0.22 * mud, n3 * 0.55 + n2 * 0.45) * (1.0 - smoothstep(0.02, 0.10, steep)) * (1.0 - foot / 1.5) * (a.z * smoothstep(0.0, 0.3, abs(furrow)) + 0.6 * a.w);
    if (mud > 0.3 && deep_ < 0.0) puddle = max(puddle, smoothstep(0.03, -0.03, deep_ + mix(1.6, 0.30, smoothstep(0.3, 0.8, mud))));         // water stands in the holes
    ground = mix(ground, mix(vec3(0.70, 0.75, 0.83), vec3(0.83, 0.85, 0.88), smoothstep(0.25, 0.70, combed)) * (0.92 + 0.10 * n1 + 0.05 * lot_), white * 0.96);

    // Light. From high up relief is drawn stronger, lit from the north-west as maps are.
    float relief = BEYOND(2.0) ? mix(1.0, 9.0, smoothstep(3.0, 11.0, log(max(foot, 1.0)) * 1.4)) : 1.0;
    vec3 nrm = normalize(vec3(-g * relief * (1.0 - 0.85 * level_), 1.0));
    if (close > 0.0 && a.z > 0.0) nrm = normalize(nrm - vec3(lie_ * furrow * a.z, 0));
    nrm = normalize(nrm + vec3(crumbs, 0));
    if (WITHIN(1.0)) {                                               // unevenness, from the slope of one noise with knots of two metres
        vec4 k = textureGather(sampler2D(noises, REPEAT), (vec2(w & 511) + f) / 512.0 + vec2(0.21, 0.57), 0);
        nrm = normalize(nrm + vec3(k.x + k.w - k.y - k.z, k.z + k.w - k.x - k.y, 0) * 0.13 * (1.0 - foot));
    }
    float high = BEYOND(2.7) ? smoothstep(1.0, 5.5, log(max(foot, 0.1))) : 0.0;
    vec3 sun = BEYOND(2.7) ? normalize(mix(frame.sun, normalize(vec3(-0.55, 0.55, 0.62)), high)) : frame.sun;
    float lit = max(dot(nrm, sun), 0.0) / max(sun.z, 0.2);
    if (lit > 1.0) lit = 1.0 + (lit - 1.0) / (0.55 + 0.45 * lit + 0.6 * (lit - 1.0));             // a bank that faces the low sun is bright, not white
    lit *= (LEAST_FOOT > 1.5 || foot > 1.5 ? sunlightFar(vPos, frame.shadeTexel, frame.shade) : sunlight(vPos, vec3(0, 0, 1), frame.shadeTexel, frame.shade)) * (by_ ? vWide.w : cloudShade(vPos)) * mix(1.0, reached, a.z);
    vec3 light = frame.sunlit * vec3(0.62, 0.64, 0.69) * lit + frame.skylit * (0.55 + 0.45 * nrm.z) / (1.0 + 0.7 * max(-deep_, 0.0));
    // Further off the mesh has no walls that could shade a trench: little light gets into it all the same.
    if (deep_ < -0.15) light *= 1.0 - 0.55 * smoothstep(0.15, 0.8, -deep_) * smoothstep(90.0, 190.0, d);
    if (white > 0.0) light *= mix(vec3(1.0), vec3(0.88, 0.97, 1.13), white * (1.0 - min(lit, 1.0)));                 // the shade on snow is blue
    vec3 col = ground * light;

    if (puddle > 0.0) { vec3 r = reflect(normalize(vPos), vec3(0, 0, 1)); col = mix(col, mix(srgb(vec3(0.27, 0.23, 0.18)) * light, skyColour(r), 0.45), puddle * (1.0 - white)); }

    if (IS(wet_ > 0.003, true)) {                                             // plots under water: brown where one looks down on them, the sky where one looks along
        vec3 to_ = normalize(vPos), up_ = reflect(to_, vec3(0, 0, 1));
        float along = pow(clamp(1.0 + to_.z, 0.0, 1.0), 2.0);
        col = mix(col, mix(srgb(vec3(0.300, 0.285, 0.225)) * light, min(skyColour(up_), vec3(1.5)), mix(0.30, 0.80, along) * (1.0 - 0.45 * high)), min(wet_, 1.0) * (1.0 - white));
    }

    // Water.
    if (a.x > 0.001) {
        vec3 view = normalize(vPos);
        vec3 wn = vec3(0, 0, 1);
        bool sea = abs(high_) < 0.3 && near.y > min(20.0, t.size * 7.9 / 256.0);         // distances to rivers end at 8 cells, 16 m close up
        float foam = 0.0;
        if (WITHIN(6.0)) {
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
#ifndef CLOSE
        if (frame.globe.y > 0.0 && foot > 500.0) {                      // from high up its depths, as on the globe
            float lit_ = NEAR(farShade, vFar, lod, frame.globe.z).r * 255.0 / 128.0;
            deep = mix(deep, seaOf(wide.r, lit_) * (0.96 + 0.08 * n0), smoothstep(500.0, 1700.0, foot));
        }
#endif
        vec3 sky_ = skyColour(normalize(vec3(r.xy, abs(r.z) + 0.02)));
        vec3 water = mix(deep * (0.45 + 0.55 * light), min(sky_, vec3(1.6)), fres * (1.0 - high));
        if (WITHIN(5.0) && open_ < 1.0) {                            // by the banks, and all across a brook, one sees the bed
            float shoal = (1.0 - smoothstep(0.35, 0.95, open_ + 0.3 * (n2 - 0.5))) * (1.0 - foot / 5.0);
            vec3 bed = srgb(mix(vec3(0.36, 0.32, 0.23), vec3(0.50, 0.45, 0.33), smoothstep(0.35, 0.65, n3))) * (0.8 + 0.4 * (WITHIN(0.35) ? noise(w, f, 1, 52u, foot) : 0.5));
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
#ifdef CLOSE
    owned = owned && frame.tint <= 2.5;
#else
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
#endif
    // Lines, never thinner than a pixel or so.
    float lane = 0.0, inner = min(1.0, max(city, 0.7 * a.w));          // a lit street; how much of a town this is
    if (landShare > 0.02 || near.w < 0.0) {
        // Roads: their real width close up, never thinner than a pixel or so, and small ones fade out with height.
        int kind = int(mark.x & 7u), surface = int(mark.x >> 3 & 7u);
        float wide = float(mark.y) / 8.0;
        if (mark.y > 0u && near.w < 3.5 * px + 6.0) {              // further from its edge nothing of a road is drawn
            const float LEAST[6] = float[6](1.0, 0.95, 0.7, 0.5, 0.42, 0.38);           // half a line's least width, pixels
            const float GONE[6] = float[6](1400.0, 900.0, 170.0, 34.0, 22.0, 11.0);     // metres a pixel at which it is gone
            // From higher up they are lines on a map: thin, pale and see-through, so that land, towns and troops come first.
            const float CALM[6] = float[6](0.86, 0.76, 0.50, 0.38, 0.32, 0.30);
            float chart_ = smoothstep(1.5, 9.0, foot);
            float grow = max(0.0, LEAST[kind] * (1.0 - 0.15 * chart_) * px - wide), e = near.w - grow + (surface >= MACADAM && WITHIN(1.0) ? (1.6 * (grit - 0.5) + 0.8 * (n3 - 0.5)) * min(0.6, 0.3 * wide) * (1.0 - foot) : 0.0);
            float on = 1.0 - smoothstep(-0.5, 0.5, e / px);
            float seen = (1.0 - smoothstep(GONE[kind] * 0.4, GONE[kind], foot)) * mix(1.0, mix(CALM[kind], kind <= SECONDARY ? 0.72 : 0.55, inner * (1.0 - smoothstep(7.0, 16.0, foot))), chart_);            // in a town they are what one tells it by
            const vec3 SURFACE[5] = vec3[5](vec3(0.66, 0.64, 0.59), vec3(0.36, 0.36, 0.36), vec3(0.47, 0.44, 0.41), vec3(0.60, 0.555, 0.465), vec3(0.575, 0.505, 0.395));
            vec3 c = srgb(SURFACE[surface] * (0.86 + 0.16 * n3 + 0.14 * grit));
            if (surface == DIRT || surface == MACADAM) c *= 1.0 - 0.38 * mud * (surface == DIRT ? 1.0 : 0.5);
            float out_ = near.w + wide;                             // metres from the middle
            if (WITHIN(0.6)) {
                float fine = 1.0 - smoothstep(0.2, 0.6, foot);
                if (surface == DIRT || surface == MACADAM) {        // wheel tracks, and grass between them
                    float at_ = out_ + 0.5 * (n3 - 0.5), rut = exp(-square((at_ - 0.75) / 0.24)) + 0.6 * exp(-square((at_ - 1.9) / 0.22)) * step(2.4, wide), crown = exp(-square(at_ / 0.38));       // two pairs of them on a broad one
                    c *= 1.0 - (0.30 + 0.3 * mud) * min(rut, 1.0) * fine * (0.7 + 0.6 * grit);
                    if (kind >= MINOR && kind != STREET) c = mix(c, srgb(vec3(0.45, 0.43, 0.275) * (0.7 + 0.6 * grit)), fine * crown * smoothstep(0.35, 0.60, 0.5 * n2 + 0.5 * grit) * 0.75);
                    if (surface == DIRT && mud > 0.2) c = mix(c, skyColour(reflect(normalize(vPos), vec3(0, 0, 1))) * 0.5, rut * fine * smoothstep(0.62 - 0.3 * mud, 0.70 - 0.3 * mud, n3) * 0.7);        // water stands in the ruts
                    if (kind == TRACK) c = mix(c, ground, fine * (1.0 - smoothstep(0.2, 0.45, out_)) * 0.75);
                }
                if (surface == SETTS) c *= 1.0 + 0.45 * fine * (grain(w, f, foot) - 0.5);
                if (kind == HIGHWAY) c = mix(c, ground, fine * (1.0 - smoothstep(1.9, 2.3, out_)));      // the green strip
            }
            c = mix(c, vec3(0.74, 0.76, 0.80), white * (0.75 - 0.35 * exp(-square((out_ - 0.75) / 0.35))));      // trodden snow, with tracks
            vec3 chart = srgb(kind <= MAIN ? vec3(0.84, 0.77, 0.58) : kind == SECONDARY ? vec3(0.76, 0.70, 0.54) : vec3(0.66, 0.61, 0.47));
            chart = mix(chart, srgb(vec3(0.64, 0.62, 0.575)), inner * (kind <= SECONDARY ? 0.4 : 1.0));
            c = mix(c * light, chart * (0.10 * (1.0 - 0.75 * frame.night.x) + 0.90 * light), chart_) * (1.0 + 0.30 * frame.night.x * inner);           // pale in the moonlight between dark roofs
            // A worn verge, and from higher up a dark edge that lifts the road off light fields.
            float dry = 1.0 - smoothstep(0.3, 0.7, a.x) * (1.0 - smoothstep(4.0, 9.0, foot));       // over water a bridge carries it, and is drawn as one
            float verge = dry - dry * smoothstep(0.0, kind == TRACK ? 0.7 : 1.6, near.w + 0.8 * (n3 - 0.5));
            if (WITHIN(2.0)) col = mix(col, srgb(mix(vec3(0.395, 0.405, 0.235), vec3(0.520, 0.475, 0.335), clamp(0.2 + 0.9 * (0.6 * grit + 0.4 * n3) - 0.35 * min(near.w, 1.6), 0.0, 1.0)) * (0.72 + 0.5 * grit)) * light, verge * 0.85 * (1.0 - min(1.0, city)) * (1.0 - smoothstep(0.8, 2.0, foot)));
            float casing = dry * (1.0 - smoothstep(0.4, 1.5, e / px)) * smoothstep(2.0, 6.0, foot) * (kind <= SECONDARY ? 0.30 : 0.10);
            col = mix(col, srgb(vec3(0.20, 0.17, 0.13)), casing * seen);
            on *= dry * (1.0 - smoothstep(0.15, 0.6, bare_));
            col = mix(col, c, on * seen * (kind == TRACK ? 0.85 : 0.96));
            lane = on * seen * (kind <= MAIN ? 1.0 : kind == SECONDARY ? 0.7 : 0.10);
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

    if (frame.night.y > 0.0) col += lamps(w, f, foot, max(city, a.w) * (1.0 - smoothstep(0.25, 0.6, b.x + a.y)), owned ? countries.colour[own].a : 1.0, lane, t.layer, vP, t.size) * (1.0 - 0.75 * a.y);

#ifndef CLOSE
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
#endif
    outColour = vec4(haze(col, vPos) * here, here);
}
