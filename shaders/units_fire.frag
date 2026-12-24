#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
layout(location = 0) in vec2 vUv;
layout(location = 1) in vec3 vPos;
layout(location = 2) flat in vec4 vColour;
layout(location = 3) flat in vec3 vRight;
layout(location = 4) flat in vec3 vUp;
layout(location = 5) flat in vec3 vMisc;
layout(location = 0) out vec4 outColour;

float knot(ivec2 p, uint s) { return unit(hash(p, s)); }
float noise(vec2 p, uint s) {
    ivec2 i = ivec2(floor(p));
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(knot(i, s), knot(i + ivec2(1, 0), s), f.x), mix(knot(i + ivec2(0, 1), s), knot(i + ivec2(1, 1), s), f.x), f.y);
}
float cloud(vec2 p, uint s) { return noise(p, s) * 0.55 + noise(p * 2.1, s + 1u) * 0.3 + noise(p * 4.3, s + 2u) * 0.15; }
// The same out of the land's noise: smoke covers many points of the picture many times over, and thirty-six hashes for each were its price.
float billow(vec2 p, vec2 o) { return textureLod(sampler2D(noises, REPEAT), p / 256.0 + o, 0.0).r * 0.62 + textureLod(sampler2D(noises, REPEAT), p / 97.0 + o.yx, 0.0).r * 0.38; }
void main() {
    outColour = vec4(0.0);
    float glow = vMisc.x, r = length(vUv), wide = fwidth(r);
    uint s = uint(vMisc.y * 4096.0), kind = uint(vMisc.z);
    if (kind == 0u) {                           // smoke and dust: a lumpy ball lit by the sun
        if (r > 1.0) return;
        vec2 o = vec2(fract(vMisc.y * 7.13), fract(vMisc.y * 31.7));
        float n = billow(vUv * 2.1, o);
        float a = smoothstep(1.0, 0.22, r + (n - 0.5) * 1.5) * smoothstep(1.0, 0.72, r) * vColour.a;
        if (a < 0.004) return;
        vec2 e = vec2(0.14, 0.0);
        vec2 g = vec2(billow((vUv + e.xy) * 2.1, o) - n, billow((vUv + e.yx) * 2.1, o) - n) / e.x;
        vec3 q = normalize(vec3(vUv * 0.85 - g * 0.75, sqrt(max(0.06, 1.0 - r * r))));
        vec3 w = normalize(vRight * q.x + vUp * q.y + cross(vRight, vUp) * q.z);
        float lit = max(dot(w, frame.sun) * 0.62 + 0.38, 0.0) * (0.72 + 0.56 * n);
        // Fine dust glows when the sun stands behind it, the thinner the more.
        float through = pow(max(dot(normalize(vPos), frame.sun), 0.0), 3.0) * (1.0 - 0.7 * vColour.a);
        vec3 c = srgb(vColour.rgb) * (frame.sunlit * (lit + 1.1 * through) * cloudShade(vPos) + frame.skylit * (0.6 + 0.4 * w.z));
        c += vec3(5.0, 1.5, 0.25) * glow * smoothstep(0.75, 0.1, r + (n - 0.5));
        outColour = vec4(haze(c, vPos) * a, a);
    } else if (kind == 1u) {                    // muzzle flash
        float t = atan(vUv.y, vUv.x), spikes = 0.35 + 0.65 * noise(vec2(cos(t), sin(t)) * 2.6 + 9.0, s);
        float a = smoothstep(spikes, 0.0, r);
        outColour = vec4((vec3(6.5, 2.3, 0.45) * a + vec3(7.0, 4.6, 1.9) * smoothstep(0.30, 0.0, r)) * glow, a * 0.5 * glow);
    } else if (kind == 2u) {                    // tracer: bright at the head
        float k = vUv.y * 0.5 + 0.5, a = (1.0 - vUv.x * vUv.x) * k * k;
        outColour = vec4(srgb(vColour.rgb) * a * glow, 0.0);
    } else if (kind == 3u) {                    // fire; glow runs from 1, just burst, to 0
        float n = cloud(vUv * 2.2 + vec2(0.0, -glow * 2.0) + 5.0, s);
        float a = smoothstep(1.0, 0.5, r + (n - 0.4) * 1.1);
        float heat = clamp(glow * 1.5 - r * 0.7 + (n - 0.5) * 0.9, 0.0, 1.0);
        vec3 c = mix(vec3(0.02, 0.018, 0.016), mix(vec3(3.2, 0.7, 0.08), vec3(8.0, 5.5, 2.2), heat * heat), smoothstep(0.0, 0.35, heat));
        a *= smoothstep(0.0, 0.25, glow) * vColour.a;
        outColour = vec4(c * a, a);
    } else if (kind == 6u) {                    // a flame: tongues that run upwards and tear off
        float y = vUv.y * 0.5 + 0.5, run = frame.time * (1.5 + 0.9 * vMisc.y);
        float n = cloud(vec2(vUv.x * 1.7, y * 2.0 - run) + 11.0, s), wide = 0.10 + 0.72 * pow(1.0 - y, 0.75) * smoothstep(0.0, 0.10, y + 0.03);
        float a = smoothstep(wide, wide * 0.35, abs(vUv.x + (n - 0.5) * 1.1 * y)) * smoothstep(1.0, 0.45, y + (n - 0.5) * 1.1) * glow;
        if (a < 0.01) return;
        float heat = a * (1.15 - y);
        outColour = vec4(mix(vec3(1.6, 0.26, 0.02), vec3(6.0, 3.3, 0.9), heat * heat) * a, a * 0.55);
    } else if (kind == 5u) {                    // lighter ground under a figure
        if (glow > 0.0) { float a = pow(max(1.0 - r, 0.0), 1.6) * vColour.a; outColour = vec4(srgb(vColour.rgb) * a, 0.0); return; }        // lit by a lamp or a fire
        if (glow < 0.0) { float a = (1.0 - smoothstep(0.6 * wide, 1.5 * wide, abs(r - 0.88))) * vColour.a; outColour = vec4(srgb(vColour.rgb) * a, a); return; }        // a thin ring round whom the player has picked, as bright by night
        float a = smoothstep(1.0, 0.35, r) * vColour.a;
        vec3 c = srgb(vColour.rgb) * (frame.sunlit * 0.75 + frame.skylit);
        outColour = vec4(haze(c, vPos) * a, a);
    } else {                                    // earth thrown up in spikes
        vec2 p = vec2(vUv.x, vUv.y * 0.5 + 0.5);
        float fan = p.x / max(0.12, 0.18 + p.y * 0.85);
        float reach = 0.45 + 0.55 * noise(vec2(fan * 4.5 + 20.0, 1.0), s);
        float a = smoothstep(1.0, 0.8, abs(fan)) * smoothstep(reach, reach - 0.22, p.y);
        a *= 0.55 + 0.45 * smoothstep(0.35, 0.65, cloud(vUv * vec2(5.0, 3.0) + 9.0, s + 9u));
        a *= vColour.a;
        if (a < 0.01) return;
        vec3 c = srgb(vColour.rgb) * (frame.sunlit * (0.55 + 0.35 * fan * dot(vRight, frame.sun)) + frame.skylit * 0.7);
        outColour = vec4(haze(c, vPos) * a, a);
    }
}
