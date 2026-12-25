#include "common.glsl"
#include "land.glsl"
layout(set = 3, binding = 2) uniform texture2DArray smallBase;   // of every page, for what waits for its own
layout(set = 3, binding = 3) uniform texture2DArray smallSurface;
layout(set = 3, binding = 0) uniform texture2DArray base;   // colour, opacity
layout(set = 3, binding = 1) uniform texture2DArray surface;    // roughness, metal, shadow in the corners, how far it may be recoloured
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec3 vUv;
layout(location = 3) in vec4 vTone;
layout(location = 4) flat in uvec4 vWhat;                   // kind | burnt << 8, tint, paint; of a ship two lights thrown on her
layout(location = 0) out vec4 outColour;

const uint HOUSE = 5u, TREE = 6u, SHIP = 9u;
// A light from far, a searchlight or a star shell: 6 bits each for where it comes from, folded as normals are, and 4 for how strong. As src/navy/layer/hulls.cpp packs it.
vec4 thrown(uint w) {
    vec2 o = vec2(w & 63u, w >> 6 & 63u) / 31.5 - 1.0;
    vec3 d = vec3(o, 1.0 - abs(o.x) - abs(o.y));
    if (d.z < 0.0) d.xy = (1.0 - abs(d.yx)) * vec2(d.x >= 0.0 ? 1.0 : -1.0, d.y >= 0.0 ? 1.0 : -1.0);
    return vec4(normalize(d), float(w >> 12 & 15u) / 15.0);
}
#ifdef CUT
// Twigs are thinner than a point of the picture from some distance on. Close by they are cut out; farther off the texture says what share of a point they cover, and
// that share is drawn: of the four samples of a point, and over neighbouring points, so that a bare crown becomes a grey haze through which the ground shows.
// Returns the samples that are covered, a bit each; 0: nothing is there.
int twigs(float a, vec2 uv) {
    float coarse = log2(max(length(dFdx(uv)), length(dFdy(uv))) * 2048.0);
    float grain = unit(hash(ivec2(gl_FragCoord.xy) + 5 * ivec2(floor(uv * 8.0)), 6u));        // another on each of the pictures behind one another
    float far = smoothstep(0.3, 1.6, coarse);
    a = mix(a, min(a * 1.5, 0.66), far);                            // never a closed crown
    int seen = 0;
    for (int i = 0; i < 4; ++i) {
        float g = fract(grain + float((i & 1) * 2 + (i >> 1)) * 0.25);
        if (a >= mix(0.5, 0.04 + 0.92 * g, far)) seen |= 1 << i;
    }
    return seen;
}
#endif
#ifdef BROKEN
// Lumps in space, fixed to the place: smooth noise with knots `cell` metres apart.
float lump(vec3 p, float cell, uint s) {
    p /= cell;
    ivec3 i = ivec3(floor(p)); vec3 f = fract(p); f = f * f * (3.0 - 2.0 * f);
    float v[2];
    for (int k = 0; k < 2; ++k) {
        uint q = s + uint(i.z + k) * 977u;
        v[k] = mix(mix(unit(hash(i.xy, q)), unit(hash(i.xy + ivec2(1, 0), q)), f.x), mix(unit(hash(i.xy + ivec2(0, 1), q)), unit(hash(i.xy + ivec2(1, 1), q)), f.x), f.y);
    }
    return mix(v[0], v[1], f.z);
}
#endif
vec3 dyed(vec3 c, vec4 t) { return mix(c, vec3(dot(c, vec3(0.30, 0.59, 0.11))), t.a) * pow(t.rgb * (255.0 / 128.0), vec3(2.2)); }

