#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Water thrown up, the foam it leaves, and the tracks of torpedoes: src/navy/layer/hulls.cpp.
struct Splash { V3 at; float high; float wide, age, seed; uint kind; V3 axis; float alpha; };
layout(set = 1, binding = 0, std430) readonly buffer Splashes { Splash s[]; } splashes;
layout(location = 0) out vec2 vUv;
layout(location = 1) out vec3 vPos;
layout(location = 2) flat out vec4 vMisc;       // age, seed, alpha, high / wide
layout(location = 3) flat out uint vKind;
layout(location = 4) flat out vec3 vRight;
layout(location = 5) flat out vec3 vTint;
void main() {
    Splash s = splashes.s[gl_InstanceIndex];
    const vec2 C[6] = vec2[6](vec2(-1,-1), vec2(1,-1), vec2(-1,1), vec2(-1,1), vec2(1,-1), vec2(1,1));
    vec2 c = C[gl_VertexIndex];
    vec3 at = v3(s.at), axis = v3(s.axis), right = normalize(vec3(frame.viewProj[0].x, frame.viewProj[1].x, 0.0) + vec3(1e-5, 0, 0)), p = at;
    float pull = 0.12;
    if (s.kind == 0u) p += right * c.x * s.wide + (vec3(0, 0, 1) * (c.y * 0.5 + 0.5) + axis * (c.y * 0.5 + 0.5)) * s.high, pull = s.wide * 0.3;       // a column
    else if (s.kind == 1u) p += vec3(c * s.wide, 0.0);                                             // foam lying on the sea
    else if (s.kind == 3u) {                                                                       // the beam of a searchlight, from at to at + axis
        float t = c.y * 0.5 + 0.5;
        p += axis * t + normalize(cross(axis, at + axis * 0.4) + vec3(1e-5)) * c.x * mix(s.wide, s.high, t), pull = 0.0;
    } else if (s.kind == 4u) {                                                                     // a lamp: never less than a point of light
        vec3 up = -normalize(vec3(frame.viewProj[0].y, frame.viewProj[1].y, frame.viewProj[2].y));
        p += (right * c.x + up * c.y) * max(s.wide, frame.pixel * length(at) * 0.9) * 3.0, pull = s.wide * 2.0;
    } else {                                                                                       // a track, from at to at + axis
        vec3 along = normalize(axis + vec3(1e-5));
        p += axis * (c.y * 0.5 + 0.5) + vec3(-along.y, along.x, 0.0) * c.x * max(s.wide, frame.pixel * length(at) * 0.8);
    }
    vUv = c, vPos = p, vMisc = vec4(s.age, s.seed, s.alpha, s.kind == 2u ? length(axis) / s.wide : s.high / max(s.wide, 0.1)), vKind = s.kind, vRight = right, vTint = v3(s.axis);
    gl_Position = frame.viewProj * vec4(p, 1.0);
    gl_Position.z *= gl_Position.w / max(gl_Position.w * (s.kind == 0u ? 1.0 : 0.9985) - pull, gl_Position.w * 0.5);
}
