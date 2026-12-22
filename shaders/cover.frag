#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec4 vColour;
layout(location = 0) out vec4 outColour;
void main() {                                                       // lit like the ground it stands on (terrain.frag), so that it belongs to it
    float lit = clamp(frame.sun.z / 0.2, 0.0, 1.0) * sunlight(vPos, vec3(0, 0, 1), frame.shadeTexel, frame.shade) * cloudShade(vPos);
    vec3 light = frame.sunlit * vec3(0.62, 0.64, 0.69) * lit * vColour.a + frame.skylit * (0.6 + 0.4 * min(vColour.a, 1.2));
    outColour = vec4(haze(vColour.rgb * light, vPos), 1.0);
}
