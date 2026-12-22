#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
#extension GL_EXT_shader_explicit_arithmetic_types_int8 : require
#extension GL_EXT_shader_explicit_arithmetic_types_int16 : require

// Positions in shaders are metres from the camera: x east, y north, z up.
layout(buffer_reference, scalar) readonly buffer Countries { vec4 colour[]; };
layout(buffer_reference, scalar) readonly buffer Frame {
    mat4 viewProj;
    mat4 invViewProj;
    vec3 sun; float time;
    vec2 screen; float pixel; float dist;       // radians per pixel; distance from the camera to what it looks at
    float camZ; float exag; float fog; float tint;
    float reach13; float shade; float shadeTexel; float pad;    // how far trees are drawn; shadow strength and texel, metres
    mat4 sunView;                               // into the shadow map
    vec3 sunlit; float snow;                    // colour of direct light, sun or moon; cm of snow where the camera looks
    vec3 skylit; float wet;                     // colour of light from the sky; how wet everything is, 0..1
    vec3 zenith; float cloud;                   // the sky overhead; share of it under low cloud
    vec3 horizon; float rain;                   // the sky and haze far off; mm an hour, below 0 for snow
    vec2 eye, drift;                            // where the camera is, metres, going round every 65,536; how far the clouds have gone
    float season;                               // the month and how far it has gone: 8.5 is the middle of August
    float mist, mistZ, mistDeep;                // how much of it one looks through from straight above; height of its floor from the camera; metres in which it thins to a third
    Countries countries;
};
struct Tile {
    vec2 origin; float size; float reach;       // south-west corner from the camera; distance where the level ends
    ivec2 world;                                // south-west corner on the map, metres
    uint layer, parentLayer;
    vec2 parentOffset; float fade; uint level;
};
layout(buffer_reference, scalar) readonly buffer Tiles { Tile t[]; };

const float ROOT = 8192000.0;
const ivec2 MAP_ORIGIN = ivec2(-4096000, -3686400);

uint hash(ivec2 p, uint s) {
    uint h = uint(p.x) * 0x8da6b343u ^ uint(p.y) * 0xd8163841u ^ s * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u;
    return h ^ (h >> 15);
}
float unit(uint h) { return float(h >> 8) * (1.0 / 16777216.0); }
int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

// How much sun reaches a point: 1 in the open, 0 in shadow.
float sunlight(sampler2DShadow map, mat4 sunView, vec3 pos, vec3 n, float texel, float strength) {
    if (strength <= 0.0) return 1.0;
    vec3 p = (sunView * vec4(pos + n * texel * 1.6, 1.0)).xyz;
    vec2 uv = p.xy * 0.5 + 0.5;
    float edge = max(abs(p.x), abs(p.y));
    if (edge > 0.98 || p.z > 1.0) return 1.0;
    vec2 e = 0.75 / vec2(textureSize(map, 0));
    float s = 0.0;
    for (int i = 0; i < 4; ++i) s += texture(map, vec3(uv + e * vec2((i & 1) * 2 - 1, (i >> 1) * 2 - 1), p.z));
    return mix(1.0, s * 0.25, strength * smoothstep(0.98, 0.85, edge));
}
vec3 srgb(vec3 c) { return pow(c, vec3(2.2)); }
vec3 skyColour(vec3 d, Frame frame) {
    vec3 c = mix(frame.horizon, frame.zenith, pow(max(d.z, 0.0), 0.5));
    float s = max(dot(d, frame.sun), 0.0), clear = 1.0 - frame.cloud;
    return c + frame.sunlit * clear * (0.10 * pow(s, 8.0) + 4.5 * smoothstep(0.9995, 0.9999, s));
}
// Shadows of clouds passing over the land: 1 in the sun.
float cloudKnot(ivec2 q) { return unit(hash(q & 31, 88u)); }        // 32 knots of 2,048 m go round in 65,536 m
float cloudNoise(vec2 p) {
    ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(cloudKnot(i), cloudKnot(i + ivec2(1, 0)), f.x), mix(cloudKnot(i + ivec2(0, 1)), cloudKnot(i + ivec2(1, 1)), f.x), f.y);
}
float cloudShade(Frame frame, vec3 pos) {
    if (frame.cloud < 0.04 || frame.cloud > 0.97) return 1.0;       // under a closed cover the light is dim everywhere already
    vec2 p = (frame.eye + pos.xy - frame.drift) / 2048.0;
    float n = 0.62 * cloudNoise(p) + 0.38 * cloudNoise(p * 2.0 + 7.0);      // (the second octave repeats too: 64 knots of 1,024 m)
    float edge = 0.78 - 0.56 * frame.cloud;
    return 1.0 - 0.62 * smoothstep(edge, edge + 0.10, n) * smoothstep(30000.0, 12000.0, length(pos));
}
// Mist fills the hollows and thins out upwards. What counts is how much of it lies between the eye and a point, so it is thin
// from straight above and thick towards the horizon, tree tops stand out of it a little, and it has no edges. In banks that
// drift with the wind. Lit by the hour. `share`: less of it over what the player must see.
vec3 mistOver(vec3 colour, vec3 pos, Frame frame, float d, float share) {
    float a = max(pos.z - frame.mistZ, 0.0) / frame.mistDeep, b = max(-frame.mistZ, 0.0) / frame.mistDeep, dz = abs(a - b);
    float column = dz < 0.02 ? exp(-a) * d / frame.mistDeep : (exp(-min(a, b)) - exp(-max(a, b))) * d / (dz * frame.mistDeep);
    vec2 q = frame.eye - frame.drift * 0.25 + pos.xy * (1.0 - 0.6 / max(dz, 1.2));         // where the ray is half way through it
    float n = cloudNoise(q / 512.0) * 0.45 + cloudNoise(q / 256.0 + 3.0) * 0.33 + cloudNoise(q / 128.0 + 11.0) * 0.22;
    float much = frame.mist * column * (0.18 + 1.9 * smoothstep(0.28, 0.78, n));
    float through = exp(-share * min(much, d / 340.0));         // with 900 m of sight, what is near stays plain in the thickest bank
    vec3 lit = frame.skylit * 1.05 + frame.sunlit * (0.26 + 0.35 * pow(max(dot(pos / d, frame.sun), 0.0), 4.0));
    return mix(lit, colour, max(through, 0.08));
}
vec3 haze(vec3 colour, vec3 pos, Frame frame, float share) {
    float d = length(pos);
    if (frame.mist > 0.0) colour = mistOver(colour, pos, frame, d, share);
    float f = 1.0 - exp(-d / frame.fog);
    return mix(colour, skyColour(normalize(vec3(pos.xy, max(pos.z, 0.0) + d * 0.02)), frame) * 0.9, f);
}
vec3 haze(vec3 colour, vec3 pos, Frame frame) { return haze(colour, pos, frame, 1.0); }
// 0 when the trees are bare, 1 in full leaf; and how far they have turned in autumn. Central Europe; ours.
float leaves(float m) { return m < 7.0 ? smoothstep(4.3, 5.3, m) : 1.0 - smoothstep(10.6, 11.5, m); }
float turned(float m) { return smoothstep(9.6, 10.7, m); }
