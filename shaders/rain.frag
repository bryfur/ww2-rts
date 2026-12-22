#version 460
#extension GL_GOOGLE_include_directive : require
// Rain and snow in the air, near the camera: three sheets of it, drawn over the finished picture.
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; float strength; float lean; };       // lean: sideways per downwards, on the screen
layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 outColour;
void main() {
    float t = frame.time, a = 0.0;
    vec2 p = vec2(vUv.x * frame.screen.x / frame.screen.y, vUv.y);
    bool snow = frame.rain < 0.0;
    for (int i = 0; i < 3; ++i) {
        float k = 1.0 + 0.8 * float(i);
        if (snow) {
            vec2 q = p * 13.0 * k + vec2(-lean * 1.2 * t, -t * (1.5 - 0.25 * float(i))) * k + vec2(0.4 * sin(t * 0.7 + p.y * 9.0 + float(i) * 2.0), 0.0);
            ivec2 c = ivec2(floor(q));
            uint h = hash(c, 91u + uint(i));
            vec2 at = fract(q) - 0.25 - 0.5 * vec2(unit(h), unit(h * 7919u));
            a += step(unit(h * 31u), 0.55 * strength + 0.1) * (1.0 - smoothstep(0.02, 0.085, length(at))) * (0.75 - 0.18 * float(i));
        } else {
            vec2 q = vec2(p.x - lean * p.y, p.y);
            q = vec2(q.x * 90.0 * k, q.y * 3.4 * k - t * (9.0 + 2.0 * float(i)));
            float col = floor(q.x);
            q.y += unit(hash(ivec2(int(col), i), 92u)) * 9.0;
            uint h = hash(ivec2(int(col), int(floor(q.y))), 93u + uint(i));
            float along = fract(q.y), across = abs(fract(q.x) - 0.5);
            a += step(unit(h), 0.42 * strength + 0.05) * smoothstep(0.0, 0.5, along) * smoothstep(0.62, 0.5, along) * (1.0 - smoothstep(0.03, 0.17, across)) * (0.20 - 0.04 * float(i));
        }
    }
    a = clamp(a, 0.0, 0.85);
    vec3 c = snow ? frame.skylit * 1.6 + frame.sunlit * 0.35 : frame.horizon * 1.15 + frame.skylit * 0.2;
    outColour = vec4(c * a, a);
}
