#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "models.glsl"
// The soft dark place under whatever stands on the ground: finer than the shadow map can be. Six corners for each instance.
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec2 vAt;                          // -1..1 over the patch
layout(location = 3) flat out float vMuch;
layout(location = 2) flat out vec2 vCore;                   // where it begins to fade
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
    vec3 up = vec3(unpackSnorm2x16(i.up), 0.0);
    up.z = sqrt(max(0.05, 1.0 - dot(up.xy, up.xy)));
    vec3 left = normalize(cross(up, vec3(cos(i.yaw), sin(i.yaw), 0.0))), ahead = cross(left, up);
    vec2 p = mid + c * (half_ + soft);
    vPos = at + (ahead * p.x + left * p.y) * i.scale + up * (0.03 + 0.0012 * length(at));
    vAt = c, vCore = half_ / (half_ + soft) * 0.8;
    gl_Position = (i.lost & 1u) != 0u ? vec4(2.0, 2.0, 2.0, 1.0) : frame.viewProj * vec4(vPos, 1.0);        // a piece that flies off throws none
}
