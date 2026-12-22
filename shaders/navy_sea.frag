#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "land.glsl"
#include "navy_sea.glsl"
layout(location = 0) in vec3 vPos;
layout(location = 1) in vec2 vAlong;
layout(location = 2) in vec2 vAhead;
layout(location = 3) flat in uint vHull;
layout(location = 4) in float vStraight;
layout(location = 5) in float vEnds;
layout(location = 0) out vec4 outColour;

float knot(ivec2 p, uint s) { return unit(hash(p, s)); }
// Noise that lies still in the sea; size: a power of two, metres.
float lies(vec2 w, float size, uint s) {
    vec2 p = w / size; ivec2 i = ivec2(floor(p)); int m = int(65536.0 / size) - 1;
    vec2 f = p - floor(p); f = f * f * (3.0 - 2.0 * f);
    return mix(mix(knot(i & m, s), knot((i + ivec2(1, 0)) & m, s), f.x), mix(knot((i + ivec2(0, 1)) & m, s), knot((i + ivec2(1, 1)) & m, s), f.x), f.y);
}
float outline(float u) {
    if (u < 0.0 || u > 1.0) return 0.0;
    float i = acos(clamp(1.0 - 2.0 * u, -1.0, 1.0)) * (11.0 / 3.14159265); int k = min(int(i), 10);
    vec4 l = hulls.h[vHull].line[k >> 2], n = hulls.h[vHull].line[(k + 1) >> 2];
    return mix(l[k & 3], n[(k + 1) & 3], i - float(k));
}
// The slope of the sea behind something that moves (Kelvin's pattern): x behind it, y aside. Two sets of waves run through every place within 19.5 degrees.
vec2 kelvin(float x, float y, float k0, float foot, float reach) {
    float t = abs(y) / max(x, 0.5), root = 1.0 - 8.0 * t * t;
    if (x <= 0.5 || root <= 0.0) return vec2(0.0);
    root = sqrt(root);
    float r = length(vec2(x, y)), fade = exp(-r / reach) * smoothstep(0.0, 0.42, root) * smoothstep(0.0, 0.5 / k0, x);
    vec2 g = vec2(0.0);
    for (int i = 0; i < 2; ++i) {
        float tn = t < 1e-3 ? (i == 0 ? t : 1e3) : (1.0 + (i == 0 ? -root : root)) / (4.0 * t), sec2 = 1.0 + tn * tn, k = k0 * sec2, co = inversesqrt(sec2);
        float seen = (1.0 - smoothstep(0.7, 1.6, k * foot)) * (1.0 - smoothstep(0.9, 2.2, k));
        float phase = k * (x * co - abs(y) * tn * co) * 1.0 + (i == 0 ? 0.785 : -0.785);
        g += vec2(co, -tn * co) * sin(phase) * seen * (i == 0 ? 0.55 : 1.0) * (0.45 + 0.55 * smoothstep(0.75, 0.1, root));
    }
    return vec2(g.x, y < 0.0 ? -g.y : g.y) * fade;
}
// The sea with so much slope.
vec3 tilted(vec2 slope, vec3 view, vec3 light) {
    vec3 n = normalize(vec3(-slope, 1.0)), r = reflect(view, n);
    float fres = 0.02 + 0.98 * pow(max(1.0 - max(dot(-view, n), 0.0), 0.0), 5.0);
    vec3 deep = srgb(vec3(0.185, 0.30, 0.35)) * (0.45 + 0.55 * light) * (1.0 - 1.6 * dot(slope, frame.sun.xy));
    return mix(deep, min(skyColour(normalize(vec3(r.xy, abs(r.z) + 0.02))), vec3(1.6)), fres);
}
void over(inout vec4 o, vec3 c, float a) { o = vec4(c * a + o.rgb * (1.0 - a), a + o.a * (1.0 - a)); }

