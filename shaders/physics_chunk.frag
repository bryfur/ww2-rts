#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec3 vLocal;
layout(location = 2) flat in vec4 vColour;
layout(location = 0) out vec4 outColour;
void main() {
    vec3 n = normalize(cross(dFdx(vPos), dFdy(vPos)));
    if (dot(n, vPos) > 0.0) n = -n;                             // towards the eye
    float lit = max(dot(n, frame.sun) * 0.8 + 0.2, 0.0) * sunlight(vPos, n, frame.shadeTexel, frame.shade * 0.85) * cloudShade(vPos);
    vec3 c = srgb(vColour.rgb) * (0.86 + 0.14 * step(0.0, vLocal.x * vLocal.y));
    outColour = vec4(haze(c * (frame.sunlit * lit + frame.skylit * (0.6 + 0.4 * n.z)), vPos), 1.0);
}
