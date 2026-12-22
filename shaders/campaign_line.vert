#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Fronts, arrows and washes over the map: triangles already in pixels.
struct Corner { vec2 at; vec2 uv; uint a; uint b; float soft; uint kind; };
layout(buffer_reference, scalar) readonly buffer Corners { Corner c[]; };
layout(push_constant, scalar) uniform Push { Corners corners; vec2 screen; };
layout(location = 0) out vec2 vUv;
layout(location = 1) flat out vec4 vA;
layout(location = 2) flat out vec4 vB;
layout(location = 3) out float vSoft;
layout(location = 4) flat out uint vKind;
void main() {
    Corner c = corners.c[gl_VertexIndex];
    vUv = c.uv, vSoft = c.soft, vKind = c.kind;
    vA = unpackUnorm4x8(c.a), vB = unpackUnorm4x8(c.b);
    vA.rgb = srgb(vA.rgb), vB.rgb = srgb(vB.rgb);
    gl_Position = vec4(c.at / screen * 2.0 - 1.0, 0.0, 1.0);
}
