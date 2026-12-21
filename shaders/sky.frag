#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; };
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColour;
void main() {
    vec4 p = frame.invViewProj * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
    outColour = vec4(skyColour(normalize(p.xyz / p.w), frame.sun) * 0.9, 1.0);
}
