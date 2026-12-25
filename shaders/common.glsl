// What every shader has. One source serves Vulkan and WebGPU (docs/webgpu.md), so: no addresses, no 64-bit numbers; buffers are std430,
// set 1, bound whole, and gl_InstanceIndex and gl_VertexIndex count from their start; a packed vec3 in them is a V3.
#extension GL_EXT_samplerless_texture_functions : require

// Positions in shaders are metres from the camera: x east, y north, z up.
layout(set = 0, binding = 0, std140) uniform Frame {        // matches FrameData in src/render/terrain.hpp
    mat4 viewProj;
    mat4 invViewProj;
    vec3 sun; float time;
    vec2 screen; float pixel; float dist;       // radians per pixel; distance from the camera to what it looks at
    float camZ; float exag; float fog; float tint;
    float reach13; float shade; float shadeTexel; float margin;    // (margin 1: the map ends in the frame of margin.glsl, 0: whoever draws the world beyond it) how far trees are drawn; shadow strength and texel, metres
    mat4 sunView;                               // into the shadow map
    vec3 sunlit; float snow;                    // colour of direct light, sun or moon; cm of snow where the camera looks
    vec3 skylit; float wet;                     // colour of light from the sky; how wet everything is, 0..1
    vec3 zenith; float cloud;                   // the sky overhead; share of it under low cloud
    vec3 horizon; float rain;                   // the sky and haze far off; mm an hour, below 0 for snow
    vec2 eye, drift;                            // where the camera is, metres, going round every 65,536; how far the clouds have gone
    float season;                               // the month and how far it has gone: 8.5 is the middle of August
    float mist, mistZ, mistDeep;                // how much of it one looks through from straight above; height of its floor from the camera; metres in which it thins to a third
    vec4 earth[3];                              // the sheets of dug ground: their middle from the camera; metres from there that are in order; metres along one
    vec2 wind;                                  // metres a second, towards the east and north
    vec2 night;                                 // how dark it is, 0 by day; how much of the light in houses and streets burns at this hour
    vec4 globe;                                 // how much of the chart's own land is still to be seen over the globe; 1: the globe is there, 2: the picture goes beyond the chart, which ends in it; the finest level its pictures have; 1: the land is a ball, not a plane
    vec4 sheet;                                 // degrees: how far south Europe's chart goes, and its western edge there; the number of the chart that is drawn; how evergreen the woods are where the camera looks
} frame;
// To be joined with a texture where it is read: texture(sampler2D(atlas, SMOOTH), uv).
layout(set = 0, binding = 1) uniform sampler NEAREST;
layout(set = 0, binding = 2) uniform sampler SMOOTH;
layout(set = 0, binding = 3) uniform sampler REPEAT;        // and between mip levels
layout(set = 0, binding = 4) uniform samplerShadow COMPARED;    // of depths: 1 where the point is no deeper
layout(set = 0, binding = 5) uniform sampler SLANTED;       // REPEAT, sharp at low angles too

// A few numbers for each draw, at most 64 bytes (Gpu::constants): CONSTANTS { vec2 origin; float size; };
#ifdef WEB
#define CONSTANTS layout(set = 0, binding = 6, std140) uniform Constants
#else
#define CONSTANTS layout(push_constant, std430) uniform Constants
#endif

// WebGPU's screen has y going up where Vulkan's goes down: there every vertex shader's main() is called by this one.
#if defined(WEB) && defined(VERTEX)
void place();
void main() { place(); gl_Position.y = -gl_Position.y; }
#define main place
#endif

struct V3 { float x, y, z; };                   // 12 bytes, where a vec3 would start at a multiple of 16
vec3 v3(V3 v) { return vec3(v.x, v.y, v.z); }

const float ROOT = 8192000.0;
// The charts lie side by side on one table of metres (map::kTable): where the one that is drawn begins, and where its square's middle is.
#define EAST ivec2(int(frame.sheet.z) * 32768000, 0)
#define MAP_ORIGIN (ivec2(-4096000, -3686400) + EAST)

uint hash(ivec2 p, uint s) {
    uint h = uint(p.x) * 0x8da6b343u ^ uint(p.y) * 0xd8163841u ^ s * 0xcb1ab31fu;
    h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; h *= 0x297a2d39u;
    return h ^ (h >> 15);
}
float unit(uint h) { return float(h >> 8) * (1.0 / 16777216.0); }
int floorDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }

