#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 1) in vec3 vPos;
layout(location = 2) flat in vec4 vMisc;
layout(location = 3) flat in uint vKind;
layout(location = 4) flat in vec3 vRight;
layout(location = 5) flat in vec3 vTint;
layout(location = 0) out vec4 outColour;
float knot(ivec2 p, uint s) { return unit(hash(p, s)); }
float noise(vec2 p, uint s) {
    ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(knot(i, s), knot(i + ivec2(1, 0), s), f.x), mix(knot(i + ivec2(0, 1), s), knot(i + ivec2(1, 1), s), f.x), f.y);
}
float cloud(vec2 p, uint s) { return noise(p, s) * 0.5 + noise(p * 2.1, s + 1u) * 0.3 + noise(p * 4.3, s + 2u) * 0.2; }
void main() {
    float age = vMisc.x;                        // 0 when it breaks out, 1 when it is gone
    uint s = uint(vMisc.y * 4096.0);
    outColour = vec4(0.0);
    if (vKind == 0u) {                          // up in the first third, then it falls back as a veil
        float y = vUv.y * 0.5 + 0.5, falls = smoothstep(0.30, 1.0, age);
        float wide = mix(0.20 + 0.10 * y, 0.30 + 0.62 * sqrt(y), smoothstep(0.0, 0.6, age)) + 0.25 * exp(-y * 9.0);
        float n = cloud(vec2(vUv.x * 2.6, y * vMisc.w * 1.5 + age * 2.6) + 7.0, s), jets = noise(vec2(vUv.x * 5.0 / max(wide, 0.1), 3.0), s + 7u);
        float a = smoothstep(wide, wide * 0.45, abs(vUv.x) + (n - 0.5) * 0.5 * wide);
        a *= smoothstep(1.0, 0.72, y + (n - 0.5) * 0.5 + (0.6 - jets) * 0.55 * (1.0 - falls * 0.6));
        a *= mix(1.0, smoothstep(0.30, 0.75, n) * (1.0 - falls), falls) * vMisc.z;
        if (a < 0.01) return;
        float lump = clamp((n - 0.35) * 1.8, 0.0, 1.0), side = clamp(vUv.x / max(wide, 0.1), -1.0, 1.0);
        vec3 lit = frame.sunlit * (0.42 + 0.34 * side * dot(vRight, frame.sun) + 0.22 * lump) + frame.skylit * (0.65 + 0.35 * lump);
        outColour = vec4(haze(mix(vec3(0.58, 0.66, 0.70), vec3(0.88, 0.91, 0.93), lump) * lit, vPos) * a, a);
    } else if (vKind == 3u) {                   // light in the haze: strongest near the lamp
        float t = vUv.y * 0.5 + 0.5, a = square(1.0 - vUv.x * vUv.x) * mix(1.0, 0.22, sqrt(t)) * smoothstep(1.0, 0.8, t) * (1.0 + 2.0 * min(frame.mist, 1.0) + 0.6 * max(frame.rain, 0.0));
        outColour = vec4(vec3(0.95, 0.96, 0.90) * a * vMisc.z * 0.30, 0.0);
    } else if (vKind == 4u) {
        float r = length(vUv), a = exp(-r * r * 26.0) * 5.0 + exp(-r * 5.0) * smoothstep(1.0, 0.7, r) * 0.55, d = length(vPos);
        outColour = vec4(vTint * a * vMisc.z * exp(-d / frame.fog), 0.0);
    } else {
        float n, a;
        vec2 w = mod(frame.eye + vPos.xy, 65536.0);
        n = noise(mod(w, 4096.0) / 1.5, 41u) * 0.55 + noise(mod(w, 4096.0) / 5.0, 42u) * 0.45;
        if (vKind == 1u) { float r = length(vUv); a = smoothstep(1.0, 0.55, r + (n - 0.5) * 0.5) * smoothstep(0.0, 0.30, n - mix(0.22 + 0.16 * r, 0.85, sqrt(age))); }
        else { float back = 1.0 - (vUv.y * 0.5 + 0.5); a = smoothstep(1.0, 0.3, abs(vUv.x)) * (1.0 - back) * smoothstep(0.1, 0.6, n + 0.5 * (1.0 - back)); }        // youngest at its head
        a *= vMisc.z;
        if (a < 0.01) return;
        outColour = vec4(haze(vec3(0.74, 0.80, 0.83) * (frame.sunlit * 0.62 + frame.skylit), vPos) * a, a);
    }
}
