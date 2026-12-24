#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in float vAcross;
layout(location = 1) flat in float vHalf;
layout(location = 2) flat in vec4 vColour;
layout(location = 0) out vec4 outColour;
void main() {
    float a = vColour.a * (1.0 - smoothstep(vHalf - 0.45, vHalf + 0.65, abs(vAcross)));
    outColour = vec4(vColour.rgb * a, a);
}
