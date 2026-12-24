#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "globe.glsl"
#include "ball.glsl"
// Borders and rivers of the world, straight pieces with a width in pixels.
struct Piece { V3 a, b; uint kind; };           // 0: border of a state, 1: within one empire, 2 and more: a river of that rank less 2
layout(set = 1, binding = 1, std430) readonly buffer Pieces { Piece p[]; } pieces;
CONSTANTS { uint which; };
layout(location = 0) out float vAcross;
layout(location = 1) flat out float vHalf;
layout(location = 2) flat out vec4 vColour;
void main() {
    Ball b = balls.b[which];
    Piece p = pieces.p[gl_InstanceIndex];
    const vec2 C[6] = vec2[6](vec2(0,0), vec2(1,0), vec2(0,1), vec2(0,1), vec2(1,0), vec2(1,1));
    vec2 c = C[gl_VertexIndex], chart;
    vec3 u = v3(p.a), v = v3(p.b), up, vp;
    float flat_ = b.n.w, edge = BALL / (max(b.eye.z, 1.0) + BALL) * (1.0 - flat_) * (1.0 - flat_) - 1.2 * flat_;
    vec3 at0 = placeOn(b, u, chart, up), at1 = placeOn(b, v, chart, vp);
    vec4 s = frame.viewProj * vec4(at0, 1.0), t = frame.viewProj * vec4(at1, 1.0);
    float foot = b.look.z, scale = max(frame.screen.y / 1080.0, 0.75), rank = float(p.kind) - 2.0;
    float gone = 26000.0 * exp2(-rank * 0.85), alpha = 1.0;
    vHalf = p.kind == 0u ? 0.85 : p.kind == 1u ? 0.55 : max(0.80 - 0.07 * rank, 0.4);
    vHalf *= scale;
    vColour = p.kind < 2u ? vec4(srgb(vec3(0.33, 0.07, 0.06)), p.kind == 0u ? 0.9 : 0.6) : vec4(srgb(vec3(0.24, 0.38, 0.49)), 0.85 * (1.0 - smoothstep(gone * 0.45, gone, foot)));
    float facing = min(dot(up, -normalize(at0)), dot(vp, -normalize(at1)));
    vColour.a *= mix(1.0, smoothstep(0.08, 0.38, facing), 1.0 - flat_);         // gone before the horizon: seen along the ground they would run into one
    if (min(dot(u, b.c.xyz), dot(v, b.c.xyz)) < max(edge, -0.17) || s.w <= 0.0 || t.w <= 0.0 || vColour.a < 0.01) { gl_Position = vec4(2.0, 2.0, 2.0, 1.0); vAcross = 0.0; return; }
    vec2 half_ = frame.screen * 0.5, S = s.xy / s.w * half_, T = t.xy / t.w * half_, d = T - S;
    float l = max(length(d), 1e-3), wide = vHalf + 1.0;
    d /= l;
    vAcross = (c.y * 2.0 - 1.0) * wide;
    vec2 at = mix(S - d * vHalf * 0.5, T + d * vHalf * 0.5, c.x) + vec2(-d.y, d.x) * vAcross;
    gl_Position = vec4(at / half_, BEHIND * 2.0, 1.0);
}