float square(float x) { return x * x; }          // pow() of what is below zero is not a number, on some cards
vec3 srgb(vec3 c) { return c * c * (0.715 + 0.285 * c); }          // pow(c, 2.2) to a hundredth, for a third of its price
vec3 skyColour(vec3 d) {
    vec3 c = mix(frame.horizon, frame.zenith, pow(max(d.z, 0.0), 0.5));
    float s = max(dot(d, frame.sun), 0.0), clear = 1.0 - frame.cloud;
    // A low sun sets its side of the horizon on fire; the other stays cold.
    float low = 1.0 - smoothstep(0.10, 0.42, frame.sun.z), side = max(dot(d.xy, frame.sun.xy) / max(length(d.xy) * length(frame.sun.xy), 1e-4) * 0.5 + 0.5, 0.0);      // never a hair below 0: pow() of that is no number, and was a line of black dots opposite the sun
    c += frame.sunlit * clear * low * (0.62 * pow(side, 7.0) * exp(-max(d.z, 0.0) * 6.5) + 0.35 * pow(s, 40.0));
    return c + frame.sunlit * clear * (0.10 * pow(s, 8.0) + mix(4.5, 2.6, low) * smoothstep(0.9995, 0.9999, s));
}
// Shadows of clouds passing over the land: 1 in the sun.
float cloudKnot(ivec2 q) { q &= 31; return fract(sin(float(q.x + q.y * 32) * 12.9898 + 1.7) * 43758.547); }        // 32 knots of 2,048 m go round in 65,536 m. Not hash(): eight of these for every pixel, and that is slow at whole numbers
float cloudNoise(vec2 p) {
    ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(cloudKnot(i), cloudKnot(i + ivec2(1, 0)), f.x), mix(cloudKnot(i + ivec2(0, 1)), cloudKnot(i + ivec2(1, 1)), f.x), f.y);
}
float cloudShade(vec3 pos) {
    if (frame.cloud < 0.04 || frame.cloud > 0.97) return 1.0;       // under a closed cover the light is dim everywhere already
    vec2 p = (frame.eye + pos.xy - frame.drift) / 2048.0;
    float n = 0.62 * cloudNoise(p) + 0.38 * cloudNoise(p * 2.0 + 7.0);      // (the second octave repeats too: 64 knots of 1,024 m)
    float edge = 0.78 - 0.56 * frame.cloud;
    return 1.0 - 0.62 * smoothstep(edge, edge + 0.10, n) * smoothstep(30000.0, 12000.0, length(pos));
}
// Mist fills the hollows and thins out upwards. What counts is how much of it lies between the eye and a point, so it is thin
// from straight above and thick towards the horizon, tree tops stand out of it a little, and it has no edges. In banks that
// drift with the wind. Lit by the hour. `share`: less of it over what the player must see.
vec3 mistOver(vec3 colour, vec3 pos, float d, float share) {
    float a = max(pos.z - frame.mistZ, 0.0) / frame.mistDeep, b = max(-frame.mistZ, 0.0) / frame.mistDeep, dz = abs(a - b);
    float column = dz < 0.02 ? exp(-a) * d / frame.mistDeep : (exp(-min(a, b)) - exp(-max(a, b))) * d / (dz * frame.mistDeep);
    vec2 q = frame.eye - frame.drift * 0.25 + pos.xy * (1.0 - 0.6 / max(dz, 1.2));         // where the ray is half way through it
    float n = cloudNoise(q / 512.0) * 0.45 + cloudNoise(q / 256.0 + 3.0) * 0.33 + cloudNoise(q / 128.0 + 11.0) * 0.22;
    float much = frame.mist * column * (0.18 + 1.9 * smoothstep(0.28, 0.78, n));
    float through = exp(-share * min(much, d / 340.0));         // with 900 m of sight, what is near stays plain in the thickest bank
    vec3 lit = frame.skylit * 1.05 + frame.sunlit * (0.26 + 0.35 * pow(max(dot(pos / d, frame.sun), 0.0), 4.0));
    return mix(lit, colour, max(through, 0.08));
}
vec3 haze(vec3 colour, vec3 pos, float d, float share) {           // d: how far that is
    if (frame.mist > 0.0) colour = mistOver(colour, pos, d, share);
    float f = 1.0 - exp(-d / frame.fog);
    return mix(colour, skyColour(normalize(vec3(pos.xy / d, max(pos.z / d, 0.0) + 0.02))) * 0.9, f);
}
vec3 haze(vec3 colour, vec3 pos, float share) { return haze(colour, pos, length(pos), share); }
vec3 haze(vec3 colour, vec3 pos) { return haze(colour, pos, length(pos), 1.0); }
// 0 when the trees are bare, 1 in full leaf; and how far they have turned in autumn. Central Europe; ours.
// frame.sheet.w: how far to the south of Asia the camera is, where the woods never lose their leaves.
float leaves(float m) { return max(m < 7.0 ? smoothstep(4.3, 5.3, m) : 1.0 - smoothstep(10.6, 11.5, m), frame.sheet.w); }
float turned(float m) { return smoothstep(9.6, 10.7, m) * (1.0 - frame.sheet.w); }
