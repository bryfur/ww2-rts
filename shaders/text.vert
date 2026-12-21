#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Quad { vec4 box; vec4 uv; uint colour; uint halo; float soft; uint kind; };
layout(buffer_reference, scalar) readonly buffer Quads { Quad q[]; };
layout(push_constant, scalar) uniform Push { Quads quads; vec2 screen; };
layout(location = 0) out vec2 vUv;
layout(location = 1) flat out vec4 vColour;
layout(location = 2) flat out vec4 vHalo;
layout(location = 3) flat out float vSoft;
layout(location = 4) flat out uint vKind;
void main() {
    Quad q = quads.q[gl_VertexIndex / 6];
    const vec2 C[6] = vec2[6](vec2(0,0), vec2(1,0), vec2(0,1), vec2(0,1), vec2(1,0), vec2(1,1));
    vec2 c = C[gl_VertexIndex % 6];
    vUv = mix(q.uv.xy, q.uv.zw, c);
    vColour = unpackUnorm4x8(q.colour); vColour.rgb = srgb(vColour.rgb);
    vHalo = unpackUnorm4x8(q.halo); vHalo.rgb = srgb(vHalo.rgb);
    vSoft = q.soft; vKind = q.kind;
    gl_Position = vec4(mix(q.box.xy, q.box.zw, c) / screen * 2.0 - 1.0, 0.0, 1.0);
}
