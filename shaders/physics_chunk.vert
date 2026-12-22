#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Pieces of houses, trees and earth that fly about and lie: a box each, bent out of shape, turning about an axis.
struct Chunk { vec3 at; float turn; vec3 axis; float yaw; vec3 half_; uint colour; };       // half_: half its length, width, height
layout(set = 1, binding = 0, std430) readonly buffer Chunks { Chunk c[]; } chunks;
CONSTANTS { uint sun; };
layout(location = 0) out vec3 vPos;
layout(location = 1) out vec3 vLocal;
layout(location = 2) flat out vec4 vColour;
void main() {
    Chunk c = chunks.c[gl_InstanceIndex];
    const vec3 C[8] = vec3[8](vec3(-1,-1,-1), vec3(1,-1,-1), vec3(-1,1,-1), vec3(1,1,-1), vec3(-1,-1,1), vec3(1,-1,1), vec3(-1,1,1), vec3(1,1,1));
    const int I[36] = int[36](0,2,1, 1,2,3, 4,5,6, 5,7,6, 0,1,4, 1,5,4, 2,6,3, 3,6,7, 0,4,2, 2,4,6, 1,3,5, 3,7,5);
    int k = I[gl_VertexIndex];
    uint h = hash(ivec2(gl_InstanceIndex - gl_InstanceIndex + int(c.colour & 0xffffu), k), 3u);
    vec3 p = C[k] * c.half_ * (0.72 + 0.5 * vec3(float(h & 255u), float(h >> 8 & 255u), float(h >> 16 & 255u)) / 255.0);
    float a = cos(c.turn), s = sin(c.turn);
    p = p * a + cross(c.axis, p) * s + c.axis * dot(c.axis, p) * (1.0 - a);
    a = cos(c.yaw), s = sin(c.yaw);
    p.xy = vec2(p.x * a - p.y * s, p.x * s + p.y * a);
    vPos = c.at + p, vLocal = C[k], vColour = unpackUnorm4x8(c.colour);
    gl_Position = (sun == 1u ? frame.sunView : frame.viewProj) * vec4(vPos, 1.0);
}
