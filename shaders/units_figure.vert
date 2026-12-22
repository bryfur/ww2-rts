#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Men, horses, guns and vehicles. One set of vertices per model; each part of a body has its own bone.
struct Figure { V3 at; float yaw; uint up; uint pose; float scale; uint tint; float travel; };
struct Vertex { V3 p, n, c; uint part; vec2 axle; };
struct Bone { vec4 x, y, z; };                  // rows
layout(set = 1, binding = 0, std430) readonly buffer Figures { Figure f[]; } figures;
layout(set = 1, binding = 1, std430) readonly buffer Mesh { Vertex v[]; } mesh;
layout(set = 1, binding = 2, std430) readonly buffer Bones { Bone b[]; } bones;
CONSTANTS { uint sun; };
layout(location = 0) out vec3 vColour;
layout(location = 1) out vec3 vPos;
layout(location = 2) out vec3 vNormal;
layout(location = 3) out float vTread;           // metres along a track, links and all; below 0 elsewhere
void main() {
    Figure f = figures.f[gl_InstanceIndex];
    Vertex w = mesh.v[gl_VertexIndex];
    struct { vec3 p, n, c; uint part; vec2 axle; } v = { v3(w.p), v3(w.n), v3(w.c), w.part, w.axle };
    vTread = -1.0;
    if (v.part == 100u) {                       // a wheel: it rolls as far as the thing has gone
        vec2 a = vec2(v.p.x, v.p.z) - v.axle;
        float t = f.travel / max(v.axle.y, 0.1), c = cos(t), s = sin(t);
        v.p.xz = v.axle + vec2(a.x * c + a.y * s, a.y * c - a.x * s);
        v.n.xz = vec2(v.n.x * c + v.n.z * s, v.n.z * c - v.n.x * s);
    } else if (v.part == 102u) {                // a propeller
        float c = cos(f.travel), s = sin(f.travel);
        vec2 a = vec2(v.p.y, v.p.z - v.axle.y);
        v.p.yz = vec2(a.x * c - a.y * s, a.x * s + a.y * c + v.axle.y);
    } else if (v.part == 101u) vTread = v.axle.x + mod(f.travel, 0.26) + 1.0;
    Bone b = bones.b[f.pose * 12u + (v.part < 12u ? v.part : 0u)];
    vec3 p = vec3(dot(b.x, vec4(v.p, 1.0)), dot(b.y, vec4(v.p, 1.0)), dot(b.z, vec4(v.p, 1.0)));
    vec3 n = vec3(dot(b.x.xyz, v.n), dot(b.y.xyz, v.n), dot(b.z.xyz, v.n));
    vec3 up = vec3(unpackSnorm2x16(f.up), 0.0);
    up.z = sqrt(max(0.05, 1.0 - dot(up.xy, up.xy)));
    vec3 left = normalize(cross(up, vec3(cos(f.yaw), sin(f.yaw), 0.0)));
    mat3 r = mat3(cross(left, up), left, up);
    vPos = v3(f.at) + r * p * f.scale;
    vNormal = r * n;
    vec4 t = unpackUnorm4x8(f.tint);
    vColour = mix(v.c, vec3(dot(v.c, vec3(0.34))), t.a) * t.rgb * 2.0;
    gl_Position = (sun == 1u ? frame.sunView : frame.viewProj) * vec4(vPos, 1.0);
}
