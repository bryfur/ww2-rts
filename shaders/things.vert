#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
struct Thing { uint xy; float z; uint look; };
struct Vertex { vec3 p; vec3 n; vec3 c; float sway; };
layout(buffer_reference, scalar) readonly buffer Things { Thing t[]; };
layout(buffer_reference, scalar) readonly buffer Mesh { Vertex v[]; };
layout(push_constant, scalar) uniform Push { Frame frame; Things things; Mesh mesh; vec2 origin; float size; float fade; };
layout(location = 0) out vec3 vColour;
layout(location = 1) out vec3 vPos;
layout(location = 2) out vec3 vNormal;
void main() {
    Thing t = things.t[gl_InstanceIndex];
    Vertex v = mesh.v[gl_VertexIndex];
    vec3 at = vec3(origin + vec2(t.xy & 0xffffu, t.xy >> 16) / 65535.0 * size, t.z * frame.exag - frame.camZ);
    float scale = float(t.look & 0xffu) / 128.0, turn = float((t.look >> 8) & 0xffu) * (6.28318 / 256.0);
    uint tint = (t.look >> 16) & 0xffu;
    float d = length(at);
    scale *= clamp((frame.reach13 - d) / (frame.reach13 * 0.18), 0.0, 1.0) * fade;     // trees grow in at the far edge
    float c = cos(turn), s = sin(turn);
    mat2 r = mat2(c, s, -s, c);
    vec3 p = v.p * scale;
    p.xy = r * p.xy;
    p.xy += v.sway * scale * 0.05 * vec2(sin(frame.time * 1.3 + at.x * 0.05), cos(frame.time * 1.1 + at.y * 0.05));
    vPos = at + p;
    vNormal = vec3(r * v.n.xy, v.n.z);
    float k = float(tint) / 255.0;
    vColour = v.c * mix(vec3(0.80, 0.86, 0.80), vec3(1.22, 1.12, 0.95), k);
#ifdef SHADOW
    gl_Position = frame.sunView * vec4(vPos, 1.0);
#else
    gl_Position = frame.viewProj * vec4(vPos, 1.0);
#endif
}
