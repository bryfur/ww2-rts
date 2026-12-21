#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// Counters: cardboard pieces on the screen, sized in pixels, each on a pin that stands where the unit is.
struct Chit { vec2 at; vec2 foot; float size; float alpha; uint fill; uint look; float strength; float heading; float alarm; float pad; };
layout(buffer_reference, scalar) readonly buffer Chits { Chit c[]; };
layout(push_constant, scalar) uniform Push { Chits chits; vec2 screen; };
layout(location = 0) out vec2 vUv;
layout(location = 1) flat out uint vChit;
layout(location = 2) flat out float vPin;       // length of the pin in pixels, 0 for a counter
void main() {
    const vec2 C[6] = vec2[6](vec2(-1,-1), vec2(1,-1), vec2(-1,1), vec2(-1,1), vec2(1,-1), vec2(1,1));
    vChit = gl_InstanceIndex / 2;
    Chit c = chits.c[vChit];
    vec2 q = C[gl_VertexIndex], p;
    if (gl_InstanceIndex % 2 == 0) {            // the pin, from the foot up
        vec2 d = c.at - c.foot;
        float l = max(length(d), 0.01);
        d /= l;
        vPin = l;
        vUv = vec2(q.x * 5.0, q.y > 0.0 ? l : -5.0);
        p = c.foot + d * vUv.y + vec2(-d.y, d.x) * vUv.x;
        if (l < c.size * 0.5) p = vec2(-100.0);
    } else {
        vPin = 0.0;
        vUv = q * 1.35;
        p = c.at + vUv * c.size;
    }
    gl_Position = vec4(p / screen * 2.0 - 1.0, 0.0, 1.0);
}
