#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Smoke, dust, flashes and tracers: flat pieces turned to the camera.
struct Sprite { vec3 at; float size; vec3 axis; float glow; uint colour; uint kind; float seed; float spin; };
layout(set = 1, binding = 0, std430) readonly buffer Sprites { Sprite s[]; } sprites;
layout(location = 0) out vec2 vUv;
layout(location = 1) out vec3 vPos;
layout(location = 2) flat out vec4 vColour;
layout(location = 3) flat out vec3 vRight;
layout(location = 4) flat out vec3 vUp;
layout(location = 5) flat out vec3 vMisc;       // glow, seed, kind
void main() {
    Sprite s = sprites.s[gl_InstanceIndex];
    const vec2 C[6] = vec2[6](vec2(-1,-1), vec2(1,-1), vec2(-1,1), vec2(-1,1), vec2(1,-1), vec2(1,1));
    vec2 c = C[gl_VertexIndex];
    mat4 m = frame.viewProj;
    vec3 right = normalize(vec3(m[0].x, m[1].x, m[2].x)), up = -normalize(vec3(m[0].y, m[1].y, m[2].y));
    vec3 p = s.at;
    float pull = 0.0;
    if (s.kind == 2u) {                         // a streak from at to at + axis, never thinner than about a pixel
        vec3 side = normalize(cross(s.axis, s.at + s.axis * 0.5) + vec3(1e-5));
        p += s.axis * (c.y * 0.5 + 0.5) + side * c.x * max(s.size, frame.pixel * length(p) * 0.9);
    } else if (s.kind == 4u) {                  // stands on the ground
        vec3 lift = normalize(mix(vec3(0, 0, 1), up, 0.35));
        p += (right * c.x * 0.8 + lift * (c.y + 0.9)) * s.size;
        pull = s.size * 0.7;
    } else if (s.kind == 6u) {                  // a flame: it stands on its foot
        p += (right * c.x * 0.62 + normalize(mix(vec3(0, 0, 1), up, 0.25)) * (c.y + 0.92)) * s.size;
        pull = s.size * 0.5;
    } else if (s.kind == 5u) {                  // a patch of ground
        p += vec3(c * s.size, 0.0), pull = 0.6;
    } else {
        float a = cos(s.spin), b = sin(s.spin);
        if (s.kind != 0u) c = mat2(a, b, -b, a) * c;
        p += (right * c.x + up * c.y) * s.size;
        c = C[gl_VertexIndex];
        pull = s.size * (s.kind == 0u ? 0.9 : 0.6);
    }
    vUv = c; vPos = p; vRight = right; vUp = up;
    vColour = unpackUnorm4x8(s.colour);
    vMisc = vec3(s.glow, s.seed, float(s.kind));
    gl_Position = m * vec4(p, 1.0);
    gl_Position.z *= gl_Position.w / max(gl_Position.w - pull, gl_Position.w * 0.2);     // not cut off by the ground it rises from
}
