#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "margin.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColour;
void main() {
    vec4 p = frame.invViewProj * vec4(vUv * 2.0 - 1.0, 1.0, 1.0);
    vec3 d = normalize(p.xyz / p.w), c = skyColour(d) * 0.9;
    float chart = smoothstep(30000.0, 120000.0, frame.camZ) * step(d.z, -0.004) * frame.margin;       // below the horizon, beyond the last tile: the paper the map lies on
    if (chart > 0.0) c = mix(c, haze(barePaper(), d * (frame.camZ / -min(d.z, -0.004))), chart);
    outColour = vec4(c, 1.0);
}
