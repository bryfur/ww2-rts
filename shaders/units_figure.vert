#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Men, horses, guns and vehicles. One set of vertices per model; each part of a body has its own bone.
struct Figure { vec3 at; float yaw; uint up; uint pose; float scale; uint tint; };
struct Vertex { vec3 p; vec3 n; vec3 c; uint part; };
struct Bone { vec4 x, y, z; };                  // rows
layout(buffer_reference, scalar) readonly buffer Figures { Figure f[]; };
layout(buffer_reference, scalar) readonly buffer Mesh { Vertex v[]; };
layout(buffer_reference, scalar) readonly buffer Bones { Bone b[]; };
layout(push_constant, scalar) uniform Push { Frame frame; Figures figures; Mesh mesh; Bones bones; uint sun; };
layout(location = 0) out vec3 vColour;
layout(location = 1) out vec3 vPos;
layout(location = 2) out vec3 vNormal;
void main() {
    Figure f = figures.f[gl_InstanceIndex];
    Vertex v = mesh.v[gl_VertexIndex];
    Bone b = bones.b[f.pose * 12u + v.part];
    vec3 p = vec3(dot(b.x, vec4(v.p, 1.0)), dot(b.y, vec4(v.p, 1.0)), dot(b.z, vec4(v.p, 1.0)));
    vec3 n = vec3(dot(b.x.xyz, v.n), dot(b.y.xyz, v.n), dot(b.z.xyz, v.n));
    vec3 up = vec3(unpackSnorm2x16(f.up), 0.0);
    up.z = sqrt(max(0.05, 1.0 - dot(up.xy, up.xy)));
    vec3 left = normalize(cross(up, vec3(cos(f.yaw), sin(f.yaw), 0.0)));
    mat3 r = mat3(cross(left, up), left, up);
    vPos = f.at + r * p * f.scale;
    vNormal = r * n;
    vec4 t = unpackUnorm4x8(f.tint);
    vColour = mix(v.c, vec3(dot(v.c, vec3(0.34))), t.a) * t.rgb * 2.0;
    gl_Position = (sun == 1u ? frame.sunView : frame.viewProj) * vec4(vPos, 1.0);
}
