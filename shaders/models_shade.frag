#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "models.glsl"
// The shadow of what has holes: leaves.
layout(set = 1, binding = 0) uniform sampler2DArray base;
layout(set = 1, binding = 1) uniform sampler2DArray surface;
layout(location = 2) in vec3 vUv;
layout(location = 4) flat in uint vWho;
void main() {
    float a = texture(base, vUv).a;
    Instance i = instances.i[vWho];
    if (tables.shapes.s[i.model].kind == TREE) {
        vec4 s = texture(surface, vUv);
        if (s.g > 0.004 && s.g < 1.02 - 1.02 * leaves(frame.season + 0.25 * (float(i.tint & 0xffu) / 255.0 - 0.5))) a = s.a;
    }
    if (a < 0.5) discard;
}
