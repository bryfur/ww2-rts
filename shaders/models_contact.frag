#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec2 vAt;
layout(location = 2) flat in vec2 vCore;
layout(location = 3) flat in float vMuch;
layout(location = 0) out vec4 outColour;
void main() {
    vec2 d = 1.0 - smoothstep(vCore, vec2(1.0), abs(vAt));
    float far = smoothstep(420.0, 250.0, length(vPos));
    outColour = vec4(0.0, 0.0, 0.0, 0.62 * vMuch * d.x * d.y * far);
}
