#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; };
layout(set = 0, binding = 6) uniform sampler2DShadow shadows;
layout(location = 0) in vec3 vColour;
layout(location = 1) in vec3 vPos;
layout(location = 2) in vec3 vNormal;
layout(location = 3) in vec4 vWall;
layout(location = 0) out vec4 outColour;
float knot(ivec3 q) { return unit(hash(q.xy + q.z * 113, 77u)); }
float lumps(vec3 p) {                                                   // smooth noise 0..1, one knot a unit
    ivec3 i = ivec3(floor(p)); vec3 f = fract(p); f = f * f * (3.0 - 2.0 * f);
    vec4 a = vec4(knot(i), knot(i + ivec3(1,0,0)), knot(i + ivec3(0,1,0)), knot(i + ivec3(1,1,0)));
    vec4 b = vec4(knot(i + ivec3(0,0,1)), knot(i + ivec3(1,0,1)), knot(i + ivec3(0,1,1)), knot(i + ivec3(1,1,1)));
    a = mix(a, b, f.z);
    return mix(mix(a.x, a.y, f.x), mix(a.z, a.w, f.x), f.y);
}
void main() {
    vec3 n = normalize(vNormal), base = srgb(vColour);
    float foot = length(vPos) * frame.pixel, shine = 0.0;
    if (vWall.x > 99.5) {                                               // smoke: thinner towards its rim and with age, by dropping pixels
        float age = vWall.x - 100.0, rim = abs(dot(n, normalize(vPos)));
        float thick = smoothstep(0.05, 0.75, rim) * (1.0 - smoothstep(0.55, 1.0, age)) * (0.55 + 0.9 * lumps(vWall.yzw * 0.22)) * (1.0 + 1.6 * smoothstep(0.35, 0.0, age));
        if (thick < 0.12 + 0.88 * unit(hash(ivec2(gl_FragCoord.xy), 5u))) discard;
        float side = 0.62 + 0.38 * dot(n, frame.sun);
        outColour = vec4(haze(base * (frame.skylit * 1.2 + frame.sunlit * 0.6 * side), vPos, frame), 1.0);
        return;
    }
    int m = int(floor(vWall.x + 0.5));
    if (m == 0 && vWall.x > 0.03) {                                    // bare trees: twigs, not leaves
        float bare = vWall.x / 0.45, twig = lumps(vWall.yzw * vec3(5.0, 5.0, 2.2)) * 0.6 + lumps(vWall.yzw * vec3(11.0, 11.0, 5.0)) * 0.4;
        if (foot < 0.6 ? twig < bare * 0.60 : unit(hash(ivec2(gl_FragCoord.xy), 6u)) < bare * 0.62) discard;
    }
    if (m == 0 && foot < 0.5) {                                         // leaves: clumps light and dark, and a ragged outline
        float k = 1.0 - smoothstep(0.2, 0.5, foot), a = lumps(vWall.yzw * 1.5), b = lumps(vWall.yzw * 4.1);
        float rim = 1.0 - abs(dot(n, normalize(vPos)));
        if (k * (rim * 0.9 + 0.30) * (0.45 * a + 0.55 * b) > 0.40) discard;
        base *= mix(1.0, 0.55 + 0.9 * (0.55 * a + 0.45 * b), k);
        n = normalize(n + k * 0.7 * vec3(a - 0.5, b - 0.5, 0.35 * (a - b)));
    }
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
    if (m >= 12) {                                                      // track: across in y, along in z; 13 is laid in planks, at a level crossing
        float wide = max(foot, 0.01), side = abs(vWall.y), far = smoothstep(0.12, 0.35, foot);
        float tie = smoothstep(-wide, wide, 0.13 - abs(fract(vWall.z / 0.65) - 0.5) * 0.65) * smoothstep(-wide, wide, 1.27 - side);
        if (m == 13) base = srgb(vec3(.40, .34, .27)) * (1.0 - 0.2 * step(0.85, fract(vWall.y / 0.25)));
        else base = mix(base * (0.9 + 0.2 * lumps(vec3(vWall.yz * 6.0, 0.0)) * (1.0 - far)), srgb(vec3(.21, .17, .14)), mix(tie, 0.4 * step(side, 1.27), far) * 0.9);
        float iron = smoothstep(-wide, wide, 0.045 - abs(side - 0.75));
        base = mix(base, srgb(vec3(.47, .45, .43)), min(iron, 1.0) * min(1.0, 0.09 / wide));
        shine = iron * 0.25;
    }
    if (m == 6 && foot < 0.2) base *= 0.90 + 0.16 * lumps(vec3(vWall.y * 1.7, vWall.z * 3.1, 0.5)) * (1.0 - foot / 0.2) + 0.08 * foot / 0.2;      // courses of stone
    // Snow lies on roofs and boughs, and what is wet is darker.
    base *= 1.0 - 0.28 * frame.wet;
    if (frame.snow > 0.3 && (m != 0 || n.z > 0.0)) {
        float lies = smoothstep(m == 0 ? 0.25 : 0.35, m == 0 ? 0.95 : 0.6, n.z + (m == 0 && foot < 0.5 ? 0.5 * (lumps(vWall.yzw * 2.3) - 0.5) : 0.0));
        base = mix(base, vec3(0.80, 0.83, 0.88), lies * smoothstep(0.3, m == 0 ? 9.0 : 3.0, frame.snow) * (m == 0 ? 0.75 : 0.95));
    }
    float lit = max(dot(n, frame.sun) * 0.8 + 0.2, 0.0) * cloudShade(frame, vPos);
    lit *= sunlight(shadows, frame.sunView, vPos, n, frame.shadeTexel, frame.shade * 0.85);
    vec3 c = base * (frame.sunlit * lit + frame.skylit * (0.55 + 0.45 * n.z));
    if (m <= 0) c += base * vec3(0.40, 0.42, 0.12) * pow(max(dot(normalize(vPos), frame.sun), 0.0), 3.0) * lit;                // sun through leaves
    if (shine > 0.0) c += 0.25 * shine * skyColour(reflect(normalize(vPos), n), frame) * 0.4;
    outColour = vec4(haze(c, vPos, frame), 1.0);
}
