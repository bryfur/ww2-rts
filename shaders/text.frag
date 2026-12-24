#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Glyphs come from a distance field (0.5 on the outline). Kind 1 is a plain box, 2 a disc, 3 a stroke of the pen,
// 4 a stroke of the pencil, 5 a sheet of paper, 6 a photograph printed on the paper under it, 7 a print of its own with a white border.
layout(set = 2, binding = 0) uniform texture2D atlas;
layout(set = 3, binding = 0) uniform texture2DArray photos;
layout(location = 0) in vec2 vUv;
layout(location = 1) flat in vec4 vColour;
layout(location = 2) flat in vec4 vHalo;
layout(location = 3) flat in float vSoft;       // distance-field change across one pixel
layout(location = 4) flat in uint vKind;
layout(location = 5) flat in vec4 vArgs;
layout(location = 6) flat in float vLength;
layout(location = 0) out vec4 outColour;

float speck(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
float cloud(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(speck(i), speck(i + vec2(1, 0)), f.x), mix(speck(i + vec2(0, 1)), speck(i + vec2(1, 1)), f.x), f.y);
}
// A press photograph: soft, a little grain, and in a newspaper the dots of the block it was printed from, just to be felt.
vec4 photograph(vec2 dx, vec2 dy) {
    vec2 size = vec2(1152.0, 768.0), at = vUv * size;
    float wide = max(length(dx * size), 1e-4);                   // points of the photograph in one of the screen
    float v = textureGrad(sampler2DArray(photos, REPEAT), vec3(vUv, vSoft + 0.25), dx, dy).r;
    float grain = (speck(floor(at / max(wide, 1.0))) - 0.5) * 0.6 + (cloud(at * 0.55) - 0.5) * 0.7;
    if (vKind == 6u) {
        v += grain * mix(0.05, 0.12, 4.0 * v * (1.0 - v));
        vec2 q = mat2(0.7071, 0.7071, -0.7071, 0.7071) * at / max(wide, 0.6) * 2.1;       // three points of the screen from dot to dot
        v += 0.045 * sin(q.x) * sin(q.y);
        v = mix(0.02, 1.0, clamp(v, 0.0, 1.0));                  // newsprint is never quite black
        float worn = cloud(at * 0.012 + vSoft * 9.0) * 0.6 + cloud(at * 0.05) * 0.4;
        v += 0.05 * smoothstep(0.55, 0.9, worn);
        return vec4(mix(vColour.rgb, vHalo.rgb, clamp(v, 0.0, 1.0)) * vColour.a, vColour.a);
    }
    vec2 span = vArgs.zw - vArgs.xy, in2 = min(vUv - vArgs.xy, vArgs.zw - vUv) * size / wide;        // points of the screen from the edge
    float edge = min(in2.x, in2.y), border = clamp(length(span * size) / wide * 0.028, 4.0, 16.0);
    v = clamp(v + grain * 0.09, 0.0, 1.0);
    vec3 c = mix(vColour.rgb, vHalo.rgb, v * 0.93);
    float shine = 1.0 - 0.07 * exp(-edge / 6.0);
    c = mix(vHalo.rgb * (0.97 + 0.05 * cloud(at * 0.03)), c, clamp(edge - border + 0.5, 0.0, 1.0)) * shine;
    return vec4(c * vColour.a, vColour.a);
}
void main() {
    vec2 dx = dFdx(vUv), dy = dFdy(vUv);
    if (vKind == 6u || vKind == 7u) { outColour = photograph(dx, dy); return; }
    if (vKind == 1u) { outColour = vec4(vColour.rgb * vColour.a, vColour.a); return; }
    if (vKind == 5u) {
        vec2 size = vArgs.xy, p = vUv / vArgs.z;
        float seed = vArgs.w * 37.0;
        vec2 out2 = max(max(-vUv, vUv - size), 0.0);
        if (max(out2.x, out2.y) > 0.0) {                        // the shadow falls down and to the right
            vec2 q = vUv - vSoft * vec2(0.18, 0.30);
            float d = length(max(max(-q, q - size), 0.0)) / (vSoft * 0.7);
            outColour = vec4(0.0, 0.0, 0.0, 0.42 * pow(max(1.0 - d, 0.0), 2.0));
            return;
        }
        float age = cloud(p / 70.0 + seed) * 0.6 + cloud(p / 23.0 + seed * 2.0) * 0.4;
        float grain = speck(floor(p * 1.5) + seed) * 0.5 + cloud(p * vec2(0.18, 0.9) + seed) * 0.5;
        float shade = 1.0 + (age - 0.5) * 0.10 + (grain - 0.5) * 0.045;
        vec2 in2 = min(p, size / vArgs.z - p);
        float edge = min(in2.x, in2.y);
        shade *= 1.0 - 0.10 * exp(-edge / 5.0) - 0.16 * step(edge, 0.9);
        vec3 c = vColour.rgb * shade;
        c = mix(c, c * vec3(0.96, 0.88, 0.74), 0.35 * smoothstep(0.62, 0.95, age));      // gone a little brown in places
        outColour = vec4(c * vColour.a, vColour.a);
        return;
    }
    if (vKind == 3u || vKind == 4u) {
        float along = vArgs.w + vUv.x, w = mix(vArgs.x, vArgs.y, clamp(vUv.x / vLength, 0.0, 1.0));
        float d = w - abs(vUv.y);                               // pixels inside the edge
        float body = clamp(d + 0.5, 0.0, 1.0), ink = body * vColour.a;
        float halo = vSoft > 0.0 ? clamp((d + vSoft) / vSoft * 1.4, 0.0, 1.0) * vHalo.a * (1.0 - body) : 0.0;     // around it, not under it
        if (vArgs.z > 0.0) {
            float t = mod(along, vArgs.z) / vArgs.z, on = clamp((0.31 - abs(t - 0.31)) * vArgs.z + 0.5, 0.0, 1.0);
            ink *= on, halo *= on;
        }
        if (vKind == 4u) ink *= mix(0.62, 1.0, smoothstep(0.15, 0.55, cloud(vec2(along, vUv.y) * vec2(0.55, 1.1)) * 0.6 + cloud(vec2(along, vUv.y + 40.0) * vec2(0.09, 0.5)) * 0.4));
        outColour = vec4(vColour.rgb * ink + vHalo.rgb * halo * (1.0 - ink), ink + halo * (1.0 - ink));
        return;
    }
    float d;
    if (vKind == 2u) d = 0.5 + (0.36 - length(vUv - 0.5)) ;
    else d = texture(sampler2D(atlas, SMOOTH), vUv).r;
    float ink = smoothstep(0.5 - vSoft * 0.6, 0.5 + vSoft * 0.6, d) * vColour.a;
    float rim = max(0.5 - vSoft * 3.2, 0.03);                    // small letters: the field ends before the halo would, and a box would show
    float halo = smoothstep(rim, max(0.5 - vSoft * 0.8, rim + 0.1), d) * vHalo.a;
    float a = ink + halo * (1.0 - ink);
    outColour = vec4(vColour.rgb * ink + vHalo.rgb * halo * (1.0 - ink), a);
}
