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
vec3 skyColour(vec3 d, vec3 sun) {
    float up = max(d.z, 0.0);
    vec3 c = mix(vec3(0.62, 0.70, 0.78), vec3(0.17, 0.33, 0.62), pow(up, 0.5));
    float s = max(dot(d, sun), 0.0);
    return c + vec3(1.0, 0.75, 0.45) * (0.12 * pow(s, 8.0) + 6.0 * smoothstep(0.9995, 0.9999, s));
}
vec3 haze(vec3 colour, vec3 pos, float fog, vec3 sun) {
    float d = length(pos);
    float f = 1.0 - exp(-d / fog);
    return mix(colour, skyColour(normalize(vec3(pos.xy, max(pos.z, 0.0) + d * 0.02)), sun) * 0.9, f);
}
