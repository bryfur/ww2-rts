// The land's textures (Terrain::land()), and the shadow map among them. After common.glsl.
layout(set = 2, binding = 0) uniform texture2DArray heights;
#ifdef SHADOW
layout(set = 2, binding = 1) uniform texture2DArray digs;
#else
layout(set = 2, binding = 1) uniform utexture2DArray covers;
layout(set = 2, binding = 2) uniform texture2DArray lines;
layout(set = 2, binding = 3) uniform utexture2D owners;
layout(set = 2, binding = 4) uniform texture2D noises;              // 256 knots a side, repeating, with mips
layout(set = 2, binding = 5) uniform texture2D shadows;
layout(set = 2, binding = 6) uniform utexture2DArray marks;         // the nearest road: class | surface << 3 | bridge << 6; half width in 1/8 m
layout(set = 2, binding = 7) uniform utexture2D lands;              // map::Look: building style | field layout << 3 | hedges << 5, or Asia's farming with 128; conifer share
layout(set = 2, binding = 8) uniform texture2D skies;               // by 256 km squares: snow (cm / 60), mud, frost (cm / 40), rain
layout(set = 2, binding = 9) uniform texture2DArray digs;           // physics::Earth: height from the map's, 1/16 of 0..1 is a metre, 1/2 none
layout(set = 2, binding = 10) uniform texture2DArray soils;         // bare, soot
#endif

// What was dug or blown out of the ground.
vec2 digAt(vec2 pos, int l) { return fract((frame.eye + pos) / frame.earth[l].w); }
float dugBy(vec2 pos) {                                             // metres
    for (int l = 0; l < 2; ++l) {
        vec2 q = abs(pos - frame.earth[l].xy);
        if (max(q.x, q.y) < frame.earth[l].z) return textureLod(sampler2DArray(digs, REPEAT), vec3(digAt(pos, l), l), 0.0).r * 15.99976 - 8.0;
    }
    return 0.0;
}

#ifndef SHADOW
float bareBy(vec2 pos) {                                            // 0: as the map has it; 1: nothing but fresh earth
    for (int l = 0; l < 3; ++l) {
        vec2 q = abs(pos - frame.earth[l].xy);
        if (max(q.x, q.y) < frame.earth[l].z) return textureLod(sampler2DArray(soils, REPEAT), vec3(digAt(pos, l), l), 0.0).r;
    }
    return 0.0;
}
// How much sun reaches a point: 1 in the open, 0 in shadow.
float sunlight(vec3 pos, vec3 n, float texel, float strength) {
    if (strength <= 0.0) return 1.0;
    vec3 p = (frame.sunView * vec4(pos + n * texel * 1.6, 1.0)).xyz;
    vec2 uv = p.xy * 0.5 + 0.5;
    float edge = max(abs(p.x), abs(p.y));
    if (edge > 0.98 || p.z > 1.0) return 1.0;
    vec2 e = 0.75 / vec2(textureSize(shadows, 0));
    float s = 0.0;
    for (int i = 0; i < 4; ++i) s += texture(sampler2DShadow(shadows, COMPARED), vec3(uv + e * vec2((i & 1) * 2 - 1, (i >> 1) * 2 - 1), p.z));
    return mix(1.0, s * 0.25, strength * smoothstep(0.98, 0.85, edge));
}
float sunlightFar(vec3 pos, float texel, float strength) {          // the same with one reading, where a pixel is as wide as the shade's
    if (strength <= 0.0) return 1.0;
    vec3 p = (frame.sunView * vec4(pos.xy, pos.z + texel * 1.6, 1.0)).xyz;
    float edge = max(abs(p.x), abs(p.y));
    if (edge > 0.98 || p.z > 1.0) return 1.0;
    return mix(1.0, textureLod(sampler2DShadow(shadows, COMPARED), vec3(p.xy * 0.5 + 0.5, p.z), 0.0), strength * smoothstep(0.98, 0.85, edge));
}
#endif