void main() {
    uint kind = vWhat.x & 0xffu;
    vec3 at = vec3(vUv.xy, max(vUv.z, 0.0));
    vec4 b = texture(sampler2DArray(base, SLANTED), at), s = texture(sampler2DArray(surface, SLANTED), at);
    vec2 dx = dFdx(vUv.xy), dy = dFdy(vUv.xy);              // not within a branch: WebGPU wants it so
    if (vUv.z < 0.0) {
        at.z = floor(-vUv.z);
        b = textureGrad(sampler2DArray(smallBase, SLANTED), at, dx, dy), s = textureGrad(sampler2DArray(smallSurface, SLANTED), at, dx, dy);
    }
    if (vUv.z < -1e5) b = vec4(kind == TREE ? vec3(0.05, 0.08, 0.03) : vec3(0.20, 0.19, 0.16), 1.0), s = vec4(0.85, 0.0, 0.9, kind < 2u ? 1.0 : 0.0);      // no textures yet: plain
    vec3 n = normalize(vNormal);
    vec3 v = -normalize(vPos);
    vec3 px = dFdx(vPos), py = dFdy(vPos);
    // A man (Pack::Model::fine): folds, seams and buckles lie in the surface map as the way they face, x in r, y in a, and the opacity of the colours, which he has no
    // need of, says how rough the stuff is and so what: below 0.45 steel, to 0.6 skin, leather 0.68, paint 0.76, canvas 0.84, from 0.9 wool, which alone differs from man to man.
    float skin = 0.0, wool = 0.0;
    bool man = kind < 2u && vTone.a > 1.5;
    if (man) {
        float way = dx.x * dy.y - dx.y * dy.x < 0.0 ? -1.0 : 1.0;
        vec3 t = (px * dy.y - py * dx.y) * way, u = (py * dx.x - px * dy.x) * way;
        t -= n * dot(n, t), u -= n * dot(n, u);
        vec2 f = (vUv.z < -1e5 ? vec2(0.0) : vec2(s.r, s.a) * 2.0 - 1.0);
        n = normalize((t * f.x + u * f.y) * inversesqrt(max(max(dot(t, t), dot(u, u)), 1e-20)) + n * sqrt(max(0.05, 1.0 - dot(f, f))));
        float r = b.a;
        skin = smoothstep(0.47, 0.51, r) * smoothstep(0.64, 0.60, r), wool = smoothstep(0.86, 0.90, r);
        r = mix(r, 0.80, skin);                             // dusty skin does not shine
        s = vec4(r, 0.85 * smoothstep(0.47, 0.42, r), 1.0, wool);
    }
#ifdef BROKEN
    // The higher the easier it goes: tiles and straw before walls, and nothing below the sills.
    float up = vPos.z - uintBitsToFloat(vWhat.w), harm = float(vWhat.x >> 16 & 0xfu) / 15.0;
    vec3 where = vec3(frame.eye + vPos.xy, up);
    float hole = lump(where, 2.6, 5u) * 0.62 + lump(where, 0.9, 6u) * 0.27 + lump(where, 0.3, 7u) * 0.11;
    float open = 0.80 - 0.42 * harm * smoothstep(0.6, 3.2, up);
    if (hole > open) discard;
    b.rgb *= mix(0.16, 1.0, smoothstep(0.0, 0.09, open - hole));       // broken edges, sooty
    if (gl_FrontFacing) b.rgb *= 0.22;                      // the dark inside of it
#endif
    if (gl_FrontFacing && kind != TREE) n = -n;            // seen from behind (in our pictures y runs down): the inside of a shield or a tilt
    float boughs = 1.0;                                     // bare twigs hold less snow
#ifdef CUT
    int seen = -1;                                          // samples
    if (kind == TREE) {
        // Leaves turn and fall in their order (surface.g, 0 for wood); what is left are twigs (surface.a). Trees do not go together: some are weeks ahead.
        float k = float(vWhat.y & 0xffu) / 255.0, way = fract(k * 5.1), ahead = fract(k * 11.7) - 0.5;
        float bare = 1.0 - leaves(frame.season + 0.45 * ahead);
        if (s.g > 0.004 && s.g < bare * 1.02) boughs = 0.4, seen = twigs(s.a, vUv.xy), b = vec4(vec3(0.12, 0.100, 0.082) * (0.7 + b.g), seen == 0 ? 0.0 : 1.0);
        else if (s.g > 0.004) {
            vec3 gold = way < 0.45 ? mix(vec3(0.40, 0.285, 0.055), vec3(0.30, 0.175, 0.040), way / 0.45) : mix(vec3(0.30, 0.175, 0.040), vec3(0.150, 0.082, 0.032), (way - 0.45) / 0.55);     // lime and birch yellow, beech and oak rust and brown
            float light = clamp(dot(b.rgb, vec3(0.3, 0.6, 0.1)) / 0.14, 0.25, 1.3);
            b.rgb = mix(b.rgb, gold * light, 0.92 * turned(frame.season + 1.1 * ahead + 0.8 * (0.55 - s.g)));
        }
        // From some way off a crown is a few lumps with a picture on them. Leaves again: a ragged edge, light and dark clumps, and holes one looks through.
        if (s.g > 0.004 && seen != 0 && vTone.a > 1.5) {
            float d = length(vPos), much = (vTone.a > 2.5 ? 1.0 : 0.75) * (1.0 - smoothstep(500.0, 900.0, d)), lod = log2(max(d * frame.pixel * 4.0, 1e-3));
            vec3 q = vec3(frame.eye + vPos.xy, vPos.z + frame.camZ);
            float p1 = textureLod(sampler2D(noises, REPEAT), vec2(q.x + 0.5 * q.z, q.y + 0.6 * q.z) / 72.0, max(lod + 1.8, 0.0)).r, p2 = textureLod(sampler2D(noises, REPEAT), vec2(q.y - 0.7 * q.z, 1.1 * q.z + 0.35 * q.x) / 31.0, max(lod + 3.0, 0.0)).r;
            float clump = clamp(0.5 + 2.1 * (0.55 * p1 + 0.45 * p2 - 0.5), 0.0, 1.0), rim = 1.0 - abs(dot(n, v));
            if (much * (rim * 1.05 + 0.20) * (1.25 - clump) > 0.56) b.a = 0.0;
            b.rgb *= mix(1.0, 0.40 + 1.20 * clump, much), s.b *= mix(1.0, 0.45 + 0.55 * smoothstep(0.15, 0.60, clump), much);
            n = normalize(n + much * vec3(p1 - 0.5, p2 - 0.5, 0.6 * (p1 - p2)) * 1.3);
        }
        s.a = 1.0, s.g = 0.0;
        b.rgb = mix(b.rgb, dot(b.rgb, vec3(0.3, 0.6, 0.1)) * vec3(1.04, 1.06, 0.62), 0.45) * 0.88;          // summer's end: less yellow in the green
    }
    if (b.a < 0.5) discard;
    gl_SampleMask[0] = seen;
#endif
    float mask = kind == HOUSE ? vTone.a : s.a;
    vec3 c = b.rgb * (kind < 2u && !man ? mix(vec3(1.0), vTone.rgb, mask) : man ? vTone.rgb * 1.5 : vTone.rgb);         // men share one picture: cloth takes its colour from the vertex
    c = mix(c, dyed(c, unpackUnorm4x8(vWhat.z)), mask);
    // The game's picture is brighter than the light they are painted in. Men and things are lifted out of the ground a little as they
    // grow small, or they would be dark specks from 250 m on; near by they have the colours of their cloth and paint.
    float small_ = smoothstep(50.0, 320.0, length(vPos));
    c = dyed(c, unpackUnorm4x8(vWhat.y)) * (kind == TREE ? 1.25 : kind == HOUSE ? 0.85 : kind < 2u ? mix(0.78, 1.55, small_) : mix(0.62, 0.95, small_));
    float rough = clamp(s.r, 0.08, 1.0), metal = s.g, corner = s.b;
    float dirt = float(vWhat.x >> 16 & 0xfu) / 15.0;
    if (dirt > 0.0 && (kind == 2u || kind == 3u)) {         // dust and mud of the road: from below, on what faces up, and in the corners
        float lies = dirt * clamp(0.95 * smoothstep(1.5, 0.1, vTone.a) + 0.35 * smoothstep(0.4, 1.0, n.z) + 0.7 * (1.0 - corner), 0.0, 1.0) * 0.8;
        c = mix(c, mix(vec3(0.155, 0.125, 0.080), vec3(0.055, 0.040, 0.026), frame.wet), lies), rough = mix(rough, 0.95, lies), metal *= 1.0 - lies;
    }
    float burnt = float(vWhat.x >> 8 & 0xffu) / 255.0;
    if (burnt > 0.0) {                                      // soot, and rust where the fire took the paint
        float k = smoothstep(0.35, 0.75, corner * 0.6 + rough * 0.4);
        if (kind == HOUSE) c = mix(c, c * 0.16 + vec3(0.004), burnt * (0.65 + 0.35 * k));       // walls keep their colour under the soot
        else c = mix(c, mix(vec3(0.012, 0.011, 0.010), vec3(0.085, 0.045, 0.028), k * 0.7), burnt * 0.93);
        rough = mix(rough, 0.95, burnt), metal *= 1.0 - burnt;
    }
    // What is wet is darker and shines; snow lies on what faces up.
    c *= 1.0 - 0.28 * frame.wet * (1.0 - metal), rough = mix(rough, rough * 0.55, frame.wet);
    if (frame.snow > 0.3) {
        float lies = smoothstep(0.45, 0.85, n.z) * smoothstep(0.3, 6.0, frame.snow) * (kind < 2u ? 0.0 : kind == TREE ? 0.65 * boughs : 0.85);
        c = mix(c, vec3(0.80, 0.83, 0.88), lies), rough = mix(rough, 0.9, lies), metal *= 1.0 - lies;
    }

    // The same light as shaders/things.frag, and what a surface throws back of it.
    float reached = cloudShade(vPos) * sunlight(vPos, n, frame.shadeTexel, frame.shade * (kind == TREE ? 0.65 : 0.85));
    float nl = dot(n, frame.sun), lit = max(kind == TREE ? nl * 0.66 + 0.34 : nl * 0.8 + 0.2, 0.0) * reached * mix(1.0, corner, 0.45);
    vec3 bright = vec3(lit);
    if (man) {                                              // light goes a little way into skin and comes out red; wool lies in its own shade, and its hair shines against the light
        vec3 deep = skin * vec3(0.24, 0.18, 0.15) + (1.0 - skin) * 0.10;
        bright = max((nl + deep) / (1.0 + deep), vec3(0.0)) * reached;
    }
    vec3 col = c * (1.0 - metal) * (frame.sunlit * bright + frame.skylit * (0.55 + 0.45 * n.z) * corner);
    // vWhat.w of a ship: Instance::pose2, the lights thrown on her in the dark; 0 by day, and then nothing is done here.
    if (kind == SHIP && vWhat.w != 0u) for (int i = 0; i < 2; ++i) {
        vec4 t = thrown(i == 0 ? vWhat.w & 0xffffu : vWhat.w >> 16);
        float falls = max(dot(n, t.xyz), 0.0) * corner * t.w;
        col += (c * (1.0 - metal) + 0.04 * pow(max(dot(n, normalize(v + t.xyz)), 0.0), 24.0)) * (i == 0 ? vec3(1.75, 1.85, 1.90) : vec3(0.95, 0.86, 0.66)) * falls;
    }
    vec3 h = normalize(v + frame.sun), f0 = mix(vec3(0.035), c, metal);
    float nh = max(dot(n, h), 0.0), nv = max(dot(n, v), 0.05), a2 = pow(rough, 4.0), d = nh * nh * (a2 - 1.0) + 1.0, l = max(nl, 0.0);
    vec3 f = f0 + (1.0 - f0) * pow(max(1.0 - max(dot(h, v), 0.0), 0.0), 5.0);
    float g = 0.25 / (mix(l, 1.0, a2 * 0.5 + 0.25) * mix(nv, 1.0, a2 * 0.5 + 0.25));
    col += frame.sunlit * reached * l * f * min(a2 / (d * d) * g, 4.0);
    vec3 mirror = reflect(-v, n);
    vec3 above = mix(frame.skylit * 1.1, mix(frame.horizon, frame.zenith, 0.5 * max(mirror.z, 0.0)), 0.7 - 0.7 * rough) * mix(0.35, 1.0, smoothstep(-0.3, 0.3, mirror.z));
    if (man) above *= 1.0 - 0.6 * smoothstep(0.50, 0.75, rough);         // cloth, skin and worn leather give hardly anything of the sky back
    if (kind != TREE) col += above * (f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(max(1.0 - nv, 0.0), 5.0)) * corner * 0.8;
#ifdef CUT
    if (kind == TREE) col += c * vec3(0.34, 0.36, 0.14) * pow(max(dot(-v, frame.sun), 0.0), 3.0) * lit;     // sun through leaves
#endif
    // Whoever fights here stands out a little from what he stands on: the sky's light along his upper edge.
    if (kind < HOUSE) col += (frame.skylit * 0.62 + frame.sunlit * 0.10 * reached) * square(1.0 - nv) * smoothstep(-0.25, 0.55, n.z) * mix(man ? 0.12 : 0.55, 1.35, small_);
    if (man) col += c * wool * (frame.skylit * 0.2 + frame.sunlit * (0.08 + 0.35 * max(-dot(v, frame.sun), 0.0)) * reached) * pow(1.0 - nv, 3.0);
    outColour = vec4(haze(col, vPos, kind >= HOUSE ? 1.0 : 0.45), 1.0);
}
