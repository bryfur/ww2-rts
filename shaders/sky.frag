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
    if (frame.globe.w > 0.0) {                     // round the ball it is dark; the air glows a little beyond its edge
        vec4 m = frame.invViewProj * vec4(0.0, 0.0, 1.0, 1.0);
        vec3 mid = normalize(m.xyz / m.w) * frame.dist - vec3(0.0, 0.0, 6371007.0);
        float along = dot(mid, d), off = sqrt(max(dot(mid, mid) - along * along, 0.0)) / 6371007.0 - 1.0;
        vec3 side = normalize(d * along - mid);
        float day = clamp(0.35 + 0.75 * dot(side, normalize(vec3(-0.42, 0.50, 0.86))), 0.05, 1.0);
        vec3 dark = srgb(mix(vec3(0.175, 0.195, 0.220), vec3(0.085, 0.095, 0.110), smoothstep(0.0, 1.0, off)));
        dark += srgb(vec3(0.46, 0.60, 0.72)) * day * (0.42 * exp(-max(off, 0.0) * 70.0) + 0.045 * exp(-max(off, 0.0) * 10.0));
        c = mix(c, dark, smoothstep(0.0, 0.6, frame.globe.w));
    }
    outColour = vec4(c, 1.0);
}
