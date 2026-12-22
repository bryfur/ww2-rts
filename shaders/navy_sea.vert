#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "navy_sea.glsl"
// A strip of water along the way she came, from before her stem to where her wake is lost.
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec2 vAlong;           // metres behind her middle, metres to the left
layout(location = 2) out vec2 vAhead;
layout(location = 3) flat out uint vHull;
layout(location = 5) out float vEnds;           // 1, and 0 where the strip ends
layout(location = 4) out float vStraight;       // 1 where she went as she goes now, less behind a bend
void main() {
    const ivec2 C[6] = ivec2[6](ivec2(0, 0), ivec2(1, 0), ivec2(0, 1), ivec2(0, 1), ivec2(1, 0), ivec2(1, 1));
    ivec2 c = C[gl_VertexIndex % 6];
    int k = gl_VertexIndex / 6 + c.x, base = int(firstWay) + (gl_InstanceIndex - int(firstHull)) * STEPS;
    vec4 p = way.p[base + k], a = way.p[base + max(k - 1, 0)], b = way.p[base + min(k + 1, STEPS - 1)];
    vec2 ahead = normalize(a.xy - b.xy + vec2(1e-4, 0.0));
    float y = c.y == 1 ? p.w : -p.w;
    vHull = uint(gl_InstanceIndex);
    vPos = vec3(p.xy + vec2(-ahead.y, ahead.x) * y, v3(hulls.h[gl_InstanceIndex].at).z);
    vAlong = vec2(p.z, y), vAhead = ahead, vEnds = clamp(float(STEPS - 1 - k) / 9.0, 0.0, 1.0), vStraight = dot(ahead, vec2(cos(hulls.h[gl_InstanceIndex].heading), sin(hulls.h[gl_InstanceIndex].heading)));
    gl_Position = frame.viewProj * vec4(vPos, 1.0);
    gl_Position.z *= gl_Position.w / max(gl_Position.w * 0.9985 - 0.12, gl_Position.w * 0.5);       // above the sea it lies on
}
