#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; };
layout(set = 0, binding = 6) uniform sampler2DShadow shadows;
layout(location = 0) in vec3 vColour;
layout(location = 1) in vec3 vPos;
layout(location = 2) in vec3 vNormal;
layout(location = 3) in vec3 vWall;
layout(location = 0) out vec4 outColour;
void main() {
    vec3 n = normalize(vNormal), base = srgb(vColour);
    float foot = length(vPos) * frame.pixel, shine = 0.0;
    int m = int(vWall.x + 0.5);
    if (m == 1) {                                                       // windows, a storey every 3 m
        float fine = 1.0 - smoothstep(0.25, 0.8, foot);
        vec2 q = vec2(vWall.y / 2.3 + 0.5, (vWall.z - 0.5) / 3.0), f = fract(q);
        vec2 e = smoothstep(vec2(0.0), vec2(max(foot, 0.02)) / vec2(2.3, 3.0) * 1.4, vec2(0.22, 0.27) - abs(f - vec2(0.5, 0.52)));
        float glass = e.x * e.y * step(0.0, vWall.z - 0.5);
        base = mix(base, vec3(0.035, 0.045, 0.055), glass * fine * 0.88);
        base *= 1.0 - 0.10 * glass * (1.0 - fine);
        shine = glass * fine;
    } else if (m == 2) base *= 1.0 - 0.14 * (1.0 - smoothstep(0.08, 0.3, foot)) * step(0.55, fract(vWall.z / 0.34));        // rows of tiles
    else if (m == 4) base *= 1.0 - 0.22 * (1.0 - smoothstep(0.05, 0.2, foot)) * step(0.82, fract(vWall.y / 0.3));             // boards
    float lit = max(dot(n, frame.sun) * 0.8 + 0.2, 0.0);
    lit *= sunlight(shadows, frame.sunView, vPos, n, frame.shadeTexel, frame.shade * 0.85);
    vec3 c = base * (vec3(1.35, 1.22, 1.0) * lit + vec3(0.32, 0.38, 0.46) * (0.55 + 0.45 * n.z));
    if (m == 0) c += base * vec3(0.55, 0.60, 0.15) * pow(max(dot(normalize(vPos), frame.sun), 0.0), 3.0) * lit;                // sun through leaves
    if (shine > 0.0) c += 0.25 * shine * skyColour(reflect(normalize(vPos), n), frame.sun) * 0.4;
    outColour = vec4(haze(c, vPos, frame.fog, frame.sun), 1.0);
}
