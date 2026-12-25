#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "models.glsl"
// The soft dark place under whatever stands on the ground: finer than the shadow map can be. Six corners for each instance.
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec2 vAt;                          // -1..1 over the patch
layout(location = 3) flat out float vMuch;
layout(location = 2) flat out vec2 vCore;                   // where it begins to fade
vec3 joint(Instance i, Shape m, uint bone) {                // where a bone of his is now
    uvec4 q = (m.pose + uvec4(i.pose & 0x1fffu, i.pose >> 13 & 0x1fffu, i.pose2 & 0x1fffu, i.pose2 >> 13 & 0x1fffu) * m.bones + bone) * 3u;
    vec4 p = vec4(poses.row[m.joints + bone].xyz, 1.0);
    float a = float(i.pose >> 26) / 63.0, b = float(i.pose2 >> 26) / 63.0, f = float(i.state & 0xffu) / 255.0;
    vec3 r;
    for (uint k = 0u; k < 3u; ++k) r[k] = dot(mix(mix(poses.row[q.x + k], poses.row[q.y + k], a), mix(poses.row[q.z + k], poses.row[q.w + k], b), f), p);
    return r;
}
void main() {
    Instance i = instances.i[gl_InstanceIndex];
    Shape m = shapes.s[i.model];
    vec2 c = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1))[gl_VertexIndex];
    vec3 low = v3(m.low), high = v3(m.high), at = v3(i.at);
    vec2 half_ = 0.5 * (high.xy - low.xy), mid = 0.5 * (high.xy + low.xy);
    if (m.bones > 0u) half_ = m.kind == 0u ? vec2(0.27) : min(vec2(0.85, 0.28), 0.4 * v3(m.ext).xy), mid = vec2(0.0);        // feet, not outstretched arms
    if (m.bones == 0u && high.z > 0.0 && unpackUnorm4x8(i.state).y > 0.5) half_.y = min(half_.y, high.z), mid.y = 0.0;     // a gun on the road
    vMuch = m.bones > 0u ? 1.0 : v3(m.low).z;                // how much of the box is really covered
    float soft = m.bones > 0u ? min(0.28, 0.6 * v3(m.ext).x) : clamp(0.4 * min(half_.x, half_.y), 0.08, 0.45);       // a mortar's is narrower than a tank's
    vec2 along = vec2(1, 0);
    if (m.fine != 0u) {                                     // under his boots, or under all of him if he lies
        vec3 l = joint(i, m, 14u), r = joint(i, m, 17u), h = joint(i, m, 2u);
        float lies = smoothstep(0.75, 0.40, h.z);
        vec2 a = mix(l.xy, 0.5 * (l.xy + r.xy), lies) + vec2(0.05, 0.0), b = mix(r.xy, h.xy, lies) + vec2(0.05, 0.0);
        float apart = length(b - a);
        if (apart > 0.02) along = (b - a) / apart;
        mid = 0.5 * (a + b), half_ = vec2(0.5 * apart + mix(0.07, 0.24, lies), mix(0.13, 0.22, lies)), soft = mix(0.11, 0.20, lies);
        vMuch = mix(1.15, 1.0, lies);
    }
    vec3 up = vec3(unpackSnorm2x16(i.up), 0.0);
    up.z = sqrt(max(0.05, 1.0 - dot(up.xy, up.xy)));
    vec3 left = normalize(cross(up, vec3(cos(i.yaw), sin(i.yaw), 0.0))), ahead = cross(left, up);
    vec2 p = c * (half_ + soft);
    p = mid + along * p.x + vec2(-along.y, along.x) * p.y;
    vPos = at + (ahead * p.x + left * p.y) * i.scale + up * (0.03 + 0.0012 * length(at));
    vAt = c, vCore = half_ / (half_ + soft) * 0.8;
    gl_Position = (i.lost & 1u) != 0u ? vec4(2.0, 2.0, 2.0, 1.0) : frame.viewProj * vec4(vPos, 1.0);        // a piece that flies off throws none
}