void main() {
    Hull h = hulls.h[vHull];
    float L = h.long_, B = h.half_ * 2.0, U = h.speed, d = length(vPos);
    vec3 view = vPos / d;
    float foot = d * frame.pixel / max(-view.z, 0.15);                      // metres of sea in a pixel
    float s = vAlong.x + L * 0.5, u = s / L, y = vAlong.y, half_ = outline(u);
    float off = u < 0.0 ? length(vec2(s, y)) : u > 1.0 ? length(vec2(s - L, y)) : abs(y) - half_;        // from her side
    vec2 w = mod(frame.eye + vPos.xy, 65536.0), left = vec2(-vAhead.y, vAhead.x);
    float runs = smoothstep(0.7, 9.0, U);
    vec4 o = vec4(0.0);

    // Waves.
    vec2 g = vec2(0.0);
    if (runs > 0.02 && abs(y) < 0.37 * max(s, 0.0) && s < 9.0 * L && vStraight > 0.8) {
        float k0 = 9.81 / (U * U);
        g = kelvin(s - 0.02 * L, y, k0, foot, 2.6 * L) * 0.14;
        if (s > 0.93 * L) g += kelvin(s - 0.93 * L, y, k0, foot, 2.2 * L) * 0.09;
        g *= runs * smoothstep(-1.0, 1.5, off) * smoothstep(0.80, 0.985, vStraight);
    }
    // What lies about: her side, foam. Most of the strip has nothing, and ends here.
    float near = max(off, 0.0), sb = s - 0.94 * L, churned = sb > 0.0 && runs > 0.02 ? B * (0.42 + 0.30 * (1.0 - exp(-sb / (2.0 * B))) + 0.007 * sb / sqrt(B)) : 0.0;
    bool beside = near < 70.0 && off > -0.5, foams = (u > -0.02 && u < 1.04 && near < 2.5 + runs * (0.05 * s + 4.0)) || abs(y) < churned * 1.3 || h.sunk > 0.0
        || (runs > 0.02 && s > -3.0 && s < 2.2 * L && abs(abs(y) - s * 0.30 - half_ * 0.25 - 0.6) < 2.5 * (0.8 + 0.06 * max(s, 0.0)));
    if (!beside && !foams && length(g) <= 0.002) discard;
    vec3 light = frame.sunlit * 0.62 * (frame.shade > 0.0 ? sunlight(vPos, vec3(0, 0, 1), frame.shadeTexel, frame.shade) : 1.0) * cloudShade(vPos) + frame.skylit;
    if (length(g) > 0.002) {                                                // only what the waves change: the sea itself is the land's shader's
        vec2 slope = -vAhead * g.x + left * g.y;
        vec3 now = tilted(slope, view, light), flat_ = tilted(vec2(0.0), view, light), more = (now - flat_) * 1.25;
        float less = clamp(-dot(more, vec3(0.3, 0.6, 0.1)) / max(dot(flat_, vec3(0.3, 0.6, 0.1)), 1e-4), 0.0, 0.7);
        o = vec4(max(more, vec3(0.0)), less);
    }
    // Her side in the water before it, and the dark along it.
    if (beside) {
        vec2 v = normalize(view.xy + vec2(1e-5)), dir = vec2(-dot(v, vAhead), dot(v, left));       // x: astern
        float rise = max(-view.z, 0.02) / max(length(view.xy), 1e-3), mirror = 0.0, wob = (lies(w + frame.time * 0.8, 2.0, 5u) - 0.5) * 2.0;
        if (near < (h.side + h.house) / rise) for (int j = 1; j <= 7; ++j) {
            float t = (float(j) - lies(w, 1.0, 6u)) / 7.0 * min((h.side + h.house) / rise, 60.0);
            vec2 q = vec2(s, y) + dir * t;
            float m = outline(q.x / L), high = t * rise * (1.0 + wob * 0.25);
            if (m > 0.0 && abs(q.y) < m && high < h.side + (q.x > 0.28 * L && q.x < 0.75 * L && abs(q.y) < m * 0.7 ? h.house : 0.0)) { mirror = 1.0 - high / (h.side + h.house) * 0.5; break; }
        }
        float fres = 0.03 + 0.97 * pow(max(1.0 + view.z * 0.93, 0.0), 4.0);
        over(o, vec3(0.020, 0.024, 0.027) * (frame.skylit + light), mirror * min(fres * 2.2, 0.8) * (1.0 - h.sunk));
        over(o, vec3(0.012, 0.022, 0.028) * light, 0.55 * exp(-near / (0.10 * B + 0.4)) * (1.0 - h.sunk));
    }
    if (foams) {
        // Foam: along her side, at the bow, and behind the screws where the water stays pale long after.
        float fine = 1.0 - smoothstep(0.4, 1.4, foot), mid = 1.0 - smoothstep(2.0, 6.0, foot), age = max(s - 0.92 * L, 0.0) / max(U, 0.5);
        float n1 = mix(0.5, lies(w, 1.0, 11u) * 0.6 + lies(w, 0.5, 12u) * 0.4, fine), n4 = mix(0.5, lies(w, 4.0, 13u), mid), n16 = lies(w, 16.0, 14u), n = clamp((n1 * 0.45 + n4 * 0.35 + n16 * 0.20 - 0.5) * 1.5 + 0.5, 0.0, 1.0), web = 1.0 - abs(2.0 * mix(0.5, lies(w + 9.0, 2.0, 15u) * 0.6 + n4 * 0.4, mid) - 1.0);
        float foam = 0.0;
        if (u > -0.02 && u < 1.04) {
            float lap = 0.35 + 0.25 * sin(frame.time * 0.9 + s * 0.21 + h.seed * 6.0), wide = lap * (0.4 + n4) + runs * (0.4 + 0.030 * s + 1.8 * exp(-max(s, 0.0) / (0.07 * L))) * (0.4 + 1.1 * n4);
            foam = smoothstep(wide, wide * 0.35, near) * smoothstep(0.35, 0.75, n + 0.25 * runs) * (0.30 + 0.70 * runs);
        }
        if (runs > 0.02) {
            float bow = exp(-max(s, 0.0) / (0.30 * L)) * smoothstep(-1.2, 1.0, s), crest = max(s, 0.0) * 0.30 + 0.6, wide = 0.7 + 0.055 * max(s, 0.0) * runs;
            float line = exp(-square((abs(y) - crest - half_ * 0.25) / wide));
            foam = max(foam, runs * bow * line * smoothstep(0.48, 0.72, n + 0.30 * bow * runs));
            float quarter = s - 0.88 * L, line2 = exp(-square((abs(y) - 0.40 * B - quarter * 0.27) / (0.8 + 0.05 * max(quarter, 0.0))));
            foam = max(foam, 0.7 * runs * step(0.0, quarter) * exp(-quarter / (0.45 * L)) * line2 * smoothstep(0.52, 0.75, n + 0.12 * runs));
            if (sb > 0.0) {
                float reach = churned * (0.82 + 0.20 * n16 + 0.22 * n);
                float in_ = smoothstep(reach, reach * 0.72, abs(y)) * vEnds, thick = exp(-age / 38.0) * runs, rim = smoothstep(reach * 0.55, reach * 0.85, abs(y));
                over(o, srgb(vec3(0.34, 0.45, 0.46)) * light, smoothstep(0.02, 0.22, light.g) * in_ * runs * 0.45 * exp(-age / 110.0) * (0.75 + 0.5 * (n16 - 0.5)));
                float churn = exp(-sb / (1.6 * B + 0.6 * U)), t = mix(1.05, 0.10, thick * (0.55 + 0.45 * churn));       // boiling at the screws, then a lace that comes apart
                float lace = smoothstep(t, t + 0.22, n * 0.62 + web * 0.38 + 0.12 * rim * (1.0 - churn));
                foam = max(foam, in_ * lace * mix(0.55, 0.95, max(churn, 0.5 * thick)));
            }
        }
        if (h.sunk > 0.0) {                                                     // air and oil come up where she goes down
            float r = length(vec2(vAlong.x / (0.62 * L), y / (B * 1.6)));
            over(o, vec3(0.016, 0.017, 0.018) * light + frame.skylit * 0.02, 0.6 * h.sunk * smoothstep(1.0, 0.5, r + (n16 - 0.5) * 0.8));
            foam = max(foam, smoothstep(0.9, 0.2, r + (n4 - 0.5) * 0.7) * smoothstep(0.45, 0.8, n) * sin(3.14159 * clamp(h.sunk * 0.98, 0.0, 1.0)));
        }
        over(o, vec3(0.72, 0.78, 0.80) * light, clamp(foam * h.foam, 0.0, 0.90));
    }
    if (o.a + o.r + o.g < 0.004) discard;
    outColour = vec4(o.a > 0.01 ? haze(o.rgb / o.a, vPos) * o.a : o.rgb * exp(-d / frame.fog), o.a);
}
