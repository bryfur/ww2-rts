#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 2, binding = 0) uniform texture2D hdr;
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColour;
vec3 tone(vec3 x) { x *= 1.12; return clamp((x * (2.2 * x + 0.10)) / (x * (2.0 * x + 0.72) + 0.12), 0.0, 1.0); }
void main() {
    vec3 c = tone(texture(sampler2D(hdr, SMOOTH), vUv).rgb);
    vec2 v = vUv - 0.5;
    outColour = vec4(c * (1.0 - 0.28 * dot(v, v)), 1.0);
}
