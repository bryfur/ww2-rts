#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Piece { vec2 at; vec2 foot; float size; float alpha; uint fill; uint look; float strength; float supply; float heading; float pad; };
layout(set = 1, binding = 0, std430) readonly buffer Pieces { Piece c[]; } pieces;
layout(location = 0) in vec2 vUv;
layout(location = 1) flat in uint vPiece;
layout(location = 2) flat in float vPin;
layout(location = 0) out vec4 outColour;

float line(vec2 p, vec2 a, vec2 b) { vec2 d = b - a; return length(p - a - d * clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0)); }
float box(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
float px;                                       // one pixel, in heights of the counter
float ink(float d, float w) { return clamp(0.5 - (d - w) / px, 0.0, 1.0); }
void over(inout vec4 c, vec3 rgb, float a) { c = vec4(rgb * a + c.rgb * (1.0 - a), a + c.a * (1.0 - a)); }

// 0 infantry, 1 cavalry, 2 mountain, 3 motorised infantry, 4 armour, 5 fortress troops, 6 a staff
float sign_(uint kind, vec2 p) {
    const vec2 h = vec2(0.60, 0.33);
    float w = max(0.042, px * 0.75), a = 0.0;
    vec2 m = vec2(abs(p.x), p.y);
    if (kind == 0u || kind == 2u || kind == 3u) a = ink(line(m, vec2(0), vec2(h.x, m.y < 0.0 ? -h.y : h.y)), w);
    if (kind == 1u) a = ink(line(p, vec2(-h.x, h.y), vec2(h.x, -h.y)), w);
    if (kind == 2u) a = max(a, ink(max(m.x * 0.86 + (p.y - h.y) * 0.5 - 0.0, 0.0) + max(0.10 - p.y, 0.0), 0.0) * step(p.y, h.y));    // a peak at the foot
    if (kind == 3u) a = max(a, ink(abs(length(m - vec2(0.36, h.y - 0.065)) - 0.05), w * 0.8));
    if (kind == 4u) a = ink(abs(box(p, vec2(0.38, 0.19), 0.19)), w);
    if (kind == 5u) a = max(ink(line(m, vec2(0.0, 0.17), vec2(0.42, 0.17)), w), max(ink(line(m, vec2(0.42, 0.17), vec2(0.42, -0.17)), w), max(ink(line(m, vec2(0.14, -0.17), vec2(0.42, -0.17)), w), max(ink(line(m, vec2(0.14, -0.17), vec2(0.14, -0.02)), w), ink(line(m, vec2(0.0, -0.02), vec2(0.14, -0.02)), w)))));
    return a;
}
void main() {
    Piece c = pieces.c[vPiece];
    const vec3 ivory = srgb(vec3(0.95, 0.92, 0.83)), dark = srgb(vec3(0.13, 0.12, 0.10));
    vec4 o = vec4(0);
    if (vPin > 0.0) {
        px = 1.0;
        float s = max(1.0, c.size / 26.0), d = max(abs(vUv.x), -vUv.y), dotD = length(vUv);
        over(o, dark, ink(d, 1.4 * s) * 0.55), over(o, dark, ink(dotD, 3.6 * s) * 0.7);
        over(o, ivory, ink(d, 0.55 * s)), over(o, ivory, ink(dotD, 2.2 * s));
        outColour = o * c.alpha;
        return;
    }
    px = 1.0 / c.size;
    vec2 p = vUv;
    uint kind = c.look & 255u, rank = (c.look >> 8) & 15u, state = (c.look >> 12) & 15u, stack = (c.look >> 24) & 3u;
    bool chosen = (c.look & 0x10000u) != 0u, hovered = (c.look & 0x20000u) != 0u, vague = (c.look & 0x40000u) != 0u, moving = (c.look & 0x80000u) != 0u, supply = (c.look & 0x100000u) != 0u, calm = (c.look & 0x200000u) != 0u;
    vec3 fill = srgb(unpackUnorm4x8(c.fill).rgb);
    const vec2 half_ = vec2(0.71, 0.5);
    over(o, dark, 0.45 * smoothstep(0.16, -0.10, box(p - vec2(0.05, 0.07) * (1.0 + float(stack)), half_, 0.1)));
    for (uint k = stack; k > 0u; --k) {         // others on the same square
        float e = box(p - vec2(0.09, 0.09) * float(k), half_, 0.07);
        over(o, dark, ink(e, 0.03) * 0.8), over(o, ivory, ink(e, 0.0)), over(o, fill * 0.8, ink(e, -0.065));
    }
    float d = box(p, half_, 0.07);
    if (moving) {
        vec2 u = vec2(cos(c.heading), sin(c.heading)), v = vec2(-u.y, u.x);
        float reach = 1.0 / max(abs(u.x) / (half_.x + 0.08), abs(u.y) / (half_.y + 0.08));
        vec2 q = p - u * reach, t = vec2(dot(q, u), abs(dot(q, v)));
        float a = max(-t.x, dot(t - vec2(0.30, 0.0), normalize(vec2(0.55, 1.0))));
        over(o, dark, ink(a, 0.045) * 0.8), over(o, ivory, ink(a, 0.0));
    }
    if (chosen) over(o, srgb(vec3(1.0, 0.82, 0.25)), ink(d, 0.13)), over(o, dark, ink(d, 0.035));
    else if (hovered) over(o, vec3(1.0), ink(d, 0.09)), over(o, dark, ink(d, 0.03));
    else over(o, dark, ink(d, 0.03) * 0.8);
    over(o, ivory, ink(d, 0.0));
    float in_ = ink(box(p, half_ - 0.065, 0.03), 0.0);
    if (vague) fill = mix(fill, vec3(dot(fill, vec3(0.33))), 0.35) * (0.75 + 0.35 * step(0.5, fract((p.x + p.y) * 4.0)));
    fill *= 1.0 + 0.14 * smoothstep(0.1, -0.5, p.y);
    over(o, fill, in_);
    vec2 at = p - vec2(0, calm ? 0.0 : -0.075);
    if (kind == 6u) over(o, ivory, max(ink(abs(p.y + 0.30), 0.02), 0.0) * in_ * 0.0);       // a staff's number is written over it as text
    else over(o, ivory, sign_(kind, at) * in_);
    if (!calm && !vague) {                      // strength, or on request supply
        vec2 b = p - vec2(0, 0.355);
        float bar = box(b, vec2(0.60, 0.062), 0.02), v = supply ? c.supply : c.strength;
        over(o, dark, ink(bar, 0.012) * 0.85);
        float full = b.x < -0.59 + 1.18 * v ? 1.0 : 0.0;
        vec3 good = supply ? srgb(vec3(0.62, 0.86, 0.45)) : ivory;
        vec3 col = v > 0.6 ? good : v > 0.35 ? srgb(vec3(0.98, 0.76, 0.30)) : srgb(vec3(1.0, 0.50, 0.28));
        over(o, col, ink(bar, -0.018) * full);
    }
    const uint whose = (c.look >> 26) & 3u;      // as shaders/units_counter.frag
    if (whose > 0u) {
        float foot = box(p - vec2(0, half_.y + 0.095), vec2(half_.x - 0.02, 0.085), 0.03);
        over(o, ivory, ink(foot, 0.028)), over(o, whose == 1u ? srgb(vec3(0.114, 0.29, 0.651)) : srgb(vec3(0.72, 0.10, 0.08)), ink(foot, 0.0));
    }
    // One cross for a brigade, two for a division, three for a corps, four for an army.
    vec2 e = p - vec2(0, -half_.y - 0.13);
    float mark = 1e3;
    for (uint k = 0u; k < rank; ++k) {
        vec2 q = e - vec2((float(k) - float(rank - 1u) * 0.5) * 0.23, 0.0);
        mark = min(mark, min(line(q, vec2(-0.07, -0.07), vec2(0.07, 0.07)), line(q, vec2(0.07, -0.07), vec2(-0.07, 0.07))));
    }
    over(o, dark, ink(mark, 0.075) * 0.85), over(o, ivory, ink(mark, 0.026));
    if (state > 0u) {                           // 1 worn out, 2 going back, 3 running, 4 surrounded, 5 on a train
        vec2 q = p - vec2(half_.x - 0.02, -half_.y + 0.02);
        float r = length(q), a;
        over(o, dark, ink(r, 0.225));
        over(o, state == 1u ? srgb(vec3(0.98, 0.70, 0.18)) : state == 4u ? srgb(vec3(0.80, 0.16, 0.12)) : ivory, ink(r, 0.185));
        if (state == 1u) a = ink(box(vec2(abs(q.x) - 0.055, q.y), vec2(0.028, 0.085), 0.01), 0.0);
        else if (state == 2u) a = max(ink(line(q, vec2(0.09, 0.0), vec2(-0.08, 0.0)), 0.028), ink(line(vec2(q.x, abs(q.y)), vec2(-0.10, 0.0), vec2(-0.02, 0.075)), 0.028));
        else if (state == 3u) a = max(ink(line(q, vec2(-0.06, 0.11), vec2(-0.06, -0.11)), 0.02), ink(box(q - vec2(0.02, -0.045), vec2(0.075, 0.055), 0.0), 0.0));
        else if (state == 4u) a = ink(abs(r - 0.09), 0.026);
        else a = max(ink(box(q - vec2(0.0, -0.02), vec2(0.11, 0.05), 0.02), 0.0), ink(length(vec2(abs(q.x) - 0.06, q.y - 0.07)), 0.03));
        over(o, state == 4u ? ivory : state == 3u ? srgb(vec3(0.75, 0.10, 0.10)) : dark, a);
    }
    outColour = o * c.alpha;
}
