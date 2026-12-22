#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The shadow of what has holes: leaves.
layout(set = 3, binding = 0) uniform texture2DArray base;
layout(set = 3, binding = 1) uniform texture2DArray surface;
layout(location = 2) in vec3 vUv;
layout(location = 4) flat in uvec4 vWhat;
const uint TREE = 6u;
void main() {
    float a = texture(sampler2DArray(base, SLANTED), vec3(vUv.xy, max(vUv.z, 0.0))).a;
    if (vUv.z < 0.0) return;                                // no textures yet: whole
    if ((vWhat.x & 0xffu) == TREE) {
        vec4 s = texture(sampler2DArray(surface, SLANTED), vUv);
        float ahead = fract(float(vWhat.y & 0xffu) / 255.0 * 11.7) - 0.5;         // as in models_light.glsl
        if (s.g > 0.004 && s.g < 1.02 - 1.02 * leaves(frame.season + 0.45 * ahead)) a = s.a * 1.6;
    }
    if (a < 0.5) discard;
}
