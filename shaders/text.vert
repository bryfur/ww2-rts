#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Quad { vec4 box; vec4 uv; uint colour; uint halo; float soft; uint kind; };
layout(set = 1, binding = 0, std430) readonly buffer Quads { Quad q[]; } quads;
CONSTANTS { vec2 screen; };
layout(location = 0) out vec2 vUv;
layout(location = 1) flat out vec4 vColour;
layout(location = 2) flat out vec4 vHalo;
layout(location = 3) flat out float vSoft;
layout(location = 4) flat out uint vKind;
layout(location = 5) flat out vec4 vArgs;       // strokes: half widths, dash, start; paper: width, height, scale, seed
layout(location = 6) flat out float vLength;
void main() {
    Quad q = quads.q[gl_VertexIndex / 6];
    const vec2 C[6] = vec2[6](vec2(0,0), vec2(1,0), vec2(0,1), vec2(0,1), vec2(1,0), vec2(1,1));
    vec2 c = C[gl_VertexIndex % 6];
    vUv = mix(q.uv.xy, q.uv.zw, c);
    vColour = unpackUnorm4x8(q.colour); vColour.rgb = srgb(vColour.rgb);
    vHalo = unpackUnorm4x8(q.halo); vHalo.rgb = srgb(vHalo.rgb);
    vSoft = q.soft; vKind = q.kind; vArgs = q.uv; vLength = 0.0;
    vec2 p = mix(q.box.xy, q.box.zw, c);
    if (q.kind == 10u) vUv = (c * 2.0 - 1.0) * 1.12;             // the emblem of a country: 1 at the rim
    if (q.kind == 3u || q.kind == 4u) {         // a stroke from box.xy to box.zw
        vec2 d = q.box.zw - q.box.xy;
        vLength = max(length(d), 1e-3);
        d /= vLength;
        float w = max(q.uv.x, q.uv.y) + q.soft + 1.0;
        vUv = vec2(c.x * vLength, (c.y * 2.0 - 1.0) * w);
        p = q.box.xy + d * vUv.x + vec2(-d.y, d.x) * vUv.y;
    } else if (q.kind == 5u) {                  // a sheet, with room for its shadow
        vec2 size = q.box.zw - q.box.xy;
        vUv = mix(vec2(-q.soft), size + q.soft, c);
        p = q.box.xy + vUv;
        vArgs = vec4(size, q.uv.xy);
    }
    gl_Position = vec4(p / screen * 2.0 - 1.0, 0.0, 1.0);
}
