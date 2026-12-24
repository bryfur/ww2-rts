#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Glyphs come from a distance field (0.5 on the outline). Kind 1 is a plain box, 2 a disc, 3 a stroke of the pen,
// 4 a stroke of the pencil, 5 a sheet of paper, 6 a photograph printed on the paper under it, 7 a print of its own with a white border,
// 8 a letter from worn wooden type, 9 one colour going over into another, 10 the emblem of a country.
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
vec3 packed(float v) { uint c = uint(v + 0.5); return srgb(vec3(float(c & 255u), float(c >> 8 & 255u), float(c >> 16 & 255u)) / 255.0); }
// How the colours a, b and c of a flag lie on a round field; p from -1 to 1, right and down. w: half a pixel.
vec3 field(int cut, vec2 p, float w, vec3 a, vec3 b, vec3 c) {
    #define ON(d) smoothstep(w, -w, d)
    if (cut == 1) return mix(mix(a, b, ON(-0.33 - p.x)), c, ON(0.33 - p.x));                       // three upright bands
    if (cut == 2) return mix(mix(a, b, ON(-0.33 - p.y)), c, ON(0.33 - p.y));                       // three lying ones
    if (cut == 3) return mix(a, b, ON(-p.y));                                                       // two
    if (cut == 4) { vec2 q = p + vec2(0.22, 0.0); return mix(mix(a, b, ON(min(abs(q.x), abs(q.y)) - 0.24)), c, ON(min(abs(q.x), abs(q.y)) - 0.12)); }      // the cross of the north
    if (cut == 5) {                                                                                 // three crosses in one
        vec3 o = a;
        vec2 q = vec2(p.x + p.y, p.x - p.y) * 0.7071;
        o = mix(o, b, ON(min(abs(q.x), abs(q.y)) - 0.20));
        vec2 k = vec2(sign(p.x * p.y) * 0.075);
        o = mix(o, c, ON(min(abs(q.x + k.x * sign(q.y)), abs(q.y - k.y * sign(q.x))) - 0.070));
        o = mix(o, b, ON(min(abs(p.x), abs(p.y)) - 0.31));
        return mix(o, c, ON(min(abs(p.x), abs(p.y)) - 0.185));
    }
    if (cut == 6) return mix(mix(a, b, ON(-0.45 - p.y)), a, ON(0.45 - p.y));                       // a broad band between two narrow ones
    if (cut == 7) return mix(a, b, ON(min(max(abs(p.x) - 0.60, abs(p.y) - 0.20), max(abs(p.y) - 0.60, abs(p.x) - 0.20))));                                   // a cross that does not reach the rim
    if (cut == 8) { vec3 o = mix(a, b, ON(-p.y)); return mix(o, c, ON(p.x + abs(p.y) * 0.95 + 0.05)); }                                                      // two, and a wedge from the side
    if (cut == 9) return mix(a, b, ON(min(abs(p.x), abs(p.y)) - 0.17));                            // a cross from rim to rim
    if (cut == 10) return mix(a, b, ON(abs(p.y) - 0.20));                                           // a narrow band in the middle
    if (cut == 11) { vec3 o = mix(a, b, ON(-0.1 - p.y)); return mix(o, c, ON(max(abs(p.x) - 0.52, max(-0.62 - p.y, p.y - 0.60 + 0.9 * max(abs(p.x) - 0.10, 0.0))))); }       // a shield on it
    return a;
}
vec4 emblem(vec2 p) {
    float r = length(p), w = vSoft * 0.75;
    vec3 ring = packed(vArgs.z);
    vec3 c = field(int(vArgs.x + 0.5), p / 0.80, w / 0.80, vColour.rgb, vHalo.rgb, packed(vArgs.y));
    // Printed, not enamelled: a little paler in the light from the top left, darker towards the rim.
    c *= 1.04 - 0.10 * dot(p, vec2(0.5, 0.7)) - 0.16 * smoothstep(0.55, 0.82, r);
    c = mix(c, ring * 0.7, smoothstep(0.80 - w, 0.80 + w, r) * 0.85);                               // a dark line round the field
    c = mix(c, srgb(vec3(0.94, 0.90, 0.80)) * (1.05 - 0.12 * dot(p, vec2(0.5, 0.7))), smoothstep(0.835 - w, 0.835 + w, r));
    c = mix(c, ring, smoothstep(0.915 - w, 0.915 + w, r));
    float in_ = 1.0 - smoothstep(1.0 - w, 1.0 + w, r), shadow = 0.35 * (1.0 - smoothstep(0.96, 1.12, length(p - vec2(0.02, 0.035))));
    return vec4(c * in_, in_ + shadow * (1.0 - in_)) * vColour.a;
}
// A press photograph: soft, a little grain, and in a newspaper the dots of the block it was printed from, just to be felt.
vec4 photograph(vec2 dx, vec2 dy) {
    vec2 size = vec2(1152.0, 768.0), at = vUv * size;
    float wide = max(length(dx * size), 1e-4);                   // points of the photograph in one of the screen
    float v = textureGrad(sampler2DArray(photos, REPEAT), vec3(vUv, vSoft + 0.25), dx, dy).r;
    float grain = (speck(floor(at / max(wide, 1.0))) - 0.5) * 0.6 + (cloud(at * 0.55) - 0.5) * 0.7;
    if (vKind == 6u) {
        v = mix(v, v * v * (3.0 - 2.0 * v), 0.75) * 0.97;         // cheap ink on cheap paper: little between black and white
        v += grain * mix(0.05, 0.12, 4.0 * v * (1.0 - v));
        vec2 q = mat2(0.7071, 0.7071, -0.7071, 0.7071) * at / max(wide, 0.6) * 2.1;       // three points of the screen from dot to dot
        v += 0.030 * sin(q.x) * sin(q.y);
        v = mix(0.02, 1.0, clamp(v, 0.0, 1.0));                  // newsprint is never quite black
        float worn = cloud(at * 0.012 + vSoft * 9.0) * 0.6 + cloud(at * 0.05) * 0.4;
        v += 0.05 * smoothstep(0.55, 0.9, worn);
        return vec4(mix(vColour.rgb, vHalo.rgb, clamp(v, 0.0, 1.0)) * vColour.a, vColour.a);
    }
    vec2 span = vArgs.zw - vArgs.xy, in2 = min(vUv - vArgs.xy, vArgs.zw - vUv) * size / wide;        // points of the screen from the edge
    float edge = min(in2.x, in2.y), border = clamp(length(span * size) / wide * 0.028, 4.0, 16.0);
    v = clamp(v + grain * 0.09, 0.0, 1.0);
    v = mix(v, v * v * (3.0 - 2.0 * v), 0.6);
    vec3 c = mix(vColour.rgb, vHalo.rgb, v * 0.93);
    float shine = 1.0 - 0.07 * exp(-edge / 6.0);
    c = mix(vHalo.rgb * (0.97 + 0.05 * cloud(at * 0.03)), c, clamp(edge - border + 0.5, 0.0, 1.0)) * shine;
    return vec4(c * vColour.a, vColour.a);
}
void main() {
    vec2 dx = dFdx(vUv), dy = dFdy(vUv);
    if (vKind == 6u || vKind == 7u) { outColour = photograph(dx, dy); return; }
    if (vKind == 10u) { outColour = emblem(vUv); return; }
    if (vKind == 9u) {
        float t = max(vUv.x, vUv.y);
        t = t * t * (3.0 - 2.0 * t);
        vec4 c = vec4(mix(vColour.rgb, vHalo.rgb, t), mix(vColour.a, vHalo.a, t) + (speck(gl_FragCoord.xy) - 0.5) / 255.0);
        outColour = vec4(c.rgb * c.a, c.a);
        return;
    }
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
    if (vKind == 8u) {                                            // the wood has been used often: its edges have suffered, and here and there it takes no ink
        vec2 at = vUv * vec2(textureSize(atlas, 0));
        d += (cloud(at * 0.35) - 0.5) * 0.045 + (cloud(at * 1.1 + 9.0) - 0.5) * 0.03;
    }
    float ink = smoothstep(0.5 - vSoft * 0.6, 0.5 + vSoft * 0.6, d) * vColour.a;
    if (vKind == 8u) {
        vec2 at = vUv * vec2(textureSize(atlas, 0));
        ink *= 1.0 - 0.55 * smoothstep(0.70, 0.86, cloud(at * 0.16 + 3.0) * 0.55 + cloud(at * 0.9) * 0.45) - 0.10 * cloud(at * 0.05);
    }
    float rim = max(0.5 - vSoft * 3.2, 0.03);                    // small letters: the field ends before the halo would, and a box would show
    float halo = smoothstep(rim, max(0.5 - vSoft * 0.8, rim + 0.1), d) * vHalo.a;
    float a = ink + halo * (1.0 - ink);
    outColour = vec4(vColour.rgb * ink + vHalo.rgb * halo * (1.0 - ink), a);
}
