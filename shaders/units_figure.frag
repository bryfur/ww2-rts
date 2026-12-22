#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant, scalar) uniform Push { Frame frame; };
layout(set = 0, binding = 6) uniform sampler2DShadow shadows;
layout(location = 0) in vec3 vColour;
layout(location = 1) in vec3 vPos;
layout(location = 2) in vec3 vNormal;
layout(location = 3) in float vTread;
layout(location = 0) out vec4 outColour;
void main() {                                   // the same light as shaders/things.frag
    vec3 n = normalize(vNormal);
    float lit = max(dot(n, frame.sun) * 0.8 + 0.2, 0.0) * cloudShade(frame, vPos);
    lit *= sunlight(shadows, frame.sunView, vPos, n, frame.shadeTexel, frame.shade * 0.85);
    // Wet things are darker; snow lies on whatever looks up.
    vec3 base = srgb(max(vColour, 0.0)) * (1.0 - 0.25 * frame.wet);
    if (frame.snow > 0.5) base = mix(base, vec3(0.78, 0.81, 0.86), smoothstep(0.55, 0.95, n.z) * smoothstep(0.5, 6.0, frame.snow) * 0.55);
    vec3 c = base *          // at an edge the colour is carried a little beyond the triangle, below zero
             (frame.sunlit * lit + frame.skylit * (0.55 + 0.45 * n.z));
    if (vTread > 0.0) {                         // links, until they are too fine to see
        float gap = smoothstep(0.30, 0.38, abs(fract(vTread / 0.26) - 0.5));
        c *= mix(1.0, 1.35 - 0.95 * gap, smoothstep(0.13, 0.05, fwidth(vTread)));
    }
    outColour = vec4(haze(c, vPos, frame, 0.45), 1.0);
}
