#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Chit { vec2 at; vec2 foot; float size; float alpha; uint fill; uint look; float strength; float heading; float alarm; float pad; };
layout(set = 1, binding = 0, std430) readonly buffer Chits { Chit c[]; } chits;
layout(location = 0) in vec2 vUv;
layout(location = 1) flat in uint vChit;
layout(location = 2) flat in float vPin;
layout(location = 0) out vec4 outColour;

float line(vec2 p, vec2 a, vec2 b) {
    vec2 d = b - a;
    return length(p - a - d * clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0));
}
float box(vec2 p, vec2 h, float r) { vec2 q = abs(p) - h + r; return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r; }
float px;                                       // one pixel, in heights of the counter
float ink(float d, float w) { return clamp(0.5 - (d - w) / px, 0.0, 1.0); }
void over(inout vec4 c, vec3 rgb, float a) { c = vec4(rgb * a + c.rgb * (1.0 - a), a + c.a * (1.0 - a)); }

// Map signs as on staff maps: a cross for infantry, one stroke for cavalry, a track for armour, a ball for guns.
float sign_(uint kind, vec2 p) {
    const vec2 h = vec2(0.60, 0.33);            // half of the field the sign stands in
    float w = max(0.042, px * 0.75), a = 0.0;
    vec2 m = vec2(abs(p.x), p.y);
    if (kind == 0u || kind == 2u) a = ink(line(m, vec2(0), vec2(h.x, m.y < 0.0 ? -h.y : h.y)), w);                                    // rifle
    if (kind == 1u) a = ink(line(p, vec2(-h.x, h.y), vec2(h.x, -h.y)), w);                                                          // cavalry
    if (kind == 2u) a = max(a, ink(abs(length(m - vec2(0.36, h.y - 0.065)) - 0.05), w * 0.8));                                        // on wheels
    if (kind == 3u) a = max(ink(line(p, vec2(0, 0.20), vec2(0, -0.22)), w), max(ink(line(m, vec2(0, -0.24), vec2(0.13, -0.08)), w), ink(line(m, vec2(0, 0.20), vec2(0.15, 0.20)), w)));      // machine guns
    if (kind == 4u) a = ink(line(m, vec2(0, -0.27), vec2(h.x * 0.72, h.y * 0.8)), w);                                               // anti-tank
    if (kind == 5u) a = ink(length(p), 0.15);                                                                                     // artillery
    if (kind == 6u || kind == 7u || kind == 8u) {                                                                                  // tanks, armoured cars, tankettes; src/ui/paint.cpp draws the same signs
        vec2 s = kind == 8u ? vec2(0.24, 0.12) : vec2(0.38, 0.19);
        a = ink(abs(box(p, s, s.y)), w);
        if (kind == 7u) a = max(a, ink(line(p, vec2(-h.x, h.y), vec2(h.x, -h.y)), w));
        if (kind == 8u) a = max(a, ink(length(p), 0.045));
    }
    if (kind == 9u) a = max(ink(line(m, vec2(0, -0.13), vec2(0.30, -0.13)), w), max(ink(line(p, vec2(0, -0.13), vec2(0, 0.14)), w), ink(line(m, vec2(0.30, -0.13), vec2(0.30, 0.14)), w)));        // engineers
    if (kind == 11u) a = max(ink(line(p, vec2(-h.x, 0.16), vec2(h.x, 0.16)), w), ink(abs(length(p - vec2(0, -0.10)) - 0.13), w * 0.8));        // those behind the line: a wheel on the road
    if (kind == 12u) a = p.y > -0.26 ? ink(abs(length((p - vec2(0, -0.26)) * vec2(0.72, 1)) - 0.40), w) : 0;                          // anti-aircraft: a dome over what it guards
    if (kind == 10u) {                                                                                                           // armoured train
        a = max(ink(box(p - vec2(0, -0.02), vec2(0.38, 0.095), 0.02), 0.0), ink(box(vec2(abs(p.x) - 0.2, p.y + 0.15), vec2(0.075, 0.06), 0.02), 0.0));
        a = max(a, max(ink(length(vec2(abs(m.x - 0.2) - 0.09, p.y - 0.15)), 0.055), ink(abs(p.y - 0.25) + max(0.0, m.x - 0.5), w * 0.6)));
    }
    return a;
}
void main() {
    Chit c = chits.c[vChit];
    const vec3 ivory = srgb(vec3(0.95, 0.92, 0.83)), dark = srgb(vec3(0.13, 0.12, 0.10));
    vec4 o = vec4(0);
    if (vPin > 0.0) {                           // in pixels
        px = 1.0;
        float s = max(1.0, c.size / 26.0), d = max(abs(vUv.x), -vUv.y), dotD = length(vUv);
        over(o, dark, ink(d, 1.4 * s) * 0.55);
        over(o, dark, ink(dotD, 3.6 * s) * 0.7);
        over(o, ivory, ink(d, 0.55 * s));
        over(o, ivory, ink(dotD, 2.2 * s));
        outColour = o * c.alpha;
        return;
    }
    px = 1.0 / c.size;
    vec2 p = vUv;
    uint kind = c.look & 255u, rank = (c.look >> 8) & 15u, state = (c.look >> 12) & 15u;
    bool chosen = (c.look & 0x10000u) != 0u, hovered = (c.look & 0x20000u) != 0u, vague = (c.look & 0x40000u) != 0u, moving = (c.look & 0x80000u) != 0u;
    vec3 fill = srgb(unpackUnorm4x8(c.fill).rgb);
    const vec2 half_ = vec2(0.71, 0.5);
    float d = box(p, half_, 0.07);

    over(o, dark, 0.45 * smoothstep(0.16, -0.10, box(p - vec2(0.05, 0.07), half_, 0.1)));                          // shadow
    if (c.alarm > 0.0) over(o, srgb(vec3(1.0, 0.42, 0.10)), c.alarm * 0.75 * smoothstep(0.24, 0.0, d));
    if (moving) {                               // which way it goes
        vec2 u = vec2(cos(c.heading), sin(c.heading)), v = vec2(-u.y, u.x);
        float reach = 1.0 / max(abs(u.x) / (half_.x + 0.08), abs(u.y) / (half_.y + 0.08));
        vec2 q = p - u * reach;
        vec2 t = vec2(dot(q, u), abs(dot(q, v)));
        float a = max(-t.x, dot(t - vec2(0.30, 0.0), normalize(vec2(0.55, 1.0))));
        over(o, dark, ink(a, 0.045) * 0.8), over(o, ivory, ink(a, 0.0));
    }
    if (chosen) over(o, srgb(vec3(1.0, 0.82, 0.25)), ink(d, 0.13)), over(o, dark, ink(d, 0.035));
    else if (hovered) over(o, vec3(1.0), ink(d, 0.09)), over(o, dark, ink(d, 0.03));
    else over(o, dark, ink(d, 0.03) * 0.8);
    over(o, ivory, ink(d, 0.0));
    float inner = box(p, half_ - 0.065, 0.03), in_ = ink(inner, 0.0);
    if (vague) fill = mix(fill, vec3(dot(fill, vec3(0.33))), 0.35) * (0.75 + 0.35 * step(0.5, fract((p.x + p.y) * 4.0)));
    fill *= 1.0 + 0.14 * smoothstep(0.1, -0.5, p.y);
    over(o, fill, in_);
    if (!vague) {
        over(o, ivory, sign_(kind, p - vec2(0, -0.075)) * in_);
        vec2 b = p - vec2(0, 0.355);            // strength
        float bar = box(b, vec2(0.60, 0.062), 0.02);
        over(o, dark, ink(bar, 0.012) * 0.85);
        float full = b.x < -0.59 + 1.18 * c.strength ? 1.0 : 0.0;
        vec3 col = c.strength > 0.6 ? ivory : c.strength > 0.35 ? srgb(vec3(0.98, 0.76, 0.30)) : srgb(vec3(1.0, 0.50, 0.28));
        over(o, col, ink(bar, -0.018) * full);
    }
    // Whose it is, whatever its cloth: a blue foot under ours, a red one under his. The same blue and red as every line, mark and bar.
    const uint whose = (c.look >> 20) & 3u;
    if (whose > 0u) {
        float foot = box(p - vec2(0, half_.y + 0.095), vec2(half_.x - 0.02, 0.085), 0.03);
        over(o, ivory, ink(foot, 0.028)), over(o, whose == 1u ? srgb(vec3(0.114, 0.29, 0.651)) : srgb(vec3(0.72, 0.10, 0.08)), ink(foot, 0.0));
    }
    // Size of the unit: a stroke for a company, two for a battalion, three for a regiment's worth, a cross for more.
    vec2 e = p - vec2(0, -half_.y - 0.125);
    float mark = 1e3;
    if (rank == 4u) mark = min(line(e, vec2(-0.07, -0.07), vec2(0.07, 0.07)), line(e, vec2(0.07, -0.07), vec2(-0.07, 0.07)));
    else for (uint k = 0u; k < rank; ++k) { float x = (float(k) - float(rank - 1u) * 0.5) * 0.13; mark = min(mark, line(e, vec2(x, -0.07), vec2(x, 0.07))); }
    over(o, dark, ink(mark, 0.075) * 0.85), over(o, ivory, ink(mark, 0.026));
    if (state > 0u) {                           // held up, going back, running
        vec2 q = p - vec2(half_.x - 0.02, -half_.y + 0.02);
        float r = length(q);
        over(o, dark, ink(r, 0.225));
        over(o, state == 1u ? srgb(vec3(0.98, 0.70, 0.18)) : ivory, ink(r, 0.185));
        float a;
        if (state == 1u) a = ink(box(vec2(abs(q.x) - 0.055, q.y), vec2(0.028, 0.085), 0.01), 0.0);
        else if (state == 2u) a = max(ink(line(q, vec2(0.09, 0.0), vec2(-0.08, 0.0)), 0.028), ink(line(vec2(q.x, abs(q.y)), vec2(-0.10, 0.0), vec2(-0.02, 0.075)), 0.028));
        else a = max(ink(line(q, vec2(-0.06, 0.11), vec2(-0.06, -0.11)), 0.02), ink(box(q - vec2(0.02, -0.045), vec2(0.075, 0.055), 0.0), 0.0));
        over(o, state == 3u ? srgb(vec3(0.75, 0.10, 0.10)) : dark, a);
    }
    if (state == 3u) o.rgb = mix(o.rgb, vec3(dot(o.rgb, vec3(0.33))), 0.45);
    outColour = o * c.alpha;
}
